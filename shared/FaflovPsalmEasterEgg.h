// FaflovPsalmEasterEgg.h — Psalm 23:5-6 easter egg, shared by all Faflov plugins.
//
// Zeon, 2026-12-12 (scroll redesign, replaces the always-on footer
// text): a small scroll (書卷) icon sits above / beside the plugin
// name; clicking it opens a floating card with Psalm 23:5-6 in full
// (KJV, public domain — "my cup runneth over" is the phrase the
// Overflow brand is named after). Click the scroll or the card to
// close. Saves the old 28 px footer strip in every window.
//
// THE TEXT LIVES IN ONE PLACE: the two verse strings below. To swap
// translation later, change them here and nothing else.
//
// Card look (Zeon, 2026-12-12 parchment redesign): the expanded
// card is a kraft-parchment scroll — warm tan paper with procedural
// fibre/speckle texture (deterministic, cached per card size, no
// image asset), wooden rollers with end caps on both sides, curl
// shading where the paper meets the rollers, deep-brown ink text.
// Same parchment on every window (cream or Viewer's deep sea —
// only the drop shadow deepens on dark) so all 8 plugins match.
// The collapsed scroll icon shares the kraft/wood palette.
//
// Modes (compile-time, kMode below):
//   Scroll   (DEFAULT SHIPPING): 36x20 scroll icon, click -> card.
//   FullText (retired A version): both verses printed in a 28 px
//     footer strip, nothing to click. Kept only so the old look is
//     one switch away; kShowFullText mirrors it for older code.
//
// Integration (scroll mode):
//   faflovPsalm::PsalmEasterEgg psalmEgg;              // member
//   psalmEgg.setFont (overflowFonts::uiFont (11.0f));  // embedded Inter
//   psalmEgg.setOnDarkBackground (true);               // Viewer only
//   psalmEgg.setMotionEnabled (motionOn);              // if editor has it
//   addAndMakeVisible (psalmEgg);                      // after controls
//   psalmEgg.setBounds (x, y, 36, 20);                 // above/beside name, in resized()
// Keep >= 16 px clear of the 75/100% size pill (spacing::sm; the
// scroll is its own group, not a sibling control): route x through
// WindowSizeBar::headerScrollX (naturalX) instead of hand-rolling
// a guard, at both window sizes (fixed-size targets, fixed gap).
// The component grows its own bounds to hold the card when expanded
// (upward if there is room, otherwise downward from the scroll) and
// restores the collapsed bounds on close — editors must NOT setBounds
// it again while expanded, and should add it after (above) the
// controls it may float over; it also calls toFront() on open. Only
// the scroll icon and the open card intercept mouse clicks
// (hitTest), so the grown bounds never block controls underneath.
// Legacy placement still works unmodified: given the old full-width
// 28 px footer strip, the scroll simply centres itself in it.
//
// Motion (介面流暢度, 2026-12-14): open/close runs on the shared
// FaflovMotion `standard` spring + VBlank driver; look and
// behaviour are otherwise unchanged, and this stays unannounced.
//
// Font: the editor injects its embedded Inter 11 pt via setFont().
// Verse text is never drawn below 11 pt. The default font is JUCE's
// stock sans, used only if an editor forgets to inject one.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include "FaflovMotion.h" // 介面流暢度 spring + VBlank driver
#include "FaflovSmoothOpen.h" // snapshot helper hides the fade overlay

