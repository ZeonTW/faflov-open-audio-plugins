// FaflovWindowSize.h — series fixed-ratio window sizing.
//
// Zeon 2026-12-16: "UI 的尺寸按鈕只有靠近左邊的範圍按得到很詭異，
// 而且也不是等比例放小，放小後直接縮成看不到介面，不如只做
// 100% 75% 全系列都是" — so the ladder is now exactly two steps,
// 75% and 100%, shown as two direct plaque buttons in the header
// right of the plugin name. No icon, no popover panel, no menu
// (series rule: buttons, not menus). One click = one size.
//
// Why the old icon+popover could feel like "only the left part
// clicks" (structural causes removed here, not patched over):
//   * The clickable surface was two different rects in two
//     states (62x26 icon, then a 224x70 popover card whose cells
//     were computed from a clamped union bounds), so what you
//     saw and what received the click were only indirectly the
//     same thing; any sibling overlay raised after the bar
//     (window frame / Psalm scroll / page controls all call
//     toFront() in resized()) could cover part of it, and the
//     popover also closed on focusLost — Live's embedded view
//     is known to refuse keyboard focus ("embedded view didn't
//     want focus" in Zeon's log), which could shut the card
//     before a cell was reachable.
//   * Now: the component bounds ARE the two buttons, hitTest is
//     the whole bounds, each button's painted rect is its hit
//     rect, and the bar is alwaysOnTop within the editor so no
//     sibling overlay can cover any part of either button.
//     There is no panel, no global click listener and no focus
//     grab to go wrong. The whole 44x26 px of each button is
//     clickable at both sizes (fixed px, never scaled down).
//
// Sizing model (unchanged in principle, two steps only):
//   * Every editor has ONE design (base) size and a fixed
//     aspect ratio. Choosing 75% sets the window to exactly
//     0.75 x base in BOTH dimensions (roundToInt per axis, so
//     at most 1 px rounding); editors lay out with
//     uiScale = min(w/baseW, h/baseH), so content scales
//     proportionally. 75% is the floor — nothing shrinks to
//     invisibility any more (the old 25/50% steps did: layout
//     kept shrinking while the 11 px type floor held text
//     size, so controls squeezed/overlapped instead of
//     scaling). Text still never goes below the 11 px floor,
//     so at 75% labels are relatively a little larger than a
//     pure photographic scale — deliberate legibility, and
//     layouts are checked at 75% for squeeze.
//   * The editor is declared resizable to the host (no corner
//     resizer) with resize limits [75% step .. base] and a
//     fixed-aspect constrainer: with canResize() == false some
//     hosts ignore/clamp the programmatic resizeView request.
//     Host edge-drag is bounded by the same limits/aspect.
//     Re-choosing the current step re-sends the size request,
//     so recovery from a host clamp is always one click.
//   * Adaptive fit: the chosen scale is capped so the window
//     fits the display user area (92% wide / 90% high), so
//     100% of a base larger than the screen (Plugin Viewer
//     1520x1040, Lighthouse wide 1600) shrinks to fit instead
//     of being cropped. JUCE reports userArea in logical
//     pixels, so Windows display scaling (e.g. 175%) is
//     already accounted for. When the fit cap (or a host
//     clamp/drag) makes the effective size differ from the
//     chosen step, the chosen button shows the EFFECTIVE
//     percent (e.g. "79%") instead of pretending — clicking
//     it re-sends the request. Viewer note: this only sizes
//     the Viewer window; the hosted-plugin zoom control is a
//     separate Viewer feature and is untouched.
//   * First-open default is 100% (fit cap still applies).
//     The choice is remembered per plugin (user app-data /
//     Faflov / ui-size-<id>.txt, storing the percent value).
//   * Migration: every legacy value below 100 maps to 75 —
//     stored 25/50/70/85, S, legacy index 0, legacy scale
//     <= 0.90 — and 100/M/L/index 1-2/scale > 0.90 map to 100.
//     FAFLOV_UI_SIZE_PCT accepts 75/100 and maps any legacy
//     25/50/70/85 to 75 (forces that exact percentage, no fit
//     cap, nothing saved — test harnesses/screenshots).
//     selectPercent() applies the same mapping, so old test
//     or support calls land on the nearest surviving step.
//
// Header anchoring: the lockup (shared/FaflovHeaderLockup.h)
// puts the plugin name at a known design position — name
// starts at x=128 (16 margin + 112) at lockup scale 1, spaced
// capitals Inter Bold 19 pt. nameRightDesign() reproduces that
// width from Inter advance widths. Most editors scale the
// lockup with the window (Scaled); a few keep it fixed
// (Plugin Viewer, Lighthouse wide) or floored (AUTO FADE) —
// attach()/setBaseSize() take the mode so the buttons still
// land right of the name. The group is clamped inside the
// window so it can never be pushed off-screen.
// Original implementation; percentage size buttons are a
// common functional pattern, drawn in Faflov's own
// deep-sea/gold/cream language, not copied from any vendor.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include "FaflovSpacing.h" // A+C palette tokens
#include "FaflovType.h"    // series type tokens

