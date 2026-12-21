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

def hit(note=36, velocity=100):
    return mido.Message('note_on', note=note, velocity=velocity)

# Exercise retained drum profiles and the explicit Studio recipes. Historical
# fitted peak rankings describe the old excitation and are not v2 assertions.
for index in range(27):
    plugin._get_parameter("Drum 1 Profile").raw_value = index/26
    assert np.max(abs(run([hit()]))) > .001

plugin._get_parameter("Drum 1 Profile").raw_value = 0
hits = []
for offset in range(12):
    x = run([hit(36 + offset)])
    if offset in (9, 10):  # Pressure-only events cannot excite a silent head.
        assert np.max(abs(x)) < .00001
    else:
        assert np.max(abs(x)) > .001
        hits.append(x)
assert len(hits) == 10
assert np.mean(run([hit(36, 25)]) ** 2) < np.mean(run([hit(36, 115)]) ** 2)
phrase = run([hit(30)], 6)
assert np.max(abs(phrase[180000:201600])) > .002
print('VST3 host profiles, explicit recipes, pressure-only silence and dynamics passed')
