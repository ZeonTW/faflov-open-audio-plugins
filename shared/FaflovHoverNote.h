// FaflovHoverNote.h — series hover explanations (Zeon 2026-12-16).
//
// The small explanatory print under readouts/panels ("what this
// does", "drag X to Y", metaphor explainers) is hidden by
// default; hovering the readout/panel itself pops the explanation
// in a readable bubble (13.5 pt, deep-sea card, gold edge — same
// language as the Counselor KEY/CHORD hover). Control labels,
// values, status/state, axis ticks, preset names and analysis
// basis/evidence stay visible: only secondary explanation moves.
//
// Usage (editor):
//   faflov::HoverNoteOverlay hoverNotes;   // member, declared last
//   // ctor: addAndMakeVisible (hoverNotes);  // topmost
//   //       hoverNotes.setFontProvider ([] (float s, bool b)
//   //           { return overflowFonts::uiFont (s, b); });
//   // resized(): hoverNotes.setBounds (getLocalBounds());
//   //            hoverNotes.setUiScale (uiScale);
//   //            hoverNotes.setZones ({ { rect, "text" }, ... });
// Zone rects are in editor coordinates and must NOT cover knobs,
// buttons or other controls (the overlay takes the mouse inside a
// zone). If a zone sits on a clickable panel, wire onZoneClicked
// to the panel's click action so the click still lands.
//
// Custom-drawn because the editors run no TooltipWindow (a native
// setTooltip would never show), and so screenshots can capture it
// via setActiveForTest().
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <vector>

