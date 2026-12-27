# Third-party notices

- **JUCE 8.0.14** is a build dependency, not copied into this repository. JUCE's modules are offered under AGPLv3 or a commercial license. This repository chooses the AGPLv3 route for JUCE use. Consult the [JUCE 8.0.14 license and dependency list](https://github.com/juce-framework/JUCE/blob/8.0.14/LICENSE.md). Any binary release will need a corresponding source and notice review.
- **Steinberg VST3 SDK**, bundled with the pinned JUCE source, uses the MIT license in that source tree. The license text from the local JUCE 8.0.14 copy is in [`licenses/VST3-SDK-MIT.txt`](licenses/VST3-SDK-MIT.txt). VST is a trademark of Steinberg Media Technologies GmbH; VST3 here describes format compatibility.
- **Caveat Bold and Inter Regular/Bold** are embedded font derivatives under SIL Open Font License 1.1. The included source/provenance notes and license texts are in [`delay-vst3/Assets/Fonts/`](delay-vst3/Assets/Fonts/).
- **ASIO SDK** is not included or enabled (`JUCE_ASIO=0`).

The plugin also relies on JUCE's own dependency tree. Refer to the pinned JUCE `LICENSE.md` for its full third-party list before distributing binaries.
