# Cuero · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-26T23:56:51.117381+00:00 · source `7a78e5f15874` · plug-in SHA-256 `49daa23787df0c9fd4b9b8ff9d9a16fac3cc86676bbb239d6de06801156b5237`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 18 | 0.2959 | 0.2959 | +0.0000 | 0.3161 | 0.3127 | 3.40 |

## Strokes

162 private takes at velocities 43, 85 and 113. Sorted by distance, largest first. The baseline records the factory stereo mix and the parameters in the mapping. A provisional stroke is a candidate match. Confirm its gesture before adjusting the sound.

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| conga-set-2 | 76 | Quinto mute | 76 | Set 2 | verified | 0.4993 | +0.0000 | 523 → 509 | 15 → 5 | 0.2265 | 0.1708 |
| conga-set-3 | 76 | Quinto mute | 76 | Set 3 | verified | 0.4827 | +0.0000 | 407 → 385 | 25 → 5 | 0.2992 | 0.1459 |
| conga-set-2 | 64 | Conga mute | 64 | Set 2 | verified | 0.4816 | +0.0000 | 432 → 917 | 30 → 10 | 0.3059 | 0.1577 |
| conga-set-1 | 52 | Tumba mute | 52 | Set 1 | verified | 0.4630 | +0.0000 | 223 → 479 | 25 → 5 | 0.1486 | 0.1248 |
| conga-set-2 | 52 | Tumba mute | 52 | Set 2 | verified | 0.4333 | +0.0000 | 312 → 707 | 15 → 5 | 0.2418 | 0.1012 |
| conga-set-1 | 76 | Quinto mute | 76 | Set 1 | verified | 0.4332 | +0.0000 | 466 → 447 | 10 → 5 | 0.3114 | 0.1391 |
| conga-set-3 | 64 | Conga mute | 64 | Set 3 | verified | 0.4259 | +0.0000 | 529 → 1152 | 25 → 5 | 0.2039 | 0.1225 |
| conga-set-1 | 64 | Conga mute | 64 | Set 1 | verified | 0.4000 | +0.0000 | 405 → 888 | 20 → 10 | 0.2172 | 0.1550 |
| conga-set-3 | 52 | Tumba mute | 52 | Set 3 | verified | 0.3324 | +0.0000 | 261 → 338 | 45 → 10 | 0.1125 | 0.1930 |
| conga-set-1 | 60 | Conga open | 60 | Set 1 | verified | 0.2445 | +0.0000 | 308 → 338 | 70 → 80 | 0.1526 | 0.1441 |
| conga-set-3 | 60 | Conga open | 60 | Set 3 | verified | 0.2400 | +0.0000 | 318 → 314 | 65 → 80 | 0.1166 | 0.0787 |
| conga-set-2 | 48 | Tumba open | 48 | Set 2 | verified | 0.1930 | +0.0000 | 266 → 290 | 75 → 80 | 0.1061 | 0.0682 |
| conga-set-2 | 60 | Conga open | 60 | Set 2 | verified | 0.1825 | +0.0000 | 337 → 335 | 90 → 95 | 0.1143 | 0.0539 |
| conga-set-3 | 48 | Tumba open | 48 | Set 3 | verified | 0.1565 | +0.0000 | 250 → 244 | 130 → 135 | 0.0579 | 0.0888 |
| conga-set-1 | 72 | Quinto open | 72 | Set 1 | verified | 0.0949 | +0.0000 | 368 → 367 | 80 → 80 | 0.0499 | 0.0459 |
| conga-set-1 | 48 | Tumba open | 48 | Set 1 | verified | 0.0927 | +0.0000 | 230 → 233 | 125 → 130 | 0.0883 | 0.0678 |
| conga-set-2 | 72 | Quinto open | 72 | Set 2 | verified | 0.0861 | +0.0000 | 405 → 409 | 70 → 75 | 0.0867 | 0.0570 |
| conga-set-3 | 72 | Quinto open | 72 | Set 3 | verified | 0.0840 | +0.0000 | 379 → 373 | 85 → 90 | 0.0814 | 0.0465 |

## Reproduce

Run `Pulso/tools/benchmark/run Cuero` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)
