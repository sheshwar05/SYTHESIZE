#include "PluginEditor.h"

#include <cmath>
#include <cstdint>
#include <utility>

namespace
{
constexpr int kEditorWidth  = 920;
constexpr int kEditorHeight = 560;

constexpr int kOuterPad     = 20;
constexpr int kGutter       = 12;
constexpr int kHeaderHeight = 72;
constexpr int kFooterHeight = 32;
constexpr int kBayHeaderH   = 28;

// Matte charcoal / anodized monochrome hardware palette.
const juce::Colour kChassisBg      { 0xff121315 };
const juce::Colour kHeaderBg       { 0xff16181b };
const juce::Colour kPanelBg        { 0xff181a1d };
const juce::Colour kPanelHeaderBg  { 0xff1c1f23 };
const juce::Colour kRecessedBg     { 0xff101114 };

const juce::Colour kBorderOuter    { 0xff2d3138 };
const juce::Colour kBorderInner    { 0xff23272d };
const juce::Colour kTopEdgeLight   { 0x0affffff };
const juce::Colour kBottomEdgeDark { 0x66000000 };

const juce::Colour kTextPrimary    { 0xffeceff3 };
const juce::Colour kTextSecondary  { 0xffa0a6af };
const juce::Colour kTextMuted      { 0xff666d77 };
const juce::Colour kSignalStroke   { 0xffb8bfc9 };
const juce::Colour kLedActive      { 0xffdce0e6 };

juce::Font makeSansFont (float heightPx, int styleFlags = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultSansSerifFontName(),
                                          heightPx,
                                          styleFlags));
}

juce::Font makeMonoFont (float heightPx, int styleFlags = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                          heightPx,
                                          styleFlags));
}
} // namespace

SythesizeAudioProcessorEditor::SythesizeAudioProcessorEditor (SythesizeAudioProcessor& processor)
    : AudioProcessorEditor (&processor),
      audioProcessor (processor)
{
    setSize (kEditorWidth, kEditorHeight);
    setResizable (false, false);
}

void SythesizeAudioProcessorEditor::rebuildChassisTexture()
{
    const int width  = getWidth();
    const int height = getHeight();

    if (width <= 0 || height <= 0)
        return;

    chassisTexture = juce::Image (juce::Image::ARGB, width, height, true);
    juce::Graphics tg (chassisTexture);

    tg.fillAll (kChassisBg);

    // Deterministic faint horizontal grain to emulate brushed anodized aluminum.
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
        {
            const float alpha = 0.004f + (n - 0.5f) * 0.022f;
            tg.setColour (juce::Colours::white.withAlpha (alpha));
        }
        else
        {
            const float alpha = 0.010f + (0.5f - n) * 0.036f;
            tg.setColour (juce::Colours::black.withAlpha (alpha));
        }
        tg.drawHorizontalLine (y, 0.0f, static_cast<float> (width));
    }
}

void SythesizeAudioProcessorEditor::resized()
{
    rebuildChassisTexture();
}

void SythesizeAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (chassisTexture.isValid())
        g.drawImageAt (chassisTexture, 0, 0);
    else
        g.fillAll (kChassisBg);

    auto area = getLocalBounds();

    const auto headerBounds = area.removeFromTop (kHeaderHeight);
    const auto footerBounds = area.removeFromBottom (kFooterHeight);

    drawHeader (g, headerBounds);
    drawFooter (g, footerBounds);

    // Main modular rack grid.
    auto content = area.reduced (kOuterPad, 16);

    const int row1Height = 196;
    const int row2Height = 128;

    auto row1 = content.removeFromTop (row1Height);
    content.removeFromTop (kGutter);
    auto row2 = content.removeFromTop (row2Height);
    content.removeFromTop (kGutter);
    const auto row3 = content;

    // Row 1: 01 Oscillator | 02 Filter | 03 LFO
    const int colWidth3 = (row1.getWidth() - (kGutter * 2)) / 3;
    const auto oscBounds = row1.removeFromLeft (colWidth3);
    row1.removeFromLeft (kGutter);
    const auto filterBounds = row1.removeFromLeft (colWidth3);
    row1.removeFromLeft (kGutter);
    const auto lfoBounds = row1;

    drawOscillatorBay (g, oscBounds);
    drawReservedBay (g, filterBounds, "02 / FILTER");
    drawReservedBay (g, lfoBounds,    "03 / LFO");

    // Row 2: 04 FX | Engine Spec (read-only telemetry)
    const int fxWidth = static_cast<int> (static_cast<float> (row2.getWidth() - kGutter) * 0.56f);
    const auto fxBounds   = row2.removeFromLeft (fxWidth);
    row2.removeFromLeft (kGutter);
    const auto specBounds = row2;

    drawReservedBay (g, fxBounds, "04 / FX");
    drawEngineSpecBay (g, specBounds);

    // Row 3: 05 Prompt Input (reserved isolated module shell)
    drawPromptShell (g, row3);

    // Crisp outer chassis 1px frame.
    g.setColour (kBorderOuter);
    g.drawRect (getLocalBounds(), 1);
}

