# Research: a load brake in the end of the roller tube

Researched on 2026-12-13. Ticket: GitHub issue #42. This document is a
variant of [2026-12-13-load-brake-fit.md](2026-12-13-load-brake-fit.md).
That note put a one-way load brake on the idler axis, below the floor.
The owner rejected it: its Ø25 boss goes out of the motor mount to
x ≈ 23.5, into the zone where the fabric winds onto the 32 mm tube. The
space inside the end of the tube never has fabric. Thus this variant
puts the brake inside the tube end, at the output, in the space of the
shaft attachment.

The reaction member is a stationary core that is fixed to the housing
and that goes into the tube end. The chain control units of commercial
roller blinds use this layout. This document compares two sub-variants:

- **(a)** Option 2 of
  [2026-12-13-gearbox-hold-lock.md](2026-12-13-gearbox-hold-lock.md) at
  the output: a one-way roller clutch on the stationary core and a
  friction drag to the turning shaft attachment.
- **(b)** Option 1 of that note at the output: a wrap-spring no-back
  clutch. The driven gear drives the input lugs. The shaft attachment is
  the output. The spring grips the stationary core.

The sources are the Schaeffler (INA) medias pages, the General Clutch
patents, the Louvolite System 32 technical specification, and the
exported CAD of this repository. This research read the geometry from
`hardware/gearbox/blinds-gearbox-assembly.step` and the STL files with
OpenCascade and trimesh. It did not open Fusion. Each claim has a
source. An item without a primary source has the mark **(judgement)**.

## Answer

