#pragma once

// FaflovSpacing — series spacing tokens + the A+C card frame.
//
// Style direction (Zeon, 2026-12-14): A 海圖銅牌 Nautical Chart
// as the base (copper-plaque buttons, double-line copper card
// frames) with C 晨光紙藝 Morning Paper breathing room (soft
// shadow, larger sail radius, generous spacing). Mockups:
// faflov/mockups/ui-style-20261214/{README.md,style-A.png,
// style-C.png}. This header is the one place the spacing scale
// and the card-frame drawing live, so paged cards (EQ / Reverb /
// Selah / Viewer folder-tab cards), popover panels and grouped
// control strips all space and frame themselves identically
// instead of each editor hand-rolling margins and hairlines.
//
// Spacing scale: 8 / 16 / 24 / 32 (design px at 100%). Use xs
// between sibling controls in one group, sm for card padding and
// the series 16 px page margin, md between groups, lg between
// major sections. Multiply by the editor's uiScale at the call
// site; the tokens themselves are design-space constants.
//
// Card frame (drawCardFrame): C's soft shadow (stacked alpha
// layers, no blur/cache — same technique as FaflovButton.h, so
// it stays cheap on Zeon's Dell), a near-white cream gradient
// fill, then A's double line: a defined outer copper rule and a
// faint inner hairline inset 3.5 px. Larger radius than the old
// card frames (14 px default) for the sail-curve feel. A dark
// variant keeps the same geometry on deep-sea panels (Viewer /
// Lighthouse stage surfaces) with cream/gold lines.
//
// Plaque rivets (drawPlaqueRivets): the two end dots of A's
// copper nameplate. Drawn ONLY when the centred label leaves
// clear room — rivets must never touch or crowd the text
// (legibility first); callers pass the fitted label width and
// the helper silently skips when it would be tight. Buttons use
// this from FaflovButton.h; card title plaques may too.

#include <juce_gui_basics/juce_gui_basics.h>

namespace faflov
{

namespace spacing
{
    inline constexpr float xs = 8.0f;   // sibling controls, one group
    inline constexpr float sm = 16.0f;  // card padding, page margin
    inline constexpr float md = 24.0f;  // between groups
    inline constexpr float lg = 32.0f;  // between major sections

    inline constexpr int xsPx = 8;
    inline constexpr int smPx = 16;
    inline constexpr int mdPx = 24;
    inline constexpr int lgPx = 32;
}

// Shared A+C palette bits (kept in step with buttonPalette in
// FaflovButton.h; duplicated as literals here so this header
// stands alone for card-only users).
namespace cardPalette
{
    inline const juce::Colour copper     { 0xffB08A3C }; // outer rule
    inline const juce::Colour copperSoft { 0xffC9A86A }; // inner hairline
    inline const juce::Colour mutedGold  { 0xff8A7A5C }; // grey-gold outline/text
    inline const juce::Colour creamTop   { 0xffFFFDF8 }; // near-white (C)
    inline const juce::Colour creamBase  { 0xffF7EEDC }; // warm cream foot
    inline const juce::Colour deepSeaTop { 0xff2E4657 };
    inline const juce::Colour deepSeaBase{ 0xff16242E };
    inline const juce::Colour goldLine   { 0xffE8B84B }; // on dark
}

struct CardStyle
{
    juce::Colour fillTop;
    juce::Colour fillBottom;
    juce::Colour outerLine;
    juce::Colour innerLine;   // alpha carries its faintness
    float radius = 14.0f;     // C sail radius
    float shadowStrength = 1.0f;
    bool fill = true;
};

inline CardStyle cardStyleLight()
{
    CardStyle s;
    s.fillTop    = cardPalette::creamTop;
    s.fillBottom = cardPalette::creamBase;
    s.outerLine  = cardPalette::copper;
    s.innerLine  = cardPalette::copperSoft.withAlpha (0.45f);
    return s;
}

inline CardStyle cardStyleDark()
{
    CardStyle s;
    s.fillTop    = cardPalette::deepSeaTop;
    s.fillBottom = cardPalette::deepSeaBase;
    s.outerLine  = cardPalette::goldLine.withAlpha (0.85f);
    s.innerLine  = cardPalette::goldLine.withAlpha (0.35f);
    return s;
}

namespace detail
{
    // C soft shadow: four stacked layers, wider spread and
    // lower alpha than the button shadow, warm-tinted. No blur,
    // no cache. The caller leaves a few px below the card in
    // its layout (spacing::xs is plenty) or accepts the lowest
    // layer clipping at the component edge.
    inline void cardShadow (juce::Graphics& g,
                            juce::Rectangle<float> rect,
                            float radius, float strength)
    {
        if (strength <= 0.0f)
            return;
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (juce::Colour (0xff3A2E1A)
                             .withAlpha (0.028f * strength * (float) (5 - i)));
            g.fillRoundedRectangle (
                rect.reduced ((float) i * 0.6f, 0.0f)
                    .translated (0.0f, (float) i * 1.1f),
                radius);
        }
    }
} // namespace detail

