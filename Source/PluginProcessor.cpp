#include "PluginProcessor.h"
#include "PluginEditor.h"

SythesizeAudioProcessor::SythesizeAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void SythesizeAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    activeSampleRateHz.store (sampleRate > 0.0 ? sampleRate : 0.0, std::memory_order_relaxed);
    synthEngine.prepare (sampleRate);
}

void SythesizeAudioProcessor::releaseResources()
{
    synthEngine.reset();
}

bool SythesizeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOutput = layouts.getMainOutputChannelSet();
    return mainOutput == juce::AudioChannelSet::mono()
        || mainOutput == juce::AudioChannelSet::stereo();
}

void SythesizeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Audio callback strictly delegates to the pre-allocated, lock-free synth engine.
    synthEngine.process (buffer, midiMessages);
}

juce::AudioProcessorEditor* SythesizeAudioProcessor::createEditor()
{
    return new SythesizeAudioProcessorEditor (*this);
}

double SythesizeAudioProcessor::getTailLengthSeconds() const
{
    return sythesize::dsp::SynthEngine::getTailLengthSeconds();
}

void SythesizeAudioProcessor::setCurrentProgram (int /*index*/)
{
}

const juce::String SythesizeAudioProcessor::getProgramName (int /*index*/)
{
    return "Default Sine";
}

void SythesizeAudioProcessor::changeProgramName (int /*index*/, const juce::String& /*newName*/)
{
}

void SythesizeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ignoreUnused (destData);
}

void SythesizeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::ignoreUnused (data, sizeInBytes);
}

int SythesizeAudioProcessor::getVoiceCount() const noexcept
{
    return sythesize::dsp::SynthEngine::getVoiceCount();
}

double SythesizeAudioProcessor::getActiveSampleRate() const noexcept
{
    return activeSampleRateHz.load (std::memory_order_relaxed);
}

SythesizeAudioProcessor::EnvelopeReadout SythesizeAudioProcessor::getDefaultEnvelopeReadout() const noexcept
{
    const auto spec = sythesize::dsp::SynthEngine::getDefaultEnvelopeSpec();
    return { spec.attackSeconds, spec.decaySeconds, spec.sustainLevel, spec.releaseSeconds };
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SythesizeAudioProcessor();
}
