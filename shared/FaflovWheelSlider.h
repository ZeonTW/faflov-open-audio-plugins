#pragma once

// FaflovWheelSlider — ONE shared wheel-stepping helper for every helm
// knob, wine-glass fader and slider in the Faflov series.
//
// Lives here (repo-root shared/) so all plugins — released and
// in-development — use the same behaviour instead of each copying it.
// Include it from a plugin with #include "FaflovWheelSlider.h" and add
// ${CMAKE_CURRENT_SOURCE_DIR}/../shared to that target's includes.
//
// Why a Slider subclass (not a LookAndFeel hook): JUCE's wheel
// behaviour lives in Slider::mouseWheelMove / Slider::Pimpl —
// LookAndFeel has no wheel hook — so the only way to replace it is to
// override mouseWheelMove. This class does that and nothing else; all
// drawing still comes from the plugin's LookAndFeel.
//
// Spec (Zeon, 2026-12-11 — the stock JUCE step is ~15% of range per
// notch, far too coarse):
//   one notch, no modifier .. coarse step: 3 dB (dB params) or 3% of
//                              the full range (every other param)
//   Alt (Win) / Option (Mac) . fine step: 0.1 dB (dB) or 0.1% of range
//   velocity-sensitive ....... the step grows with scroll speed: a lone
//                              notch (or slow scrolling) stays at the
//                              base step; notches arriving within a
//                              250 ms burst accelerate smoothly, capped
//                              at 4x the base step. A single event's
//                              jump is also capped at 25% of the range,
//                              so a fast spin never jumps wildly.
//
// dB rule: the editor passes isDecibels from the parameter's own
// declared unit — RangedAudioParameter::getLabel() trimmed equals
// "dB" (Reverb / AUTO FADE / Rotary declare units that way). The
// Dynamic EQ's parameters carry no unit label, so there the flag
// comes from the control's own text suffix ("dB" — see its
// styleKnob/styleFader). The range comes from the slider itself (set
// by the parameter attachment), so the helper never needs to know
// which parameter it is attached to.

#include <juce_gui_basics/juce_gui_basics.h>

class FaflovWheelSlider : public juce::Slider
{
public:
    FaflovWheelSlider (juce::Slider::SliderStyle style,
                       juce::Slider::TextEntryBoxPosition textBoxPosition,
                       bool isDecibels)
        : juce::Slider (style, textBoxPosition), decibels (isDecibels)
    {
    }

    // Default-constructed (Rotary / TextBoxBelow / non-dB): for
    // editors whose sliders are direct members and get their style
    // and dB-ness applied after construction — call setDecibels()
    // once the control's unit is known. (The Dynamic EQ uses this:
    // its parameters carry no unit label, so the dB flag comes from
    // the control's own text suffix, "dB".)
    FaflovWheelSlider()
        : FaflovWheelSlider (juce::Slider::RotaryVerticalDrag,
                             juce::Slider::TextBoxBelow, false)
    {
    }

    bool isDecibels() const noexcept { return decibels; }
    void setDecibels (bool d) noexcept { decibels = d; }

    void mouseWheelMove (const juce::MouseEvent& e,
                         const juce::MouseWheelDetails& wheel) override
    {
        if (! isEnabled() || ! isScrollWheelEnabled())
        {
            juce::Component::mouseWheelMove (e, wheel);
            return;
        }
        // Never fight a drag.
        if (e.mods.isAnyMouseButtonDown())
            return;

        // Dominant axis, honouring the OS "natural scrolling" reversal
        // — the same axis choice JUCE's own handler makes.
        const float notches = (std::abs (wheel.deltaX) > std::abs (wheel.deltaY)
                                   ? -wheel.deltaX : wheel.deltaY)
                            * (wheel.isReversed ? -1.0f : 1.0f);
        if (notches == 0.0f)
            return;

        const double range = (double) getMaximum() - (double) getMinimum();
        if (range <= 0.0)
            return;

        // --- velocity: notches inside a 250 ms burst accelerate ---
        // A lone notch (or notches > 250 ms apart) stays at 1x. Each
        // further notch in the burst adds 0.5x, up to the 4x cap.
        const auto nowMs = e.eventTime.toMilliseconds();
        if (nowMs - lastWheelMs > 250 || nowMs < lastWheelMs)
            wheelBurst = 0.0;
        lastWheelMs = nowMs;
        wheelBurst += (double) std::abs (notches);
        const double multiplier = 1.0 + juce::jmin (3.0, (wheelBurst - 1.0) * 0.5);

        // --- base step: coarse, or fine with Alt / Option held ---
        const bool fine = e.mods.isAltDown();
        const double baseStep = fine ? (decibels ? 0.1 : range * 0.001)
                                     : (decibels ? 3.0 : range * 0.03);

        // Proportional for smooth (trackpad) deltas, capped per event
        // at 25% of the range so a fling never jumps wildly.
        double delta = baseStep * multiplier * (double) notches;
        delta = juce::jlimit (-range * 0.25, range * 0.25, delta);

        const double newValue = juce::jlimit ((double) getMinimum(),
                                              (double) getMaximum(),
                                              (double) getValue() + delta);
        // sendNotificationSync so the parameter attachment (and the
        // host, for automation) sees the change immediately, exactly
        // as JUCE's own wheel handler notifies.
        setValue (newValue, juce::sendNotificationSync);
    }

