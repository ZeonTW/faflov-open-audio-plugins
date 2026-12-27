// FaflovSmoothOpen.h — series editor-open smoothing (Zeon
// 2026-12-14: other brands' plugins don't "pop" open; ours should
// feel less cheap). 介面流暢度 update (2026-12-14 night): the
// fade now runs on the shared FaflovMotion foundation — one
// VBlank-paced driver + the `snappy` spring token — instead of a
// 60 Hz timer + fixed easing, so the open resolves at the
// display's refresh rate with physical settle. API unchanged;
// every editor keeps calling attachTo() last in its constructor.
//
// Easing helpers remain for one-shot, non-interruptible curves
// (waveform shaping etc.); interactive motion should use
// faflov::SpringValue + motion tokens from FaflovMotion.h.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "FaflovMotion.h"

namespace faflov
{
// ---- Easing (one-shot curves only; see FaflovMotion.h) ----------
inline float clamp01 (float t) { return juce::jlimit (0.0f, 1.0f, t); }

inline float easeOutCubic (float t)
{
    t = clamp01 (t);
    const float u = 1.0f - t;
    return 1.0f - u * u * u;
}

inline float easeInOutCubic (float t)
{
    t = clamp01 (t);
    const float u = -2.0f * t + 2.0f;
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - u * u * u * 0.5f;
}

inline float easeOutQuart (float t)
{
    t = clamp01 (t);
    const float u = 1.0f - t;
    return 1.0f - u * u * u * u;
}

class SmoothOpenOverlay : public juce::Component,
                          private juce::ComponentListener
{
public:
    static juce::Colour creamBackground()   { return juce::Colour (0xffF7F1E3); }
    static juce::Colour deepSeaBackground() { return juce::Colour (0xff1E2A32); }

    SmoothOpenOverlay() = default;
    ~SmoothOpenOverlay() override { detach(); }

    // Attach over `editor`. Call last in the editor constructor.
    // durationMs is retained for API compatibility; the fade is
    // governed by the snappy spring token (perceived ~0.3 s to
    // visually clear, settling without a hard end).
    void attachTo (juce::Component& editor,
                   juce::Colour background = creamBackground(),
                   int durationMs = 200)
    {
        juce::ignoreUnused (durationMs);
        detach();
        bg = background;
        owner = &editor;
        editor.setOpaque (true);
        setInterceptsMouseClicks (false, false);
        setOpaque (false);
        editor.addAndMakeVisible (this);
        setBounds (editor.getLocalBounds());
        toFront (false);
        editor.addComponentListener (this);
        alphaSpring = SpringValue::withToken (motion::snappy, 1.0);
        alphaSpring.setTarget (0.0);
        holdRemaining = 0.034; // first frames: UI paints underneath
        finished = false;
        driver.start (*this, [this] (double dt) { return tick (dt); });
    }

    bool isFinished() const { return finished; }
    float currentAlpha() const { return (float) alphaSpring.value(); }

    void paint (juce::Graphics& g) override
    {
        const float a = currentAlpha();
        if (a <= 0.001f)
            return;
        g.setColour (bg.withAlpha (juce::jlimit (0.0f, 1.0f, a)));
        g.fillRect (getLocalBounds());
    }

private:
    bool tick (double dt)
    {
        if (holdRemaining > 0.0)
        {
            holdRemaining -= dt;
            toFront (false); // stay above children built after attach
            return true;
        }
        const bool moving = alphaSpring.advance (dt);
        repaint();
        if (! moving || alphaSpring.value() <= 0.002)
        {
            alphaSpring.snapTo (0.0);
            finished = true;
            setVisible (false);
            // Return false: the driver stops itself after this
            // tick (stopping it from inside its own callback
            // would destroy the std::function mid-call).
            if (owner != nullptr)
            {
                owner->removeComponentListener (this);
                owner = nullptr;
            }
            return false;
        }
        return true;
    }

    void detach()
    {
        driver.stop();
        if (owner != nullptr)
        {
            owner->removeComponentListener (this);
            owner = nullptr;
        }
    }

    void componentMovedOrResized (juce::Component& c, bool, bool wasResized) override
    {
        if (wasResized && &c == owner)
            setBounds (c.getLocalBounds());
    }

    juce::Component* owner = nullptr;
    juce::Colour bg = creamBackground();
    SpringValue alphaSpring = SpringValue::withToken (motion::snappy, 1.0);
    MotionDriver driver;
    double holdRemaining = 0.0;
    bool finished = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SmoothOpenOverlay)
};
} // namespace faflov