namespace faflovPsalm
{
// ---------------------------------------------------------------- text
// KJV (public domain). NOTE: use String::fromUTF8 for the literals —
// the plain String (const char*) constructor treats UTF-8 bytes as
// Latin-1 and would render the en dash / middot as mojibake.
inline juce::String verse5()
{
    return juce::String::fromUTF8 (
        "Thou preparest a table before me in the presence of mine enemies: "
        "thou anointest my head with oil; my cup runneth over.");
}

inline juce::String verse6()
{
    return juce::String::fromUTF8 (
        "Surely goodness and mercy shall follow me all the days of my life: "
        "and I will dwell in the house of the LORD for ever.");
}

inline juce::String shortText()
{
    return juce::String::fromUTF8 ("Psalm 23:5–6 · my cup runneth over");
}

// ---------------------------------------------------------------- switch
enum class Mode { Scroll, FullText };
inline constexpr Mode kMode = Mode::Scroll;
// Compat mirror for code written against the A/B switch. Read-only:
// flip kMode, not this.
inline constexpr bool kShowFullText = (kMode == Mode::FullText);

// ---------------------------------------------------------------- component
class PsalmEasterEgg : public juce::Component,
                       public juce::SettableTooltipClient
{
public:
    // Scroll icon footprint (collapsed bounds editors should give it).
    static constexpr int kScrollWidth  = 36;
    static constexpr int kScrollHeight = 20;
    // Series clearance standard (Zeon 2026-12-16, Delay scroll sat
    // too close to the 75%/100% size buttons): at least
    // WindowSizeBar::scrollGapPx (16 px, spacing::sm) clear on
    // BOTH sides of the collapsed scroll bounds, at 100% and at
    // 75% (size buttons + scroll are fixed px, so 75% is the
    // tight case; hitTest expands the icon by 2 px, so the
    // effective trigger clearance is 14 px). Left side routes
    // through headerScrollX(); editors whose right-hand header
    // cluster would come closer than 16 px to the scroll's right
    // edge shift / shrink that cluster instead of moving the
    // scroll back toward the size buttons.
    // Retired footer heights, kept for compat / FullText mode.
    static constexpr int kFullHeight  = 28;
    static constexpr int kShortHeight = 16;
    static int collapsedHeight()
    {
        return kMode == Mode::FullText ? kFullHeight : kScrollHeight;
    }
    static juce::Rectangle<int> scrollSize() { return { kScrollWidth, kScrollHeight }; }

    PsalmEasterEgg()
        : font (juce::Font (juce::FontOptions().withHeight (11.0f)))
    {
        // Deep gold: readable 11 pt text on cream (FullText mode).
        textColour = juce::Colour (0xff8A6D1B);
        if (kMode == Mode::Scroll)
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
            // Shows only if the editor runs a TooltipWindow; harmless
            // otherwise. The hand cursor + hover brighten are the
            // always-on affordances.
            setTooltip (juce::String::fromUTF8 ("Psalm 23:5–6"));
        }
    }

    void setFont (juce::Font f)         { font = f; repaint(); }
    bool isExpanded() const             { return expanded; }

    // Collapsed scroll seat in parent coords, valid even while
    // the card is expanded (bounds grow then). Editors use it
    // to keep painted header text clear of the scroll.
    juce::Rectangle<int> scrollSeatBounds() const
    {
        return collapsedBounds.getWidth() > 0 ? collapsedBounds : getBounds();
    }

    // FullText text colour; in Scroll mode a bright colour also
    // signals "I sit on a dark background" (Viewer passes bright
    // gold) unless setOnDarkBackground() was called explicitly.
    void setTextColour (juce::Colour c)
    {
        textColour = c;
        if (! darkExplicit)
            onDark = c.getPerceivedBrightness() > 0.6f;
        repaint();
    }

    // Cream vs deep-sea adaptation. The parchment card itself is
    // identical either way (light paper reads on both); this only
    // deepens the drop shadows so the scroll lifts off a dark
    // window (Viewer).
    void setOnDarkBackground (bool dark)
    {
        onDark = dark;
        darkExplicit = true;
        repaint();
    }

    // Editors with a Motion toggle forward it here; off = instant
    // open/close. Default on. Animation is the series `standard`
    // spring (介面流暢度, 2026-12-14) driving the same fade + 6 px
    // settle as before, on a VBlank MotionDriver that detaches
    // itself when settled (idle cost zero). Retargeting mid-flight
    // (rapid open/close clicks) keeps velocity instead of
    // replaying a fixed-duration ease.
    void setMotionEnabled (bool enabled) { motionEnabled = enabled; }

    // Open/close the card. Instant (no animation) so test harnesses
    // can screenshot the settled state; mouse clicks animate via
    // setExpandedAnimated(). No-op in FullText mode.
    void setExpanded (bool shouldExpand)
    {
        driver.stop();
        applyExpanded (shouldExpand);
        progressSpring.snapTo (shouldExpand ? 1.0 : 0.0);
        progress = shouldExpand ? 1.0f : 0.0f;
        if (! shouldExpand)
            restoreCollapsedBounds();
        repaint();
    }

    void setExpandedAnimated (bool shouldExpand)
    {
        if (kMode == Mode::FullText || shouldExpand == expanded)
            return;
        if (! motionEnabled)
        {
            setExpanded (shouldExpand);
            return;
        }
        applyExpanded (shouldExpand);   // grows bounds immediately
        // Keep current position + velocity: a click mid-close
        // reverses from where the card physically is.
        progressSpring.setTarget (shouldExpand ? 1.0 : 0.0);
        driver.start (*this, [this] (double dt) { return tick (dt); });
    }

