// PluginProcessor.h — Faflov Delay (JUCE / VST3)
// Original tempo-sync / ping-pong delay, Reverb's sister in Space
// (Zeon spec 2026-12-11/12, built 2026-12-14). Behaviour concepts
// (tempo sync, filtered feedback, ping-pong, ducking, warm repeats)
// are generic delay practice; the DSP, UI and presets are original
// and copy no third-party algorithm, layout or trade dress.
//
// Chain:
//   Input -> delay lines (L/R, fractional read, cubic interp)
//   feedback loop per repeat: HP -> LP (analog-dark) -> gentle
//   tanh warmth (Drive) -> soft-clip ceiling -> x Feedback
//   Ping-pong cross-feeds L<->R so repeats alternate sides.
//   Wet -> self-ducking (dry envelope pulls wet down) -> Mix
//   (wine-glass proportion). Bypass crossfades ~10 ms; settled
//   bypass and Mix=0 are bit-transparent.
// Time changes glide the read position (pitch-glide, tape-like)
// with a per-sample one-pole, so no clicks / zipper noise.
// Knob list A (Zeon approved 2026-12-15, knob-count research
// section 3): main screen is 5 controls - ECHO TIME / REPEATS /
// REPEAT TONE (lpHz) / DUCK UNDER DRY knobs + wine-glass MIX,
// plus SYNC / PING-PONG buttons. REPEAT WARMTH (drive) and
// REPEAT HIGHPASS (hpHz) knobs are hidden; their parameters and
// DSP stay, and factory presets still set them, so preset
// landing sound is unchanged. Fix batch F had also deleted the
// wow / outputGain parameter IDs; they are restored here at
// their original positions in the parameter order (duck, wow,
// drive, outputGain, bypass) with their original ranges and
// DSP, hidden from the editor, so old states and automation
// lanes reconnect instead of orphaning. Factory presets pin
// wow = 0 and outputGain = 0 dB, matching the batch-F sound.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <cmath>
#include <vector>

class FaflovDelayAudioProcessor
    : public juce::AudioProcessor,
      private juce::AudioProcessorValueTreeState::Listener
{
public:
    // Sync divisions (button row in the editor, never a menu).
    // Index 0 = Off (free ms). Beats are quarter-note units.
    static const juce::StringArray& syncChoices();
    static double syncBeats (int index) noexcept; // 0 when Off
    // ms for a division at a tempo; public for tests / UI readout.
    static float syncMsFor (int index, double bpm) noexcept;

    FaflovDelayAudioProcessor();
    ~FaflovDelayAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Faflov Delay"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // UI meters / display state (audio thread writes, editor reads).
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f };
    std::atomic<float> wetPeak { 0.0f };
    std::atomic<float> duckDb { 0.0f };          // current ducking, >= 0 dB
    std::atomic<float> effectiveTimeMs { 375.0f }; // sync-resolved time
    std::atomic<float> hostBpm { 120.0f };
    std::atomic<std::uint64_t> processBlockCount { 0 };

    juce::AudioProcessorValueTreeState apvts;

    // Factory presets: layered Instrument / Stage / Genre.
    // Batch F preset audit (preset-distance-audit.py): 19 -> 8,
    // plain names that say what happens, values spread so every
    // preset is audibly different from its nearest neighbour.
    // Bypass is always cleared by a preset.
    struct FactoryPreset
    {
        const char* name;
        const char* instrument; // Vocal/Guitar/Piano/Bass/Drums/Strings/Full Mix
        const char* stage;      // Cleanup/Tracking/Mixing/Mastering/Creative
        const char* genre;      // Worship/Gospel/Pop/Rock/Lo-Fi/Podcast
        float timeMs, sync, feedback, lpHz, hpHz, pingPong;
        float mix, duck, drive;
    };
    static const std::vector<FactoryPreset>& getFactoryPresets();
    static const juce::StringArray& presetInstrumentCategories();
    static const juce::StringArray& presetStageCategories();
    static const juce::StringArray& presetGenreCategories();
    juce::StringArray getFactoryPresetNames();
    void applyFactoryPreset (int index);
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex.load(); }
    juce::String getCurrentPresetName() const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void setParamValue (const char* id, float value);
    void resetDspState() noexcept;

    double sampleRateNow = 48000.0;

    // Stereo delay lines, preallocated for 2.2 s at the prepared
    // rate (max free time 2000 ms; sync at slow tempo clamps to
    // the same ceiling). No allocation / locking in processBlock.
    std::vector<float> lineL, lineR;
    int lineSize = 0;
    int writePos = 0;

    // Smoothed / gliding state (audio thread only).
    double delaySamplesSm = 18000.0;  // pitch-glide read offset
    double feedbackSm = 0.38, mixSm = 0.28, duckSm = 0.0;
    double wowSm = 0.0, driveSm = 0.15, outGainSm = 1.0;
    double wowPhase = 0.0, flutterPhase = 0.0;
    double lpStateL = 0.0, lpStateR = 0.0;      // feedback LP one-pole
    double hpPrevInL = 0.0, hpPrevInR = 0.0;    // feedback HP one-pole
    double hpStateL = 0.0, hpStateR = 0.0;
    double duckEnv = 0.0;                        // dry peak envelope
    double duckGainSm = 1.0;
    double bypassMix = 1.0;                      // 1 active, 0 bypassed
    double bypassStep = 1.0 / 480.0;
    bool primed = false;

    std::atomic<int> currentPresetIndex { -1 };
    std::atomic<bool> applyingPresetOrState { false };

    struct ParamPtrs
    {
        std::atomic<float>* timeMs = nullptr;
        std::atomic<float>* sync = nullptr;
        std::atomic<float>* feedback = nullptr;
        std::atomic<float>* lpHz = nullptr;
        std::atomic<float>* hpHz = nullptr;
        std::atomic<float>* pingPong = nullptr;
        std::atomic<float>* mix = nullptr;
        std::atomic<float>* duck = nullptr;
        std::atomic<float>* wow = nullptr;
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* outputGain = nullptr;
        std::atomic<float>* bypass = nullptr;
        std::atomic<float>* motion = nullptr;
    } paramPtrs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FaflovDelayAudioProcessor)
};
