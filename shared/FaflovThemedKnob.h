#pragma once

// FaflovThemedKnob — shared themed rotary knobs for the Faflov series
// (Zeon approved v2 designs 2026-12-13, mockups in
// ~/workspace/faflov/knob-designs/v2/).
//
// One component, eight themes. Every theme shares the v2 language:
//   * raised 3D pointer (drop shadow, dark side, cream top face,
//     white highlight line, gold jewel tip),
//   * thick knob body (visible side wall with knurling below the top
//     face, bevel highlight/shadow, soft ground shadow),
//   * refined value ring (double hairline rings, fine tick scale,
//     metallic gold value arc, endpoint markers, jewel value dot),
//   * gold dome hub.
// The helm (EQ / Reverb / Viewer) is redesigned in the same language:
// wooden rim + spokes + handles stay, but it gains the thick side
// wall, the raised pointer bar and the refined ring, replacing the
// old compass-needle drawing (FaflovHelmKnob.h, kept for reference).
//
// Themes:
//   Helm          EQ, Reverb, Plugin Viewer
//   PotteryWheel  Remold   (clay disc, concentric throwing rings,
//                           fingerprint arcs at the pointer tip)
//   FresnelLens   Lighthouse (deep-sea lens, concentric prism rings,
//                           light-beam wedge at the pointer)
//   HornTurntable Rotary   (dark turntable, horn flare at pointer)
//   Capstan       Anchor   (wood capstan, radial ribs, chain links
//                           that wrap tighter as value rises)
//   Bakelite      Vintage  (dark bakelite, knurled edge, cream line)
//   LifeRing      Savior   (red/white segments turn with value)
//   Sundial       AUTO FADE (cream dial, hour lines, sun at pointer)
//   EmberCoal     Ember    (charcoal coal, glowing cracks that
//                           brighten as value rises)
//
// Geometry contract: `radius` is the TOTAL radius including the
// value ring, so callers pass the same outer radius they previously
// used for their track arc and drop their own arc drawing. Angles
// are JUCE rotary angles (from 12 o'clock, clockwise positive);
// startAngle/endAngle bound the value ring.
//
// Small sizes (32-48 px knobs, radius 16-24): tick density drops
// (41 -> 21 -> 11), knurling and fine detail fade out, pointer and
// value arc thicken relatively so direction still reads at a glance.
// Drawing is path-only (no image allocation); Plugin Viewer keeps
// its existing paint cache on top of this.

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

namespace faflov
{

enum class KnobTheme
{
    Helm,
    PotteryWheel,
    FresnelLens,
    HornTurntable,
    Capstan,
    Bakelite,
    LifeRing,
    Sundial,
    EmberCoal,
    OrbitSatellite  // Delay (2026-12-14): deep-sea orbit disc, gold
                    // orbit rings, satellite dots turning with value
};

namespace themedKnobDetail
{
    inline juce::Point<float> polar (float cx, float cy, float r, float angle)
    {
        return { cx + std::sin (angle) * r, cy - std::cos (angle) * r };
    }

    inline void fillCircle (juce::Graphics& g, float cx, float cy, float r)
    {
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    }

    inline void strokeCircle (juce::Graphics& g, float cx, float cy, float r,
                              float width)
    {
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, width);
    }

    // Annulus sector (for life-ring segments, beam wedge, chain band).
    inline juce::Path annulusSector (float cx, float cy, float rOuter,
                                     float rInner, float from, float to)
    {
        juce::Path p;
        p.addArc (cx - rOuter, cy - rOuter, rOuter * 2.0f, rOuter * 2.0f,
                  from, to, true);
        p.addArc (cx - rInner, cy - rInner, rInner * 2.0f, rInner * 2.0f,
                  to, from, false);
        p.closeSubPath();
        return p;
    }
} // namespace themedKnobDetail