namespace faflov
{
class WindowSizeBar : public juce::Component,
                      public juce::TooltipClient,
                      private juce::ComponentListener
{
public:
    static constexpr int percents[2] = { 75, 100 };
    static constexpr float scales[2] = { 0.75f, 1.00f };
    static constexpr int numSteps = 2;
    // One button; the group is two buttons + gap. Fixed px at
    // both sizes so the way back up is always a full-size
    // target. buttonWidth/Height name the whole group (the
    // component bounds) for older callers/tests.
    static constexpr int cellWidth = 44;
    static constexpr int cellGap = 6;
    static constexpr int buttonWidth = cellWidth * 2 + cellGap; // 94
    static constexpr int buttonHeight = 26;
    static constexpr float nameGapPx = 22.0f;

    // How the editor's header lockup scales with the window.
    enum class AnchorMode
    {
        scaled,       // lockup scales with the design size
        fixedLockup,  // lockup drawn at lockupFactor regardless
        flooredLockup // lockup scale = max (ui scale, floor)
    };

    WindowSizeBar() = default;
    ~WindowSizeBar() override { detach(); }

    static int indexForPercent (int percent)
    {
        for (int i = 0; i < numSteps; ++i)
            if (percents[i] == percent)
                return i;
        return -1;
    }

    // Nearest surviving step for any legacy/current percent:
    // 100 stays 100, everything below (25/50/70/85) becomes 75.
    static int migratedIndex (int percent)
    {
        return indexForPercent (percent >= 100 ? 100 : 75);
    }

    // Parse a stored ui-size file. Accepts current percents,
    // migrates legacy percents (25/50/70/85 -> 75) and the old
    // S/M/L encodings (letter, index 0/1/2, scale 0.8/1.0/1.25).
    // -1 = nothing usable.
    static int parseStoredIndex (const juce::String& raw)
    {
        const auto text = raw.trim().toUpperCase();
        if (text.isEmpty())
            return -1;
        if (text == "S") return indexForPercent (75);
        if (text == "M" || text == "L") return indexForPercent (100);
        if (text.containsOnly ("0123456789"))
        {
            const int value = text.getIntValue();
            if (value == 0) return indexForPercent (75);  // legacy index S
            if (value == 1 || value == 2)
                return indexForPercent (100);             // legacy M/L
            if (value >= 10 && value <= 200)
                return migratedIndex (value);             // any percent
            return -1;
        }
        const double value = text.getDoubleValue();
        if (value > 0.0 && value < 2.0) // legacy scale 0.25..1.25
            return indexForPercent (value <= 0.90 ? 75 : 100);
        return -1;
    }

    // Design-space x of the plugin name's right edge at lockup
    // scale 1 (see header comment). Inter Bold advance widths
    // (em fractions) for spaced capitals at 19 pt, JUCE height
    // factor 0.79, name origin x=128.
    static float nameRightDesign (const juce::String& displayName)
    {
        static constexpr float advance[27] = {
            0.7466f, 0.6616f, 0.7397f, 0.7222f, 0.6074f, 0.5869f, // A-F
            0.7505f, 0.7471f, 0.2808f, 0.5845f, 0.7192f, 0.5654f, // G-L
            0.9316f, 0.7622f, 0.7705f, 0.6479f, 0.7769f, 0.6567f, // M-R
            0.6548f, 0.6675f, 0.7319f, 0.7466f, 1.0376f, 0.7383f, // S-X
            0.7310f, 0.6641f, 0.2368f                              // Y Z space
        };
        const auto name = displayName.toUpperCase();
        float em = 0.0f;
        for (int i = 0; i < name.length(); ++i)
        {
            if (i > 0)
                em += advance[26]; // spaced capitals: space between
            const auto c = name[i];
            em += (c >= 'A' && c <= 'Z') ? advance[c - 'A'] : advance[26];
        }
        return 128.0f + em * 19.0f * 0.79f;
    }

    // Effective scale after the screen-fit cap. Pure form (area
    // passed in) so the fit math is testable without a display.
    static float fittedScaleForArea (float areaW, float areaH,
                                     int baseW, int baseH, float requested)
    {
        if (baseW <= 0 || baseH <= 0 || areaW < 200.0f || areaH < 200.0f)
            return requested;
        const float cap = juce::jmin (areaW * 0.92f / (float) baseW,
                                      areaH * 0.90f / (float) baseH);
        // Never upscale past the request; the tiny floor only
        // guards against a degenerate area, fit wins otherwise.
        return juce::jmax (0.10f, juce::jmin (requested, cap));
    }

    static float fittedScale (int baseW, int baseH, float requested)
    {
        const auto* display = juce::Desktop::getInstance().getDisplays()
                                  .getPrimaryDisplay();
        if (display == nullptr)
            return requested;
        const auto area = display->userArea;
        return fittedScaleForArea ((float) area.getWidth(),
                                   (float) area.getHeight(),
                                   baseW, baseH, requested);
    }

    static juce::Point<int> fittedSize (int baseW, int baseH, float requested)
    {
        const float s = fittedScale (baseW, baseH, requested);
        return { juce::roundToInt ((float) baseW * s),
                 juce::roundToInt ((float) baseH * s) };
    }

    // First-open default: design size; the fit cap shrinks
    // oversize bases to the display and the chosen button
    // shows the effective percent.
    static int defaultIndex() { return indexForPercent (100); }

    // Attach to `editor`, declare host resize limits/aspect,
    // apply the stored (or default) size, and seat the two
    // buttons right of the plugin name in the header. Call
    // where setResizable() used to be. `lockupFactor` corrects
    // editors whose lockup rect height is not the 42-unit
    // design height; `lockupFloor` is the AUTO FADE lockup
    // floor. `showControl=false` keeps the sizing behaviour
    // but hides the buttons (fixed-size plugin option).
    void attach (juce::Component& editor, const juce::String& pluginId,
                 int baseW, int baseH, const juce::String& displayName,
                 bool darkTheme = false,
                 AnchorMode mode = AnchorMode::scaled,
                 float lockupFactor = 1.0f, float lockupFloor = 0.9f,
                 float headerCentreY = 37.0f, bool showControl = true)
    {
        detach();
        owner = &editor;
        id = pluginId;
        baseWidth = baseW;
        baseHeight = baseH;
        name = displayName;
        dark = darkTheme;
        anchorMode = mode;
        anchorFactor = lockupFactor;
        anchorFloor = lockupFloor;
        centreYDesign = headerCentreY;
        controlShown = showControl;
        index = loadIndex();
        applyHostLimits();
        setInterceptsMouseClicks (controlShown, false);
        setWantsKeyboardFocus (false); // never steal DAW keys
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setTitle ("Window size");
        editor.addChildComponent (this);
        setVisible (controlShown);
        // No sibling overlay (frame, Psalm scroll, page cards)
        // may cover any part of either button — the structural
        // fix for "only the left part clicks".
        setAlwaysOnTop (controlShown);
        editor.addComponentListener (this);
        applySize();
        layoutControl();
        toFront (false);
    }

    // Lighthouse wide/portrait: same percentage, new base size.
    void setBaseSize (int baseW, int baseH, bool resizeWindow = true,
                      AnchorMode mode = AnchorMode::scaled,
                      float lockupFactor = 1.0f, float headerCentreY = 37.0f)
    {
        baseWidth = baseW;
        baseHeight = baseH;
        anchorMode = mode;
        anchorFactor = lockupFactor;
        centreYDesign = headerCentreY;
        applyHostLimits();
        if (resizeWindow && owner != nullptr)
            applySize();
        layoutControl();
    }

    int currentIndex() const { return index; }
    int currentPercent() const { return percents[index]; }
    float currentScale() const { return scales[index]; }
    bool isControlShown() const { return controlShown; }

    // Percent the window actually is right now (fit cap or a
    // host clamp may differ from the chosen step).
    int effectivePercent() const
    {
        if (owner == nullptr || baseWidth <= 0)
            return currentPercent();
        return juce::jlimit (1, 999, juce::roundToInt (
            100.0f * (float) owner->getWidth() / (float) baseWidth));
    }

    // Owner-space rect of the whole two-button group, for
    // layout neighbours (Psalm scroll) and tests/screenshots.
    juce::Rectangle<int> buttonBoundsInOwner() const
    {
        return getBounds();
    }
    // Owner-space rect of one button (0 = 75%, 1 = 100%).
    juce::Rectangle<int> cellBoundsInOwner (int cell) const
    {
        return cellRect (cell).translated (getX(), getY());
    }
    int headerButtonRight() const { return getRight(); }

    // Minimum clear gap between the size pill and the header
    // scroll icon beside it (Zeon, 2026-12-16: Delay's scroll sat
    // too close). The scroll is a separate group from the pill,
    // so the series spacing token is sm (16), not xs (8, sibling
    // controls in one group). Actual px at both 100% and 75%:
    // pill and scroll are fixed-size targets, so the gap must not
    // shrink with the window either.
    static constexpr int scrollGapPx = spacing::smPx; // 16
    // Scroll x for an editor's natural (design) position, pushed
    // right only as far as the safe gap requires. Every header
    // scroll placement goes through here so the series cannot
    // drift back to hand-rolled +8 guards.
    int headerScrollX (int naturalX) const
    {
        return juce::jmax (naturalX, headerButtonRight() + scrollGapPx);
    }

    // --- retired popover API (kept so older test harnesses
    // compile; there is no panel any more) -------------------
    bool isPanelOpen() const { return false; }
    void setPanelOpen (bool) { repaint(); }
    juce::Rectangle<int> panelBoundsInOwner() const
    {
        return buttonBoundsInOwner();
    }
    juce::MouseListener* globalListenerForTest()
    {
        return &dummyListener;
    }

    // Choose a percentage (mouse, tests, support share this
    // path). Legacy percents migrate (see header). Re-choosing
    // the current step still re-sends the size request: if the
    // host clamped/refused the last resize, pressing the same
    // button again is the recovery, not a no-op.
    void selectPercent (int percent)
    {
        index = migratedIndex (percent);
        if (! forceExact)
            saveIndex();
        applySize(); // owner resize re-seats the buttons
        layoutControl();
        toFront (false);
        repaint();
    }

    juce::String getTooltip() override
    {
        const int effective = effectivePercent();
        if (std::abs (effective - currentPercent()) > 1)
            return "Window size: showing " + juce::String (effective)
                 + "% (fit to screen). Click 75% or 100%.";
        return "Window size: click 75% or 100%";
    }

    // The whole component is the two buttons; every pixel of
    // each painted button is clickable, gap included (it maps
    // to the nearer button).
    bool hitTest (int x, int y) override
    {
        return controlShown && getLocalBounds().contains (x, y);
    }

    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < numSteps; ++i)
            paintCell (g, i);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! controlShown || e.eventComponent != this)
            return;
        const int cell = cellAt (e.position.toInt());
        if (cell >= 0)
            selectPercent (percents[cell]);
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const int cell = cellAt (e.position.toInt());
        if (cell != hoverCell)
        {
            hoverCell = cell;
            repaint();
        }
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        hoverCell = -1;
        repaint();
    }

