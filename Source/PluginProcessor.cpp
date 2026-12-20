#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include "PromptInterpreter.h"

namespace
{
float loadOr (const std::atomic<float>* ptr, float fallback) noexcept
{
    return ptr != nullptr ? ptr->load (std::memory_order_relaxed) : fallback;
}
} // namespace

SythesizeAudioProcessor::SythesizeAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SYTHESIZE_STATE", sythesize::params::createParameterLayout())
{
    namespace p = sythesize::params;

    rawParams.osc1Wave        = apvts.getRawParameterValue (p::kOsc1Wave);
    rawParams.osc2Wave        = apvts.getRawParameterValue (p::kOsc2Wave);
    rawParams.oscMix          = apvts.getRawParameterValue (p::kOscMix);
    rawParams.osc2Semi        = apvts.getRawParameterValue (p::kOsc2Semi);
    rawParams.unisonVoices    = apvts.getRawParameterValue (p::kUnisonVoices);
    rawParams.unisonDetune    = apvts.getRawParameterValue (p::kUnisonDetune);
    rawParams.stereoSpread    = apvts.getRawParameterValue (p::kStereoSpread);
    rawParams.subLevel        = apvts.getRawParameterValue (p::kSubLevel);
    rawParams.noiseLevel      = apvts.getRawParameterValue (p::kNoiseLevel);
    rawParams.playMode        = apvts.getRawParameterValue (p::kPlayMode);
    rawParams.glideTime       = apvts.getRawParameterValue (p::kGlideTime);

    rawParams.ampAttack       = apvts.getRawParameterValue (p::kAmpAttack);
    rawParams.ampDecay        = apvts.getRawParameterValue (p::kAmpDecay);
    rawParams.ampSustain      = apvts.getRawParameterValue (p::kAmpSustain);
    rawParams.ampRelease      = apvts.getRawParameterValue (p::kAmpRelease);

    rawParams.filterCutoff    = apvts.getRawParameterValue (p::kFilterCutoff);
    rawParams.filterRes       = apvts.getRawParameterValue (p::kFilterRes);
    rawParams.filterDrive     = apvts.getRawParameterValue (p::kFilterDrive);
    rawParams.filterEnvAmt    = apvts.getRawParameterValue (p::kFilterEnvAmt);

    rawParams.lfoRate         = apvts.getRawParameterValue (p::kLfoRate);
    rawParams.lfoDepth        = apvts.getRawParameterValue (p::kLfoDepth);
    rawParams.lfoTarget       = apvts.getRawParameterValue (p::kLfoTarget);
    rawParams.lfoWave         = apvts.getRawParameterValue (p::kLfoWave);

    rawParams.fxDistort       = apvts.getRawParameterValue (p::kFxDistort);
    rawParams.fxChorus        = apvts.getRawParameterValue (p::kFxChorus);
    rawParams.fxDelayTime     = apvts.getRawParameterValue (p::kFxDelayTime);
    rawParams.fxDelayFeedback = apvts.getRawParameterValue (p::kFxDelayFeedback);
    rawParams.fxDelayMix      = apvts.getRawParameterValue (p::kFxDelayMix);
    rawParams.fxReverbSize    = apvts.getRawParameterValue (p::kFxReverbSize);
    rawParams.fxReverbMix     = apvts.getRawParameterValue (p::kFxReverbMix);

    rawParams.masterGain      = apvts.getRawParameterValue (p::kMasterGain);
}