    // Only the scroll icon (and the open card) take clicks; the rest
    // of the grown bounds lets clicks through to controls beneath.
    bool hitTest (int x, int y) override
    {
        if (kMode == Mode::FullText)
            return false;   // printed text: never block the footer
        if (iconRect().expanded (2).contains (x, y))
            return true;
        return progress > 0.0f && cardRectLocal().contains (x, y);
    }

    void paint (juce::Graphics& g) override
    {
        if (kMode == Mode::FullText)
        {
            g.setFont (font);
            g.setColour (textColour);
            const int y0 = (getHeight() - 28) / 2;
            g.drawText (verse5(), 0, y0,      getWidth(), 14,
                        juce::Justification::centred, false);
            g.drawText (verse6(), 0, y0 + 14, getWidth(), 14,
                        juce::Justification::centred, false);
            return;
        }

        if (progress > 0.0f)
            paintCard (g);
        paintScroll (g, iconRect().toFloat());
    }

    void mouseEnter (const juce::MouseEvent&) override
    {
        hovered = true;
        repaint();
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        hovered = false;
        repaint();
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        if (kMode == Mode::Scroll)
            setExpandedAnimated (! expanded);
    }

    void resized() override { rememberCollapsedBounds(); }
    // JUCE calls resized() only on size change; an editor resize that
    // merely moves the 36x20 scroll would leave collapsedBounds stale
    // and shift/clip the icon. moved() covers that case.
    void moved() override   { rememberCollapsedBounds(); }

private:
    // Remember the collapsed bounds the editor gave us so closing
    // restores exactly them. While grown for the card, resized()/moved()
    // fire for the union bounds and must not overwrite.
    void rememberCollapsedBounds()
    {
        if (! boundsGrown)
            collapsedBounds = getBounds();
    }

    // ------------------------------------------------------------ geometry
    // Scroll icon rect in local coords: centred on the collapsed
    // bounds (which stay put while the component grows around them).
    juce::Rectangle<int> iconRect() const
    {
        const auto centre = collapsedBounds.getCentre() - getPosition();
        return { centre.x - 17, centre.y - 9, 34, 18 };
    }

    juce::Rectangle<int> cardRectLocal() const
    {
        return cardBounds - getPosition();
    }

    void applyExpanded (bool shouldExpand)
    {
        if (kMode == Mode::FullText || shouldExpand == expanded)
            return;
        expanded = shouldExpand;
        if (! expanded)
            return;   // bounds restored when the close finishes

        const int parentW = juce::jmax (getParentWidth(),  getWidth());
        const int parentH = juce::jmax (getParentHeight(), getHeight());
        const int cardW = juce::jlimit (200, juce::jmax (200, parentW - 32), 560);
        const int cardH = measureCardHeight (cardW);
        const int cardX = juce::jlimit (8, (parentW - cardW) / 2,
                                        juce::jmax (8, parentW - cardW - 8));

        // Prefer opening upward (footer placement / room above);
        // above the plugin name there is no room, so open downward.
        const int spaceAbove = collapsedBounds.getY() - 6;
        const int spaceBelow = parentH - collapsedBounds.getBottom() - 6;
        cardAbove = spaceAbove >= cardH || spaceAbove > spaceBelow;
        int cardY = cardAbove ? collapsedBounds.getY() - 6 - cardH
                              : collapsedBounds.getBottom() + 6;
        cardY = juce::jlimit (8, cardY, juce::jmax (8, parentH - cardH - 8));
        cardBounds = { cardX, cardY, cardW, cardH };

        boundsGrown = true;
        setBounds (collapsedBounds.getUnion (cardBounds));
        toFront (false);
    }

    void restoreCollapsedBounds()
    {
        boundsGrown = false;
        if (collapsedBounds.getWidth() > 0)
            setBounds (collapsedBounds);
    }

    // ------------------------------------------------------------ animation
    // MotionDriver tick: advance the spring, mirror it into
    // `progress` for paint/hitTest, repaint. Returning false stops
    // the driver (never stop() it from inside its own callback).
    bool tick (double dt)
    {
        const bool moving = progressSpring.advance (dt);
        progress = (float) progressSpring.value();
        if (! moving)
        {
            progress = expanded ? 1.0f : 0.0f;
            if (! expanded)
                restoreCollapsedBounds();
        }
        repaint();
        return moving;
    }

