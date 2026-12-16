# Gearbox test rig frame

This is the printed frame of the gearbox test rig (issue #30). The frame
holds one gearbox unit, the spool tube, the AS5600 and the limit switch on
a board of 200 × 900 × 20 mm. For the use of the rig, refer to
[RIG_GUIDE.md](../../RIG_GUIDE.md).

The source of truth is the Fusion design **Gearbox test rig** in the
Fusion project `BlindsController2`. The STEP, the `.f3d` files and the
renders were exported on 2026-12-13 from version 9 of that design. The
STLs were exported on 2026-12-05 to 2026-12-07. Their volumes agree with
the bodies of version 9. On 2026-12-16, the spool tube got a recess for
the screw head and the washer of the wrap-spring brake. Its STL and its
`.f3d` come from version 10 of the design.

![The rig, with no board](renders/rig-top.png)
![The rig, from below](renders/rig-bottom.png)
![The rig on the board](renders/rig-on-board-top.png)

## Files

| Path | What it is |
|---|---|
| `gearbox-test-rig.step` | The full design: the printed parts, the reference parts (the board, a NEMA 17 motor envelope with a 60 mm body, the KW11-2 and the container handle) and the gearbox assembly. The parts are in their assembled positions. |
| `stl/*.stl` | One binary STL for each printed part, in millimetres. Each STL is already in its print orientation. |
| `fusion/<part>.f3d` | The Fusion design of each printed part, with its timeline. |
| `fusion/gearbox-test-rig.f3d` | The full design. The gearbox assembly in it is a **cross-reference** to the Fusion cloud project. Thus the archive is not complete by itself. The gearbox files are in [`../gearbox/`](../gearbox/README.md). |
| `print/x2d-*.stl` | Print plates for the Bambu Lab X2D (refer to [Printing](#printing-bambu-lab-x2d)). |
| `renders/` | Viewport captures. The drilling template is hidden. |

In `fusion/rig-spool-tube.f3d` and `fusion/rig-drilling-template.f3d`,
one timeline item shows a warning (`Spline section` and
`Orientation text cut`). These sketches refer to geometry outside the
part. The body in each file is correct: its volume agrees with the
design.

## Parts

### Printed

| Part | STL | Size (mm) | Notes |
|---|---|---|---|
| Bracket 1 | `rig-bracket-1-gearbox.stl` | 122 × 85 × 70 | Holds the gearbox housing with 4 M4 bolts. It has fins for the full height. It carries a gearbox unit with a NEMA 17 motor of up to 60 mm (approximately 600 g). |
| Bracket 2 | `rig-bracket-2-bearing-as5600.stl` | 72 × 52 × 57.5 | Holds the bushing for the journal of the spool tube, and the HW-993 (AS5600) in a pocket of 23.54 × 23.54 mm on the back. |
| Spool tube | `rig-spool-tube.stl` | 44 × 44 × 85.2 | Fits on the shaft attachment of the gearbox. Winding diameter 32 mm between flanges of Ø44. A pocket in the nose holds the Ø5.9 × 2.5 mm diametric magnet. A recess of Ø20 × 5 mm in the floor of the hub socket holds the M5 screw head and the fender washer of the wrap-spring brake. The Ø3 cord hole is 3.5 mm farther from the hub, so that it does not open into the recess. |
| Bushing, bore 20.10 | `rig-bushing-bore-20.10.stl` | Ø32 × 7 | Goes in bracket 2 in place of the 61804-2RS1 bearing, which had too much play. This is the bushing in use. |
| Bushing, bore 20.25 | `rig-bushing-bore-20.25.stl` | Ø32 × 7 | A looser bushing. It is not in the Fusion design and not on a plate. |
| Cord slot insert | `rig-cord-slot-insert.stl` | 81 × 90 × 11 | Goes in a Ø68 hole in the board. A flange with 3 countersunk screws and an 8 mm sleeve. The cord goes through its slot. |
| Handle V-guide and limit switch | `rig-handle-v-guide.stl` | 134 × 100 × 65 | Goes under the board with 4 screws from below. It guides the handle of the container to the KW11-2 at the top of the lift. |
| DS18B20 clip, probe 6 mm | `rig-ds18b20-clip-probe.stl` | 30 × 14 × 9 | Holds a probe DS18B20 on the top face of the motor, with a cable tie. |
| DS18B20 clip, TO-92 | `rig-ds18b20-clip-to92.stl` | 22 × 14 × 8 | The same for a TO-92 DS18B20. It is hidden in the Fusion design. |
| Drilling template | `rig-drilling-template.stl` | 230 × 200 × 1 | Put it on the end of the board. It marks the 8 foot screws, the 3 insert screws, the 4 V-guide screws and the Ø68 hole. The text "THIS SIDE UP   BOARD END >" gives the orientation, because the holes of bracket 1 are not symmetrical. |

The bought parts (bolts, screws, the magnet and the AS5600 module) are
in the parts list of [RIG_GUIDE.md](../../RIG_GUIDE.md#parts-list).

## Printing (Bambu Lab X2D)

The `print/` folder has four plate files. Each file is one STL with its
parts already oriented, with 10 mm between the parts. Each plate is at
the centre of the 256 × 256 mm plate of the X2D, and fits in
235 × 250 mm.

| File | Parts | Footprint × height (mm) |
|---|---|---|
| `x2d-brackets.stl` | Bracket 1, bracket 2 | 204.0 × 85.0 × 70.0 |
| `x2d-tube-and-guide.stl` | V-guide, spool tube, cord slot insert, bushing 20.10 | 188.0 × 200.0 × 85.2 |
| `x2d-ds18b20-clips.stl` | The two DS18B20 clips | 62.0 × 14.0 × 9.0 |
| `x2d-drilling-template.stl` | Drilling template | 230.0 × 200.0 × 1.0 |

Bambu Studio imports each file as one object. To use different settings
for each part, use **Split → To objects**.

- **Spool tube**: print it with the hub down. It needs support under the
  flanges.
- **DS18B20 clips**: print them in PETG or ASA. The motor case can be
  hotter than the softening temperature of PLA.

`print/make_plates.py` makes the plates from the STLs of the parts. It
only moves the parts. When the STLs change, run it again
(`python3 hardware/rig/print/make_plates.py`).

## Re-exporting

If the Fusion design changes, export again from **Gearbox test rig**:

- The STEP and `fusion/gearbox-test-rig.f3d` come from the root
  component.
- Each `.f3d` of a part comes from
  `exportManager.createFusionArchiveExportOptions(path, occurrence.component)`.
  For the spool tube and the drilling template, `execute()` returns
  `False` because of the warnings above, but it writes the file.
- Export each STL from the single body of its part as binary, with
  custom refinement: surface deviation 0.028 mm and normal deviation 3°.
  Then turn it to its print orientation.
- For the renders, hide the drilling template, and the origin, sketch,
  joint and construction folders of all the components, also in the
  gearbox assembly.

Then change the version number and the date at the top of this file.