private:
    // Never registered; only backs globalListenerForTest().
    struct DummyListener : public juce::MouseListener {};
    DummyListener dummyListener;

    // Host size negotiation: resizable (no corner resizer),
    // limits [75% step .. design size], fixed aspect.
    void applyHostLimits()
    {
        auto* e = dynamic_cast<juce::AudioProcessorEditor*> (owner);
        if (e == nullptr || baseWidth <= 0 || baseHeight <= 0)
            return;
        e->setResizable (true, false);
        e->setResizeLimits (juce::roundToInt ((float) baseWidth * scales[0]),
                            juce::roundToInt ((float) baseHeight * scales[0]),
                            baseWidth, baseHeight);
        if (auto* constrainer = e->getConstrainer())
            constrainer->setFixedAspectRatio ((double) baseWidth
                                              / (double) baseHeight);
    }

    // ---- geometry -------------------------------------------------
    float uiScaleApprox() const
    {
        if (owner == nullptr || baseWidth <= 0 || baseHeight <= 0)
            return 1.0f;
        return juce::jmin ((float) owner->getWidth() / (float) baseWidth,
                           (float) owner->getHeight() / (float) baseHeight);
    }

    void layoutControl()
    {
        if (owner == nullptr)
            return;
        const float ui = uiScaleApprox();
        const float nameRight = nameRightDesign (name);
        float anchorX = 0.0f, centreY = 0.0f;
        switch (anchorMode)
        {
            case AnchorMode::scaled:
                anchorX = nameRight * anchorFactor * ui + nameGapPx;
                centreY = centreYDesign * ui;
                break;
            case AnchorMode::fixedLockup:
                anchorX = 16.0f + (nameRight - 16.0f) * anchorFactor
                        + nameGapPx;
                centreY = centreYDesign;
                break;
            case AnchorMode::flooredLockup:
            {
                const float lockup = juce::jmax (ui, anchorFloor);
                anchorX = 16.0f * ui + (nameRight - 16.0f) * lockup
                        + nameGapPx;
                centreY = 16.0f * ui + 21.0f * lockup;
                break;
            }
        }
        // Always fully inside the window: with a long name on a
        // fixed lockup the group slides left rather than
        // leaving the screen.
        const int x = juce::jlimit (4, juce::jmax (4, owner->getWidth()
                                                        - buttonWidth - 4),
                                    juce::roundToInt (anchorX));
        const int y = juce::jlimit (4, juce::jmax (4, owner->getHeight()
                                                        - buttonHeight - 4),
                                    juce::roundToInt (centreY)
                                        - buttonHeight / 2);
        setBounds (x, y, buttonWidth, buttonHeight);
        toFront (false);
    }

    juce::Rectangle<int> cellRect (int i) const
    {
        return { i * (cellWidth + cellGap), 0, cellWidth, buttonHeight };
    }

    int cellAt (juce::Point<int> pos) const
    {
        if (! getLocalBounds().contains (pos))
            return -1;
        // Gap maps to the nearer button: no dead pixels.
        return pos.x < cellWidth + cellGap / 2 ? 0 : 1;
    }

    // ---- painting ---------------------------------------------------
    void paintCell (juce::Graphics& g, int i)
    {
        // A+C plaque: current = deep sea with gold border and
        // cream text; other = near-white cream, copper double
        // line. On dark headers the idle plaque stays cream so
        // it reads over deep sea (same as the old popover card).
        const auto cell = cellRect (i).toFloat().reduced (0.5f);
        const bool current = i == index;
        const float radius = 8.0f; // C sail radius, cell scale
        if (current)
        {
            juce::ColourGradient on (juce::Colour (0xff33566E),
                                     cell.getX(), cell.getY(),
                                     juce::Colour (0xff1B3549),
                                     cell.getX(), cell.getBottom(), false);
            g.setGradientFill (on);
            g.fillRoundedRectangle (cell, radius);
            g.setColour (cardPalette::goldLine.withAlpha (0.50f));
            g.drawRoundedRectangle (cell.reduced (3.0f), radius - 3.0f, 0.8f);
            g.setColour (cardPalette::goldLine);
            g.drawRoundedRectangle (cell, radius, 1.2f);
            g.setColour (juce::Colour (0xffF7F1E3));
        }
        else
        {
            g.setColour (juce::Colour (i == hoverCell ? 0xffF6EAD0
                                                      : 0xffFFFDF8));
            g.fillRoundedRectangle (cell, radius);
            g.setColour (cardPalette::copperSoft.withAlpha (0.50f));
            g.drawRoundedRectangle (cell.reduced (3.0f), radius - 3.0f, 0.8f);
            g.setColour (dark ? cardPalette::goldLine.withAlpha (0.80f)
                              : cardPalette::copper);
            g.drawRoundedRectangle (cell, radius, 1.0f);
            g.setColour (juce::Colour (0xff453C33));
        }
        // The chosen button tells the truth when the fit cap /
        // host clamp shrank the window below the chosen step.
        int shown = percents[i];
        if (current)
        {
            const int effective = effectivePercent();
            if (std::abs (effective - shown) > 1)
                shown = effective;
        }
        g.setFont (juce::Font (juce::FontOptions (type::value,
                                                 juce::Font::bold)));
        g.drawText (juce::String (shown) + "%", cell,
                    juce::Justification::centred, false);
    }

    // ---- storage / sizing -------------------------------------------
    juce::File storeFile() const
    {
        return juce::File::getSpecialLocation (
                   juce::File::userApplicationDataDirectory)
            .getChildFile ("Faflov")
            .getChildFile ("ui-size-" + id + ".txt");
    }

    int loadIndex()
    {
        const auto env = juce::SystemStats::getEnvironmentVariable (
                             "FAFLOV_UI_SIZE_PCT", "").trim();
        if (env.isNotEmpty() && env.containsOnly ("0123456789"))
        {
            forceExact = true;
            return migratedIndex (env.getIntValue());
        }
        const auto f = storeFile();
        if (f.existsAsFile())
        {
            const int stored = parseStoredIndex (f.loadFileAsString());
            if (stored >= 0)
                return stored;
        }
        return defaultIndex();
    }

    void saveIndex() const
    {
        auto f = storeFile();
        f.getParentDirectory().createDirectory();
        f.replaceWithText (juce::String (percents[index]));
    }

    void applySize()
    {
        if (owner == nullptr)
            return;
        if (forceExact)
        {
            owner->setSize (juce::roundToInt ((float) baseWidth * scales[index]),
                            juce::roundToInt ((float) baseHeight * scales[index]));
            return;
        }
        const auto size = fittedSize (baseWidth, baseHeight, scales[index]);
        owner->setSize (size.x, size.y);
    }

    void detach()
    {
        if (owner != nullptr)
        {
            owner->removeComponentListener (this);
            owner = nullptr;
        }
    }

    void componentMovedOrResized (juce::Component& c, bool, bool wasResized) override
    {
        if (wasResized && &c == owner)
        {
            // Re-seat the buttons and repaint: the chosen
            // button's label is the effective percent, which a
            // host clamp/drag may have just changed.
            layoutControl();
            repaint();
        }
    }

    juce::Component* owner = nullptr;
    juce::String id, name;
    int baseWidth = 1024, baseHeight = 640;
    int index = 1; // 100%
    bool dark = false;
    bool controlShown = true;
    bool forceExact = false; // FAFLOV_UI_SIZE_PCT test/support override
    int hoverCell = -1;
    AnchorMode anchorMode = AnchorMode::scaled;
    float anchorFactor = 1.0f, anchorFloor = 0.9f, centreYDesign = 37.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WindowSizeBar)
};
} // namespace faflov
