#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Optional end-to-end test. Run with a path to the stereo Cuero.vst3."""
import sys
import mido
import numpy as np
from pedalboard import VST3Plugin

plugin = VST3Plugin(sys.argv[1])
def run(events, duration=.8):
    audio = plugin(events, duration, 48000, num_channels=2, buffer_size=256)
    assert np.isfinite(audio).all() and np.max(abs(audio)) < 1.0001
    return audio[0]

def hit(note=48, velocity=100):
    return mido.Message('note_on', note=note, velocity=velocity)

# The eighteen source keys each play a responsive stroke.
mapped = [run([hit(note, 127)]) for start in (48,60,72) for note in range(start,start+6)]
assert all(np.max(abs(take)) > .001 for take in mapped)
for i,take in enumerate(mapped):
    assert all(not np.array_equal(take, other) for other in mapped[:i])
for note in (0, 16, 22, 24, 27, 30, 36, 39, 47, 54, 66, 78, 120, 127):
    assert np.max(abs(run([hit(note)]))) == 0
assert np.mean(run([hit(48, 25)]) ** 2) < np.mean(run([hit(48, 115)]) ** 2)
print('VST3 ensemble range, independent strokes and dynamics passed')
