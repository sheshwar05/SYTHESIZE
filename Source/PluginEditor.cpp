#include "PluginEditor.h"
#include "Parameters.h"

#include <cmath>
#include <cstdint>

namespace
{
constexpr int kEditorWidth  = 1040;
constexpr int kEditorHeight = 650;

constexpr int kOuterPad     = 18;
constexpr int kGutter       = 10;
constexpr int kHeaderHeight = 66;
constexpr int kFooterHeight = 30;
constexpr int kBayHeaderH   = 26;

namespace p = sythesize::params;
namespace pal = sythesize::ui::palette;
} // namespace

SythesizeAudioProcessorEditor::SythesizeAudioProcessorEditor (SythesizeAudioProcessor& processor)
    : AudioProcessorEditor (&processor),
      audioProcessor (processor)
{
    setLookAndFeel (&lookAndFeel);

    // Master
    initKnob (masterKnob, p::kMasterGain, "MASTER", "");

    // 01 / Oscillator
    initSelector (osc1WaveBox, osc1WaveLbl, p::kOsc1Wave, "OSC 1");
    initSelector (osc2WaveBox, osc2WaveLbl, p::kOsc2Wave, "OSC 2");
    initSelector (playModeBox, playModeLbl, p::kPlayMode, "MODE");
    initKnob (oscMixKnob,       p::kOscMix,       "MIX",     "");
    initKnob (osc2SemiKnob,     p::kOsc2Semi,     "OSC2 ST", " st", true);
    initKnob (unisonVoicesKnob, p::kUnisonVoices, "UNISON",  " v");
    initKnob (unisonDetuneKnob, p::kUnisonDetune, "DETUNE",  " ct");
    initKnob (stereoSpreadKnob, p::kStereoSpread, "SPREAD",  "");
    initKnob (glideKnob,        p::kGlideTime,    "GLIDE",   " s");
    initKnob (subKnob,          p::kSubLevel,     "SUB",     "");
    initKnob (noiseKnob,        p::kNoiseLevel,   "NOISE",   "");

    initKnob (attackKnob,       p::kAmpAttack,    "ATTACK",  " s");
    initKnob (decayKnob,        p::kAmpDecay,     "DECAY",   " s");
    initKnob (sustainKnob,      p::kAmpSustain,   "SUSTAIN", "");
    initKnob (releaseKnob,      p::kAmpRelease,   "RELEASE", " s");

    // 02 / Filter
    initKnob (cutoffKnob,       p::kFilterCutoff, "CUTOFF",  " Hz");
    initKnob (resKnob,          p::kFilterRes,    "RESO",    "");
    initKnob (driveKnob,        p::kFilterDrive,  "DRIVE",   "");
    initKnob (filterEnvAmtKnob, p::kFilterEnvAmt, "ENV AMT", "", true);

    // 03 / LFO
    initSelector (lfoWaveBox,   lfoWaveLbl,   p::kLfoWave,   "WAVE");
    initSelector (lfoTargetBox, lfoTargetLbl, p::kLfoTarget, "TARGET");
    initKnob (lfoRateKnob,      p::kLfoRate,  "RATE",  " Hz");
    initKnob (lfoDepthKnob,     p::kLfoDepth, "DEPTH", "");

    // 04 / FX
    initKnob (fxDistortKnob,       p::kFxDistort,       "DRIVE", "");
    initKnob (fxChorusKnob,        p::kFxChorus,        "WIDTH", "");
    initKnob (fxDelayTimeKnob,     p::kFxDelayTime,     "TIME",  " s");
    initKnob (fxDelayFeedbackKnob, p::kFxDelayFeedback, "FDBK",  "");
    initKnob (fxDelayMixKnob,      p::kFxDelayMix,      "MIX",   "");
    initKnob (fxReverbSizeKnob,    p::kFxReverbSize,    "SIZE",  "");
    initKnob (fxReverbMixKnob,     p::kFxReverbMix,     "MIX",   "");

    // Crisp custom display formatting on key knobs.
    auto percentFormatter = [] (double val)
    {
        return juce::String (static_cast<int> (std::lround (val * 100.0))) + "%";
    };

    for (auto* k : { &oscMixKnob, &stereoSpreadKnob, &subKnob, &noiseKnob, &sustainKnob,
                     &resKnob, &driveKnob, &lfoDepthKnob, &fxDistortKnob, &fxChorusKnob,
                     &fxDelayFeedbackKnob, &fxDelayMixKnob, &fxReverbSizeKnob, &fxReverbMixKnob,
                     &masterKnob })
    {
        k->slider.textFromValueFunction = percentFormatter;
        k->slider.updateText();
    }

    filterEnvAmtKnob.slider.textFromValueFunction = [] (double val)
    {
        const int pct = static_cast<int> (std::lround (val * 100.0));
        return (pct > 0 ? "+" : "") + juce::String (pct) + "%";
    };
    filterEnvAmtKnob.slider.updateText();

    cutoffKnob.slider.textFromValueFunction = [] (double val)
    {
        if (val >= 1000.0)
            return juce::String (val / 1000.0, 2) + " kHz";
        return juce::String (static_cast<int> (std::lround (val))) + " Hz";
    };
    cutoffKnob.slider.updateText();

    unisonVoicesKnob.slider.textFromValueFunction = [] (double val)
    {
        return juce::String (static_cast<int> (std::lround (val))) + " v";
    };
    unisonVoicesKnob.slider.updateText();

    osc2SemiKnob.slider.textFromValueFunction = [] (double val)
    {
        const int st = static_cast<int> (std::lround (val));
        return (st > 0 ? "+" : "") + juce::String (st) + " st";
    };
    osc2SemiKnob.slider.updateText();

    // 05 / Prompt Input
    promptInput.setFont (sythesize::ui::makeMonoFont (11.0f));
    promptInput.setMultiLine (false);
    promptInput.setReturnKeyStartsNewLine (false);
    promptInput.setScrollbarsShown (false);
    promptInput.setIndents (10, 0);
    promptInput.setTextToShowWhenEmpty (
        "Describe sound: warmth, darkness, density, stereo width, drift, transients, space...",
        pal::kTextMuted);
    promptInput.setText (audioProcessor.getLastPromptText(), juce::dontSendNotification);
    promptInput.onReturnKey = [this]() { triggerPromptGenerate(); };
    addAndMakeVisible (promptInput);

    generateButton.onClick = [this]() { triggerPromptGenerate(); };
    addAndMakeVisible (generateButton);

    promptStatusLabel.setFont (sythesize::ui::makeMonoFont (10.0f));
    promptStatusLabel.setColour (juce::Label::textColourId, pal::kTextSecondary);
    promptStatusLabel.setJustificationType (juce::Justification::centredLeft);
    promptStatusLabel.setText ("> " + audioProcessor.getLastPromptSummary(), juce::dontSendNotification);
    addAndMakeVisible (promptStatusLabel);

    setSize (kEditorWidth, kEditorHeight);
    setResizable (false, false);
}

