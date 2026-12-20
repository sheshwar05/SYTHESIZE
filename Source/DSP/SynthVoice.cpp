#include "DSP/SynthVoice.h"

#include <algorithm>
#include <cmath>

namespace sythesize::dsp
{

namespace
{
constexpr float kTwoPi           = juce::MathConstants<float>::twoPi;
constexpr float kHalfPi          = juce::MathConstants<float>::halfPi;
constexpr int   kControlInterval = 16;

float unisonDetuneMultiplier (int index, int count) noexcept
{
    if (count <= 1)
        return 0.0f;
    if (count == 2)
        return index == 0 ? -0.5f : 0.5f;
    if (count == 3)
        return static_cast<float> (index - 1);

    constexpr std::array<float, 4> kQuadOffsets { -1.0f, -0.3333f, 0.3333f, 1.0f };
    return kQuadOffsets[static_cast<std::size_t> (index)];
}

float unisonPanPosition (int index, int count) noexcept
{
    if (count <= 1)
        return 0.0f;
    return -1.0f + (2.0f * static_cast<float> (index) / static_cast<float> (count - 1));
}
} // namespace

SynthVoice::SynthVoice (const SynthParams* sharedParams,
                        const float* sharedLfoValue,
                        std::uint32_t seedOffset)
    : params (sharedParams),
      lfoValue (sharedLfoValue),
      rngState (0x2468ace1u ^ (seedOffset * 2654435761u))
{
    filterL.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    filterR.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

    voiceDriftCents = nextRandomSigned() * 3.5f;

    setCurrentPlaybackSampleRate (44100.0);
}

bool SynthVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*> (sound) != nullptr;
}

void SynthVoice::setCurrentPlaybackSampleRate (double newRate)
{
    juce::SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);

    if (newRate <= 0.0)
        return;

    sampleRateHz     = newRate;
    stealFadeTotal   = std::max (1, static_cast<int> (std::lround (newRate * kStealFadeSeconds)));
    newNoteFadeTotal = std::max (1, static_cast<int> (std::lround (newRate * kNoteFadeInSeconds)));

    ampAdsr.setSampleRate (newRate);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = newRate;
    spec.maximumBlockSize = 64;
    spec.numChannels      = 1;

    filterL.prepare (spec);
    filterR.prepare (spec);
    filterL.reset();
    filterR.reset();
}

float SynthVoice::nextRandomSigned() noexcept
{
    std::uint32_t x = rngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState = x;
    return static_cast<float> (static_cast<std::int32_t> (x)) / 2147483648.0f;
}

float SynthVoice::polyBlep (double t, double dt) noexcept
{
    if (dt <= 0.0)
        return 0.0f;

    if (t < dt)
    {
        const double x = t / dt;
        return static_cast<float> (x + x - x * x - 1.0);
    }

    if (t > 1.0 - dt)
    {
        const double x = (t - 1.0) / dt;
        return static_cast<float> (x * x + x + x + 1.0);
    }

    return 0.0f;
}

float SynthVoice::renderWaveform (int waveformIndex, double phase, double phaseInc) noexcept
{
    const auto wf = static_cast<Waveform> (waveformIndex);

    switch (wf)
    {
        case Waveform::Sine:
            return std::sin (static_cast<float> (phase) * kTwoPi);

        case Waveform::Saw:
        {
            const float naive = static_cast<float> (2.0 * phase - 1.0);
            return naive - polyBlep (phase, phaseInc);
        }

        case Waveform::Square:
        {
            float naive = phase < 0.5 ? 1.0f : -1.0f;
            naive += polyBlep (phase, phaseInc);
            double shifted = phase + 0.5;
            if (shifted >= 1.0)
                shifted -= 1.0;
            naive -= polyBlep (shifted, phaseInc);
            return naive;
        }

        case Waveform::Triangle:
        {
            return 1.0f - 4.0f * static_cast<float> (std::abs (phase - 0.5));
        }
    }

    return 0.0f;
}

void SynthVoice::setGlideStartFrequency (double freqHz) noexcept
{
    if (freqHz > 10.0)
    {
        currentFreqHz  = freqHz;
        currentLogFreq = std::log (freqHz);
        glideSeeded    = true;
    }
}