**Use sub-variant (a): a drawn cup roller clutch and a friction drag
inside the shaft attachment, on a steel core that comes from the lid.**
A hardened Ø8 steel rod is fixed in a new boss on the lid. It goes down
through a bore in the driven gear, into the shaft attachment. The shaft
attachment becomes a cup. In the cup, an `HF0812-KF-R` clutch on the rod
holds a printed carrier. A wave spring clamps the carrier between two
steel washers that turn with the cup. Refer to
[Recommended design](#recommended-design-sub-variant-a).

**Nothing grows.** The housing does not change. The motor mount does
not change. All the new parts are inside the shaft attachment (Ø21 cavity
in the Ø28.6 spigot, z −23.1 to −5.1), inside the driven gear, or inside
the lid boss. The rod ends 0.6 mm below the outer face of the lid.

**Why (a) and not (b) (judgement):**

1. In (a), the shaft attachment stays fixed to the driven gear. The
   kinematics, the backlash and the lost-step check of the rig do not
   change. In (b), the shaft attachment must turn on the core, separate
   from the gear, through a dead angle at each reversal.
2. All the parts of (a) are catalogue parts with published data. The
   spring of (b) is a custom part. No commercial unit publishes its core
   size, its capacity or its dead angle.
3. The tang stress of (b) is near the limit of music wire at the rig
   load on a small core (refer to [Sub-variant (b)](#sub-variant-b-wrap-spring-no-back-clutch)).
4. US 4,372,432 says that the clutch can disengage and give a "jerky"
   motion when the shade weight moves the spring. A stepper input that
   is a stiff position source can make this worse (judgement).

Sub-variant (b) has two true advantages: it holds in the two directions,
and it costs almost no motor torque. Keep it as the second choice, if
the friction of (a) drifts on the rig.

**Key numbers (judgement, from the load table of the earlier note):**

| Item | Value |
|---|---|
| Back-drive torque at the output: 485 g/m² blind, rig at 4.58 kg | 0.35 N·m, 0.76 N·m |
| Drag setting at the output: blind, rig at 4.58 kg | 0.40 N·m, 0.90 N·m |
| Total hold with the gearbox hold (0.18 N·m): blind, rig | 0.58 N·m (1.65 × load), 1.08 N·m (1.4 × load) |
| Spring force for the drag (μ 0.3, two faces, mean radius 8.1 mm) | 82 N (blind), 185 N (rig) |
| Permissible torque of `HF0812` (Schaeffler) | 3.15 N·m: a margin of 7.9 (blind) or 3.5 (rig) |
| Clutch speed in overrun (outer ring turns, rod stops) | 42 rpm (blind, 60 µs), 63 rpm (rig, 40 µs): 0.5 % of nGA 12 000 rpm |
| Motor torque for the drag, worst case (blind fully up, down move) | 0.030 N·m, 16 % of the modeled 0.19 N·m |
| The same at the rig setting | 0.072 N·m, 38 % |
| Heat for one full down move (18 output turns) | 45 J (blind), 102 J (rig); 1–1.7 W during the move |
| Static torque in the rod and the lid joint at rest | Equal to the load torque: 0.35 N·m maximum on the blind |

**The costs of this location:**

1. **The drag is at the output.** It is 5 × larger than at the idler.
   Thus the spring force is approximately 4.5 × the spring force of the
   idler design (82 N against 18 N). The motor cost is the same, because
   the energy is the same.
2. **The driven gear, the shaft attachment and the lid change.** The
   driven gear gets a through bore and a new top bearing (`6801-2Z`).
   The two screws move to 7 mm from the axis and go in from the tube
   side. The lid pin becomes a Ø12 boss that holds the rod.
3. **The rod-to-lid joint is the weak point.** It holds the load torque
   in a printed boss for a long time. Refer to [Risks](#risks).

**Advantage over the idler design:** the brake is between the tube and
the housing. At rest, the load torque goes from the tube through the
brake and the rod into the lid. It does not go through the printed
gears (judgement: the gear backlash and the lock angle of the clutch
share the first part of the load).

## The real geometry at the output

### Method

The STEP has 25 solids. The lid comes from
`stl/gear-housing-lid-left.stl`. The lid STL is in its own coordinates:
housing x = −(lid x), housing y = lid y + 80, housing z = 13.5 − lid z.
The coordinates below are the assembly coordinates of the STEP, in mm.
The output axis is at (0, 0). +z points from the tube side to the lid.

### Parts on the output axis

| Part | z from | z to | Data |
|---|---|---|---|
| Shaft attachment, spigot | −23.1 | −3.1 | Base Ø28.6, eight small ribs to Ø29.6, one flat at 90° (r 12.0, from 70° to 111°) for the tube fin. **Solid**, with two Ø2.8 holes at (±5, 0) |
| Shaft attachment, flange | −3.1 | −2.25 | Ø31.5. The tube end stops at z −3.1 |
| Shaft attachment, top | −3.6 | −0.5 | Ø19.9 recess for the gear hub, with a 3 mm key bar along y. Ø23 boss to z −0.5 on the inner ring of the 61804 |
| Housing floor at the output | −2.0 | 0.0 | Opening Ø32.2. A lip to r 15.0 under the outer ring of the 61804. Seat wall r 16.1–16.9 to z 6.5 |
| Output bearing 61804 | −0.5 | 6.5 | 20 × 32 × 7 |
| Driven gear hub | −3.5 | 6.5 | Ø19.9, **solid on the axis**. Two holes at (±5, 0): Ø3.5 from z −3.5 to 1.0, Ø6 counterbore from z 1.0 to 13.0 (the screws go in from the top) |
| Driven gear disc and teeth | 7.0 | 13.0 | Solid disc, teeth root Ø57.5, tip Ø62 |
| Top bearing 628/7 | 8.0 | 13.0 | In a Ø14.1 recess of the gear, relief Ø13.1 at z 7.5–8.0 |
| Lid pin | 8.0 | 13.5 | Printed Ø7, with a 0.5 mm collar at the inner ring. Lid plate 13.5 to 15.1 |

### The tube

The Louvolite System 32 tube is 32 mm outside, with a wall thickness of
1.05 mm, one fabric locating slot and a 4 mm strengthening fin (Louvolite
technical specification). Thus the bore is approximately Ø29.9. The
spigot (Ø28.6, ribs to Ø29.6) fits this bore. The flat at 90° clears the
fin (judgement). The spigot outside does not change in this design.

### Where a stationary core can come from

The turning parts form a closed ring around the axis: the gear hub
(r < 9.95), the top of the shaft attachment (r < 15.75, z −3.1 to −0.5)
and the spigot. A stationary part that comes from the housing floor
(r > 15) must cross this ring to get to the axis. A continuous rotation
makes this impossible (judgement). The only two paths are:

| Path | Result |
|---|---|
| **From the lid, down the axis through a bore in the driven gear** | Possible. The lid pin is already on the axis. The hub is Ø19.9 in the 20 mm bore of the 61804. A Ø8.4 bore leaves a 5.75 mm wall |
| From the floor, as a stationary sleeve, with a drive shaft through the sleeve and a tube cup driven from the far end | This is the topology of the commercial control units. Here it needs a new output stage: a steel shaft, a new output bearing, and a stationary flange in the 1.1 mm gap between the floor (z −2.0) and the tube end (z −3.1). Not recommended |

**The bore limit of the driven gear.** The 61804 bore (20 mm) sets the
hub at Ø19.9. The present screws at r 5 (Ø3.5 hole, from r 3.25 to
6.75) block any bore larger than Ø6. Thus the screws must move. With
M2.5 screws at r 7 (Ø2.2 tap hole, r 5.9 to 8.1), an Ø8.4 bore leaves a
1.7 mm wall to the bore and a 1.85 mm wall to the hub outside
(judgement: sufficient for a printed hub that the 61804 supports). The
largest bore with these screws is approximately Ø10.

**The screws cannot go in from the top any more.** The new top bearing
(`6801-2Z`, Ø21) covers r 7 at z 8 to 13. A counterbore for an M2.5 head
at r 7 also leaves only 0.3 mm to the rod bore. Thus the screws go in
from the tube side, through the top plate of the shaft attachment, into
the hub.

## The clutch for sub-variant (a)

### Data (Schaeffler medias)

| Item | `HF0812` (product page, earlier note) | `HFL0822-KF-L564` (product page) |
|---|---|---|
| Fw × D × C | 8 × 12 × 12 mm | 8 × 12 × 22 mm |
| Md per | 3.15 N·m | 3.15 N·m |
| nGW, shaft turns | 17 000 rpm | 17 000 rpm |
| nGA, outer ring turns | 12 000 rpm | 12 000 rpm |
| Radial load | None. "HF clutches transmit torque only" | Cr 3650 N, C0r 3950 N (integrated bearing) |
| Temperature | −10 to +70 °C | −10 to +70 °C |
| Mass | 3.5 g | 6.22 g |

The `HFL0822` carries a radial load, but it is 22 mm wide. The cavity
in the shaft attachment has 18 mm for the full stack. Thus use the
`HF0812`, and let the carrier float (refer to
[How the parts work](#how-the-parts-work)).

The earlier note gives the rest of the Schaeffler requirements: the `R`
suffix (knurled outer ring) for a plastic housing with a bore of
D 0/−0.05; the raceway at 670–840 HV, CHD ≥ 0.3 mm, Ra ≤ 0.4 µm, h8 for
the `KF` plastic springs; the arrow on the end face; and the mounting
mandrel. The listed part for a printed carrier is `HF0812-KF-R-A-L564`.
This research did not read its medias page.

### Which ring turns

The rod is stationary. In the up move, the carrier turns with the cup,
and the clutch overruns with its outer ring turning. Thus nGA applies:
63 rpm against 12 000 rpm. Schaeffler says that with a turning outer
ring, the centrifugal force can lift the rollers off the shaft at high
speed. At 63 rpm this has no effect (judgement).

## The torque, the speed and the heat at the output

### The drag setting

- The drag alone must hold the heaviest load. The gearbox hold
  (0.18 N·m) is an additional margin. Do not use it to size the drag
  (earlier note).
- **Blind:** 0.40 N·m. With the gearbox hold, 0.58 N·m, or 1.65 × the
  0.35 N·m load.
- **Rig at 4.58 kg:** 0.90 N·m. With the gearbox hold, 1.08 N·m, or
  1.4 × the 0.76 N·m load.

### The spring force

T = μ × F × r × n, with n = 2 faces. The friction annulus is Ø12.5 to
Ø20 (the carrier around the clutch), thus the mean radius is
approximately 8.1 mm. With μ ≈ 0.3 (judgement):

| Drag at the output | Spring force |
|---|---|
| 0.40 N·m (blind) | approximately 82 N |
| 0.90 N·m (rig, 4.58 kg) | approximately 185 N |

The spring force is a closed loop inside the turning cup: the top plate,
the cup wall and the retaining plate. It puts no axial load on the
bearings or on the rod (judgement). The cup wall is approximately
300 mm² in section, thus the stress is below 1 MPa. The friction
coefficient is not known. Set the drag on the rig with weights.

### The cost to the motor

- **Up move:** the clutch overruns. The carrier turns with the cup. The
  friction faces do not slip. The motor sees only the overrun drag of
  the clutch. Schaeffler calls it low and gives no number.
- **Down move:** the motor supplies the drag minus the load. The worst
  case is the blind fully up (only the 0.25 kg bottom bar, approximately
  0.04 N·m at the output). Motor torque = (0.40 − 0.04) ÷ 15 ÷ 0.8 =
  0.030 N·m. This is 16 % of the modeled 0.19 N·m pull-out torque at
  625 rpm (judgement; 0.8 is the gearbox efficiency of the earlier
  note).
- At the rig setting (0.90 N·m): (0.90 − 0.04) ÷ 15 ÷ 0.8 = 0.072 N·m,
  or 38 %. At 40 µs the pull-out torque is lower than at 60 µs. Thus
  test the down move at the rig setting with care.
- These values agree with the idler design (0.027 N·m), because the
  energy of the drag does not change with the location.

### The heat

- E = drag torque × 2π × output turns. A 2.0 m drop is approximately 18
  output turns (earlier note).
- Blind: 0.40 × 2π × 18 ≈ 45 J for each full down move. At 60 µs
  (approximately 26 s), 1.7 W. At a travel time of 47 s, 1.0 W.
- Rig setting: approximately 102 J for each full down move.
- The steel parts (rod 14 g, clutch 3.5 g, washers 2 g) take
  approximately 19 g × 0.46 J/(g·K). Thus the temperature increases by
  approximately 5 K for each full move (blind) or 12 K (rig), if all the
  heat stays in the steel (judgement). The aluminium tube around the
  cup removes heat. The brake is 25 mm or more from the motor face. Thus
  this location is cooler than the idler pocket (judgement).

## Recommended design: sub-variant (a)

### Principle

This is the Eaton arrangement of US 3,825,100, with the parts in a
different order. The clutch connects the carrier to the stationary rod
in the lowering direction. In the lifting direction, the clutch
overruns and the carrier turns with the cup. The friction faces slip
only in the lowering direction, when the motor drives the load down
(judgement).

### Parts

| Qty | Part | Notes |
|---|---|---|
| 1 | Drawn cup roller clutch `HF0812-KF-R` (listed as `HF0812-KF-R-A-L564`) | Knurled outer ring for a printed carrier. Plastic springs: the rod can be h8 |
| 1 | Hardened Ø8 rod, 36 mm long | Induction-hardened, ground linear shaft, h6. Two wrench flats, 6.5 mm across, 7 mm long at the top end (judgement: a configurable catalogue option; check the data sheet for 670–840 HV and CHD ≥ 0.3 mm) |
| 1 | Bearing `6801-2Z` (12 × 21 × 5) | Replaces the top 628/7. It runs on the new Ø12 lid boss (judgement: a standard size; check the supplier) |
| 1 | Printed carrier, Ø20 × 12 mm | Bore Ø12 0/−0.05 for the knurled clutch. Flat friction faces on the two ends. Symmetric. PETG or ASA (judgement) |
| 2 | Steel washers, Ø9.5 × Ø20.5 × 0.5 mm, with two tabs | The tabs engage two slots in the cup wall. Thus the washers turn with the cup. The carrier slips between them |
| 1 | Wave spring, approximately Ø12 × Ø20 mm, 80–190 N at approximately 1.5 mm working height | Sets the drag. Select from a data sheet. A small stack of disc springs is an alternative (judgement) |
| — | Shims, Ø9.5 × Ø20.5 × 0.1 mm | Adjust the preload |
| 1 | Printed retaining plate, Ø20.8 × 2 mm, with an Ø8.4 hole | Closes the cup. It also centres the bottom end of the cup on the rod |
| 2 | M2 × 6 countersunk screws | Hold the retaining plate through the cup wall at 0° and 180°. The heads must be flush, because the tube goes over them |
| 2 | M2.5 × 10 screws (for plastic) | Hold the shaft attachment to the gear hub, from the tube side |
| — | Retaining compound or epoxy | For the rod in the lid boss |

### How the parts work

1. The rod is fixed in the lid boss. It goes down through the `6801` on
   the boss, through the Ø8.4 bore of the driven gear and through the
   Ø9 hole of the top plate of the shaft attachment. It ends in the hole
   of the retaining plate.
2. The clutch is in the carrier. The carrier sits on the rod. It has
   0.5 mm radial clearance in the Ø21 cavity. Thus the rod centres the
   carrier, and the clutch gets no radial load (Schaeffler rule).
3. The wave spring pushes the bottom washer, the carrier and the top
   washer against the ceiling of the cavity. The retaining plate takes
   the spring force.
4. **Up move:** the cup turns. The friction turns the carrier. The
   clutch overruns on the stationary rod.
5. **Down move:** the clutch locks the carrier to the rod. The cup and
   its two washers slip on the carrier against the drag.
6. **At rest:** the load torque goes from the tube to the cup, through
   the friction to the carrier, through the clutch to the rod, and
   through the lid boss to the lid and the housing.

**Direction.** The lowering direction depends on the hand of the
housing and on the roll direction of the fabric. The carrier is
symmetric. Turn the carrier upside down to reverse the lock direction.
Do not press the clutch out. The firmware setting Motor Reversed does
not change the lock direction, because gravity sets it (earlier note).

### Axial stack in the shaft attachment

| Item | Height (mm) | z top | z bottom |
|---|---|---|---|
| Top plate of the shaft attachment (solid; dogs above) | 4.6 | −0.5 | −5.1 |
| Top steel washer | 0.5 | −5.1 | −5.6 |
| Carrier with the clutch | 12.0 | −5.6 | −17.6 |
| Bottom steel washer | 0.5 | −17.6 | −18.1 |
| Wave spring, working | 1.5 | −18.1 | −19.6 |
| Shims, up to | 0.5 | −19.6 | −20.1 |
| Retaining plate | 2.0 | −20.1 | −22.1 |
| Free space to the end of the spigot | 1.0 | −22.1 | −23.1 |

The rod goes from z 14.5 (0.6 mm below the outer face of the lid) to
z −21.5. The clutch raceway on the rod is from z −5.6 to −17.6.

### Radial space in the shaft attachment

| Item | Radius (mm) |
|---|---|
| Rod | 4.0 |
| Clutch outer ring | 6.0 |
| Carrier, washers | 10.0, 10.25 |
| Cavity | 10.5 |
| Spigot at the tube-fin flat (70°–111°) | 12.0: a 1.5 mm wall |
| Spigot elsewhere | 14.3: a 3.8 mm wall. Two washer-tab slots, 2 mm wide and 1 mm deep, at 0° and 180° |

### CAD changes for each body

**`gear housing` (left and right hands): no change.** The motor mount
does not change.

**`Gear Housing Lid` (left and right hands):**

1. Delete the Ø7 pin and its 0.5 mm collar.
2. Add a boss Ø12 on the axis, from the inner face of the plate (z 13.5)
   to z 8.0. Add a collar Ø14 × 0.5 mm at its root, on the inner ring
   of the `6801`.
3. Cut a socket for the rod from the end of the boss to 0.6 mm below the
   outer face: Ø8.05 with two flats 6.55 mm across. This gives
   approximately 7 mm of engagement.
4. Add fillets at the root of the boss (judgement: R1 or more).

**`Driven Gear 60 teeth`:**

1. Delete the two Ø3.5 holes and the Ø6 counterbores at (±5, 0).
2. Cut a through bore Ø8.4 on the axis, from the hub end to the top
   recess.
3. Change the top recess from Ø14.1 to Ø21.1, z 8.0 to 13.0, for the
   `6801-2Z`. Change the relief at z 7.5 to 8.0 to approximately Ø19.
4. Shorten the hub: the hub ends at z −0.5 (the bottom of the 61804),
   not at z −3.5.
5. Cut two dog slots, 3 mm wide and 2.5 mm deep, at 90° and 270°, from
   the hub end. They replace the key slot.
6. Cut two Ø2.2 tap holes for M2.5, 8 mm deep, at (±7, 0), from the hub
   end.

**`Blinds Shaft Attachment`:**

1. Delete the Ø19.9 recess and the key bar. The top is now a solid
   plate from z −5.1 to −0.5. Keep the Ø23 boss on the inner ring.
2. Add two dogs, 2.9 mm wide and 2.4 mm high, at 90° and 270°, from
   r 4.5 to r 9.8, for the slots in the hub.
3. Cut a Ø9 hole on the axis through the top plate.
4. Cut two Ø2.9 holes at (±7, 0), with Ø5 × 2 mm counterbores from the
   cavity side.
5. Cut the cavity Ø21 from the open end (z −23.1) to z −5.1.
6. Cut two slots, 2 × 1 mm, full length, at 0° and 180° in the cavity
   wall, for the washer tabs.
7. Cut two countersunk M2 holes through the wall at 0° and 180°, at
   z −21.1, for the retaining plate. Make the heads flush with the Ø28.6
   surface.
8. Do not change the outside: the spigot, the ribs, the flat and the
   flange stay.

**New parts:** `Brake Carrier` (Ø20 × 12, bore Ø12 0/−0.05) and
`Brake Retaining Plate` (Ø20.8 × 2, Ø8.4 hole, two tapped holes for the
M2 screws).

**`Idler Gear`, `Driver Gear`:** no change.

### Envelope check

| Envelope | Result |
|---|---|
| Housing, x and y | No change |
| Motor mount (z −10 to −2) | No change |
| Lid outer face (z 15.1) | No change. The rod ends at z 14.5 |
| Tube zone (outside Ø28.6, z < −3.1) | No change. The new parts are inside r 10.5. The M2 heads are flush |
| Fabric zone near the tube end | No new part. The idler bulge of the earlier note is not necessary |

### Assembly sequence (judgement)

1. Press the clutch into the carrier with a mandrel. Note the arrow.
2. Bond the rod into the lid boss. Align the flats. Let the bond cure.
3. Install the `6801-2Z` on the lid boss.
4. Install the 61804 in the housing. Install the driven gear from the
   lid side.
5. From the tube side, put the shaft attachment on the hub. Engage the
   dogs. Install the two M2.5 screws from the cavity side. They clamp
   the inner ring of the 61804 between the gear and the Ø23 boss.
6. In the cavity, install the top washer, the carrier, the bottom
   washer, the wave spring, the shims and the retaining plate. Install
   the two M2 screws.
7. Install the idler and the driver gear as before.
8. Lower the lid. Guide the rod through the gear bore and into the
   clutch. Turn the shaft attachment slowly in the free direction while
   the rod goes in. Install the lid screws.
9. Turn the shaft attachment by hand. Make sure that the lowering
   direction is stiff and the lifting direction is free. If not, remove
   the retaining plate and turn the carrier upside down.
10. Install the tube on the spigot.

## Sub-variant (b): wrap-spring no-back clutch

### Principle (US 4,372,432 and US 5,375,643)

- "The core member 34 is held stationary to the bracket." The core
  material "is preferably a glass reinforced plastic which gives good
  wear". The spring is a "music wire spring". The inside diameter of the
  spring "is somewhat smaller than the outer diameter" of the core
  (US 4,372,432).
- The tangs "extend outwardly past the circumference of the spring
  turns". The driving member has a channel with two tang surfaces. The
  driven member has a rib between the tangs (US 4,372,432).
- In the lowering direction, the tang exerts "a braking force on
  rotation of the driven member". But: "If the weight of the shade can
  move the spring away from the tang-receiving surface, then the clutch
  will disengage", which gives a "jerky" motion (US 4,372,432).
- The design can "intentionally slip at a load smaller than that
  required to damage the spring tangs" (US 4,372,432).
- In US 5,375,643, the "Shaft 17, fixedly mounted onto bracket 3,
  remains stationary". The patent gives no core size, wire size, turn
  count, capacity or dead angle.
- Louvolite builds its System 32 control unit with a "stainless steel
  wrap spring clutch mechanism". Its "other parts" are "glass filled
  nylon 6", with an acetal sprocket. It has a "double spring option for
  use with heavy weight fabrics" (Louvolite technical specification).

### Layout in this gearbox (judgement)

- **Core:** the same Ø8 rod from the lid, with a hardened sleeve on it
  to make the core larger (for example Ø14–16). The sleeve is bonded to
  the rod.
- **Input:** the gear hub goes down through the 61804 as two arc lugs
  (r < 9.95), into the shaft attachment, around the spring.
- **Output:** the shaft attachment is no longer screwed to the gear. Its
  rib sits between the tangs. It needs its own radial support (a plain
  bore on the core) and its own axial retention (a clip on the rod).
- **Spring:** music wire, Ø1.2–1.5 mm, 6–8 turns, inside diameter 2–3 %
  below the core, tangs bent radially outward.

### Numbers (judgement)

| Item | Value |
|---|---|
| Hold | The load itself: 0.35 N·m (blind), 0.76 N·m (rig). No setting |
| Tang force, lug at r 7.5 mm | 47 N (blind), 101 N (rig) |
| Tang bending, Ø1.2 wire, 3 mm lever, rig | approximately 1800 MPa: above the safe limit for music wire |
| Tang bending, Ø1.5 wire, 3 mm lever, rig | approximately 920 MPa: acceptable |
| A larger core (Ø16) | Decreases the tang force by approximately 2 × (judgement) |
| Drag in the up move | The free grip of the spring. Not published. Probably 0.02–0.05 N·m at the output, or 1–2 % of the motor torque |
| Motor cost in the down move | Only the release force of the spring. Small |
| Dead angle at each reversal | The channel width minus the tang span. Not published. If 5–15° at the output: 330–1000 microsteps |
| Fabric movement in the dead angle, r 16 mm | 1.4–4.2 mm |

### Effects of the dead angle

- With a gravity load, the output rib always rests on the lower tang.
  At each reversal, the input travels the dead angle before the tube
  moves. Thus the position does not drift, but it has a hysteresis of
  one dead angle (judgement).
- The lost-step check of the rig has a default tolerance of 128
  microsteps (RIG_GUIDE.md). A dead angle of 330 or more microsteps
  gives a false `loss` record at each reversal (judgement). Increase
  `tolerance` or compensate in the rig firmware.
- `backlash` on the rig can measure the dead angle.

### Spring sources

| Source | For | Against |
|---|---|---|
| A commercial 32 mm control unit (Louvolite System 32, Rollease R series) | A proven spring, core and tang geometry. Life cycle tested ("10 year life cycle tested", Louvolite) | The core is glass-filled nylon 6 and locks into a bracket at the outer end. The core must take a new anchor: a steel "spear" or rod from the lid through the gear bore. The sprocket body sits where the gearbox is. Thus only the core, the spring and the tube adapter can be used. No manufacturer page gives the dimensions or the capacity. Buy one unit and measure it first |
| A custom spring | A size that fits this core | No catalogue data. A spring maker must make it. The capacity, the free drag and the life need tests |

## Comparison of the sub-variants

| Item | (a) Clutch and drag | (b) Wrap spring |
|---|---|---|
| Hold at idle and at a power cut | Lowering direction | Two directions |
| Motor cost, up move | Overrun drag only | Spring free grip, small |
| Motor cost, down move | 16 % (blind), 38 % (rig setting) | Small |
| Setting | Spring preload, shims | None |
| Drift | The friction changes with wear, temperature and humidity | Low (the patents use the exponential grip) |
| Dead angle | None added | 5–15° (not published) |
| Shaft attachment | Stays screwed to the gear | Turns separately. Needs its own support |
| Parts with published data | All (Schaeffler) | None for the spring |
| Rig lost-step check | No change | False losses at reversals |
| Lid joint torque at rest | The load torque | The load torque |
| Complexity | Medium | High |

## Risks

- **The rod-to-lid joint.** The rod holds the load torque (0.35 N·m on
  the blind) in a printed boss for a long time. With two flats and
  7 mm of engagement, the contact stress is approximately 8 MPa
  (judgement). PETG can creep at this stress. If the joint turns, the
  blind creeps down. Measure the angle of the lid boss on the rig after
  a long hold. Use a bond and the flats together. A steel insert in the
  lid is the next step if it creeps.
- **The friction changes** with wear, temperature, humidity and grease.
  A drag that is too low lets the blind creep (judgement).
- **The spring force is larger** than at the idler (82–185 N). Plastic
  creep in the carrier, the top plate and the retaining plate can
  decrease the preload. Use a spring with a low rate (judgement).
- **The thin wall at the tube-fin flat** is 1.5 mm. The spring force and
  the drag torque go through this wall. Print the shaft attachment in
  PETG or ASA with full walls (judgement).
- **The screws are smaller.** M2.5 at r 7 instead of the present screws
  at r 5. The dogs carry the torque. The screws only clamp the inner
  ring (judgement).
- **The hub has a bore.** The wall is 1.7 mm between the bore and the
  tap holes (judgement).
- **Temperature.** The clutch grease is limited to +70 °C. The location
  is far from the motor. Each full move adds approximately 5 K to the
  steel parts (judgement).
- **Clutch in a printed carrier.** Schaeffler gives no transmissible
  torque for plastic housings. The margin is 7.9 on the blind
  (judgement: sufficient).
- **A spring counterbalance** that pulls up would need a lock in the up
  direction too (earlier note). Only (b) does this.

## Rig test plan

Use unit 1 (17HS4401) on `bench1`. Refer to
[RIG_GUIDE.md](../../RIG_GUIDE.md) for the commands. Put the soft pad
under the container before each test. Find the sign of `move` that
lowers the load on your rig before the first test. The spool tube goes
on the shaft attachment as before. The AS5600 magnet is at the other
end of the spool tube, so the brake does not change it.

1. **Baseline without the brake.** Hang 1.5 kg. Send `weight 1.5`. Send
   `release`. Read `angle` in `status` for 60 s.
2. **Direction check.** Install the brake with the blind preload (about
   82 N). Send `release`. Lift the container by hand: the output must
   turn freely. Pull it down by hand: the output must be stiff. If not,
   turn the carrier upside down.
3. **Static hold.** Hang 1.08, 2.00 and 3.00 kg. For each load, send
   `weight <kg>`, then `release`. Read `angle` for 10 minutes. The brake
   passes if the angle stays in the backlash band (approximately 9
   counts).
4. **Slip load.** Increase the load in steps of 0.5 kg until it slips.
   Drag at the output ≈ slip load × 9.81 × 0.017 − 0.18 (judgement).
   Add shims until the slip load is more than 1.5 × the blind load.
5. **4.58 kg hold.** Increase the preload to approximately 185 N.
   Repeat step 3 at 4.58 kg.
6. **Cost in the down move.** Hang only 0.25 kg. Send `weight 0.25`. Do
   down moves of 24 000 microsteps at 300, 150, 100, 60 and 40 µs.
   Record the fastest speed with no `loss` record. Compare `SG_RESULT`
   in `status` with and without the brake.
7. **No cost in the up move.** Hang 3.00 kg. Do up moves at the same
   speeds. The result must be the same as without the brake.
8. **Backlash.** Send `backlash` with and without the brake. The brake
   must not add a dead angle.
9. **Creep of the lid joint.** Mark the lid boss and the rod top with a
   line (remove the lid cover layer for the test, or use a test lid
   with a through hole). Hang 3.00 kg. Send `release`. After 24 h, read
   `angle` and look at the mark.
10. **Heat and drift.** Do 20 full down and up moves at 60 µs with
    2.0 kg. Measure the temperature of the shaft attachment with a
    contact thermometer. Then do step 4 again. A lower slip load shows a
    drift of the friction.
11. **Power cut.** With 2.0 kg, disconnect the 24 V supply during a down
    move at 300 µs. After the reconnection, read `angle`. The load must
    stop within a small angle.

## Open points

- The friction coefficient and the wear of the friction pair are not
  known. The rig must set the preload.
- The creep of the rod-to-lid joint under a constant torque is not
  known.
- The medias page of `HF0812-KF-R-A-L564` was not read (earlier note).
  The overrun drag of the clutch is not published.
- The availability of a hardened Ø8 rod with wrench flats at one end is
  not checked against a data sheet.
- The `6801-2Z` size is from general knowledge, not from a data sheet
  read in this research.
- For (b): the core size, the spring, the capacity and the dead angle of
  a commercial 32 mm control unit are not published. This research could
  not read a Rollease data sheet.
- The present key slot of the driven gear: the STEP shows a 3 mm key
  bar in the recess of the shaft attachment and a slot in the hub end.
  The README describes the slot on the top face. Check this in Fusion
  before the change.

## Sources

- Schaeffler medias, [`HFL0822-KF-L564` product page](https://medias-at.schaeffler.com/en/product/rotary/rolling-and-plain-bearings/roller-clutches/drawn-cup-roller-clutch-with-bearing-arrangement/hfl0822-kf-l564/p/407425)
  (8 × 12 × 22, Md per 3.15 N·m, nGW 17 000, nGA 12 000, Cr 3650 N,
  C0r 3950 N, 6.22 g, −10 to +70 °C).
- Schaeffler medias, [`HF0812-L564` product page](https://medias-at.schaeffler.com/en/produit/rotary/roulements-et-paliers-lisses/roues-libres/roue-libre-sans-palier-radial/hf0812-l564/p/407312)
  (data quoted from the earlier note).
- Schaeffler medias, [Drawn cup roller clutches, design and safety guidelines](https://medias-at.schaeffler.com/en/drawn-cup-roller-clutches)
  ("HF clutches transmit torque only"; HFL with an integrated bearing;
  low overrunning friction, no number; centrifugal lift with a turning
  outer ring).
- [US 4,372,432 A, "Bi-directional clutch", General Clutch Corp., 1983](https://patents.google.com/patent/US4372432A/en).
- [US 5,375,643 A, "Spring clutch assembly with reduced radial bearing forces", General Clutch Corp. (now Rollease), 1994](https://patents.google.com/patent/US5375643A/en).
- [US 3,825,100 A, "Hoist with constant pressure one way brake", Eaton Corp., 1974](https://patents.google.com/patent/US3825100A/en)
  (quotes from the earlier note).
- [Louvolite System 32 technical specification](https://cdn.shopify.com/s/files/1/0682/5181/2124/files/Roller-System-32-Technical-Specification.pdf)
  (wrap spring clutch, glass filled nylon 6, acetal sprocket, double
  spring option, tube wall 1.05 mm, one fabric slot, 4 mm fin).
- [Rollease Acmeda R-Series, ARCAT listing](https://www.arcat.com/product/r-series-228303)
  (no numbers).
- This repository: `hardware/gearbox/blinds-gearbox-assembly.step` and
  `hardware/gearbox/stl/gear-housing-lid-left.stl` (all the geometry
  values; read with OpenCascade 7 and trimesh),
  [hardware/gearbox/README.md](../../hardware/gearbox/README.md),
  [RIG_GUIDE.md](../../RIG_GUIDE.md),
  [2026-12-13-gearbox-hold-lock.md](2026-12-13-gearbox-hold-lock.md),
  [2026-12-13-load-brake-fit.md](2026-12-13-load-brake-fit.md), GitHub
  issue #42.