    // ------------------------------------------------------------ drawing
    // Original scroll, kraft-parchment palette to match the card:
    // warm tan paper (with a few fibre flecks) between two wooden
    // rollers with dark-brown end knobs, faint ink lines, seal at
    // centre.
    void paintScroll (juce::Graphics& g, juce::Rectangle<float> r) const
    {
        const float lift = (hovered || expanded) ? 0.14f : 0.0f;
        const auto wood      = juce::Colour (0xffB98A4B).brighter (lift);
        const auto woodLight = juce::Colour (0xffE3C078).brighter (lift);
        const auto woodDeep  = juce::Colour (0xff7A5527).brighter (lift);
        const auto inkBrown  = juce::Colour (0xff4A3319);

        if (hovered)
        {
            g.setColour (wood.withAlpha (0.22f));
            g.fillRoundedRectangle (r.expanded (1.5f), 6.0f);
        }

        // Soft shadow under the scroll.
        g.setColour (juce::Colours::black.withAlpha (onDark ? 0.40f : 0.18f));
        g.fillRoundedRectangle (r.reduced (3.0f, 1.0f).translated (0.0f, 1.5f), 5.0f);

        // Kraft paper.
        const auto paper = r.reduced (5.0f, 2.5f);
        juce::ColourGradient paperGrad (
            juce::Colour (0xffF2E3BC).brighter (lift), paper.getX(), paper.getY(),
            juce::Colour (0xffDFC28A).brighter (lift), paper.getX(), paper.getBottom(),
            false);
        g.setGradientFill (paperGrad);
        g.fillRoundedRectangle (paper, 2.5f);
        g.setColour (woodDeep.withAlpha (0.9f));
        g.drawRoundedRectangle (paper.reduced (0.5f), 2.5f, 1.0f);

        // Fibre flecks (fixed spots — same parchment as the card).
        g.setColour (inkBrown.withAlpha (0.28f));
        const float flecks[][2] = { { 0.18f, 0.30f }, { 0.42f, 0.72f },
                                    { 0.63f, 0.24f }, { 0.81f, 0.66f },
                                    { 0.30f, 0.55f }, { 0.72f, 0.45f } };
        for (const auto& f : flecks)
            g.fillEllipse (paper.getX() + f[0] * paper.getWidth(),
                           paper.getY() + f[1] * paper.getHeight(), 1.3f, 0.9f);

        // Faint ink lines (suggestion of writing, not lettering).
        g.setColour (inkBrown.withAlpha (0.50f));
        const float lx0 = paper.getX() + 4.5f;
        const float lx1 = paper.getRight() - 4.5f;
        const float cy = paper.getCentreY();
        for (int i = -1; i <= 1; ++i)
        {
            const float y = cy + (float) i * 3.5f;
            const float end = (i == 1) ? lx0 + (lx1 - lx0) * 0.62f : lx1;
            g.drawLine (lx0, y, end, y, 1.2f);
        }

        // Rollers: wooden capsules with a light spine.
        for (int side = 0; side < 2; ++side)
        {
            const float rx = side == 0 ? r.getX() + 0.5f : r.getRight() - 6.5f;
            const juce::Rectangle<float> roller (rx, r.getY() + 0.5f, 6.0f,
                                                 r.getHeight() - 1.0f);
            juce::ColourGradient rollerGrad (woodDeep, roller.getX(), 0.0f,
                                             woodLight, roller.getCentreX(), 0.0f,
                                             false);
            rollerGrad.addColour (1.0, wood);
            g.setGradientFill (rollerGrad);
            g.fillRoundedRectangle (roller, 3.0f);
            g.setColour (woodDeep.withAlpha (0.9f));
            g.drawRoundedRectangle (roller.reduced (0.5f), 3.0f, 1.0f);

            // End knobs (dark brown) top and bottom.
            g.setColour (inkBrown);
            g.fillEllipse (roller.getCentreX() - 1.8f, r.getY() - 0.5f, 3.6f, 3.6f);
            g.fillEllipse (roller.getCentreX() - 1.8f, r.getBottom() - 3.1f, 3.6f, 3.6f);
        }

        // Seal: dark-brown disc, gold heart — the sun over the scroll.
        g.setColour (inkBrown);
        g.fillEllipse (r.getCentreX() - 3.0f, cy - 3.0f, 6.0f, 6.0f);
        g.setColour (juce::Colour (0xffF7CE6B).brighter (lift));
        g.fillEllipse (r.getCentreX() - 1.4f, cy - 1.4f, 2.8f, 2.8f);
    }

