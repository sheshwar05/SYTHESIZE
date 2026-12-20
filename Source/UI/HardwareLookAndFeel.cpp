#include "UI/HardwareLookAndFeel.h"

#include <cmath>

namespace sythesize::ui
{

HardwareLookAndFeel::HardwareLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId,       palette::kTextSecondary);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId,  palette::kBorderFocus);

    setColour (juce::ComboBox::backgroundColourId, palette::kRecessedBg);
    setColour (juce::ComboBox::textColourId,       palette::kTextPrimary);
    setColour (juce::ComboBox::outlineColourId,    palette::kBorderOuter);
    setColour (juce::ComboBox::arrowColourId,      palette::kTextSecondary);

    setColour (juce::PopupMenu::backgroundColourId,            palette::kPanelBg);
    setColour (juce::PopupMenu::textColourId,                  palette::kTextPrimary);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, palette::kTextPrimary);
    setColour (juce::PopupMenu::highlightedTextColourId,       palette::kChassisBg);

    setColour (juce::TextEditor::backgroundColourId,       palette::kRecessedBg);
    setColour (juce::TextEditor::textColourId,             palette::kTextPrimary);
    setColour (juce::TextEditor::highlightColourId,        juce::Colour (0xff3a414c));
    setColour (juce::TextEditor::highlightedTextColourId,  palette::kTextPrimary);
    setColour (juce::TextEditor::outlineColourId,          palette::kBorderOuter);
    setColour (juce::TextEditor::focusedOutlineColourId,   palette::kBorderFocus);
    setColour (juce::CaretComponent::caretColourId,        palette::kTextPrimary);

    setColour (juce::Label::textColourId, palette::kTextSecondary);
}

void HardwareLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                            int x, int y, int width, int height,
                                            float sliderPosProportional,
                                            float rotaryStartAngle,
                                            float rotaryEndAngle,
                                            juce::Slider& slider)
{
    const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float maxRadius = juce::jmin (static_cast<float> (width), static_cast<float> (height)) * 0.5f - 3.0f;

    if (maxRadius <= 6.0f)
        return;

    const float arcRadius = maxRadius - 2.0f;
    const float capRadius = arcRadius - 5.0f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Subtle outer hardware tick marks (11 positions).
    constexpr int kNumTicks = 11;
    g.setColour (palette::kTickColour);
    for (int i = 0; i < kNumTicks; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (kNumTicks - 1);
        const float ta = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float sinA = std::sin (ta);
        const float cosA = -std::cos (ta);
        const float r0 = maxRadius - 1.5f;
        const float r1 = maxRadius + 1.8f;
        g.drawLine (cx + sinA * r0, cy + cosA * r0, cx + sinA * r1, cy + cosA * r1, 1.0f);
    }

    // Track arc.
    juce::Path bgArc;
    bgArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (palette::kArcBg);
    g.strokePath (bgArc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

    // Active value arc (bipolar parameters sweep outward from center).
    const bool isBipolar = slider.getProperties().contains ("bipolar")
        && static_cast<bool> (slider.getProperties()["bipolar"]);

    const float midAngle = (rotaryStartAngle + rotaryEndAngle) * 0.5f;
    const float arcFrom  = isBipolar ? juce::jmin (midAngle, angle) : rotaryStartAngle;
    const float arcTo    = isBipolar ? juce::jmax (midAngle, angle) : angle;

    if (std::abs (arcTo - arcFrom) > 0.01f)
    {
        juce::Path valArc;
        valArc.addCentredArc (cx, cy, arcRadius, arcRadius, 0.0f, arcFrom, arcTo, true);
        g.setColour (palette::kArcActive);
        g.strokePath (valArc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }

    // Recessed circular bezel shadow.
    g.setColour (palette::kRecessedBg);
    g.fillEllipse (cx - capRadius - 1.5f, cy - capRadius - 1.5f, (capRadius + 1.5f) * 2.0f, (capRadius + 1.5f) * 2.0f);

    // Machined matte knob cap.
    g.setColour (palette::kKnobCap);
    g.fillEllipse (cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    g.setColour (slider.isMouseOverOrDragging() ? palette::kBorderFocus : palette::kBorderOuter);
    g.drawEllipse (cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f, 1.0f);

    // Subtle inner concentric ring for anodized machined look.
    const float innerR = capRadius * 0.56f;
    g.setColour (palette::kKnobCapInner);
    g.drawEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

    // Crisp monochrome indicator needle.
    const float sinV = std::sin (angle);
    const float cosV = -std::cos (angle);
    const float n0 = capRadius * 0.25f;
    const float n1 = capRadius - 1.6f;

    g.setColour (palette::kTextPrimary);
    g.drawLine (cx + sinV * n0, cy + cosV * n0, cx + sinV * n1, cy + cosV * n1, 1.8f);
}

void HardwareLookAndFeel::drawComboBox (juce::Graphics& g,
                                        int width, int height,
                                        bool /*isButtonDown*/,
                                        int /*buttonX*/, int /*buttonY*/,
                                        int /*buttonW*/, int /*buttonH*/,
                                        juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<int> (0, 0, width, height);
    g.setColour (palette::kRecessedBg);
    g.fillRect (bounds);

    g.setColour (box.isMouseOver() || box.hasKeyboardFocus (false) ? palette::kBorderFocus : palette::kBorderOuter);
    g.drawRect (bounds, 1);

    // Minimal geometric chevron.
    const float cx = static_cast<float> (width) - 11.0f;
    const float cy = static_cast<float> (height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath (cx - 3.5f, cy - 1.5f);
    arrow.lineTo (cx, cy + 2.0f);
    arrow.lineTo (cx + 3.5f, cy - 1.5f);

    g.setColour (palette::kTextSecondary);
    g.strokePath (arrow, juce::PathStrokeType (1.2f));
}

juce::Font HardwareLookAndFeel::getComboBoxFont (juce::ComboBox& /*box*/)
{
    return makeMonoFont (10.0f, juce::Font::bold);
}

void HardwareLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (6, 1, box.getWidth() - 22, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void HardwareLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    const auto bounds = juce::Rectangle<int> (0, 0, width, height);
    g.setColour (palette::kPanelBg);
    g.fillRect (bounds);
    g.setColour (palette::kBorderOuter);
    g.drawRect (bounds, 1);
}

void HardwareLookAndFeel::drawPopupMenuItem (juce::Graphics& g,
                                             const juce::Rectangle<int>& area,
                                             bool isSeparator, bool isActive,
                                             bool isHighlighted, bool isTicked,
                                             bool /*hasSubMenu*/,
                                             const juce::String& text,
                                             const juce::String& /*shortcutKeyText*/,
                                             const juce::Drawable* /*icon*/,
                                             const juce::Colour* /*textColour*/)
{
    if (isSeparator)
    {
        g.setColour (palette::kBorderInner);
        g.drawHorizontalLine (area.getCentreY(), static_cast<float> (area.getX() + 4), static_cast<float> (area.getRight() - 4));
        return;
    }

    if (isHighlighted && isActive)
    {
        g.setColour (palette::kTextPrimary);
        g.fillRect (area);
        g.setColour (palette::kChassisBg);
    }
    else
    {
        g.setColour (isTicked ? palette::kTextPrimary : palette::kTextSecondary);
    }

    g.setFont (makeMonoFont (10.0f, isTicked ? juce::Font::bold : juce::Font::plain));
    g.drawText (text, area.reduced (8, 0), juce::Justification::centredLeft, false);
}

juce::Font HardwareLookAndFeel::getPopupMenuFont()
{
    return makeMonoFont (10.0f);
}

void HardwareLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                  juce::Button& button,
                                                  const juce::Colour& /*backgroundColour*/,
                                                  bool shouldDrawButtonAsHighlighted,
                                                  bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds();

    if (shouldDrawButtonAsDown)
    {
        g.setColour (palette::kTextPrimary);
        g.fillRect (bounds);
        g.setColour (palette::kTextPrimary);
        g.drawRect (bounds, 1);
    }
    else if (shouldDrawButtonAsHighlighted)
    {
        g.setColour (juce::Colour (0xff272c34));
        g.fillRect (bounds);
        g.setColour (palette::kTextPrimary);
        g.drawRect (bounds, 1);
    }
    else
    {
        g.setColour (juce::Colour (0xff1f2329));
        g.fillRect (bounds);
        g.setColour (palette::kBorderFocus);
        g.drawRect (bounds, 1);
    }
}

juce::Font HardwareLookAndFeel::getTextButtonFont (juce::TextButton& /*button*/, int /*buttonHeight*/)
{
    return makeMonoFont (10.5f, juce::Font::bold);
}

void HardwareLookAndFeel::fillTextEditorBackground (juce::Graphics& g,
                                                      int width, int height,
                                                      juce::TextEditor& /*textEditor*/)
{
    g.setColour (palette::kRecessedBg);
    g.fillRect (0, 0, width, height);
}

void HardwareLookAndFeel::drawTextEditorOutline (juce::Graphics& g,
                                                   int width, int height,
                                                   juce::TextEditor& textEditor)
{
    g.setColour (textEditor.hasKeyboardFocus (true) ? palette::kBorderFocus : palette::kBorderOuter);
    g.drawRect (0, 0, width, height, 1);
}

juce::Label* HardwareLookAndFeel::createSliderTextBox (juce::Slider& /*slider*/)
{
    auto* label = new juce::Label();
    label->setJustificationType (juce::Justification::centred);
    label->setFont (makeMonoFont (9.5f));
    label->setColour (juce::Label::textColourId, palette::kTextMuted);
    label->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    label->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    label->setEditable (false, false, false);
    return label;
}

} // namespace sythesize::ui
