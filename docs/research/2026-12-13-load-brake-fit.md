# Research: the fit of a one-way load brake in the gearbox

Researched on 2026-12-13. Ticket: GitHub issue #42. This document
continues option 2 of
[2026-12-13-gearbox-hold-lock.md](2026-12-13-gearbox-hold-lock.md): a
one-way load brake (Weston principle) with a drawn cup roller clutch,
for example INA `HF0812`. The owner asked how this brake can fit into
`hardware/gearbox/fusion/blinds-gearbox-assembly.f3d` with no change to
the size of the gearbox. The owner said that the motor mount is 8 mm
tall now, and that it can grow to hold an `HF0812-L564`.

The sources are the Schaeffler (INA) medias pages and the Schaeffler
design data for drawn cup roller clutches, distributor listings, the
patents of the earlier note, and the exported CAD of this repository.
This research read the geometry from
`hardware/gearbox/blinds-gearbox-assembly.step` and the STL files with
OpenCascade and trimesh. It did not open Fusion. Each claim has a
source. An item without a primary source has the mark **(judgement)**.

## Answer

**Recommended location: the idler axis, inside the motor mount.** Put
the clutch on a hardened Ø8 mm steel pin that turns with the idler
gear. Put the outer ring of the clutch in a printed carrier. A wave
spring presses the carrier between two friction faces in a pocket of
the motor mount. The idler axis is in the footprint of the motor face,
directly below the idler bearing. Refer to
[Recommended design](#recommended-design-the-idler-axis).

**Key numbers (judgement, from the load table of the earlier note):**

| Item | Value |
|---|---|
| Back-drive torque at the idler, 485 g/m² blind (0.35 N·m output ÷ 5) | 0.07 N·m |
| Drag torque setting at the idler, blind | 0.08 N·m (0.40 N·m at the output) |
| Drag torque setting at the idler, rig test at 4.58 kg (0.76 N·m output) | approximately 0.18 N·m |
| Permissible torque of `HF0812` (Schaeffler) | 3.15 N·m: a margin of 39 (blind) or 17 (rig) |
| Idler speed: blind at 60 µs, rig at 40 µs | 208 rpm, 313 rpm |
| Limiting speed of `HF0812`, shaft turns (Schaeffler) | 17 000 rpm: less than 2 % of the limit |
| Motor torque for the drag, worst case (blind fully up, down move) | approximately 0.027 N·m, 14 % of the modeled 0.19 N·m |
| Heat in the drag for one full down move (approximately 18 output turns) | approximately 45 J, 1–2 W during the move |
| Motor mount height | **8 → 15.5 mm** (or 14.5 mm, refer to [Axial stack](#axial-stack-on-the-idler-axis)) |

**The costs of this location:**

1. **Remove one motor screw.** The NEMA 17 screw at (37.24, −1.70) is
   only 2.1 mm from the idler axis. Its counterbore opens into the
   idler bearing pocket. The motor then has 3 screws (judgement: this
   is sufficient for a 0.2 N·m motor).
2. **The motor mount gets a local bulge.** The idler axis is only
   3.9 mm and 4.4 mm from two edges of the motor mount. The brake
   pocket needs a Ø25 mm boss. This boss goes up to 8.5 mm out of the
   present motor mount, below the main floor. The x and y size of the
   housing does not change. The bulge decreases the clearance to the
   fabric roll near the tube end. Refer to [Risks](#risks).
3. **The idler changes.** A steel pin replaces the printed Ø7 stub of
   the idler. The idler bearing changes from 628/7 (7 mm bore) to an
   8 mm bore.

**The other locations are worse:**

- **On the motor shaft, below the driver bearing**: the motor mount must
  grow to approximately 20.5 mm. Then the motor shaft engages the
  driver gear by only 4.5–7.5 mm. It also needs a hardened 5 × 8 mm
  sleeve (`IR5X8X12`).
- **On the motor shaft, above the driver gear**: there is only 7 mm of
  height. The clutch is 12 mm wide.
- **At the output (the pin of the lid)**: the drag must be 5 times
  larger (0.40 N·m), the lid is a 1.6 mm plate, and the screws of the
  driven gear are in the way.
- **In the lid on the idler axis**: the lid must grow. This changes the
  size of the gearbox.

**Two corrections to the repository documents.** The bearing 628/7 is
7 × 14 × 5 mm, not 8 × 14 × 5 mm. The STEP and the SKF listings agree.
Also, the idler does not run on a pin. It has a printed Ø7 stub in the
inner ring of its bearing. Thus
[hardware/gearbox/README.md](../../hardware/gearbox/README.md), HARDWARE.md and the option 2 text of
the earlier note have the wrong bore.

**The suffix `-L564` is a lubricant code, not a knurled outer ring.**
The Schaeffler page of `HF0812-L564` gives "Lubricant: Grease (L564…)"
and a "Smooth outside surface". For a printed carrier, Schaeffler
specifies the suffix `R` (knurled outer ring). Thus the correct part for
a printed carrier is `HF0812-KF-R` (a listed part number is
`HF0812-KF-R-A-L564`). Refer to [The clutch](#the-clutch).

## The real geometry of the gearbox

### Method

The STEP has 25 solids: the housing, the four printed gear-train parts
and the bearing rings. It does not have the lid or the motor. The lid
comes from `stl/gear-housing-lid-left.stl`. The coordinates below are
the assembly coordinates of the STEP, in mm. The output axis is at
(0, 0). +z points from the motor side to the lid.

### Axes

| Axis | Position (x, y) | Centre distance |
|---|---|---|
| Output (driven gear 60 T) | (0, 0) | — |
| Idler (36 T + 12 T) | (36.00, 0) | 36.0 to the output |
| Motor (driver 12 T) | (52.74, −17.20) | 24.0 to the idler |

### Axial stack of each shaft

| Part | z from | z to | Notes |
|---|---|---|---|
| Housing, motor mount bottom (motor face) | −10.0 | — | NEMA 17 pilot recess Ø22.75 × 2 mm |
| Housing, main floor | −2.0 | 0.0 | 2 mm floor |
| Housing, top face (lid face) | 13.5 | — | Lid plate 1.6 mm, to z 15.1 |
| Driver gear 12 T | −5.0 | 6.5 | Bore Ø5.1 through. Hub Ø6.9 in the bearing, z −5.0 to 0. Teeth z 0.5 to 6.5 |
| Driver bearing 628/7 | −5.0 | 0.0 | Seat Ø14 in the housing. Ø7 shaft hole z −8.0 to −5.5 |
| Idler gear | −1.04 | 13.0 | Printed stub Ø7.0, z −1.04 to 3.96. Wheel 36 T z 0.5 to 6.5. Pinion 12 T z 7.0 to 13.0 (root Ø9.5) |
| Idler bearing 628/7 | −1.04 | 3.96 | Seat Ø14 in a boss Ø15.6. Pocket floor at z −1.52 |
| Driven gear 60 T | −3.5 | 13.0 | Hub Ø19.9 in the 61804. Teeth z 7.0 to 13.0. Two Ø3.5/Ø6 screw holes at 5 mm from the axis |
| Output bearing 61804 | −0.5 | 6.5 | Seat Ø32.1 |
| Top bearing 628/7 | 8.0 | 13.0 | In a Ø14.1 recess of the driven gear, on a printed Ø7 pin of the lid |
| Shaft attachment | −23.1 | −0.5 | Spigot into the tube. Flange Ø31.5 at z −3.1 to −2.25 |

The idler has only one bearing (5 mm wide). Its top face (z 13.0) is
0.5 mm below the lid. The lid has no pin or hole on the idler axis or
on the motor axis.

### The motor mount

- The motor mount is a block of approximately 42 × 42 mm, from z −10 to
  the floor bottom at z −2. Thus it is 8 mm tall, as the owner said. Its
  outline is x 31.6–73.9, y −38.35–3.95, with R2 corners.
- The four motor screws are on the 31 mm NEMA 17 square around the
  motor axis. Each has a Ø3.5 hole (z −10 to −6) and a Ø6 counterbore
  from z −6 up into the housing. Thus the screws go in from inside the
  housing.
- **The screw at (37.24, −1.70) is 2.1 mm from the idler axis.** Its
  counterbore opens into the idler bearing pocket (z −1.52). Below the
  idler, the block is solid from z −10 to z −1.52, except for this
  screw.
- The idler axis is in the footprint of the motor face (16.7 mm and
  17.2 mm from the motor axis, in x and y). Thus a brake under the idler
  sits between the floor and the motor face.

### The motor shaft length

The CAD has no motor. The lid plate is 23.5 mm above the motor face, and
the lid has no hole. Thus the shaft is 23.5 mm long or less from the
motor face, or it touches the lid. Listings for 17HS4401 motors give
22 mm and 25 ± 1 mm. **Measure the shaft of the installed motor.** This
length controls the motor-shaft option.

## The clutch

### `HF0812` data (Schaeffler medias)

| Item | `HF0812-L564` | Source |
|---|---|---|
| Fw (under-roller diameter, the shaft) | 8 mm | product page |
| D (outer diameter) | 12 mm | product page |
| C (width) | 12 mm | product page |
| Md per (permissible torque) | 3.15 N·m | product page |
| nGW (limiting speed, shaft turns) | 17 000 rpm | product page |
| nGA (limiting speed, outer ring turns) | 12 000 rpm | product page |
| Mass | 3.5 g | product page |
| Operating temperature | −10 to +70 °C | product page |
| Springs | Steel | product page |
| Outer surface | Smooth | product page |
| Lubricant | "Grease (L564…)" | product page |

`HF0812-KF-L564` has the same dimensions and 3.15 N·m, with plastic
springs. `HF0612-L564` (6 × 10 × 12 mm) has nGW 23 000 rpm and nGA
13 000 rpm. The Schaeffler design example gives Md per = 1.76 N·m for
`HF0612`.

### Suffixes

The Schaeffler design section gives these suffixes:

| Suffix | Meaning |
|---|---|
| (none) | Steel springs |
| `KF` | Plastic pressure springs |
| `R` | Knurled outer surface: "For improved torque transmission in plastic housings" |
| `RR` | Corrotect coating, by agreement |

`L564` is not in that table. The product page names L564 as the grease.
A distributor listing reproduces the Schaeffler text "Drawn cup roller
clutches HF..-KF-R, with plastic springs and knurled outer ring" for
`HF0812-KF-R-A-L564` and `HF0612-KF-R-A-L564`. This research could not
read the medias page of that exact part number.

### Shaft requirements (Schaeffler design section)

- Raceway hardness 670–840 HV, hardened and ground. Case hardening
  depth CHD ≥ 0.3 mm.
- Tolerance h5 (h6 if the torque is 50 % of Md per or less) for steel
  springs. Tolerance h8 for plastic springs (`KF`).
- Roundness and parallelism IT3. Roughness Ra 0.4 µm max (Rz 2).
- A lead chamfer of 10–15°, approximately 1 mm wide.
- If the shaft cannot be a raceway, use an inner ring `IR` or `LR`.

### Housing requirements (Schaeffler design section)

- Steel housing: N6. Light metal: R6. A `KF` clutch: N7 or R7.
- Plastic housing: use the `R` (knurled) type, with a bore of D 0/−0.05.
  Schaeffler gives no transmissible torque for plastic housings.
- "Transmission of torque requires a rigid housing." The clutch only
  gets its correct geometry in a tight fit.
- Press the clutch in with a fitting mandrel. Do not push through the
  rollers. Do not tilt it.

### Direction, radial load and lubrication

- An arrow on the end face shows the direction: "The roller clutch
  clamps when the drawn cup is rotated in the direction of the arrow."
- `HF` transmits torque only. Radial forces must go through other
  bearings, which also keep the parts concentric.
- The factory grease is a lithium soap grease. The operating
  temperature is −10 to +70 °C, limited by the grease.

## The torque, the speed and the heat at each shaft

These values use the load table of the earlier note. The back-drive
torque at a shaft is the output torque divided by the ratio from that
shaft. The values ignore the gear friction, which makes them
conservative (judgement).

| Shaft | Ratio to output | Back-drive torque, 0.35 N·m blind | Back-drive torque, 0.76 N·m rig | Speed, blind 60 µs | Speed, rig 40 µs |
|---|---|---|---|---|---|
| Motor | 15 | 0.023 N·m | 0.051 N·m | 625 rpm | 938 rpm |
| Idler | 5 | 0.070 N·m | 0.152 N·m | 208 rpm | 313 rpm |
| Output | 1 | 0.35 N·m | 0.76 N·m | 42 rpm | 63 rpm |

### The drag setting

- The drag alone must hold the heaviest load. The present gearbox hold
  (0.18 N·m at the output with no current) is then an additional margin
  (judgement). Do not use the gearbox hold to size the drag, because
  vibration can decrease the detent hold.
- **Blind:** set 0.08 N·m at the idler (0.40 N·m at the output). With
  the gearbox hold, the total is approximately 0.58 N·m, or 1.65 × the
  0.35 N·m load.
- **Rig at 4.58 kg:** 0.08 N·m at the idler does not hold 0.76 N·m.
  Increase the preload to approximately 0.18 N·m at the idler for that
  test.

### The cost to the motor

- **Up move:** the clutch overruns. The motor sees only the drag of the
  rollers on the pin. Schaeffler does not publish this value. It is
  small (judgement).
- **Down move:** the motor supplies the drag minus the load. The worst
  case is the blind fully up, where only the bottom bar hangs (0.25 kg,
  approximately 0.04 N·m at the output, 0.008 N·m at the idler). Motor
  torque = (0.08 − 0.008) ÷ 3 ÷ 0.9 = 0.027 N·m. This is 14 % of the
  modeled 0.19 N·m pull-out torque at 625 rpm (judgement; 0.9 is an
  assumed efficiency of stage 1).
- With the rig setting of 0.18 N·m, the worst case is 0.067 N·m, or
  35 % of the modeled torque (judgement).
- The location does not change the cost at the motor. Only the clutch
  torque and the clutch speed change.

### The heat

- The drag energy is the same at each location: E = drag torque at the
  output × 2π × output turns (judgement).
- A 2.0 m drop on the 32 mm tube is approximately 17–19 output turns
  (judgement; it depends on the fabric thickness).
- At 0.40 N·m and 18 turns, E ≈ 45 J for each full down move. At 60 µs
  the move takes approximately 26 s, thus approximately 1.7 W. At the
  travel time of 47 s, approximately 1 W.
- If all the heat goes into the steel parts of the brake (pin, clutch
  and washers, approximately 14 g), the temperature increases by
  approximately 7 K for each full move (judgement). At the rig setting,
  approximately 16 K.
- The clutch grease is limited to +70 °C. The motor face is near the
  brake. Thus the motor temperature matters more than the drag heat
  (judgement). Refer to [Risks](#risks).

## The candidate locations

| Location | Shaft | Free height now | Growth of the motor mount | Main problem | Result |
|---|---|---|---|---|---|
| Idler axis, in the motor mount | New Ø8 pin in the idler | 8.5 mm (z −10 to −1.52) | 8 → 15.5 mm | One motor screw, a local bulge, an idler change | **Recommended** |
| Motor shaft, below the driver bearing | Ø5 shaft + `IR5X8X12` sleeve | 2.5 mm (z −8 to −5.5) | 8 → approximately 20.5 mm | Shaft engagement in the driver gear 4.5–7.5 mm | Only with a longer motor shaft |
| Motor shaft, above the driver gear | Ø5 shaft | 7 mm (z 6.5 to 13.5) | — | The clutch is 12 mm wide | Not possible |
| Output, on the lid pin | Ø7 printed pin | 5 mm (z 8 to 13) | — | 0.40 N·m drag on a 1.6 mm lid, screw holes at 5 mm | Not recommended |
| Idler axis, in the lid | — | 0.5 mm | Lid grows | Changes the size of the gearbox | Not permitted |

### The motor shaft option in numbers

- The stack below the driver bearing is: the pilot recess (2 mm), a
  wave spring and a washer (1.5 mm), a carrier with the clutch (12 mm),
  a washer (0.5 mm) and a web below the bearing (1 mm). This is
  approximately 17 mm. Today there are 4.5 mm (z −10 to −5.5). Thus the
  motor mount grows by approximately 12.5 mm, to approximately 20.5 mm
  (judgement).
- The motor face goes from z −10 to z −22.5. With a 22–25 mm shaft, the
  shaft top is at z −0.5 to +2.5. The driver hub starts at z −5. Thus
  the shaft engages the driver gear by only 4.5–7.5 mm (judgement).
- The clutch needs a hardened 8 mm raceway. The INA `IR5X8X12-XL` inner
  ring (5 × 8 × 12 mm) can be the sleeve. Bond it to the shaft with a
  retaining compound (judgement).
- The advantages: all four motor screws stay, the idler does not
  change, and the brake is in the centre of the motor mount with no
  bulge.
- Use this option only with a motor that has a longer shaft (judgement).

## Recommended design: the idler axis

### Principle

This is the Eaton arrangement of US 3,825,100 on the idler. The
overrunning clutch turns a brake disc in the lowering direction.
Springs give a "constant braking pressure" on the disc. In the up
direction, the rollers release. In the down move, the motor turns the
disc "in slip friction relation to the plates" (US 3,825,100).

### Parts

| Qty | Part | Notes |
|---|---|---|
| 1 | Drawn cup roller clutch `HF0812-KF-R` (listed as `HF0812-KF-R-A-L564`) | Knurled outer ring for a printed carrier. Plastic springs: the shaft can be h8. The user-named `HF0812-L564` has a smooth outer ring. Use it only in a metal carrier (N6 steel or R6 aluminium) |
| 1 | Hardened Ø8 pin, approximately 21 mm long | Raceway: 670–840 HV, CHD ≥ 0.3 mm, Ra ≤ 0.4 µm, h6 or better. A ground, induction-hardened Ø8 h6 linear shaft usually meets this (judgement; check the data sheet). A D-cut end helps the torque joint to the idler (judgement) |
| 1 | Bearing 8 mm bore: SKF 628/8-2Z (8 × 16 × 5) | Replaces the idler 628/7 (7 × 14 × 5). An 8 × 14 × 4 size (678, MR148) fits the present Ø14 seat (judgement; not checked) |
| 1 | Printed carrier, Ø20 × 12 mm | Bore Ø12, 0/−0.05 for the knurled clutch (Schaeffler). PETG or ASA (judgement) |
| 2 | Friction washers, Ø10 × Ø20 × 0.5 mm | One on each face of the carrier. Steel shim or a brake material (judgement) |
| 1 | Keyed steel washer, Ø10 × Ø20 × 0.5 mm | Below the carrier. A flat or a tab stops its rotation in the pocket (judgement) |
| 1 | Wave spring, approximately Ø12 × Ø19 mm, 20–40 N at approximately 1 mm working height | Sets the drag. Select from a data sheet (judgement) |
| — | Shims, 0.1 mm | Adjust the preload |
| 3 | M3 screws, longer | The head seat stays at z −6. The screw passes through 11.5 mm of plastic instead of 4 mm (judgement) |

### Drag force

T = μ × F × r × n, with n = 2 faces and a mean radius r ≈ 7.5 mm
(annulus Ø10–Ø20). With μ ≈ 0.3 (judgement):

| Drag at the idler | Spring force |
|---|---|
| 0.08 N·m (blind) | approximately 18 N |
| 0.18 N·m (rig, 4.58 kg) | approximately 40 N |

The friction coefficient is not known. Set the drag on the rig with
weights (refer to [Rig test plan](#rig-test-plan)), not from this
calculation.

### How the parts work

1. The pin is pressed (and bonded) into a blind Ø8 hole in the bottom
   of the idler, in the 36 T wheel (z −1.04 to approximately +6). The
   pinion root (Ø9.5) is too small for an Ø8 hole. Thus the hole must
   stop below z 7 (judgement).
2. The pin goes down through the new 8 mm bearing and through a hole in
   the web below the bearing, into the brake pocket.
3. The clutch is in the carrier. The carrier floats on the pin. It has
   0.3–0.5 mm radial clearance in the pocket. Thus the pin centres the
   carrier, and the clutch gets no radial load (judgement, after the
   Schaeffler rule on radial load).
4. The wave spring pushes the keyed washer, the carrier and the top
   friction washer against the ceiling of the pocket.
5. **Up move:** the pin overruns in the clutch. The carrier stays at
   rest.
6. **Down move and hold:** the clutch locks the pin to the carrier. The
   carrier can turn only against the friction of the two faces.

**Direction.** The lowering direction depends on the hand of the
housing and on the roll direction of the fabric (judgement). The
carrier is symmetric. Thus turn the carrier upside down on the pin to
reverse the lock direction. Do not press the clutch out. The firmware
setting Motor Reversed does not change the lock direction, because
gravity sets the lock direction.

### Axial stack on the idler axis

| Item | Height (mm) | z top | z bottom |
|---|---|---|---|
| Idler bearing (unchanged level) | 5.0 | 3.96 | −1.04 |
| Web below the bearing | 1.5 | −1.04 | −2.54 |
| Top friction washer | 0.5 | −2.54 | −3.04 |
| Carrier with the clutch | 12.0 | −3.04 | −15.04 |
| Keyed steel washer | 0.5 | −15.04 | −15.54 |
| Wave spring, working | 1.0 | −15.54 | −16.54 |
| Printed floor of the pocket | 1.0 | −16.54 | −17.54 |
| **New motor face** | — | −17.54 | — |

The motor mount grows from 8.0 to 15.5 mm (z −10 → −17.54). A variant
has no printed floor: the spring pushes on a steel washer on the motor
face. Then the motor mount is 14.5 mm. A 12 mm motor mount is not
possible, because the clutch alone is 12 mm wide.

The motor shaft then engages the driver gear by 9.5 mm (22 mm shaft) or
more. The driver gear bore is 11.5 mm long (judgement).

### Radial space around the pocket

| Neighbour | Distance from the idler axis | Wall to a Ø21 pocket |
|---|---|---|
| Motor pilot recess (Ø22.75 on the motor axis) | 12.6 mm | 2.1 mm |
| Driver bearing seat (Ø14 on the motor axis) | 17.0 mm | 6.5 mm |
| Motor screw (37.24, −1.70) | 2.1 mm | **Remove** |
| Other motor screws | 32 mm or more | No conflict |
| Motor mount edge, +y | 3.95 mm | **Bulge of approximately 8.5 mm** |
| Motor mount edge, −x | 4.4 mm | **Bulge of approximately 8 mm** (to x ≈ 23.5) |
| Shaft attachment flange (Ø31.5 on the output axis) | 20.2 mm | 7.7 mm |

### CAD changes

**`gear housing` (left and right hands):**

1. Delete the motor screw hole and counterbore at (37.24, −1.70).
2. Move the motor face from z −10 to z −17.54. Extend the motor-mount
   block and the pilot recess (Ø22.75 × 2) with it.
3. Add a boss Ø25, from the floor bottom (z −2) to z −17.54, on the
   idler axis. It joins the motor-mount block.
4. Cut the brake pocket Ø21 from z −2.54 to z −16.54. Add a key slot
   for the keyed washer at the bottom.
5. Change the idler bearing seat from Ø14 to Ø16 (628/8-2Z). Enlarge
   the Ø15.6 boss to approximately Ø19.6. Cut a Ø9 hole for the pin
   through the web below the bearing.
6. Extend the Ø7 motor shaft hole to the new pilot recess.
7. Lengthen the three remaining screw holes from 4 mm to 11.5 mm below
   the head seat (z −6).

**`Idler Gear`:**

1. Delete the printed Ø7 stub (z −1.04 to 3.96).
2. Cut a blind Ø8 hole from the bottom face to approximately z +6, for
   a press fit. Add a flat if the pin has a D-cut.
3. Enlarge the bearing recess below the 36 T wheel from Ø17 to
   approximately Ø18, for the Ø16 bearing.

**New part `Brake Carrier`:** Ø20 × 12 mm, bore Ø12 (0/−0.05),
symmetric, with flat friction faces on the two ends.

**`Gear Housing Lid`, `Driven Gear 60 teeth`, `Driver Gear`,
`Blinds Shaft Attachment`:** no change.

**Assembly:** the size of the housing in x and y does not change. The
housing height in z grows by 7.5 mm, only at the motor mount.

### Assembly sequence (judgement)

1. Press the clutch into the carrier with a mandrel. Note the arrow.
2. Press and bond the pin into the idler.
3. Install the new bearing on the pin. Install the idler in the housing.
4. From below, install the top friction washer, the carrier, the keyed
   washer, the shims and the wave spring on the pin.
5. Install the motor with three screws.
6. Turn the output by hand. Make sure that the lowering direction is
   stiff and the lifting direction is free. If not, remove the motor
   and turn the carrier upside down.

## Risks

- **The friction changes** with wear, temperature, humidity and grease.
  A drag that is too low lets the blind creep (judgement). The rig must
  measure the drift after a long run.
- **Plastic creep.** A printed carrier under a constant spring force
  can creep, and then the preload decreases. A wave spring with a low
  rate decreases this effect (judgement).
- **Temperature.** The clutch grease is limited to +70 °C. The brake is
  near the motor face. The rig pauses the motor at 65 °C. On the blind,
  the driver is disabled after each move, so the motor is cool at idle
  (judgement). Print the housing and the carrier in PETG or ASA, not
  PLA (judgement).
- **Clearance to the fabric roll.** The bulge goes to approximately
  x = 23.5 at z −2 to −17.5. Today the motor body limits the roll
  radius near the tube end to approximately 31 mm. The bulge decreases
  this to approximately 23.5 mm, in the first 15 mm from the tube end
  (judgement). Check the roll diameter of the heaviest blind.
- **Torque joint of the pin.** The pin carries the full drag torque
  (0.08–0.18 N·m) into a printed hole. A press fit alone can slip
  (judgement). Use a bond or a D-cut.
- **The idler is still on one bearing.** The pin does not add radial
  support, because the clutch carries no radial load.
- **Three motor screws** instead of four (judgement: sufficient for this
  motor torque).
- **A spring counterbalance** that pulls up would need a lock in the up
  direction too (earlier note).

## Rig test plan

Use unit 1 (17HS4401) on `bench1`. Refer to
[RIG_GUIDE.md](../../RIG_GUIDE.md) for the commands. Put the soft pad
under the container before each test. Find the sign of `move` that
lowers the load on your rig before the first test.

1. **Baseline without the brake.** Hang 1.5 kg. Send `weight 1.5`.
   Send `release`. Read `angle` in `status` for 60 s. This makes the
   limit of issue #42 (between 1.08 and 2.00 kg) narrower.
2. **Direction check.** Install the brake with the blind setting (about
   18 N of preload). Send `release`. Lift the container by hand: the
   output must turn freely. Pull it down by hand: the output must be
   stiff. If not, turn the carrier upside down.
3. **Static hold.** Hang 1.08, 2.00 and 3.00 kg. For each load, send
   `weight <kg>`, then `release`. Read `angle` for 10 minutes. The brake
   passes if the angle stays in the backlash band (approximately 9
   counts).
4. **Slip load.** Increase the load in steps of 0.5 kg until it slips.
   Record the slip load. Drag at the idler ≈ (slip load × 9.81 ×
   0.017 − 0.18) ÷ 5 (judgement: 0.18 N·m is the gearbox hold). Add
   shims until the slip load is more than 1.5 × the blind load.
5. **4.58 kg hold.** Increase the preload to approximately 40 N. Repeat
   step 3 at 4.58 kg.
6. **Cost in the down move.** Hang only 0.25 kg (the bottom bar). Send
   `weight 0.25`. Do down moves of 24 000 microsteps at 300, 150, 100,
   60 and 40 µs. Record the fastest speed with no `loss` record. Compare
   `SG_RESULT` in `status` with and without the brake.
7. **No cost in the up move.** Hang 4.58 kg. Do up moves at the same
   speeds. The result must be the same as without the brake.
8. **Backlash.** Send `backlash` with and without the brake. The brake
   must not add a dead angle in the lowering direction.
9. **Heat and drift.** Do 20 full down and up moves at 60 µs with
   2.0 kg. Read the motor temperature (DS18B20) in the records. Measure
   the temperature of the motor mount with a contact thermometer. Then
   do step 4 again. A lower slip load shows a drift of the friction.
10. **Power cut.** With 2.0 kg, disconnect the 24 V supply during a
    down move at 300 µs. After the reconnection, read `angle`. The load
    must stop within a small angle.

## Open points

- The motor shaft length of the installed 17HS4401 is not known.
  Measure it from the motor face.
- The friction coefficient and the wear of the friction pair are not
  known. The rig must set the preload.
- The overrun drag of the clutch is not published.
- This research could not read the medias page of `HF0812-KF-R-A-L564`
  (the distributor page refused the access).
- The hardness, the case depth and the roughness of a linear shaft must
  come from its data sheet.
- The roll diameter of the blinds near the tube end is not known.

## Sources

- Schaeffler medias, [`HF0812-L564` product page](https://medias-at.schaeffler.com/en/produit/rotary/roulements-et-paliers-lisses/roues-libres/roue-libre-sans-palier-radial/hf0812-l564/p/407312)
  (Fw, D, C, Md per 3.15 N·m, nGW 17 000, nGA 12 000, −10 to +70 °C,
  lubricant L564, smooth outer surface, steel springs).
- Schaeffler medias, [`HF0812-KF-L564` product page](https://medias-at.schaeffler.com/en/商品/rotary/転がり軸受、滑り軸受/ローラークラッチ/シェル型ワンウェイ・クラッチ（ベアリングなし）/hf0812-kf-l564/p/407368)
  (plastic springs, 8 × 12 × 12, 3.15 N·m; read from the search
  summary).
- Schaeffler medias, [`HF0612-L564` product page](https://medias-at.schaeffler.com/en/产品/rotary/滾動軸承和滑動軸承/滾子離合器/無軸承的套筒飛輪/hf0612-l564/p/407310)
  (nGW 23 000, nGA 13 000; read from the search summary).
- Schaeffler medias, [`HF0306-KF-R-L564` product page](https://medias-at.schaeffler.com/en/product/rotary/rolling-and-plain-bearings/roller-clutches/drawn-cup-roller-clutch-without-bearing-arrangement/hf0306-kf-r-l564/p/407359)
  (plastic springs and knurled outer ring).
- Schaeffler medias, [Drawn cup roller clutches, design and safety guidelines](https://medias-at.schaeffler.com/en/drawn-cup-roller-clutches)
  (suffixes KF, R, RR; shaft 670–840 HV, CHD ≥ 0.3 mm, h5/h6/h8, IT3,
  Ra 0.4; housing N6/R6/N7/R7, plastic housing with R and D 0/−0.05;
  "Transmission of torque requires a rigid housing"; mounting mandrel;
  the arrow; radial load; grease; the HF0612 example with Md per
  1.76 N·m).
- [ABF listing `HF0812-KF-R-A-L564`](https://www.abf.store/s/en/bearings/HF0812-KF-R-A-L564-INA/933891)
  and [`HF0612-KF-R-A-L564`](https://www.abf.store/s/en/bearings/HF0612-KF-R-A-L564-INA/933885)
  (distributor; the part numbers and the Schaeffler description, read
  from the search summary; the page refused the access).
- [RS Components, INA `HF0812-L564`](https://uk.rs-online.com/web/p/sprag-clutch-bearings/1371784)
  (distributor).
- [Rubix, INA `IR5X8X12-XL` inner ring](https://uk.rubix.com/en/inner-ring/p-G1156019633)
  and [SKF IR 5X8X12, Acorn](https://www.acorn-ind.co.uk/p/skf/needle-roller-bearing-components/ir5x8x12-skf)
  (distributors; 5 × 8 × 12 mm).
- [RS Components, SKF W 628/7-2Z](https://uk.rs-online.com/web/p/ball-bearings/0463466)
  and [Rubix, SKF W 628/7-2Z](https://uk.rubix.com/en/deep-groove-ball-bearing/p-G1321008359)
  (7 × 14 × 5 mm).
- [RS Components, SKF 628/8-2Z](https://uk.rs-online.com/web/p/ball-bearings/2078238)
  (8 mm bore, 16 mm outer diameter).
- [HANPOSE 17HS4401S listing, openelab](https://openelab.io/products/hanpose-nema17-42mm-12v-stepper)
  (shaft 25 ± 1 mm) and
  [Olimex SM-17HS4401, DigiKey](https://www.digikey.ca/en/products/detail/olimex-ltd/SM-17HS4401/25823679)
  (shaft 22 mm). Secondary sources; read from the search summary.
- [US 3,825,100 A, "Hoist with constant pressure one way brake", Eaton Corp., 1974](https://patents.google.com/patent/US3825100A/en)
  (quotes from the earlier note).
- [US 4,156,521, "Hoist with load brake having release mechanism therefor"](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/4156521).
- This repository: `hardware/gearbox/blinds-gearbox-assembly.step` and
  `hardware/gearbox/stl/gear-housing-lid-left.stl` (all the geometry
  values; read with OpenCascade 7 and trimesh),
  [hardware/gearbox/README.md](../../hardware/gearbox/README.md),
  [RIG_GUIDE.md](../../RIG_GUIDE.md),
  [2026-12-13-gearbox-hold-lock.md](2026-12-13-gearbox-hold-lock.md),
  [2026-11-21-speed-limit.md](2026-11-21-speed-limit.md), GitHub issue
  #42.
