#pragma once

// FaflovButton — ONE shared button / toggle-switch / combo-box-shell
// drawing for every plugin in the Faflov series.
//
// Lives here (repo-root shared/) so all plugins draw the same button
// instead of each copying its own, exactly like FaflovHelmKnob.h does
// for knobs and FaflovWheelSlider.h does for wheel stepping. Include
// it with #include "FaflovButton.h" and add
// ${CMAKE_CURRENT_SOURCE_DIR}/../shared to the target's includes
// (every plugin already does for the knob).
//
// Why (Zeon, 2026-12-12): "the button UI is a bit rough, make it a
// little more refined." Before this header there was NO shared
// button layer: eight LookAndFeels each hand-copied a flat fill + 1 px
// hairline, with three different corner radii (pill / 8 / 6), most
// ignoring hover/pressed/disabled entirely, and Savior's ON state
// white text on sunset gold (poor contrast). This header is the one
// place the series button look now lives; each plugin's LookAndFeel
// just forwards drawButtonBackground / drawButtonText /
// drawToggleButton / drawComboBox here, passing its own font (so each
// plugin's UI-scale font sizing is unchanged).
//
// Design — A 海圖銅牌 + C 留白 (Zeon, 2026-12-14; mockups in
// faflov/mockups/ui-style-20261214/): copper-plaque nameplate
// buttons with C's breathing room. Restrained, brand-matched,
// readability first:
//   * Warm near-white cream surface with a fine vertical
//     gradient, a defined antique-bronze outer rule and a clear
//     inner gold hairline — A's double-line plaque frame (the
//     cards' bronze double-line language, at button scale;
//     skipped on small buttons where it would turn to mush).
//   * Plaque rivets: a struck-metal dot at each end of the
//     nameplate, drawn only when the fitted label leaves clear
//     room (drawPlaqueRivets in FaflovSpacing.h) — never over
//     or crowding the text.
//   * Bevel: soft top inner highlight + faint bottom shade; pressed
//     inverts to an inner top shadow and the label nudges down
//     0.5 px, so the button reads as physically pushed in.
//   * Soft shadow WITHOUT blur (C): four stacked rounded-rect
//     layers of decreasing alpha, spread wider and lighter than
//     before, under the surface. No image cache, no per-frame
//     blur — see the performance note below.
//   * States are unambiguous: hover warms the gradient and deepens
//     the bronze border; pressed darkens + insets; ON (toggle) is
//     the deep-sea screen colour with a gold border and cream text
//     (series-wide, Savior included); disabled is flat, desaturated
//     cream with no shadow/highlight and muted-but-legible text.
//   * Primary action (opt-in per button via the component property
//     "faflovPrimary", e.g. Savior's APPLY TO EQ): sunset-gold
//     gradient with ink text and a darker bronze border — the one
//     button that should pull the eye. Sparingly: at most one per
//     plugin, and never for a toggle.
//   * Corner radius is one rule everywhere: clamp(h * 0.36, 6, 12)
//     (C's larger sail radius), replacing the old pill/8/6 mix.
//     Toggle switches stay pills
//     (switch semantics), with a gradient track, gradient knob,
//     bronze rim and the existing tiny hull-red LED when on.
//   * Text: caller-supplied font (Inter, >= 11 pt floors unchanged),
//     +0.015 kerning for a touch of air; ink 0xff2E2A26 on cream,
//     cream 0xffF7F3EC on deep sea, disabled 0xff453C33 at 58% —
//     still readable, clearly inactive.
//
// Performance (Zeon's Dell Inspiron 13 / Core Ultra 5 125H): a button
// paint is ~12 path fills/strokes and two stack-allocated gradients.
// JUCE gradients are scanline fills, not blurs; nothing is allocated
// and nothing is cached, so there is no cache to invalidate on
// resize/state change. Buttons repaint only when JUCE invalidates
// them (hover/press/toggle), not per animation frame. This is
// deliberately cheaper than a DropShadow/blur approach, which would
// need an image cache per size x state to stay smooth.

#include <juce_gui_basics/juce_gui_basics.h>
#include "FaflovSpacing.h" // spacing tokens, card frame, plaque rivets

