// PluginProcessor.cpp — Faflov Delay. Original DSP (see header).
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "FaflovSanitize.h"

namespace
{
float loadOr (std::atomic<float>* p, float fallback) noexcept
{
    return p != nullptr ? faflov::finiteOr (p->load(), fallback) : fallback;
}
double coeffForMs (double ms, double sr) noexcept
{
    return 1.0 - std::exp (-1.0 / juce::jmax (1.0, ms * 0.001 * sr));
}
// Transparent below 0.9, asymptotic to 1.2 above: the loop ceiling
// that keeps extreme feedback bounded without colouring repeats
// at normal levels.
float softCeiling (float x) noexcept
{
    const float a = std::abs (x);
    if (a <= 0.9f)
        return x;
    const float y = 0.9f + 0.3f * std::tanh ((a - 0.9f) / 0.3f);
    return x < 0.0f ? -y : y;
}
} // namespace

const juce::StringArray& FaflovDelayAudioProcessor::syncChoices()
{
    static const juce::StringArray choices {
        "Off", "1/2", "1/4", "1/4.", "1/8", "1/8.", "1/8T", "1/16", "1/16."
    };
    return choices;
}

double FaflovDelayAudioProcessor::syncBeats (int index) noexcept
{
    static const double beats[] = { 0.0, 2.0, 1.0, 1.5, 0.5, 0.75,
                                    1.0 / 3.0, 0.25, 0.375 };
    if (index < 0 || index >= 9)
        return 0.0;
    return beats[index];
}

float FaflovDelayAudioProcessor::syncMsFor (int index, double bpm) noexcept
{
    const double beats = syncBeats (index);
    if (beats <= 0.0)
        return 0.0f;
    const double safeBpm = juce::jlimit (20.0, 300.0,
                                         faflov::finiteOr (bpm, 120.0));
    return (float) juce::jlimit (10.0, 2000.0, beats * 60000.0 / safeBpm);
}

juce::AudioProcessorValueTreeState::ParameterLayout
FaflovDelayAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    auto addFloat = [&params] (const juce::String& id, const juce::String& name,
                               juce::NormalisableRange<float> range, float def,
                               const juce::String& unit = "")
    {
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, std::move (range), def,
            juce::AudioParameterFloatAttributes().withLabel (unit)));
    };

    addFloat ("timeMs",   "Delay Time",  { 10.0f, 2000.0f, 0.1f, 0.35f }, 375.0f, " ms");
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "sync", 1 }, "Tempo Sync", syncChoices(), 0));
    addFloat ("feedback", "Feedback",    { 0.0f, 92.0f },   38.0f, " %");
    addFloat ("lpHz",     "Repeat Lowpass",  { 500.0f, 18000.0f, 1.0f, 0.3f }, 6500.0f, " Hz");
    addFloat ("hpHz",     "Repeat Highpass", { 20.0f, 1000.0f, 1.0f, 0.35f }, 120.0f, " Hz");
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "pingPong", 1 }, "Ping-Pong", false));
    addFloat ("mix",      "Mix",         { 0.0f, 100.0f },  28.0f, " %");
    addFloat ("duck",     "Ducking",     { 0.0f, 100.0f },   0.0f, " %");
    // wow / outputGain restored (knob list A) at their original
    // positions and ranges; hidden from the editor, DSP intact.
    addFloat ("wow",      "Wow / Flutter", { 0.0f, 100.0f }, 0.0f, " %");
    addFloat ("drive",    "Repeat Warmth", { 0.0f, 100.0f }, 15.0f, " %");
    addFloat ("outputGain", "Output Gain", { -24.0f, 24.0f }, 0.0f, " dB");
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "bypass", 1 }, "Bypass", false));
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "motion", 1 }, "Motion", true));
    return { params.begin(), params.end() };
}

