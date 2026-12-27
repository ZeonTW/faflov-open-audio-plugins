// FaflovMotion.h — 「介面流暢度」series motion foundation
// (Zeon 2026-12-14: iOS-grade fluidity, 學物理不學皮膚 — learn
// the physics, not the skin; see faflov/ios-ui-ip-20261214.md).
//
// Three parts, used by every editor instead of ad-hoc timers and
// fixed-duration easing curves:
//
//  1. SpringValue — a true stateful damped oscillator (position +
//     velocity + target), parameterised the way designers think:
//     duration (perceived seconds) and bounce (0 = critically
//     damped, no overshoot; 0.15-0.3 = gentle life). Retargeting
//     mid-flight keeps velocity, so rapid clicks / direction
//     changes continue instead of replaying — the core of the
//     fluid feel. Pure math, no JUCE dependency in the spring
//     itself, unit-testable headless.
//
//  2. Motion tokens — the whole series uses exactly three:
//       snappy   0.30s / 0.00  buttons, tabs, toggles, indicators
//       standard 0.45s / 0.15  card flips, panels, page turns
//       gentle   0.60s / 0.00  large fades, editor open
//     No per-plugin hand-tuned durations; if a motion does not
//     fit a token, the design is wrong, not the token.
//
//  3. MotionDriver — one VBlankAttachment per animated component
//     (JUCE 8.0.14: callback receives the presentation timestamp,
//     so every spring in an editor shares one clock and phase).
//     The tick callback returns false when everything has settled
//     and the driver detaches itself: idle editors cost zero.
//     A watchdog timer covers environments where VBlank never
//     fires (headless screenshot harness, some remote-desktop /
//     hidden-window cases): if no VBlank arrives for >60 ms while
//     running, the driver ticks at 60 Hz from the timer instead,
//     so animations always complete. Repaint discipline stays the
//     caller's job: repaint only the dirty rect.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <functional>

namespace faflov
{

// ---- Motion tokens -------------------------------------------------
struct MotionToken
{
    double duration; // perceived seconds
    double bounce;   // 0 = no overshoot, 0.15-0.3 = gentle life
};

namespace motion
{
    inline constexpr MotionToken snappy   { 0.30, 0.00 };
    inline constexpr MotionToken standard { 0.45, 0.15 };
    inline constexpr MotionToken gentle   { 0.60, 0.00 };

    // Series-wide reduced-motion switch (MOTION toggles in editors
    // set their local flag; this is the global override a future
    // settings page / OS preference can drive). When true, springs
    // snap instantly and drivers finish in one tick.
    inline bool& reducedMotionFlag()
    {
        static bool flag = false;
        return flag;
    }
    inline bool reducedMotion() { return reducedMotionFlag(); }
    inline void setReducedMotion (bool r) { reducedMotionFlag() = r; }
} // namespace motion

// ---- True spring ---------------------------------------------------
// Semi-implicit Euler with substeps capped at 1/480 s: stable for
// every token at any frame rate, trivially cheap (a hundred live
// springs are still unmeasurable on the message thread).
class SpringValue
{
public:
    SpringValue() { setToken (motion::standard); }
    explicit SpringValue (double initial) : x (initial), target (initial)
    {
        setToken (motion::standard);
    }

    void setToken (MotionToken t)
    {
        token = t;
        const double omega = juce::MathConstants<double>::twoPi
                           / juce::jmax (0.05, token.duration);
        stiffness = omega * omega;
        damping = 2.0 * (1.0 - juce::jlimit (0.0, 0.9, token.bounce)) * omega;
    }
    MotionToken getToken() const { return token; }

    // Jump without animation (state restore, preset load).
    void snapTo (double v) { x = target = v; v_ = 0.0; }

    // Retarget keeping current position AND velocity: the motion
    // continues from where it physically is, never replays.
    void setTarget (double t) { target = t; }

