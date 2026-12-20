#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace sythesize::dsp
{

/** Minimal sound descriptor accepted by SineVoice across all MIDI notes and channels. */
class SineSound final : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int /*midiNoteNumber*/) override { return true; }
    bool appliesToChannel (int /*midiChannel*/) override { return true; }
};

/** Single polyphonic sine-wave voice with a per-voice ADSR envelope. */
class SineVoice final : public juce::SynthesiserVoice
{
public:
    static constexpr float kDefaultAttackSeconds  = 0.008f;
    static constexpr float kDefaultDecaySeconds   = 0.120f;
    static constexpr float kDefaultSustainLevel   = 0.700f;
    static constexpr float kDefaultReleaseSeconds = 0.220f;
    static constexpr float kVoiceHeadroomGain     = 0.180f;

    SineVoice();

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
    double sampleRateHz   = 44100.0;
    double currentPhase   = 0.0;
    double phaseIncrement = 0.0;
    float  noteGain       = 0.0f;

    juce::ADSR             adsr;
    juce::ADSR::Parameters adsrParams;
};

} // namespace sythesize::dsp
