#include "DSP/SynthEngine.h"
#include "DSP/SynthParams.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace
{
using sythesize::dsp::PlayMode;
using sythesize::dsp::SynthEngine;
using sythesize::dsp::SynthParams;
using sythesize::dsp::Waveform;

constexpr double kSampleRate = 48000.0;
constexpr int    kBlockSize  = 128;

SynthParams makeCleanSineParams (PlayMode mode)
{
    SynthParams p;
    p.osc1Wave        = static_cast<int> (Waveform::Sine);
    p.osc2Wave        = static_cast<int> (Waveform::Sine);
    p.oscMix          = 0.0f;
    p.osc2Semi        = 0;
    p.unisonVoices    = 1;
    p.unisonDetune    = 0.0f;
    p.stereoSpread    = 0.0f;
    p.subLevel        = 0.0f;
    p.noiseLevel      = 0.0f;
    p.playMode        = static_cast<int> (mode);
    p.glideTime       = 0.0f;

    p.ampAttack       = 0.005f;
    p.ampDecay        = 0.050f;
    p.ampSustain      = 0.90f;
    p.ampRelease      = 0.060f;

    p.filterCutoff    = 14000.0f;
    p.filterRes       = 0.0f;
    p.filterDrive     = 0.0f;
    p.filterEnvAmt    = 0.0f;

    p.lfoRate         = 1.0f;
    p.lfoDepth        = 0.0f;

    p.fxDistort       = 0.0f;
    p.fxChorus        = 0.0f;
    p.fxDelayMix      = 0.0f;
    p.fxDelayFeedback = 0.0f;
    p.fxReverbMix     = 0.0f;

    p.masterGain      = 0.80f;
    return p;
}

void renderBlock (SynthEngine& engine,
                  juce::AudioBuffer<float>& out,
                  juce::MidiBuffer& midi,
                  int numSamples)
{
    out.setSize (2, numSamples, false, true, true);
    engine.process (out, midi);
}

void appendSamples (const juce::AudioBuffer<float>& src, std::vector<float>& dstL, std::vector<float>& dstR)
{
    const int n = src.getNumSamples();
    const float* l = src.getReadPointer (0);
    const float* r = src.getReadPointer (1);
    dstL.insert (dstL.end(), l, l + n);
    dstR.insert (dstR.end(), r, r + n);
}

void renderDuration (SynthEngine& engine,
                     int totalSamples,
                     std::vector<float>& captureL,
                     std::vector<float>& captureR)
{
    juce::AudioBuffer<float> block (2, kBlockSize);
    juce::MidiBuffer emptyMidi;

    int remaining = totalSamples;
    while (remaining > 0)
    {
        const int n = std::min (kBlockSize, remaining);
        block.setSize (2, n, false, true, true);
        engine.process (block, emptyMidi);
        appendSamples (block, captureL, captureR);
        remaining -= n;
    }
}

bool allFinite (const std::vector<float>& samples)
{
    for (float s : samples)
        if (! std::isfinite (s))
            return false;
    return true;
}

float computeRms (const std::vector<float>& samples, std::size_t start, std::size_t count)
{
    if (count == 0 || start >= samples.size())
        return 0.0f;
    const std::size_t end = std::min (samples.size(), start + count);
    double sumSq = 0.0;
    for (std::size_t i = start; i < end; ++i)
        sumSq += static_cast<double> (samples[i]) * static_cast<double> (samples[i]);
    return static_cast<float> (std::sqrt (sumSq / static_cast<double> (end - start)));
}

float computeMaxAbs (const std::vector<float>& samples, std::size_t start, std::size_t count)
{
    if (count == 0 || start >= samples.size())
        return 0.0f;
    const std::size_t end = std::min (samples.size(), start + count);
    float peak = 0.0f;
    for (std::size_t i = start; i < end; ++i)
        peak = std::max (peak, std::abs (samples[i]));
    return peak;
}

float computeMaxJump (const std::vector<float>& samples, std::size_t start, std::size_t count)
{
    if (count < 2 || start + 1 >= samples.size())
        return 0.0f;
    const std::size_t end = std::min (samples.size(), start + count);
    float maxDiff = 0.0f;
    for (std::size_t i = start + 1; i < end; ++i)
        maxDiff = std::max (maxDiff, std::abs (samples[i] - samples[i - 1]));
    return maxDiff;
}

double estimateFrequencyHz (const std::vector<float>& samples, std::size_t start, std::size_t count)
{
    if (count < 4 || start + 1 >= samples.size())
        return 0.0;
    const std::size_t end = std::min (samples.size(), start + count);

    std::size_t firstCross = 0;
    std::size_t lastCross  = 0;
    int crossings = 0;

    for (std::size_t i = start + 1; i < end; ++i)
    {
        if (samples[i - 1] <= 0.0f && samples[i] > 0.0f)
        {
            if (crossings == 0)
                firstCross = i;
            lastCross = i;
            ++crossings;
        }
    }

    if (crossings < 2 || lastCross <= firstCross)
        return 0.0;

    const double span = static_cast<double> (lastCross - firstCross);
    return static_cast<double> (crossings - 1) * kSampleRate / span;
}

bool require (bool condition, const std::string& label, const std::string& detail = {})
{
    if (! condition)
    {
        std::cerr << "[FAIL] " << label;
        if (! detail.empty())
            std::cerr << " (" << detail << ")";
        std::cerr << "\n";
        return false;
    }
    return true;
}

bool testPolyphonyAndVoiceStealing()
{
    bool ok = true;
    SynthEngine engine;
    auto params = makeCleanSineParams (PlayMode::Poly);
    params.ampAttack  = 0.002f;
    params.ampRelease = 0.080f;
    engine.updateParameters (params);
    engine.prepare (kSampleRate, kBlockSize);

    std::vector<float> capL, capR;
    juce::AudioBuffer<float> block (2, kBlockSize);

    // Trigger 20 simultaneous notes across 16 voices (forces 4 voice steals while active).
    juce::MidiBuffer noteOns;
    for (int i = 0; i < 20; ++i)
        noteOns.addEvent (juce::MidiMessage::noteOn (1, 48 + i, 0.85f), i * 6);

    renderBlock (engine, block, noteOns, kBlockSize);
    appendSamples (block, capL, capR);

    ok &= require (engine.getActiveVoiceCount() == SynthEngine::kNumVoices,
                   "Poly 20 notes clamps active voices to 16",
                   "active=" + std::to_string (engine.getActiveVoiceCount()));

    // Render 200 ms of overlapping voices + steal crossfade tails.
    renderDuration (engine, static_cast<int> (kSampleRate * 0.20), capL, capR);

    // Trigger another steal burst mid-sustain to exercise active-voice crossfades heavily.
    juce::MidiBuffer burst;
    for (int i = 0; i < 8; ++i)
        burst.addEvent (juce::MidiMessage::noteOn (1, 72 + i, 0.90f), i * 8);
    renderBlock (engine, block, burst, kBlockSize);
    appendSamples (block, capL, capR);
    renderDuration (engine, static_cast<int> (kSampleRate * 0.10), capL, capR);

    // Release all notes and drain release tail.
    juce::MidiBuffer noteOffs;
    for (int i = 0; i < 20; ++i)
        noteOffs.addEvent (juce::MidiMessage::noteOff (1, 48 + i), 0);
    for (int i = 0; i < 8; ++i)
        noteOffs.addEvent (juce::MidiMessage::noteOff (1, 72 + i), 0);
    renderBlock (engine, block, noteOffs, kBlockSize);
    appendSamples (block, capL, capR);
    renderDuration (engine, static_cast<int> (kSampleRate * 0.20), capL, capR);

    const float rms     = computeRms (capL, 0, static_cast<std::size_t> (kSampleRate * 0.20));
    const float maxJump = std::max (computeMaxJump (capL, 0, capL.size()),
                                    computeMaxJump (capR, 0, capR.size()));

    ok &= require (allFinite (capL) && allFinite (capR), "Poly/Steal outputs finite samples");
    ok &= require (rms > 0.02f, "Poly/Steal renders audible signal", "rms=" + std::to_string (rms));
    ok &= require (maxJump < 0.20f, "Poly/Steal avoids large click jumps", "maxJump=" + std::to_string (maxJump));
    ok &= require (engine.getActiveVoiceCount() == 0, "Poly voices return to 0 after release",
                   "active=" + std::to_string (engine.getActiveVoiceCount()));

    if (ok)
        std::cout << "[PASS] testPolyphonyAndVoiceStealing (maxJump=" << maxJump << ")\n";
    return ok;
}

bool testMonoAndLegatoLastNotePriority()
{
    bool ok = true;

    // 1. Mono last-note priority + return to previous note + final release.
    {
        SynthEngine engine;
        auto params = makeCleanSineParams (PlayMode::Mono);
        params.ampAttack  = 0.005f;
        params.ampRelease = 0.050f;
        engine.updateParameters (params);
        engine.prepare (kSampleRate, kBlockSize);

        std::vector<float> capL, capR;
        juce::AudioBuffer<float> block (2, kBlockSize);

        juce::MidiBuffer m1;
        m1.addEvent (juce::MidiMessage::noteOn (1, 60, 0.85f), 0); // C4 (261.6 Hz)
        renderBlock (engine, block, m1, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.12), capL, capR);
        const std::size_t c4Start = capL.size() - static_cast<std::size_t> (kSampleRate * 0.08);
        const double fC4 = estimateFrequencyHz (capL, c4Start, static_cast<std::size_t> (kSampleRate * 0.08));

        juce::MidiBuffer m2;
        m2.addEvent (juce::MidiMessage::noteOn (1, 64, 0.85f), 0); // E4 (329.6 Hz)
        renderBlock (engine, block, m2, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.12), capL, capR);
        const std::size_t e4Start = capL.size() - static_cast<std::size_t> (kSampleRate * 0.08);
        const double fE4 = estimateFrequencyHz (capL, e4Start, static_cast<std::size_t> (kSampleRate * 0.08));

        juce::MidiBuffer m3;
        m3.addEvent (juce::MidiMessage::noteOff (1, 64), 0); // Release E4 -> return to C4
        renderBlock (engine, block, m3, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.12), capL, capR);
        const std::size_t retStart = capL.size() - static_cast<std::size_t> (kSampleRate * 0.08);
        const double fRet = estimateFrequencyHz (capL, retStart, static_cast<std::size_t> (kSampleRate * 0.08));

        juce::MidiBuffer m4;
        m4.addEvent (juce::MidiMessage::noteOff (1, 60), 0); // Final release
        renderBlock (engine, block, m4, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.18), capL, capR);
        const float tailRms = computeRms (capL, capL.size() - static_cast<std::size_t> (kSampleRate * 0.04),
                                          static_cast<std::size_t> (kSampleRate * 0.04));

        ok &= require (allFinite (capL) && allFinite (capR), "Mono outputs finite samples");
        ok &= require (std::abs (fC4 - 261.63) < 12.0, "Mono plays C4", "freq=" + std::to_string (fC4));
        ok &= require (std::abs (fE4 - 329.63) < 12.0, "Mono switches to latest held note E4", "freq=" + std::to_string (fE4));
        ok &= require (std::abs (fRet - 261.63) < 12.0, "Mono returns to previous held note C4", "freq=" + std::to_string (fRet));
        ok &= require (tailRms < 0.002f, "Mono releases to silence on final note off", "tailRms=" + std::to_string (tailRms));
    }

    // 2. Legato overlapping note must NOT retrigger amplitude envelope.
    {
        SynthEngine engine;
        auto params = makeCleanSineParams (PlayMode::Legato);
        params.ampAttack  = 0.120f; // Long attack makes any unwanted retrigger obvious.
        params.ampDecay   = 0.050f;
        params.ampSustain = 0.90f;
        params.ampRelease = 0.050f;
        engine.updateParameters (params);
        engine.prepare (kSampleRate, kBlockSize);

        std::vector<float> capL, capR;
        juce::AudioBuffer<float> block (2, kBlockSize);

        juce::MidiBuffer on1;
        on1.addEvent (juce::MidiMessage::noteOn (1, 60, 0.90f), 0); // C4
        renderBlock (engine, block, on1, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.30), capL, capR);

        const std::size_t preLen = static_cast<std::size_t> (kSampleRate * 0.04);
        const float sustainRms   = computeRms (capL, capL.size() - preLen, preLen);

        const std::size_t transPos = capL.size();
        juce::MidiBuffer on2;
        on2.addEvent (juce::MidiMessage::noteOn (1, 67, 0.90f), 0); // G4 (392.0 Hz)
        renderBlock (engine, block, on2, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.10), capL, capR);

        const std::size_t earlyLen = static_cast<std::size_t> (kSampleRate * 0.025);
        const float earlyRms       = computeRms (capL, transPos, earlyLen);
        const double fG4           = estimateFrequencyHz (capL, transPos + earlyLen, static_cast<std::size_t> (kSampleRate * 0.06));

        ok &= require (allFinite (capL) && allFinite (capR), "Legato outputs finite samples");
        ok &= require (sustainRms > 0.05f, "Legato reached sustain", "sustainRms=" + std::to_string (sustainRms));
        ok &= require (earlyRms > sustainRms * 0.70f,
                       "Legato did not retrigger envelope on overlap",
                       "earlyRms=" + std::to_string (earlyRms) + " sustainRms=" + std::to_string (sustainRms));
        ok &= require (std::abs (fG4 - 392.0) < 15.0, "Legato switched pitch to G4", "freq=" + std::to_string (fG4));
        ok &= require (computeMaxJump (capL, transPos - 16, 256) < 0.05f,
                       "Legato transition is click-free");
    }

    if (ok)
        std::cout << "[PASS] testMonoAndLegatoLastNotePriority\n";
    return ok;
}

