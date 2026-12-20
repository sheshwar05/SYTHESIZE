#pragma once

#include <atomic>

#include <juce_audio_processors/juce_audio_processors.h>

#include "DSP/SynthEngine.h"

/**
 * Main VST3 audio processor for SYTHESIZE.
 * Owns APVTS parameter state, caches lock-free raw parameter pointers for the
 * real-time audio callback, and delegates prompt interpretation off the audio thread.
 */
class SythesizeAudioProcessor final : public juce::AudioProcessor
{
public:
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

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }

    /** Message-thread only: interprets abstract sonic prompt and updates APVTS parameters. */
    juce::String applyPromptPatch (const juce::String& promptText);

    // Read-only telemetry for the editor.
    int          getVoiceCount() const noexcept;
    double       getActiveSampleRate() const noexcept;
    juce::String getLastPromptText() const { return lastPromptText; }
    juce::String getLastPromptSummary() const { return lastPromptSummary; }

private:
    sythesize::dsp::SynthParams snapshotParameters() const noexcept;

    juce::AudioProcessorValueTreeState apvts;
    sythesize::dsp::SynthEngine        synthEngine;
    std::atomic<double>                activeSampleRateHz { 0.0 };

    // Cached raw APVTS atomic pointers (zero string lookups in processBlock).
    struct RawParams
    {
        std::atomic<float>* osc1Wave        = nullptr;
        std::atomic<float>* osc2Wave        = nullptr;
        std::atomic<float>* oscMix          = nullptr;
        std::atomic<float>* osc2Semi        = nullptr;
        std::atomic<float>* unisonVoices    = nullptr;
        std::atomic<float>* unisonDetune    = nullptr;
        std::atomic<float>* stereoSpread    = nullptr;
        std::atomic<float>* subLevel        = nullptr;
        std::atomic<float>* noiseLevel      = nullptr;
        std::atomic<float>* playMode        = nullptr;
        std::atomic<float>* glideTime       = nullptr;
        std::atomic<float>* ampAttack       = nullptr;
        std::atomic<float>* ampDecay        = nullptr;
        std::atomic<float>* ampSustain      = nullptr;
        std::atomic<float>* ampRelease      = nullptr;
        std::atomic<float>* filterCutoff    = nullptr;
        std::atomic<float>* filterRes       = nullptr;
        std::atomic<float>* filterDrive     = nullptr;
        std::atomic<float>* filterEnvAmt    = nullptr;
        std::atomic<float>* lfoRate         = nullptr;
        std::atomic<float>* lfoDepth        = nullptr;
        std::atomic<float>* lfoTarget       = nullptr;
        std::atomic<float>* lfoWave         = nullptr;
        std::atomic<float>* fxDistort       = nullptr;
        std::atomic<float>* fxChorus        = nullptr;
        std::atomic<float>* fxDelayTime     = nullptr;
        std::atomic<float>* fxDelayFeedback = nullptr;
        std::atomic<float>* fxDelayMix      = nullptr;
        std::atomic<float>* fxReverbSize    = nullptr;
        std::atomic<float>* fxReverbMix     = nullptr;
        std::atomic<float>* masterGain      = nullptr;
    } rawParams;

    juce::String lastPromptText;
    juce::String lastPromptSummary { "READY // DESCRIBE TIMBRE, MOVEMENT, SPACE, OR TRANSIENTS" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SythesizeAudioProcessor)
};
