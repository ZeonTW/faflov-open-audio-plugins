// PluginEditor.h — Faflov Delay editor (JUCE)
// Series UI: cream panel, gold-foil header lockup, 16 px margins,
// English-only labels >= 11 pt, buttons (never menus) for sync
// divisions, Psalm scroll easter egg, window frame. The sun is a
// living display: satellites orbit it — orbit radius = delay
// time, trail fade = feedback, ping-pong alternates L/R glow.
// Dragging a satellite radially sets the delay time (and turns
// sync Off); the TIME knob and the orbit stay in sync both ways.
// Knobs use the shared OrbitSatellite themed knob; Mix is the
// series wine-glass fader (proportion only). Layout (Zeon
// 2026-12-15 shrink): 880x540, wide orbit panel on top, the 5
// main controls in one smaller row along the bottom, label and
// value clear of the knob body/arc by construction.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "OverflowFonts.h"
#include "FaflovWheelSlider.h"
#include "FaflovPsalmEasterEgg.h"
#include "FaflovWindowFrame.h"
#include "FaflovSmoothOpen.h"
#include "FaflovWindowSize.h"
#include "FaflovHoverNote.h"
#include <functional>

struct DelayLookAndFeel : juce::LookAndFeel_V4
{
    DelayLookAndFeel();
    float uiScale = 1.0f;
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&,
                               const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Font getPopupMenuFont() override;
};

class DelayPresetComboBox : public juce::ComboBox
{
public:
    std::function<int()> currentPresetIndex;
    void showPopup() override;
    juce::PopupMenu buildPresetMenu() const;
};

// Sun + orbiting satellites display (medium, draggable).
class DelayOrbitDisplay : public juce::Component
{
public:
    explicit DelayOrbitDisplay (FaflovDelayAudioProcessor& p) : processor (p) {}
    void setState (float timeMsIn, float feedback01, bool pingPongIn,
                   bool motionOn, bool audioRunning, float wet01);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

    // Log time <-> orbit radius mapping (single source of truth
    // for paint, drag and tests).
    float radiusForTime (float timeMs) const;
    float timeForRadius (float radius) const;
    juce::Point<float> satellitePosition() const;
    // Test hook: run the same radial-drag code path as the mouse.
    void dragSatelliteToRadiusForTest (float radiusPx);
    // Test hooks: the exact press/drag/release code the mouse uses.
    void pressForTest (juce::Point<float> pos) { pressAt (pos); }
    void dragForTest (juce::Point<float> pos) { dragTo (pos); }
    void releaseForTest() { releaseDrag(); }
    bool isDraggingForTest() const { return dragging; }

private:
    void applyRadialDrag (juce::Point<float> pos);
    void pressAt (juce::Point<float> pos);
    void dragTo (juce::Point<float> pos);
    void releaseDrag();
    void applyTimeForRadius (float radius);
    float radialDistance (juce::Point<float> pos) const;
    float maxRadius() const;
    float minRadius() const;
    FaflovDelayAudioProcessor& processor;
    float timeMs = 375.0f;
    float feedback01 = 0.38f;
    float wet01 = 0.0f;
    bool pingPong = false;
    bool motion = true;
    bool running = false;
    float phase = 0.6f;      // satellite orbit angle (rad)
    bool dragging = false;
    float dragStartRadius = 0.0f; // orbit radius at grab
    float dragGrabRadius = 0.0f;  // pointer radius at grab
    bool initialised = false;
};

class FaflovDelayEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit FaflovDelayEditor (FaflovDelayAudioProcessor&);
    ~FaflovDelayEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    // Test hooks (offline harness).
    juce::PopupMenu buildPresetMenuForTest() const { return presetBox.buildPresetMenu(); }
    juce::String presetBoxTextForTest() const { return presetBox.getText(); }
    DelayOrbitDisplay& orbitDisplayForTest() { return orbit; }
    void refreshForTest() { timerCallback(); }
    int hoverZoneCountForTest() const { return hoverNotes.zoneCountForTest(); }
    void showHoverNoteForTest (int i) { hoverNotes.setActiveForTest (i); }
    juce::String hoverTextForTest() const { return hoverNotes.activeTextForTest(); }
    juce::Rectangle<int> hoverZoneAreaForTest (int i) const
    { return hoverNotes.zoneAreaForTest (i); }
    juce::Rectangle<int> orbitBoundsForTest() const { return orbit.getBounds(); }
    bool timeKnobEnabledForTest() const
    { return ! knobs.empty() && knobs[0].slider->isEnabled(); }
    float timeKnobAlphaForTest() const
    { return knobs.empty() ? 1.0f : knobs[0].slider->getAlpha(); }
    juce::String knobLabelForTest (const juce::String& paramId) const
    {
        for (const auto& k : knobs)
            if (k.paramId == paramId)
                return k.label->getText();
        return {};
    }
    // Layout regression hook (Zeon 2026-12-15: knob must never
    // hit its text): every label/value bounds must be disjoint
    // from its control bounds (knob body + arc/ticks all draw
    // inside the slider bounds), MIX wine glass included.
    bool controlTextClearOfControlsForTest() const
    {
        for (const auto& k : knobs)
            if (k.label->getBounds().intersects (k.slider->getBounds())
                || k.value->getBounds().intersects (k.slider->getBounds()))
                return false;
        return ! mixLabel.getBounds().intersects (mixSlider.getBounds())
               && ! mixValueLabel.getBounds().intersects (mixSlider.getBounds());
    }

private:
    void timerCallback() override;
    void addKnob (const juce::String& paramId, const juce::String& label,
                  const juce::String& suffix);
    void refreshSyncButtons();
    juce::String formatValue (const juce::String& paramId) const;

    FaflovDelayAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;
    DelayLookAndFeel look;
    DelayOrbitDisplay orbit;

    juce::Label syncLabel { {}, "SYNC" };
    juce::Label orbitLabel { {}, "ORBIT RADIUS = ECHO TIME" };
    juce::Label statusLabel;
    juce::Label presetLabel { {}, "PRESET" };
    juce::Label mixLabel { {}, "MIX" };
    juce::Label mixValueLabel;
    DelayPresetComboBox presetBox;
    std::vector<std::unique_ptr<juce::TextButton>> syncButtons;
    juce::TextButton pingPongButton { "PING-PONG" };
    juce::TextButton bypassButton { "BYPASS" };
    juce::TextButton motionButton { "MOTION" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
        pingPongAttachment, bypassAttachment, motionAttachment;

    FaflovWheelSlider mixSlider { juce::Slider::LinearVertical,
                                  juce::Slider::NoTextBox, false };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
        mixAttachment;

    faflovPsalm::PsalmEasterEgg psalmEgg;
    faflov::WindowFrameOverlay windowFrame;

    struct Knob
    {
        juce::String paramId;
        juce::String suffix;
        std::unique_ptr<FaflovWheelSlider> slider;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::Label> value;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    std::vector<Knob> knobs;

    float uiScale = 1.0f;
    int px (float v) const { return juce::jmax (1, (int) std::lround (v * uiScale)); }
    std::uint64_t lastBlockCount = 0;
    int ticksSinceAudio = 999;

    // Smooth open fade (shared/FaflovSmoothOpen.h).
    faflov::SmoothOpenOverlay smoothOpen;
    faflov::WindowSizeBar windowSizeBar; // 75/100% fixed-ratio sizing
    // Hover explanation (Zeon 2026-12-16): orbit caption + drag
    // hint hidden; zone is the caption strip only -- never the
    // orbit display, whose satellite must stay draggable.
    faflov::HoverNoteOverlay hoverNotes;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FaflovDelayEditor)
};