SythesizeAudioProcessorEditor::~SythesizeAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void SythesizeAudioProcessorEditor::initKnob (KnobControl& knob,
                                              const juce::String& paramId,
                                              const juce::String& labelText,
                                              const juce::String& suffix,
                                              bool bipolar)
{
    knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 14);
    knob.slider.setTextValueSuffix (suffix);
    knob.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                     juce::MathConstants<float>::pi * 2.75f,
                                     true);

    if (bipolar)
        knob.slider.getProperties().set ("bipolar", true);

    if (auto* param = audioProcessor.getAPVTS().getParameter (paramId))
        knob.slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));

    addAndMakeVisible (knob.slider);

    knob.caption.setText (labelText, juce::dontSendNotification);
    knob.caption.setFont (sythesize::ui::makeMonoFont (9.0f, juce::Font::bold));
    knob.caption.setColour (juce::Label::textColourId, pal::kTextSecondary);
    knob.caption.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (knob.caption);

    sliderAttachments.push_back (
        std::make_unique<SliderAttachment> (audioProcessor.getAPVTS(), paramId, knob.slider));
}

void SythesizeAudioProcessorEditor::initSelector (juce::ComboBox& box,
                                                  juce::Label& label,
                                                  const juce::String& paramId,
                                                  const juce::String& labelText)
{
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (audioProcessor.getAPVTS().getParameter (paramId)))
        box.addItemList (choice->choices, 1);

    box.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (box);

    label.setText (labelText, juce::dontSendNotification);
    label.setFont (sythesize::ui::makeMonoFont (9.0f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, pal::kTextMuted);
    label.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (label);

    comboAttachments.push_back (
        std::make_unique<ComboBoxAttachment> (audioProcessor.getAPVTS(), paramId, box));
}

