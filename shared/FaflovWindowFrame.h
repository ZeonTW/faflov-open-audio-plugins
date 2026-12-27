// FaflovWindowFrame.h — series window frame (Zeon confirmed
// 2026-12-13): 2 px deep-sea outer frame + 1 px gold line, so two
// overlapping Faflov windows read as separate. No inner shadow /
// bevel colour band; the only layering is a transparent gradient
// overlay fading from the top edge (no visible colour step).
// Content is centred with equal frame-to-content distance and the
// 16 px outer margin standard; the frame sits inside that margin
// and never eats content area. The Psalm scroll card must be able
// to come toFront() above the frame when it expands (overlay
// variant: added last, never setAlwaysOnTop).
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace faflov
{
struct WindowFrameStyle
{
    juce::Colour edge;        // 2 px outer boundary
    juce::Colour hairline;    // 1 px gold line, 3 px in
    juce::Colour highlight;   // top inside bevel (alpha included)
    juce::Colour bevelShade;  // bottom inside bevel (alpha included)
    juce::Colour innerShade;  // stepped inner shadow base (alpha scaled)
    float cornerRadius = 12.0f;
};

// Cream windows (most of the series: 0xffF7F1E3 family).
inline WindowFrameStyle creamWindowFrameStyle (float cornerRadius = 12.0f)
{
    return { juce::Colour (0xff1E3A4C),                          // deep sea
             juce::Colour (0xffC9A86A).withAlpha (0.85f),        // series gold
             juce::Colours::white.withAlpha (0.55f),
             juce::Colour (0xff3A2E1E).withAlpha (0.20f),        // warm brown
             juce::Colour (0xff2E2418),
             cornerRadius };
}

// Deep-sea windows (Plugin Viewer: 0xff1E2A32 family). The edge goes
// darker than the background and the gold carries more of the work,
// otherwise the boundary vanishes against a dark DAW theme.
inline WindowFrameStyle deepSeaWindowFrameStyle (float cornerRadius = 12.0f)
{
    return { juce::Colour (0xff1E3A4C),                          // near-black blue
             juce::Colour (0xffC9A86A).withAlpha (0.95f),
             juce::Colours::white.withAlpha (0.16f),
             juce::Colours::black.withAlpha (0.40f),
             juce::Colours::black,
             cornerRadius };
}

// Pick by background luminance so editors only pass the colour they
// already paint with.
inline WindowFrameStyle windowFrameStyleForBackground (juce::Colour background,
                                                       float cornerRadius = 12.0f)
{
    return background.getPerceivedBrightness() > 0.5f
               ? creamWindowFrameStyle (cornerRadius)
               : deepSeaWindowFrameStyle (cornerRadius);
}

inline void drawWindowFrame (juce::Graphics& g,
                             juce::Rectangle<float> bounds,
                             const WindowFrameStyle& s)
{
    if (bounds.getWidth() < 24.0f || bounds.getHeight() < 24.0f)
        return;

    const float r = juce::jmin (s.cornerRadius,
                                juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f);
    auto strokeAt = [&] (float inset, float width, juce::Colour c)
    {
        g.setColour (c);
        g.drawRoundedRectangle (bounds.reduced (inset),
                                juce::jmax (0.0f, r - inset), width);
    };

    // Transparent gradient overlay only (no colour band): a faint
    // light wash at the very top edge fading to fully transparent,
    // clipped inside the frame so corners stay clean.
    {
        juce::Graphics::ScopedSaveState save (g);
        juce::Path clip;
        clip.addRoundedRectangle (bounds.reduced (2.0f), juce::jmax (0.0f, r - 2.0f));
        g.reduceClipRegion (clip);
        juce::ColourGradient wash (juce::Colours::white.withAlpha (0.07f),
                                   bounds.getX(), bounds.getY(),
                                   juce::Colours::white.withAlpha (0.0f),
                                   bounds.getX(), bounds.getY() + 18.0f, false);
        g.setGradientFill (wash);
        g.fillRect (bounds.withHeight (18.0f));
    }

    // 1 px gold line just inside the outer frame.
    strokeAt (3.0f, 1.0f, s.hairline);

    // 2 px deep-sea outer frame, centred 1 px in so it reaches the
    // window boundary exactly.
    strokeAt (1.0f, 2.0f, s.edge);
}

inline void drawWindowFrame (juce::Graphics& g,
                             juce::Rectangle<int> bounds,
                             juce::Colour background,
                             float cornerRadius = 12.0f)
{
    drawWindowFrame (g, bounds.toFloat(),
                     windowFrameStyleForBackground (background, cornerRadius));
}

// Mouse-transparent overlay variant (integration option b above).
class WindowFrameOverlay : public juce::Component
{
public:
    WindowFrameOverlay()
    {
        setInterceptsMouseClicks (false, false);
        setOpaque (false);
    }

    void setBackground (juce::Colour bg, float cornerRadius = 12.0f)
    {
        style = windowFrameStyleForBackground (bg, cornerRadius);
        repaint();
    }

    void setStyle (WindowFrameStyle s) { style = s; repaint(); }

    void paint (juce::Graphics& g) override
    {
        drawWindowFrame (g, getLocalBounds().toFloat(), style);
    }

private:
    WindowFrameStyle style = creamWindowFrameStyle();
};
} // namespace faflov
