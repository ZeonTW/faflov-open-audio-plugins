# Build and test record

On 2026-12-27, this repository's Faflov Delay source configured with CMake, Visual Studio 2022, MSVC 19.44.35230.0, Windows SDK 10.0.26100.0 and local JUCE 8.0.14. `FaflovDelay_VST3` and `DelayTests` built successfully (confirmed by an incremental rebuild with exit code 0). The offline test executable returned **71 checks, 0 failures** (exit code 0).

The local source preparation changed only CMake's placeholder contact details, introductory comment and MSVC `/utf-8` flag; DSP, plugin IDs and parameter IDs were not edited. No release binary is supplied here. The earlier pilot build emitted C4819 code-page and C4244 narrowing warnings. The new `/utf-8` build eliminated code-page warnings; narrowing warnings remain to review. GUI, real DAW, saved-state and automation checks have not been performed for this public-source snapshot.
