# Cuero conga set calibration

[Model and measurements](Model.md) · [Execution profiles and migration](Execution.md) · [Playing guide](../README.md)

## Reference and synthesis

- The three sets follow the dry Kontakt Cuba recordings in Tumba, Conga, Quinto order. The fit covers six strokes from C through F and ten MIDI velocities per drum. The original fit reserved the third take at each velocity for comparison. Cuero generates the hits with its physical model.
- For C♯, Cuero uses the rise in palm and finger force to excite short air and head resonances. Palm cup, firmness, and velocity shape the attack. The head partials follow the tuning.
- For D, the palm briefly traps air against the head. A vented pressure response excites a short pop, the head and cavity exchange energy, and hand contact damps the initial vibration. The amount and timing are tuned separately for the three drums.
- The Quinto open tone has a softer initial peak that builds as the fingers lift. Its muted stroke has its own velocity-level correction. The factory Master now starts at 0 dB, and existing sessions recall their saved Master value.
- Ambience starts at zero. This lets the dry model be compared directly and keeps early reflections available as an effect.

## Open and muted tones at a13cb8d

[Listen to the changes](../Demos/Head-AB.wav) · [Explore each stroke and velocity](../benchmark/index.html)

The 26-second clip compares the previous VST3 (e7bf25f) with this one.
Set 1 starts at 0.0 s, Set 2 at 7.6 s and Set 3 at 16.8 s. Within each set,
listen for Tumba, Conga and Quinto in order. Each drum plays the previous
sound first, then the new sound. Each pair of hits uses velocities 85 and
113. Where both strokes changed, the open pair precedes the muted pair.
One gain adjustment applies to the entire clip. Both versions synthesize
every hit.

| Stereo VST3 distance | e7bf25f | a13cb8d |
|---|---:|---:|
| All 18 strokes | 0.20378 | 0.09082 |
| Nine open tones | 0.15268 | 0.07906 |
| Nine muted tones | 0.25488 | 0.10258 |
| Worst stroke | 0.31178 | 0.11360 |

All 54 stroke and velocity combinations scored below 0.13. The largest
distance was 0.12821 for the Set 3 muted Conga at velocity 85. All three
takes at each benchmark velocity informed calibration. These results
measure fit to that collection. No independent set has been scored for
this revision. At velocity 85, the four unchanged open tones and the
36 other factory strokes matched the previous VST3 sample for sample.

## Muted tones at e7bf25f

[Compare the VST3 results](../benchmark/index.html) · [Listen to the A/B](../Demos/Muted-AB.wav)

In the clip, Set 1 starts at 0.00 s, Set 2 at 6.72 s and Set 3 at
13.44 s. Each set plays the old build first and the revision 3.20 s
later. Listen for Tumba, Conga, then Quinto, each at velocities 43, 85
and 113. Both builds use the same gain. All audio comes from Cuero.

The stereo VST3 benchmark used 162 reference hits at 48 kHz. Lower
distance means a closer match. The nine mute cases improved and the
nine open cases stayed unchanged. Other articulations have no reference
score here. At velocity 85, all 45 non-muted factory strokes across the three
sets matched the earlier build sample for sample.

| Measurement | Before | After |
|---|---:|---:|
| Overall distance | 0.29586 | 0.20378 |
| Muted distance | 0.43904 | 0.25488 |
| Open distance | 0.15268 | 0.15268 |
| Mean absolute error in time to 90% energy, mutes | 13.9 ms | 4.1 ms |
| Muted distance using only third reference takes | 0.45076 | 0.25658 |

The first two takes informed the fit. The third-take check uses the same
recording session, and the full benchmark informed revision choices.
The Set 2 Conga still loses some body on hard mutes. The Quinto can
sound brighter than the target on light hits.

The repeated-hit test keeps the factory position variation and disables
level variation. With six hits at velocity 85 per drum and set, the
largest level spread fell from 13.75 to 2.42 dB. The factory level
variation remains available and adds further variation in normal use.

## Earlier validation against separate takes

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
