# Fonts (Faflov plugins)

Embedded in the plugin binary via JUCE BinaryData (`Assets/Fonts/*.ttf`,
`juce_add_binary_data` in `CMakeLists.txt`). No fonts need to be installed
on the user's machine. UI text is English only.

| Use | Font | File | Licence |
|-----|------|------|---------|
| "Overflow" wordmark / big titles (>= 20 px) | Caveat Bold (handwritten) | `Caveat-Bold.ttf` | SIL OFL 1.1 (`OFL-Caveat.txt`) |
| All UI labels, values, numbers | Inter Regular / Bold | `Inter-Regular.ttf`, `Inter-Bold.ttf` | SIL OFL 1.1 (`OFL-Inter.txt`) |

Sources: github.com/google/fonts — `ofl/caveat` (Caveat, variable wght),
`ofl/inter` (Inter, variable opsz/wght). Static instances were produced
from the variable fonts with fontTools `varLib.instancer`
(Caveat wght=700; Inter wght=400/700, opsz=14).

Handwritten Caveat is used ONLY for the logo/wordmark — never for small
labels, tooltips or values (unreadable at 10-12 px). Chinese is not used
in the plugin UI, so no CJK font is embedded.