bool testPortamentoMonotonicGlide()
{
    bool ok = true;
    SynthEngine engine;
    auto params = makeCleanSineParams (PlayMode::Mono);
    params.glideTime  = 0.22f;
    params.ampAttack  = 0.005f;
    params.ampRelease = 0.050f;
    engine.updateParameters (params);
    engine.prepare (kSampleRate, kBlockSize);

    std::vector<float> capL, capR;
    juce::AudioBuffer<float> block (2, kBlockSize);

    // Hold C3 (130.8 Hz) first.
    juce::MidiBuffer onLow;
    onLow.addEvent (juce::MidiMessage::noteOn (1, 48, 0.85f), 0);
    renderBlock (engine, block, onLow, kBlockSize);
    appendSamples (block, capL, capR);
    renderDuration (engine, static_cast<int> (kSampleRate * 0.12), capL, capR);

    // Trigger C5 (523.3 Hz) overlapping to glide upward across 2 octaves.
    const std::size_t glideStart = capL.size();
    juce::MidiBuffer onHigh;
    onHigh.addEvent (juce::MidiMessage::noteOn (1, 72, 0.85f), 0);
    renderBlock (engine, block, onHigh, kBlockSize);
    appendSamples (block, capL, capR);
    renderDuration (engine, static_cast<int> (kSampleRate * 0.30), capL, capR);

    const std::size_t win = static_cast<std::size_t> (kSampleRate * 0.030);
    std::vector<double> freqs;
    for (std::size_t i = 0; i < 8; ++i)
        freqs.push_back (estimateFrequencyHz (capL, glideStart + i * win, win));

    ok &= require (allFinite (capL) && allFinite (capR), "Portamento outputs finite samples");
    ok &= require (freqs[0] > 110.0 && freqs[0] < 320.0, "Portamento starts gliding from low pitch",
                   "f0=" + std::to_string (freqs[0]));
    ok &= require (freqs[2] > freqs[0] && freqs[2] < 490.0, "Portamento passes smoothly through mid-range",
                   "f2=" + std::to_string (freqs[2]));
    ok &= require (freqs.back() > 475.0 && freqs.back() < 565.0, "Portamento converges to C5 (523 Hz)",
                   "fEnd=" + std::to_string (freqs.back()));

    for (std::size_t i = 1; i < freqs.size(); ++i)
    {
        ok &= require (freqs[i] >= freqs[i - 1] - 4.0,
                       "Portamento rises monotonically",
                       "step " + std::to_string (i) + ": " + std::to_string (freqs[i - 1]) + " -> " + std::to_string (freqs[i]));
    }

    if (ok)
        std::cout << "[PASS] testPortamentoMonotonicGlide (f0=" << freqs.front()
                  << "Hz -> fEnd=" << freqs.back() << "Hz)\n";
    return ok;
}

