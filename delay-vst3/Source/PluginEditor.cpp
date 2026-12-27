// PluginEditor.cpp — Faflov Delay editor. Original UI (see header).
#include "PluginEditor.h"
#include "FaflovButton.h"
#include "FaflovType.h" // series type tokens
#include "FaflovHeaderLockup.h"
#include "FaflovThemedKnob.h"
#include <cmath>

namespace
{
const juce::Colour creamBg   (0xffF7F1E3);
const juce::Colour panelBg   (0xffFFFDF6);
const juce::Colour ink       (0xff2E2A26);
const juce::Colour labelGrey (0xff453C33);
const juce::Colour deepSea   (0xff1D4E6B);
const juce::Colour gold      (0xffC9A86A);
const juce::Colour goldDark  (0xff8A6A2E);

void styleLabel (juce::Label& l, float size, bool bold, juce::Colour c,
                 juce::Justification just = juce::Justification::centred)
{
    l.setFont (overflowFonts::uiFont (juce::jmax (11.0f, size), bold));
    l.setColour (juce::Label::textColourId, c);
    l.setJustificationType (just);
    l.setInterceptsMouseClicks (false, false);
}

// Orbit ellipse squash (y/x). The 2026-12-15 shrink layout puts
// the orbit in a wide, short panel across the top, so the ellipse
// is flatter than the old near-square display: the satellite still
// travels a long horizontal radius (drag range stays usable)
// while the panel height comes down.
constexpr float kOrbitSquash = 0.6f;

void drawPanel (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colours::black.withAlpha (0.10f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 10.0f);
    g.setColour (panelBg);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (gold.withAlpha (0.75f));
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
    g.setColour (gold.withAlpha (0.35f));
    g.drawRoundedRectangle (r.reduced (3.5f), 8.0f, 1.0f);
}
} // namespace

// ------------------------------------------------------------------ L&F
DelayLookAndFeel::DelayLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, ink);
    setColour (juce::ComboBox::textColourId, ink);
    setColour (juce::PopupMenu::backgroundColourId, panelBg);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::highlightedBackgroundColourId,
               juce::Colour (0xffEAD9AE));
    setColour (juce::PopupMenu::highlightedTextColourId, ink);
}

void DelayLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y,
                                         int width, int height, float sliderPos,
                                         float startAngle, float endAngle,
                                         juce::Slider&)
{
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const float radius = juce::jmin (width, height) * 0.5f - 2.0f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    faflov::drawThemedKnob (g, cx, cy, radius, angle, startAngle, endAngle,
                            faflov::KnobTheme::OrbitSatellite);
}

void DelayLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y,
                                         int width, int height, float sliderPos,
                                         float, float,
                                         juce::Slider::SliderStyle, juce::Slider& slider)
{
    // Wine-glass fader (proportion only): golden wine level = value.
    const float frac = (float) slider.valueToProportionOfLength (slider.getValue());
    const float cx = x + width * 0.5f;
    const float bowlW = juce::jmin (width * 0.78f, 64.0f);
    const float bowlTop = y + height * 0.06f;
    const float bowlBot = bowlTop + juce::jmin (height * 0.52f, 132.0f);
    const float bowlH = bowlBot - bowlTop;
    juce::ignoreUnused (sliderPos);

    juce::Path bowl;
    bowl.startNewSubPath (cx - bowlW * 0.5f, bowlTop);
    bowl.quadraticTo (cx - bowlW * 0.52f, bowlTop + bowlH * 0.62f,
                      cx - bowlW * 0.20f, bowlBot);
    bowl.lineTo (cx + bowlW * 0.20f, bowlBot);
    bowl.quadraticTo (cx + bowlW * 0.52f, bowlTop + bowlH * 0.62f,
                      cx + bowlW * 0.5f, bowlTop);
    bowl.closeSubPath();

    // Wine fill clipped to the bowl.
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (bowl);
        const float wineY = bowlBot - frac * bowlH;
        juce::ColourGradient wine (juce::Colour (0xffF2C14E), cx, wineY,
                                   juce::Colour (0xffB96A1E), cx, bowlBot, false);
        g.setGradientFill (wine);
        g.fillRect (cx - bowlW * 0.55f, wineY, bowlW * 1.1f, bowlH);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.fillEllipse (cx - bowlW * 0.34f, wineY - 2.0f, bowlW * 0.30f, 4.0f);
    }
    g.setColour (goldDark);
    g.strokePath (bowl, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
    // Rim, stem, foot.
    g.drawLine (cx - bowlW * 0.52f, bowlTop, cx + bowlW * 0.52f, bowlTop, 2.0f);
    g.drawLine (cx, bowlBot, cx, y + height * 0.84f, 2.4f);
    g.drawLine (cx - bowlW * 0.38f, y + height * 0.86f,
                cx + bowlW * 0.38f, y + height * 0.86f, 2.4f);
}

void DelayLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b,
                                             const juce::Colour&, bool highlighted,
                                             bool down)
{
    faflov::drawButtonBackground (g, b, highlighted, down);
}
void DelayLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b,
                                       bool, bool down)
{
    faflov::drawButtonText (g, b, getTextButtonFont (b, b.getHeight()), down);
}
void DelayLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height,
                                     bool isButtonDown, int buttonX, int buttonY,
                                     int buttonW, int buttonH, juce::ComboBox& box)
{
    faflov::drawComboBoxShell (g, width, height, isButtonDown,
                               buttonX, buttonY, buttonW, buttonH, box);
}
juce::Font DelayLookAndFeel::getLabelFont (juce::Label& l) { return l.getFont(); }
juce::Font DelayLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return overflowFonts::uiFont (faflov::type::body, false);
}
juce::Font DelayLookAndFeel::getTextButtonFont (juce::TextButton&, int)
{
    return overflowFonts::uiFont (faflov::type::body, true);
}
juce::Font DelayLookAndFeel::getPopupMenuFont()
{
    return overflowFonts::uiFont (12.0f, false);
}

// ------------------------------------------------------------- preset box
juce::PopupMenu DelayPresetComboBox::buildPresetMenu() const
{
    const auto& presets = FaflovDelayAudioProcessor::getFactoryPresets();
    const int current = currentPresetIndex != nullptr ? currentPresetIndex() : -1;
    auto categoryMenu = [&presets, current] (const char* axis,
                                             const juce::String& category)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) presets.size(); ++i)
        {
            const auto& p = presets[(size_t) i];
            const juce::String tag = axis[0] == 'i' ? p.instrument
                                   : axis[0] == 's' ? p.stage : p.genre;
            if (tag == category)
                sub.addItem (i + 1, p.name, true, i == current);
        }
        return sub;
    };
    auto addAxis = [&categoryMenu, &presets, current]
        (juce::PopupMenu& menu, const char* header, const char* axis,
         const juce::StringArray& categories)
    {
        menu.addSectionHeader (header);
        for (const auto& category : categories)
        {
            bool containsCurrent = false;
            if (current >= 0 && current < (int) presets.size())
            {
                const auto& p = presets[(size_t) current];
                containsCurrent = category == (axis[0] == 'i' ? p.instrument
                                            : axis[0] == 's' ? p.stage : p.genre);
            }
            menu.addSubMenu (category, categoryMenu (axis, category),
                             true, nullptr, containsCurrent);
        }
    };
    juce::PopupMenu menu;
    juce::PopupMenu all;
    for (int i = 0; i < (int) presets.size(); ++i)
        all.addItem (i + 1, presets[(size_t) i].name, true, i == current);
    menu.addSubMenu ("All Presets", all);
    addAxis (menu, "INSTRUMENT", "instrument",
             FaflovDelayAudioProcessor::presetInstrumentCategories());
    addAxis (menu, "STAGE", "stage",
             FaflovDelayAudioProcessor::presetStageCategories());
    addAxis (menu, "GENRE", "genre",
             FaflovDelayAudioProcessor::presetGenreCategories());
    return menu;
}

void DelayPresetComboBox::showPopup()
{
    auto menu = buildPresetMenu();
    menu.setLookAndFeel (&getLookAndFeel());
    const auto options = juce::PopupMenu::Options()
        .withTargetScreenArea (getScreenBounds())
        .withMinimumWidth (getWidth())
        .withMaximumNumColumns (1);
    menu.showMenuAsync (options,
        [safe = juce::Component::SafePointer<DelayPresetComboBox> (this)] (int result)
        {
            if (safe == nullptr)
                return;
            safe->hidePopup();
            if (result != 0)
                safe->setSelectedId (result);
        });
}

// ----------------------------------------------------------- orbit display
float DelayOrbitDisplay::maxRadius() const
{
    // Horizontal orbit radius: bounded by panel width (satellite
    // wings) and by panel height through the ellipse squash.
    return juce::jmax (30.0f, juce::jmin (getWidth() * 0.5f - 44.0f,
                                          (getHeight() * 0.5f - 24.0f)
                                              / kOrbitSquash));
}
float DelayOrbitDisplay::minRadius() const
{
    // Shortest echo still clears the sun disc at design size;
    // shrinks with the panel at small window percentages.
    return juce::jmin (52.0f, maxRadius() * 0.4f);
}
float DelayOrbitDisplay::radiusForTime (float ms) const
{
    const float t = juce::jlimit (0.0f, 1.0f,
        std::log (juce::jlimit (10.0f, 2000.0f, ms) / 10.0f) / std::log (200.0f));
    return minRadius() + t * (maxRadius() - minRadius());
}
float DelayOrbitDisplay::timeForRadius (float radius) const
{
    const float t = juce::jlimit (0.0f, 1.0f,
        (radius - minRadius())
            / juce::jmax (1.0f, maxRadius() - minRadius()));
    return 10.0f * std::pow (200.0f, t);
}
juce::Point<float> DelayOrbitDisplay::satellitePosition() const
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const float r = radiusForTime (timeMs);
    return { c.x + r * std::cos (phase), c.y + r * std::sin (phase) * kOrbitSquash };
}

