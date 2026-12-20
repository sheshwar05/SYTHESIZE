#pragma once

#include <memory>
#include <vector>

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"
#include "UI/HardwareLookAndFeel.h"

/**
 * Interactive matte monochrome hardware UI for SYTHESIZE.
 * All audio parameters are bound via AudioProcessorValueTreeState attachments.
 * Prompt generation invokes PromptInterpreter via PluginProcessor on the message thread.
 */
class SythesizeAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SythesizeAudioProcessorEditor (SythesizeAudioProcessor& processor);
    ~SythesizeAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    struct KnobControl
    {
        juce::Slider slider;
        juce::Label  caption;
    };

    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    void initKnob (KnobControl& knob,
                   const juce::String& paramId,
                   const juce::String& labelText,
                   const juce::String& suffix,
                   bool bipolar = false);

    void initSelector (juce::ComboBox& box,
                       juce::Label& label,
                       const juce::String& paramId,
                       const juce::String& labelText);

    void placeKnob (KnobControl& knob, juce::Rectangle<int> cell, int textBoxH = 14);
    void placeSelector (juce::ComboBox& box, juce::Label& label, juce::Rectangle<int> cell);

    void rebuildChassisTexture();
    void triggerPromptGenerate();

    void drawHeader (juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawFooter (juce::Graphics& g, juce::Rectangle<int> bounds) const;
    void drawModuleFrame (juce::Graphics& g,
                          juce::Rectangle<int> bounds,
                          const juce::String& indexAndTitle,
                          const juce::String& badgeText,
                          bool badgeHighlighted) const;
    void drawFastener (juce::Graphics& g, float cx, float cy) const;

    SythesizeAudioProcessor&      audioProcessor;
    sythesize::ui::HardwareLookAndFeel lookAndFeel;
    juce::Image                   chassisTexture;

    // Cached panel bounds for crisp border/divider painting.
    juce::Rectangle<int> headerRect;
    juce::Rectangle<int> footerRect;
    juce::Rectangle<int> oscPanelRect;
    juce::Rectangle<int> filterPanelRect;
    juce::Rectangle<int> lfoPanelRect;
    juce::Rectangle<int> fxPanelRect;
    juce::Rectangle<int> promptPanelRect;
    juce::Rectangle<int> oscEnvDivider;
    std::vector<int>     fxDividerXs;

    // -------------------------------------------------------------------------
    // UI Controls (declared BEFORE attachments so attachments destroy first!)
    // -------------------------------------------------------------------------

    // Header Master
    KnobControl masterKnob;

    // 01 / Oscillator
    juce::ComboBox osc1WaveBox, osc2WaveBox, playModeBox;
    juce::Label    osc1WaveLbl, osc2WaveLbl, playModeLbl;
    KnobControl    oscMixKnob, osc2SemiKnob, unisonVoicesKnob, unisonDetuneKnob, stereoSpreadKnob, glideKnob;
    KnobControl    subKnob, noiseKnob;
    KnobControl    attackKnob, decayKnob, sustainKnob, releaseKnob;

    // 02 / Filter
    KnobControl cutoffKnob, resKnob, driveKnob, filterEnvAmtKnob;

    // 03 / LFO
    juce::ComboBox lfoWaveBox, lfoTargetBox;
    juce::Label    lfoWaveLbl, lfoTargetLbl;
    KnobControl    lfoRateKnob, lfoDepthKnob;

    // 04 / FX
    KnobControl fxDistortKnob, fxChorusKnob;
    KnobControl fxDelayTimeKnob, fxDelayFeedbackKnob, fxDelayMixKnob;
    KnobControl fxReverbSizeKnob, fxReverbMixKnob;

    // 05 / Prompt Input
    juce::TextEditor promptInput;
    juce::TextButton generateButton { "GENERATE" };
    juce::Label      promptStatusLabel;

    // APVTS Attachments
    std::vector<std::unique_ptr<SliderAttachment>>   sliderAttachments;
    std::vector<std::unique_ptr<ComboBoxAttachment>> comboAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SythesizeAudioProcessorEditor)
};
