#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace sythesize::dsp
{

/** Read-only snapshot of the default per-voice envelope timings. */
struct EnvelopeSpec
{
    float attackSeconds  = 0.0f;
    float decaySeconds   = 0.0f;
    float sustainLevel   = 0.0f;
    float releaseSeconds = 0.0f;
};

/**
 * Self-contained polyphonic synthesis engine.
 * Intentionally decoupled from UI components and future prompt-interpretation logic.
 */
class SynthEngine final
{
public:
    static constexpr int kNumVoices = 8;

    SynthEngine();

    void prepare (double sampleRate);
    void reset();

    /** Real-time safe: clears buffer and renders active voices with MIDI events. */
    void process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages);

    static constexpr int getVoiceCount() noexcept { return kNumVoices; }
    static EnvelopeSpec  getDefaultEnvelopeSpec() noexcept;
    static double        getTailLengthSeconds() noexcept;

private:
    juce::Synthesiser synth;
};

} // namespace sythesize::dsp