void DelayOrbitDisplay::setState (float timeMsIn, float fb01, bool pp,
                                  bool motionOn, bool audioRunning, float wet)
{
    timeMs = juce::jlimit (10.0f, 2000.0f, timeMsIn);
    feedback01 = juce::jlimit (0.0f, 1.0f, fb01);
    pingPong = pp;
    motion = motionOn;
    running = audioRunning;
    wet01 = juce::jlimit (0.0f, 1.0f, wet);
    if (motion && ! dragging)
    {
        // Batch F: the satellite used to lap once per delay time
        // (a 375 ms echo = a full spin every 0.375 s - Zeon:
        // "spins too fast, cannot read the interaction"). The
        // orbit is a diagram, not a clock: radius = echo time,
        // trail = repeats. It now drifts one slow lap per 12 s
        // whatever the time setting, so it can be grabbed and
        // the radius read at a glance.
        phase += juce::MathConstants<float>::twoPi / (12.0f * 30.0f);
        if (phase > juce::MathConstants<float>::twoPi)
            phase -= juce::MathConstants<float>::twoPi;
    }
    initialised = true;
    repaint();
}

float DelayOrbitDisplay::radialDistance (juce::Point<float> pos) const
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const float dx = pos.x - c.x;
    const float dy = (pos.y - c.y) / kOrbitSquash; // undo ellipse squash
    return std::sqrt (dx * dx + dy * dy);
}

void DelayOrbitDisplay::applyTimeForRadius (float radius)
{
    const float ms = timeForRadius (radius);
    if (auto* syncParam = processor.apvts.getParameter ("sync"))
        if (syncParam->getValue() > 0.001f)
            syncParam->setValueNotifyingHost (0.0f); // drag = free time
    if (auto* timeParam = processor.apvts.getParameter ("timeMs"))
        timeParam->setValueNotifyingHost (timeParam->convertTo0to1 (ms));
    timeMs = ms;
    repaint();
}

void DelayOrbitDisplay::applyRadialDrag (juce::Point<float> pos)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    phase = std::atan2 ((pos.y - c.y) / kOrbitSquash, pos.x - c.x);
    applyTimeForRadius (radialDistance (pos));
}

void DelayOrbitDisplay::dragSatelliteToRadiusForTest (float radiusPx)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    applyRadialDrag ({ c.x + radiusPx, c.y });
}

void DelayOrbitDisplay::pressAt (juce::Point<float> pos)
{
    // Grab radius covers the satellite body + solar wings (drawn
    // +-23 px) with a little slack; anywhere else is a stray click.
    if (pos.getDistanceFrom (satellitePosition()) > 30.0f)
        return;
    dragging = true;
    dragStartRadius = radiusForTime (timeMs);
    dragGrabRadius = radialDistance (pos);
    if (auto* p = processor.apvts.getParameter ("timeMs"))
        p->beginChangeGesture();
    // No applyRadialDrag here: the press itself must not jump the
    // time (or the satellite phase) to the click point.
}
void DelayOrbitDisplay::dragTo (juce::Point<float> pos)
{
    if (! dragging)
        return;
    // Relative radial drag: time follows the pointer's radial
    // movement from the grab point, phase follows its angle.
    const auto c = getLocalBounds().toFloat().getCentre();
    phase = std::atan2 ((pos.y - c.y) / kOrbitSquash, pos.x - c.x);
    const float radius = dragStartRadius
                         + (radialDistance (pos) - dragGrabRadius);
    applyTimeForRadius (radius);
}
void DelayOrbitDisplay::releaseDrag()
{
    if (! dragging)
        return;
    dragging = false;
    if (auto* p = processor.apvts.getParameter ("timeMs"))
        p->endChangeGesture();
}
void DelayOrbitDisplay::mouseDown (const juce::MouseEvent& e) { pressAt (e.position); }
void DelayOrbitDisplay::mouseDrag (const juce::MouseEvent& e) { dragTo (e.position); }
void DelayOrbitDisplay::mouseUp (const juce::MouseEvent&) { releaseDrag(); }

