#include "DSP/SynthEngine.h"
#include "DSP/SineVoice.h"

namespace sythesize::dsp
{

SynthEngine::SynthEngine()
{
    synth.clearSounds();
    synth.clearVoices();

    synth.addSound (new SineSound());

    for (int i = 0; i < kNumVoices; ++i)
        synth.addVoice (new SineVoice());

    synth.setNoteStealingEnabled (true);
}

void SynthEngine::prepare (double sampleRate)
{
    if (sampleRate > 0.0)
        synth.setCurrentPlaybackSampleRate (sampleRate);
}

void SynthEngine::reset()
{
    constexpr int kAllMidiChannels = 0;
    synth.allNotesOff (kAllMidiChannels, false);
}

void SynthEngine::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    buffer.clear();
    synth.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples());
}

EnvelopeSpec SynthEngine::getDefaultEnvelopeSpec() noexcept
{
    return {
        SineVoice::kDefaultAttackSeconds,
        SineVoice::kDefaultDecaySeconds,
        SineVoice::kDefaultSustainLevel,
        SineVoice::kDefaultReleaseSeconds
    };
}

double SynthEngine::getTailLengthSeconds() noexcept
{
    return static_cast<double> (SineVoice::kDefaultReleaseSeconds) + 0.03;
}

} // namespace sythesize::dsp