inline void drawThemedKnob (juce::Graphics& g, float cx, float cy, float radius,
                            float angle, float startAngle, float endAngle,
                            KnobTheme theme, bool rotateBody = true)
{
    using namespace themedKnobDetail;

    if (radius <= 5.0f)
        return;

    const float R = radius;
    const bool small = R < 21.0f;   // 32-42 px knobs
    const bool tiny  = R < 15.0f;

    // Palette (brand: cream, sunset gold, deep sea, hull red, kraft).
    const juce::Colour goldLite (0xffF7CE6B);
    const juce::Colour goldMid  (0xffD9A83C);
    const juce::Colour goldDark (0xff8A6A2E);
    const juce::Colour cream    (0xffFFF6E3);
    const juce::Colour deepSea  (0xff1D4E6B);
    const juce::Colour hullRed  (0xffC93A2E);

    const float ringR = R - juce::jmax (1.2f, R * 0.045f);
    const float bodyR = R * (small ? 0.80f : 0.815f);
    const float thick = bodyR * (small ? 0.10f : 0.13f); // side-wall drop
    const float topY  = cy - thick * 0.45f;              // top-face centre
    const float value = juce::jlimit (0.0f, 1.0f,
                                      (angle - startAngle)
                                          / juce::jmax (0.001f, endAngle - startAngle));

    // ---- Ground shadow ----
    {
        juce::ColourGradient sh (juce::Colours::black.withAlpha (0.20f),
                                 cx, cy + thick + bodyR * 0.35f,
                                 juce::Colours::transparentBlack,
                                 cx + bodyR, cy + thick + bodyR * 0.35f, true);
        g.setGradientFill (sh);
        g.fillEllipse (cx - bodyR * 1.02f, cy - bodyR * 0.72f + thick,
                       bodyR * 2.04f, bodyR * 1.55f);
    }

    // ---- Refined value ring ----
    {
        // Double hairline rings.
        g.setColour (goldDark.withAlpha (0.55f));
        strokeCircle (g, cx, cy, ringR, 0.8f);
        g.setColour (goldMid.withAlpha (0.35f));
        strokeCircle (g, cx, cy, ringR - juce::jmax (2.2f, R * 0.085f), 0.7f);

        // Fine tick scale between start and end (density by size).
        const int ticks = R >= 26.0f ? 41 : R >= 18.0f ? 21 : 11;
        const float tickIn = ringR - juce::jmax (2.2f, R * 0.085f);
        for (int k = 0; k < ticks; ++k)
        {
            const float t = (float) k / (float) (ticks - 1);
            const float a = startAngle + t * (endAngle - startAngle);
            const bool major = (k % ((ticks - 1) / 4) == 0);
            const float len = major ? juce::jmax (2.6f, R * 0.10f)
                                    : juce::jmax (1.6f, R * 0.06f);
            g.setColour ((major ? deepSea : goldDark)
                             .withAlpha (major ? 0.85f : 0.55f));
            const auto p0 = polar (cx, cy, tickIn, a);
            const auto p1 = polar (cx, cy, tickIn - len, a);
            g.drawLine (p0.x, p0.y, p1.x, p1.y, major ? 1.1f : 0.8f);
        }

        // Metallic gold value arc + highlight thread.
        if (value > 0.001f)
        {
            juce::Path arc;
            arc.addArc (cx - ringR, cy - ringR, ringR * 2.0f, ringR * 2.0f,
                        startAngle, angle, true);
            const float arcW = juce::jlimit (1.8f, 3.4f, R * 0.085f);
            g.setColour (goldDark.withAlpha (0.65f));
            g.strokePath (arc, juce::PathStrokeType (arcW + 1.1f,
                              juce::PathStrokeType::curved,
                              juce::PathStrokeType::rounded));
            juce::ColourGradient goldGrad (goldLite, cx - ringR, cy - ringR,
                                           goldMid, cx + ringR, cy + ringR,
                                           false);
            goldGrad.addColour (0.5, juce::Colour (0xffEFC25E));
            g.setGradientFill (goldGrad);
            g.strokePath (arc, juce::PathStrokeType (arcW,
                              juce::PathStrokeType::curved,
                              juce::PathStrokeType::rounded));
            g.setColour (juce::Colours::white.withAlpha (0.45f));
            g.strokePath (arc, juce::PathStrokeType (juce::jmax (0.6f, arcW * 0.32f),
                              juce::PathStrokeType::curved,
                              juce::PathStrokeType::rounded));
        }

        // Endpoint markers (deep-sea, gold edge) + jewel value dot.
        for (float a : { startAngle, endAngle })
        {
            const auto p = polar (cx, cy, ringR, a);
            const float mr = juce::jlimit (1.3f, 2.4f, R * 0.06f);
            g.setColour (deepSea);
            fillCircle (g, p.x, p.y, mr);
            g.setColour (goldMid);
            strokeCircle (g, p.x, p.y, mr, 0.8f);
        }
        {
            const auto p = polar (cx, cy, ringR, angle);
            const float jr = juce::jlimit (1.7f, 3.0f, R * 0.075f);
            juce::ColourGradient jewel (juce::Colour (0xffFFE9A8),
                                        p.x - jr * 0.4f, p.y - jr * 0.5f,
                                        goldDark, p.x + jr, p.y + jr, true);
            jewel.addColour (0.5, goldLite);
            g.setGradientFill (jewel);
            fillCircle (g, p.x, p.y, jr);
            g.setColour (goldDark);
            strokeCircle (g, p.x, p.y, jr, 0.8f);
        }
    }

    // ---- Theme body colours ----
    juce::Colour faceLite, faceMid, faceDark, sideDark, detail;
    switch (theme)
    {
        case KnobTheme::PotteryWheel:
            faceLite = juce::Colour (0xffE3B08C); faceMid = juce::Colour (0xffC98A5E);
            faceDark = juce::Colour (0xff9A5F3A); sideDark = juce::Colour (0xff7C4A2C);
            detail   = juce::Colour (0xff8A5533); break;
        case KnobTheme::FresnelLens:
            faceLite = juce::Colour (0xff5E9CC4); faceMid = juce::Colour (0xff2E6E9E);
            faceDark = juce::Colour (0xff1D4E6B); sideDark = juce::Colour (0xff14384E);
            detail   = juce::Colour (0xffBFE0F2); break;
        case KnobTheme::HornTurntable:
            faceLite = juce::Colour (0xff7A4A30); faceMid = juce::Colour (0xff57301E);
            faceDark = juce::Colour (0xff3A1F12); sideDark = juce::Colour (0xff2A160C);
            detail   = juce::Colour (0xffC98A5E); break;
        case KnobTheme::Capstan:
            faceLite = juce::Colour (0xffC08A52); faceMid = juce::Colour (0xff9A6838);
            faceDark = juce::Colour (0xff6E4822); sideDark = juce::Colour (0xff54361A);
            detail   = juce::Colour (0xffE8D9B8); break;
        case KnobTheme::Bakelite:
            faceLite = juce::Colour (0xff5E3A28); faceMid = juce::Colour (0xff3E2418);
            faceDark = juce::Colour (0xff28150D); sideDark = juce::Colour (0xff1C0E08);
            detail   = cream; break;
        case KnobTheme::LifeRing:
            faceLite = juce::Colour (0xffFFF9EC); faceMid = juce::Colour (0xffF2E4C8);
            faceDark = juce::Colour (0xffD8C49A); sideDark = juce::Colour (0xffB39B6E);
            detail   = hullRed; break;
        case KnobTheme::Sundial:
            faceLite = juce::Colour (0xffFFF9EC); faceMid = juce::Colour (0xffF4E8CC);
            faceDark = juce::Colour (0xffDCC79E); sideDark = juce::Colour (0xffB8A276);
            detail   = juce::Colour (0xff9A7A3C); break;
        case KnobTheme::EmberCoal:
            faceLite = juce::Colour (0xff4A4038); faceMid = juce::Colour (0xff2E2620);
            faceDark = juce::Colour (0xff1A1410); sideDark = juce::Colour (0xff100C08);
            detail   = juce::Colour (0xffF2762E); break;
        case KnobTheme::OrbitSatellite:
            faceLite = juce::Colour (0xff3E7CA6); faceMid = juce::Colour (0xff1D4E6B);
            faceDark = juce::Colour (0xff12344C); sideDark = juce::Colour (0xff0C2436);
            detail   = juce::Colour (0xffE8B84B); break;
        case KnobTheme::Helm:
        default:
            faceLite = juce::Colour (0xffE8C890); faceMid = juce::Colour (0xffC89A58);
            faceDark = juce::Colour (0xff8A6430); sideDark = juce::Colour (0xff6E4E24);
            detail   = juce::Colour (0xffB96A24); break;
    }

    const float bodyAngle = rotateBody ? angle : 0.0f;

    // ---- Thick side wall (below top face) + knurling ----
    {
        juce::ColourGradient side (faceDark, cx, topY,
                                   sideDark, cx, topY + bodyR + thick, false);
        g.setGradientFill (side);
        fillCircle (g, cx, topY + thick, bodyR);
        if (! tiny)
        {
            const int knurls = R >= 26.0f ? 48 : 32;
            g.setColour (sideDark.withAlpha (0.8f));
            for (int k = 0; k < knurls; ++k)
            {
                const float a = (float) k * juce::MathConstants<float>::twoPi
                              / (float) knurls;
                if (std::cos (a) > -0.15f)   // lower crescent only
                    continue;
                const auto p0 = polar (cx, topY + thick, bodyR * 0.985f, a);
                const auto p1 = polar (cx, topY, bodyR * 0.985f, a);
                g.drawLine (p0.x, p0.y, p1.x, p1.y,
                            juce::jmax (0.7f, R * 0.028f));
            }
        }
    }

    // ---- Top face ----
    {
        juce::ColourGradient face (faceLite, cx - bodyR * 0.45f,
                                   topY - bodyR * 0.55f,
                                   faceDark, cx + bodyR * 0.7f,
                                   topY + bodyR * 0.8f, true);
        face.addColour (0.55, faceMid);
        g.setGradientFill (face);
        fillCircle (g, cx, topY, bodyR);
        // Bevel: top highlight arc, bottom shade arc.
        juce::Path hi, lo;
        hi.addArc (cx - bodyR, topY - bodyR, bodyR * 2.0f, bodyR * 2.0f,
                   -2.5f, 2.5f, true);   // upper arc (through 12 o'clock)
        lo.addArc (cx - bodyR, topY - bodyR, bodyR * 2.0f, bodyR * 2.0f,
                   2.5f, juce::MathConstants<float>::twoPi - 2.5f, true);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.strokePath (hi, juce::PathStrokeType (juce::jmax (0.8f, R * 0.035f)));
        g.setColour (sideDark.withAlpha (0.75f));
        g.strokePath (lo, juce::PathStrokeType (juce::jmax (0.8f, R * 0.035f)));
        // Soft gloss.
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.20f),
                                    cx - bodyR * 0.4f, topY - bodyR * 0.55f,
                                    juce::Colours::transparentWhite,
                                    cx + bodyR * 0.3f, topY + bodyR * 0.2f,
                                    true);
        g.setGradientFill (gloss);
        g.fillEllipse (cx - bodyR * 0.85f, topY - bodyR * 0.95f,
                       bodyR * 1.5f, bodyR * 1.15f);
    }

    // ---- Theme face detail ----
    switch (theme)
    {
        case KnobTheme::PotteryWheel:
        case KnobTheme::FresnelLens:
        {
            // Concentric rings (throwing rings / lens prisms).
            const int rings = tiny ? 3 : small ? 4 : 6;
            for (int k = 1; k <= rings; ++k)
            {
                const float rr = bodyR * (0.24f + 0.72f * (float) k / (float) (rings + 1));
                g.setColour (detail.withAlpha (theme == KnobTheme::FresnelLens
                                                   ? 0.50f : 0.45f));
                strokeCircle (g, cx, topY, rr, juce::jmax (0.7f, R * 0.03f));
                g.setColour (juce::Colours::white.withAlpha (0.16f));
                strokeCircle (g, cx, topY + 0.8f, rr, juce::jmax (0.6f, R * 0.024f));
            }
            break;
        }
        case KnobTheme::Capstan:
        {
            // Radial ribs + chain links wrapping tighter with value.
            const int ribs = tiny ? 6 : 8;
            for (int k = 0; k < ribs; ++k)
            {
                const float a = bodyAngle
                              + (float) k * juce::MathConstants<float>::twoPi / (float) ribs;
                const auto p0 = polar (cx, topY, bodyR * 0.30f, a);
                const auto p1 = polar (cx, topY, bodyR * 0.92f, a);
                g.setColour (faceDark.withAlpha (0.8f));
                g.drawLine (p0.x, p0.y, p1.x, p1.y, juce::jmax (1.4f, R * 0.07f));
                g.setColour (faceLite.withAlpha (0.55f));
                g.drawLine (p0.x - 0.8f, p0.y - 0.8f, p1.x - 0.8f, p1.y - 0.8f,
                            juce::jmax (0.7f, R * 0.03f));
            }
            if (! tiny)
            {
                const int links = 6 + (int) std::round (value * 8.0f);
                const float linkR = bodyR * 0.72f;
                for (int k = 0; k < links; ++k)
                {
                    const float a = bodyAngle + (float) k
                                  * juce::MathConstants<float>::twoPi / (float) links;
                    const auto p = polar (cx, topY, linkR, a);
                    g.setColour (detail.withAlpha (0.9f));
                    g.drawEllipse (p.x - R * 0.055f, p.y - R * 0.04f,
                                   R * 0.11f, R * 0.08f,
                                   juce::jmax (0.8f, R * 0.032f));
                }
            }
            break;
        }
        case KnobTheme::Bakelite:
        {
            // Segment ticks near the edge (panel-fixed).
            const int segs = tiny ? 7 : 11;
            for (int k = 0; k < segs; ++k)
            {
                const float a = startAngle + (endAngle - startAngle)
                              * (float) k / (float) (segs - 1);
                const auto p0 = polar (cx, topY, bodyR * 0.80f, a);
                const auto p1 = polar (cx, topY, bodyR * 0.93f, a);
                g.setColour (cream.withAlpha (0.75f));
                g.drawLine (p0.x, p0.y, p1.x, p1.y, juce::jmax (0.9f, R * 0.04f));
            }
            break;
        }
        case KnobTheme::LifeRing:
        {
            // Red segments turn with the value; rope ring outside.
            for (int k = 0; k < 4; ++k)
            {
                const float a0 = bodyAngle + (float) k
                               * juce::MathConstants<float>::halfPi + 0.28f;
                const float a1 = a0 + juce::MathConstants<float>::halfPi - 0.56f;
                juce::ColourGradient red (juce::Colour (0xffE05244),
                                          cx - bodyR, topY - bodyR,
                                          juce::Colour (0xff9E2418),
                                          cx + bodyR, topY + bodyR, false);
                g.setGradientFill (red);
                g.fillPath (annulusSector (cx, topY, bodyR * 0.97f,
                                           bodyR * 0.52f, a0, a1));
            }
            g.setColour (detail.withAlpha (0.35f));
            strokeCircle (g, cx, topY, bodyR * 0.52f, juce::jmax (0.8f, R * 0.035f));
            break;
        }
        case KnobTheme::Sundial:
        {
            // Hour lines fanning across the dial (panel-fixed).
            const int hours = tiny ? 5 : 9;
            for (int k = 0; k < hours; ++k)
            {
                const float a = startAngle + (endAngle - startAngle)
                              * (float) k / (float) (hours - 1);
                const auto p0 = polar (cx, topY, bodyR * 0.34f, a);
                const auto p1 = polar (cx, topY, bodyR * 0.90f, a);
                g.setColour (detail.withAlpha (k == hours / 2 ? 0.9f : 0.55f));
                g.drawLine (p0.x, p0.y, p1.x, p1.y, juce::jmax (0.8f, R * 0.035f));
            }
            break;
        }
        case KnobTheme::EmberCoal:
        {
            // Glowing cracks in the coal: fixed irregular fissures
            // whose ember-orange glow brightens with the value, so
            // the knob itself reads hotter as it is turned up.
            const float glow = 0.18f + 0.82f * value;
            // Broken glowing fissure rings in the coal.
            for (int ring = 0; ring < 3; ++ring)
            {
                const float rr = bodyR * (0.34f + 0.21f * (float) ring);
                for (int seg = 0; seg < 4; ++seg)
                {
                    const float a0 = (float) seg * juce::MathConstants<float>::halfPi
                                   + (float) ring * 0.7f + 0.25f;
                    const float a1 = a0 + 0.85f + 0.18f * (float) ((seg + ring) % 2);
                    juce::Path crack;
                    crack.addArc (cx - rr, topY - rr, rr * 2.0f, rr * 2.0f,
                                  a0, a1, true);
                    g.setColour (juce::Colour (0xffC93A2E).withAlpha (0.40f * glow));
                    g.strokePath (crack, juce::PathStrokeType (
                        juce::jmax (1.6f, R * 0.07f),
                        juce::PathStrokeType::curved,
                        juce::PathStrokeType::rounded));
                    g.setColour (detail.withAlpha (0.90f * glow));
                    g.strokePath (crack, juce::PathStrokeType (
                        juce::jmax (0.8f, R * 0.032f),
                        juce::PathStrokeType::curved,
                        juce::PathStrokeType::rounded));
                }
            }
            // Ember hot spots where fissures meet.
            for (int k = 0; k < 6; ++k)
            {
                const float a = (float) k * 2.39996f;
                const auto p = polar (cx, topY,
                                      bodyR * (0.40f + 0.13f * (float) (k % 3)), a);
                g.setColour (juce::Colour (0xffF7CE6B).withAlpha (0.9f * glow));
                fillCircle (g, p.x, p.y, juce::jmax (0.9f, R * 0.036f));
            }
            break;
        }
        case KnobTheme::Helm:
        {
            // Wooden rim + spokes + handles, v2 thickness language.
            const float rimR = bodyR * 0.80f;
            const float rimW = juce::jmax (2.6f, R * 0.13f);
            const float spokeW = juce::jlimit (1.2f, 7.0f, R * 0.06f);
            for (int k = 0; k < 8; ++k)
            {
                const float a = bodyAngle + (float) k
                              * juce::MathConstants<float>::pi * 0.25f;
                const auto p0 = polar (cx, topY, bodyR * 0.16f, a);
                const auto p1 = polar (cx, topY, rimR, a);
                g.setColour (juce::Colour (0xff6E3A12));
                g.drawLine (p0.x, p0.y + 1.0f, p1.x, p1.y + 1.0f, spokeW + 1.1f);
                g.setColour (detail);
                g.drawLine (p0.x, p0.y, p1.x, p1.y, spokeW);
                g.setColour (juce::Colour (0xffE0A050).withAlpha (0.8f));
                g.drawLine (p0.x - 0.7f, p0.y - 0.7f, p1.x - 0.7f, p1.y - 0.7f,
                            juce::jmax (0.6f, spokeW * 0.35f));
                // Handle past the rim with ball end.
                const auto h1 = polar (cx, topY, bodyR * 0.97f, a);
                const float handleW = juce::jlimit (1.8f, 10.0f, R * 0.09f);
                g.setColour (juce::Colour (0xff6E3A12));
                g.drawLine (p1.x, p1.y + 1.0f, h1.x, h1.y + 1.0f, handleW + 1.1f);
                juce::ColourGradient hg (juce::Colour (0xffE0A050), p1.x, p1.y,
                                         detail, h1.x, h1.y, false);
                g.setGradientFill (hg);
                g.drawLine (p1.x, p1.y, h1.x, h1.y, handleW);
                const float ballR = handleW * 0.62f;
                juce::ColourGradient ball (juce::Colour (0xffF0BE78),
                                           h1.x - ballR * 0.4f, h1.y - ballR * 0.5f,
                                           juce::Colour (0xff8A4E18),
                                           h1.x + ballR, h1.y + ballR, true);
                g.setGradientFill (ball);
                fillCircle (g, h1.x, h1.y, ballR);
            }
            juce::Path rim;
            rim.addEllipse (cx - rimR, topY - rimR, rimR * 2.0f, rimR * 2.0f);
            rim.addEllipse (cx - rimR + rimW, topY - rimR + rimW,
                            (rimR - rimW) * 2.0f, (rimR - rimW) * 2.0f);
            rim.setUsingNonZeroWinding (false);
            juce::ColourGradient wood (juce::Colour (0xffE0A050),
                                       cx - rimR, topY - rimR,
                                       detail, cx + rimR, topY + rimR, false);
            wood.addColour (0.55, juce::Colour (0xffC97E2E));
            g.setGradientFill (wood);
            g.fillPath (rim);
            g.setColour (juce::Colour (0xff6E3A12));
            strokeCircle (g, cx, topY, rimR, 0.9f);
            strokeCircle (g, cx, topY, rimR - rimW, 0.8f);
            break;
        }
        case KnobTheme::OrbitSatellite:
        {
            // Concentric orbit rings (panel-fixed) + satellites that
            // travel their orbits as the value turns: the knob face
            // is the delay's orbit display in miniature.
            const int orbits = tiny ? 2 : 3;
            for (int k = 0; k < orbits; ++k)
            {
                const float rr = bodyR * (0.42f + 0.24f * (float) k);
                g.setColour (detail.withAlpha (0.55f - 0.10f * (float) k));
                strokeCircle (g, cx, topY, rr, juce::jmax (0.8f, R * 0.032f));
                const float a = bodyAngle * (1.0f + 0.35f * (float) k)
                              + (float) k * 2.1f;
                const auto sat = polar (cx, topY, rr, a);
                const float sr2 = juce::jmax (1.8f, R * (0.075f - 0.012f * (float) k));
                juce::ColourGradient sg (juce::Colour (0xffFFF3D6),
                                         sat.x - sr2 * 0.4f, sat.y - sr2 * 0.5f,
                                         detail, sat.x + sr2, sat.y + sr2, true);
                g.setGradientFill (sg);
                fillCircle (g, sat.x, sat.y, sr2);
                g.setColour (juce::Colour (0xff8A5E14).withAlpha (0.8f));
                strokeCircle (g, sat.x, sat.y, sr2, 0.7f);
            }
            // Small sun at the hub.
            const float sunR = bodyR * 0.20f;
            juce::ColourGradient sun (juce::Colour (0xffFFE9A8), cx, topY - sunR,
                                      juce::Colour (0xffE8A33C), cx, topY + sunR, false);
            g.setGradientFill (sun);
            fillCircle (g, cx, topY, sunR);
            break;
        }
        case KnobTheme::HornTurntable:
        default:
            break; // plain dark turntable; horn flare drawn with pointer
    }

    // ---- Raised 3D pointer ----
    {
        const float ux = std::sin (angle), uy = -std::cos (angle);
        const float vx = std::cos (angle), vy = std::sin (angle);
        auto at = [&] (float along, float across, float dy = 0.0f)
        {
            return juce::Point<float> (cx + ux * along + vx * across,
                                       topY + uy * along + vy * across + dy);
        };
        const float tipR  = bodyR * 0.80f;
        const float baseR = bodyR * 0.20f;
        const float halfW = juce::jlimit (1.6f, 5.2f, R * (small ? 0.085f : 0.072f));

        // Theme flare under the pointer bar.
        if (theme == KnobTheme::FresnelLens)
        {
            g.setColour (juce::Colour (0xffFFE9A8).withAlpha (0.35f));
            g.fillPath (annulusSector (cx, topY, bodyR * 0.96f, bodyR * 0.22f,
                                       angle - 0.30f, angle + 0.30f));
        }
        else if (theme == KnobTheme::HornTurntable)
        {
            juce::Path horn;
            horn.startNewSubPath (at (baseR, -halfW * 0.8f));
            horn.lineTo (at (tipR, -halfW * 2.6f));
            horn.lineTo (at (tipR,  halfW * 2.6f));
            horn.lineTo (at (baseR,  halfW * 0.8f));
            horn.closeSubPath();
            juce::ColourGradient hg (juce::Colour (0xffE8B878),
                                     at (baseR, 0.0f), juce::Colour (0xff9A6838),
                                     at (tipR, 0.0f), false);
            g.setGradientFill (hg);
            g.fillPath (horn);
            g.setColour (juce::Colour (0xff6E4822));
            g.strokePath (horn, juce::PathStrokeType (0.9f));
            if (! tiny) // horn ribs
                for (float f : { 0.45f, 0.65f, 0.85f })
                {
                    const float rr = baseR + (tipR - baseR) * f;
                    const float hw = halfW * (0.8f + 1.8f * f);
                    const auto q0 = at (rr, -hw), q1 = at (rr, hw);
                    g.setColour (juce::Colour (0xff6E4822).withAlpha (0.65f));
                    g.drawLine (q0.x, q0.y, q1.x, q1.y, 0.9f);
                }
        }

        // Pointer bar: shadow, dark side, cream top, highlight.
        juce::Path bar;
        bar.startNewSubPath (at (baseR, -halfW));
        bar.lineTo (at (tipR, -halfW * 0.72f));
        bar.lineTo (at (tipR,  halfW * 0.72f));
        bar.lineTo (at (baseR,  halfW));
        bar.closeSubPath();
        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillPath (bar, juce::AffineTransform::translation (1.0f, 2.0f));
        g.setColour (juce::Colour (0xff8A7A5E));
        g.fillPath (bar, juce::AffineTransform::translation (0.0f,
                                        juce::jmax (1.0f, R * 0.035f)));
        juce::ColourGradient top (juce::Colours::white, at (baseR, halfW),
                                  juce::Colour (0xffE8DCC0), at (tipR, -halfW),
                                  false);
        g.setGradientFill (top);
        g.fillPath (bar);
        g.setColour (juce::Colour (0xff6E5E42));
        g.strokePath (bar, juce::PathStrokeType (0.8f));
        const auto hl0 = at (baseR + halfW * 0.4f, -halfW * 0.38f);
        const auto hl1 = at (tipR - halfW * 0.3f, -halfW * 0.28f);
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.drawLine (hl0.x, hl0.y, hl1.x, hl1.y, juce::jmax (0.7f, halfW * 0.34f));

        // Gold jewel tip.
        const auto tip = at (tipR + halfW * 0.35f, 0.0f);
        const float jewelR = juce::jlimit (1.9f, 4.6f, R * 0.10f);
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        fillCircle (g, tip.x + 0.8f, tip.y + 1.4f, jewelR);
        juce::ColourGradient jewel (juce::Colour (0xffFFE9A8),
                                    tip.x - jewelR * 0.4f, tip.y - jewelR * 0.5f,
                                    goldDark, tip.x + jewelR, tip.y + jewelR,
                                    true);
        jewel.addColour (0.5, goldLite);
        g.setGradientFill (jewel);
        fillCircle (g, tip.x, tip.y, jewelR);
        g.setColour (goldDark);
        strokeCircle (g, tip.x, tip.y, jewelR, 0.8f);
        g.setColour (juce::Colours::white.withAlpha (0.8f));
        fillCircle (g, tip.x - jewelR * 0.35f, tip.y - jewelR * 0.42f,
                    juce::jmax (0.6f, jewelR * 0.26f));

        // Theme tip glyphs.
        if (theme == KnobTheme::PotteryWheel && ! tiny)
        {
            // Fingerprint arcs pressed into the clay at the tip.
            for (int k = 1; k <= 3; ++k)
            {
                const float rr = jewelR * (1.15f + 0.55f * (float) k);
                juce::Path arc;
                arc.addArc (tip.x - rr, tip.y - rr, rr * 2.0f, rr * 2.0f,
                            angle - 1.15f, angle + 1.15f, true);
                g.setColour (detail.withAlpha (0.75f));
                g.strokePath (arc, juce::PathStrokeType (juce::jmax (0.7f, R * 0.028f)));
            }
        }
        else if (theme == KnobTheme::Sundial && ! tiny)
        {
            // Little sun riding the pointer tip.
            g.setColour (goldMid);
            for (int k = 0; k < 8; ++k)
            {
                const float a = (float) k * juce::MathConstants<float>::pi * 0.25f;
                const auto q0 = polar (tip.x, tip.y, jewelR * 1.25f, a);
                const auto q1 = polar (tip.x, tip.y, jewelR * 1.75f, a);
                g.drawLine (q0.x, q0.y, q1.x, q1.y, juce::jmax (0.8f, R * 0.032f));
            }
        }
    }

    // ---- Gold dome hub ----
    {
        // Floor must not exceed the cap: small knobs (R < 18,
        // e.g. Viewer SEND/RETURN 28 px) tripped the JUCE
        // jlimit assertion (lower > upper) and got an oversized
        // 3.6 px hub. Cap the floor so the hub stays proportional.
        const float hubR = juce::jlimit (juce::jmin (3.6f, R * 0.20f),
                                         R * 0.20f, bodyR * 0.24f);
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        fillCircle (g, cx + 0.8f, topY + 1.6f, hubR);
        juce::ColourGradient dome (juce::Colour (0xffFFE9A8),
                                   cx - hubR * 0.45f, topY - hubR * 0.55f,
                                   goldDark, cx + hubR, topY + hubR, true);
        dome.addColour (0.5, goldLite);
        dome.addColour (0.8, goldMid);
        g.setGradientFill (dome);
        fillCircle (g, cx, topY, hubR);
        g.setColour (goldDark);
        strokeCircle (g, cx, topY, hubR, 0.9f);
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        fillCircle (g, cx - hubR * 0.36f, topY - hubR * 0.44f,
                    juce::jmax (0.7f, hubR * 0.26f));
    }
}

} // namespace faflov
