# Cuero ensemble model and calibration

[Playing and installation](../README.md) · [Hear the stroke sequence](../Demos/Strokes.wav)

## Reference and mapping

All three sets use the same three octaves. Each drum uses C through F. Native Instruments describes the three-drum Conga Set in the [Cuba manual](https://docs.native-instruments.com/pdf-guides/spotlight_collection/Cuba_Manual_English_29_06_2021.pdf#page=7). The drum names follow the recording folders. The register labels describe the measured open tones.

| Drum | MIDI | Set 1 | Set 2 | Set 3 | Nominal diameter |
|---|---|---:|---:|---:|---:|
| Tumba (Low) | 48–53 | 220 Hz | 242 Hz | 231 Hz | 12.5 in |
| Conga (Mid) | 60–65 | 265 Hz | 315 Hz | 303 Hz | 11.75 in |
| Quinto (High) | 72–77 | 364 Hz | 394 Hz | 365 Hz | 11 in |

The table gives the modeled open frequencies at factory tuning. We measured
1,620 isolated strikes across three sets, 18 notes per set, ten MIDI velocities
from 1 to 127 in steps of 14, and three takes. The original fit used the first two takes at each
velocity and reserved the third for [validation](Improvements.md). The
current open and muted calibration uses all three benchmark takes at
velocities 43, 85 and 113. F♯ through B contain timed groups of
hits and were excluded. The source identifies the open and muted strokes.
The other names describe the measured sounds. The following examples use Set 1.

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
weights. Each set supplies eight principal frequencies, a decay time and an
initial loss factor per drum. The contact weights depend on the drum,
set and stroke. Grip and its timing determine how rapidly the modes lose
energy. A fast force-driven texture adds contact sound to harder hits.

For the nine mutes and five revised open tones, Cuero interpolates
signed velocity and displacement coefficients from soft, medium and hard
strikes. The two components set the relative phase of the resonances.
Eight principal head modes and two air modes respond to contact force.
Eight short modes respond to increasing force under the hand. These
replace the upper modes for those strikes, keeping the voice at 20
resonators including the two shell modes. The ringing state carries
across strikes. The four remaining open tones retain their original
coupling.

[HeadResponse.hpp](../Source/HeadResponse.hpp) stores the coefficients,
hand loading and noise amounts. A separate gain curve at seven-velocity
intervals compensates for level changes as the modes blend. The fit used
simulated microphone paths and several contact positions per strike.
The performance controls still change the physical excitation.

On C♯, the rate of loading under the palm and fingers excites a short
air resonance and upper head partials. Palm cup, firmness and velocity
shape their strength. The cupped hand briefly covers the head and
softens the first few milliseconds of the attack. The head partials
follow the drum tuning.

On E, the palm partially covers the vibrating skin during the attack.
A vented contact removes the steady part of the applied force. Signed
coupling weights spread excitation across the head and air modes, so
small changes in placement are less likely to silence the main tone.
The model narrows the noise band under the hand and reduces the effective
contact area over 12–42 ms. The striking fingers and a held grip act on
the same patch. The larger of the two loads sets its pressure, and the
grip envelope takes over as the fingers lift. CC1 starts from that load.
A small mass correction offsets the pressure bend while the hand rests
on the skin. These are fitted approximations.

On the **Set 3 Tumba**, play Q (MIDI 48) and T (MIDI 52) to compare
the open and muted strokes. The open stroke starts uncovering the skin
after 0.5 ms. The muted stroke keeps it covered for 2.6 ms. Moving the
strike toward the center changes which partials sound strongest. Under a
mute, position also changes how quickly the hand absorbs the main head
resonance and how the air impulse combines with it. These values were
fitted to the recording and do not describe measured hand motion.

Compare the same strokes on each set using **Q / T** for Tumba,
**A / G** for Conga and **Z / B** for Quinto. Each drum now has separate
open and muted values for hand stiffness, the gap between palm and fingers,
skin coverage, lift timing and the noise of the impact. Moving the hand
sideways redistributes energy between the modes. The model changes the
incoming impulse while the previous strike continues to ring.

The [radar report](../benchmark/index.html) compares all 18 strokes
with the original benchmark baseline. Velocities 57 and 99 check the
interpolation with the same sampler and were excluded from the fit.
Existing kits keep their settings. Listen again to the balance between
open and muted hits in saved performances.

Each stroke has an interpolated velocity curve for the strength of
the impact. Initial hand contact absorbs energy more rapidly than
the smaller area of the resting hand. This lets short strokes keep
a faint residual ring without adding an echo.

The factory Master starts at 0 dB. Compare dry open tones at equal
MIDI velocity using both peak level and stereo RMS over the first
120 ms. On open strokes, the hand partially covers the vibrating skin
at impact and lifts over the next few milliseconds. The amount of cover depends on
the drum, set and palm contact.

Environment → Ambience mixes early reflections from 1 to 41 ms.
It starts dry and follows Bypass FX. The plug-in contains no
source WAVs or sampled impulse responses.

## Recall and checks

The rack repeats Tumba, Conga, Quinto in slot order. Older kits retain their count and performance settings. Extra slots can use custom note assignments. Existing parameter IDs
remain in place. The global set is saved in version 8 kits. The stroke
type follows a copied recipe, and the destination drum supplies its tuning
and coupling. Set changes leave decaying voices alone until the next hit.

In the Pedalboard VST3 test, process audio after setting **Conga set**
before taking a `raw_state` snapshot. A snapshot taken immediately after
changing the controller captured the previous set. Saving after playback
restored both the selection and the open frequency.

Run `scripts/test.sh` for routing, dynamics, timing, playback and
kit recall. Run `uv run Source/tools/measure.py` for the dominant
frequency and decay of all nine open hits or supply a path to analyze a local
reference. Run `uv run Source/tools/demo.py --compare-sets Downloads/Calibration`
to make a 24-second comparison with the same MIDI phrase starting at 0, 8 and
16 seconds. A single gain across the WAV preserves the relative dynamics.
Run `uv run Source/tools/demo.py` to regenerate the
synthesized WAVs and MIDI in Demos.