bool testSustainPedalCC64()
{
    bool ok = true;

    for (PlayMode mode : { PlayMode::Poly, PlayMode::Mono, PlayMode::Legato })
    {
        SynthEngine engine;
        auto params = makeCleanSineParams (mode);
        params.ampAttack  = 0.005f;
        params.ampRelease = 0.050f;
        engine.updateParameters (params);
        engine.prepare (kSampleRate, kBlockSize);

        std::vector<float> capL, capR;
        juce::AudioBuffer<float> block (2, kBlockSize);

        // Press CC64 sustain pedal and play C4.
        juce::MidiBuffer m1;
        m1.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
        m1.addEvent (juce::MidiMessage::noteOn (1, 60, 0.85f), 16);
        renderBlock (engine, block, m1, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.08), capL, capR);

        // Release key while CC64 is held; note must stay sounding well past release time.
        juce::MidiBuffer m2;
        m2.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
        renderBlock (engine, block, m2, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.20), capL, capR);

        const std::size_t win = static_cast<std::size_t> (kSampleRate * 0.04);
        const float heldRms = computeRms (capL, capL.size() - win, win);

        // Release CC64 pedal; note must now release cleanly to silence.
        juce::MidiBuffer m3;
        m3.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), 0);
        renderBlock (engine, block, m3, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.22), capL, capR);

        const float releasedRms = computeRms (capL, capL.size() - win, win);
        const std::string tag = (mode == PlayMode::Poly) ? "Poly"
                              : (mode == PlayMode::Mono) ? "Mono" : "Legato";

        ok &= require (allFinite (capL) && allFinite (capR), tag + " CC64 finite");
        ok &= require (heldRms > 0.05f, tag + " CC64 defers release while down", "heldRms=" + std::to_string (heldRms));
        ok &= require (releasedRms < 0.002f, tag + " CC64 releases after pedal up", "releasedRms=" + std::to_string (releasedRms));
    }

    // Mono/Legato: releasing upper note while lower note is physically held returns to lower note under CC64.
    {
        SynthEngine engine;
        auto params = makeCleanSineParams (PlayMode::Legato);
        params.ampAttack  = 0.005f;
        params.ampRelease = 0.050f;
        engine.updateParameters (params);
        engine.prepare (kSampleRate, kBlockSize);

        std::vector<float> capL, capR;
        juce::AudioBuffer<float> block (2, kBlockSize);

        juce::MidiBuffer m1;
        m1.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
        m1.addEvent (juce::MidiMessage::noteOn (1, 60, 0.85f), 0); // C4 held
        renderBlock (engine, block, m1, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.08), capL, capR);

        juce::MidiBuffer m2;
        m2.addEvent (juce::MidiMessage::noteOn (1, 67, 0.85f), 0); // G4 pressed
        renderBlock (engine, block, m2, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.08), capL, capR);

        juce::MidiBuffer m3;
        m3.addEvent (juce::MidiMessage::noteOff (1, 67), 0); // G4 released, C4 still physically held
        renderBlock (engine, block, m3, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.10), capL, capR);

        const std::size_t win = static_cast<std::size_t> (kSampleRate * 0.06);
        const double fReturn = estimateFrequencyHz (capL, capL.size() - win, win);

        juce::MidiBuffer m4;
        m4.addEvent (juce::MidiMessage::noteOff (1, 60), 0); // C4 released while CC64 still down
        renderBlock (engine, block, m4, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.16), capL, capR);
        const float stillHeldRms = computeRms (capL, capL.size() - static_cast<std::size_t> (kSampleRate * 0.04),
                                               static_cast<std::size_t> (kSampleRate * 0.04));

        juce::MidiBuffer m5;
        m5.addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), 0); // Pedal up -> release
        renderBlock (engine, block, m5, kBlockSize);
        appendSamples (block, capL, capR);
        renderDuration (engine, static_cast<int> (kSampleRate * 0.22), capL, capR);
        const float finalRms = computeRms (capL, capL.size() - static_cast<std::size_t> (kSampleRate * 0.04),
                                           static_cast<std::size_t> (kSampleRate * 0.04));

        ok &= require (std::abs (fReturn - 261.63) < 12.0,
                       "Legato+CC64 returns to physically held C4",
                       "freq=" + std::to_string (fReturn));
        ok &= require (stillHeldRms > 0.05f, "Legato+CC64 sustains after final key release");
        ok &= require (finalRms < 0.002f, "Legato+CC64 releases cleanly on pedal up");
    }

    if (ok)
        std::cout << "[PASS] testSustainPedalCC64\n";
    return ok;
}