namespace faflov
{

namespace buttonPalette
{
    inline const juce::Colour ink        { 0xff2E2A26 };
    inline const juce::Colour labelGrey  { 0xff453C33 };
    inline const juce::Colour creamText  { 0xffF7F3EC };
    inline const juce::Colour bronze     { 0xffB09A6E }; // antique gold border
    inline const juce::Colour bronzeDeep { 0xff8A6D3B }; // hover / pressed
    inline const juce::Colour gold       { 0xffC9A86A }; // sunset gold accent
    inline const juce::Colour hullRed    { 0xffB93A2E }; // tiny LED only
}

// Opt a single button into the primary (sunset-gold) treatment:
//   applyButton.getProperties().set ("faflovPrimary", true);
inline bool isPrimaryButton (const juce::Button& button)
{
    return (bool) button.getProperties().getWithDefault ("faflovPrimary", false);
}

// The painted surface inside the component bounds: leaves 3 px at
// the bottom so C's wider layered shadow stays inside the
// component (JUCE clips painting to the component, so a shadow
// translated past the bottom edge would simply be cut off).
inline juce::Rectangle<float> buttonSurface (juce::Rectangle<float> bounds)
{
    return bounds.reduced (0.5f, 0.5f).withTrimmedBottom (2.5f);
}

inline float buttonRadius (juce::Rectangle<float> surface)
{
    // C sail radius: larger and rounder than the old 0.30 rule.
    return juce::jlimit (6.0f, 12.0f, surface.getHeight() * 0.36f);
}

namespace detail
{
    // Four stacked alpha layers = C's soft shadow with no blur
    // and no cache: wider spread, lower alpha than the old
    // three-layer version, so the plaque floats on paper rather
    // than sitting in a slot. strength 1.0 = normal,
    // ~0.35 = pressed/disabled.
    inline void softShadow (juce::Graphics& g, juce::Rectangle<float> surface,
                            float radius, float strength)
    {
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (juce::Colour (0xff3A2E1A)
                             .withAlpha (0.030f * strength * (float) (5 - i)));
            g.fillRoundedRectangle (surface.reduced ((float) i * 0.5f, 0.0f)
                                           .translated (0.0f, (float) i * 0.9f),
                                    radius);
        }
    }

    // Top inner highlight (or, when pressed, top inner shadow):
    // stroke the surface outline clipped to its top portion.
    inline void bevelLine (juce::Graphics& g, juce::Rectangle<float> surface,
                           float radius, juce::Colour colour, bool top)
    {
        juce::Graphics::ScopedSaveState save (g);
        const float clipH = surface.getHeight() * 0.55f;
        g.reduceClipRegion ((top ? surface.withHeight (clipH)
                                 : surface.withTop (surface.getBottom() - clipH))
                                .toNearestInt());
        g.setColour (colour);
        g.drawRoundedRectangle (surface.reduced (1.1f),
                                juce::jmax (2.0f, radius - 1.1f), 1.0f);
    }

    struct ButtonLook
    {
        juce::Colour gradTop, gradBottom, border, innerLine, text, rivet;
        float shadowStrength = 1.0f;
        bool bevelHighlight = true;
    };

    inline ButtonLook buttonLook (bool on, bool primary, bool highlighted,
                                  bool down, bool enabled)
    {
        using namespace buttonPalette;
        ButtonLook look;

        if (! enabled)
        {
            // Flat, desaturated, no lift — clearly inactive, but the
            // label stays legible (APPLIED must still read).
            look.gradTop    = primary ? juce::Colour (0xffE4D6B4)
                                      : juce::Colour (0xffEFE8D8);
            look.gradBottom = primary ? juce::Colour (0xffDCCBA6)
                                      : juce::Colour (0xffE7DEC9);
            look.border     = juce::Colour (0xffCFC3A8);
            look.innerLine  = bronze.withAlpha (0.20f); // plaque, muted
            look.rivet      = bronze.withAlpha (0.40f);
            look.text       = labelGrey.withAlpha (0.58f);
            look.shadowStrength = 0.3f;
            look.bevelHighlight = false;
            return look;
        }

        if (on)
        {
            // Deep-sea screen, gold border, cream text.
            look.gradTop    = down ? juce::Colour (0xff16242E)
                                   : juce::Colour (0xff2E4657);
            look.gradBottom = down ? juce::Colour (0xff0E1A22)
                                   : juce::Colour (0xff16242E);
            if (highlighted && ! down)
            {
                look.gradTop    = look.gradTop.brighter (0.10f);
                look.gradBottom = look.gradBottom.brighter (0.10f);
            }
            look.border    = highlighted ? juce::Colour (0xffE0BE7E) : gold;
            look.innerLine = gold.withAlpha (highlighted ? 0.65f : 0.55f);
            look.rivet     = gold;
            look.text      = creamText;
        }
        else if (primary)
        {
            // Sunset gold, ink text (contrast-safe), deep bronze rim.
            look.gradTop    = down ? juce::Colour (0xffE09A34)
                                   : juce::Colour (0xffF7C65C);
            look.gradBottom = down ? juce::Colour (0xffC97F24)
                                   : juce::Colour (0xffEBA93E);
            if (highlighted && ! down)
            {
                look.gradTop    = look.gradTop.brighter (0.07f);
                look.gradBottom = look.gradBottom.brighter (0.07f);
            }
            look.border    = juce::Colour (0xff9A742F);
            look.innerLine = juce::Colours::white.withAlpha (0.45f);
            look.rivet     = bronzeDeep;
            look.text      = ink;
        }
        else
        {
            // Warm cream; hover warms it, pressed inverts the light.
            look.gradTop    = down ? juce::Colour (0xffEADFC6)
                                   : juce::Colour (0xffFFFDF8);
            look.gradBottom = down ? juce::Colour (0xffF2E8D2)
                                   : juce::Colour (highlighted ? 0xffF6EAD0
                                                                : 0xffF7EEDC);
            look.border    = down        ? bronzeDeep
                             : highlighted ? juce::Colour (0xff9A7F4E)
                                           : bronze;
            look.innerLine = gold.withAlpha (highlighted ? 0.65f : 0.50f);
            look.rivet     = juce::Colour (0xffB08A3C); // struck copper
            look.text      = ink;
        }

        if (down)
        {
            look.shadowStrength = 0.35f;
            look.bevelHighlight = false;
        }
        else if (highlighted)
        {
            look.shadowStrength = 1.25f;
        }
        return look;
    }