FaflovDelayAudioProcessor::FaflovDelayAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DELAY", createParameterLayout())
{
    auto cache = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    paramPtrs.timeMs = cache ("timeMs");
    paramPtrs.sync = cache ("sync");
    paramPtrs.feedback = cache ("feedback");
    paramPtrs.lpHz = cache ("lpHz");
    paramPtrs.hpHz = cache ("hpHz");
    paramPtrs.pingPong = cache ("pingPong");
    paramPtrs.mix = cache ("mix");
    paramPtrs.duck = cache ("duck");
    paramPtrs.wow = cache ("wow");
    paramPtrs.drive = cache ("drive");
    paramPtrs.outputGain = cache ("outputGain");
    paramPtrs.bypass = cache ("bypass");
    paramPtrs.motion = cache ("motion");
    for (auto* param : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            apvts.addParameterListener (ranged->paramID, this);
}

FaflovDelayAudioProcessor::~FaflovDelayAudioProcessor()
{
    for (auto* param : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
            apvts.removeParameterListener (ranged->paramID, this);
}

void FaflovDelayAudioProcessor::parameterChanged (const juce::String&, float)
{
    if (! applyingPresetOrState.load())
        currentPresetIndex.store (-1);
}

void FaflovDelayAudioProcessor::setParamValue (const char* id, float value)
{
    if (auto* param = apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

double FaflovDelayAudioProcessor::getTailLengthSeconds() const
{
    const double fb = juce::jlimit (0.0, 0.92,
                                    (double) loadOr (paramPtrs.feedback, 38.0f) * 0.01);
    const double t = juce::jmax (0.01, (double) effectiveTimeMs.load() * 0.001);
    if (fb < 0.01)
        return t;
    const double repeats = std::log (0.001) / std::log (fb);
    return juce::jlimit (t, 30.0, t * repeats);
}

bool FaflovDelayAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::stereo())
        || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::mono());
}

void FaflovDelayAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sampleRateNow = juce::jlimit (4000.0, 384000.0,
                                  faflov::finiteOr (sampleRate, 48000.0));
    lineSize = (int) std::ceil (2.2 * sampleRateNow) + 8;
    lineL.assign ((size_t) lineSize, 0.0f);
    lineR.assign ((size_t) lineSize, 0.0f);
    writePos = 0;
    bypassStep = 1.0 / juce::jmax (1.0, 0.010 * sampleRateNow);
    primed = false; // first block snaps smoothed state to parameters
    resetDspState();
    inputPeak.store (0.0f); outputPeak.store (0.0f); wetPeak.store (0.0f);
    duckDb.store (0.0f);
}

void FaflovDelayAudioProcessor::releaseResources() {}

void FaflovDelayAudioProcessor::resetDspState() noexcept
{
    std::fill (lineL.begin(), lineL.end(), 0.0f);
    std::fill (lineR.begin(), lineR.end(), 0.0f);
    lpStateL = lpStateR = hpPrevInL = hpPrevInR = hpStateL = hpStateR = 0.0;
    duckEnv = 0.0;
    duckGainSm = 1.0;
    // wow/flutter phases keep running (free-running tape wander).
}

void FaflovDelayAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0 || lineSize <= 0)
        return;
    processBlockCount.fetch_add (1);

    // Poison-proof entry (series pattern): NaN/Inf -> 0, clamp +/-8.
    faflov::sanitizeInputBuffer (buffer);

    const float sr = (float) sampleRateNow;
    const int sync = juce::jlimit (0, 8, (int) std::lround (loadOr (paramPtrs.sync, 0.0f)));
    double bpm = 120.0;
    if (sync > 0)
    {
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (auto b = pos->getBpm())
                    bpm = juce::jlimit (20.0, 300.0, faflov::finiteOr (*b, 120.0));
    }
    hostBpm.store ((float) bpm);
    const float timeMs = sync > 0
        ? syncMsFor (sync, bpm)
        : juce::jlimit (10.0f, 2000.0f, loadOr (paramPtrs.timeMs, 375.0f));
    effectiveTimeMs.store (timeMs);

    const double targetDelay = juce::jlimit (8.0, (double) lineSize - 4.0,
                                             (double) timeMs * 0.001 * sampleRateNow);
    const double feedbackT = juce::jlimit (0.0, 0.92,
                                           (double) loadOr (paramPtrs.feedback, 38.0f) * 0.01);
    const double mixT = juce::jlimit (0.0, 1.0,
                                      (double) loadOr (paramPtrs.mix, 28.0f) * 0.01);
    const double duckT = juce::jlimit (0.0, 1.0,
                                       (double) loadOr (paramPtrs.duck, 0.0f) * 0.01);
    const double wowT = juce::jlimit (0.0, 1.0,
                                      (double) loadOr (paramPtrs.wow, 0.0f) * 0.01);
    const double driveT = juce::jlimit (0.0, 1.0,
                                        (double) loadOr (paramPtrs.drive, 15.0f) * 0.01);
    const double outGainT = juce::Decibels::decibelsToGain (
        juce::jlimit (-24.0f, 24.0f, loadOr (paramPtrs.outputGain, 0.0f)));
    const bool pingPong = loadOr (paramPtrs.pingPong, 0.0f) > 0.5f && numChannels > 1;
    const bool bypassed = loadOr (paramPtrs.bypass, 0.0f) > 0.5f;

    const float lpHz = juce::jlimit (500.0f, 18000.0f, loadOr (paramPtrs.lpHz, 6500.0f));
    const float hpHz = juce::jlimit (20.0f, 1000.0f, loadOr (paramPtrs.hpHz, 120.0f));
    const double lpCoeff = 1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi
                                            * (double) juce::jmin (lpHz, sr * 0.45f) / sampleRateNow);
    const double hpCoeff = sampleRateNow
        / (sampleRateNow + 2.0 * juce::MathConstants<double>::pi * (double) hpHz);

    if (! primed)
    {
        delaySamplesSm = targetDelay;
        feedbackSm = feedbackT; mixSm = mixT; duckSm = duckT;
        wowSm = wowT; driveSm = driveT; outGainSm = outGainT;
        bypassMix = bypassed ? 0.0 : 1.0;
        primed = true;
    }

    const double glideCoeff = coeffForMs (60.0, sampleRateNow);  // pitch glide
    const double smoothCoeff = coeffForMs (12.0, sampleRateNow); // de-zipper
    const double duckAtk = coeffForMs (3.0, sampleRateNow);
    const double duckRel = coeffForMs (180.0, sampleRateNow);
    const double duckGainAtk = coeffForMs (8.0, sampleRateNow);
    const double duckGainRel = coeffForMs (160.0, sampleRateNow);
    const double wowInc = juce::MathConstants<double>::twoPi * 0.7 / sampleRateNow;
    const double flutterInc = juce::MathConstants<double>::twoPi * 6.3 / sampleRateNow;
    const double wowMaxSamples = 0.85 * 0.001 * sampleRateNow; // ~0.85 ms total

    auto readLine = [this] (const std::vector<float>& line, double delaySamples) noexcept
    {
        // Catmull-Rom cubic fractional read, poison-safe.
        const double d = juce::jlimit (1.0, (double) lineSize - 3.0,
                                       faflov::finiteOr (delaySamples, 1.0));
        double readPos = (double) writePos - d;
        while (readPos < 0.0)
            readPos += (double) lineSize;
        const int i1 = (int) readPos;
        const double frac = readPos - (double) i1;
        auto at = [&] (int i)
        {
            int idx = i % lineSize;
            if (idx < 0) idx += lineSize;
            return (double) faflov::finiteOr (line[(size_t) idx], 0.0f);
        };
        const double x0 = at (i1 - 1), x1 = at (i1), x2 = at (i1 + 1), x3 = at (i1 + 2);
        const double y = 0.5 * ((2.0 * x1) + (-x0 + x2) * frac
                                + (2.0 * x0 - 5.0 * x1 + 4.0 * x2 - x3) * frac * frac
                                + (-x0 + 3.0 * x1 - 3.0 * x2 + x3) * frac * frac * frac);
        return (float) faflov::finiteOr (y, 0.0);
    };

    float* left = buffer.getWritePointer (0);
    float* right = numChannels > 1 ? buffer.getWritePointer (1) : left;
    float inPeak = 0.0f, outPeak = 0.0f, wetPk = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        const float dryL = left[n];
        const float dryR = right[n];
        inPeak = juce::jmax (inPeak, std::abs (dryL), std::abs (dryR));

        // Pitch glide with a rate cap: the read offset may move
        // at most 0.5 samples/sample, so the read speed stays
        // within 0.5x-1.5x (pitch within an octave) even on huge
        // time jumps - tape-like, never a scrub click (tested).
        delaySamplesSm += juce::jlimit (-0.5, 0.5,
            glideCoeff * (targetDelay - delaySamplesSm));
        feedbackSm += smoothCoeff * (feedbackT - feedbackSm);
        mixSm += smoothCoeff * (mixT - mixSm);
        duckSm += smoothCoeff * (duckT - duckSm);
        wowSm += smoothCoeff * (wowT - wowSm);
        driveSm += smoothCoeff * (driveT - driveSm);
        outGainSm += smoothCoeff * (outGainT - outGainSm);

        wowPhase += wowInc;
        flutterPhase += flutterInc;
        if (wowPhase > juce::MathConstants<double>::twoPi)
            wowPhase -= juce::MathConstants<double>::twoPi;
        if (flutterPhase > juce::MathConstants<double>::twoPi)
            flutterPhase -= juce::MathConstants<double>::twoPi;
        const double wander = wowSm * wowMaxSamples
            * (0.7 * std::sin (wowPhase) + 0.3 * std::sin (flutterPhase));
        const double readDelay = delaySamplesSm + wander;

        const float wetLraw = readLine (lineL, readDelay);
        const float wetRraw = numChannels > 1 ? readLine (lineR, readDelay) : wetLraw;

        // Feedback path: HP -> LP -> warmth -> ceiling -> x feedback.
        auto shapeFeedback = [&] (float x, double& lpState,
                                  double& hpPrevIn, double& hpState) noexcept
        {
            const double hpOut = hpCoeff * (hpState + (double) x - hpPrevIn);
            hpPrevIn = x;
            hpState = hpOut;
            lpState += lpCoeff * (hpOut - lpState);
            double y = lpState;
            const double k = driveSm * 1.5;
            if (k > 0.01)
                // Unity small-signal gain (tanh(k*y)/k): warmth
                // compresses large repeats without ever raising
                // the loop gain above the Feedback setting, so
                // 92% feedback always decays (tested).
                y = std::tanh (k * y) / k;
            return softCeiling ((float) (y * feedbackSm));
        };
        const float fbL = shapeFeedback (wetLraw, lpStateL, hpPrevInL, hpStateL);
        const float fbR = shapeFeedback (wetRraw, lpStateR, hpPrevInR, hpStateR);

        if (pingPong)
        {
            // Cross-inject and cross-feed: repeats alternate sides.
            lineL[(size_t) writePos] = softCeiling (dryR + fbR);
            lineR[(size_t) writePos] = softCeiling (dryL + fbL);
        }
        else
        {
            lineL[(size_t) writePos] = softCeiling (dryL + fbL);
            if (numChannels > 1)
                lineR[(size_t) writePos] = softCeiling (dryR + fbR);
        }
        writePos = (writePos + 1) % lineSize;

        // Self-ducking: dry envelope pulls the wet level down.
        const double dryLevel = juce::jmax ((double) std::abs (dryL),
                                            (double) std::abs (dryR));
        duckEnv += (dryLevel > duckEnv ? duckAtk : duckRel) * (dryLevel - duckEnv);
        // Max ~14 dB of ducking at Amount 100% (gain floor 0.2):
        // strong but never fully gates the repeats.
        const double duckTarget = 1.0 - duckSm * 0.8
            * juce::jlimit (0.0, 1.0, duckEnv * 1.2);
        duckGainSm += (duckTarget < duckGainSm ? duckGainAtk : duckGainRel)
                      * (duckTarget - duckGainSm);

        const float wetL = (float) (wetLraw * duckGainSm);
        const float wetR = (float) (wetRraw * duckGainSm);
        wetPk = juce::jmax (wetPk, std::abs (wetL), std::abs (wetR));

        const float activeL = (float) ((dryL * (1.0 - mixSm) + wetL * mixSm) * outGainSm);
        const float activeR = (float) ((dryR * (1.0 - mixSm) + wetR * mixSm) * outGainSm);

        const double bypassTarget = bypassed ? 0.0 : 1.0;
        if (bypassMix < bypassTarget)
            bypassMix = juce::jmin (bypassTarget, bypassMix + bypassStep);
        else if (bypassMix > bypassTarget)
            bypassMix = juce::jmax (bypassTarget, bypassMix - bypassStep);
        const double t = bypassMix;
        const float blend = (float) (t * t * (3.0 - 2.0 * t)); // smoothstep

        left[n] = activeL * blend + dryL * (1.0f - blend);
        if (numChannels > 1)
            right[n] = activeR * blend + dryR * (1.0f - blend);
        outPeak = juce::jmax (outPeak, std::abs (left[n]),
                              numChannels > 1 ? std::abs (right[n]) : 0.0f);
    }

    // Non-finite output guard: replace + reset loop state.
    if (faflov::sanitizeOutputBuffer (buffer))
        resetDspState();

    inputPeak.store (inPeak);
    outputPeak.store (outPeak);
    wetPeak.store (wetPk);
    duckDb.store ((float) juce::jmax (0.0, -juce::Decibels::gainToDecibels (
                                            juce::jmax (1.0e-4, duckGainSm))));
}