sythesize::dsp::SynthParams SythesizeAudioProcessor::snapshotParameters() const noexcept
{
    sythesize::dsp::SynthParams s;

    s.osc1Wave        = static_cast<int> (loadOr (rawParams.osc1Wave, 1.0f));
    s.osc2Wave        = static_cast<int> (loadOr (rawParams.osc2Wave, 0.0f));
    s.oscMix          = loadOr (rawParams.oscMix, 0.35f);
    s.osc2Semi        = static_cast<int> (loadOr (rawParams.osc2Semi, 0.0f));
    s.unisonVoices    = static_cast<int> (loadOr (rawParams.unisonVoices, 2.0f));
    s.unisonDetune    = loadOr (rawParams.unisonDetune, 12.0f);
    s.stereoSpread    = loadOr (rawParams.stereoSpread, 0.45f);
    s.subLevel        = loadOr (rawParams.subLevel, 0.20f);
    s.noiseLevel      = loadOr (rawParams.noiseLevel, 0.04f);
    s.playMode        = static_cast<int> (loadOr (rawParams.playMode, 0.0f));
    s.glideTime       = loadOr (rawParams.glideTime, 0.0f);

    s.ampAttack       = loadOr (rawParams.ampAttack, 0.015f);
    s.ampDecay        = loadOr (rawParams.ampDecay, 0.28f);
    s.ampSustain      = loadOr (rawParams.ampSustain, 0.68f);
    s.ampRelease      = loadOr (rawParams.ampRelease, 0.38f);

    s.filterCutoff    = loadOr (rawParams.filterCutoff, 3800.0f);
    s.filterRes       = loadOr (rawParams.filterRes, 0.18f);
    s.filterDrive     = loadOr (rawParams.filterDrive, 0.12f);
    s.filterEnvAmt    = loadOr (rawParams.filterEnvAmt, 0.35f);

    s.lfoRate         = loadOr (rawParams.lfoRate, 1.20f);
    s.lfoDepth        = loadOr (rawParams.lfoDepth, 0.18f);
    s.lfoTarget       = static_cast<int> (loadOr (rawParams.lfoTarget, 0.0f));
    s.lfoWave         = static_cast<int> (loadOr (rawParams.lfoWave, 0.0f));

    s.fxDistort       = loadOr (rawParams.fxDistort, 0.08f);
    s.fxChorus        = loadOr (rawParams.fxChorus, 0.22f);
    s.fxDelayTime     = loadOr (rawParams.fxDelayTime, 0.32f);
    s.fxDelayFeedback = loadOr (rawParams.fxDelayFeedback, 0.28f);
    s.fxDelayMix      = loadOr (rawParams.fxDelayMix, 0.16f);
    s.fxReverbSize    = loadOr (rawParams.fxReverbSize, 0.45f);
    s.fxReverbMix     = loadOr (rawParams.fxReverbMix, 0.18f);

    s.masterGain      = loadOr (rawParams.masterGain, 0.78f);

    return s;
}

void SythesizeAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    activeSampleRateHz.store (sampleRate > 0.0 ? sampleRate : 0.0, std::memory_order_relaxed);
    synthEngine.updateParameters (snapshotParameters());
    synthEngine.prepare (sampleRate, samplesPerBlock);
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

    synthEngine.updateParameters (snapshotParameters());
    synthEngine.process (buffer, midiMessages);
}

juce::AudioProcessorEditor* SythesizeAudioProcessor::createEditor()
{
    return new SythesizeAudioProcessorEditor (*this);
}

double SythesizeAudioProcessor::getTailLengthSeconds() const
{
    return 6.0;
}

void SythesizeAudioProcessor::setCurrentProgram (int /*index*/)
{
}

const juce::String SythesizeAudioProcessor::getProgramName (int /*index*/)
{
    return "Default";
}

void SythesizeAudioProcessor::changeProgramName (int /*index*/, const juce::String& /*newName*/)
{
}

void SythesizeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml != nullptr)
    {
        xml->setAttribute ("lastPrompt", lastPromptText);
        xml->setAttribute ("lastSummary", lastPromptSummary);
        copyXmlToBinary (*xml, destData);
    }
}

void SythesizeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        lastPromptText    = xml->getStringAttribute ("lastPrompt");
        lastPromptSummary = xml->getStringAttribute ("lastSummary", lastPromptSummary);
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }
}

juce::String SythesizeAudioProcessor::applyPromptPatch (const juce::String& promptText)
{
    lastPromptText = promptText.trim();
    const auto result = sythesize::PromptInterpreter::interpret (lastPromptText);

    if (! result.valid)
    {
        lastPromptSummary = result.summary;
        return lastPromptSummary;
    }

    for (const auto& assignment : result.assignments)
    {
        if (assignment.paramId == nullptr)
            continue;

        if (auto* param = apvts.getParameter (assignment.paramId))
        {
            const float normalized = juce::jlimit (0.0f, 1.0f, param->convertTo0to1 (assignment.value));
            param->beginChangeGesture();
            param->setValueNotifyingHost (normalized);
            param->endChangeGesture();
        }
    }

    lastPromptSummary = result.summary;
    return lastPromptSummary;
}

int SythesizeAudioProcessor::getVoiceCount() const noexcept
{
    return sythesize::dsp::SynthEngine::getVoiceCount();
}

double SythesizeAudioProcessor::getActiveSampleRate() const noexcept
{
    return activeSampleRateHz.load (std::memory_order_relaxed);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SythesizeAudioProcessor();
}
