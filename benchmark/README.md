# Cuero · reference comparison

[Explore the nine-axis radar](index.html) · [Reference mapping](cases.json)

Each axis measures a separate gap. The center means a match. The distance below summarizes spectrum, envelope and velocity response only. Stereo measurements are descriptive.

Measured 2026-12-28T18:41:58.439397+00:00 · source `c38af532982f` · plug-in SHA-256 `f9ae9a52503424d5d801ff924c8236823a42c474fb2356c6f1c4b1b840884008`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 18 | 0.0796 | 0.0796 | +0.0000 | 0.0926 | 0.0809 | 0.60 |

## Strokes

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| conga-set-3 | 64 | Conga mute | 64 | Set 3 | verified | 0.1056 | +0.0000 | 529 → 432 | 25 → 25 | 0.2039 | 0.1225 |
| conga-set-2 | 76 | Quinto mute | 76 | Set 2 | verified | 0.1034 | +0.0000 | 523 → 498 | 15 → 15 | 0.2265 | 0.1708 |
| conga-set-1 | 76 | Quinto mute | 76 | Set 1 | verified | 0.0967 | +0.0000 | 466 → 453 | 10 → 10 | 0.3114 | 0.1391 |
| conga-set-3 | 76 | Quinto mute | 76 | Set 3 | verified | 0.0959 | +0.0000 | 407 → 380 | 25 → 20 | 0.2992 | 0.1459 |
| conga-set-2 | 64 | Conga mute | 64 | Set 2 | verified | 0.0957 | +0.0000 | 432 → 411 | 30 → 30 | 0.3059 | 0.1577 |
| conga-set-2 | 52 | Tumba mute | 52 | Set 2 | verified | 0.0866 | +0.0000 | 312 → 293 | 15 → 15 | 0.2418 | 0.1012 |
| conga-set-1 | 64 | Conga mute | 64 | Set 1 | verified | 0.0856 | +0.0000 | 405 → 369 | 20 → 20 | 0.2172 | 0.1550 |
| conga-set-3 | 52 | Tumba mute | 52 | Set 3 | verified | 0.0831 | +0.0000 | 261 → 259 | 45 → 40 | 0.1125 | 0.1930 |
| conga-set-1 | 52 | Tumba mute | 52 | Set 1 | verified | 0.0814 | +0.0000 | 223 → 218 | 25 → 25 | 0.1486 | 0.1248 |
| conga-set-1 | 48 | Tumba open | 48 | Set 1 | verified | 0.0808 | +0.0000 | 230 → 233 | 125 → 130 | 0.0883 | 0.0678 |
| conga-set-1 | 60 | Conga open | 60 | Set 1 | verified | 0.0782 | +0.0000 | 308 → 306 | 70 → 80 | 0.1526 | 0.1441 |
| conga-set-1 | 72 | Quinto open | 72 | Set 1 | verified | 0.0769 | +0.0000 | 368 → 366 | 80 → 85 | 0.0499 | 0.0459 |
| conga-set-2 | 72 | Quinto open | 72 | Set 2 | verified | 0.0688 | +0.0000 | 405 → 408 | 70 → 75 | 0.0867 | 0.0570 |
| conga-set-3 | 60 | Conga open | 60 | Set 3 | verified | 0.0667 | +0.0000 | 318 → 309 | 65 → 80 | 0.1166 | 0.0787 |
| conga-set-3 | 72 | Quinto open | 72 | Set 3 | verified | 0.0660 | +0.0000 | 379 → 371 | 85 → 85 | 0.0814 | 0.0465 |
| conga-set-2 | 60 | Conga open | 60 | Set 2 | verified | 0.0595 | +0.0000 | 337 → 334 | 90 → 95 | 0.1143 | 0.0539 |
| conga-set-2 | 48 | Tumba open | 48 | Set 2 | verified | 0.0541 | +0.0000 | 266 → 266 | 75 → 75 | 0.1061 | 0.0682 |
| conga-set-3 | 48 | Tumba open | 48 | Set 3 | verified | 0.0485 | +0.0000 | 250 → 250 | 130 → 120 | 0.0579 | 0.0888 |

## Reproduce

Run `Pulso/tools/benchmark/run Cuero` from the workspace parent with uv and a C++20 compiler available. [Benchmark guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/benchmark.md) · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json) · [Extra checksums](check.json)

Check the main stroke and velocity limits with `uv run ../Pulso/tools/benchmark/limit.py Cuero --limit 0.13` from this instrument folder. The additional velocities 57 and 99 use the same sampler collection.
