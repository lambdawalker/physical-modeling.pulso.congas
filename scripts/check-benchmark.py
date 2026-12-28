#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Check every open and muted stroke in Cuero's saved benchmark report."""
import json
from pathlib import Path

LIMIT = 0.13
folder = Path(__file__).resolve().parents[1] / "benchmark"
baseline = json.loads((folder / "baseline.json").read_text())
page = (folder / "index.html").read_text()
marker = '<script id="measurements" type="application/json">'
run = json.loads(page.split(marker, 1)[1].split("</script>", 1)[0])["current"]

if run["plugin"] != "Cuero" or run["protocol"] != baseline["protocol"]:
    raise SystemExit("Wrong instrument or benchmark protocol")
expected = [(c["preset"], c["note"]) for c in baseline["cases"] if c["verified"]]
cases = [c for c in run["cases"] if c["verified"]]
if len(expected) != 18 or [(c["preset"], c["note"]) for c in cases] != expected:
    raise SystemExit("Expected the 18 verified strokes in baseline order")

failures = []
distances = []
for case in cases:
    name = f"{case['preset']} {case['reference']}"
    if [v["velocity"] for v in case["values"]] != [43, 85, 113]:
        raise SystemExit(f"{name} has incomplete velocity coverage")
    for row in [case, *case["values"]]:
        value = row["distance"]
        if "velocity" in row:
            distances.append(value)
        if not 0 <= value <= LIMIT:
            failures.append(f"{name} {row.get('velocity', 'mean')} scored {value:.5f}")

print(f"{run['revision'][:12]} · {len(cases)} strokes · {len(distances)} velocities across strokes")
print(f"Worst stroke {max(c['distance'] for c in cases):.5f} · worst velocity {max(distances):.5f}")
if failures:
    raise SystemExit("\n".join(failures))
