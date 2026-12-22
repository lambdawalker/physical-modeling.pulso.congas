# Cuero ensemble model and calibration

[Playing and installation](../README.md) · [Hear the stroke sequence](../Demos/Strokes.wav)

## Reference and mapping

The default rack follows three octaves of the Set 1 recordings. Each drum uses C through F. Native Instruments describes the three-drum Conga Set in the [Cuba manual](https://docs.native-instruments.com/pdf-guides/spotlight_collection/Cuba_Manual_English_29_06_2021.pdf#page=7). The drum names follow the recording folders. The register labels describe the measured open tones.

| Drum | MIDI | Open tone | Nominal diameter |
|---|---|---|---|
| Tumba (Low) | 48–53 | 220 Hz | 12.5 in |
| Conga (Mid) | 60–65 | 265 Hz | 11.75 in |
| Quinto (High) | 72–77 | 364 Hz | 11 in |

Calibration uses 540 dry takes across 18 notes and ten velocities
from 1 to 127 in steps of 14. The first two takes at each velocity
set the response curves. The third serves as a listening and measurement
check. The source verifies the open and muted labels. The other names
describe each measured sound.

| Tumba MIDI | Stroke | Measured Tumba feature |
|---|---|---|
| 48 | Open tone | Sustained 220 Hz head tone with a companion near 367 Hz |
| 49 | Bright attack | Broadband strike and a brief 218/366 Hz ring |
| 50 | Low hit | Strong low body around 120 Hz and a short tail |
| 51 | Dry knock | Short contact with energy near 220 and 300 Hz |
| 52 | Muted tone | Head energy carries through the first 40–60 ms, then falls sharply |
| 53 | Bright short hit | Short hit with early energy around 185 and 305 Hz |

All three shells use a nominal 30-inch height. The source
did not supply measurements of the drum's construction.

## Synthesis

Each stroke drives the same head, air and shell modes through unilateral
spring contacts. Strike position, palm share and finger spread affect
modal coupling. The six contacts also have separate calibrated coupling
weights. Grip and its timing determine how rapidly the modes lose
energy. A fast force-driven texture adds contact sound to harder hits.
On C♯, the rate of loading under the palm and fingers excites a short
air resonance and upper head partials. Palm cup, firmness and velocity
shape their strength. The cupped hand briefly covers the head and
softens the first few milliseconds of the attack. The head partials
follow the drum tuning.

Each stroke has an interpolated velocity curve for the strength of
the impact. Initial hand contact absorbs energy more rapidly than
the smaller area of the resting hand. This lets short strokes keep
a faint residual ring without adding an echo.

The factory Master starts at 0 dB. Compare dry open tones at equal
MIDI velocity using both peak level and stereo RMS over the first
120 ms. On the Quinto, the fingers briefly cover the open stroke
before lifting over the first 10 ms. This keeps its early peak in
balance with the ringing head.

Environment → Ambience mixes early reflections from 1 to 41 ms.
It starts dry and follows Bypass FX. The plug-in contains no
source WAVs or sampled impulse responses.

## Recall and checks

The rack repeats Tumba, Conga, Quinto in slot order. Older kits retain their count and performance settings. Extra slots can use custom note assignments. Existing parameter IDs
remain in place, with the new contact calibration appended for recall.
The same coupling is carried when a player copies a recipe for a key.

Run `scripts/test.sh` for routing, dynamics, timing, playback and
kit recall. Run `uv run Source/tools/measure.py` for the dominant
frequency of the rendered open hit or supply a path to analyze a local
reference. Run `uv run Source/tools/demo.py` to regenerate the
synthesized WAVs and MIDI in Demos.