void SynthVoice::armStealCrossfade() noexcept
{
    if (std::abs (lastOutL) > 1e-6f || std::abs (lastOutR) > 1e-6f)
    {
        stealTailL           = juce::jlimit (-1.0f, 1.0f, lastOutL);
        stealTailR           = juce::jlimit (-1.0f, 1.0f, lastOutR);
        stealTailRemaining   = stealFadeTotal;
        newNoteFadeRemaining = newNoteFadeTotal;
    }
    else
    {
        stealTailL           = 0.0f;
        stealTailR           = 0.0f;
        stealTailRemaining   = 0;
        newNoteFadeRemaining = 0;
    }
}

void SynthVoice::deactivateNote() noexcept
{
    activeMidiNote = -1;
    voiceActive    = false;
    releasing      = false;
    lastEnvValue   = 0.0f;
    noteVelocity   = 0.0f;
    targetVelocity = 0.0f;
    clearCurrentNote();
}

void SynthVoice::forceSilence() noexcept
{
    ampAdsr.reset();
    filterL.reset();
    filterR.reset();
    stealTailL           = 0.0f;
    stealTailR           = 0.0f;
    stealTailRemaining   = 0;
    newNoteFadeRemaining = 0;
    lastOutL             = 0.0f;
    lastOutR             = 0.0f;
    glideActive          = false;
    glideSeeded          = false;
    deactivateNote();
}

void SynthVoice::startNote (int midiNoteNumber,
                            float velocity,
                            juce::SynthesiserSound* sound,
                            int currentPitchWheelPosition)
{
    startNote (midiNoteNumber, velocity, sound, currentPitchWheelPosition, true);
}

void SynthVoice::startNote (int midiNoteNumber,
                            float velocity,
                            juce::SynthesiserSound* /*sound*/,
                            int currentPitchWheelPosition,
                            bool retriggerEnv)
{
    const double nextFreqHz = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);
    const double nextLogFreq = std::log (nextFreqHz);
    const float  glideSeconds = (params != nullptr) ? juce::jlimit (0.0f, 1.0f, params->glideTime) : 0.0f;
    const bool   wasActive    = voiceActive;

    targetFreqHz    = nextFreqHz;
    targetLogFreq   = nextLogFreq;
    pitchWheelSemis = (static_cast<float> (currentPitchWheelPosition) - 8192.0f) / 8192.0f * 2.0f;
    activeMidiNote  = midiNoteNumber;
    voiceActive     = true;
    releasing       = false;

    const bool shouldGlide = (glideSeconds > 0.0005f) && (wasActive || glideSeeded);
    if (shouldGlide)
    {
        glideActive = (std::abs (targetLogFreq - currentLogFreq) > 1e-5);
    }
    else
    {
        currentFreqHz  = targetFreqHz;
        currentLogFreq = targetLogFreq;
        glideActive    = false;
    }
    glideSeeded = false;

    // Legato transition on an already-sounding voice: keep oscillators, filters, and envelope intact.
    if (! retriggerEnv && wasActive)
    {
        targetVelocity = velocity;
        controlCounter = 0;
        return;
    }

    // If stealing or retriggering an active voice, crossfade out its exact last output sample
    // over ~4 ms while fading the new note in over ~2 ms so zero step discontinuity occurs.
    if (wasActive || stealTailRemaining > 0)
        armStealCrossfade();
    else
    {
        stealTailL           = 0.0f;
        stealTailR           = 0.0f;
        stealTailRemaining   = 0;
        newNoteFadeRemaining = 0;
    }

    noteVelocity   = velocity;
    targetVelocity = velocity;
    controlCounter = 0;

    // Randomize unison starting phases subtly for wide analog voice stacking.
    for (int u = 0; u < kMaxUnison; ++u)
    {
        osc1Phase[static_cast<std::size_t> (u)] = static_cast<double> ((nextRandomSigned() + 1.0f) * 0.5f);
        osc2Phase[static_cast<std::size_t> (u)] = static_cast<double> ((nextRandomSigned() + 1.0f) * 0.5f);
    }
    subPhase = 0.0;

    if (params != nullptr)
    {
        adsrParams.attack  = params->ampAttack;
        adsrParams.decay   = params->ampDecay;
        adsrParams.sustain = params->ampSustain;
        adsrParams.release = params->ampRelease;
        ampAdsr.setParameters (adsrParams);

        smoothedCutoff = params->filterCutoff;
    }

    ampAdsr.reset();
    filterL.reset();
    filterR.reset();
    updateFilter (0.0f);

    lastEnvValue = 0.0f;
    ampAdsr.noteOn();
}

