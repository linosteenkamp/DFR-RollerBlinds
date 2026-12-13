# Research: a one-way load brake in a cap on the gearbox lid

Researched on 2026-12-13. Ticket: GitHub issue #42. This document is a
variant of [2026-12-13-load-brake-fit.md](2026-12-13-load-brake-fit.md).
That note put a one-way load brake (a drawn cup roller clutch, a
printed carrier, two friction faces and a wave spring) on the idler
axis, below the floor, in a motor mount that grows from 8 mm to
15.5 mm. The owner rejected that location. Its Ø25 boss goes out of the
motor mount to x ≈ 23.5, into the zone where the fabric winds onto the
32 mm tube. Each brake below the floor on the idler axis has this
problem.

This variant puts the brake on the idler axis **above the idler**, in a
raised cap on the gear-housing lid. The sources are the Schaeffler
(INA) medias pages, distributor listings, the patents of the earlier
notes, and the exported CAD of this repository. This research read the
geometry from `hardware/gearbox/blinds-gearbox-assembly.step`,
`hardware/rig/gearbox-test-rig.step` and the STL files, with OpenCascade
and trimesh. It did not open Fusion. An item without a primary source
has the mark **(judgement)**.

## Answer

**The lid side is possible, and it does not touch the motor mount, the
motor screws or the fabric roll.** But the lid face is the **mounting
face** of the gearbox. On the rig, the lid sits flat against the 8 mm
leg of bracket 1. Thus the cap needs a hole in the bracket, and free
space behind the bracket. Refer to
[What is beyond the lid](#what-is-beyond-the-lid).

**Recommended design (judgement):**

- A smaller clutch, `HF0612-KF-R` (6 × 10 × 12 mm, 1.76 N·m), on a
  hardened Ø6 mm pin. An Ø8 pin does not fit: the pinion root is Ø9.5,
  so an Ø8 hole leaves a wall of only 0.75 mm.
- The pin is bonded into a blind Ø6 hole in the top of the idler
  (z 4.5 to 13.0, 8.5 mm deep). It goes up through the lid into the
  cap.
- The idler bearing does not change: one 628/7 on the printed Ø7 stub,
  as today. The carrier floats on the pin. Thus the clutch gets no
  radial load, and the lid position has no effect on the pin.
- The cap is a separate printed part, `Brake Cap`. It has a floor in a
  Ø22 hole of the lid, a Ø29 collar and a Ø38 × 1.5 mm flange with
  three M3 screws.
- A threaded plug (M24 × 1.5) closes the cap. Turn the plug from
  outside to set the preload. Remove the plug to turn the carrier over
  and reverse the lock direction. You do not open the gearbox.

**Key numbers:**

| Item | Value |
|---|---|
| Height above the lid face, threaded plug (adjustable from outside) | approximately **20.5 mm** |
| Height above the lid face, fixed cover with shims | approximately **16.5 mm** |
| Cap diameter | **Ø29** collar, **Ø38 × 1.5 mm** flange on the lid face |
| Hole in the mounting bracket | **Ø40** on the idler axis, 36 mm from the tube axis |
| Depth behind an 8 mm bracket leg | approximately 12.5 mm (threaded) or 8.5 mm (fixed) |
| Back-drive torque at the idler, blind / rig 4.58 kg | 0.07 N·m / 0.152 N·m |
| Drag setting at the idler, blind / rig | 0.08 N·m / approximately 0.18 N·m |
| `HF0612` permissible torque (Schaeffler) | 1.76 N·m: a margin of 22 (blind) or 9.8 (rig) |
| Spring force for the drag (μ ≈ 0.3, two faces, mean radius 7.5 mm) | approximately 18 N (blind), 40 N (rig) |
| Changes to the housing, the motor mount, the motor screws | **None**. All four motor screws stay |
| Wall around the Ø6 hole at the pinion root | 1.75 mm |

**Compared with the motor-mount location:**

| Item | Motor mount (earlier note) | Lid cap (this note) |
|---|---|---|
| Fabric roll near the tube end | Bulge to x ≈ 23.5 | **No change** |
| Motor screws | 3 | **4** |
| Housing | New motor mount, pocket, boss, seats | **No change** |
| Idler | Stub removed, Ø8 pin, new 8 mm bearing | Blind Ø6 hole only |
| Clutch | `HF0812` (3.15 N·m) | `HF0612` (1.76 N·m) |
| Preload, lock direction | Remove the motor | **From outside** |
| Heat near the motor face | Yes | No: the brake is 25 mm from the motor face |
| Mounting face | No change | **A hole and space in the bracket** |

## The geometry

### Method and coordinates

The coordinates are the assembly coordinates of the STEP, in mm. The
output axis is at (0, 0). +z points from the motor side to the lid.
The lid STL uses its own coordinates. This research mapped them to the
assembly with (x, y, z) → (−x, y + 80, 13.5 − z). The Ø7 output pin of
the lid then falls on (0, 0), and the lid plate falls at z 13.5–15.1.

### The idler axis below the lid

| Part | z from | z to | Notes |
|---|---|---|---|
| Idler bearing 628/7 (7 × 14 × 5) | −1.04 | 3.96 | On the printed Ø7 stub |
| Idler, Ø7 stub | −1.04 | 3.96 | Solid core Ø7 |
| Idler, recess Ø17 below the wheel | 0.5 | 4.46 | The top of the bearing is in this recess |
| Idler, solid core | 4.46 | 13.0 | Under the wheel and the pinion |
| Idler wheel 36 T | 0.5 | 6.5 | Tip Ø38 |
| Idler pinion 12 T | 7.0 | 13.0 | Root Ø9.5 |
| Gap | 13.0 | 13.5 | 0.5 mm |
| Lid plate | 13.5 | 15.1 | No hole on the idler axis |

### The lid

- The lid is a flat plate, 1.6 mm thick, with the outline of the housing
  (x −35 to 73.9, y −38.35 to 35, 108.9 × 73.4 mm).
- Below the plate, it has a rim 1.6 mm wide and 5 mm deep (z 8.5 to
  13.5). The rim sits approximately 0.1–0.2 mm inside the 2 mm wall of
  the housing. It also has the Ø7 pin for the top 628/7 at (0, 0).
- The outer face (z 15.1) is flat. It has only four Ø5.2 holes:
  (−29.0, 29.0), (67.9, 29.0), (−29.0, −32.4) and (26.1, −32.4). The
  housing has a through hole below each one. Thus four M4 bolts go
  through the lid and the full housing.
- Nearest lid hole to the idler axis: (26.1, −32.4), 33.8 mm away. A
  Ø38 flange on the idler axis has approximately 12 mm of clearance to
  the M4 washer (judgement: Ø9 washer).
- The output pin is inside the housing, 36 mm from the idler axis. The
  cap is above the lid, so the cap cannot touch it.

### Below the lid, near the idler

Between z 6.5 and z 13.5, the housing cavity is open around the idler
axis, outside the pinion (r 7). The driven gear (tip Ø62 on the output
axis) is the only part near the lid on the −x side. Thus a nut or a
screw head below the lid is permitted only where the distance to the
output axis is more than approximately 35 mm. On a circle of r 16.5
around the idler axis, this is true from −106° to +106° (0° is +x).

### What is beyond the lid

**On the rig.** `hardware/rig/gearbox-test-rig.step` places the
gearbox with the lid face on the plane x = 0. Bracket 1 has an 8 mm leg
from x −8 to 0. The lid face lies flat on this leg. The four M4 bolts
go through the leg, the lid and the housing. The motor and the spool
tube are on the other side of the housing. The rig coordinates of the
idler axis are (y 0, z 79). This point is on the solid leg: the leg has
no hole there. Behind the leg, at y 0, the space is open. The fins of
bracket 1 are only at y −41 to −38 and y 35 to 41. The foot is at z 0
to 6. Thus on the rig, a Ø40 hole through the leg is sufficient. The
web from that hole to the nearest M4 hole is approximately 11.5 mm.

**On a blind.** The repository has no design for the blind bracket.
HARDWARE.md, the gearbox README, the design spec and the enclosure
README do not show how the gearbox mounts at the window. The only
mounting in the repository is the rig. The housing has the four
through holes, and the tube and the motor are on the floor side. Thus
the lid face is almost certainly the face that goes against the bracket
or the wall (judgement). Then the blind needs one of these:

- A Ø40 hole in the bracket, with approximately 20.5 mm (threaded) or
  16.5 mm (fixed) of free depth behind the lid face.
- A spacer of the same thickness between the lid and the bracket. This
  moves the gearbox and the tube end by that distance. The tube and the
  fabric must then be approximately 20 mm shorter for the same opening
  (judgement).

**Measure the bracket and the wall at each blind before you select
this location.**

## The clutch

### Why `HF0612`, not `HF0812`

The pin must go up through the pinion. The pinion root is Ø9.5.

| Pin | Wall at the pinion root | Result |
|---|---|---|
| Ø8 (`HF0812`) | 0.75 mm | Not possible: approximately two extrusion lines (judgement) |
| Ø6 (`HF0612`) | 1.75 mm | **Recommended** |
| Ø4 (`HF0406`) | 2.75 mm | The torque margin is too small for the rig |

A larger pinion is not possible, because the 12 T pinion and the 60 T
driven gear set the centre distance and the ratio.

### Data (Schaeffler medias and distributors)

| Item | `HF0612-L564` | `HFL0615-KF-R` | `HF0406-KF` | `HF0306-KF-R` |
|---|---|---|---|---|
| Fw × D × C (mm) | 6 × 10 × 12 | 6 × 10 × 15 | 4 × 8 × 6 | 3 × 6.5 × 6 |
| Md per | **1.76 N·m** | 0.6 N·m | 0.34 N·m | 0.06 N·m |
| nGW (shaft turns) | 23 000 rpm | 23 000 rpm | 34 000 rpm | 45 000 rpm |
| nGA (cup turns) | 13 000 rpm | 13 000 rpm | 8 000 rpm | 8 000 rpm |
| Mass | approximately 2.83 g | — | — | 0.717 g |
| Temperature | −10 to +70 °C | −10 to +70 °C | — | −10 to +70 °C |
| Source | Schaeffler product page | Schaeffler product page | Distributors only | Schaeffler product page |

- `HF0612-L564` has steel springs and a smooth outer ring. For a
  printed carrier, use the knurled type `HF0612-KF-R` (a listed part
  number is `HF0612-KF-R-A-L564`). The earlier note gives the suffixes
  `KF` (plastic springs) and `R` (knurled outer ring "for improved
  torque transmission in plastic housings").
- This research could not read the Schaeffler page of `HF0612-KF-R`.
  The torque of the `KF` type is the same as the steel-spring type for
  `HF0812` (3.15 N·m for both). Thus 1.76 N·m for `HF0612-KF-R` is
  probable, but not verified (judgement).
- `HFL0615-KF-R` has a bearing arrangement: it can carry a radial load.
  But its Md per is only 0.6 N·m, and the floating carrier does not need
  a bearing. Thus it is not recommended.
- `HF0406` gives 0.34 N·m: a margin of 4.3 for the blind, but only 1.9
  for the rig. Schaeffler gives no torque value for a plastic housing.
  Thus `HF0406` is not recommended (judgement). It would make the cap
  6 mm lower.

### Shaft, housing, direction and radial load

The earlier note gives these Schaeffler rules. They apply here without
change:

- The pin is the raceway: 670–840 HV, case depth CHD ≥ 0.3 mm,
  Ra ≤ 0.4 µm, roundness IT3. Tolerance h8 is permitted with plastic
  springs (`KF`). Use a lead chamfer of 10–15°, approximately 1 mm wide.
- A plastic housing needs the `R` type and a bore of D 0/−0.05.
  Schaeffler gives no torque value for plastic housings.
- Press the clutch in with a mandrel. Do not push through the rollers.
- An arrow on the end face shows the lock direction.
- `HF` types transmit torque only. Other bearings must carry the radial
  load and keep the parts concentric.

## How the torque goes from the idler to the clutch

### The pin

1. Drill or print a blind Ø6 hole in the idler, from the top face
   (z 13.0) down to z 4.5. This is 8.5 mm deep. The hole stops above
   the Ø7 stub. In the stub, an Ø6 hole would leave a wall of only
   0.5 mm.
2. Bond a hardened Ø6 × 24 mm pin into the hole. A flat (D-cut) on the
   bonded end stops slip (judgement). The pin goes from z 4.5 to
   z 28.5.
3. The pin goes through a clearance hole Ø8 in the floor of the cap
   (z 13.5 to 15.5) and through the clutch.

**Torque on the pin (judgement).** The pin carries only the brake
torque. In a hold, it carries the load torque at the idler, 0.18 N·m or
less. The shear stress in the bond is approximately 0.4 MPa (area π ×
6 × 8.5 mm, at r 3 mm). The pinion ring (Ø6 to Ø9.5) carries the full
stage-2 torque. At a motor stall (approximately 0.5 N·m at the idler),
the torsion stress is approximately 3.5 MPa. Both values are far below
the strength of PETG or ASA (judgement).

### The bearings

- **Below:** no change. The 628/7 (7 × 14 × 5) stays on the printed Ø7
  stub. The idler stays on one bearing, as today and as in the earlier
  note.
- **Above:** no bearing. The carrier floats on the pin, with 0.5 mm of
  radial clearance in the cap. The friction faces give a pure torque.
  Thus the clutch gets only the weight of the carrier (approximately
  6 g, 0.06 N) as a radial load (judgement, after the Schaeffler rule).
- **Rejected: a second bearing in the cap.** A 6 mm bore bearing in the
  cap floor would support the top of the idler. But the lid rim has
  0.1–0.2 mm of clearance in the housing. Over the 13.5 mm between the
  two bearings, this gives up to approximately 0.5–0.9° of
  misalignment. This is more than a deep groove ball bearing permits
  (judgement). Use this option only if the rig shows a problem from the
  overhang.
- **Rejected: a pin through the full idler.** A Ø6 pin through the
  stub needs a new 6 mm bearing (for example 686, 6 × 13 × 5) and a new
  seat in the housing. The blind hole does the same work with no change
  to the housing. Use this option only if the bonded joint slips
  (judgement).

### The overhang (judgement)

The pin top is approximately 27 mm above the centre of the idler
bearing. A tilt of 0.3° in the single bearing moves the pin top by
approximately 0.14 mm. The carrier follows the pin, because it floats.
The wave spring takes up the small tilt of the friction faces. The pin
adds no axial load to the idler, because the spring force stays inside
the cap.

## The axial stack above the lid

### The parts

The spring pushes the plug up and the carrier down. The force loop
closes inside the cap: plug → washer B → carrier → washer A → floor →
collar → thread. Thus the thin lid plate carries none of the preload.

| Item | Height (mm) | z bottom | z top |
|---|---|---|---|
| Cap floor, in a Ø22 hole of the lid | 2.0 | 13.5 | 15.5 |
| Keyed steel washer A (lower friction face) | 0.5 | 15.5 | 16.0 |
| Carrier with `HF0612-KF-R` (clutch 0.2 mm below each face) | 12.4 | 16.0 | 28.4 |
| Keyed steel washer B (upper friction face) | 0.5 | 28.4 | 28.9 |
| Wave spring, working height | 1.0 | 28.9 | 29.9 |
| **Fixed cover** (variant F) | 1.6 | 29.9 | **31.5** |
| **Threaded plug M24 × 1.5** (variant T) | 4.5 | 29.9 | 34.4 |
| Collar top, variant T (1 mm of thread for adjustment) | — | — | **35.4** |

- Variant F: **16.4 mm** above the lid face (z 15.1).
- Variant T: **20.3 mm** above the lid face.
- The cap floor stops 0.5 mm above the idler (z 13.0). The floor is
  1.6 mm in the lid hole and 0.4 mm above the lid face.
- The pin top (z 28.5) is in the bore of washer B. It is 1.4 mm below
  the plug.

### The diameters

| Part | Diameter |
|---|---|
| Carrier | Ø20 outside, bore Ø10 (0/−0.05) |
| Washers A and B | Ø7 bore, Ø20 outside, with two tabs into slots of the collar |
| Chamber in the collar | Ø21 |
| Thread (variant T) | M24 × 1.5 inside the collar, at the top |
| Collar | **Ø29** outside (2.5 mm wall outside the thread) |
| Flange | **Ø38 × 1.5** on the lid face, z 15.1 to 16.6 |
| Flange screws | 3 × M3 at r 16.5, at −90°, 0° and +90° (0° is +x) |

The flange screws avoid the driven gear: the closest point is 39.6 mm
from the output axis. The nuts sit below the lid at z 11.1–13.5, above
the idler wheel (z 6.5) and outside the pinion.

### Clearance check

| Neighbour | Distance from the idler axis | Result |
|---|---|---|
| Output pin of the lid (inside the housing) | 36 mm | No contact: the cap is outside the housing |
| Lid hole (26.1, −32.4) | 33.8 mm | 14.8 mm to the flange edge |
| Lid hole (67.9, 29.0) | 43.1 mm | No conflict |
| Lid edge, −y and +y | 35 mm and 38.35 mm | The flange is inside the lid |
| Motor axis (52.7, −17.2), below the lid | 24.0 mm | The nut at −90° is 16.8 mm from the motor axis |
| Fabric roll, tube, shaft attachment | Other side of the housing | **No change** |
| Motor mount, motor screws | Other side of the housing | **No change, four screws** |
| Bracket 1 leg (rig) | The cap is on the leg | **Cut a Ø40 hole** |

## Torque, drag and heat

These values use the load table of the earlier notes. The gear friction
is ignored.

| Item | Blind (485 g/m²) | Rig (4.58 kg) |
|---|---|---|
| Back-drive torque at the output | 0.35 N·m | 0.76 N·m |
| Back-drive torque at the idler (÷ 5) | 0.070 N·m | 0.152 N·m |
| Drag setting at the idler | 0.08 N·m | approximately 0.18 N·m |
| Margin to `HF0612` Md per 1.76 N·m | 22 | 9.8 |
| Spring force (T = μ × F × r × n, μ ≈ 0.3, r 7.5 mm, n 2) | approximately 18 N | approximately 40 N |
| Idler speed (blind 60 µs, rig 40 µs) | 208 rpm | 313 rpm |
| Motor torque for the drag, worst case (load at the top) | approximately 0.027 N·m, 14 % of 0.19 N·m | approximately 0.067 N·m, 35 % |
| Energy for one full down move (approximately 18 output turns) | approximately 45 J | approximately 100 J |

- The friction coefficient is not known. Set the drag on the rig with
  weights, not from this calculation.
- **Heat (judgement).** The steel parts are lighter than in the earlier
  design: the pin (approximately 5.3 g), the clutch (2.8 g) and the two
  washers (approximately 2.2 g). If all the heat goes into these
  10 g, the temperature increases by approximately 10 K for each full
  move (blind) or 21 K (rig). The printed cap insulates the brake.
  But the brake is 25 mm from the motor face, so the motor heat does
  not add to it.
- **Face load (judgement).** At the rig setting, the contact pressure
  on the Ø10–Ø20 faces is approximately 0.17 MPa, and the sliding speed
  at r 7.5 mm is approximately 0.25 m/s. The product (pv) is
  approximately 0.04 MPa·m/s. This can be near the limit of an
  unfilled printed plastic. If the carrier faces glaze or wear, bond a
  brake-material ring to each face.

## Preload and lock direction from outside

### Adjust the preload (variant T)

- Turn the plug with a pin spanner in two Ø3 holes on its top face.
- One turn is 1.5 mm. With a wave spring of approximately 20–40 N/mm
  (judgement; select from a data sheet), a quarter turn changes the
  force by approximately 7–15 N.
- Lock the plug with an M3 set screw with a nylon tip. The set screw
  goes radially through the collar into the thread (judgement).
- The keyed washer B stops the spring torque on the plug. Thus the plug
  does not turn by itself in a move.

Variant F is lower (16.4 mm), but you must remove the cover and add or
remove 0.1 mm shims under it. Use variant T on the rig to find the
preload. Then use variant F or T on the blind (judgement).

### Reverse the lock direction

The carrier is symmetric. Remove the plug, washer B and the spring.
Pull the carrier off the pin. Turn it upside down, and install it
again. The gearbox stays closed, and the motor stays installed. The
left and right housings and the roll direction of the fabric set the
lowering direction (judgement). The firmware setting Motor Reversed
does not change it, because gravity sets the lock direction.

## CAD changes

**`Gear Housing Lid` (left and right hands):**

1. Cut a Ø22 hole through the plate on the idler axis (36, 0).
2. Cut three Ø3.2 holes at r 16.5 around the idler axis, at −90°, 0° and
   +90°. Mirror them for the right hand.
3. The lid still prints with its flat outer face down. The cap is a
   separate part for this reason.

**`Idler Gear`:**

1. Cut a blind Ø6 hole from the top face (z 13.0) to z 4.5. Use a
   0.1 mm larger size for a bonded fit (judgement). Add a flat if the
   pin has a D-cut.
2. Print it as today (hub down). The hole is then vertical and round.

**New part `Brake Cap` (one design; the same for the two hands):**

1. Floor Ø22 × 2.0 mm, with a Ø8 hole for the pin.
2. Collar Ø29 outside, chamber Ø21 from the floor to the thread.
3. Two slots in the chamber wall for the tabs of washers A and B.
4. Thread M24 × 1.5 inside the top 5.5 mm (variant T). For variant F,
   a 1.6 mm cover with three screws in place of the thread.
5. Flange Ø38 × 1.5 mm with three Ø3.2 holes. Make the flange holes
   symmetric, so that the part fits the two lid hands.
6. One radial M3 hole for the set screw.
7. Print it with the flange down (judgement).

**New part `Brake Carrier`:** Ø20 × 12.4 mm, bore Ø10 (0/−0.05),
symmetric, flat friction faces on the two ends.

**New part `Brake Plug`:** M24 × 1.5 × 4.5 mm, two Ø3 holes for a pin
spanner.

**`gear housing`, `Driven Gear 60 teeth`, `Driver Gear`,
`Blinds Shaft Attachment`:** no change.

**Rig `Bracket 1`:** cut a Ø40 hole through the 8 mm leg at
(y 0, z 79) in the rig coordinates.

## Parts list

| Qty | Part | Notes |
|---|---|---|
| 1 | Drawn cup roller clutch `HF0612-KF-R` (listed as `HF0612-KF-R-A-L564`) | Knurled outer ring, plastic springs |
| 1 | Hardened Ø6 × 24 mm pin | 670–840 HV, CHD ≥ 0.3 mm, Ra ≤ 0.4 µm, h8 or better, 1 mm lead chamfer. A ground, hardened Ø6 linear shaft cut to length can meet this (judgement; check the data sheet) |
| 2 | Steel washers Ø7 × Ø20 × 0.5 mm with two tabs | The stationary friction faces |
| 1 | Wave spring, approximately Ø10.5 × Ø19 mm, 20–40 N at approximately 1 mm working height | Select from a data sheet (judgement) |
| — | Shims, 0.1 mm | Variant F only |
| 3 | M3 × 6 screws and M3 nuts | Cap flange to the lid |
| 1 | M3 set screw with a nylon tip | Plug lock (variant T) |
| 1 | Retaining compound for the pin | Pin to the idler |
| 3 | Printed parts: `Brake Cap`, `Brake Carrier`, `Brake Plug` | PETG or ASA, not PLA (judgement) |

## Assembly sequence (judgement)

1. Press the clutch into the carrier with a mandrel. Note the arrow.
2. Bond the pin into the idler. Let the compound cure.
3. Measure the runout of the pin top. Turn the idler in its bearing.
4. Attach the cap to the lid with the three M3 screws and nuts.
5. Assemble the gearbox as today. The pin goes through the Ø8 hole of
   the cap floor.
6. Install washer A. Put its tabs into the slots.
7. Install the carrier on the pin. Turn it in the free direction while
   you push it on.
8. Install washer B, the spring and the plug. Set the preload.
9. Turn the output by hand. Make sure that the lowering direction is
   stiff and the lifting direction is free. If not, turn the carrier
   upside down.
10. Tighten the set screw.
11. Install the gearbox on the bracket. The cap goes through the
    bracket hole.

## Risks

- **The mounting face.** The lid face is the mounting face. Each blind
  needs a Ø40 hole and approximately 16.5–20.5 mm of free depth, or a
  spacer. The repository does not show the blind bracket. This is the
  main risk of this location.
- **The friction changes** with wear, temperature, humidity and grease.
  A drag that is too low lets the blind creep (judgement). Variant T
  lets you correct the preload from outside.
- **Plastic faces.** The carrier faces are printed. They can glaze,
  wear or creep under the spring force. The rig must measure the drift
  (judgement).
- **The torque of the knurled clutch in a printed carrier** is not
  published. The margin of 9.8 at the rig setting covers a large loss
  (judgement).
- **The pinion wall.** The Ø6 hole leaves 1.75 mm under the tooth roots.
  Use enough perimeters, and print the idler in PETG or ASA
  (judgement).
- **The overhang.** The pin is 27 mm above the single idler bearing.
  The idler stays on one bearing, as today.
- **The bonded pin** can slip if the bond fails. Use a D-cut.
- **A spring counterbalance** that pulls up needs a lock in the up
  direction too (earlier note).

## Rig test plan

Use unit 1 (17HS4401) on `bench1`. Refer to
[RIG_GUIDE.md](../../RIG_GUIDE.md) for the commands. Cut the Ø40 hole in
bracket 1 first. Put the soft pad under the container before each test.
Find the sign of `move` that lowers the load before the first test.

1. **Baseline without the brake.** Hang 1.5 kg. Send `weight 1.5`.
   Send `release`. Read `angle` in `status` for 60 s.
2. **Runout.** Turn the output by hand. Measure the runout of the pin
   top with a dial gauge before you install the carrier.
3. **Direction check.** Install the brake with approximately 18 N.
   Send `release`. Lift the container by hand: the output must turn
   freely. Pull it down: the output must be stiff. If not, turn the
   carrier upside down.
4. **Static hold.** Hang 1.08, 2.00 and 3.00 kg. For each load, send
   `weight <kg>`, then `release`. Read `angle` for 10 minutes. The
   angle must stay in the backlash band (approximately 9 counts).
5. **Slip load.** Increase the load in steps of 0.5 kg until it slips.
   Drag at the idler ≈ (slip load × 9.81 × 0.017 − 0.18) ÷ 5
   (judgement: 0.18 N·m is the gearbox hold). Turn the plug until the
   slip load is more than 1.5 × the blind load. Record the plug angle.
6. **4.58 kg hold.** Turn the plug to approximately 40 N. Do step 4
   again at 4.58 kg.
7. **Cost in the down move.** Hang 0.25 kg. Send `weight 0.25`. Do down
   moves of 24 000 microsteps at 300, 150, 100, 60 and 40 µs. Record
   the fastest speed with no `loss` record. Compare `sg_result` in
   `status` with and without the brake.
8. **No cost in the up move.** Hang 4.58 kg. Do up moves at the same
   speeds. The result must be the same as without the brake.
9. **Backlash.** Send `backlash` with and without the brake.
10. **Heat and drift.** Do 20 full down and up moves at 60 µs with
    2.0 kg. Measure the temperature of the cap with a contact
    thermometer after the last move. Do step 5 again. A lower slip load
    shows a drift of the friction. Examine the carrier faces.
11. **Power cut.** With 2.0 kg, disconnect the 24 V supply during a
    down move at 300 µs. After the reconnection, read `angle`.
12. **Pin joint.** After the tests, mark the pin and the idler. Make
    sure that the mark has not moved.

## Open points

- The blind bracket and the wall at each window are not in the
  repository. Measure the free space behind the lid face.
- The Schaeffler page of `HF0612-KF-R` was not read. Its Md per is
  assumed to be 1.76 N·m, as for `HF0612-L564`.
- The `HF0406` data comes only from distributors.
- The friction coefficient, the wear and the pv limit of the printed
  faces are not known.
- The overrun drag of the clutch is not published.
- The spring rate and the force of a real wave spring of this size are
  not selected.
- The printed M24 × 1.5 thread and its lock are not tested.

## Sources

- Schaeffler medias, [`HF0612-L564` product page](https://medias-at.schaeffler.com/en/产品/rotary/滾動軸承和滑動軸承/滾子離合器/無軸承的套筒飛輪/hf0612-l564/p/407310)
  (Fw 6, D 10, C 12, Md per 1.76 N·m, nGW 23 000, nGA 13 000,
  approximately 2.83 g, steel springs, smooth, −10 to +70 °C).
- Schaeffler medias, [`HFL0615-KF-R-L564` product page](https://medias-at.schaeffler.com/en/product/rotary/rolling-and-plain-bearings/roller-clutches/drawn-cup-roller-clutch-with-bearing-arrangement/hfl0615-kf-r-l564/p/407448)
  (6 × 10 × 15, Md per 0.6 N·m, plastic springs, knurled).
- Schaeffler medias, [`HF0306-KF-R-L564` product page](https://medias-at.schaeffler.com/en/product/rotary/rolling-and-plain-bearings/roller-clutches/drawn-cup-roller-clutch-without-bearing-arrangement/hf0306-kf-r-l564/p/407359)
  (3 × 6.5 × 6, Md per 0.06 N·m).
- Schaeffler medias, [Drawn cup roller clutches, design and safety guidelines](https://medias-at.schaeffler.com/en/drawn-cup-roller-clutches)
  (the suffixes, the shaft and housing rules, the arrow, the radial
  load; quoted in the earlier note).
- [RS Components, INA `HF0406-KF-A-L564`](https://uk.rs-online.com/web/p/sprag-clutch-bearings/1371782)
  and [rolling.hu, HF 0406 KF](https://shop.rolling.hu/catalog-item/INA_MED/drawn-cup-roller-clutch-without-bearing-arrangement/32078)
  (distributors; 4 × 8 × 6, 0.34 N·m, nGW 34 000; read from the search
  summary).
- [ABF listing `HF0612-KF-R-A-L564`](https://www.abf.store/s/en/bearings/HF0612-KF-R-A-L564-INA/933885)
  (distributor; part number; read from the search summary).
- [US 3,825,100 A, "Hoist with constant pressure one way brake", Eaton Corp., 1974](https://patents.google.com/patent/US3825100A/en)
  and [US 4,156,521](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/4156521)
  (the principle; quoted in the earlier note).
- This repository: `hardware/gearbox/blinds-gearbox-assembly.step`,
  `hardware/gearbox/stl/gear-housing-lid-left.stl`,
  `hardware/gearbox/stl/gear-housing-left.stl`,
  `hardware/gearbox/stl/idler-gear-36t-12t.stl` and
  `hardware/rig/gearbox-test-rig.step` (all the geometry values; read
  with OpenCascade 7 and trimesh),
  [hardware/gearbox/README.md](../../hardware/gearbox/README.md),
  [hardware/rig/README.md](../../hardware/rig/README.md),
  [RIG_GUIDE.md](../../RIG_GUIDE.md),
  [2026-12-13-load-brake-fit.md](2026-12-13-load-brake-fit.md),
  [2026-12-13-gearbox-hold-lock.md](2026-12-13-gearbox-hold-lock.md),
  GitHub issue #42.
