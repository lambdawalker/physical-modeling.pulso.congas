# Cuero conga set calibration

[Model and measurements](Model.md) · [Execution profiles and migration](Execution.md) · [Playing guide](../README.md)

## Reference and synthesis

- The three sets follow the dry Kontakt Cuba recordings in Tumba, Conga, Quinto order. The fit covers six strokes from C through F and ten MIDI velocities per drum. The third take at each velocity was reserved for comparison. Cuero generates the hits with its physical model.
- For C♯, Cuero uses the rise in palm and finger force to excite short air and head resonances. Palm cup, firmness, and velocity shape the attack. The head partials follow the tuning.
- For D, the palm briefly traps air against the head. A vented pressure response excites a short pop, the head and cavity exchange energy, and hand contact damps the initial vibration. The amount and timing are tuned separately for the three drums.
- The Quinto open tone has a softer initial peak that builds as the fingers lift. Its muted stroke has its own velocity-level correction. The factory Master now starts at 0 dB, and existing sessions recall their saved Master value.
- Ambience starts at zero. This lets the dry model be compared directly and keeps early reflections available as an effect.

## Validation against separate takes

We compared the dry stereo renderer at commit `360b8a6` with the calibrated
renderer at 48 kHz. The earlier renderer used its single factory set for
all three targets. The new renderer used the matching set. Each run started
from the factory state. The figures below are mean absolute errors in dB on
540 third takes, with equal weight for every note and velocity.

| Measurement | Previous | Calibrated |
|---|---:|---:|
| RMS level, first 120 ms | 3.61 | 0.87 |
| Peak level, first 120 ms | 3.53 | 1.68 |
| Change in level from 0–20 ms to 80–100 ms | 3.68 | 1.82 |
| Share of energy above 1.5 kHz, first 100 ms | 5.73 | 2.25 |

One common −2.56 dB offset aligns the recording level with Cuero's existing
output. It comes from the median difference between the earlier renderer and
the first two takes of the three Set 1 open notes at velocity 127. The same
offset applies to all three sets and both renderers. The decay and spectral
ratios are independent of that offset.

On Set 1 alone, RMS error fell from 1.31 to 1.05 dB. The largest remaining
difference in high-frequency energy is the D♯ dry knock, with a mean
absolute error of 3.72 dB across the sets. The model captures typical
pitches and dynamics. Individual takes can have different attacks and
dominant partials.

## Playing and editing

- Adding a drum activates its six notes and keyboard shortcuts immediately. The first three ranges start at MIDI 48, 60, and 72, and each additional slot moves up one octave through MIDI 120–125. Hold Shift for the lowercase shortcuts on slots 5–7. The piano lights the MIDI note played even when multiple notes share an execution profile.
- Space auditions the current unsaved execution draft once per press. Space still types a space in a profile or layout name.
- The single die varies the selected drum. The two dice vary tuning, decay, dimensions, skin mass, stiffness, opening, and lug imbalance for each active drum by up to 20% of its current values. The controls obey their limits and leave zero values at zero. Both buttons align with the right edge of the knobs panel.
- The rack's Mute and Solo buttons were removed. The underlying controls keep their parameter IDs and saved values for recall and automation.