bool testSampleAccurateMidiOffsets()
{
    bool ok = true;
    SynthEngine engine;
    auto params = makeCleanSineParams (PlayMode::Poly);
    params.ampAttack = 0.001f;
    engine.updateParameters (params);
    engine.prepare (kSampleRate, 512);

    juce::AudioBuffer<float> block (2, 512);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 69, 0.90f), 256); // Mid-block note on

    renderBlock (engine, block, midi, 512);

    std::vector<float> capL, capR;
    appendSamples (block, capL, capR);

    const float preMax  = computeMaxAbs (capL, 0, 256);
    const float postMax = computeMaxAbs (capL, 256, 256);

    ok &= require (allFinite (capL) && allFinite (capR), "Sample-accurate block finite");
    ok &= require (preMax < 1e-6f, "Samples before MIDI offset remain silent", "preMax=" + std::to_string (preMax));
    ok &= require (postMax > 0.01f, "Samples at/after MIDI offset contain audio", "postMax=" + std::to_string (postMax));

    if (ok)
        std::cout << "[PASS] testSampleAccurateMidiOffsets (preMax=" << preMax
                  << ", postMax=" << postMax << ")\n";
    return ok;
}

} // namespace

int main()
{
    std::cout << "Running SYTHESIZE M1A DSP tests...\n";

    bool allPassed = true;
    allPassed &= testPolyphonyAndVoiceStealing();
    allPassed &= testMonoAndLegatoLastNotePriority();
    allPassed &= testPortamentoMonotonicGlide();
    allPassed &= testSustainPedalCC64();
    allPassed &= testSampleAccurateMidiOffsets();

    if (! allPassed)
    {
        std::cerr << "One or more DSP tests FAILED.\n";
        return EXIT_FAILURE;
    }

    std::cout << "All SYTHESIZE M1A DSP tests PASSED.\n";
    return EXIT_SUCCESS;
}
