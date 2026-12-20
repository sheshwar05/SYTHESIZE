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
 * analog drive, and shared ADSR amplitude/filter envelope.
 */
class SynthVoice final : public juce::SynthesiserVoice
{
public:
    static constexpr int   kMaxUnison        = 4;
    static constexpr float kVoiceHeadroom    = 0.24f;

    SynthVoice (const SynthParams* sharedParams,
                const float* sharedLfoValue,
                std::uint32_t seedOffset);

    bool canPlaySound (juce::SynthesiserSound* sound) override;
    void setCurrentPlaybackSampleRate (double newRate) override;

    void startNote (int midiNoteNumber,
                    float velocity,
                    juce::SynthesiserSound* sound,
                    int currentPitchWheelPosition) override;
    void stopNote (float velocity, bool allowTailOff) override;

    void pitchWheelMoved (int newPitchWheelValue) override;
    void controllerMoved (int controllerNumber, int newControllerValue) override;

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                          int startSample,
                          int numSamples) override;

private:
    float nextRandomSigned() noexcept;
    static float polyBlep (double t, double dt) noexcept;
    static float renderWaveform (int waveformIndex, double phase, double phaseInc) noexcept;
    void updateFilter (float envValue) noexcept;

    const SynthParams* params   = nullptr;
    const float*       lfoValue = nullptr;

    double sampleRateHz      = 44100.0;
    double baseFrequencyHz   = 440.0;
    double subPhase          = 0.0;
    float  noteVelocity      = 0.0f;
    float  pitchWheelSemis   = 0.0f;
    float  voiceDriftCents   = 0.0f;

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
