#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"

/**
 * Studio hardware-inspired UI shell for SYTHESIZE.
 * Contains no interactive stubs; module slots are reserved for future milestones.
 */
class SythesizeAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SythesizeAudioProcessorEditor (SythesizeAudioProcessor& processor);
    ~SythesizeAudioProcessorEditor() override = default;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void rebuildChassisTexture();

    void drawHeader (juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawFooter (juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawModuleFrame (juce::Graphics& g,
                          juce::Rectangle<int> bounds,
                          const juce::String& indexAndTitle,
                          const juce::String& badgeText,
                          bool badgeHighlighted) const;
    void drawOscillatorBay (juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawReservedBay (juce::Graphics& g,
                          juce::Rectangle<int> bounds,
                          const juce::String& indexAndTitle) const;
    void drawEngineSpecBay (juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawPromptShell (juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawFastener (juce::Graphics& g, float cx, float cy) const;

    SythesizeAudioProcessor& audioProcessor;
    juce::Image              chassisTexture;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SythesizeAudioProcessorEditor)
};