namespace faflov
{

class HoverNoteOverlay : public juce::Component,
                         private juce::Timer
{
public:
    struct Zone
    {
        juce::Rectangle<int> area; // editor coordinates
        juce::String text;         // plain-language explanation
    };

    HoverNoteOverlay()
    {
        setInterceptsMouseClicks (true, false);
        setOpaque (false);
    }

    void setFontProvider (std::function<juce::Font (float, bool)> provider)
    {
        fontProvider = std::move (provider);
    }

    void setUiScale (float scale)
    {
        uiScale = juce::jlimit (0.5f, 2.0f, scale);
    }

    void setZones (std::vector<Zone> newZones)
    {
        zones = std::move (newZones);
        if (active >= (int) zones.size())
            active = -1;
        repaint();
    }

    std::function<void (int zoneIndex)> onZoneClicked;

    // --- test hooks -------------------------------------------------
    void setActiveForTest (int index)
    {
        active = juce::jlimit (-1, (int) zones.size() - 1, index);
        fade = active >= 0 ? 1.0f : 0.0f;
        repaint();
    }
    int activeForTest() const { return active; }
    int zoneCountForTest() const { return (int) zones.size(); }
    juce::String activeTextForTest() const
    {
        return active >= 0 && active < (int) zones.size()
                   ? zones[(size_t) active].text : juce::String();
    }
    juce::Rectangle<int> zoneAreaForTest (int index) const
    {
        return index >= 0 && index < (int) zones.size()
                   ? zones[(size_t) index].area : juce::Rectangle<int>();
    }

    bool hitTest (int x, int y) override
    {
        return zoneAt ({ x, y }) >= 0;
    }

    void mouseMove (const juce::MouseEvent& e) override { update (e.getPosition()); }
    void mouseEnter (const juce::MouseEvent& e) override { update (e.getPosition()); }
    void mouseExit (const juce::MouseEvent&) override { update ({ -1, -1 }); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int z = zoneAt (e.getPosition());
        if (z >= 0 && onZoneClicked)
            onZoneClicked (z);
    }

    void paint (juce::Graphics& g) override
    {
        if (active < 0 || active >= (int) zones.size() || fade <= 0.0f)
            return;

        const auto& zone = zones[(size_t) active];
        const float fontPx = juce::jmax (12.5f, 13.5f * uiScale);
        const auto font = fontProvider ? fontProvider (fontPx, false)
                                       : juce::Font (juce::FontOptions (fontPx));
        const float pad = 10.0f * uiScale;
        const float lineH = fontPx * 1.35f;
        const float maxTextW = juce::jmin (340.0f * uiScale,
                                           (float) getWidth() - 16.0f - pad * 2.0f);
        const auto lines = wrap (zone.text, font, juce::jmax (80.0f, maxTextW));
        float textW = 0.0f;
        for (const auto& line : lines)
            textW = juce::jmax (textW, juce::GlyphArrangement::getStringWidth (font, line));

        const float bubbleW = textW + pad * 2.0f;
        const float bubbleH = (float) lines.size() * lineH + pad * 1.4f;
        float bx = (float) zone.area.getCentreX() - bubbleW * 0.5f;
        bx = juce::jlimit (8.0f, juce::jmax (8.0f, (float) getWidth() - bubbleW - 8.0f), bx);
        float by = (float) zone.area.getBottom() + 6.0f;
        if (by + bubbleH > (float) getHeight() - 8.0f)
            by = (float) zone.area.getY() - bubbleH - 6.0f;
        by = juce::jlimit (8.0f, juce::jmax (8.0f, (float) getHeight() - bubbleH - 8.0f), by);

        const juce::Rectangle<float> bubble (bx, by, bubbleW, bubbleH);
        g.setOpacity (fade);
        g.setColour (juce::Colour (0x33000000));
        g.fillRoundedRectangle (bubble.translated (0.0f, 2.0f), 8.0f);
        g.setColour (juce::Colour (0xff123A4D)); // deep sea
        g.fillRoundedRectangle (bubble, 8.0f);
        g.setColour (juce::Colour (0xffC9A227)); // gold edge
        g.drawRoundedRectangle (bubble, 8.0f, 1.2f);
        // Hovered zone gets a quiet gold outline so the link
        // between panel and explanation is visible.
        g.setColour (juce::Colour (0xffC9A227).withAlpha (0.55f));
        g.drawRoundedRectangle (zone.area.toFloat().reduced (0.5f), 6.0f, 1.0f);
        g.setColour (juce::Colour (0xffF6EAD0)); // cream text
        g.setFont (font);
        for (int i = 0; i < lines.size(); ++i)
            g.drawText (lines[i], bubble.getX() + pad,
                        bubble.getY() + pad * 0.7f + (float) i * lineH,
                        textW + 2.0f, lineH,
                        juce::Justification::centredLeft, false);
        g.setOpacity (1.0f);
    }

private:
    int zoneAt (juce::Point<int> pos) const
    {
        for (int i = 0; i < (int) zones.size(); ++i)
            if (zones[(size_t) i].area.contains (pos))
                return i;
        return -1;
    }

    void update (juce::Point<int> pos)
    {
        const int next = zoneAt (pos);
        if (next == active)
            return;
        active = next;
        if (active >= 0)
        {
            fade = 0.0f;
            startTimerHz (60); // ~120 ms fade-in (motion rule)
        }
        else
        {
            fade = 0.0f;
            stopTimer();
        }
        repaint();
    }

    void timerCallback() override
    {
        fade = juce::jmin (1.0f, fade + 0.14f);
        if (fade >= 1.0f)
            stopTimer();
        repaint();
    }

    static juce::StringArray wrap (const juce::String& text,
                                   const juce::Font& font, float maxW)
    {
        juce::StringArray lines;
        juce::String line;
        for (const auto& word : juce::StringArray::fromTokens (text, " ", ""))
        {
            const auto candidate = line.isEmpty() ? word : line + " " + word;
            if (line.isNotEmpty() && juce::GlyphArrangement::getStringWidth (font, candidate) > maxW)
            {
                lines.add (line);
                line = word;
            }
            else
            {
                line = candidate;
            }
        }
        if (line.isNotEmpty())
            lines.add (line);
        if (lines.isEmpty())
            lines.add (text);
        return lines;
    }

    std::vector<Zone> zones;
    std::function<juce::Font (float, bool)> fontProvider;
    float uiScale = 1.0f;
    float fade = 0.0f;
    int active = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HoverNoteOverlay)
};

} // namespace faflov
