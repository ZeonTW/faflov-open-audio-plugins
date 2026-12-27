# Faflov Delay

Original tempo-sync / ping-pong delay (Reverb's sister in Space).
Tempo-sync divisions as a button row (Off, 1/2, 1/4, 1/4., 1/8,
1/8., 1/8T, 1/16, 1/16.) plus free ms time; filtered feedback
(repeat lowpass/highpass), ping-pong, self-ducking and 
warmth drive, wine-glass Mix. REPEAT LP/HP and WARMTH (LOOP) sit
in the feedback loop, shaping repeats only. UI: sun + draggable
satellites — orbit radius = delay time, trail = feedback,
ping-pong alternates L/R. Dragging a satellite (grab it first;
stray clicks in the sky do nothing) sets free time (sync turns
Off); while sync is on, the TIME knob is disabled.
Time changes pitch-glide; feedback is capped at 92% with an
in-loop soft ceiling. 8 factory presets with plain names (batch F audit trim;
Instrument/Stage/Genre menu kept). Five main controls
(knob list A, 2026-12-15): Echo Time, Repeats, Repeat Tone
(lowpass), Duck Under Dry knobs + wine-glass Mix, plus Sync /
Ping-Pong buttons. Repeat Highpass and Repeat Warmth are
hidden parameters (presets still set them); Wow/Flutter and
Output Gain parameter IDs deleted by batch F are restored
hidden at their original order positions with DSP intact, so
old states/automation reconnect; presets pin wow 0, output
unity.

Build (Linux verification):
  cmake -B build -DJUCE_DIR=/path/to/JUCE-8.0.14 -DCMAKE_BUILD_TYPE=Release
  cmake --build build -j1
  ./build/DelayTests [--gui-smoke | --screenshots <dir>]

PLUGIN_CODE OvDl, BUNDLE_ID com.faflov.delay, VST3 Fx;Delay.
Linux tests do not prove Windows/Ableton Live behaviour.