void DelayOrbitDisplay::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    // Deep-sea sky disc panel.
    juce::ColourGradient sky (juce::Colour (0xff2E6E9E), bounds.getCentreX(), bounds.getY(),
                              juce::Colour (0xff12344C), bounds.getCentreX(), bounds.getBottom(),
                              false);
    g.setGradientFill (sky);
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (gold.withAlpha (0.8f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 10.0f, 1.0f);

    const auto c = bounds.getCentre();
    // Stars (deterministic pseudo-random, original).
    juce::Random rng (12345);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    for (int i = 0; i < 46; ++i)
    {
        const float sx = bounds.getX() + 8.0f + rng.nextFloat() * (bounds.getWidth() - 16.0f);
        const float sy = bounds.getY() + 8.0f + rng.nextFloat() * (bounds.getHeight() - 16.0f);
        const float sr = 0.7f + rng.nextFloat() * 1.1f;
        g.fillEllipse (sx - sr, sy - sr, sr * 2.0f, sr * 2.0f);
    }

    const float orbitR = radiusForTime (timeMs);
    // Faint reference orbits, labelled in plain ms so the radius
    // means something without guessing (batch F).
    g.setFont (overflowFonts::uiFont (11.0f, true));
    // Each reference number sits at its own angle along the
    // upper arc: log-spaced radii are only ~14 px apart, so a
    // shared angle would stack the numbers into each other.
    const struct { float ms; float angleDeg; } refs[] = {
        { 125.0f, -118.0f }, { 250.0f, -82.0f },
        { 500.0f, -46.0f },  { 1000.0f, -14.0f } };
    for (const auto& ref : refs)
    {
        const float r = radiusForTime (ref.ms);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawEllipse (c.x - r, c.y - r * kOrbitSquash, r * 2.0f, r * 2.0f * kOrbitSquash, 1.0f);
        const float a = juce::degreesToRadians (ref.angleDeg);
        g.setColour (juce::Colour (0xffFFF3D6).withAlpha (0.75f));
        g.drawText (juce::String ((int) ref.ms),
                    (int) (c.x + r * std::cos (a)) - 18,
                    (int) (c.y + r * kOrbitSquash * std::sin (a)) - 8, 36, 14,
                    juce::Justification::centred);
    }
    // Active orbit.
    g.setColour (juce::Colour (0xffE8B84B).withAlpha (0.85f));
    g.drawEllipse (c.x - orbitR, c.y - orbitR * kOrbitSquash,
                   orbitR * 2.0f, orbitR * 2.0f * kOrbitSquash, 1.8f);

    // Trail: arc behind the satellite, length/alpha = feedback.
    const float trail = feedback01 * juce::MathConstants<float>::pi * 1.5f;
    if (trail > 0.02f)
    {
        juce::Path arc;
        arc.addArc (c.x - orbitR, c.y - orbitR * kOrbitSquash,
                    orbitR * 2.0f, orbitR * 2.0f * kOrbitSquash,
                    phase - trail, phase, true);
        g.setColour (juce::Colour (0xffF7CE6B).withAlpha (0.25f + 0.55f * feedback01));
        g.strokePath (arc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }

    // Echo satellites: smaller, trailing at feedback spacing.
    const int echoes = 1 + (int) std::round (feedback01 * 4.0f);
    for (int i = 1; i <= echoes; ++i)
    {
        const float a = phase - (float) i * 0.55f;
        const float fade = std::pow (juce::jmax (0.05f, feedback01), (float) i * 0.7f);
        juce::Point<float> p { c.x + orbitR * std::cos (a),
                               c.y + orbitR * std::sin (a) * kOrbitSquash };
        if (pingPong && (i % 2 == 1))
            p.x = 2.0f * c.x - p.x; // alternate sides
        const float r = juce::jmax (2.5f, 7.0f - (float) i * 1.1f);
        g.setColour (juce::Colour (0xffFFF3D6).withAlpha (0.25f + 0.65f * fade));
        g.fillEllipse (p.x - r, p.y - r, r * 2.0f, r * 2.0f);
    }

    // Sun (glow follows wet level).
    const float sunR = 26.0f + wet01 * 6.0f;
    {
        juce::ColourGradient glow (juce::Colour (0xffF7CE6B).withAlpha (0.55f + 0.35f * wet01),
                                   c.x, c.y,
                                   juce::Colour (0xffF7CE6B).withAlpha (0.0f),
                                   c.x + sunR * 2.6f, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (c.x - sunR * 2.6f, c.y - sunR * 2.6f,
                       sunR * 5.2f, sunR * 5.2f);
    }
    for (int i = 0; i < 12; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / 12.0f
                        + phase * 0.15f;
        const float rIn = sunR + 3.0f, rOut = sunR + 11.0f, half = 0.11f;
        juce::Path ray;
        ray.startNewSubPath (c.x + std::cos (a - half) * rIn, c.y + std::sin (a - half) * rIn);
        ray.lineTo (c.x + std::cos (a) * rOut, c.y + std::sin (a) * rOut);
        ray.lineTo (c.x + std::cos (a + half) * rIn, c.y + std::sin (a + half) * rIn);
        ray.closeSubPath();
        g.setColour (juce::Colour (0xffE8B84B).withAlpha (0.85f));
        g.fillPath (ray);
    }
    {
        juce::ColourGradient sun (juce::Colour (0xffFFE9A8), c.x, c.y - sunR,
                                  juce::Colour (0xffE8A33C), c.x, c.y + sunR, false);
        g.setGradientFill (sun);
        g.fillEllipse (c.x - sunR, c.y - sunR, sunR * 2.0f, sunR * 2.0f);
        g.setColour (goldDark.withAlpha (0.7f));
        g.drawEllipse (c.x - sunR, c.y - sunR, sunR * 2.0f, sunR * 2.0f, 1.2f);
    }
    // Small red boat on the sun's sea line (brand motif).
    {
        juce::Path hull;
        hull.startNewSubPath (c.x - 13.0f, c.y + 8.0f);
        hull.quadraticTo (c.x, c.y + 17.0f, c.x + 13.0f, c.y + 8.0f);
        hull.quadraticTo (c.x, c.y + 11.0f, c.x - 13.0f, c.y + 8.0f);
        hull.closeSubPath();
        g.setColour (juce::Colour (0xffB03A2E));
        g.fillPath (hull);
        juce::Path sail;
        sail.startNewSubPath (c.x, c.y - 9.0f);
        sail.lineTo (c.x + 8.0f, c.y + 7.0f);
        sail.lineTo (c.x - 8.0f, c.y + 7.0f);
        sail.closeSubPath();
        g.setColour (juce::Colours::white);
        g.fillPath (sail);
        g.saveState();
        g.reduceClipRegion (sail);
        g.setColour (deepSea);
        for (float sy = c.y - 5.0f; sy < c.y + 7.0f; sy += 4.0f)
            g.fillRect (c.x - 8.0f, sy, 16.0f, 2.0f);
        g.restoreState();
    }

    // Main satellite (draggable) with L/R side glow for ping-pong.
    const auto sat = satellitePosition();
    if (pingPong)
    {
        const bool leftSide = sat.x < c.x;
        g.setFont (overflowFonts::uiFont (13.0f, true));
        g.setColour (juce::Colour (0xffFFF3D6).withAlpha (leftSide ? 1.0f : 0.35f));
        g.drawText ("L", (int) (c.x - maxRadius() - 52.0f), (int) c.y - 10, 20, 20,
                    juce::Justification::centred);
        g.setColour (juce::Colour (0xffFFF3D6).withAlpha (leftSide ? 0.35f : 1.0f));
        g.drawText ("R", (int) (c.x + maxRadius() + 32.0f), (int) c.y - 10, 20, 20,
                    juce::Justification::centred);
    }
    {
        const float r = 10.0f;
        juce::ColourGradient sg (juce::Colour (0xffFFF3D6), sat.x - 4.0f, sat.y - 5.0f,
                                 juce::Colour (0xffD9A83C), sat.x + r, sat.y + r, true);
        g.setGradientFill (sg);
        g.fillEllipse (sat.x - r, sat.y - r, r * 2.0f, r * 2.0f);
        g.setColour (goldDark);
        g.drawEllipse (sat.x - r, sat.y - r, r * 2.0f, r * 2.0f, 1.4f);
        // Solar-panel wings.
        g.setColour (deepSea.brighter (0.4f));
        g.fillRoundedRectangle (sat.x - r - 13.0f, sat.y - 3.5f, 11.0f, 7.0f, 2.0f);
        g.fillRoundedRectangle (sat.x + r + 2.0f, sat.y - 3.5f, 11.0f, 7.0f, 2.0f);
        g.setColour (gold);
        g.drawLine (sat.x - r - 2.0f, sat.y, sat.x - r + 1.0f, sat.y, 2.0f);
        g.drawLine (sat.x + r - 1.0f, sat.y, sat.x + r + 2.0f, sat.y, 2.0f);
    }

    // Time readout inside the display (legible, >= 11 pt).
    g.setFont (overflowFonts::uiFont (15.0f, true));
    g.setColour (juce::Colour (0xffFFF3D6));
    g.drawText (juce::String ((int) std::round (timeMs)) + " ms",
                bounds.withHeight (26.0f).translated (0.0f, 6.0f).toNearestInt(),
                juce::Justification::centred);
    // Drag/trail hint: hover note on the caption strip below
    // the orbit now (2026-12-16); ms readout + scale stay.
    juce::ignoreUnused (initialised, running);
}

// ----------------------------------------------------------------- editor
FaflovDelayEditor::FaflovDelayEditor (FaflovDelayAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), apvts (p.apvts), orbit (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (orbit);
    styleLabel (syncLabel, 12.0f, true, labelGrey, juce::Justification::centredLeft);
    addAndMakeVisible (syncLabel);
    styleLabel (orbitLabel, faflov::type::label, true, labelGrey,
                juce::Justification::centredLeft);
    addAndMakeVisible (orbitLabel);
    orbitLabel.setVisible (false); // hover note on its strip
    styleLabel (statusLabel, 12.0f, false, ink, juce::Justification::centredRight);
    addAndMakeVisible (statusLabel);
    styleLabel (presetLabel, faflov::type::label, true, labelGrey, juce::Justification::centredLeft);
    addAndMakeVisible (presetLabel);
    styleLabel (mixLabel, 12.0f, true, ink);
    addAndMakeVisible (mixLabel);
    styleLabel (mixValueLabel, faflov::type::value, false, labelGrey);
    addAndMakeVisible (mixValueLabel);

    const auto& choices = FaflovDelayAudioProcessor::syncChoices();
    for (int i = 0; i < choices.size(); ++i)
    {
        auto b = std::make_unique<juce::TextButton> (choices[i]);
        b->setClickingTogglesState (false);
        const int idx = i;
        b->onClick = [this, idx]
        {
            if (auto* param = apvts.getParameter ("sync"))
                param->setValueNotifyingHost (param->convertTo0to1 ((float) idx));
            refreshSyncButtons();
        };
        addAndMakeVisible (*b);
        syncButtons.push_back (std::move (b));
    }

    for (auto* b : { &pingPongButton, &bypassButton, &motionButton })
    {
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }
    pingPongAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        apvts, "pingPong", pingPongButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        apvts, "bypass", bypassButton);
    motionAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        apvts, "motion", motionButton);
    motionButton.onClick = [this]
    { psalmEgg.setMotionEnabled (motionButton.getToggleState()); };
    presetBox.currentPresetIndex = [this] { return processor.getCurrentPresetIndex(); };
    for (int i = 0; i < processor.getFactoryPresetNames().size(); ++i)
        presetBox.addItem (processor.getFactoryPresetNames()[i], i + 1);
    presetBox.setTextWhenNothingSelected ("Presets...");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0)
            processor.applyFactoryPreset (id - 1);
    };
    addAndMakeVisible (presetBox);
    // Knob list A (2026-12-15): 6 knobs + Mix -> 4 knobs + Mix
    // = 5 main controls (Time / Feedback / Mix / Tone / Duck).
    // REPEAT HIGHPASS (hpHz) and REPEAT WARMTH (drive) are
    // hidden: parameters and DSP stay, factory presets still
    // set them (hp 100-240 Hz, warmth 6-48 %), so preset sound
    // is unchanged; they remain reachable via host automation.
    // Labels say what the ear hears: REPEATS not FEEDBACK,
    // repeat-only controls say REPEAT.
    addKnob ("timeMs", "ECHO TIME", " ms");
    addKnob ("feedback", "REPEATS", " %");
    // Tone lives in the feedback loop: it shapes the repeats
    // only, never the dry or the first echo's input.
    addKnob ("lpHz", "REPEAT TONE", " Hz");
    addKnob ("duck", "DUCK UNDER DRY", " %");
    mixSlider.setRange (0.0, 100.0, 0.1);
    mixSlider.setWineGlassDrag (0.06f, 0.52f); // bowl travel
    addAndMakeVisible (mixSlider);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        apvts, "mix", mixSlider);
    psalmEgg.setFont (overflowFonts::uiFont (11.0f));
    psalmEgg.setMotionEnabled (motionButton.getToggleState());
    addAndMakeVisible (psalmEgg);
    windowFrame.setBackground (creamBg);
    addAndMakeVisible (windowFrame);
    hoverNotes.setFontProvider ([] (float size, bool bold)
                                { return overflowFonts::uiFont (size, bold); });
    addAndMakeVisible (hoverNotes);
    setSize (880, 540);
    // Smooth open: branded fade-in, first frame full-size/painted.
    smoothOpen.attachTo (*this, faflov::SmoothOpenOverlay::creamBackground());
    windowSizeBar.attach (*this, "delay", 880, 540, "DELAY"); // header size pill
    refreshSyncButtons();
    timerCallback();
    startTimerHz (30);
}