void SythesizeAudioProcessorEditor::drawHeader (juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    g.setColour (kHeaderBg);
    g.fillRect (bounds);

    g.setColour (kTopEdgeLight);
    g.drawHorizontalLine (bounds.getY() + 1, 1.0f, static_cast<float> (bounds.getRight() - 1));

    g.setColour (kBorderOuter);
    g.drawHorizontalLine (bounds.getBottom() - 1, 0.0f, static_cast<float> (bounds.getRight()));

    // Subtle machined rack fasteners.
    drawFastener (g, static_cast<float> (bounds.getX() + 12), static_cast<float> (bounds.getCentreY()));
    drawFastener (g, static_cast<float> (bounds.getRight() - 12), static_cast<float> (bounds.getCentreY()));

    auto inner = bounds.reduced (34, 14);

    auto titleBlock = inner.removeFromLeft (460);
    g.setColour (kTextPrimary);
    g.setFont (makeSansFont (24.0f, juce::Font::bold));
    g.drawText ("S Y T H E S I Z E",
                titleBlock.removeFromTop (28),
                juce::Justification::centredLeft,
                false);

    g.setColour (kTextMuted);
    g.setFont (makeMonoFont (10.5f));
    g.drawText ("SHESHWAR  //  REV 0.1  //  POLYPHONIC VST3 INSTRUMENT",
                titleBlock,
                juce::Justification::bottomLeft,
                false);

    // Minimal monochrome status indicator (flat, sharp corners).
    auto badge = inner.removeFromRight (126).withSizeKeepingCentre (126, 26);
    g.setColour (kRecessedBg);
    g.fillRect (badge);
    g.setColour (kBorderOuter);
    g.drawRect (badge, 1);

    const auto led = badge.withSizeKeepingCentre (badge.getWidth(), 6).removeFromLeft (18).removeFromRight (6);
    g.setColour (kLedActive);
    g.fillRect (led);

    g.setColour (kTextSecondary);
    g.setFont (makeMonoFont (10.5f));
    g.drawText ("MIDI READY",
                badge.withTrimmedLeft (26).withTrimmedRight (6),
                juce::Justification::centredLeft,
                false);
}

void SythesizeAudioProcessorEditor::drawFooter (juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    g.setColour (kHeaderBg);
    g.fillRect (bounds);

    g.setColour (kBorderOuter);
    g.drawHorizontalLine (bounds.getY(), 0.0f, static_cast<float> (bounds.getRight()));

    auto inner = bounds.reduced (kOuterPad, 0);
    g.setFont (makeMonoFont (10.0f));

    g.setColour (kTextMuted);
    g.drawText ("SHESHWAR AUDIO", inner, juce::Justification::centredLeft, false);

    g.setColour (kTextSecondary);
    g.drawText ("SIGNAL PATH:  MIDI  >  SINE [8V]  >  ADSR  >  STEREO OUT",
                inner,
                juce::Justification::centred,
                false);

    g.setColour (kTextMuted);
    g.drawText ("VST3  //  X64", inner, juce::Justification::centredRight, false);
}