void SythesizeAudioProcessorEditor::placeKnob (KnobControl& knob, juce::Rectangle<int> cell, int textBoxH)
{
    auto area = cell.reduced (2, 2);
    knob.caption.setBounds (area.removeFromTop (13));
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, area.getWidth(), textBoxH);
    knob.slider.setBounds (area);
}

void SythesizeAudioProcessorEditor::placeSelector (juce::ComboBox& box,
                                                   juce::Label& label,
                                                   juce::Rectangle<int> cell)
{
    auto area = cell;
    label.setBounds (area.removeFromTop (12));
    box.setBounds (area.removeFromTop (22));
}

void SythesizeAudioProcessorEditor::triggerPromptGenerate()
{
    const juce::String summary = audioProcessor.applyPromptPatch (promptInput.getText());
    promptStatusLabel.setText ("> " + summary, juce::dontSendNotification);
    promptInput.giveAwayKeyboardFocus();
}

void SythesizeAudioProcessorEditor::rebuildChassisTexture()
{
    const int width  = getWidth();
    const int height = getHeight();

    if (width <= 0 || height <= 0)
        return;

    chassisTexture = juce::Image (juce::Image::ARGB, width, height, true);
    juce::Graphics tg (chassisTexture);

    tg.fillAll (pal::kChassisBg);

    std::uint32_t rngState = 0x53595448u;
    auto nextFloat = [&rngState]() -> float
    {
        rngState = rngState * 1664525u + 1013904223u;
        return static_cast<float> ((rngState >> 8) & 0x00ffffffu) / 16777215.0f;
    };

    for (int y = 0; y < height; ++y)
    {
        const float n = nextFloat();
        if (n > 0.5f)
            tg.setColour (juce::Colours::white.withAlpha (0.004f + (n - 0.5f) * 0.020f));
        else
            tg.setColour (juce::Colours::black.withAlpha (0.010f + (0.5f - n) * 0.032f));

        tg.drawHorizontalLine (y, 0.0f, static_cast<float> (width));
    }
}

