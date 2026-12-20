#pragma once

#include <array>
#include <cstdint>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include "DSP/SynthParams.h"

namespace sythesize::dsp
{

class SynthSound final : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int /*midiNoteNumber*/) override { return true; }
    bool appliesToChannel (int /*midiChannel*/) override { return true; }
};

/**
 * Polyphonic multi-layer analog-modeled voice:
 * Dual PolyBLEP oscillators with up to 4 unison layers, stereo spread,
 * sub-oscillator, air/noise generator, per-voice stereo TPT low-pass filter,
 * analog drive, exponential portamento glide, legato transition support,
 * and click-free linear crossfade tail on voice steal.
 */
class SynthVoice final : public juce::SynthesiserVoice
{
public:
    static constexpr int   kMaxUnison         = 4;
    static constexpr float kVoiceHeadroom     = 0.20f;
    static constexpr double kStealFadeSeconds = 0.004;
    static constexpr double kNoteFadeInSeconds = 0.002;

    SynthVoice (const SynthParams* sharedParams,
                const float* sharedLfoValue,
                std::uint32_t seedOffset);

    bool canPlaySound (juce::SynthesiserSound* sound) override;
    void setCurrentPlaybackSampleRate (double newRate) override;

    void startNote (int midiNoteNumber,
                    float velocity,
                    juce::SynthesiserSound* sound,
                    int currentPitchWheelPosition) override;

    void startNote (int midiNoteNumber,
                    float velocity,
                    juce::SynthesiserSound* sound,
                    int currentPitchWheelPosition,
                    bool retriggerEnv);

    void stopNote (float velocity, bool allowTailOff) override;

    void pitchWheelMoved (int newPitchWheelValue) override;
    void controllerMoved (int controllerNumber, int newControllerValue) override;

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                          int startSample,
                          int numSamples) override;

    /** Seeds the glide starting frequency for the next note-on transition. */
    void setGlideStartFrequency (double freqHz) noexcept;

    /** Immediate hard reset used only during non-playing engine reset. */
    void forceSilence() noexcept;

    int   getActiveNoteNumber() const noexcept      { return activeMidiNote; }
    bool  isPlayingOrFading() const noexcept        { return voiceActive || stealTailRemaining > 0; }
    bool  isNoteActive() const noexcept             { return voiceActive; }
    bool  isReleasing() const noexcept              { return releasing; }
    float getCurrentEnvelopeLevel() const noexcept  { return lastEnvValue; }
    double getCurrentFrequencyHz() const noexcept   { return currentFreqHz; }

private:
    float nextRandomSigned() noexcept;
    static float polyBlep (double t, double dt) noexcept;
    static float renderWaveform (int waveformIndex, double phase, double phaseInc) noexcept;
    void updateFilter (float envValue) noexcept;
    void armStealCrossfade() noexcept;
    void deactivateNote() noexcept;

    const SynthParams* params   = nullptr;
    const float*       lfoValue = nullptr;

    double sampleRateHz    = 44100.0;
    double currentFreqHz   = 440.0;
    double targetFreqHz    = 440.0;
    double currentLogFreq  = 6.0867747; // log(440.0)
    double targetLogFreq   = 6.0867747;
    bool   glideActive     = false;
    bool   glideSeeded     = false;

    double subPhase        = 0.0;
    float  noteVelocity    = 0.0f;
    float  targetVelocity  = 0.0f;
    float  pitchWheelSemis = 0.0f;
    float  voiceDriftCents = 0.0f;

    int    activeMidiNote  = -1;
    bool   voiceActive     = false;
    bool   releasing       = false;
    float  lastEnvValue    = 0.0f;

    // Click-free voice-steal micro-fadeout + short fade-in state.
    int    stealFadeTotal       = 176;
    int    stealTailRemaining   = 0;
    int    newNoteFadeTotal     = 88;
    int    newNoteFadeRemaining = 0;
    float  stealTailL           = 0.0f;
    float  stealTailR           = 0.0f;
    float  lastOutL             = 0.0f;
    float  lastOutR             = 0.0f;

    std::array<double, kMaxUnison> osc1Phase {};
    std::array<double, kMaxUnison> osc2Phase {};

    juce::ADSR             ampAdsr;
    juce::ADSR::Parameters adsrParams;

    juce::dsp::StateVariableTPTFilter<float> filterL;
    juce::dsp::StateVariableTPTFilter<float> filterR;

    float smoothedCutoff = 3800.0f;
    int   controlCounter = 0;

    std::uint32_t rngState = 0x13579bdfu;
};

} // namespace sythesize::dsp