    // Parchment card: cached paper+rollers image (renderParchment,
    // regenerated only when the card size changes) under live ink
    // text. Per-paint cost is one drawImage + text, so the 200 ms
    // fade stays cheap and the texture never flickers between
    // frames (deterministic seed).
    void paintCard (juce::Graphics& g) const
    {
        // Alpha clamps at 1; the settle offset below still uses the
        // raw spring value, so the standard token's slight overshoot
        // reads as the card settling, not as over-bright paper.
        const float a = juce::jlimit (0.0f, 1.0f, progress);
        // Settle: card rises into place from the scroll side.
        const float dy = (1.0f - progress) * (cardAbove ? 6.0f : -6.0f);
        const auto card = cardRectLocal().toFloat().translated (0.0f, dy);
        const float w = card.getWidth();

        // Stepped soft shadow (no blur); deeper on a dark window so
        // the light parchment separates from the deep sea.
        const float shadowBase = onDark ? 0.09f : 0.05f;
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (juce::Colours::black.withAlpha ((shadowBase + 0.03f * (float) (3 - i)) * a));
            g.fillRoundedRectangle (card.translated (0.0f, 2.0f * (float) i)
                                        .expanded ((float) i * 0.5f), 11.0f);
        }

        const int cw = (int) card.getWidth();
        const int ch = (int) card.getHeight();
        if (parchmentCache.isNull() || parchmentCacheW != cw || parchmentCacheH != ch)
        {
            parchmentCache = renderParchment (cw, ch);
            parchmentCacheW = cw;
            parchmentCacheH = ch;
        }
        g.setOpacity (a);
        g.drawImageAt (parchmentCache, (int) card.getX(), (int) card.getY());
        g.setOpacity (1.0f);

