"""Render a compact, dependency-free SVG from nominal 1 kHz samples."""
import csv
from pathlib import Path

with open("build/trace.csv", newline="") as stream:
    rows = list(csv.DictReader(stream))
series = {name: [r for r in rows if r["mode"] == name] for name in ("PI", "AW")}
ink, muted, grid = "#102a43", "#52677b", "#dce4eb"
blue, orange = "#006c82", "#c64f19"
svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1040" height="590" viewBox="0 0 1040 590">',
       '<title>Nominal motor speed and current following a reference reduction</title>',
       '<rect width="1040" height="590" fill="#fafcfe"/>',
       '<g font-family="DejaVu Sans,Arial,sans-serif">']


def label(x, y, text, size=15, color=muted, weight=400, anchor="start"):
    svg.append(f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-size="{size}" '
               f'font-weight="{weight}" fill="{color}">{text}</text>')


def line(x1, y1, x2, y2, color=grid, width=1, dash="none"):
    svg.append(f'<path d="M{x1:.1f} {y1:.1f}L{x2:.1f} {y2:.1f}" '
               f'stroke="{color}" stroke-width="{width}" stroke-dasharray="{dash}"/>')


def reduce_points(points):
    # Drop points within 0.25 vertical pixels of their linear interpolation.
    a, b = points[0], points[-1]
    slope = (b[1]-a[1])/(b[0]-a[0])
    error, i = max((abs(y-a[1]-slope*(x-a[0])), i)
                   for i, (x, y) in enumerate(points))
    if error <= 0.25:
        return [a, b]
    return reduce_points(points[:i+1])[:-1] + reduce_points(points[i:])


def panel(x, w, start, end, lo, hi, ticks, times, key, title, unit):
    def px(t):
        return x + (t-start)*w/(end-start)

    def py(v):
        return 468 - (v-lo)*286/(hi-lo)

    label(x, 135, title, 19, ink, 700)
    label(x, 159, unit, 14)
    for v in ticks:
        line(x, py(v), x+w, py(v))
        label(x-12, py(v)+5, v, 14, anchor="end")
    for t in times:
        label(px(t), 496, f"{t/1000:g}", 14, anchor="middle")
    line(px(1800), 182, px(1800), 468, muted, 1.4, "4 4")
    if key == "speed_rad_s":
        line(px(1800), py(100), x+w, py(100), muted, 1.5, "6 4")
    for mode, color in [("PI", orange), ("AW", blue)]:
        points = [(px(k), py(float(series[mode][k][key]))) for k in range(start, end+1)]
        coords = " ".join(f"{u:.1f},{v:.1f}" for u, v in reduce_points(points))
        svg.append(f'<polyline points="{coords}" stroke="{color}" fill="none" '
                   'stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/>')
    label(x+w/2, 526, "Time (s)", 15, anchor="middle")


label(43, 48, "Recovery after voltage saturation", 28, ink, 700)
label(44, 80, "At 1.8 s the command falls from 240 to 100 rad/s. Load torque stays at 0.10 N·m.", 16)
for x, name, color in [(708, "PI", orange), (792, "PI + anti-windup", blue)]:
    line(x, 41, x+30, 41, color, 4)
    label(x+38, 46, name, 16, color, 700)
panel(82, 508, 1600, 3600, 60, 170, [60,80,100,120,140,160],
      [1600,1800,2200,2600,3000,3400,3600], "speed_rad_s", "Rotor speed", "rad/s")
panel(672, 314, 1790, 1890, -22, 6, [-20,-15,-10,-5,0,5],
      [1800,1820,1840,1860,1880], "current_A", "Armature current", "A  ·  first braking transient")
label(44, 568, "C simulation    /    1 ms samples    /    ±12 V voltage limit    /    No current limit", 14)
svg.append("</g></svg>")
Path("results/recovery.svg").write_text("\n".join(svg)+"\n", encoding="utf-8")