void SythesizeAudioProcessorEditor::drawModuleFrame (juce::Graphics& g,
                                                     juce::Rectangle<int> bounds,
                                                     const juce::String& indexAndTitle,
                                                     const juce::String& badgeText,
                                                     bool badgeHighlighted) const
{
    g.setColour (kPanelBg);
    g.fillRect (bounds);

    auto header = bounds.withHeight (kBayHeaderH);
    g.setColour (kPanelHeaderBg);
    g.fillRect (header);

    g.setColour (kTopEdgeLight);
    g.drawHorizontalLine (bounds.getY() + 1,
                          static_cast<float> (bounds.getX() + 1),
                          static_cast<float> (bounds.getRight() - 1));

    g.setColour (kBorderInner);
    g.drawHorizontalLine (header.getBottom() - 1,
                          static_cast<float> (bounds.getX()),
                          static_cast<float> (bounds.getRight()));

    g.setColour (kBorderOuter);
    g.drawRect (bounds, 1);

    g.setColour (kBottomEdgeDark);
    g.drawHorizontalLine (bounds.getBottom(),
                          static_cast<float> (bounds.getX() + 1),
                          static_cast<float> (bounds.getRight() - 1));

    auto headerInner = header.reduced (10, 0);
    g.setColour (kTextPrimary);
    g.setFont (makeMonoFont (11.0f, juce::Font::bold));
    g.drawText (indexAndTitle,
                headerInner.withTrimmedRight (96),
                juce::Justification::centredLeft,
                false);

    const int badgeWidth = badgeHighlighted ? 88 : 74;
    const auto badgeRect = headerInner.removeFromRight (badgeWidth).withSizeKeepingCentre (badgeWidth, 16);

    g.setColour (badgeHighlighted ? kTextPrimary : kRecessedBg);
    g.fillRect (badgeRect);

    g.setColour (badgeHighlighted ? kTextPrimary : kBorderOuter);
    g.drawRect (badgeRect, 1);

    g.setColour (badgeHighlighted ? kChassisBg : kTextMuted);
    g.setFont (makeMonoFont (9.0f, juce::Font::bold));
    g.drawText (badgeText, badgeRect, juce::Justification::centred, false);
}

void SythesizeAudioProcessorEditor::drawOscillatorBay (juce::Graphics& g,
                                                       juce::Rectangle<int> bounds) const
{
    drawModuleFrame (g, bounds, "01 / OSCILLATOR", "SINE ACTIVE", true);

    auto body = bounds.withTrimmedTop (kBayHeaderH).reduced (14, 14);

    // Static reference schematic of the active sine waveform core.
    auto scope = body.removeFromTop (96);
    g.setColour (kRecessedBg);
    g.fillRect (scope);
    g.setColour (kBorderInner);
    g.drawRect (scope, 1);

    const float midY = static_cast<float> (scope.getCentreY());
    const float leftX = static_cast<float> (scope.getX() + 12);
    const float rightX = static_cast<float> (scope.getRight() - 12);
    const float scopeW = rightX - leftX;
    const float amp = static_cast<float> (scope.getHeight()) * 0.32f;

    // Hairline center and quarter grid.
    g.setColour (juce::Colour (0xff1d2025));
    g.drawHorizontalLine (scope.getCentreY(), static_cast<float> (scope.getX() + 1), static_cast<float> (scope.getRight() - 1));
    g.drawVerticalLine (scope.getCentreX(), static_cast<float> (scope.getY() + 1), static_cast<float> (scope.getBottom() - 1));

    juce::Path sinePath;
    constexpr int kSegments = 96;
    for (int i = 0; i <= kSegments; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (kSegments);
        const float x = leftX + t * scopeW;
        const float y = midY - std::sin (t * juce::MathConstants<float>::twoPi * 2.0f) * amp;

        if (i == 0)
            sinePath.startNewSubPath (x, y);
        else
            sinePath.lineTo (x, y);
    }

    g.setColour (kSignalStroke);
    g.strokePath (sinePath, juce::PathStrokeType (1.4f));

    body.removeFromTop (12);
    g.setFont (makeMonoFont (10.5f));

    g.setColour (kTextSecondary);
    g.drawText ("CORE: PURE SINE WAVE", body.removeFromTop (16), juce::Justification::centredLeft, false);
    g.setColour (kTextMuted);
    g.drawText ("CONTROLS: PENDING MILESTONE", body.removeFromTop (16), juce::Justification::centredLeft, false);
}

void SythesizeAudioProcessorEditor::drawReservedBay (juce::Graphics& g,
                                                     juce::Rectangle<int> bounds,
                                                     const juce::String& indexAndTitle) const
{
    drawModuleFrame (g, bounds, indexAndTitle, "RESERVED", false);

    auto body = bounds.withTrimmedTop (kBayHeaderH).reduced (14, 14);
    g.setColour (kRecessedBg);
    g.fillRect (body);
    g.setColour (kBorderInner);
    g.drawRect (body, 1);

    // Subtle corner alignment ticks inside reserved bay.
    const int tick = 6;
    g.setColour (kBorderOuter);
    g.drawHorizontalLine (body.getY() + 6, static_cast<float> (body.getX() + 6), static_cast<float> (body.getX() + 6 + tick));
    g.drawVerticalLine   (body.getX() + 6, static_cast<float> (body.getY() + 6), static_cast<float> (body.getY() + 6 + tick));
    g.drawHorizontalLine (body.getBottom() - 7, static_cast<float> (body.getRight() - 6 - tick), static_cast<float> (body.getRight() - 6));
    g.drawVerticalLine   (body.getRight() - 7, static_cast<float> (body.getBottom() - 6 - tick), static_cast<float> (body.getBottom() - 6));

    auto labelBlock = body.withSizeKeepingCentre (body.getWidth() - 20, 34);
    g.setFont (makeMonoFont (11.0f));
    g.setColour (kTextSecondary);
    g.drawText ("SLOT RESERVED", labelBlock.removeFromTop (18), juce::Justification::centred, false);

    g.setFont (makeMonoFont (9.5f));
    g.setColour (kTextMuted);
    g.drawText ("NO PARAMETERS BOUND", labelBlock, juce::Justification::centred, false);
}