    inline void paintSurface (juce::Graphics& g, juce::Rectangle<float> surface,
                              const ButtonLook& look, bool keyboardFocus)
    {
        const float radius = buttonRadius (surface);

        softShadow (g, surface, radius, look.shadowStrength);

        juce::ColourGradient grad (look.gradTop, surface.getX(), surface.getY(),
                                   look.gradBottom, surface.getX(),
                                   surface.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (surface, radius);

        // Bevel: light from above normally, inner shadow when pressed.
        if (look.bevelHighlight)
        {
            bevelLine (g, surface, radius,
                       juce::Colours::white.withAlpha (0.55f), true);
            bevelLine (g, surface, radius,
                       juce::Colour (0xff3A2E1A).withAlpha (0.06f), false);
        }
        else
        {
            bevelLine (g, surface, radius,
                       juce::Colour (0xff3A2E1A).withAlpha (0.14f), true);
        }

        // Inner gold hairline — A's plaque double line, at button
        // scale. Skipped when too small to read as a line.
        if (look.innerLine.getAlpha() > 0.0f
            && surface.getHeight() >= 22.0f && surface.getWidth() >= 40.0f)
        {
            g.setColour (look.innerLine);
            g.drawRoundedRectangle (surface.reduced (3.0f),
                                    juce::jmax (2.0f, radius - 3.0f), 0.8f);
        }

        g.setColour (look.border);
        g.drawRoundedRectangle (surface.reduced (0.5f), radius, 1.1f);

        // Keyboard focus: a clear deep-sea ring just inside the rim
        // (an outer ring would be clipped by the component bounds).
        if (keyboardFocus)
        {
            g.setColour (juce::Colour (0xff1E2A32).withAlpha (0.75f));
            g.drawRoundedRectangle (surface.reduced (2.0f),
                                    juce::jmax (2.0f, radius - 2.0f), 1.2f);
        }
    }
} // namespace detail

// ---- TextButton / toggle-style TextButton background -----------------
inline void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                  bool highlighted, bool down)
{
    const auto surface = buttonSurface (button.getLocalBounds().toFloat());
    const auto look = detail::buttonLook (button.getToggleState(),
                                          isPrimaryButton (button),
                                          highlighted, down,
                                          button.isEnabled());
    detail::paintSurface (g, surface, look,
                          button.hasKeyboardFocus (true) && button.isEnabled());
}