        // Ink text. Side margins clear the rollers (16 px) + curl
        // shading; measureCardHeight uses the same text width.
        const int textW = (int) w - 60;
        const int tx = (int) card.getX() + 30;
        int y = (int) card.getY() + 13;
        g.setFont (font.withHeight (12.0f));
        g.setColour (juce::Colour (0xff5C3D1E).withAlpha (a));
        g.drawText (juce::String::fromUTF8 ("Psalm 23:5–6"),
                    tx, y, textW, 14, juce::Justification::centred, false);
        y += 14 + 4;
        // Manuscript rule under the title, diamond at centre.
        {
            const float cy = (float) y + 0.5f;
            const float cx = card.getCentreX();
            g.setColour (juce::Colour (0xff6B4A26).withAlpha (0.55f * a));
            g.drawLine ((float) tx + 6.0f, cy, cx - 12.0f, cy, 1.0f);
            g.drawLine (cx + 12.0f, cy, (float) (tx + textW) - 6.0f, cy, 1.0f);
            juce::Path diamond;
            diamond.startNewSubPath (cx, cy - 3.5f);
            diamond.lineTo (cx + 3.5f, cy);
            diamond.lineTo (cx, cy + 3.5f);
            diamond.lineTo (cx - 3.5f, cy);
            diamond.closeSubPath();
            g.setColour (juce::Colour (0xff6B4A26).withAlpha (0.80f * a));
            g.fillPath (diamond);
        }
        y += 6;
        g.setFont (font);   // 11 pt, never below
        g.setColour (juce::Colour (0xff382818).withAlpha (a));
        const int lines5 = countWrappedLines (verse5(), (float) textW);
        g.drawFittedText (verse5(), tx, y, textW, lines5 * 14,
                          juce::Justification::centred, lines5, 1.0f);
        y += lines5 * 14 + 5;
        const int lines6 = countWrappedLines (verse6(), (float) textW);
        g.drawFittedText (verse6(), tx, y, textW, lines6 * 14,
                          juce::Justification::centred, lines6, 1.0f);
        y += lines6 * 14 + 7;
        g.setColour (juce::Colour (0xff6B4A26).withAlpha (0.75f * a));
        g.drawText ("tap to close", tx, y, textW, 13,
                    juce::Justification::centred, false);
    }

    // Render the static parchment (paper, texture, curl shading,
    // rollers) once per card size. All randomness comes from a
    // fixed-seed LCG, so every plugin / reopen shows the identical
    // sheet and fade frames never shimmer. Primitive counts scale
    // with area but stay in the hundreds — a one-off ~1 ms render,
    // zero idle cost, no image asset.
    juce::Image renderParchment (int w, int h) const
    {
        juce::Image img (juce::Image::ARGB, w, h, true);
        juce::Graphics g (img);
        const float fw = (float) w, fh = (float) h;

        juce::uint32 rng = 0x9E3779B9u;
        auto next01 = [&rng]()
        {
            rng = rng * 1664525u + 1013904223u;
            return (float) ((rng >> 8) & 0xFFFFFFu) / 16777216.0f;
        };
        auto range = [&next01] (float lo, float hi) { return lo + (hi - lo) * next01(); };

        // Paper sheet between the rollers, top/bottom edges gently
        // uneven (hand-cut), sides tucked under the rollers.
        juce::Path paper;
        paper.startNewSubPath (12.0f, 8.0f);
        paper.quadraticTo (fw * 0.33f, 4.5f, fw * 0.50f, 6.5f);
        paper.quadraticTo (fw * 0.75f, 8.5f, fw - 12.0f, 7.0f);
        paper.lineTo (fw - 12.0f, fh - 8.0f);
        paper.quadraticTo (fw * 0.70f, fh - 4.5f, fw * 0.50f, fh - 6.5f);
        paper.quadraticTo (fw * 0.30f, fh - 8.5f, 12.0f, fh - 7.0f);
        paper.closeSubPath();

        juce::ColourGradient paperGrad (juce::Colour (0xffF2E3BC), 0.0f, 4.0f,
                                        juce::Colour (0xffE0C48C), 0.0f, fh - 4.0f,
                                        false);
        paperGrad.addColour (0.45, juce::Colour (0xffECD6A6));
        g.setGradientFill (paperGrad);
        g.fillPath (paper);

        g.saveState();
        g.reduceClipRegion (paper);

        // Age blotches: soft uneven toning.
        for (int i = 0; i < 12; ++i)
        {
            const float bx = range (0.0f, fw), by = range (0.0f, fh);
            const float br = range (45.0f, 135.0f);
            const auto tone = (i % 3 == 0) ? juce::Colour (0xffC8A05E)
                                           : juce::Colour (0xffFFF3D6);
            juce::ColourGradient blotch (tone.withAlpha (0.13f), bx, by,
                                         tone.withAlpha (0.0f), bx + br, by, true);
            g.setGradientFill (blotch);
            g.fillEllipse (bx - br, by - br, br * 2.0f, br * 2.0f);
        }

        const float area = fw * fh;
        // Fibres: short near-horizontal strokes, dark and light.
        const int fibres = juce::jlimit (60, 260, (int) (area / 850.0f));
        for (int i = 0; i < fibres; ++i)
        {
            const float x = range (14.0f, fw - 14.0f);
            const float y = range (7.0f, fh - 7.0f);
            const float len = range (4.0f, 13.0f);
            const float ang = range (-0.45f, 0.45f);
            const bool dark = next01() < 0.62f;
            g.setColour (dark ? juce::Colour (0xff8A6535).withAlpha (range (0.08f, 0.16f))
                              : juce::Colour (0xffFFF8E6).withAlpha (range (0.08f, 0.16f)));
            g.drawLine (x, y, x + len * std::cos (ang), y + len * std::sin (ang), 0.8f);
        }
        // Speckles: tiny flecks in the pulp.
        const int speckles = juce::jlimit (120, 700, (int) (area / 300.0f));
        for (int i = 0; i < speckles; ++i)
        {
            const float x = range (13.0f, fw - 13.0f);
            const float y = range (6.0f, fh - 6.0f);
            const float s = range (0.8f, 1.7f);
            g.setColour (juce::Colour (0xff7A5527).withAlpha (range (0.08f, 0.22f)));
            g.fillEllipse (x, y, s, s * 0.8f);
        }

        // Curl shading: paper darkens as it rolls toward each
        // roller, with a soft top/bottom falloff.
        const auto shade = juce::Colour (0xff4A3319);
        juce::ColourGradient curlL (shade.withAlpha (0.30f), 12.0f, 0.0f,
                                    shade.withAlpha (0.0f), 46.0f, 0.0f, false);
        g.setGradientFill (curlL);
        g.fillRect (12.0f, 0.0f, 34.0f, fh);
        juce::ColourGradient curlR (shade.withAlpha (0.0f), fw - 46.0f, 0.0f,
                                    shade.withAlpha (0.30f), fw - 12.0f, 0.0f, false);
        g.setGradientFill (curlR);
        g.fillRect (fw - 46.0f, 0.0f, 34.0f, fh);
        juce::ColourGradient shadeT (shade.withAlpha (0.14f), 0.0f, 4.0f,
                                     shade.withAlpha (0.0f), 0.0f, 18.0f, false);
        g.setGradientFill (shadeT);
        g.fillRect (0.0f, 0.0f, fw, 18.0f);
        juce::ColourGradient shadeB (shade.withAlpha (0.0f), 0.0f, fh - 18.0f,
                                     shade.withAlpha (0.16f), 0.0f, fh - 4.0f, false);
        g.setGradientFill (shadeB);
        g.fillRect (0.0f, fh - 18.0f, fw, 18.0f);

        g.restoreState();

        // Paper edge + faint inner manuscript frame.
        g.setColour (juce::Colour (0xffB98F57).withAlpha (0.65f));
        g.strokePath (paper, juce::PathStrokeType (1.2f));
        g.setColour (juce::Colour (0xff8A6535).withAlpha (0.16f));
        g.drawRoundedRectangle (18.0f, 10.0f, fw - 36.0f, fh - 20.0f, 4.0f, 1.0f);

        // Wooden rollers, full card height (taller than the paper,
        // like a real scroll), cylinder shading mirrored per side.
        for (int side = 0; side < 2; ++side)
        {
            const float rx = side == 0 ? 2.0f : fw - 18.0f;
            const juce::Rectangle<float> roller (rx, 0.0f, 16.0f, fh);
            const float gx0 = side == 0 ? rx : rx + 16.0f;
            const float gx1 = side == 0 ? rx + 16.0f : rx;
            juce::ColourGradient wood (juce::Colour (0xff6E4E24), gx0, 0.0f,
                                       juce::Colour (0xff5E421F), gx1, 0.0f, false);
            wood.addColour (0.30, juce::Colour (0xffD9B36C));
            wood.addColour (0.58, juce::Colour (0xffB98A4B));
            g.setGradientFill (wood);
            g.fillRoundedRectangle (roller, 7.0f);
            g.setColour (juce::Colour (0xff4A3319).withAlpha (0.55f));
            g.drawRoundedRectangle (roller.reduced (0.5f), 7.0f, 1.0f);

            // Wood grain: a few vertical wavy strokes.
            g.setColour (juce::Colour (0xff5E421F).withAlpha (0.20f));
            for (int i = 0; i < 3; ++i)
            {
                const float gx = rx + 4.5f + (float) i * 3.5f;
                juce::Path grain;
                grain.startNewSubPath (gx, 10.0f);
                grain.quadraticTo (gx + (i % 2 == 0 ? 1.2f : -1.2f), fh * 0.5f,
                                   gx, fh - 10.0f);
                g.strokePath (grain, juce::PathStrokeType (0.9f));
            }

            // Gold bands near each end.
            g.setColour (juce::Colour (0xffE3C078).withAlpha (0.85f));
            g.drawLine (rx + 1.5f, 13.0f, rx + 14.5f, 13.0f, 1.6f);
            g.drawLine (rx + 1.5f, fh - 13.0f, rx + 14.5f, fh - 13.0f, 1.6f);

            // End caps: concentric ellipses (rolled-paper spiral).
            for (int end = 0; end < 2; ++end)
            {
                const float ey = end == 0 ? 0.0f : fh - 9.0f;
                g.setColour (juce::Colour (0xff8A6535));
                g.fillEllipse (rx + 1.0f, ey, 14.0f, 9.0f);
                g.setColour (juce::Colour (0xff4A3319).withAlpha (0.6f));
                g.drawEllipse (rx + 1.5f, ey + 0.5f, 13.0f, 8.0f, 1.0f);
                g.setColour (juce::Colour (0xffC9A86A));
                g.fillEllipse (rx + 4.0f, ey + 2.0f, 8.0f, 5.0f);
                g.setColour (juce::Colour (0xff5E421F));
                g.fillEllipse (rx + 6.75f, ey + 3.25f, 2.5f, 2.5f);
            }
        }
        return img;
    }

    // Greedy word-wrap line count at the current font — the same
    // advances drawFittedText uses, so the count and the drawing agree.
    int countWrappedLines (const juce::String& text, float maxWidth) const
    {
        int lines = 1;
        float lineW = 0.0f;
        for (const auto& word : juce::StringArray::fromTokens (text, " ", ""))
        {
            const float w = (float) juce::GlyphArrangement::getStringWidthInt (font, word + " ");
            if (lineW > 0.0f && lineW + w > maxWidth)
            {
                ++lines;
                lineW = 0.0f;
            }
            lineW += w;
        }
        return lines;
    }

    int measureCardHeight (int cardW) const
    {
        // Text clears the rollers + curl shading (30 px each side),
        // matching paintCard.
        const float textW = (float) (cardW - 60);
        const int lines = countWrappedLines (verse5(), textW)
                        + countWrappedLines (verse6(), textW);
        // top pad + title + rule + gap + verses + gaps
        // + "tap to close" + bottom pad
        return 13 + 14 + 4 + 6 + lines * 14 + 5 + 7 + 13 + 11;
    }

    juce::Font font;
    juce::Colour textColour;
    juce::Rectangle<int> collapsedBounds;
    juce::Rectangle<int> cardBounds;   // parent coords
    bool expanded = false;
    bool boundsGrown = false;
    bool cardAbove = true;
    bool hovered = false;
    bool onDark = false;
    bool darkExplicit = false;
    bool motionEnabled = true;
    mutable juce::Image parchmentCache;   // per card size, see paintCard
    mutable int parchmentCacheW = 0, parchmentCacheH = 0;
    float progress = 0.0f;             // 0 closed .. 1 open (spring mirror)
    faflov::SpringValue progressSpring =
        faflov::SpringValue::withToken (faflov::motion::standard, 0.0);
    faflov::MotionDriver driver;
};

