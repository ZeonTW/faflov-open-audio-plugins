// FaflovSanitize.h — poison-proofing helpers shared by the whole series.
//
// Background (QA 2026-12-13, B-01..B-03): a NaN/Inf/huge sample from an
// upstream plugin, or a NaN value in a saved state, could poison DSP
// state permanently (silence, non-finite output, or in Rotary a crash).
// These helpers are the series-wide first line of defence:
//
//  * sanitizeInputBuffer() at processBlock entry: non-finite -> 0,
//    magnitude clamped to +/-8 (+18 dBFS, far above any sane DAW level)
//    so a 1e20 burst cannot ring feedback networks for seconds.
//  * sanitizeOutputBuffer() at processBlock exit: non-finite -> 0 only
//    (legitimate high-gain peaks are preserved). Returns true if any
//    non-finite sample was found, so the caller can reset DSP state.
//  * sanitizeStateTree() before APVTS replaceState: any PARAM whose
//    "value" property is non-finite is dropped (parameter keeps its
//    current/default value instead of storing NaN and re-saving it);
//    other non-finite numeric properties are removed likewise.
//  * finiteOr() for raw parameter loads in DSP code paths where a NaN
//    would be dangerous (delay times, coefficients, phases).
//
// Audio-thread safe: no allocation, no locks.
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_data_structures/juce_data_structures.h>
#include <cmath>

namespace faflov
{

inline float finiteOr (float v, float fallback) noexcept
{
    return std::isfinite (v) ? v : fallback;
}

inline double finiteOr (double v, double fallback) noexcept
{
    return std::isfinite (v) ? v : fallback;
}

inline float sanitizeSample (float v) noexcept
{
    if (! std::isfinite (v))
        return 0.0f;
    return juce::jlimit (-8.0f, 8.0f, v);
}

inline void sanitizeInputBuffer (juce::AudioBuffer<float>& buffer) noexcept
{
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        const int n = buffer.getNumSamples();
        for (int i = 0; i < n; ++i)
            data[i] = sanitizeSample (data[i]);
    }
}

// Returns true if any non-finite sample was replaced (DSP state may be
// poisoned; caller should reset its DSP state before the next block).
inline bool sanitizeOutputBuffer (juce::AudioBuffer<float>& buffer) noexcept
{
    bool found = false;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        const int n = buffer.getNumSamples();
        for (int i = 0; i < n; ++i)
        {
            if (! std::isfinite (data[i]))
            {
                data[i] = 0.0f;
                found = true;
            }
        }
    }
    return found;
}

inline void sanitizeStateTree (juce::ValueTree tree)
{
    if (! tree.isValid())
        return;

    // Drop non-finite numeric properties (except PARAM "value", handled
    // below by dropping the whole PARAM so the parameter keeps its
    // current/default value).
    for (int i = tree.getNumProperties() - 1; i >= 0; --i)
    {
        const auto name = tree.getPropertyName (i);
        const auto value = tree.getProperty (name);
        if ((value.isDouble() || value.isInt() || value.isInt64())
            && ! std::isfinite ((double) value))
            tree.removeProperty (name, nullptr);
    }

    for (int i = tree.getNumChildren() - 1; i >= 0; --i)
    {
        auto child = tree.getChild (i);
        if (child.hasType ("PARAM") && child.hasProperty ("value"))
        {
            const double v = (double) child.getProperty ("value");
            if (! std::isfinite (v))
            {
                tree.removeChild (i, nullptr);
                continue;
            }
        }
        sanitizeStateTree (child);
    }
}

} // namespace faflov
