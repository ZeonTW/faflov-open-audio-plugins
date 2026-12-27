# Faflov Open Audio Plugins

Free and open source tools for learning and creating audio. This repository currently contains **Faflov Delay**. It is an early source release; there is no downloadable binary release yet.

## Our mission

**Faflov serves people, and music-making should be accessible to everyone.**

Faflov began with the experience of learning music production independently. Finding the right tools was difficult, free resources were scattered, and the cost of professional software could become a barrier before a beginner had even made a first song.

We want to make that journey easier, particularly for young people and learners with limited financial resources. Our goal is to provide a coherent set of free, open source audio tools that people can grow with, from their first recording to professional workflows. The planned funding model is voluntary support rather than paid feature unlocks.

Faflov is also for people who genuinely enjoy making music. We believe technology should help creators develop their own sound, understand their decisions and express their identity, without replacing the creative process they love. Our direction is to use AI as an optional advisor, not as a substitute for the creator.

## Faflov Delay

A tempo synced delay with ping pong repeats, feedback filtering, ducking and warmth. The VST3 source and its offline tests are in [`delay-vst3`](delay-vst3/). The design and DSP are Faflov's work. The project is maintained by ZeonTW.

## Current support and evidence

Windows x64 source was configured with Visual Studio 2022, Windows SDK 10.0.26100.0 and JUCE 8.0.14. The VST3 target built; the existing offline suite returned **71 checks, 0 failures**. See [build and test record](BUILD_TEST.md). Ableton Live loading, audio, automation, state persistence and unloading have **not** been verified for this source release. macOS and mobile platforms are not verified.

## Where Faflov is going

Delay is the first public source release of a wider project. We intend to grow the ecosystem through small, well-tested releases rather than publish unfinished tools all at once.

- **Open audio plugins:** additional independently usable effects for recording, repair, mixing and creative sound design, each released after testing and license review.
- **Faflov Studio:** a planned native digital audio workstation (DAW), starting with Windows, with a longer-term goal of macOS and mobile support. Desktop plugins remain independently usable in compatible hosts.
- **Optional AI guidance:** a planned creative and technical advisor that helps users learn and make informed choices while retaining manual control of their work.
- **Faflov community:** a planned space for sharing presets and effect chains, learning from other creators, showcasing work, discovering events and participating in community challenges. Recognition should be based on genuine contributions, not on how much someone pays.

These are development goals, not features provided by this repository today. The Studio, AI advisor, mobile versions and community platform are not part of this release. See [ROADMAP.md](ROADMAP.md) for the immediate development priorities.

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