    // --- Wine-glass fader drag (audit fix, 2026-12-14) ---
    // The wine level travels only inside the bowl, which occupies
    // the top part of the slider bounds; the stem/foot below it is
    // decoration. Stock JUCE LinearVertical mapping spans the full
    // bounds, so clicking the stem/foot (or the bowl's lower half)
    // jumped the value far from the visible wine level. Editors
    // whose LinearVertical slider is drawn as a wine glass opt in
    // with the bowl's level-travel interval as fractions of the
    // drawn slider height (excluding any text box below): a press
    // then starts a RELATIVE drag -- the value does not move on
    // click anywhere (bowl, stem or foot) -- and dragging the full
    // bowl-travel distance sweeps the full range, so the wine
    // level follows the pointer's movement 1:1. Sliders that never
    // opt in keep stock JUCE mouse behaviour exactly.
    void setWineGlassDrag (float bowlTopFraction, float bowlBottomFraction) noexcept
    {
        wineGlass = bowlBottomFraction > bowlTopFraction;
        wineTopFrac = juce::jlimit (0.0f, 1.0f, bowlTopFraction);
        wineBottomFrac = juce::jlimit (0.0f, 1.0f, bowlBottomFraction);
    }
    bool isWineGlassDragEnabled() const noexcept { return wineGlass; }

    // The drag itself, split from the MouseEvent handlers so the
    // offline harnesses can drive the exact code path.
    void wineGlassDragStart (float y)
    {
        wineDragging = true;
        wineDragStartY = y;
        wineDragStartProportion = valueToProportionOfLength (getValue());
        startedDragging();
        if (onDragStart != nullptr)
            onDragStart();
    }
    void wineGlassDragTo (float y)
    {
        if (! wineDragging)
            return;
        const float textBoxH = getTextBoxPosition() == juce::Slider::TextBoxBelow
                                   ? (float) getTextBoxHeight() : 0.0f;
        const float travelPx = juce::jmax (1.0f,
            (wineBottomFrac - wineTopFrac)
                * juce::jmax (1.0f, (float) getHeight() - textBoxH));
        const double proportion = juce::jlimit (0.0, 1.0,
            wineDragStartProportion
                + (double) (wineDragStartY - y) / (double) travelPx);
        setValue (proportionOfLengthToValue (proportion),
                  juce::sendNotificationSync);
    }
    void wineGlassDragEnd()
    {
        if (! wineDragging)
            return;
        wineDragging = false;
        stoppedDragging();
        if (onDragEnd != nullptr)
            onDragEnd();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (wineGlass && isEnabled()
            && getSliderStyle() == juce::Slider::LinearVertical
            && e.mods.isLeftButtonDown())
        {
            wineGlassDragStart (e.position.y); // no value jump on click
            return;
        }
        juce::Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (wineDragging)
        {
            wineGlassDragTo (e.position.y);
            return;
        }
        juce::Slider::mouseDrag (e);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (wineDragging)
        {
            wineGlassDragEnd();
            return;
        }
        juce::Slider::mouseUp (e);
    }

private:
    bool decibels = false;
    bool wineGlass = false, wineDragging = false;
    float wineTopFrac = 0.0f, wineBottomFrac = 1.0f;
    float wineDragStartY = 0.0f;
    double wineDragStartProportion = 0.0;
    // Velocity state: accumulated |notches| in the current burst, and
    // the event time of the last wheel event (ms since epoch).
    double wheelBurst = 0.0;
    juce::int64 lastWheelMs = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FaflovWheelSlider)
};