// Draw the A+C card: soft shadow, cream (or deep-sea) gradient,
// outer copper rule + inner hairline (A double line). Content
// is drawn by the caller afterwards, inside rect reduced by
// spacing::sm. The inner hairline is skipped on small rects
// where it would turn to mush, leaving a single clean rule.
inline void drawCardFrame (juce::Graphics& g,
                           juce::Rectangle<float> rect,
                           const CardStyle& style)
{
    const float radius = juce::jmin (style.radius,
                                     rect.getHeight() * 0.5f);
    detail::cardShadow (g, rect, radius, style.shadowStrength);

    if (style.fill)
    {
        juce::ColourGradient grad (style.fillTop, rect.getX(), rect.getY(),
                                   style.fillBottom, rect.getX(),
                                   rect.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (rect, radius);
    }

    if (style.innerLine.getAlpha() > 0.0f
        && rect.getHeight() >= 36.0f && rect.getWidth() >= 72.0f)
    {
        g.setColour (style.innerLine);
        g.drawRoundedRectangle (rect.reduced (3.5f),
                                juce::jmax (2.0f, radius - 3.5f), 0.8f);
    }

    g.setColour (style.outerLine);
    g.drawRoundedRectangle (rect.reduced (0.5f), radius, 1.1f);
}

inline void drawCardFrame (juce::Graphics& g,
                           juce::Rectangle<float> rect,
                           bool dark = false)
{
    drawCardFrame (g, rect, dark ? cardStyleDark() : cardStyleLight());
}

// ---- Plaque rivets (A copper nameplate end dots) -------------------
// Geometry: rivet centre 8 px in from each end, radius 2.2 px.
// They are drawn only when the centred label (fittedTextWidth)
// clears each rivet by at least 6 px and the plaque is tall
// enough for the dot to sit inside the double line. Returns
// whether the rivets were drawn, so callers/tests can tell.
inline bool plaqueRivetsFit (juce::Rectangle<float> rect,
                             float fittedTextWidth)
{
    constexpr float rivetInset = 8.0f;   // centre from each end
    constexpr float rivetRadius = 2.2f;
    constexpr float minClearance = 6.0f; // rivet edge -> label edge
    if (rect.getHeight() < 20.0f)
        return false;
    const float needed = fittedTextWidth
                       + 2.0f * (rivetInset + rivetRadius + minClearance);
    return rect.getWidth() >= needed;
}

inline bool drawPlaqueRivets (juce::Graphics& g,
                              juce::Rectangle<float> rect,
                              juce::Colour colour,
                              float fittedTextWidth)
{
    if (! plaqueRivetsFit (rect, fittedTextWidth))
        return false;

    constexpr float rivetInset = 8.0f;
    constexpr float rivetRadius = 2.2f;
    const float cy = rect.getCentreY();
    for (const float cx : { rect.getX() + rivetInset,
                            rect.getRight() - rivetInset })
    {
        // Struck-metal dot: base disc, darker lower rim,
        // small top-left specular.
        g.setColour (colour);
        g.fillEllipse (cx - rivetRadius, cy - rivetRadius,
                       rivetRadius * 2.0f, rivetRadius * 2.0f);
        g.setColour (juce::Colour (0xff3A2E1A).withAlpha (0.25f));
        g.drawEllipse (cx - rivetRadius + 0.4f, cy - rivetRadius + 0.7f,
                       rivetRadius * 2.0f - 0.8f,
                       rivetRadius * 2.0f - 0.8f, 0.7f);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillEllipse (cx - rivetRadius * 0.45f, cy - rivetRadius * 0.55f,
                       rivetRadius * 0.7f, rivetRadius * 0.45f);
    }
    return true;
}

} // namespace faflov
