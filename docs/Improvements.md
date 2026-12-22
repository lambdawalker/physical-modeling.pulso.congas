# Cuero Set 1 improvements

[Model and measurements](Model.md) · [Execution profiles and migration](Execution.md) · [Playing guide](../README.md)

## Reference and synthesis

- The default kit follows the dry Kontakt Cuba Set 1 recordings in Tumba, Conga, Quinto order. The fit covers six strokes from C through F and ten MIDI velocities per drum. The third take at each velocity was reserved for comparison. Cuero generates the hits with its physical model.
- For C♯, Cuero uses the rise in palm and finger force to excite short air and head resonances. Palm cup, firmness, and velocity shape the attack. The head partials follow the tuning.
- For D, the palm briefly traps air against the head. A vented pressure response excites a short pop, the head and cavity exchange energy, and hand contact damps the initial vibration. The amount and timing are tuned separately for the three drums.
- The Quinto open tone has a softer initial peak that builds as the fingers lift. Its muted stroke has its own velocity-level correction. The factory Master now starts at 0 dB, and existing sessions recall their saved Master value.
- Ambience starts at zero. This lets the dry model be compared directly and keeps early reflections available as an effect.

At velocity 127, Cuero's open tones are within 0.5 dB of the three references over the first 120 ms, measured as stereo RMS. The D-note fit reduced the excess energy below 90 Hz during the first 16 ms of each hit. Differences in the decay and attack spectrum remain.

| Open stroke | Kontakt RMS | Cuero RMS |
|---|---:|---:|
| Tumba, MIDI 48 | −22.1 dBFS | −22.5 dBFS |
| Conga, MIDI 60 | −25.8 dBFS | −26.0 dBFS |
| Quinto, MIDI 72 | −21.2 dBFS | −21.7 dBFS |

## Playing and editing

- Adding a drum activates its six notes and keyboard shortcuts immediately. The first three ranges start at MIDI 48, 60, and 72, and each additional slot moves up one octave through MIDI 120–125. Hold Shift for the lowercase shortcuts on slots 5–7. The piano lights the MIDI note played even when multiple notes share an execution profile.
- Space auditions the current unsaved execution draft once per press. Space still types a space in a profile or layout name.
- The single die varies the selected drum. The two dice vary tuning, decay, dimensions, skin mass, stiffness, opening, and lug imbalance for each active drum by up to 20% of its current values. The controls obey their limits and leave zero values at zero. Both buttons align with the right edge of the knobs panel.
- The rack's Mute and Solo buttons were removed. The underlying controls keep their parameter IDs and saved values for recall and automation.