juce::AudioProcessorEditor* FaflovDelayAudioProcessor::createEditor()
{
    return new FaflovDelayEditor (*this);
}

// ---------------------------------------------------------------- presets
const std::vector<FaflovDelayAudioProcessor::FactoryPreset>&
FaflovDelayAudioProcessor::getFactoryPresets()
{
    // sync: 0 Off 1 1/2 2 1/4 3 1/4. 4 1/8 5 1/8. 6 1/8T 7 1/16 8 1/16.
    // Batch F (2026-12-15): 19 -> 8. Distance audit showed the
    // old set's median nearest-neighbour distance was 0.87
    // perceptual steps (several pairs < 0.6: same sound, two
    // names). These eight are spread across slap / synced echo /
    // ping-pong / wash / dark tape / room / subtle glue, with
    // plain names: instrument + what you will hear.
    static const std::vector<FactoryPreset> presets = {
        // name, instrument, stage, genre, time, sync, fb, lp, hp, pp, mix, duck, drive
        { "Vocal Slapback (short)", "Vocal", "Mixing", "Pop",
          95, 0, 10, 6500, 200, 0, 24, 15, 10 },
        { "Vocal Quarter Echo (ducking)", "Vocal", "Mixing", "Worship",
          500, 2, 38, 4800, 180, 0, 30, 50, 12 },
        { "Guitar Dotted Eighth", "Guitar", "Mixing", "Worship",
          375, 5, 45, 5200, 140, 0, 36, 10, 18 },
        { "Guitar Ping-Pong Sixteenths", "Guitar", "Creative", "Pop",
          188, 7, 48, 6000, 150, 1, 34, 5, 14 },
        { "Piano Long Wash (half note)", "Piano", "Creative", "Worship",
          1000, 1, 58, 3400, 100, 1, 36, 25, 10 },
        { "Dark Tape Echo (long, warm)", "Full Mix", "Creative", "Lo-Fi",
          410, 0, 55, 2200, 180, 0, 38, 10, 48 },
        { "Drums Short Room Slap", "Drums", "Mixing", "Rock",
          135, 0, 20, 4500, 240, 0, 22, 35, 16 },
        { "Full Mix Subtle Eighth", "Full Mix", "Mastering", "Pop",
          250, 4, 24, 4000, 220, 0, 14, 45, 6 },
    };
    return presets;
}

