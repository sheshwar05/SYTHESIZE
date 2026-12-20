#include "DSP/SynthEngine.h"
#include "DSP/SynthVoice.h"

#include <algorithm>
#include <cmath>

namespace sythesize::dsp
{

SynthEngine::SynthEngine()
{
    synth.clearSounds();
    synth.clearVoices();

    synth.addSound (new SynthSound());

    for (int i = 0; i < kNumVoices; ++i)
        synth.addVoice (new SynthVoice (&activeParams, &currentLfoValue, static_cast<std::uint32_t> (i + 1)));

    synth.setNoteStealingEnabled (true);
}

void SynthEngine::prepare (double sampleRate, int maxBlockSize)
{
    if (sampleRate <= 0.0)
        return;

    sampleRateHz = sampleRate;
    synth.setCurrentPlaybackSampleRate (sampleRate);

    const int safeBlockSize = std::max (1, maxBlockSize);

    juce::dsp::ProcessSpec stereoSpec;
    stereoSpec.sampleRate       = sampleRate;
    stereoSpec.maximumBlockSize = static_cast<juce::uint32> (safeBlockSize);
    stereoSpec.numChannels      = 2;

    chorus.prepare (stereoSpec);
    chorus.setCentreDelay (7.5f);
    chorus.setRate (0.70f);
    chorus.setFeedback (0.14f);
    chorus.reset();

    juce::dsp::ProcessSpec monoSpec = stereoSpec;
    monoSpec.numChannels = 1;

    const int maxDelaySamples = static_cast<int> (std::ceil (sampleRate * 1.1));
    delayL.setMaximumDelayInSamples (maxDelaySamples);
    delayR.setMaximumDelayInSamples (maxDelaySamples);
    delayL.prepare (monoSpec);
    delayR.prepare (monoSpec);
    delayL.reset();
    delayR.reset();

    reverb.setSampleRate (sampleRate);
    reverb.reset();

    lfoPhase      = 0.0;
    driftTarget   = 0.0f;
    driftCurrent  = 0.0f;
    delayLpStateL = 0.0f;
    delayLpStateR = 0.0f;

    smoothedDelayTime  = activeParams.fxDelayTime;
    smoothedMasterGain = activeParams.masterGain;
}

void SynthEngine::reset()
{
    constexpr int kAllMidiChannels = 0;
    synth.allNotesOff (kAllMidiChannels, false);

    chorus.reset();
    delayL.reset();
    delayR.reset();
    reverb.reset();
    delayLpStateL = 0.0f;
    delayLpStateR = 0.0f;
}

void SynthEngine::updateParameters (const SynthParams& newParams) noexcept
{
    activeParams = newParams;
}

float SynthEngine::advanceLfo (int numSamples) noexcept
{
    const double rate = static_cast<double> (juce::jlimit (0.05f, 18.0f, activeParams.lfoRate));
    const double prevPhase = lfoPhase;

    lfoPhase += rate * static_cast<double> (numSamples) / sampleRateHz;
    if (lfoPhase >= 1.0)
    {
        lfoPhase -= std::floor (lfoPhase);

        // Update smooth random analog drift target on each cycle wrap.
        std::uint32_t x = lfoRngState;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        lfoRngState = x;
        driftTarget = static_cast<float> (static_cast<std::int32_t> (x)) / 2147483648.0f;
    }

    const auto wf = static_cast<LfoWave> (activeParams.lfoWave);
    switch (wf)
    {
        case LfoWave::Sine:
            return std::sin (static_cast<float> (lfoPhase) * juce::MathConstants<float>::twoPi);

        case LfoWave::Tri:
            return 1.0f - 4.0f * static_cast<float> (std::abs (lfoPhase - 0.5));

        case LfoWave::Drift:
        {
            const float step = std::min (1.0f, static_cast<float> (lfoPhase >= prevPhase ? (lfoPhase - prevPhase) : (1.0 - prevPhase + lfoPhase)) * 4.0f);
            driftCurrent += step * (driftTarget - driftCurrent);
            return driftCurrent;
        }
    }

    return 0.0f;
}

void SynthEngine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    const int totalSamples = buffer.getNumSamples();
    buffer.clear();

    if (totalSamples <= 0)
        return;

    // Render voices in small sub-blocks so the global LFO modulates smoothly
    // while keeping MIDI timing sample-accurate.
    constexpr int kSubBlockSize = 32;
    int offset = 0;

    while (offset < totalSamples)
    {
        const int chunk = std::min (kSubBlockSize, totalSamples - offset);
        currentLfoValue = advanceLfo (chunk);
        synth.renderNextBlock (buffer, midiMessages, offset, chunk);
        offset += chunk;
    }