void SythesizeAudioProcessorEditor::resized()
{
    rebuildChassisTexture();

    auto area = getLocalBounds();
    headerRect = area.removeFromTop (kHeaderHeight);
    footerRect = area.removeFromBottom (kFooterHeight);

    // Header master knob (compact right side before MIDI badge).
    auto headerInner = headerRect.reduced (34, 4);
    headerInner.removeFromRight (114); // Space reserved for MIDI READY badge drawn in paint().
    headerInner.removeFromRight (12);
    placeKnob (masterKnob, headerInner.removeFromRight (66), 12);

    // Content grid.
    auto content = area.reduced (kOuterPad, 14);

    auto row1 = content.removeFromTop (232);
    content.removeFromTop (kGutter);
    auto row2 = content.removeFromTop (152);
    content.removeFromTop (kGutter);
    const auto row3 = content;

    // Row 1: 01 Oscillator (576) | 02 Filter (224) | 03 LFO (184)
    oscPanelRect = row1.removeFromLeft (576);
    row1.removeFromLeft (kGutter);
    filterPanelRect = row1.removeFromLeft (224);
    row1.removeFromLeft (kGutter);
    lfoPanelRect = row1;

    // Layout 01 / OSCILLATOR
    {
        auto body = oscPanelRect.withTrimmedTop (kBayHeaderH).reduced (10, 8);
        auto topStrip = body.removeFromTop (38);
        const int selW = 108;
        placeSelector (osc1WaveBox, osc1WaveLbl, topStrip.removeFromLeft (selW));
        topStrip.removeFromLeft (10);
        placeSelector (osc2WaveBox, osc2WaveLbl, topStrip.removeFromLeft (selW));
        topStrip.removeFromLeft (12);
        placeSelector (playModeBox, playModeLbl, topStrip.removeFromLeft (96));

        // Upper row: 6 balanced knobs (MIX, OSC2 ST, UNISON, DETUNE, SPREAD, GLIDE)
        auto upperRow = body.removeFromTop (76);
        body.removeFromTop (4);
        auto lowerRow = body;

        const int w6Upper = upperRow.getWidth() / 6;
        placeKnob (oscMixKnob,       upperRow.removeFromLeft (w6Upper));
        placeKnob (osc2SemiKnob,     upperRow.removeFromLeft (w6Upper));
        placeKnob (unisonVoicesKnob, upperRow.removeFromLeft (w6Upper));
        placeKnob (unisonDetuneKnob, upperRow.removeFromLeft (w6Upper));
        placeKnob (stereoSpreadKnob, upperRow.removeFromLeft (w6Upper));
        placeKnob (glideKnob,        upperRow);

        // Lower row: SUB, NOISE | divider | ATTACK, DECAY, SUSTAIN, RELEASE
        const int w6 = (lowerRow.getWidth() - 14) / 6;
        placeKnob (subKnob,   lowerRow.removeFromLeft (w6));
        placeKnob (noiseKnob, lowerRow.removeFromLeft (w6));

        auto divCol = lowerRow.removeFromLeft (14);
        oscEnvDivider = juce::Rectangle<int> (divCol.getCentreX(), divCol.getY() + 6, 1, divCol.getHeight() - 12);

        placeKnob (attackKnob,  lowerRow.removeFromLeft (w6));
        placeKnob (decayKnob,   lowerRow.removeFromLeft (w6));
        placeKnob (sustainKnob, lowerRow.removeFromLeft (w6));
        placeKnob (releaseKnob, lowerRow);
    }

    // Layout 02 / FILTER (2 x 2 grid)
    {
        auto body = filterPanelRect.withTrimmedTop (kBayHeaderH).reduced (10, 12);
        const int rowH = body.getHeight() / 2;
        auto topR = body.removeFromTop (rowH);
        auto botR = body;

        const int cw = topR.getWidth() / 2;
        placeKnob (cutoffKnob,       topR.removeFromLeft (cw));
        placeKnob (resKnob,          topR);
        placeKnob (driveKnob,        botR.removeFromLeft (cw));
        placeKnob (filterEnvAmtKnob, botR);
    }

    // Layout 03 / LFO
    {
        auto body = lfoPanelRect.withTrimmedTop (kBayHeaderH).reduced (10, 10);
        placeSelector (lfoWaveBox,   lfoWaveLbl,   body.removeFromTop (38));
        body.removeFromTop (6);
        placeSelector (lfoTargetBox, lfoTargetLbl, body.removeFromTop (38));
        body.removeFromTop (8);

        const int cw = body.getWidth() / 2;
        placeKnob (lfoRateKnob,  body.removeFromLeft (cw));
        placeKnob (lfoDepthKnob, body);
    }

    // Row 2: 04 / FX
    fxPanelRect = row2;
    fxDividerXs.clear();
    {
        auto body = fxPanelRect.withTrimmedTop (kBayHeaderH).reduced (10, 22);
        const int unitW = body.getWidth() / 7;

        auto distArea   = body.removeFromLeft (unitW);
        fxDividerXs.push_back (body.getX());
        auto chorusArea = body.removeFromLeft (unitW);
        fxDividerXs.push_back (body.getX());
        auto delayArea  = body.removeFromLeft (unitW * 3);
        fxDividerXs.push_back (body.getX());
        auto revArea    = body;

        placeKnob (fxDistortKnob, distArea.reduced (6, 0));
        placeKnob (fxChorusKnob,  chorusArea.reduced (6, 0));

        const int dw = delayArea.getWidth() / 3;
        placeKnob (fxDelayTimeKnob,     delayArea.removeFromLeft (dw).reduced (4, 0));
        placeKnob (fxDelayFeedbackKnob, delayArea.removeFromLeft (dw).reduced (4, 0));
        placeKnob (fxDelayMixKnob,      delayArea.reduced (4, 0));

        const int rw = revArea.getWidth() / 2;
        placeKnob (fxReverbSizeKnob, revArea.removeFromLeft (rw).reduced (4, 0));
        placeKnob (fxReverbMixKnob,  revArea.reduced (4, 0));
    }

    // Row 3: 05 / PROMPT INPUT
    promptPanelRect = row3;
    {
        auto body = promptPanelRect.withTrimmedTop (kBayHeaderH).reduced (12, 10);
        auto inputRow = body.removeFromTop (34);
        generateButton.setBounds (inputRow.removeFromRight (128));
        inputRow.removeFromRight (8);
        promptInput.setBounds (inputRow);

        body.removeFromTop (8);
        promptStatusLabel.setBounds (body.reduced (8, 0));
    }
}

void SythesizeAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (chassisTexture.isValid())
        g.drawImageAt (chassisTexture, 0, 0);
    else
        g.fillAll (pal::kChassisBg);

    drawHeader (g, headerRect);
    drawFooter (g, footerRect);

    drawModuleFrame (g, oscPanelRect,    "01 / OSCILLATOR  +  AMP ADSR", "DUAL LAYER", true);
    drawModuleFrame (g, filterPanelRect, "02 / FILTER",                  "SVF 12DB LP", false);
    drawModuleFrame (g, lfoPanelRect,    "03 / LFO",                     "MODULATOR", false);
    drawModuleFrame (g, fxPanelRect,     "04 / FX RACK",                 "STEREO BUS", false);
    drawModuleFrame (g, promptPanelRect, "05 / PROMPT INPUT",            "SONIC PARSER", true);

    // Subtle sub-label in 01 / Oscillator top-right.
    g.setColour (pal::kTextMuted);
    g.setFont (sythesize::ui::makeMonoFont (9.0f));
    g.drawText ("16V POLY // 4x UNISON // POLYBLEP",
                oscPanelRect.withTrimmedTop (kBayHeaderH + 18).withHeight (16).withTrimmedLeft (352).withTrimmedRight (12),
                juce::Justification::centredRight,
                false);

    // Divider between SUB/NOISE and ADSR.
    if (! oscEnvDivider.isEmpty())
    {
        g.setColour (pal::kBorderInner);
        g.fillRect (oscEnvDivider);
    }

    // Sub-group labels & vertical rules in 04 / FX.
    if (fxDividerXs.size() == 3)
    {
        const int yTop = fxPanelRect.getY() + kBayHeaderH + 6;
        const int yBot = fxPanelRect.getBottom() - 8;
        const int labelY = fxPanelRect.getY() + kBayHeaderH + 4;

        g.setColour (pal::kBorderInner);
        for (int dx : fxDividerXs)
            g.drawVerticalLine (dx, static_cast<float> (yTop), static_cast<float> (yBot));

        g.setColour (pal::kTextMuted);
        g.setFont (sythesize::ui::makeMonoFont (9.0f, juce::Font::bold));

        const int x0 = fxPanelRect.getX() + 10;
        const int x3 = fxPanelRect.getRight() - 10;
        g.drawText ("DISTORT",      juce::Rectangle<int> (x0, labelY, fxDividerXs[0] - x0, 14), juce::Justification::centred, false);
        g.drawText ("CHORUS",       juce::Rectangle<int> (fxDividerXs[0], labelY, fxDividerXs[1] - fxDividerXs[0], 14), juce::Justification::centred, false);
        g.drawText ("STEREO DELAY", juce::Rectangle<int> (fxDividerXs[1], labelY, fxDividerXs[2] - fxDividerXs[1], 14), juce::Justification::centred, false);
        g.drawText ("REVERB",       juce::Rectangle<int> (fxDividerXs[2], labelY, x3 - fxDividerXs[2], 14), juce::Justification::centred, false);
    }

    // Recessed status telemetry strip in 05 / PROMPT INPUT.
    const auto statusBg = promptStatusLabel.getBounds().expanded (8, 0);
    g.setColour (pal::kRecessedBg);
    g.fillRect (statusBg);
    g.setColour (pal::kBorderInner);
    g.drawRect (statusBg, 1);

    // Crisp outer chassis border.
    g.setColour (pal::kBorderOuter);
    g.drawRect (getLocalBounds(), 1);
}

