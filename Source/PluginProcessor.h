#pragma once

#include <atomic>

#include <juce_audio_processors/juce_audio_processors.h>

#include "DSP/SynthEngine.h"

/**
 * Main VST3 audio processor for SYTHESIZE.
 * Bridges host MIDI/audio callbacks to the isolated DSP engine and provides
 * lightweight read-only metadata to the editor.
 */
class SythesizeAudioProcessor final : public juce::AudioProcessor
{
public:
    struct EnvelopeReadout
    {
        float attackSeconds  = 0.0f;
        float decaySeconds   = 0.0f;
        float sustainLevel   = 0.0f;
        float releaseSeconds = 0.0f;
    };

    SythesizeAudioProcessor();
    ~SythesizeAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Read-only engine snapshots for the UI (lock-free, safe from message thread).
    int             getVoiceCount() const noexcept;
    double          getActiveSampleRate() const noexcept;
    EnvelopeReadout getDefaultEnvelopeReadout() const noexcept;

private:
    sythesize::dsp::SynthEngine synthEngine;
    std::atomic<double>         activeSampleRateHz { 0.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SythesizeAudioProcessor)
};