// ---- TextButton label --------------------------------------------------
// font is the caller's (each plugin's scale-aware Inter sizing);
// colour and the pressed nudge come from the shared state rules.
inline void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                            const juce::Font& font, bool down)
{
    const auto look = detail::buttonLook (button.getToggleState(),
                                          isPrimaryButton (button),
                                          false, down, button.isEnabled());
    auto area = buttonSurface (button.getLocalBounds().toFloat());
    if (down && button.isEnabled())
        area = area.translated (0.0f, 0.5f);

    // Fit-to-width: never clip the label (BROWSER/EXPAND/HIDE
    // right column, Zeon 2026-12-13). Shrink toward the 11 pt
    // legibility floor only when the text would overflow.
    auto fitted = font.withExtraKerningFactor (0.015f);
    const float availW = area.getWidth() - 12.0f;
    const float textW = juce::GlyphArrangement::getStringWidth (
        fitted, button.getButtonText());
    if (textW > availW && textW > 0.0f)
        fitted = fitted.withHeight (juce::jmax (11.0f,
            fitted.getHeight() * availW / textW));
    // A plaque rivets at both ends — only when the fitted label
    // leaves clear room; tight labels simply get no rivets
    // (the text is never shrunk or crowded for decoration).
    // Drawn here, where the fitted label width is known exactly;
    // fixed to the plaque, so no pressed nudge.
    const float fittedTextW = juce::GlyphArrangement::getStringWidth (
        fitted, button.getButtonText());
    drawPlaqueRivets (g,
                      buttonSurface (button.getLocalBounds().toFloat()),
                      look.rivet, fittedTextW);
    g.setFont (fitted);
    if (button.getToggleState() && button.isEnabled())
    {
        // Faint depth under cream-on-deep-sea text; never under ink
        // on cream, where it would only soften the label.
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawText (button.getButtonText(), area.translated (0.0f, 0.6f),
                    juce::Justification::centred, false);
    }
    g.setColour (look.text);
    g.drawText (button.getButtonText(), area,
                juce::Justification::centred, false);
}

// ---- Dark-surface variant (buttons ON a deep-sea display) ------------
// The cream plaque inverts on a dark screen (EQ display page tabs /
// DYN switch, Viewer slot nav arrows), so those buttons keep their
// context colours — selected gold/sunset, unselected translucent
// deep sea, cream text — but the DRAWING is still this header's:
// same A+C geometry (sail radius, double line, end rivets when the
// label leaves room, soft shadow, focus ring, fit-to-width text
// with the 11 pt floor). Callers supply colours only; no plugin
// hand-draws an ordinary button any more (Zeon, 2026-12-14:
// shared FaflovButton is the sole source for the series button).
struct DarkButtonStyle
{
    juce::Colour fillTop, fillBottom; // equal = flat fill
    juce::Colour border, innerLine, text, rivet;
    float borderWidth = 1.1f;
};