FaflovDelayEditor::~FaflovDelayEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void FaflovDelayEditor::addKnob (const juce::String& paramId,
                                 const juce::String& label,
                                 const juce::String& suffix)
{
    Knob k;
    k.paramId = paramId;
    k.suffix = suffix;
    const bool isDb = suffix.trim() == "dB";
    k.slider = std::make_unique<FaflovWheelSlider> (
        juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox, isDb);
    k.slider->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                   juce::MathConstants<float>::pi * 2.75f, true);
    addAndMakeVisible (*k.slider);
    k.label = std::make_unique<juce::Label> (juce::String(), label);
    styleLabel (*k.label, faflov::type::body, true, ink);
    addAndMakeVisible (*k.label);
    k.value = std::make_unique<juce::Label>();
    styleLabel (*k.value, faflov::type::value, false, labelGrey);
    addAndMakeVisible (*k.value);
    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        apvts, paramId, *k.slider);
    knobs.push_back (std::move (k));
}

void FaflovDelayEditor::refreshSyncButtons()
{
    int sync = 0;
    if (auto* v = apvts.getRawParameterValue ("sync"))
        sync = juce::jlimit (0, 8, (int) std::lround (v->load()));
    for (int i = 0; i < (int) syncButtons.size(); ++i)
        syncButtons[(size_t) i]->setToggleState (i == sync,
                                                 juce::dontSendNotification);
    if (! knobs.empty() && knobs[0].slider != nullptr)
    {
        knobs[0].slider->setEnabled (sync == 0); // TIME knob
        // Themed-knob drawing ignores the enabled flag, so dim
        // explicitly: a disabled knob must look disabled.
        knobs[0].slider->setAlpha (sync == 0 ? 1.0f : 0.4f);
    }
}

