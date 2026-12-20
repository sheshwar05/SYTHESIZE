#pragma once

#include <cstdint>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include "DSP/SynthParams.h"

namespace sythesize::dsp
{

/**
 * Self-contained polyphonic synthesis engine and global stereo FX rack.
 * Strictly separated from UI, APVTS, and PromptInterpreter logic.
 */
class SynthEngine final
{
public:
    static constexpr int kNumVoices = 8;

    SynthEngine();

    void prepare (double sampleRate, int maxBlockSize);
    void reset();

    void updateParameters (const SynthParams& newParams) noexcept;

    /** Real-time safe: clears buffer, renders voices, and applies stereo FX. */
    void process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages);

    static constexpr int getVoiceCount() noexcept { return kNumVoices; }

private:
    float advanceLfo (int numSamples) noexcept;
    void processFxChain (juce::AudioBuffer<float>& buffer) noexcept;

    SynthParams activeParams;
    float       currentLfoValue = 0.0f;

    juce::Synthesiser synth;

    double sampleRateHz = 44100.0;

    // Global LFO state
    double        lfoPhase      = 0.0;
    float         driftTarget   = 0.0f;
    float         driftCurrent  = 0.0f;
    std::uint32_t lfoRngState   = 0x9e3779b9u;

    // Global FX state
    juce::dsp::Chorus<float> chorus;
    juce::Reverb             reverb;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayL { 96000 };
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayR { 96000 };

    float smoothedDelayTime  = 0.32f;
    float smoothedMasterGain = 0.78f;
    float delayLpStateL      = 0.0f;
    float delayLpStateR      = 0.0f;
};

} // namespace sythesize::dsp