void SythesizeAudioProcessorEditor::drawHeader (juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    g.setColour (pal::kHeaderBg);
    g.fillRect (bounds);

    g.setColour (pal::kTopEdgeLight);
    g.drawHorizontalLine (bounds.getY() + 1, 1.0f, static_cast<float> (bounds.getRight() - 1));

    g.setColour (pal::kBorderOuter);
    g.drawHorizontalLine (bounds.getBottom() - 1, 0.0f, static_cast<float> (bounds.getRight()));

    drawFastener (g, static_cast<float> (bounds.getX() + 12), static_cast<float> (bounds.getCentreY()));
    drawFastener (g, static_cast<float> (bounds.getRight() - 12), static_cast<float> (bounds.getCentreY()));

    auto inner = bounds.reduced (34, 12);
    auto titleBlock = inner.removeFromLeft (480);

    g.setColour (pal::kTextPrimary);
    g.setFont (sythesize::ui::makeSansFont (23.0f, juce::Font::bold));
    g.drawText ("S Y T H E S I Z E",
                titleBlock.removeFromTop (26),
                juce::Justification::centredLeft,
                false);

    g.setColour (pal::kTextMuted);
    g.setFont (sythesize::ui::makeMonoFont (10.0f));
    g.drawText ("SHESHWAR  //  REV 0.3  //  16-VOICE ANALOG-MODELED VST3",
                titleBlock,
                juce::Justification::bottomLeft,
                false);

    // MIDI READY flat monochrome status badge.
    const auto badge = inner.removeFromRight (114).withSizeKeepingCentre (114, 24);
    g.setColour (pal::kRecessedBg);
    g.fillRect (badge);
    g.setColour (pal::kBorderOuter);
    g.drawRect (badge, 1);

    const auto led = badge.withSizeKeepingCentre (badge.getWidth(), 6).removeFromLeft (16).removeFromRight (6);
    g.setColour (pal::kArcActive);
    g.fillRect (led);

    g.setColour (pal::kTextSecondary);
    g.setFont (sythesize::ui::makeMonoFont (9.5f, juce::Font::bold));
    g.drawText ("MIDI READY",
                badge.withTrimmedLeft (24).withTrimmedRight (4),
                juce::Justification::centredLeft,
                false);
}

