"""Check signal timing, actuator bounds and reported recovery metrics."""
import csv
import math
from itertools import product


def read(name):
    with open("build/" + name + ".csv", newline="") as stream:
        return [{k: v if k == "mode" else float(v) for k, v in row.items()}
                for row in csv.DictReader(stream)]


sweep = read("sweep")
traces = read("trace")
assert len(sweep) == 54 and len(traces) == 9002
index = {(r["mode"], r["R_ohm"], r["J_kg_m2"], r["load_Nm"]): r for r in sweep}
for args in product([0.96, 1.2, 1.44], [0.00032, 0.0004, 0.00048], [0.08, 0.1, 0.12]):
    pi, aw = (index[(mode, *args)] for mode in ("PI", "AW"))
    assert 0 < aw["recovery_ms"] < pi["recovery_ms"] <= 2650
    assert 0 < aw["iae_rad"] < pi["iae_rad"]
    assert aw["peak_A"] > pi["peak_A"] > 0

for mode in ("PI", "AW"):
    rows = [r for r in traces if r["mode"] == mode]
    assert len(rows) == 4501
    for k, r in enumerate(rows):
        assert r["ms"] == k
        assert r["ref_rad_s"] == (0 if k < 100 else 120 if k < 1000 else 240 if k < 1800 else 100)
        assert r["load_Nm"] == (0 if k < 600 else 0.1)
        assert abs(r["voltage_V"]) <= 12
        assert all(math.isfinite(v) for key, v in r.items() if key != "mode")
    assert abs(rows[1800]["speed_rad_s"] - 156.25) < 0.5
    assert abs(rows[-1]["speed_rad_s"] - 100) < 0.01
    assert abs(rows[-1]["current_A"] - 2) < 0.01
    post = rows[1800:-1]
    result = index[mode, 1.2, 0.0004, 0.1]
    errors = [abs(r["speed_rad_s"] - 100) for r in post]
    assert result["recovery_ms"] == 1 + max(k for k, e in enumerate(errors) if e > 2)
    assert abs(result["iae_rad"] - sum(errors)*0.001) < 1e-6
    assert abs(result["peak_A"] - max(abs(r["current_A"]) for r in post)) < 1e-5
    assert result["clipped_ms"] == sum(abs(r["voltage_V"]) == 12 for r in post)
    print(mode, result)
print("PASS: 27 paired cases and 9,002 nominal samples")