void SythesizeAudioProcessorEditor::drawEngineSpecBay (juce::Graphics& g,
                                                       juce::Rectangle<int> bounds) const
{
    drawModuleFrame (g, bounds, "ENGINE / SPEC", "READ-ONLY", false);

    auto body = bounds.withTrimmedTop (kBayHeaderH).reduced (12, 10);

    const auto env = audioProcessor.getDefaultEnvelopeReadout();
    const double sr = audioProcessor.getActiveSampleRate();

    const juce::String sampleRateStr = sr > 0.0
        ? juce::String (static_cast<int> (std::lround (sr))) + " HZ"
        : "AWAITING HOST";

    const juce::String envStr = juce::String (static_cast<int> (std::lround (env.attackSeconds * 1000.0f)))
        + " / " + juce::String (static_cast<int> (std::lround (env.decaySeconds * 1000.0f)))
        + " / " + juce::String (static_cast<int> (std::lround (env.sustainLevel * 100.0f))) + "%"
        + " / " + juce::String (static_cast<int> (std::lround (env.releaseSeconds * 1000.0f))) + " MS";

    const std::pair<juce::String, juce::String> rows[] = {
        { "POLYPHONY",   juce::String (audioProcessor.getVoiceCount()) + " VOICES" },
        { "ENVELOPE",    envStr },
        { "SAMPLE RATE", sampleRateStr },
        { "AUDIO PATH",  "RT-SAFE / 0 ALLOC" }
    };

    const int rowHeight = body.getHeight() / 4;
    g.setFont (makeMonoFont (10.5f));

    for (int i = 0; i < 4; ++i)
    {
        auto row = body.removeFromTop (rowHeight);
        if (i > 0)
        {
            g.setColour (kBorderInner);
            g.drawHorizontalLine (row.getY(),
                                  static_cast<float> (row.getX()),
                                  static_cast<float> (row.getRight()));
        }

        g.setColour (kTextMuted);
        g.drawText (rows[i].first, row.withTrimmedRight (150), juce::Justification::centredLeft, false);

        g.setColour (kTextPrimary);
        g.drawText (rows[i].second, row.withTrimmedLeft (100), juce::Justification::centredRight, false);
    }
}

void SythesizeAudioProcessorEditor::drawPromptShell (juce::Graphics& g,
                                                     juce::Rectangle<int> bounds) const
{
    drawModuleFrame (g, bounds, "05 / PROMPT INPUT", "ISOLATED", false);

    auto well = bounds.withTrimmedTop (kBayHeaderH).reduced (14, 10);
    g.setColour (kRecessedBg);
    g.fillRect (well);
    g.setColour (kBorderInner);
    g.drawRect (well, 1);

    auto textArea = well.reduced (12, 0);
    g.setColour (kTextSecondary);
    g.setFont (makeMonoFont (11.0f));
    g.drawText (">", textArea.removeFromLeft (18), juce::Justification::centredLeft, false);

    g.setColour (kTextMuted);
    g.drawText ("PROMPT-TO-PARAMETER MODULE SLOT  —  ISOLATED FROM DSP ENGINE  (NOT ACTIVE IN THIS BUILD)",
                textArea,
                juce::Justification::centredLeft,
                false);
}

void SythesizeAudioProcessorEditor::drawFastener (juce::Graphics& g, float cx, float cy) const
{
    constexpr float r = 4.0f;
    g.setColour (kRecessedBg);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    g.setColour (kBorderOuter);
    g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);

    g.drawLine (cx - 2.2f, cy, cx + 2.2f, cy, 1.0f);
    g.drawLine (cx, cy - 2.2f, cx, cy + 2.2f, 1.0f);
}
