// FaflovHeaderLockup.h — series header lockup (Zeon approved
// 2026-12-13, extracted from Remold's drawLockup, the reference
// implementation, and promoted to all 10 plugins).
//
// Spec (~/memory/topics/faflov-ui-design.md, last two sections):
//   * App-logo simplified vector mark: short goblet, golden liquid
//     mounding/overflowing the rim, small round red boat with
//     blue/white striped sail, faint sun behind; deep kraft-brown
//     outline, embossed-stamp feel, highlight weakened so it melts
//     into the panel material (no backing plate, no colour band).
//   * "Faflov" handwritten + "OVERFLOW" in gold foil, embossed.
//   * Plugin name ~20 px right of the brand block, gold foil over a
//     deep-sea flowing-water wave underline. No liquid splash, no
//     black screen block, no barrel.
//   * Lockup flush with the 16 px outer margin (x=16, y=16 in
//     design units); the caller passes that rect. Design height
//     42 units; effective scale derives from the rect height.
//   * English only. OVERFLOW microtext is brand lockup (~8 pt,
//     report-only per legibility spec); plugin name is 19 pt.
//
// Fonts are injected because the series has two font providers
// (overflowFonts::* in most plugins, MetalLookAndFeel::* in Dynamic
// EQ / Plugin Viewer). Returns the lockup's right edge in caller
// coordinates (plugin-name end), for Psalm-scroll placement.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <functional>