void SythesizeAudioProcessorEditor::drawFooter (juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    g.setColour (pal::kHeaderBg);
    g.fillRect (bounds);

    g.setColour (pal::kBorderOuter);
    g.drawHorizontalLine (bounds.getY(), 0.0f, static_cast<float> (bounds.getRight()));

    auto inner = bounds.reduced (kOuterPad, 0);
    g.setFont (sythesize::ui::makeMonoFont (9.5f));

    g.setColour (pal::kTextMuted);
    g.drawText ("SHESHWAR AUDIO", inner, juce::Justification::centredLeft, false);

    g.setColour (pal::kTextSecondary);
    g.drawText ("SIGNAL: MIDI > DUAL OSC [UNISON] + SUB/NOISE > SVF LPF > DIST > CHORUS > DELAY > REVERB",
                inner,
                juce::Justification::centred,
                false);

    g.setColour (pal::kTextMuted);
    const double sr = audioProcessor.getActiveSampleRate();
    const juce::String rightText = sr > 0.0
        ? (juce::String (static_cast<int> (std::lround (sr))) + " HZ // VST3")
        : "VST3 // X64";
    g.drawText (rightText, inner, juce::Justification::centredRight, false);
}

void SythesizeAudioProcessorEditor::drawModuleFrame (juce::Graphics& g,
                                                     juce::Rectangle<int> bounds,
                                                     const juce::String& indexAndTitle,
                                                     const juce::String& badgeText,
                                                     bool badgeHighlighted) const
{
    g.setColour (pal::kPanelBg);
    g.fillRect (bounds);

    const auto header = bounds.withHeight (kBayHeaderH);
    g.setColour (pal::kPanelHeaderBg);
    g.fillRect (header);

    g.setColour (pal::kTopEdgeLight);
    g.drawHorizontalLine (bounds.getY() + 1,
                          static_cast<float> (bounds.getX() + 1),
                          static_cast<float> (bounds.getRight() - 1));

    g.setColour (pal::kBorderInner);
    g.drawHorizontalLine (header.getBottom() - 1,
                          static_cast<float> (bounds.getX()),
                          static_cast<float> (bounds.getRight()));

    g.setColour (pal::kBorderOuter);
    g.drawRect (bounds, 1);

    g.setColour (pal::kBottomEdgeDark);
    g.drawHorizontalLine (bounds.getBottom(),
                          static_cast<float> (bounds.getX() + 1),
                          static_cast<float> (bounds.getRight() - 1));

    auto headerInner = header.reduced (10, 0);
    const int badgeWidth = 86;

    g.setColour (pal::kTextPrimary);
    g.setFont (sythesize::ui::makeMonoFont (10.5f, juce::Font::bold));
    g.drawText (indexAndTitle,
                headerInner.withTrimmedRight (badgeWidth + 6),
                juce::Justification::centredLeft,
                false);

    const auto badgeRect = headerInner.removeFromRight (badgeWidth).withSizeKeepingCentre (badgeWidth, 16);
    g.setColour (badgeHighlighted ? pal::kTextPrimary : pal::kRecessedBg);
    g.fillRect (badgeRect);
    g.setColour (badgeHighlighted ? pal::kTextPrimary : pal::kBorderOuter);
    g.drawRect (badgeRect, 1);

    g.setColour (badgeHighlighted ? pal::kChassisBg : pal::kTextMuted);
    g.setFont (sythesize::ui::makeMonoFont (8.5f, juce::Font::bold));
    g.drawText (badgeText, badgeRect, juce::Justification::centred, false);
}

void SythesizeAudioProcessorEditor::drawFastener (juce::Graphics& g, float cx, float cy) const
{
    constexpr float r = 4.0f;
    g.setColour (pal::kRecessedBg);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    g.setColour (pal::kBorderOuter);
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);

    g.drawLine (cx - 2.2f, cy, cx + 2.2f, cy, 1.0f);
    g.drawLine (cx, cy - 2.2f, cx, cy + 2.2f, 1.0f);
}
