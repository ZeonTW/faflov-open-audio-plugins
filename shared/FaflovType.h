// FaflovType.h — series type scale (Zeon 2026-12-14: Selah's
// font/title sizes felt "詭異" — the fix is a system, not
// per-plugin nudges). One scale for all 13 editors, design px at
// 100% uiScale; multiply by uiScale at the call site but never
// below the 11 px legibility floor for anything a user must read.
//
// Hierarchy rule: adjacent levels differ by >= ~15% AND by weight
// or colour, never by 0.5 px alone. A group title must read as a
// title (spaced capitals, muted copper, one step above labels);
// knob labels and values must not compete with it.
//
//   display  28 bold   sung/target note, big readouts (one per page)
//   title    17 bold   page/card headline when present
//   subtitle 14 bold   section headline inside a card
//   group    12 bold   control-group title, spaced capitals, muted
//   value    12        numeric value under a knob (tabular feel)
//   body     12        explanatory text, guide copy
//   label    11 bold   knob/button/tab labels (the floor)
//   caption  11        hints, units, secondary annotations
//
// Logo/handwritten wordmark sizes stay with FaflovHeaderLockup;
// this scale governs UI text only. Inter (embedded, OFL) is the
// UI face series-wide — no platform fonts, no SF anything.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace faflov
{
namespace type
{
    inline constexpr float display  = 28.0f;
    inline constexpr float title    = 17.0f;
    inline constexpr float subtitle = 14.0f;
    inline constexpr float group    = 12.0f;
    inline constexpr float value    = 12.0f;
    inline constexpr float body     = 12.0f;
    inline constexpr float label    = 11.0f;
    inline constexpr float caption  = 11.0f;

    inline constexpr float floorPx = 11.0f; // legibility floor

    // Scale a token by uiScale, clamped at the floor. Display /
    // title may shrink below their token on small windows but
    // keep their ratio to labels via the same uiScale.
    inline float scaled (float token, float uiScale)
    {
        return juce::jmax (floorPx, token * uiScale);
    }

    // Group titles: spaced capitals in muted copper. Callers pass
    // their uiFont function (each plugin's OverflowFonts) so this
    // header stays font-asset agnostic.
    inline juce::Colour groupTitleColour() { return juce::Colour (0xff8A7A5C); }
    inline juce::Colour labelColour()      { return juce::Colour (0xff453C33); }
    inline juce::Colour captionColour()    { return juce::Colour (0xff6B5D4F); }
} // namespace type
} // namespace faflov
