"""Independent zero-order-hold reference. No numerical packages required."""
import csv
from math import fsum


def product(a, b):
    return [[fsum(x*y for x, y in zip(row, col)) for col in zip(*b)]
            for row in a]


def transition():
    # Augment [current, speed] with constant inputs [voltage, torque].
    # Compute exp(M dt) via a scaled Taylor series and four squarings.
    m = [[-300, -15, 250, 0], [150, -0.5, 0, -2500],
         [0, 0, 0, 0], [0, 0, 0, 0]]
    total = term = [[float(i == j) for j in range(4)] for i in range(4)]
    for n in range(1, 21):
        term = [[v / (16000*n) for v in row] for row in product(term, m)]
        total = [[x+y for x, y in zip(a, b)] for a, b in zip(total, term)]
    for _ in range(4):
        total = product(total, total)
    return total[:2]


phi = transition()
fields = ["current_A", "speed_rad_s", "voltage_V", "integral_V"]
with open("build/trace.csv", newline="") as stream:
    data = list(csv.DictReader(stream))
for mode, kaw in [("PI", 0), ("AW", 50)]:
    current = speed = integral = 0.0
    worst = [0.0]*4
    for row in (r for r in data if r["mode"] == mode):
        error = float(row["ref_rad_s"]) - speed
        request = integral + 0.42*error
        voltage = min(12, max(-12, request))
        state = [current, speed, voltage, integral]
        worst = [max(prev, abs(float(row[key])-value))
                 for prev, key, value in zip(worst, fields, state)]
        integral += 0.0064*error + kaw*0.001*(voltage-request)
        aug = [current, speed, voltage, float(row["load_Nm"])]
        current, speed = [fsum(a*b for a, b in zip(line, aug)) for line in phi]
    print(mode, "maximum absolute differences", dict(zip(fields, worst)))
    assert max(worst) < 1e-5
