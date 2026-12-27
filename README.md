# Faflov Open Audio Plugins

Free and open source tools for learning and creating audio. This repository currently contains **Faflov Delay**. It is an early source release; there is no downloadable binary release yet.

## Faflov Delay

A tempo synced delay with ping pong repeats, feedback filtering, ducking and warmth. The VST3 source and its offline tests are in [`delay-vst3`](delay-vst3/). The design and DSP are Faflov's work. The project is maintained by ZeonTW.

## Current support and evidence

Windows x64 source was configured with Visual Studio 2022, Windows SDK 10.0.26100.0 and JUCE 8.0.14. The VST3 target built; the existing offline suite returned **71 checks, 0 failures**. See [build and test record](BUILD_TEST.md). Ableton Live loading, audio, automation, state persistence and unloading have **not** been verified for this source release. macOS and mobile platforms are not verified.

## Build

Install Visual Studio 2022 C++ build tools and Windows SDK. Supply the [JUCE 8.0.14](https://github.com/juce-framework/JUCE/tree/8.0.14) source separately; JUCE is not vendored here.

```powershell
cmake -S delay-vst3 -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_DIR=C:/path/to/JUCE-8.0.14
cmake --build build --config Release --target FaflovDelay_VST3 DelayTests
./build/Release/DelayTests.exe
```

`delay-vst3/CMakeLists.txt` can fetch the pinned JUCE tag if `JUCE_DIR` is not supplied. The build does not copy the plugin into the system VST3 directory. ASIO is disabled in this plugin build.

## License and contributions

Faflov source code and original artwork in this repository are offered under **GNU AGPLv3 only**; see [LICENSE](LICENSE) and [copyright notice](COPYRIGHT.md). Embedded Caveat and Inter fonts remain under SIL OFL 1.1. JUCE and the VST3 SDK retain their own terms; see [third party notices](THIRD_PARTY_NOTICES.md). Faflov's name and logo identify the project; the source license does not grant trademark endorsement.

Bug reports and contributions are welcome through GitHub issues and pull requests. See [CONTRIBUTING.md](CONTRIBUTING.md) and [SECURITY.md](SECURITY.md). The roadmap describes intended work rather than shipped features.