const juce::StringArray& FaflovDelayAudioProcessor::presetInstrumentCategories()
{
    static const juce::StringArray c { "Vocal", "Guitar", "Piano", "Bass",
                                       "Drums", "Strings", "Full Mix" };
    return c;
}
const juce::StringArray& FaflovDelayAudioProcessor::presetStageCategories()
{
    static const juce::StringArray c { "Cleanup", "Tracking", "Mixing",
                                       "Mastering", "Creative" };
    return c;
}
const juce::StringArray& FaflovDelayAudioProcessor::presetGenreCategories()
{
    static const juce::StringArray c { "Worship", "Gospel", "Pop", "Rock",
                                       "Lo-Fi", "Podcast" };
    return c;
}

juce::StringArray FaflovDelayAudioProcessor::getFactoryPresetNames()
{
    juce::StringArray names;
    for (const auto& p : getFactoryPresets())
        names.add (p.name);
    return names;
}

juce::String FaflovDelayAudioProcessor::getCurrentPresetName() const
{
    const int i = getCurrentPresetIndex();
    const auto& presets = getFactoryPresets();
    return i >= 0 && i < (int) presets.size() ? juce::String (presets[(size_t) i].name)
                                              : juce::String();
}

void FaflovDelayAudioProcessor::applyFactoryPreset (int index)
{
    const auto& presets = getFactoryPresets();
    if (index < 0 || index >= (int) presets.size())
        return;
    const auto& p = presets[(size_t) index];
    applyingPresetOrState.store (true);
    setParamValue ("timeMs", p.timeMs);
    setParamValue ("sync", p.sync);
    setParamValue ("feedback", p.feedback);
    setParamValue ("lpHz", p.lpHz);
    setParamValue ("hpHz", p.hpHz);
    setParamValue ("pingPong", p.pingPong);
    setParamValue ("mix", p.mix);
    setParamValue ("duck", p.duck);
    // Hidden parameters: drive/hpHz carry the preset's repeat
    // colour; wow/outputGain are pinned to the batch-F sound
    // (no wander, unity output) so presets land unchanged.
    setParamValue ("wow", 0.0f);
    setParamValue ("drive", p.drive);
    setParamValue ("outputGain", 0.0f);
    setParamValue ("bypass", 0.0f);
    applyingPresetOrState.store (false);
    currentPresetIndex.store (index);
}

// ------------------------------------------------------------------ state
void FaflovDelayAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", currentPresetIndex.load(), nullptr);
    state.setProperty ("presetName", getCurrentPresetName(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void FaflovDelayAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            faflov::sanitizeStateTree (tree);
            // Parameters absent from an old state must return to
            // their defaults, not keep the current values: reset
            // first, then replace (series old-state pattern).
            applyingPresetOrState.store (true);
            for (auto* param : getParameters())
                if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
                    ranged->setValueNotifyingHost (ranged->getDefaultValue());
            apvts.replaceState (tree);
            applyingPresetOrState.store (false);

            int index = xml->getIntAttribute ("presetIndex", -1);
            const auto name = xml->getStringAttribute ("presetName");
            if (name.isNotEmpty())
            {
                const int byName = getFactoryPresetNames().indexOf (name);
                if (byName >= 0)
                    index = byName;
            }
            if (index < 0 || index >= (int) getFactoryPresets().size())
                index = -1;
            currentPresetIndex.store (index);
        }
    }
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FaflovDelayAudioProcessor();
}