// ---------------------------------------------------------------- helpers
inline PsalmEasterEgg* findPsalmEgg (juce::AudioProcessorEditor& editor)
{
    for (int i = 0; i < editor.getNumChildComponents(); ++i)
        if (auto* p = dynamic_cast<PsalmEasterEgg*> (editor.getChildComponent (i)))
            return p;
    return nullptr;
}

inline bool writePngSnapshot (juce::AudioProcessorEditor& editor, const juce::File& file)
{
    juce::Image img (juce::Image::RGB, editor.getWidth(), editor.getHeight(), true);
    juce::Graphics g (img);
    editor.paintEntireComponent (g, false);
    // juce::FileOutputStream APPENDS: delete first or re-runs
    // concatenate PNGs and viewers show the oldest (stale) render.
    file.deleteFile();
    juce::FileOutputStream out (file);
    if (! out.openedOk())
        return false;
    juce::PNGImageFormat fmt;
    return fmt.writeImageToStream (img, out);
}

// Screenshot helper for the TestMain --screenshots modes: writes the
// editor once per psalm state into dir —
//   Scroll:   <prefix>-scroll.png and <prefix>-scroll-expanded.png
//             (the expanded shot opens instantly, then closes)
//   FullText: <prefix>-full.png
// NOTE: filenames changed from the A/B era (-short/-short-expanded).
// Returns how many PNGs were written.
inline int snapshotPsalmStates (juce::AudioProcessorEditor& editor,
                                const juce::File& dir,
                                const juce::String& prefix)
{
    dir.createDirectory();
    // Screenshot paints must not catch the smooth-open fade
    // mid-flight: under Xvfb the VBlank driver may not tick,
    // leaving a cream overlay washing out lockup + scroll
    // (2026-12-16 scroll-spacing audit).
    for (int i = 0; i < editor.getNumChildComponents(); ++i)
        if (dynamic_cast<faflov::SmoothOpenOverlay*> (editor.getChildComponent (i)))
            editor.getChildComponent (i)->setVisible (false);
    auto* psalm = findPsalmEgg (editor);
    int n = 0;
    if (kMode == Mode::FullText)
    {
        if (writePngSnapshot (editor, dir.getChildFile (prefix + "-full.png")))
            ++n;
    }
    else
    {
        if (writePngSnapshot (editor, dir.getChildFile (prefix + "-scroll.png")))
            ++n;
        if (psalm != nullptr)
        {
            psalm->setExpanded (true);
            if (writePngSnapshot (editor, dir.getChildFile (prefix + "-scroll-expanded.png")))
                ++n;
            psalm->setExpanded (false);
        }
    }
    return n;
}
} // namespace faflovPsalm
