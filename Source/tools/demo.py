#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Synthesize the examples with the same engine as the plug-in.

Run scripts/test.sh first. No recordings or third-party libraries required.
"""
import argparse
from array import array
from pathlib import Path
import math
import struct
import subprocess
import wave

src = Path(__file__).resolve().parents[1]
out = src.parent / 'Demos'
out.mkdir(exist_ok=True)
rate = 48000
tempo = 600000  # 100 BPM
ticks = 480


def render(events, seconds, drum_set=1):
    program = [src / 'build/render', str(round(seconds*rate)), '--set', str(drum_set)]
    data = ''.join(f'{round(sec*rate)} {status} {note} {v}\n'
                   for sec, status, note, v in sorted(events))
    return array('f', subprocess.check_output(program, input=data.encode()))


def audio(name, samples):
    peak = max(map(abs, samples))
    assert math.isfinite(peak) and 0 < peak < 1
    print(name, 'seconds', len(samples)/rate/2, 'peak before normalization', round(peak, 4))
    with wave.open(str(out / (name+'.wav')), 'wb') as f:
        f.setparams((2, 2, rate, 0, 'NONE', ''))
        f.writeframes(array('h', (round(x*(28400/peak)) for x in samples)).tobytes())


def vlq(n):
    data = [n & 127]
    while n > 127:
        n >>= 7
        data.insert(0, (n & 127) | 128)
    return bytes(data)


def midi(name, notes, bars):
    track = bytearray(b'\x00\xff\x51\x03') + tempo.to_bytes(3, 'big')
    track += b'\x00\xff\x58\x04\x04\x02\x18\x08'
    prev = 0
    offs = [(t+42, status-16, key, 0) for t, status, key, _ in notes]
    for t, status, key, velocity in sorted(notes+offs):
        track += vlq(t-prev) + bytes([status, key, velocity])
        prev = t
    track += vlq(bars*4*ticks-prev) + b'\xff\x2f\x00'
    head = struct.pack('>4sIHHH4sI', b'MThd', 6, 0, 1, ticks, b'MTrk', len(track))
    (out / (name+'.mid')).write_bytes(head + track)


def play():
    # A short study with a two-bar hand pattern, low answers and a high call.
    notes = []
    # Keep the marcha on Conga, with Tumba answers and Quinto fills.
    study_keys = (48, 51, 53, 49, 50, 52, 49, 53, 51, 52, 52, 49, 52)
    def add(bar, pos, key, vel, feel=0, drum=2):
        t = (16*bar+pos)*120 + feel
        note = study_keys[key]+12*drum
        notes.append((t,144,note,vel))
    for b in range(8):
        for j, (key, v) in enumerate(zip([1,2,3,2,1,2,0,0],[76,67,105,60,72,63,111,98])):
            if b == 7 and j >= 4:
                break
            low = (b in (1,3,5) and j in (3,4)) or (b == 4 and j >= 6)
            add(b,j*2,0 if low else key,(112 if j==3 else 100) if low else v+(b%3)*3,
                [0,4,1,5,-2,5,-1,3][j], drum=0 if low else 1)
    for b, pos, key, vel in [(2,3,7,62),(2,7,6,96),(2,10,5,85),(3,1,2,63),
                             (3,12,0,87),(4,3,8,76),(4,5,2,69),(4,8,6,102),
                             (5,10,12,90),(5,13,0,109),(5,15,0,92),(6,1,7,61),
                             (6,5,11,94),(6,9,3,95),(6,11,2,74),(7,3,6,102),
                             (7,7,12,88),(7,9,0,106),(7,11,6,105),(7,12,0,110)]:
        add(b,pos,key,vel,2)
    add(7,8,5,89)
    add(7,10,0,106,drum=1)
    add(7,12,0,119,drum=0)
    midi('Cuero', notes, 8)
    audio('Cuero', render([(t*tempo/1e6/ticks,s,n,v) for t,s,n,v in notes], 19.2))
    strokes = array('f')
    for start in (48, 60, 72):
        for n in range(start, start+6):
            strokes.extend(render([(0,144,n,108)],1))
    audio('Strokes',strokes)


def compare_sets():
    # One bar of isolated open tones, two bars of marcha, then a short rest.
    # Render the same MIDI each time and apply one common gain to the file.
    notes = [(d*ticks, 144, 48+12*d, 110) for d in range(3)]
    rhythm = [(63,74), (65,67), (61,110), (65,60), (63,80), (64,75), (60,116), (60,103),
              (63,77), (65,66), (61,111), (48,110), (48,97), (65,70), (60,114), (60,103)]
    for i, (note, velocity) in enumerate(rhythm):
        notes.append((4*ticks+i*ticks//2, 144, note, velocity))
    for i, (note, velocity) in enumerate([(77,68), (73,99), (76,90), (72,115)]):
        notes.append((8*ticks+(3+4*i)*ticks//4, 144, note, velocity))
    midi('Set-phrase', notes, 3)
    events = [(t*tempo/1e6/ticks, s, n, v) for t, s, n, v in notes]
    samples = array('f')
    for drum_set in (1, 2, 3):
        samples.extend(render(events, 8, drum_set))
    audio('Cuero-Sets-1-2-3', samples)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compare-sets', type=Path, metavar='DIR',
                        help='write a three-set WAV and one MIDI phrase to DIR')
    args = parser.parse_args()
    if args.compare_sets:
        out = args.compare_sets
        out.mkdir(exist_ok=True, parents=True)
        compare_sets()
    else:
        play()
