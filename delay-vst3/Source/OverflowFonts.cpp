// OverflowFonts.cpp — loads the embedded fonts from BinaryData.
#include "OverflowFonts.h"
#include "BinaryData.h"

namespace overflowFonts
{
    juce::Typeface::Ptr logoTypeface()
    {
        static juce::Typeface::Ptr face = juce::Typeface::createSystemTypefaceFor (
            BinaryData::CaveatBold_ttf, BinaryData::CaveatBold_ttfSize);
        return face;
    }

    juce::Typeface::Ptr uiTypeface (bool bold)
    {
        static juce::Typeface::Ptr regular = juce::Typeface::createSystemTypefaceFor (
            BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);
        static juce::Typeface::Ptr boldFace = juce::Typeface::createSystemTypefaceFor (
            BinaryData::InterBold_ttf, BinaryData::InterBold_ttfSize);
        return bold ? boldFace : regular;
    }

    juce::String spacedCapitals (const juce::String& text)
    {
        juce::String out;
        for (int i = 0; i < text.length(); ++i)
        {
            if (i > 0) out += " ";
            out += text[i];
        }
        return out.toUpperCase();
    }
    juce::Image logoMarkImage()
    {
        static juce::Image mark = []()
        {
            int size = 0;
            if (auto* data = BinaryData::getNamedResource ("FaflovLogoMark_png", size))
                if (size > 0)
                    return juce::ImageCache::getFromMemory (data, (size_t) size);
            return juce::Image();
        }();
        return mark;
    }

    juce::Font logoFontFitted (float size, float maxWidth)
    {
        auto f = logoFont (size);
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, "Faflov", 0.0f, 0.0f);
        const float w = ga.getBoundingBox (0, -1, true).getWidth();
        if (w > maxWidth && w > 0.0f)
            f = logoFont (juce::jmax (12.0f, size * maxWidth / w));
        return f;
    }
}