namespace faflov
{
struct HeaderLockupFonts
{
    std::function<juce::Font (float size, float maxWidth)> logoFontFitted;
    std::function<juce::Font (float size, bool bold)> uiFont;
    std::function<juce::String (const juce::String&)> spacedCapitals;
};

inline float drawHeaderLockup (juce::Graphics& g, juce::Rectangle<int> screenRect,
                               const juce::String& pluginName, float scale,
                               const HeaderLockupFonts& fonts,
                               bool darkBackground)
{
    // Design height is 42 units; derive the effective scale from the
    // rect height so 40 px legacy header rows and Remold's 42 px row
    // render the same lockup. The explicit scale argument is kept for
    // callers whose rect is already in design units (Remold: rect is
    // S(190)xS(42) and scale is the canvas scale, height/42 == scale).
    scale = (float) screenRect.getHeight() / 42.0f;
    const float originX = (float) screenRect.getX();
    g.saveState();
    {
        g.addTransform (juce::AffineTransform::translation (
                            (float) screenRect.getX(), (float) screenRect.getY()).scaled (scale));
        screenRect = { 0, 0, juce::roundToInt ((float) screenRect.getWidth() / scale),
                       juce::roundToInt ((float) screenRect.getHeight() / scale) };
    }
    const auto scr = screenRect.toFloat();
    // Embossed lockup pressed into the panel material (Remold trial,
    // no black screen block): the Faflov wordmark stays gold foil.
    // The mark matches the approved app logo, simplified to bold
    // vector lines for header size: short goblet, golden liquid
    // mounding over the rim, small round red boat with a blue/white
    // striped triangular sail, faint sun disc + rays behind. Deep
    // kraft outlines keep the embossed-stamp feel.
    const float markH = scr.getHeight() - 4.0f;
    const float markW = markH * 0.92f;
    const float textX = scr.getX() + markW + 6.0f;
    {
        // Mark space: 36 x 40 units, origin at top-left of the mark.
        const float ox = scr.getX(); // flush with 16px outer margin
        const float oy = scr.getY() + 2.0f;
        const float u = markW / 36.0f;
        auto P = [&] (float x, float y) { return juce::Point<float> (ox + x * u, oy + y * u); };

        // Faint sun behind: disc ring + short triangular rays.
        const auto sunC = P (18.0f, 17.0f);
        juce::Path rays;
        for (int i = 0; i < 12; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 12.0f
                            - juce::MathConstants<float>::halfPi;
            const float rIn = 13.8f * u, rOut = 17.9f * u, half = 0.13f;
            rays.startNewSubPath (sunC.x + std::cos (a - half) * rIn,
                                  sunC.y + std::sin (a - half) * rIn);
            rays.lineTo (sunC.x + std::cos (a) * rOut, sunC.y + std::sin (a) * rOut);
            rays.lineTo (sunC.x + std::cos (a + half) * rIn,
                         sunC.y + std::sin (a + half) * rIn);
            rays.closeSubPath();
        }
        g.setColour (juce::Colour (0xffB98A3E).withAlpha (0.65f));
        g.fillPath (rays);
        g.setColour (juce::Colour (0xffB98A3E).withAlpha (0.70f));
        g.drawEllipse (sunC.x - 13.2f * u, sunC.y - 13.2f * u,
                       26.4f * u, 26.4f * u, 1.1f * u);

        // Golden liquid: mounds above the rim and overflows the lip,
        // filling the short bowl (app-logo silhouette).
        juce::Path liquid;
        liquid.startNewSubPath (P (5.6f, 17.6f));
        liquid.quadraticTo (P (9.0f, 15.2f), P (13.0f, 15.8f));
        liquid.quadraticTo (P (18.0f, 14.6f), P (23.0f, 15.8f));
        liquid.quadraticTo (P (27.0f, 15.2f), P (30.4f, 17.6f));
        liquid.quadraticTo (P (30.2f, 19.4f), P (28.6f, 19.2f));
        liquid.quadraticTo (P (28.4f, 26.0f), P (24.0f, 29.4f));
        liquid.quadraticTo (P (18.0f, 31.2f), P (12.0f, 29.4f));
        liquid.quadraticTo (P (7.6f, 26.0f), P (7.4f, 19.2f));
        liquid.quadraticTo (P (5.8f, 19.4f), P (5.6f, 17.6f));
        liquid.closeSubPath();

        // Glass outline: short squat bowl, stub stem, foot.
        juce::Path glass;
        glass.startNewSubPath (P (6.2f, 18.2f));
        glass.quadraticTo (P (18.0f, 16.6f), P (29.8f, 18.2f));   // rim
        glass.quadraticTo (P (29.4f, 26.6f), P (24.2f, 30.0f));   // right bowl
        glass.quadraticTo (P (20.4f, 32.0f), P (19.6f, 33.0f));
        glass.lineTo (P (20.6f, 36.2f));                          // stem right
        glass.startNewSubPath (P (15.4f, 36.2f));
        glass.lineTo (P (16.4f, 33.0f));                          // stem left
        glass.quadraticTo (P (15.6f, 32.0f), P (11.8f, 30.0f));
        glass.quadraticTo (P (6.6f, 26.6f), P (6.2f, 18.2f));     // left bowl
        glass.startNewSubPath (P (11.0f, 38.2f));
        glass.quadraticTo (P (18.0f, 36.4f), P (25.0f, 38.2f));   // foot

        // Small round red hull floating on the mounded liquid.
        juce::Path hull;
        hull.startNewSubPath (P (12.4f, 15.4f));
        hull.quadraticTo (P (18.0f, 20.4f), P (23.6f, 15.4f));
        hull.quadraticTo (P (18.0f, 17.2f), P (12.4f, 15.4f));
        hull.closeSubPath();

        // Small triangular sail, blue/white horizontal stripes.
        juce::Path sail;
        sail.startNewSubPath (P (18.0f, 5.8f));
        sail.lineTo (P (22.0f, 15.2f));
        sail.lineTo (P (14.0f, 15.2f));
        sail.closeSubPath();

        const juce::PathStrokeType stroke (1.9f * u, juce::PathStrokeType::curved,
                                           juce::PathStrokeType::rounded);
        const juce::PathStrokeType thinStroke (1.3f * u, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded);
        // Emboss: cream highlight lip offset down, then colour + kraft.
        for (int pass = 0; pass < 2; ++pass)
        {
            const float dy = pass == 0 ? 0.9f * u : 0.0f;
            const auto xf = juce::AffineTransform::translation (0.0f, dy);
            if (pass == 1)
            {
                juce::ColourGradient wine (juce::Colour (0xffF2C14E),
                                           P (18.0f, 15.0f).x, P (18.0f, 15.0f).y,
                                           juce::Colour (0xffD98E2B),
                                           P (18.0f, 31.0f).x, P (18.0f, 31.0f).y,
                                           false);
                g.setGradientFill (wine);
                g.fillPath (liquid);
                g.setColour (juce::Colour (0xffB03A2E));
                g.fillPath (hull);
                g.setColour (juce::Colours::white);
                g.fillPath (sail);
                g.saveState();
                g.reduceClipRegion (sail);
                g.setColour (juce::Colour (0xff1E5A7A));
                for (float sy = 8.2f; sy < 15.2f; sy += 2.6f)
                    g.fillRect (P (14.0f, sy).x, P (14.0f, sy).y, 8.0f * u, 1.3f * u);
                g.restoreState();
            }
            g.setColour (pass == 0 ? juce::Colour (0xffFFF3D6).withAlpha (darkBackground ? 0.55f : 0.35f)
                                   : juce::Colour (darkBackground ? 0xff2A1A0E : 0xff4A2E17));
            g.strokePath (glass, stroke, xf);
            g.strokePath (hull, thinStroke, xf);
            g.strokePath (sail, thinStroke, xf);
        }
    }
    // Brand block is left-aligned and measured, so the plugin name
    // can sit close beside it (no dead gap between lockup and name).
    const auto brandFont = fonts.logoFontFitted (28.0f, 120.0f);
    const float brandW = (float) juce::GlyphArrangement::getStringWidthInt (brandFont, "Faflov");
    g.setFont (brandFont);
    g.setColour (juce::Colour (0xff8A6F4D).withAlpha (0.55f));
    g.drawText ("Faflov", textX, scr.getY() + 2.0f, brandW + 4.0f, 26.0f,
                juce::Justification::centredLeft, false);
    g.setColour (juce::Colours::white.withAlpha (darkBackground ? 0.18f : 0.28f));
    g.drawText ("Faflov", textX, scr.getY() + 0.5f, brandW + 4.0f, 26.0f,
                juce::Justification::centredLeft, false);
    juce::ColourGradient foil (juce::Colour (0xffE8B84B), textX, scr.getY(),
                               juce::Colour (0xff8A5E14), textX, scr.getY() + 26.0f,
                               false);
    foil.addColour (0.5, juce::Colour (0xffC9973A));
    g.setGradientFill (foil);
    g.drawText ("Faflov", textX, scr.getY() + 1.0f, brandW + 4.0f, 26.0f,
                juce::Justification::centredLeft, false);
    const auto overflowFont = fonts.uiFont (8.0f, true);
    const juce::String overflowText = fonts.spacedCapitals ("OVERFLOW");
    const float overflowW = (float) juce::GlyphArrangement::getStringWidthInt (overflowFont,
                                                                               overflowText);
    g.setFont (overflowFont);
    g.setColour (juce::Colour (0xff8A6F4D).withAlpha (0.5f));
    g.drawText (overflowText, textX + 2.0f, scr.getBottom() - 11.0f, overflowW + 4.0f, 10.0f,
                juce::Justification::centredLeft, false);
    g.setColour (juce::Colour (0xffA87E2E));
    g.drawText (overflowText, textX + 2.0f, scr.getBottom() - 12.0f, overflowW + 4.0f, 10.0f,
                juce::Justification::centredLeft, false);
    // Plugin name: gold-foil embossed type (same foil as the brand)
    // over a single flowing-water underline. No liquid splash block.
    const auto nameFont = fonts.uiFont (19.0f, true);
    const juce::String spaced = fonts.spacedCapitals (pluginName);
    const float nameW = (float) juce::GlyphArrangement::getStringWidthInt (nameFont, spaced);
    const float nameX = textX + juce::jmax (brandW, overflowW + 2.0f) + 20.0f;
    const float nameY = scr.getY() + 4.0f;
    g.setFont (nameFont);
    g.setColour (juce::Colour (0xff8A6F4D).withAlpha (0.55f));
    g.drawText (spaced, nameX, nameY + 1.0f, nameW + 4.0f, 24.0f,
                juce::Justification::centredLeft, false);
    g.setColour (juce::Colours::white.withAlpha (darkBackground ? 0.18f : 0.28f));
    g.drawText (spaced, nameX, nameY - 0.5f, nameW + 4.0f, 24.0f,
                juce::Justification::centredLeft, false);
    juce::ColourGradient nameFoil (juce::Colour (0xffE8B84B), nameX, nameY,
                                   juce::Colour (0xff8A5E14), nameX, nameY + 24.0f,
                                   false);
    nameFoil.addColour (0.5, juce::Colour (0xffC9973A));
    g.setGradientFill (nameFoil);
    g.drawText (spaced, nameX, nameY, nameW + 4.0f, 24.0f,
                juce::Justification::centredLeft, false);
    // Flowing-water underline: one gentle wave in deep-sea teal
    // with a fainter echo line, spanning the name width.
    const float waveY = nameY + 27.0f;
    for (int pass = 0; pass < 2; ++pass)
    {
        const float yOff = pass == 0 ? 0.0f : 3.5f;
        const float amp = pass == 0 ? 2.2f : 1.6f;
        juce::Path wave;
        const int segments = 6;
        wave.startNewSubPath (nameX, waveY + yOff);
        for (int i = 0; i < segments; ++i)
        {
            const float x1 = nameX + nameW * (float) (i + 1) / (float) segments;
            const float xm = nameX + nameW * ((float) i + 0.5f) / (float) segments;
            const float dir = (i % 2 == 0) ? -1.0f : 1.0f;
            wave.quadraticTo (xm, waveY + yOff + dir * amp * 2.0f, x1, waveY + yOff);
        }
        g.setColour (pass == 0 ? juce::Colour (0xff1E5A7A)
                               : juce::Colour (0xff1E5A7A).withAlpha (0.35f));
        g.strokePath (wave, juce::PathStrokeType (pass == 0 ? 2.4f : 1.4f,
                                                  juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    }
    const float rightEdge = originX + (nameX + nameW) * scale;
    g.restoreState();
    return rightEdge;
}

} // namespace faflov
