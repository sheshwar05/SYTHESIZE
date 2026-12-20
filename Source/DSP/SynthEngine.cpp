#include "DSP/SynthEngine.h"
#include "DSP/SynthVoice.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace sythesize::dsp
{

SynthEngine::SynthEngine()
{
    synth.clearSounds();
    synth.clearVoices();

    synth.addSound (new SynthSound());

    for (int i = 0; i < kNumVoices; ++i)
    {
        auto* voice = new SynthVoice (&activeParams, &currentLfoValue, static_cast<std::uint32_t> (i + 1));
        synth.addVoice (voice);
        voices[static_cast<std::size_t> (i)] = voice;
    }

    synth.setNoteStealingEnabled (true);
    voiceStartOrder.fill (0);
    voiceSustained.fill (false);
    monoNoteStack.fill (-1);
    monoNoteVel.fill (0.0f);
    physicallyHeldNotes.fill (false);
    sustainedNotes.fill (false);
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
    currentPlayMode    = activeParams.playMode;
}

void SynthEngine::reset()
{
    for (int i = 0; i < kNumVoices; ++i)
    {
        auto* v = voices[static_cast<std::size_t> (i)];
        if (v != nullptr)
            v->forceSilence();
        voiceStartOrder[static_cast<std::size_t> (i)] = 0;
        voiceSustained[static_cast<std::size_t> (i)]  = false;
    }

    monoNoteStack.fill (-1);
    monoNoteVel.fill (0.0f);
    monoNoteCount = 0;
    physicallyHeldNotes.fill (false);
    sustainedNotes.fill (false);
    sustainPedalDown  = false;
    currentPitchWheel = 8192;
    lastPlayedFreqHz  = 0.0;

    chorus.reset();
    delayL.reset();
    delayR.reset();
    reverb.reset();
    delayLpStateL = 0.0f;
    delayLpStateR = 0.0f;
}

void SynthEngine::updateParameters (const SynthParams& newParams) noexcept
{
    if (newParams.playMode != currentPlayMode)
        handleModeChange (newParams.playMode);

    activeParams = newParams;
}

void SynthEngine::handleModeChange (int newMode) noexcept
{
    const auto prev = static_cast<PlayMode> (currentPlayMode);
    const auto next = static_cast<PlayMode> (newMode);
    currentPlayMode = newMode;

    if (prev == PlayMode::Poly && (next == PlayMode::Mono || next == PlayMode::Legato))
    {
        // Gracefully release extra poly voices without clicks.
        for (int i = 1; i < kNumVoices; ++i)
        {
            const auto idx = static_cast<std::size_t> (i);
            if (voices[idx] != nullptr && voices[idx]->isNoteActive())
                voices[idx]->stopNote (0.0f, true);
            voiceSustained[idx] = false;
        }
        monoNoteCount = 0;
    }
    else if ((prev == PlayMode::Mono || prev == PlayMode::Legato) && next == PlayMode::Poly)
    {
        monoNoteCount = 0;
        monoNoteStack.fill (-1);
        monoNoteVel.fill (0.0f);
    }
}

int SynthEngine::getActiveVoiceCount() const noexcept
{
    int count = 0;
    for (int i = 0; i < kNumVoices; ++i)
    {
        const auto* v = voices[static_cast<std::size_t> (i)];
        if (v != nullptr && v->isNoteActive())
            ++count;
    }
    return count;
}

void SynthEngine::pushMonoNote (int midiNote, float velocity) noexcept
{
    removeMonoNote (midiNote);

    if (monoNoteCount >= kNoteStackCap)
    {
        // Drop oldest note to preserve last-note priority within fixed capacity.
        for (int i = 1; i < kNoteStackCap; ++i)
        {
            const auto dst = static_cast<std::size_t> (i - 1);
            const auto src = static_cast<std::size_t> (i);
            monoNoteStack[dst] = monoNoteStack[src];
            monoNoteVel[dst]   = monoNoteVel[src];
        }
        monoNoteCount = kNoteStackCap - 1;
    }

    const auto top = static_cast<std::size_t> (monoNoteCount);
    monoNoteStack[top] = midiNote;
    monoNoteVel[top]   = velocity;
    ++monoNoteCount;
}

void SynthEngine::removeMonoNote (int midiNote) noexcept
{
    for (int i = 0; i < monoNoteCount; ++i)
    {
        if (monoNoteStack[static_cast<std::size_t> (i)] == midiNote)
        {
            for (int j = i + 1; j < monoNoteCount; ++j)
            {
                const auto dst = static_cast<std::size_t> (j - 1);
                const auto src = static_cast<std::size_t> (j);
                monoNoteStack[dst] = monoNoteStack[src];
                monoNoteVel[dst]   = monoNoteVel[src];
            }
            --monoNoteCount;
            monoNoteStack[static_cast<std::size_t> (monoNoteCount)] = -1;
            monoNoteVel[static_cast<std::size_t> (monoNoteCount)]   = 0.0f;
            return;
        }
    }
}

int SynthEngine::findHighestStackIndexWithHeldNote() const noexcept
{
    for (int i = monoNoteCount - 1; i >= 0; --i)
    {
        const int note = monoNoteStack[static_cast<std::size_t> (i)];
        if (note >= 0 && note < 128 && physicallyHeldNotes[static_cast<std::size_t> (note)])
            return i;
    }
    return -1;
}

int SynthEngine::allocatePolyVoice (int midiNote) noexcept
{
    // 1. Reuse voice already playing this exact note.
    for (int i = 0; i < kNumVoices; ++i)
    {
        const auto* v = voices[static_cast<std::size_t> (i)];
        if (v != nullptr && v->isNoteActive() && v->getActiveNoteNumber() == midiNote)
            return i;
    }

    // 2. First completely idle voice (not playing and not draining a steal tail).
    for (int i = 0; i < kNumVoices; ++i)
    {
        const auto* v = voices[static_cast<std::size_t> (i)];
        if (v != nullptr && ! v->isPlayingOrFading())
            return i;
    }

    // 3. Any voice with no active note (only finishing a fade tail).
    for (int i = 0; i < kNumVoices; ++i)
    {
        const auto* v = voices[static_cast<std::size_t> (i)];
        if (v != nullptr && ! v->isNoteActive())
            return i;
    }

    // 4. Steal quietest releasing voice.
    int   bestReleaseIdx = -1;
    float lowestEnv      = std::numeric_limits<float>::max();
    for (int i = 0; i < kNumVoices; ++i)
    {
        const auto* v = voices[static_cast<std::size_t> (i)];
        if (v != nullptr && v->isReleasing())
        {
            const float env = v->getCurrentEnvelopeLevel();
            if (env < lowestEnv)
            {
                lowestEnv      = env;
                bestReleaseIdx = i;
            }
        }
    }
    if (bestReleaseIdx >= 0)
        return bestReleaseIdx;

    // 5. Fallback: steal oldest active voice (with smooth crossfade tail in SynthVoice).
    int           oldestIdx   = 0;
    std::uint64_t oldestOrder = std::numeric_limits<std::uint64_t>::max();
    for (int i = 0; i < kNumVoices; ++i)
    {
        const auto order = voiceStartOrder[static_cast<std::size_t> (i)];
        if (order < oldestOrder)
        {
            oldestOrder = order;
            oldestIdx   = i;
        }
    }
    return oldestIdx;
}

void SynthEngine::handleNoteOn (int midiNote, float velocity) noexcept
{
    if (midiNote < 0 || midiNote >= 128)
        return;

    if (velocity <= 0.0f)
    {
        handleNoteOff (midiNote);
        return;
    }

    const auto noteIdx = static_cast<std::size_t> (midiNote);
    physicallyHeldNotes[noteIdx] = true;
    sustainedNotes[noteIdx]      = false;

    const auto mode = static_cast<PlayMode> (activeParams.playMode);

    if (mode == PlayMode::Poly)
    {
        const int voiceIdx = allocatePolyVoice (midiNote);
        const auto idx     = static_cast<std::size_t> (voiceIdx);
        auto* voice        = voices[idx];
        if (voice == nullptr)
            return;

        voiceStartOrder[idx] = ++noteOrderCounter;
        voiceSustained[idx]  = false;

        if (activeParams.glideTime > 0.0005f && lastPlayedFreqHz > 10.0)
            voice->setGlideStartFrequency (lastPlayedFreqHz);

        voice->startNote (midiNote, velocity, nullptr, currentPitchWheel, true);
        lastPlayedFreqHz = juce::MidiMessage::getMidiNoteInHertz (midiNote);
        return;
    }

    // Mono / Legato mode uses dedicated voice slot 0.
    auto* monoVoice = voices[0];
    if (monoVoice == nullptr)
        return;

    const bool hadHeldNote       = (monoNoteCount > 0);
    const bool voiceSounding     = monoVoice->isNoteActive() && ! monoVoice->isReleasing();
    const bool sustainBridge     = sustainPedalDown && monoVoice->isNoteActive();
    const bool retriggerEnvelope = (mode == PlayMode::Mono)
                                || ! (hadHeldNote && (voiceSounding || sustainBridge))
                                || ! voiceSounding;

    pushMonoNote (midiNote, velocity);
    voiceStartOrder[0] = ++noteOrderCounter;
    voiceSustained[0]  = false;

    if (activeParams.glideTime > 0.0005f)
    {
        if (! monoVoice->isNoteActive() && lastPlayedFreqHz > 10.0)
            monoVoice->setGlideStartFrequency (lastPlayedFreqHz);
    }

    monoVoice->startNote (midiNote, velocity, nullptr, currentPitchWheel, retriggerEnvelope);
    lastPlayedFreqHz = juce::MidiMessage::getMidiNoteInHertz (midiNote);
}

void SynthEngine::handleNoteOff (int midiNote) noexcept
{
    if (midiNote < 0 || midiNote >= 128)
        return;

    const auto noteIdx = static_cast<std::size_t> (midiNote);
    physicallyHeldNotes[noteIdx] = false;

    const auto mode = static_cast<PlayMode> (activeParams.playMode);

    if (mode == PlayMode::Poly)
    {
        for (int i = 0; i < kNumVoices; ++i)
        {
            const auto idx = static_cast<std::size_t> (i);
            auto* v        = voices[idx];
            if (v != nullptr && v->isNoteActive() && v->getActiveNoteNumber() == midiNote)
            {
                if (sustainPedalDown)
                {
                    sustainedNotes[noteIdx] = true;
                    voiceSustained[idx]     = true;
                }
                else
                {
                    voiceSustained[idx] = false;
                    v->stopNote (0.0f, true);
                }
            }
        }
        return;
    }

    // Mono / Legato mode
    auto* monoVoice = voices[0];
    if (monoVoice == nullptr)
        return;

    const int prevTopNote = monoNoteCount > 0 ? monoNoteStack[static_cast<std::size_t> (monoNoteCount - 1)] : -1;

    if (sustainPedalDown)
    {
        sustainedNotes[noteIdx] = true;

        // If another key is still physically held, let last-note priority return to it.
        // Otherwise keep the latest sustained note sounding until CC64 releases.
        const int heldIdx = findHighestStackIndexWithHeldNote();
        if (heldIdx >= 0)
        {
            removeMonoNote (midiNote);
            const int newTopIdx = findHighestStackIndexWithHeldNote();
            if (newTopIdx >= 0)
            {
                const int   returnNote = monoNoteStack[static_cast<std::size_t> (newTopIdx)];
                const float returnVel  = monoNoteVel[static_cast<std::size_t> (newTopIdx)];
                if (returnNote != prevTopNote || monoVoice->getActiveNoteNumber() != returnNote)
                {
                    const bool retrigger = (mode == PlayMode::Mono);
                    monoVoice->startNote (returnNote, returnVel, nullptr, currentPitchWheel, retrigger);
                    lastPlayedFreqHz = juce::MidiMessage::getMidiNoteInHertz (returnNote);
                }
            }
        }
        else
        {
            voiceSustained[0] = true;
        }
        return;
    }

    removeMonoNote (midiNote);

    if (monoNoteCount == 0)
    {
        voiceSustained[0] = false;
        monoVoice->stopNote (0.0f, true);
        return;
    }

    // Return to previous held note only if the released note was the active top note.
    const int newTopNote = monoNoteStack[static_cast<std::size_t> (monoNoteCount - 1)];
    const float newTopVel = monoNoteVel[static_cast<std::size_t> (monoNoteCount - 1)];
    if (midiNote == prevTopNote && monoVoice->getActiveNoteNumber() != newTopNote)
    {
        const bool retrigger = (mode == PlayMode::Mono);
        monoVoice->startNote (newTopNote, newTopVel, nullptr, currentPitchWheel, retrigger);
        lastPlayedFreqHz = juce::MidiMessage::getMidiNoteInHertz (newTopNote);
    }
}

void SynthEngine::handleSustainPedal (bool isDown) noexcept
{
    if (isDown == sustainPedalDown)
        return;

    sustainPedalDown = isDown;

    if (isDown)
        return;

    const auto mode = static_cast<PlayMode> (activeParams.playMode);

    if (mode == PlayMode::Poly)
    {
        for (int i = 0; i < kNumVoices; ++i)
        {
            const auto idx = static_cast<std::size_t> (i);
            auto* v        = voices[idx];
            if (v != nullptr && voiceSustained[idx] && v->isNoteActive())
                v->stopNote (0.0f, true);
            voiceSustained[idx] = false;
        }
        sustainedNotes.fill (false);
        return;
    }

    // Mono / Legato: prune notes that are no longer physically held.
    int writeIdx = 0;
    for (int readIdx = 0; readIdx < monoNoteCount; ++readIdx)
    {
        const int note = monoNoteStack[static_cast<std::size_t> (readIdx)];
        if (note >= 0 && note < 128 && physicallyHeldNotes[static_cast<std::size_t> (note)])
        {
            monoNoteStack[static_cast<std::size_t> (writeIdx)] = note;
            monoNoteVel[static_cast<std::size_t> (writeIdx)]   = monoNoteVel[static_cast<std::size_t> (readIdx)];
            ++writeIdx;
        }
    }
    for (int i = writeIdx; i < kNoteStackCap; ++i)
    {
        monoNoteStack[static_cast<std::size_t> (i)] = -1;
        monoNoteVel[static_cast<std::size_t> (i)]   = 0.0f;
    }
    monoNoteCount = writeIdx;
    sustainedNotes.fill (false);
    voiceSustained[0] = false;

    auto* monoVoice = voices[0];
    if (monoVoice == nullptr)
        return;

    if (monoNoteCount == 0)
    {
        if (monoVoice->isNoteActive())
            monoVoice->stopNote (0.0f, true);
    }
    else
    {
        const int   topNote = monoNoteStack[static_cast<std::size_t> (monoNoteCount - 1)];
        const float topVel  = monoNoteVel[static_cast<std::size_t> (monoNoteCount - 1)];
        if (monoVoice->getActiveNoteNumber() != topNote)
        {
            const bool retrigger = (mode == PlayMode::Mono);
            monoVoice->startNote (topNote, topVel, nullptr, currentPitchWheel, retrigger);
            lastPlayedFreqHz = juce::MidiMessage::getMidiNoteInHertz (topNote);
        }
    }
}

void SynthEngine::handleAllNotesOff (bool allowTailOff) noexcept
{
    monoNoteStack.fill (-1);
    monoNoteVel.fill (0.0f);
    monoNoteCount = 0;
    physicallyHeldNotes.fill (false);
    sustainedNotes.fill (false);
    sustainPedalDown = false;

    for (int i = 0; i < kNumVoices; ++i)
    {
        const auto idx = static_cast<std::size_t> (i);
        auto* v        = voices[idx];
        voiceSustained[idx] = false;
        if (v != nullptr)
        {
            if (allowTailOff)
                v->stopNote (0.0f, true);
            else
                v->forceSilence();
        }
    }
}

void SynthEngine::handleMidiMessage (const juce::MidiMessage& msg) noexcept
{
    if (msg.isNoteOn())
    {
        handleNoteOn (msg.getNoteNumber(), msg.getFloatVelocity());
    }
    else if (msg.isNoteOff())
    {
        handleNoteOff (msg.getNoteNumber());
    }
    else if (msg.isController())
    {
        const int cc    = msg.getControllerNumber();
        const int value = msg.getControllerValue();
        if (cc == 64)
            handleSustainPedal (value >= 64);
        else if (cc == 120)
            handleAllNotesOff (false);
        else if (cc == 123)
            handleAllNotesOff (true);
    }
    else if (msg.isPitchWheel())
    {
        currentPitchWheel = msg.getPitchWheelValue();
        for (int i = 0; i < kNumVoices; ++i)
        {
            auto* v = voices[static_cast<std::size_t> (i)];
            if (v != nullptr)
                v->pitchWheelMoved (currentPitchWheel);
        }
    }
    else if (msg.isAllNotesOff())
    {
        handleAllNotesOff (true);
    }
    else if (msg.isAllSoundOff())
    {
        handleAllNotesOff (false);
    }
}

float SynthEngine::advanceLfo (int numSamples) noexcept
{
    const double rate = static_cast<double> (juce::jlimit (0.05f, 18.0f, activeParams.lfoRate));
    const double prevPhase = lfoPhase;

    lfoPhase += rate * static_cast<double> (numSamples) / sampleRateHz;
    if (lfoPhase >= 1.0)
    {
        lfoPhase -= std::floor (lfoPhase);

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

void SynthEngine::renderVoices (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) noexcept
{
    for (int i = 0; i < kNumVoices; ++i)
    {
        auto* v = voices[static_cast<std::size_t> (i)];
        if (v != nullptr && v->isPlayingOrFading())
            v->renderNextBlock (buffer, startSample, numSamples);
    }
}

void SynthEngine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    const int totalSamples = buffer.getNumSamples();
    buffer.clear();

    if (totalSamples <= 0)
        return;

    // Sample-accurate MIDI dispatch sliced strictly at event offsets and LFO sub-block boundaries.
    constexpr int kSubBlockSize = 32;
    int sampleOffset   = 0;
    auto midiIt        = midiMessages.cbegin();
    const auto midiEnd = midiMessages.cend();

    while (sampleOffset < totalSamples)
    {
        while (midiIt != midiEnd)
        {
            const auto metadata = *midiIt;
            const int eventPos  = juce::jlimit (0, totalSamples - 1, metadata.samplePosition);
            if (eventPos > sampleOffset)
                break;

            handleMidiMessage (metadata.getMessage());
            ++midiIt;
        }

        int nextBoundary = std::min (totalSamples, sampleOffset + kSubBlockSize);
        if (midiIt != midiEnd)
        {
            const int nextEventPos = juce::jlimit (0, totalSamples - 1, (*midiIt).samplePosition);
            nextBoundary = std::min (nextBoundary, nextEventPos);
        }

        const int chunk = nextBoundary - sampleOffset;
        if (chunk > 0)
        {
            currentLfoValue = advanceLfo (chunk);
            renderVoices (buffer, sampleOffset, chunk);
            sampleOffset += chunk;
        }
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
    const float delayMix       = juce::jlimit (0.0f, 1.0f, activeParams.fxDelayMix);
    const float delayFdbk      = juce::jlimit (0.0f, 0.85f, activeParams.fxDelayFeedback);
    const float targetDelaySec = juce::jlimit (0.02f, 0.90f, activeParams.fxDelayTime);
    const float maxDelaySec    = 1.0f;

    const float timeSmoothCoeff = 0.0015f;
    const float lpCoeff         = 0.42f;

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
        juce::Reverb::Parameters revParams;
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

            if (std::abs (sample) > 0.85f)
                sample = std::tanh (sample);

            buffer.setSample (ch, i, sample);
        }
    }
}

} // namespace sythesize::dsp