    processFxChain (buffer);
}

void SynthEngine::processFxChain (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    // 1. Distortion / Analog Drive
    const float distort = juce::jlimit (0.0f, 1.0f, activeParams.fxDistort);
    if (distort > 0.001f)
    {
        const float drive = 1.0f + distort * 7.0f;
        const float norm  = 1.0f / std::tanh (drive);
        const float wet   = distort * 0.85f;
        const float dry   = 1.0f - wet * 0.35f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* samples = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                const float x = samples[i];
                const float shaped = std::tanh (x * drive + 0.06f * distort * x * x) * norm;
                samples[i] = x * dry + shaped * wet;
            }
        }
    }

    // 2. Stereo Chorus / Width
    const float chorusAmt = juce::jlimit (0.0f, 1.0f, activeParams.fxChorus);
    if (numChannels >= 2 && chorusAmt > 0.001f)
    {
        chorus.setRate (0.45f + chorusAmt * 0.90f);
        chorus.setDepth (0.12f + chorusAmt * 0.45f);
        chorus.setMix (chorusAmt * 0.55f);

        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        chorus.process (context);
    }

    // 3. Stereo Delay (subtle dotted L/R offset + warm damped feedback)
    const float delayMix  = juce::jlimit (0.0f, 1.0f, activeParams.fxDelayMix);
    const float delayFdbk = juce::jlimit (0.0f, 0.85f, activeParams.fxDelayFeedback);
    const float targetDelaySec = juce::jlimit (0.02f, 0.90f, activeParams.fxDelayTime);
    const float maxDelaySec = 1.0f;

    const float timeSmoothCoeff = 0.0015f;
    const float lpCoeff = 0.42f; // Gentle warmth roll-off on repeats.

    if (numChannels >= 2)
    {
        float* left  = buffer.getWritePointer (0);
        float* right = buffer.getWritePointer (1);

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedDelayTime += timeSmoothCoeff * (targetDelaySec - smoothedDelayTime);
            const float delaySamplesR = juce::jlimit (1.0f, static_cast<float> (sampleRateHz) * maxDelaySec, smoothedDelayTime * static_cast<float> (sampleRateHz));
            const float delaySamplesL = juce::jlimit (1.0f, static_cast<float> (sampleRateHz) * maxDelaySec, delaySamplesR * 0.75f);

            const float delayedL = delayL.popSample (0, delaySamplesL);
            const float delayedR = delayR.popSample (0, delaySamplesR);

            delayLpStateL += lpCoeff * (delayedL - delayLpStateL);
            delayLpStateR += lpCoeff * (delayedR - delayLpStateR);

            const float inL = left[i];
            const float inR = right[i];

            delayL.pushSample (0, inL + delayLpStateR * delayFdbk);
            delayR.pushSample (0, inR + delayLpStateL * delayFdbk);

            if (delayMix > 0.001f)
            {
                left[i]  = inL + delayedL * delayMix * 0.65f;
                right[i] = inR + delayedR * delayMix * 0.65f;
            }
        }
    }

    // 4. Reverb
    const float revMix  = juce::jlimit (0.0f, 1.0f, activeParams.fxReverbMix);
    const float revSize = juce::jlimit (0.0f, 1.0f, activeParams.fxReverbSize);
    if (revMix > 0.001f)
    {
        juce::dsp::Reverb::Parameters revParams;
        revParams.roomSize   = 0.15f + revSize * 0.80f;
        revParams.damping    = 0.30f + (1.0f - revSize) * 0.35f;
        revParams.width      = 1.0f;
        revParams.wetLevel   = revMix * 0.62f;
        revParams.dryLevel   = 1.0f - revMix * 0.32f;
        revParams.freezeMode = 0.0f;

        reverb.setParameters (revParams);

        if (numChannels >= 2)
            reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples);
        else
            reverb.processMono (buffer.getWritePointer (0), numSamples);
    }

    // 5. Smoothed Master Gain + Soft Safety Limiter
    const float targetGain = juce::jlimit (0.0f, 1.5f, activeParams.masterGain);
    for (int i = 0; i < numSamples; ++i)
    {
        smoothedMasterGain += 0.005f * (targetGain - smoothedMasterGain);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float sample = buffer.getSample (ch, i) * smoothedMasterGain;

            // Gentle soft ceiling so extreme unison/feedback never harshly clips.
            if (std::abs (sample) > 0.85f)
                sample = std::tanh (sample);

            buffer.setSample (ch, i, sample);
        }
    }
}

} // namespace sythesize::dsp