void SynthVoice::stopNote (float /*velocity*/, bool allowTailOff)
{
    if (allowTailOff)
    {
        if (voiceActive)
        {
            releasing = true;
            ampAdsr.noteOff();
        }
    }
    else
    {
        if (voiceActive)
            armStealCrossfade();

        ampAdsr.reset();
        filterL.reset();
        filterR.reset();
        deactivateNote();
    }
}

void SynthVoice::pitchWheelMoved (int newPitchWheelValue)
{
    pitchWheelSemis = (static_cast<float> (newPitchWheelValue) - 8192.0f) / 8192.0f * 2.0f;
}

void SynthVoice::controllerMoved (int /*controllerNumber*/, int /*newControllerValue*/)
{
}

void SynthVoice::updateFilter (float envValue) noexcept
{
    if (params == nullptr)
        return;

    const float lfo = (lfoValue != nullptr) ? *lfoValue : 0.0f;
    const auto target = static_cast<LfoTarget> (params->lfoTarget);
    const bool modCutoff = (target == LfoTarget::Cutoff || target == LfoTarget::Both);

    const float envOctaves = params->filterEnvAmt * envValue * 4.5f;
    const float velOctaves = (noteVelocity - 0.5f) * 0.8f;
    const float lfoOctaves = modCutoff ? (lfo * params->lfoDepth * 3.5f) : 0.0f;

    const float rawCutoff = params->filterCutoff * std::pow (2.0f, envOctaves + velOctaves + lfoOctaves);
    const float maxCutoff = std::min (18500.0f, static_cast<float> (sampleRateHz) * 0.45f);
    const float clampedCutoff = juce::jlimit (25.0f, maxCutoff, rawCutoff);

    smoothedCutoff += 0.35f * (clampedCutoff - smoothedCutoff);

    const float r = juce::jlimit (0.0f, 1.0f, params->filterRes);
    const float q = 0.707f + r * r * 8.5f;

    filterL.setCutoffFrequency (smoothedCutoff);
    filterR.setCutoffFrequency (smoothedCutoff);
    filterL.setResonance (q);
    filterR.setResonance (q);
}

