#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace sythesize::ui
{

namespace palette
{
const juce::Colour kChassisBg      { 0xff121315 };
const juce::Colour kHeaderBg       { 0xff16181b };
const juce::Colour kPanelBg        { 0xff181a1d };
const juce::Colour kPanelHeaderBg  { 0xff1c1f23 };
const juce::Colour kRecessedBg     { 0xff0e1013 };
const juce::Colour kKnobCap        { 0xff1b1e23 };
const juce::Colour kKnobCapInner   { 0xff14161a };

const juce::Colour kBorderOuter    { 0xff2d3138 };
const juce::Colour kBorderInner    { 0xff23272d };
const juce::Colour kBorderFocus    { 0xff707884 };
const juce::Colour kTopEdgeLight   { 0x0affffff };
const juce::Colour kBottomEdgeDark { 0x66000000 };

const juce::Colour kTextPrimary    { 0xffeceff3 };
const juce::Colour kTextSecondary  { 0xffa4abb5 };
const juce::Colour kTextMuted      { 0xff6b727d };
const juce::Colour kArcBg          { 0xff2a2f37 };
const juce::Colour kArcActive      { 0xffd8dde4 };
const juce::Colour kTickColour     { 0xff454b55 };
} // namespace palette

inline juce::Font makeSansFont (float heightPx, int styleFlags = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultSansSerifFontName(),
                                          heightPx,
                                          styleFlags));
}

inline juce::Font makeMonoFont (float heightPx, int styleFlags = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                          heightPx,
                                          styleFlags));
}

/** Flat matte monochrome hardware LookAndFeel (sharp 0px corners, no neon/glow). */
class HardwareLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    HardwareLookAndFeel();

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawComboBox (juce::Graphics& g,
                       int width, int height,
                       bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    juce::Font getComboBoxFont (juce::ComboBox& box) override;
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics& g,
                            const juce::Rectangle<int>& area,
                            bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked,
                            bool hasSubMenu,
                            const juce::String& text,
                            const juce::String& shortcutKeyText,
                            const juce::Drawable* icon,
                            const juce::Colour* textColour) override;
    juce::Font getPopupMenuFont() override;

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    juce::Font getTextButtonFont (juce::TextButton& button, int buttonHeight) override;

    void fillTextEditorBackground (juce::Graphics& g,
                                   int width, int height,
                                   juce::TextEditor& textEditor) override;
    void drawTextEditorOutline (juce::Graphics& g,
                                int width, int height,
                                juce::TextEditor& textEditor) override;

    juce::Label* createSliderTextBox (juce::Slider& slider) override;
};

} // namespace sythesize::ui