juce::String FaflovDelayEditor::formatValue (const juce::String& paramId) const
{
    float v = 0.0f;
    if (auto* raw = apvts.getRawParameterValue (paramId))
        v = raw->load();
    if (paramId == "timeMs")
    {
        int sync = 0;
        if (auto* s = apvts.getRawParameterValue ("sync"))
            sync = (int) std::lround (s->load());
        if (sync > 0)
            return juce::String ((int) std::round (processor.effectiveTimeMs.load()))
                   + " ms sync";
        return juce::String ((int) std::round (v)) + " ms";
    }
    if (paramId == "lpHz" || paramId == "hpHz")
        return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                            : juce::String ((int) std::round (v)) + " Hz";
    return juce::String ((int) std::round (v)) + " %";
}

void FaflovDelayEditor::timerCallback()
{
    const auto blocks = processor.processBlockCount.load();
    if (blocks != lastBlockCount)
    {
        lastBlockCount = blocks;
        ticksSinceAudio = 0;
    }
    else if (ticksSinceAudio < 999)
        ++ticksSinceAudio;

    float fb = 0.38f, pp = 0.0f;
    if (auto* v = apvts.getRawParameterValue ("feedback")) fb = v->load() * 0.01f;
    if (auto* v = apvts.getRawParameterValue ("pingPong")) pp = v->load();
    orbit.setState (processor.effectiveTimeMs.load(), fb, pp > 0.5f,
                    motionButton.getToggleState(), ticksSinceAudio < 15,
                    juce::jlimit (0.0f, 1.0f, processor.wetPeak.load()));

    for (auto& k : knobs)
        k.value->setText (formatValue (k.paramId), juce::dontSendNotification);
    mixValueLabel.setText (formatValue ("mix"), juce::dontSendNotification);

    int sync = 0;
    if (auto* s = apvts.getRawParameterValue ("sync"))
        sync = (int) std::lround (s->load());
    juce::String status = sync > 0
        ? "Sync " + FaflovDelayAudioProcessor::syncChoices()[sync]
              + " at " + juce::String ((int) std::round (processor.hostBpm.load()))
              + " BPM = " + juce::String ((int) std::round (processor.effectiveTimeMs.load()))
              + " ms"
        : "Free time " + juce::String ((int) std::round (processor.effectiveTimeMs.load()))
              + " ms";
    if (processor.duckDb.load() > 0.35f)
        status += "   Ducking -" + juce::String (processor.duckDb.load(), 1) + " dB";
    statusLabel.setText (status, juce::dontSendNotification);

    refreshSyncButtons();
    const auto presetName = processor.getCurrentPresetName();
    if (presetName.isNotEmpty() && presetBox.getText() != presetName)
        presetBox.setText (presetName, juce::dontSendNotification);
    else if (presetName.isEmpty() && processor.getCurrentPresetIndex() < 0
             && presetBox.getText() != "Presets...")
        presetBox.setText ("Presets...", juce::dontSendNotification);
}