void SynthVoice::renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                                  int startSample,
                                  int numSamples)
{
    if (params == nullptr || numSamples <= 0)
        return;

    if (! voiceActive && stealTailRemaining <= 0)
        return;

    const int  numChannels = outputBuffer.getNumChannels();
    const bool isStereo    = numChannels >= 2;

    // Drain any steal crossfade tail cleanly even if note itself is inactive.
    if (! voiceActive)
    {
        for (int sampleIndex = 0; sampleIndex < numSamples; ++sampleIndex)
        {
            if (stealTailRemaining <= 0)
            {
                lastOutL = 0.0f;
                lastOutR = 0.0f;
                break;
            }

            const float t = static_cast<float> (stealTailRemaining) / static_cast<float> (stealFadeTotal);
            const float outL = stealTailL * t;
            const float outR = stealTailR * t;
            --stealTailRemaining;

            lastOutL = outL;
            lastOutR = outR;

            const int writePos = startSample + sampleIndex;
            if (isStereo)
            {
                outputBuffer.addSample (0, writePos, outL);
                outputBuffer.addSample (1, writePos, outR);
            }
            else if (numChannels == 1)
            {
                outputBuffer.addSample (0, writePos, (outL + outR) * 0.5f);
            }
        }
        return;
    }

    if (! ampAdsr.isActive())
    {
        deactivateNote();
        lastOutL = 0.0f;
        lastOutR = 0.0f;
        return;
    }

    adsrParams.attack  = params->ampAttack;
    adsrParams.decay   = params->ampDecay;
    adsrParams.sustain = params->ampSustain;
    adsrParams.release = params->ampRelease;
    ampAdsr.setParameters (adsrParams);

    const int   unisonCount = juce::jlimit (1, kMaxUnison, params->unisonVoices);
    const float unisonScale = 1.0f / std::sqrt (static_cast<float> (unisonCount));
    const float oscMix      = juce::jlimit (0.0f, 1.0f, params->oscMix);
    const float osc1Gain    = 1.0f - oscMix;
    const float osc2Gain    = oscMix;
    const float subGain     = juce::jlimit (0.0f, 1.0f, params->subLevel) * 0.65f;
    const float noiseGain   = juce::jlimit (0.0f, 1.0f, params->noiseLevel) * 0.35f;
    const float spread      = juce::jlimit (0.0f, 1.0f, params->stereoSpread);
    const float driveAmt    = juce::jlimit (0.0f, 1.0f, params->filterDrive);
    const float driveGain   = 1.0f + driveAmt * 4.5f;
    const float driveNorm   = 1.0f / std::tanh (driveGain);

    const auto target = static_cast<LfoTarget> (params->lfoTarget);
    const bool modPitch = (target == LfoTarget::Pitch || target == LfoTarget::Both);
    const float osc2Ratio = std::pow (2.0f, static_cast<float> (params->osc2Semi) / 12.0f);

    const float glideSeconds = juce::jlimit (0.0f, 1.0f, params->glideTime);
    double controlGlideCoeff = 1.0;
    if (glideSeconds > 0.0005f)
    {
        const double glideTau = std::max (0.0005, static_cast<double> (glideSeconds) / 5.0);
        controlGlideCoeff = 1.0 - std::exp (-static_cast<double> (kControlInterval) / (glideTau * sampleRateHz));
    }

    std::array<double, kMaxUnison> detuneRatios {};
    std::array<float, kMaxUnison>  panL {};
    std::array<float, kMaxUnison>  panR {};

    for (int u = 0; u < unisonCount; ++u)
    {
        const float cents = unisonDetuneMultiplier (u, unisonCount) * params->unisonDetune + voiceDriftCents;
        detuneRatios[static_cast<std::size_t> (u)] = std::pow (2.0, static_cast<double> (cents) / 1200.0);

        const float pan = unisonPanPosition (u, unisonCount) * spread;
        const float angle = (pan * 0.5f + 0.5f) * kHalfPi;
        panL[static_cast<std::size_t> (u)] = std::cos (angle);
        panR[static_cast<std::size_t> (u)] = std::sin (angle);
    }

    const double invSr = 1.0 / sampleRateHz;
    double currentPitchMul = 1.0;

    for (int sampleIndex = 0; sampleIndex < numSamples; ++sampleIndex)
    {
        const float envVal = ampAdsr.getNextSample();
        lastEnvValue = envVal;

        // Smooth velocity changes on legato note transitions.
        noteVelocity += 0.02f * (targetVelocity - noteVelocity);

        if (controlCounter <= 0)
        {
            controlCounter = kControlInterval;

            if (glideActive)
            {
                if (glideSeconds <= 0.0005f)
                {
                    currentLogFreq = targetLogFreq;
                    currentFreqHz  = targetFreqHz;
                    glideActive    = false;
                }
                else
                {
                    currentLogFreq += controlGlideCoeff * (targetLogFreq - currentLogFreq);
                    if (std::abs (targetLogFreq - currentLogFreq) < 1e-5)
                    {
                        currentLogFreq = targetLogFreq;
                        glideActive    = false;
                    }
                    currentFreqHz = std::exp (currentLogFreq);
                }
            }

            const float lfo = (lfoValue != nullptr) ? *lfoValue : 0.0f;
            const float lfoSemis = modPitch ? (lfo * params->lfoDepth * 1.5f) : 0.0f;
            currentPitchMul = std::pow (2.0, static_cast<double> (pitchWheelSemis + lfoSemis) / 12.0);

            updateFilter (envVal);
        }
        --controlCounter;

        const double noteFreq = currentFreqHz * currentPitchMul;

        float left  = 0.0f;
        float right = 0.0f;

        for (int u = 0; u < unisonCount; ++u)
        {
            const auto idx = static_cast<std::size_t> (u);
            const double inc1 = noteFreq * detuneRatios[idx] * invSr;
            const double inc2 = inc1 * static_cast<double> (osc2Ratio);

            const float s1 = renderWaveform (params->osc1Wave, osc1Phase[idx], inc1);
            const float s2 = renderWaveform (params->osc2Wave, osc2Phase[idx], inc2);

            const float combined = (s1 * osc1Gain + s2 * osc2Gain) * unisonScale;

            left  += combined * panL[idx];
            right += combined * panR[idx];

            osc1Phase[idx] += inc1;
            if (osc1Phase[idx] >= 1.0)
                osc1Phase[idx] -= 1.0;

            osc2Phase[idx] += inc2;
            if (osc2Phase[idx] >= 1.0)
                osc2Phase[idx] -= 1.0;
        }

        const double subInc = noteFreq * 0.5 * invSr;
        const float subSample = std::sin (static_cast<float> (subPhase) * kTwoPi) * subGain;
        subPhase += subInc;
        if (subPhase >= 1.0)
            subPhase -= 1.0;

        const float noiseSample = nextRandomSigned() * noiseGain;
        const float monoLayer = subSample + noiseSample;

        left  += monoLayer * 0.7071f;
        right += monoLayer * 0.7071f;

        if (driveAmt > 0.001f)
        {
            left  = std::tanh (left * driveGain) * driveNorm;
            right = std::tanh (right * driveGain) * driveNorm;
        }

        left  = filterL.processSample (0, left);
        right = filterR.processSample (0, right);

        const float gain = noteVelocity * kVoiceHeadroom * envVal;

        // Crossfade any active steal tail while fading the new note in smoothly.
        float tailL = 0.0f;
        float tailR = 0.0f;
        if (stealTailRemaining > 0)
        {
            const float t = static_cast<float> (stealTailRemaining) / static_cast<float> (stealFadeTotal);
            tailL = stealTailL * t;
            tailR = stealTailR * t;
            --stealTailRemaining;
        }

        float fadeIn = 1.0f;
        if (newNoteFadeRemaining > 0)
        {
            fadeIn = 1.0f - (static_cast<float> (newNoteFadeRemaining) / static_cast<float> (newNoteFadeTotal));
            --newNoteFadeRemaining;
        }

        const float outL = tailL + left * gain * fadeIn;
        const float outR = tailR + right * gain * fadeIn;

        lastOutL = outL;
        lastOutR = outR;

        const int writePos = startSample + sampleIndex;

        if (isStereo)
        {
            outputBuffer.addSample (0, writePos, outL);
            outputBuffer.addSample (1, writePos, outR);
        }
        else if (numChannels == 1)
        {
            outputBuffer.addSample (0, writePos, (outL + outR) * 0.5f);
        }

        if (! ampAdsr.isActive())
        {
            deactivateNote();
            if (stealTailRemaining > 0)
            {
                for (int tailIdx = sampleIndex + 1; tailIdx < numSamples && stealTailRemaining > 0; ++tailIdx)
                {
                    const float t = static_cast<float> (stealTailRemaining) / static_cast<float> (stealFadeTotal);
                    const float tL = stealTailL * t;
                    const float tR = stealTailR * t;
                    --stealTailRemaining;
                    lastOutL = tL;
                    lastOutR = tR;

                    const int tailWritePos = startSample + tailIdx;
                    if (isStereo)
                    {
                        outputBuffer.addSample (0, tailWritePos, tL);
                        outputBuffer.addSample (1, tailWritePos, tR);
                    }
                    else if (numChannels == 1)
                    {
                        outputBuffer.addSample (0, tailWritePos, (tL + tR) * 0.5f);
                    }
                }
            }
            if (stealTailRemaining <= 0)
            {
                lastOutL = 0.0f;
                lastOutR = 0.0f;
            }
            break;
        }
    }
}

} // namespace sythesize::dsp
