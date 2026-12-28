# Cuero · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-28T01:41:53.913603+00:00 · source `a13cb8d98362` · plug-in SHA-256 `2db943411abe14eb01d131d4d02affaea3d240926ea16cf3fd4ac57faea6f34a`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 18 | 0.2959 | 0.0908 | -0.2050 | 0.0919 | 0.0814 | 1.97 |

[Open the interactive report](index.html) · [Listen to the synthesized A/B](../Demos/Head-AB.wav)

All 18 verified strokes and all 54 individual velocity scores meet the
0.13 limit. The worst stroke is the Set 2 muted Quinto at 0.11360.
The worst single velocity is the Set 3 muted Conga at 85, scoring 0.12821.

## Strokes

The calibration used the same 162 private takes as this benchmark.
The three sets cover open and muted strokes on Tumba, Conga and Quinto
at velocities 43, 85 and 113. The table lists the largest distances first.
Changes are relative to the original baseline. See the [listening notes](../docs/Improvements.md)
for the comparison with the previous build.

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| conga-set-2 | 76 | Quinto mute | 76 | Set 2 | verified | 0.1136 | -0.3857 | 523 → 480 | 15 → 15 | 0.2265 | 0.1708 |
| conga-set-3 | 64 | Conga mute | 64 | Set 3 | verified | 0.1111 | -0.3148 | 529 → 416 | 25 → 25 | 0.2039 | 0.1225 |
| conga-set-1 | 76 | Quinto mute | 76 | Set 1 | verified | 0.1073 | -0.3259 | 466 → 454 | 10 → 10 | 0.3114 | 0.1391 |
| conga-set-3 | 76 | Quinto mute | 76 | Set 3 | verified | 0.1065 | -0.3761 | 407 → 373 | 25 → 20 | 0.2992 | 0.1459 |
| conga-set-2 | 64 | Conga mute | 64 | Set 2 | verified | 0.1055 | -0.3761 | 432 → 408 | 30 → 30 | 0.3059 | 0.1577 |
| conga-set-2 | 52 | Tumba mute | 52 | Set 2 | verified | 0.0982 | -0.3351 | 312 → 282 | 15 → 15 | 0.2418 | 0.1012 |
| conga-set-1 | 64 | Conga mute | 64 | Set 1 | verified | 0.0975 | -0.3025 | 405 → 365 | 20 → 20 | 0.2172 | 0.1550 |
| conga-set-1 | 72 | Quinto open | 72 | Set 1 | verified | 0.0949 | +0.0000 | 368 → 367 | 80 → 80 | 0.0499 | 0.0459 |
| conga-set-3 | 52 | Tumba mute | 52 | Set 3 | verified | 0.0937 | -0.2387 | 261 → 256 | 45 → 40 | 0.1125 | 0.1930 |
| conga-set-1 | 48 | Tumba open | 48 | Set 1 | verified | 0.0927 | +0.0000 | 230 → 233 | 125 → 130 | 0.0883 | 0.0678 |
| conga-set-1 | 52 | Tumba mute | 52 | Set 1 | verified | 0.0898 | -0.3732 | 223 → 217 | 25 → 25 | 0.1486 | 0.1248 |
| conga-set-1 | 60 | Conga open | 60 | Set 1 | verified | 0.0868 | -0.1577 | 308 → 309 | 70 → 80 | 0.1526 | 0.1441 |
| conga-set-2 | 72 | Quinto open | 72 | Set 2 | verified | 0.0861 | +0.0000 | 405 → 409 | 70 → 75 | 0.0867 | 0.0570 |
| conga-set-3 | 72 | Quinto open | 72 | Set 3 | verified | 0.0840 | +0.0000 | 379 → 373 | 85 → 90 | 0.0814 | 0.0465 |
| conga-set-3 | 60 | Conga open | 60 | Set 3 | verified | 0.0760 | -0.1640 | 318 → 314 | 65 → 80 | 0.1166 | 0.0787 |
| conga-set-2 | 60 | Conga open | 60 | Set 2 | verified | 0.0686 | -0.1139 | 337 → 337 | 90 → 95 | 0.1143 | 0.0539 |
| conga-set-2 | 48 | Tumba open | 48 | Set 2 | verified | 0.0653 | -0.1278 | 266 → 266 | 75 → 75 | 0.1061 | 0.0682 |
| conga-set-3 | 48 | Tumba open | 48 | Set 3 | verified | 0.0572 | -0.0993 | 250 → 249 | 130 → 120 | 0.0579 | 0.0888 |

## Reproduce

Run `python3 Pulso/tools/benchmark/bench.py Cuero` from the workspace parent with NumPy available. [Benchmark guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/benchmark.md) · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)

## Reproduce

Run `Pulso/tools/benchmark/run Cuero` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)

After measuring, run `uv run scripts/check-benchmark.py` from Cuero to
check the latest saved HTML report. The check also works offline using
the committed report. It fails on missing coverage or any stroke or
velocity distance above 0.13.
