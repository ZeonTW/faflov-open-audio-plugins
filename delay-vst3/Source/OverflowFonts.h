// OverflowFonts.h — embedded brand + UI typefaces (Faflov).
//
// Two fonts, both SIL OFL 1.1, free for commercial use, embedded in the
// binary via JUCE BinaryData (Assets/Fonts/) so no font needs to be
// installed on the user's machine:
//   - Caveat Bold ......... handwritten "Overflow" wordmark / big titles.
//     Never use it below ~20 px: handwriting is unreadable that small.
//   - Inter Regular/Bold .. every UI label, value and number (Latin).
//     Clean, small-size-safe. UI text is English only.
//
// Licence texts: Assets/Fonts/OFL-Caveat.txt, OFL-Inter.txt.
// Sources: github.com/google/fonts (ofl/caveat, ofl/inter); the static
// instances were made from the variable fonts with fontTools instancer
// (Caveat wght=700; Inter wght=400/700, opsz=14).
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace overflowFonts
{
    // Cached embedded typefaces (loaded once from BinaryData).
    juce::Typeface::Ptr logoTypeface();            // Caveat Bold
    juce::Typeface::Ptr uiTypeface (bool bold);    // Inter Regular / Bold

    // Handwritten wordmark font (use >= 20 px only).
    // JUCE 8: build Fonts from FontOptions, not the old (typeface,
    // height, style) constructor. Bold comes from the Bold typeface
    // file itself, so no style flag is needed.
    inline juce::Font logoFont (float size)
    {
        return juce::Font (juce::FontOptions (logoTypeface()).withHeight (size));
    }

    // UI font: Inter, plain or bold.
    inline juce::Font uiFont (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (uiTypeface (bold)).withHeight (size));
    }

    // Letter-spaced capitals helper, e.g. "MODE" -> "M O D E".
    juce::String spacedCapitals (const juce::String& text);
    // Boat-in-glass brand mark (transparent PNG, embedded via
    // BinaryData). Loaded once; invalid if the binary was built
    // without the asset.
    juce::Image logoMarkImage();

    // Handwritten wordmark font, shrunk only if it would exceed
    // maxWidth (keeps "Faflov" inside the header screen next to
    // the mark at any UI scale).
    juce::Font logoFontFitted (float size, float maxWidth);
}