inline void drawDarkButtonBackground (juce::Graphics& g, juce::Button& button,
                                      const DarkButtonStyle& style,
                                      bool highlighted, bool down)
{
    const auto surface = buttonSurface (button.getLocalBounds().toFloat());
    const float radius = buttonRadius (surface);
    const bool enabled = button.isEnabled();

    detail::softShadow (g, surface, radius,
                        ! enabled ? 0.3f : down ? 0.35f
                                  : highlighted ? 1.25f : 1.0f);
    auto top = style.fillTop, bottom = style.fillBottom;
    if (enabled && down)
    {
        top = top.darker (0.08f);
        bottom = bottom.darker (0.08f);
    }
    else if (enabled && highlighted)
    {
        top = top.brighter (0.08f);
        bottom = bottom.brighter (0.08f);
    }
    juce::ColourGradient grad (top, surface.getX(), surface.getY(),
                               bottom, surface.getX(), surface.getBottom(),
                               false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (surface, radius);

    if (style.innerLine.getAlpha() > 0.0f
        && surface.getHeight() >= 22.0f && surface.getWidth() >= 40.0f)
    {
        g.setColour (style.innerLine);
        g.drawRoundedRectangle (surface.reduced (3.0f),
                                juce::jmax (2.0f, radius - 3.0f), 0.8f);
    }
    g.setColour (style.border);
    g.drawRoundedRectangle (surface.reduced (0.5f), radius,
                            style.borderWidth);
    if (enabled && button.hasKeyboardFocus (true))
    {
        g.setColour (juce::Colour (0xffF7CE6B).withAlpha (0.9f));
        g.drawRoundedRectangle (surface.reduced (2.0f),
                                juce::jmax (2.0f, radius - 2.0f), 1.3f);
    }
}

inline void drawDarkButtonText (juce::Graphics& g, juce::TextButton& button,
                                const juce::Font& font,
                                const DarkButtonStyle& style, bool down)
{
    auto area = buttonSurface (button.getLocalBounds().toFloat());
    if (down && button.isEnabled())
        area = area.translated (0.0f, 0.5f);
    auto fitted = font.withExtraKerningFactor (0.015f);
    const float availW = area.getWidth() - 12.0f;
    const float textW = juce::GlyphArrangement::getStringWidth (
        fitted, button.getButtonText());
    if (textW > availW && textW > 0.0f)
        fitted = fitted.withHeight (juce::jmax (11.0f,
            fitted.getHeight() * availW / textW));
    drawPlaqueRivets (g,
                      buttonSurface (button.getLocalBounds().toFloat()),
                      style.rivet,
                      juce::GlyphArrangement::getStringWidth (
                          fitted, button.getButtonText()));
    g.setFont (fitted);
    g.setColour (style.text);
    g.drawText (button.getButtonText(), area,
                juce::Justification::centred, false);
}

// ---- ToggleButton: pill switch + visible label -------------------------
// darkPanel = the switch sits on a navy panel (Plugin Viewer slots):
// cream label, translucent off-track. Everywhere else the label is
// ink on cream. Layout metrics match the pre-shared drawing (38x18
// switch, 30x16 when the button is narrower than 70 px, hull-red LED
// + label shift when on) so no editor layout changes.
inline void drawToggleSwitch (juce::Graphics& g, juce::ToggleButton& button,
                              bool highlighted, bool down,
                              const juce::Font& font, bool darkPanel = false)
{
    using namespace buttonPalette;
    const bool on = button.getToggleState();
    const bool enabled = button.isEnabled();
    const float areaW = (float) button.getWidth();
    const float areaH = (float) button.getHeight();
    // Scale with the caller's (already uiScale-aware) font so the
    // pill grows with the editor instead of staying 38x18 at 200%.
    const float scale = juce::jlimit (0.8f, 2.0f, font.getHeight() / 12.0f);
    const bool compact = areaW < 70.0f * scale;
    const float switchW = (compact ? 30.0f : 38.0f) * scale;
    const float switchH = (compact ? 16.0f : 18.0f) * scale;
    const auto track = juce::Rectangle<float> (darkPanel ? 0.0f : 2.0f,
                                               (areaH - switchH) * 0.5f,
                                               switchW, switchH);
    const float radius = switchH * 0.5f;
    const float mute = enabled ? 1.0f : 0.55f;

    // Track: inset cream when off, deep-sea gradient when on.
    juce::Colour trackTop, trackBottom, trackBorder;
    if (on)
    {
        trackTop    = juce::Colour (0xff2E4657);
        trackBottom = juce::Colour (0xff16242E);
        trackBorder = highlighted ? juce::Colour (0xffE0BE7E) : gold;
    }
    else if (darkPanel)
    {
        trackTop    = juce::Colours::white.withAlpha (0.20f);
        trackBottom = juce::Colours::white.withAlpha (0.10f);
        trackBorder = juce::Colours::white.withAlpha (highlighted ? 0.65f : 0.45f);
    }
    else
    {
        trackTop    = juce::Colour (0xffE3D6BA); // inset: darker at top
        trackBottom = juce::Colour (0xffEFE6D0);
        trackBorder = highlighted ? juce::Colour (0xff9A7F4E) : bronze;
    }
    if (down && enabled)
    {
        trackTop    = trackTop.darker (0.08f);
        trackBottom = trackBottom.darker (0.08f);
    }

    juce::ColourGradient trackGrad (trackTop.withMultipliedAlpha (mute),
                                    track.getX(), track.getY(),
                                    trackBottom.withMultipliedAlpha (mute),
                                    track.getX(), track.getBottom(), false);
    g.setGradientFill (trackGrad);
    g.fillRoundedRectangle (track, radius);
    if (! on && ! darkPanel)
        detail::bevelLine (g, track, radius,
                           juce::Colour (0xff3A2E1A).withAlpha (0.12f * mute),
                           true);
    g.setColour (trackBorder.withMultipliedAlpha (mute));
    g.drawRoundedRectangle (track.reduced (0.5f), radius, 1.0f);

    // Knob: cream gradient ball, bronze rim, soft contact shadow.
    const float knobD = switchH - 5.0f * scale;
    const float knobX = on ? track.getRight() - knobD - 2.5f * scale
                           : track.getX() + 2.5f * scale;
    const float knobY = track.getCentreY() - knobD * 0.5f;
    g.setColour (juce::Colour (0xff3A2E1A).withAlpha (0.22f * mute));
    g.fillEllipse (knobX, knobY + 1.2f, knobD, knobD);
    juce::ColourGradient knobGrad (juce::Colour (0xffFFFDF8).withMultipliedAlpha (mute),
                                   knobX, knobY,
                                   juce::Colour (0xffEADFC6).withMultipliedAlpha (mute),
                                   knobX, knobY + knobD, false);
    g.setGradientFill (knobGrad);
    g.fillEllipse (knobX, knobY, knobD, knobD);
    g.setColour (bronze.withAlpha (0.8f * mute));
    g.drawEllipse (knobX + 0.5f, knobY + 0.5f, knobD - 1.0f, knobD - 1.0f, 0.8f);
    g.setColour (juce::Colours::white.withAlpha (0.7f * mute));
    g.fillEllipse (knobX + knobD * 0.28f, knobY + knobD * 0.16f,
                   knobD * 0.30f, knobD * 0.18f);

    float textX = track.getRight() + (darkPanel ? 5.0f : 8.0f) * scale;
    if (on)
    {
        // Tiny hull-red LED: dark rim + specular dot, sparingly red.
        const float ledY = track.getCentreY() - 3.0f * scale;
        g.setColour (juce::Colour (0xff7E241C).withMultipliedAlpha (mute));
        g.fillEllipse (textX, ledY, 6.0f * scale, 6.0f * scale);
        g.setColour (hullRed.withMultipliedAlpha (mute));
        g.fillEllipse (textX + 0.7f * scale, ledY + 0.7f * scale, 4.6f * scale, 4.6f * scale);
        g.setColour (juce::Colours::white.withAlpha (0.55f * mute));
        g.fillEllipse (textX + 1.6f, ledY + 1.3f, 1.6f, 1.2f);
        textX += (darkPanel ? 9.0f : 10.0f) * scale;
    }

    g.setColour (darkPanel ? creamText.withAlpha (enabled ? 1.0f : 0.55f)
                           : (enabled ? ink : labelGrey.withAlpha (0.58f)));
    // Fit-to-width: never clip the label (BROWSER/EXPAND/HIDE
    // right column, Zeon 2026-12-13). Shrink toward the 11 pt
    // legibility floor only when the text would overflow.
    auto fitted = font.withExtraKerningFactor (0.015f);
    const float availW = areaW - textX - 4.0f;
    const float textW = juce::GlyphArrangement::getStringWidth (
        fitted, button.getButtonText());
    if (textW > availW && textW > 0.0f)
        fitted = fitted.withHeight (juce::jmax (11.0f,
            fitted.getHeight() * availW / textW));
    g.setFont (fitted);
    g.drawText (button.getButtonText(), (int) textX, 0,
                (int) (areaW - textX), (int) areaH,
                juce::Justification::centredLeft, false);
}

// ---- ComboBox shell (preset / mode dropdowns) --------------------------
// Same plaque surface language as the buttons (double line, C
// radius/shadow) so a preset dropdown next to a button reads as
// one family. No end rivets here: the right end carries the
// chevron and the label is a JUCE Label child whose fitted width
// is not known in this call, so rivets could crowd the text.
// buttonX..buttonH is JUCE's chevron area.
inline void drawComboBoxShell (juce::Graphics& g, int width, int height,
                               bool isButtonDown, int buttonX, int buttonY,
                               int buttonW, int buttonH, juce::ComboBox& box)
{
    const bool enabled = box.isEnabled();
    const bool highlighted = enabled && box.isMouseOver (true);
    const auto surface = buttonSurface (
        juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height));
    const auto look = detail::buttonLook (false, false, highlighted,
                                          isButtonDown, enabled);
    detail::paintSurface (g, surface, look,
                          box.hasKeyboardFocus (true) && enabled);

    // Faint divider between the value text and the chevron.
    if (width >= 80)
    {
        g.setColour (buttonPalette::gold.withAlpha (enabled ? 0.35f : 0.18f));
        const float divX = surface.getRight() - 26.0f;
        g.drawLine (divX, surface.getY() + 5.0f,
                    divX, surface.getBottom() - 5.0f, 0.8f);
    }

    const float ax = (float) buttonX + (float) buttonW * 0.5f;
    const float ay = (float) buttonY + (float) buttonH * 0.5f
                     + (isButtonDown && enabled ? 0.5f : 0.0f);
    juce::Path arrow;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f,
                       ax, ay + 3.0f);
    g.setColour (enabled ? buttonPalette::bronzeDeep
                         : buttonPalette::labelGrey.withAlpha (0.45f));
    g.fillPath (arrow);
}

} // namespace faflov
