#!/usr/bin/env python3
"""Build the Bambu Lab X2D print plates of the gearbox test rig from the per-part STLs in ../stl/.

Pure standard library. Run from anywhere:  python3 make_plates.py

Parts keep the orientation they have in ../stl/ unless listed in FLIP,
which turns a part upside down (180 degrees about X: a proper rotation, so
it never mirrors and each hand is preserved). See ../README.md "Printing". Parts
sit 10 mm apart, rows are stacked in Y, and the plate is centred on the
256 x 256 mm bed.
"""
import math
import struct
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC = HERE.parent / "stl"
GAP = 10.0                  # mm between parts
BED = (256.0, 256.0)        # X2D plate
SAFE = (235.0, 250.0)       # inside the dual-nozzle area (235.5 mm wide)

PLATES = {
    "x2d-brackets.stl": [["rig-bracket-1-gearbox", "rig-bracket-2-bearing-as5600"]],
    "x2d-tube-and-guide.stl": [["rig-handle-v-guide", "rig-spool-tube"],
                               ["rig-cord-slot-insert", "rig-bushing-bore-20.10"]],
    "x2d-ds18b20-clips.stl": [["rig-ds18b20-clip-probe", "rig-ds18b20-clip-to92"]],
    "x2d-drilling-template.stl": [["rig-drilling-template"]],
}

# Parts printed upside down relative to ../stl/. The rig STLs are already
# in their print orientation.
FLIP = set()


def load(path):
    data = path.read_bytes()
    (count,) = struct.unpack("<I", data[80:84])
    tris = []
    for i in range(count):
        v = struct.unpack("<12f", data[84 + i * 50:84 + i * 50 + 48])
        tris.append((v[3:6], v[6:9], v[9:12]))
    return tris


def normal(a, b, c):
    u = [b[i] - a[i] for i in range(3)]
    w = [c[i] - a[i] for i in range(3)]
    n = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2],
         u[0] * w[1] - u[1] * w[0]]
    length = math.sqrt(sum(x * x for x in n)) or 1.0
    return [x / length for x in n]


def save(path, tris):
    out = bytearray(f"DFR-RollerBlinds rig plate {path.name}".encode()
                    .ljust(80, b" ")[:80])
    out += struct.pack("<I", len(tris))
    for a, b, c in tris:
        out += struct.pack("<12fH", *normal(a, b, c), *a, *b, *c, 0)
    path.write_bytes(out)


def bbox(tris):
    pts = [p for t in tris for p in t]
    return ([min(p[i] for p in pts) for i in range(3)],
            [max(p[i] for p in pts) for i in range(3)])


def shift(tris, dx, dy, dz):
    return [tuple((p[0] + dx, p[1] + dy, p[2] + dz) for p in t) for t in tris]


def build(name, rows):
    plate, y = [], 0.0
    for row in rows:
        x, row_depth = 0.0, 0.0
        for part in row:
            tris = load(SRC / f"{part}.stl")
            if part in FLIP:
                tris = [tuple((p[0], -p[1], -p[2]) for p in t) for t in tris]
            lo, hi = bbox(tris)
            plate += shift(tris, x - lo[0], y - lo[1], -lo[2])
            x += hi[0] - lo[0] + GAP
            row_depth = max(row_depth, hi[1] - lo[1])
        y += row_depth + GAP
    lo, hi = bbox(plate)
    w, d, h = (hi[i] - lo[i] for i in range(3))
    if w > SAFE[0] or d > SAFE[1]:
        raise SystemExit(f"{name}: {w:.1f} x {d:.1f} mm exceeds {SAFE}")
    plate = shift(plate, BED[0] / 2 - (lo[0] + w / 2),
                  BED[1] / 2 - (lo[1] + d / 2), 0.0)
    save(HERE / name, plate)
    print(f"{name}: {len(plate)} tris, {w:.1f} x {d:.1f} mm, {h:.1f} mm tall")


if __name__ == "__main__":
    for plate_name, plate_rows in PLATES.items():
        build(plate_name, plate_rows)