    // Retarget with an explicit hand-off velocity (gesture release).
    void setTargetWithVelocity (double t, double velocity)
    {
        target = t;
        v_ = velocity;
    }

    double value() const { return x; }
    double velocity() const { return v_; }
    double getTarget() const { return target; }

    bool isSettled (double epsilon = 0.0005) const
    {
        return std::abs (x - target) < epsilon
            && std::abs (v_) < epsilon * 10.0;
    }

    // Advance by dt seconds. Returns true while still moving.
    bool advance (double dt)
    {
        if (motion::reducedMotion())
        {
            snapTo (target);
            return false;
        }
        if (isSettled())
        {
            x = target;
            v_ = 0.0;
            return false;
        }
        dt = juce::jlimit (0.0, 0.1, dt); // tab-switch / hiccup guard
        const int steps = juce::jmax (1, (int) std::ceil (dt * 480.0));
        const double h = dt / (double) steps;
        for (int i = 0; i < steps; ++i)
        {
            const double a = -stiffness * (x - target) - damping * v_;
            v_ += a * h;
            x += v_ * h;
        }
        if (isSettled())
        {
            x = target;
            v_ = 0.0;
            return false;
        }
        return true;
    }

private:
    double x = 0.0, v_ = 0.0, target = 0.0;
    MotionToken token = motion::standard;
    double stiffness = 0.0, damping = 0.0;

public:
    // Token must be applied before first advance; default-construct
    // then setToken, or use this factory.
    static SpringValue withToken (MotionToken t, double initial = 0.0)
    {
        SpringValue s (initial);
        s.setToken (t);
        return s;
    }
};

// ---- VBlank driver -------------------------------------------------
// Embed one per animated component. start() with a tick callback
// receiving dt seconds; return false from the callback when all
// springs have settled and the driver stops itself (idle = zero
// callbacks, zero repaint). Calling start() again while running
// just replaces the callback (retarget path).
class MotionDriver : private juce::Timer
{
public:
    using Tick = std::function<bool (double dtSeconds)>;

    MotionDriver() = default;
    ~MotionDriver() override { stop(); }

    void start (juce::Component& owner, Tick tickIn)
    {
        tick = std::move (tickIn);
        lastTimestamp = -1.0;
        lastVBlankWallMs = juce::Time::getMillisecondCounterHiRes();
        if (! running)
        {
            running = true;
            vblank = juce::VBlankAttachment (
                &owner, [this] (double timestampSec)
                {
                    lastVBlankWallMs =
                        juce::Time::getMillisecondCounterHiRes();
                    double dt = lastTimestamp < 0.0
                                    ? 1.0 / 60.0
                                    : timestampSec - lastTimestamp;
                    lastTimestamp = timestampSec;
                    // Presentation timestamps can jump when the
                    // window moves between displays; clamp.
                    dt = juce::jlimit (0.0, 0.1, dt);
                    if (tick != nullptr && ! tick (dt))
                        stop();
                });
            startTimerHz (30); // watchdog only, see timerCallback
        }
    }

    void stop()
    {
        running = false;
        stopTimer();
        vblank = juce::VBlankAttachment();
        tick = nullptr;
        lastTimestamp = -1.0;
    }

    bool isRunning() const { return running; }

private:
    void timerCallback() override
    {
        if (! running || tick == nullptr)
            return;
        const double now = juce::Time::getMillisecondCounterHiRes();
        // VBlank is alive and pacing us: watchdog stays silent.
        if (now - lastVBlankWallMs < 60.0)
            return;
        // No VBlank (headless harness / hidden window): tick at
        // ~60 Hz worth of time per watchdog beat so animations
        // still complete deterministically.
        lastVBlankWallMs = now;
        lastTimestamp = -1.0;
        if (! tick (1.0 / 30.0))
            stop();
    }

    juce::VBlankAttachment vblank;
    Tick tick;
    bool running = false;
    double lastTimestamp = -1.0;
    double lastVBlankWallMs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MotionDriver)
};

} // namespace faflov