void FaflovDelayEditor::resized()
{
    // setResizable() in the ctor can trigger resized() before any
    // control exists (series editor-open crash pattern): bail out
    // until the sync buttons and knobs are built.
    if (syncButtons.empty() || knobs.empty())
        return;
    // Shrink layout (Zeon 2026-12-15): 880x540 design size (was
    // 1024x640). Wide sun/orbit panel on top; the 5 main controls
    // (4 knobs + MIX wine glass) in ONE smaller row along the
    // bottom - few knobs, no crowding, clean window.
    uiScale = juce::jmin (getWidth() / 880.0f, getHeight() / 540.0f);
    look.uiScale = uiScale;
    const int m = 16; // series 16 px outer margin
    auto area = getLocalBounds().reduced (m);

    area.removeFromTop (px (42));
    // Preset box + bypass/motion on the header row, right side.
    auto headerRight = getLocalBounds().reduced (m).withHeight (px (42));
    motionButton.setBounds (headerRight.removeFromRight (px (80)).reduced (0, px (6)));
    headerRight.removeFromRight (px (8));
    bypassButton.setBounds (headerRight.removeFromRight (px (80)).reduced (0, px (6)));
    headerRight.removeFromRight (px (8));
    // Scroll clearance is the series 16 px on BOTH sides (Zeon
    // 2026-12-16): at 75% the fixed-px size pill pushes the scroll
    // to x=277, where the old preset seat (label x=302) sat under
    // it. The label shifts right to scrollRight + 16 and the
    // preset box narrows (220 design px at 100%, ~138 px at 75%,
    // "Presets..." still fits); Bypass/Motion stay anchored
    // right. At 100% the design seat already clears, unchanged.
    const int scrollX = windowSizeBar.headerScrollX (m + px (290));
    if (! psalmEgg.isExpanded())
        psalmEgg.setBounds (scrollX, m + px (12), 36, 20);
    const int presetRight = headerRight.getRight();
    const int labelX = juce::jmax (presetRight - px (220) - px (8) - px (52),
                                   scrollX + 36 + 16);
    presetLabel.setBounds (labelX, px (6), px (52), px (42) - 2 * px (6));
    presetBox.setBounds (labelX + px (52) + px (8), px (6),
                         presetRight - (labelX + px (52) + px (8)),
                         px (42) - 2 * px (6));

    // Sync divisions + ping-pong on one row under the header.
    area.removeFromTop (px (8));
    auto syncRow = area.removeFromTop (px (32));
    pingPongButton.setBounds (syncRow.removeFromRight (px (132)).reduced (0, px (2)));
    syncRow.removeFromRight (px (10));
    syncLabel.setBounds (syncRow.removeFromLeft (px (52)));
    const int btnW = syncRow.getWidth() / (int) syncButtons.size();
    for (auto& b : syncButtons)
        b->setBounds (syncRow.removeFromLeft (btnW).reduced (px (2), px (2)));

    // Bottom control row panel (paint() draws the same rect).
    auto controls = area.removeFromBottom (px (148));
    area.removeFromBottom (px (10));
    // Caption row between orbit and controls: what the orbit
    // means (left) + live status (right).
    auto caption = area.removeFromBottom (px (20));
    area.removeFromBottom (px (4));
    orbitLabel.setBounds (caption.removeFromLeft (px (300)));
    statusLabel.setBounds (caption);

    // Orbit takes everything left: wide and short.
    area.removeFromTop (px (10));
    orbit.setBounds (area);

    // 5 controls, one row, equal cells. Label above and value
    // below, each separated from the control bounds by a clear
    // gap (Zeon 2026-12-15: knob must never hit its text - the
    // themed knob body, value arc and ticks all draw inside the
    // slider bounds, so disjoint bounds = zero overlap; checked
    // by controlTextClearOfControlsForTest()).
    const int cells = (int) knobs.size() + 1; // 4 knobs + MIX
    const int cellW = controls.getWidth() / cells;
    const int labelH = px (20), valueH = px (20), gap = px (5);
    const int controlSize = juce::jmin (px (80),
                                        controls.getHeight() - px (8) - labelH
                                            - gap - gap - valueH - px (10));
    auto placeCell = [&] (int index, juce::Component& control,
                          juce::Label& label, juce::Label& value,
                          int controlWidth)
    {
        auto cell = juce::Rectangle<int> (controls.getX() + index * cellW,
                                          controls.getY(), cellW,
                                          controls.getHeight());
        label.setBounds (cell.getX(), cell.getY() + px (8),
                         cell.getWidth(), labelH);
        const int controlY = label.getBottom() + gap;
        control.setBounds (cell.getCentreX() - controlWidth / 2, controlY,
                           controlWidth, controlSize);
        value.setBounds (cell.getX(), control.getBottom() + gap,
                         cell.getWidth(), valueH);
    };
    for (int i = 0; i < (int) knobs.size(); ++i)
        placeCell (i, *knobs[(size_t) i].slider, *knobs[(size_t) i].label,
                   *knobs[(size_t) i].value, controlSize);
    // MIX keeps the wine glass, same cell rhythm as the knobs.
    placeCell ((int) knobs.size(), mixSlider, mixLabel, mixValueLabel,
               px (90));

    windowFrame.setBounds (getLocalBounds());
    windowFrame.toFront (false);
    psalmEgg.toFront (false);

    // Hover zone (2026-12-16): the caption strip where the
    // orbit explanation sat, recomputed from its bounds so it
    // tracks the 100/75% sizes; expanded into the gaps above/
    // below for a usable hover target. Not the orbit itself:
    // the satellite drag must never be intercepted.
    hoverNotes.setBounds (getLocalBounds());
    hoverNotes.setUiScale (uiScale);
    auto captionZone = orbitLabel.getBounds();
    captionZone.setY (captionZone.getY() - px (3)); // gap to orbit is px(4)
    captionZone.setHeight (captionZone.getHeight() + px (9));
    hoverNotes.setZones ({
        { captionZone,
          "Orbit radius = echo time. Drag the satellite out "
          "for a longer echo; the trail behind it shows the "
          "repeats." },
    });
    // No toFront: the header size bar (attached after the
    // overlay) must stay the topmost hit target.
}

void FaflovDelayEditor::paint (juce::Graphics& g)
{
    g.fillAll (creamBg);
    // Subtle warm wash (transparent overlay language, no band).
    juce::ColourGradient wash (juce::Colour (0xffFFF6E3), 0.0f, 0.0f,
                               creamBg, 0.0f, (float) getHeight(), false);
    g.setGradientFill (wash);
    g.fillRect (getLocalBounds());

    const int m = 16;
    faflov::drawHeaderLockup (
        g, { m, m, px (320), px (42) }, "Delay", uiScale,
        { [] (float s, float w) { return overflowFonts::logoFontFitted (s, w); },
          [] (float s, bool b) { return overflowFonts::uiFont (s, b); },
          [] (const juce::String& t) { return overflowFonts::spacedCapitals (t); } },
        false);

    // Panel behind the bottom control row (orbit paints its own
    // sky). Same rect resized() lays the controls into.
    auto area = getLocalBounds().reduced (m);
    drawPanel (g, area.removeFromBottom (px (148)).toFloat());
}
