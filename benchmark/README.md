# Cuero · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-28T03:41:24.209178+00:00 · source `eb2f02bb56c1` · plug-in SHA-256 `f9ae9a52503424d5d801ff924c8236823a42c474fb2356c6f1c4b1b840884008`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 18 | 0.2959 | 0.0796 | -0.2162 | 0.0926 | 0.0809 | 0.60 |

[Interactive report](index.html) · [Listen to the two builds](../Demos/Contact-AB.wav) · [Previous measurements](previous-acoustics.json)

## Contact and resonance

The first distance table compares with the original baseline. The table below compares the immediately preceding sound (`7ac323b9`) with `eb2f02bb`. Lower errors are better. The extra velocities use three takes each from the same sampler presets. We reserved them for checking this revision. Earlier fits may have used the same samples. A separate recording session would provide a stronger test.

| Mean error | Main takes (43, 85, 113) | Extra takes (57, 99) |
|---|---:|---:|
| Time and frequency | 0.24762 → 0.24606 | 0.27893 → 0.27666 |
| First 20 ms | 0.32778 → 0.32227 | 0.36007 → 0.35789 |
| Compressed auditory bands | 0.28892 → 0.27654 | 0.29345 → 0.28017 |
| Peak frequencies (Hz) | 22.35140 → 22.30719 | 24.30551 → 24.27110 |
| Band decay (dB) | 9.47237 → 9.22262 | 9.45215 → 9.19745 |
| Variation between hits | 0.13816 → 0.13445 | 0.16076 → 0.15837 |

All 18 strokes and 54 main velocity measurements passed the 0.13 limit. The largest distance was 0.12276 for conga-set-1 Quinto mute at velocity 113. The main collection contains 162 recordings. The 108 additional recordings contribute only to the extra checks. Stereo readings are descriptive because the original mic positions are unknown.

For the listening comparison, each pair plays the previous build followed by the revised build at velocity 85, with matched RMS levels. Within each set you hear open then muted Tumba, Conga and Quinto. Sets 1, 2 and 3 start at 0, 9 and 18 seconds. Listen for the fingertip release and how long the muted body remains audible. See the [earlier conga calibration](../docs/Improvements.md).

The new factory patch uses 2% level variation and starts Tumba, Conga and Quinto at −5.7, −5.5 and −1.1 dB. Saved settings still take precedence. Hand pressure now damps contact noise and the pitched body at different rates. The skin contact settings also change how the fingers screen open tones. The original distance improved for every stroke. The variation gap remains larger for muted hits than for open hits.

## Strokes

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| conga-set-3 | 64 | Conga mute | 64 | Set 3 | verified | 0.1056 | -0.3203 | 529 → 432 | 25 → 25 | 0.2039 | 0.1225 |
| conga-set-2 | 76 | Quinto mute | 76 | Set 2 | verified | 0.1034 | -0.3958 | 523 → 498 | 15 → 15 | 0.2265 | 0.1708 |
| conga-set-1 | 76 | Quinto mute | 76 | Set 1 | verified | 0.0967 | -0.3365 | 466 → 453 | 10 → 10 | 0.3114 | 0.1391 |
| conga-set-3 | 76 | Quinto mute | 76 | Set 3 | verified | 0.0959 | -0.3868 | 407 → 380 | 25 → 20 | 0.2992 | 0.1459 |
| conga-set-2 | 64 | Conga mute | 64 | Set 2 | verified | 0.0957 | -0.3859 | 432 → 411 | 30 → 30 | 0.3059 | 0.1577 |
| conga-set-2 | 52 | Tumba mute | 52 | Set 2 | verified | 0.0866 | -0.3467 | 312 → 293 | 15 → 15 | 0.2418 | 0.1012 |
| conga-set-1 | 64 | Conga mute | 64 | Set 1 | verified | 0.0856 | -0.3144 | 405 → 369 | 20 → 20 | 0.2172 | 0.1550 |
| conga-set-3 | 52 | Tumba mute | 52 | Set 3 | verified | 0.0831 | -0.2493 | 261 → 259 | 45 → 40 | 0.1125 | 0.1930 |
| conga-set-1 | 52 | Tumba mute | 52 | Set 1 | verified | 0.0814 | -0.3816 | 223 → 218 | 25 → 25 | 0.1486 | 0.1248 |
| conga-set-1 | 48 | Tumba open | 48 | Set 1 | verified | 0.0808 | -0.0119 | 230 → 233 | 125 → 130 | 0.0883 | 0.0678 |
| conga-set-1 | 60 | Conga open | 60 | Set 1 | verified | 0.0782 | -0.1663 | 308 → 306 | 70 → 80 | 0.1526 | 0.1441 |
| conga-set-1 | 72 | Quinto open | 72 | Set 1 | verified | 0.0769 | -0.0179 | 368 → 366 | 80 → 85 | 0.0499 | 0.0459 |
| conga-set-2 | 72 | Quinto open | 72 | Set 2 | verified | 0.0688 | -0.0173 | 405 → 408 | 70 → 75 | 0.0867 | 0.0570 |
| conga-set-3 | 60 | Conga open | 60 | Set 3 | verified | 0.0667 | -0.1732 | 318 → 309 | 65 → 80 | 0.1166 | 0.0787 |
| conga-set-3 | 72 | Quinto open | 72 | Set 3 | verified | 0.0660 | -0.0180 | 379 → 371 | 85 → 85 | 0.0814 | 0.0465 |
| conga-set-2 | 60 | Conga open | 60 | Set 2 | verified | 0.0595 | -0.1230 | 337 → 334 | 90 → 95 | 0.1143 | 0.0539 |
| conga-set-2 | 48 | Tumba open | 48 | Set 2 | verified | 0.0541 | -0.1390 | 266 → 266 | 75 → 75 | 0.1061 | 0.0682 |
| conga-set-3 | 48 | Tumba open | 48 | Set 3 | verified | 0.0485 | -0.1080 | 250 → 250 | 130 → 120 | 0.0579 | 0.0888 |

## Reproduce

Run `Pulso/tools/benchmark/run Cuero` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json) · [Extra checksums](check.json)

After measuring, run `uv run scripts/check-benchmark.py` from Cuero to
check the latest saved HTML report. The check also works offline using
the committed report. It fails on missing coverage or any stroke or
velocity distance above 0.13.
