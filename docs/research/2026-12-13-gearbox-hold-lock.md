# Research: a lock that holds the blind when the motor has no current

Researched on 2026-12-13. Ticket: GitHub issue #42. The owner asked for
"a manual lock without having to energize the motor". This document
reads the request as a passive (mechanical) lock or brake. The lock
must hold the load at idle (driver disabled) and at a power cut. The
document also examines options that need a small quantity of power for
a separate device. It ranks the fully passive options first.

The sources are manufacturer catalogues and data sheets, patents, an
engineering magazine article, and the documents of this repository.
Each claim has a source. An item without a primary source has the mark
**(judgement)**.

## Answer

**The problem in numbers.** On the rig, unit 1 (17HS4401) held
0.18 N·m at the output with no current. It did not hold 0.33 N·m. Unit 2
(42HS60) did not hold 0.76 N·m (issue #42). A 2.07 m blind with a 2.0 m
drop needs approximately 0.17–0.35 N·m at the output when it is fully
down. Thus the heavier fabrics are above the hold limit of the gearbox.
Refer to [The load](#the-load).

**Ranked recommendations:**

1. **A wrap-spring no-back clutch at the output** (the clutch of a
   chain-operated roller blind). Fully passive. It holds in the two
   directions at idle and at a power cut. The blind industry uses it on
   32 mm tubes, and the patents show the principle. No firmware change.
   Buy a 32 mm blind control unit, or print the core and the tang parts
   around a bought steel spring.
2. **A one-way load brake (Weston principle)**: a drawn cup roller
   clutch (for example INA `HF0812`) and a fixed friction drag on the
   idler shaft. Fully passive and cheap. It costs torque only in the
   down move, where the load helps the motor. No firmware change.
3. **A bought reverse-input blocking clutch** (NTN torque diode `TDL28`,
   4.9 N·m; NSK Torque Gate `S28`, 0.9 N·m). Fully passive, the two
   directions. It is the correct device, but supply is the problem. NTN
   says "contact NTN Engineering". NSK shows a market launch in 2027.
4. **A spring counterbalance in the tube.** Passive. It decreases the
   net torque below the proven hold limit (0.18 N·m) at all positions.
   It needs a tension adjustment for each blind. Use it together with
   item 1 or 2, or alone on a light blind.
5. **A power-off brake on the motor** (for example a 42 mm brake,
   0.3 N·m, 24 VDC, 0.07 A). It holds at idle and at a power cut, but
   it needs power to release. It needs a GPIO, a MOSFET and a release
   pulse in the firmware before each move.
6. **A worm stage.** It is only statically self-locking. The gear
   suppliers say: do not trust it as a brake. It needs a new gearbox,
   and its efficiency is approximately 25–45 %.
7. **A solenoid pawl** on the gear teeth (power to unlock). It locks at
   a power cut, but a power cut in a move puts a shock load on printed
   teeth. Firmware must change.
8. **A symmetric friction drag.** Passive, but it costs torque in each
   move in the two directions, and the friction changes with wear and
   temperature.

**Not a lock:** the TMC2209 "passive braking" (coils shorted) needs UART
and VM. The datasheet says that it "will allow slow turning of the
motor when a continuous torque is applied". Refer to
[Other options](#other-options).

**Bench tests on the rig that confirm the best option** (details in
[Recommended bench tests](#recommended-bench-tests)):

1. Install the lock. Hang 1.08, 2.00, 3.00 and 4.58 kg. For each load,
   send `release` and read the AS5600 for 10 minutes. The lock passes
   if the angle stays in the backlash band.
2. Disconnect the 24 V supply during a hold and during a down move at
   300 µs. The load must stop and stay.
3. Do the speed sweep with the lost-step check, with and without the
   lock. The difference shows the torque cost of the lock.

## The load

### On the rig

The rig hangs a container on a cord on a spool. The effective spool
diameter is 34 mm (issue #42). Torque = mass × 9.81 m/s² × 0.017 m.

| Unit | Load | Output torque | Result with no current (issue #42) |
|---|---|---|---|
| 1 (17HS4401) | 1.08 kg | 0.18 N·m | Held for 60 s |
| 1 (17HS4401) | 2.00 kg | 0.33 N·m | Dropped 20–35 cm in approximately 2 s |
| 2 (42HS60) | 4.58 kg | 0.76 N·m | Fell to the floor |

Thus the hold limit of unit 1 is between 0.18 and 0.33 N·m at the
output. The hold comes from the detent torque of the motor and the
friction of the gear train (judgement).

### On a blind

The fabric weight of the blinds is not known. This table uses the
fabric classes of the Louvolite System 32 technical specification (up
to 200, 200–320 and 320–485 g/m²; this research did not read the
weight table of that document). The assumptions are a 2.07 × 2.0 m
blind, the 250 g bottom bar, and the full load at the tube radius of
16 mm (judgement). The largest torque occurs when the blind is fully
down, because then all the fabric hangs and the roll radius is
smallest (judgement).

| Fabric | Fabric mass | Total hanging mass | Output torque | At the motor, ÷ 15 | At the motor, ÷ 15 ÷ 0.8 |
|---|---|---|---|---|---|
| 200 g/m² | 0.83 kg | 1.08 kg | 0.17 N·m | 0.011 N·m | 0.014 N·m |
| 320 g/m² | 1.32 kg | 1.57 kg | 0.25 N·m | 0.017 N·m | 0.021 N·m |
| 485 g/m² | 2.01 kg | 2.26 kg | 0.35 N·m | 0.024 N·m | 0.030 N·m |
| Rig, unit 2 test | — | 4.58 kg | 0.76 N·m | 0.051 N·m | 0.063 N·m |

The column "÷ 15 ÷ 0.8" assumes 80 % gearbox efficiency
([2026-11-21-speed-limit.md](2026-11-21-speed-limit.md#speed-table)).
It is a conservative value to size a lock on the motor shaft. When the
load drives the gearbox backwards, the friction decreases the torque
that gets to the motor. Thus the true value is below the "÷ 15" column
(judgement).

**The motor has a large torque margin.** The modeled pull-out torque of
the 17HS4401 at 625 rpm (60 µs) is approximately 0.19 N·m at the motor
([2026-11-21-speed-limit.md](2026-11-21-speed-limit.md#speed-table)).
The heaviest blind in the table needs 0.030 N·m at the motor. Thus a
lock that costs 0.03–0.05 N·m at the motor is possible (judgement; the
torque values are a model).

## Option 1: a wrap-spring no-back clutch (the roller blind clutch)

### Principle

US 4,372,432 (General Clutch Corp., 1983) gives the principle. A
stationary core is fixed to the bracket. A spring with an inner
diameter smaller than the core "normally 'grips'" the core. The spring
has two tangs. The driven member (the roller) has a rib. The driving
member (the chain pulley) has a channel. A torque from the roller
pushes a tang so that the spring wraps tighter on the core: "the
application of a direct torque to the driven member does not result in
its turning". The input pushes a tang so that the spring opens and
turns. The patent says: "a typical application for such a
bi-directional clutch is for use with window shades", and "there is no
possibility of shade run-away".

US 5,375,643 (General Clutch Corp., now Rollease, filed 1992) is a later
version with two or more springs. It puts the tangs symmetrically
around the shaft, so that the radial bearing forces decrease. It says
that "The weight of the portion 73 of the shade that hangs from the
roller produces the torque that the clutch must support."

The torque that a wrap spring can hold increases exponentially with
the number of turns and the friction coefficient. US 4,433,765 (General
Clutch Corp.) says this, and refers to Kaplan and Marshall, *Machine
Design*, 19 April 1956, for the design equations.

### Commercial units for a 32 mm tube

- The Louvolite System 32 uses a 32 mm aluminium tube and a "universal
  side control operating unit featuring stainless steel wrap spring
  clutch mechanism". It has a "Double spring option for use with heavy
  weight fabrics". Louvolite says that all its systems are "10 year
  life cycle tested" (Louvolite System 32 technical specification).
- Retailer data (not a manufacturer data sheet): Rollease R16, 16 lb in
  a 1.5 in tube. Rollease R8, 9 lb on a 1 in tube. If the rating is a
  hanging weight at the tube radius, the R16 holds approximately
  71 N × 0.019 m = 1.4 N·m (judgement).

### Fit in this design

- The clutch must go **between the gearbox output and the tube**. The
  core attaches to the housing. The driven gear (60 T) drives the input
  (the part that the chain sprocket drives). The clutch output drives
  the tube (judgement).
- A commercial control end has a sprocket, a core that locks into a
  bracket, and an output that fits the tube. A printed adapter can
  replace the chain and connect the driven gear to the sprocket
  (judgement). Measure a real unit first.
- A printed version is possible. Print the core, the input and the
  output parts. Buy the spring (a music-wire or stainless spring with
  two tangs). A printed spring is not practical, because the clutch
  depends on spring interference and a hard, smooth core (judgement).
  Grease the core. The patents use a metal or a hard plastic core.

### Behavior

| Item | Result |
|---|---|
| At idle | Holds in the two directions. No power. |
| At a power cut | Holds. A power cut in a move: the load stops the spring at once. |
| Torque cost, up move | The spring drag on the core is added to the load (judgement). |
| Torque cost, down move | The input must only open the spring. The load supplies the rest. The clutch brakes the load (US 4,372,432: "the tang 50 exerting a braking force"). |
| Speed | The blind clutch is made for a hand chain. A test at 42 rpm output is necessary (judgement). |
| Noise | Low. Spring friction on a greased core (judgement). |
| Backlash | The tang gaps add a small dead angle at each reversal (judgement). The AS5600 on the rig can measure it. |
| Firmware | No change. Optional: measure the new dead angle at a reversal. |

## Option 2: a one-way load brake (Weston principle)

### Principle

Hoists use this brake. Weston-type load brakes hold "a load during
relaxation of the input force" (US 4,156,521). The Eaton patent
US 3,825,100 (1974) is the simplest form. An overrunning clutch on the
motor shaft "rotates a load brake disc when the motor shaft rotates in
load lowering direction". Springs give "constant braking pressure" on
the disc. The rollers release "when shaft 13 rotates in load lifting
direction". In the down move, "the motor M will rotate the brake disc
in slip friction relation to the plates while operating to lower a
load."

### Application to this gearbox

- Put a drawn cup roller clutch on one shaft of the gear train. Its
  outer ring turns a friction ring. A spring or a screw presses a fixed
  pad on the friction ring (judgement).
- The INA `HF0812` has an 8 mm shaft, a 12 mm outer diameter and a
  12 mm width. Its permissible torque is 3.15 N·m. Its limiting speed is
  17 000 rpm for a turning shaft (Schaeffler product page). The idler
  bearings are 628/7 (8 mm bore) (hardware/gearbox/README.md). Thus an
  8 mm shaft at the idler is a possible location (judgement). The shaft
  must be hard and ground for a roller clutch (judgement; Schaeffler
  gives no shaft data on the product page).
- Location and needed drag: at the idler (ratio 3 from the motor), the
  back-drive torque is approximately output ÷ 5. For 0.35 N·m at the
  output, this is 0.07 N·m. Set the drag to 1.5–2 × this value
  (judgement).

### Behavior

| Item | Result |
|---|---|
| At idle | Holds the down direction. Up has no load, so no lock is necessary in that direction. |
| At a power cut | Holds. |
| Torque cost, up move | None (the clutch overruns). |
| Torque cost, down move | Drag minus load torque. The worst case is at the top, where the load is smallest: the motor then supplies almost all the drag. With a drag of 1.5 × 0.03 N·m at the motor, this is approximately 0.045 N·m, or 24 % of the modeled 0.19 N·m (judgement). |
| Speed | No limit from the clutch at 42–210 rpm. |
| Noise | Low, but a dry pad can squeal (judgement). Grease or felt can change the friction. |
| Risk | The friction changes with wear, temperature and humidity. A drag that is too low lets the blind creep (judgement). A spring counterbalance that pushes up would need a lock in the up direction too. |
| Firmware | No change. |

## Option 3: a bought reverse-input blocking clutch

### NTN torque diode

NTN catalogue CAT. NO. 2900 (Clutches), Section 3:

- "If the input shaft is rotated, the output shaft also rotates. The
  output shaft cannot cause the input shaft to rotate."
- The lock type `TDL`: "When the output shaft is rotated, the output
  side is locked and movement is not transmitted to the input shaft."
  "Unless there is drive from the input shaft, the roller locks the
  output shaft in both forward and reverse."
- `TDL28`: allowed load torque 4.9 N·m. The drawing shows a Ø47.3 mm
  flange, a Ø30 mm body and a Ø6 mm two-flat input shaft. NTN lists
  "drop-off preventing mechanism, geared motors" as uses.
- The catalogue says: "When considering an application that uses a
  torque diode, contact NTN Engineering for technical assistance."
- The free type `TDF18` (4.9 N·m) lets the output turn freely. It does
  not hold a load. Do not use it.

### NSK Torque Gate Clutch

The NSK concept sheet says: "Transmits input torque. Locks against
reverse drive." It has "Zero power consumption when locked" and "Low
backlash during position holding". The `S28` is 28 × 28 × 30 mm, with a
Ø5 mm bore input and a Ø5 mm shaft output. Its allowable input torque
and its allowable backstop torque are 0.9 N·m. The sheet says "Market
Launch in 2027". The `S42` and `S60` are "in development".

### Origin (Japan)

Origin sells reverse-input cutoff clutches (TW type) and locking
clutches. This research could not read the torque tables (the catalogue
server refused the access).

### Fit and behavior

- **On the motor shaft:** the needed hold torque is small (0.03–0.06 N·m,
  refer to [The load](#the-load)). The `S28` has a Ø5 mm bore, and the
  NEMA 17 shaft is Ø5 mm. Thus the `S28` fits between the motor and the
  12 T driver gear, with a longer housing (judgement). But the printed
  gears then carry the static load all the time.
- **At the output:** the `TDL28` (4.9 N·m) has more than 6 × the
  needed torque. The printed gears then carry no static load.
- **Down move with a load that pulls:** in a roller-type lock clutch,
  the load can lead the input. The clutch then locks and the input must
  release it again. This can cause a stick-slip vibration (judgement).
  Ask the maker about an overhauling load before you buy.

| Item | Result |
|---|---|
| At idle | Holds in the two directions. |
| At a power cut | Holds. |
| Torque cost | Small (a release torque), not published. |
| Firmware | No change. |
| Supply | The main problem. `TDL` is an OEM part. `S28` is not on sale before 2027. |

## Option 4: a spring counterbalance in the tube

- Crestron US 9,631,425 (2017) describes "counterbalancing a roller
  shade with a counterbalancing assembly having a pretensioned torsion
  spring". The background says that springs in the tube reduce "torque
  requirements on shade motors".
- The spring torque increases when the shade goes down, and decreases
  when it goes up. The load torque does the same (refer to
  [The load](#the-load)). Thus a spring can follow the load (US 9,631,425).
- The spring does not hold the shade by itself. In that patent, the
  motor still turns the tube.
- **The idea for this design:** set the spring so that the net torque
  stays below the proven hold limit of the gearbox (0.18 N·m on unit 1)
  at all positions. Then the gearbox holds with no lock (judgement). A
  margin of 2 is better, because the hold limit is between 0.18 and
  0.33 N·m and is not known exactly.
- **Risk:** a spring that is too strong pulls the blind up at a power
  cut. The net torque must stay small in the two directions (judgement).
- Torque cost: the up move becomes easier. The down move must wind the
  spring. The motor sees only the net torque (judgement).
- Firmware: no change. A recalibration is not necessary.
- Complexity: a spring and a tension adjustment for each blind.
  Commercial spring-assist units exist for chain blinds (judgement; this
  research did not read a data sheet).

## Option 5: a power-off brake on the motor

- Oriental Motor sells 42 mm PKP motors with an electromagnetic brake
  of the "Power Off Activated Type". The brake has a static friction
  torque of 0.3 N·m. Its supply is 24 VDC ±5 %, 0.07 A (Oriental Motor
  PKP catalogue page). This is approximately 1.7 W while the brake is
  released (calculation).
- Other vendors sell NEMA 17 motors with a 24 V power-off brake of
  0.25–0.5 N·m. This research could not read their pages (the server
  refused the access).
- **The needed brake torque at the motor shaft:** 0.030 N·m for the
  485 g/m² blind and 0.063 N·m for the 4.58 kg rig load (÷ 15 ÷ 0.8).
  Thus a 0.3 N·m brake has a margin of approximately 5–10.
- The brake is spring-applied. It holds at idle and at a power cut. It
  needs power **to release**. Thus the motor cannot move at a power
  cut. This is correct for a blind.
- It is the motor-side location. The printed gears carry the static
  load all the time.
- **Firmware must change:** one GPIO, a MOSFET for the 24 V coil, and a
  flyback diode. Release the brake, wait for the release time (not in
  the data read here), then start the move. Apply the brake after the
  last step, before the driver is disabled (judgement).
- **Hardware:** the XIAO has 3 spare GPIOs (HARDWARE.md). A motor with
  an integrated brake replaces the present motor. The brake makes the
  motor longer.
- Cost class: high (an industrial motor with a brake) (judgement).

## Option 6: a worm stage

### Self-locking condition

- The standard condition: the worm set self-locks if the friction
  coefficient μ ≥ cos φn × tan λ, where φn is the normal pressure angle
  and λ is the lead angle. A worm set with an efficiency below 50 % is
  self-locking (textbook rule of thumb). The Machine Design article
  gives the simpler form: the wheel "cannot drive the worm if the
  coefficient of friction between worm gear and worm is larger than the
  tangent of the worm's lead angle."
- KHK (gear catalogue, "Self-Locking Feature of Worm Gear Pair"): "in
  general, self-locking will occur when the lead angle in a single
  thread worm is less than 4°." KHK also says: "For systems requiring
  fail-safe prevention of back drive, we recommend other braking
  mechanisms or one-way clutches."
- Karvelis, *Machine Design*, 2000: under shock and vibration "the
  friction coefficient between worm and gear may suddenly drop".
  "Once started, backdriving usually continues". "If safety is a
  potential issue, always add an adequate braking device". It quotes
  *Machinery's Handbook*: "It is usually impractical to design
  irreversible worm gearing with any security."

### Numbers for a 15:1 worm stage (module 1, single start, φn = 20°)

| Worm pitch diameter | Lead angle λ | μ needed to lock | Efficiency at μ = 0.1 | At μ = 0.2 | At μ = 0.3 |
|---|---|---|---|---|---|
| 10 mm | 5.7° | 0.094 | 48 % | 31 % | 23 % |
| 12 mm | 4.8° | 0.078 | 44 % | 28 % | 20 % |
| 16 mm | 3.6° | 0.059 | 37 % | 22 % | 16 % |

The efficiency formula is η = (cos φn − μ tan λ) / (cos φn + μ cot λ).
The friction values of greased and dry printed plastic are not known
(judgement). KHK measured 31–56 % for its single-start metal worm sets
at 100–1800 worm rpm.

### Effect on this design

- A single-start worm and a 15 T wheel give 15:1 in one stage. The
  motor speed and the step counts do not change.
- The motor axis becomes perpendicular to the tube. The housing must
  change completely (judgement).
- Torque cost: the motor needs approximately 2 × the present torque.
  For the 485 g/m² blind at 30 % efficiency: 0.35 ÷ 15 ÷ 0.3 =
  0.078 N·m, or 41 % of the modeled 0.19 N·m (judgement).
- Heat: the lost power goes into a sliding contact in printed plastic.
  At 42 rpm and 0.35 N·m, the output power is 1.5 W, and the loss is
  2–4 W in each move (judgement). PLA softens at approximately 60 °C.
- Noise: a worm has a sliding mesh, which is usually quieter than a
  printed spur mesh (judgement).
- Firmware: no change, but the speed limit and `travel_time` need new
  tests.

## Option 7: a solenoid or servo pawl

- A pawl engages the teeth of the 60 T gear, or a separate ratchet. A
  spring pushes the pawl in. A solenoid pulls it out (power to
  unlock). Thus it locks at a power cut (judgement).
- A ratchet form blocks only the down direction and lets the up move
  turn with a click. A tooth-lock form blocks the two directions.
- **Firmware must change:** move up a few steps to take the load off the
  pawl, energize the solenoid, wait, move, stop, de-energize. Each
  move gets longer (judgement).
- **Failure modes** (judgement):
  - A power cut in a down move drops the pawl onto turning teeth. The
    shock goes into printed teeth.
  - The pawl can land tooth-tip on tooth-tip and not engage.
  - The load presses the pawl into the tooth, and the friction can
    stop a small solenoid from the pull-out.
  - A hobby servo instead of a solenoid needs power to move, and it
    adds a separate failure point.
  - A ratchet clicks in each up move.
- Hardware: a 24 V solenoid, a MOSFET, a flyback diode and a GPIO.

## Option 8: a symmetric friction drag

- A spring-loaded pad or a printed friction brake on a shaft adds a
  constant drag in the two directions (judgement).
- To hold, the drag at a shaft must be more than the back-drive torque
  at that shaft. At the motor shaft, this is 1.5 × 0.030 =
  approximately 0.045 N·m for the 485 g/m² blind (judgement).
- **The cost:** the up move needs load + drag = 0.075 N·m at the
  motor, or 39 % of the modeled 0.19 N·m. The down move needs the drag
  minus the load. The drag also adds heat and wear in each move
  (judgement).
- The friction changes with wear, temperature, humidity and grease. A
  drag set at the bench can be too low after a year (judgement).
- Option 2 is the same idea, but it removes the drag from the up move.
  Thus option 2 is better in all cases.
- A higher gear friction (a tighter mesh) is the same as a drag, but it
  also adds wear and noise to the printed teeth (judgement).

## Other options

- **TMC2209 passive braking.** With `IHOLD` = 0, the `FREEWHEEL`
  setting can short the coils through the low-side or the high-side
  drivers. The datasheet says: "Passive braking is an effective eddy
  current motor braking", "However, passive braking will allow slow
  turning of the motor when a continuous torque is applied" (TMC2209
  datasheet §6.7, p. 46). It needs UART, which the blind units do not
  have, and it needs VM. Thus it does not hold at a power cut. It only
  slows a drop.
- **A normally closed relay across the coils.** At a power cut, the
  relay shorts the coils. This gives the same eddy current drag as
  above: a slow drop, not a hold (judgement).
- **The driver enabled at `IHOLD` at idle.** The rig does this
  (RIG_GUIDE.md). It energizes the motor, which the owner does not
  want, and it does not hold at a power cut.

## Comparison

| # | Option | Power to hold | At a power cut | Torque cost | Firmware change | Printable | Complexity |
|---|---|---|---|---|---|---|---|
| 1 | Wrap-spring no-back at the output | None | Holds | Small, up move | None | Parts yes, spring bought | Medium |
| 2 | One-way load brake (Weston) | None | Holds (down) | Down move only, ≈ 24 % | None | Yes, roller clutch bought | Low–medium |
| 3 | Reverse-input blocking clutch | None | Holds | Small | None | No | Low, but supply |
| 4 | Spring counterbalance | None | Holds if the net torque is below the hold limit | Negative up, positive down | None | Partly | Medium, tuning for each blind |
| 5 | Power-off brake | None to hold, 1.7 W to release | Holds | None | Yes (GPIO, release pulse) | No | Medium, new motor |
| 6 | Worm stage | None | Holds statically only | ≈ 2 × motor torque, heat | Speed retest | Yes | High, new gearbox |
| 7 | Solenoid pawl | None to hold, power to unlock | Holds, shock risk | Small | Yes (unload, unlock sequence) | Partly | Medium–high |
| 8 | Symmetric friction drag | None | Holds if the drag is enough | ≈ 39 % in the up move | None | Yes | Low, drifts |

## Recommended bench tests

The rig can measure the hold limit with `release` and the AS5600. Do
these tests for each candidate lock, on unit 1 first.

1. **Baseline without a lock.** The issue #42 results are the baseline
   (0.18 N·m held, 0.33 N·m dropped). Add one test at 1.5 kg
   (0.25 N·m) to make the limit narrower.
2. **Static hold.** Hang 1.08, 2.00, 3.00 and 4.58 kg. Send `weight`
   with the value. Send `release`. Read the AS5600 for 10 minutes. The
   lock passes if the angle stays in the backlash band (approximately
   9 counts, RIG_GUIDE.md). A slow change shows creep.
3. **Read the angle faster.** A read each 2 s cannot show the direction
   of a fast drop (issue #42). Read the angle at 10 Hz or faster during
   the first seconds after `release`.
4. **Power cut.** Disconnect the 24 V supply during a hold. Then
   disconnect it during a down move at 300 µs. Measure the drop with the
   AS5600 after the reconnection. Put the soft pad under the container
   first.
5. **Torque cost.** Do the speed sweep with the lost-step check, with
   and without the lock, at the same load. A lower top speed with the
   lock shows its torque cost. Compare `SG_RESULT` in `status` during
   the moves.
6. **Dead angle.** Do `backlash` with and without the lock. A
   wrap-spring clutch adds a dead angle at each reversal.
7. **Heat and wear** (options 2, 6, 8). Do a long run with the rig
   profiles. Read the motor temperature from the DS18B20 and the hold
   limit again after the run.

## Open points

- The fabric weight and the drop of each blind are not known. Weigh one
  fabric sample and measure each drop.
- The holding capacity of a Louvolite or Rollease 32 mm clutch is not
  in a manufacturer data sheet that this research could read. Measure a
  bought unit on the rig.
- The speed rating of a blind clutch at 42 rpm is not known.
- The behavior of the NTN `TDL28` with a load that pulls the output in
  the down move is not published.
- The release time and the price of a NEMA 17 power-off brake are not
  in the sources read here.

## Sources

- GitHub issue #42, `linosteenkamp/DFR-RollerBlinds` (the hold tests of
  2026-12-09 and 2026-12-13).
- [US 4,372,432 A, "Bi-directional clutch", General Clutch Corp., 1983](https://patents.google.com/patent/US4372432A/en).
- [US 5,375,643 A, "Spring clutch assembly with reduced radial bearing forces", General Clutch Corp. (now Rollease), 1994](https://patents.google.com/patent/US5375643A/en).
- [US 4,433,765 A, "Spring clutches", General Clutch Corp.](https://patents.google.com/patent/US4433765A/en)
  (torque increases exponentially with the turns; refers to Kaplan and
  Marshall, *Machine Design*, 19 April 1956, pp. 107–111).
- [US 8,844,605 B2 / US 2014/0069596 A1, "Single cord operated clutch for roller blind"](https://patents.google.com/patent/US20140069596A1/en).
- [Louvolite System 32 technical specification](https://cdn.shopify.com/s/files/1/0682/5181/2124/files/Roller-System-32-Technical-Specification.pdf)
  (wrap spring clutch, 32 mm tube, double spring option).
- [Louvolite 2022 System 32 technical specification](https://extranet.louvolite.com/wp-content/uploads/2022/01/2022_Roller_System_32_TECHNICAL_SPEC_A4_Mail.pdf)
  (fabric weight classes; this research could not read the weight table).
- [Rollease R16 retailer listing, AV Outlet](https://www.avoutlet.com/window-treatments/shade-components/drives-clutches-motors/rollease-r16-shade-clutch/)
  and [R8C02 listing](https://www.avoutlet.com/window-treatments/shade-components/drives-clutches-motors/rollease-r8c02-shade-clutch/)
  (secondary source).
- [US 3,825,100 A, "Hoist with constant pressure one way brake", Eaton Corp., 1974](https://patents.google.com/patent/US3825100A/en).
- [US 4,156,521, "Hoist with load brake having release mechanism therefor"](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/4156521).
- [Schaeffler HF0812-L564 drawn cup roller clutch, product page](https://medias-at.schaeffler.com/en/produit/rotary/roulements-et-paliers-lisses/roues-libres/roue-libre-sans-palier-radial/hf0812-l564/p/407312).
- [NTN Clutches, CAT. NO. 2900, Section 3 Torque Diode, pp. 23–25](https://www.albeco.com.pl/data/catalogueb/igielkowe_sprzegla_jednokierunkowe.pdf)
  (distributor copy).
- [NSK Torque Gate Clutch concept sheet](https://www.nsk.com/content/dam/nsk/common/virtualexpo/robot/pdf/06_Torque_Gate_Clutch_EN.pdf).
- [Origin locking interactive clutches catalogue](https://pdf.directindustry.com/pdf/origin-co-ltd/locking-interactive-clutches-en/235087-1029610.html)
  (not read: access refused).
- [US 9,631,425 B2, "Roller shade with a pretensioned spring", Crestron Electronics, 2017](https://patents.google.com/patent/US9631425B2/en).
- [Oriental Motor PKP series, 42 mm with electromagnetic brake, PKP244D15M-1](https://catalog.orientalmotor.com/item/42mm-frame-stepper-motors/42mm-pkp-series-2-phase-bipolar-stepper-motors/pkp244d15m-1)
  and [PKP series brake brochure](https://www.orientalmotor.com/products/pdfs/2015-2016/A/PKP-Series-E-mag-Brake-Brochure.pdf).
- [KHK worm gear catalogue section, "Efficiency of Worm Gear Drives and Their Self-Locking Feature", p. 292–293](https://www.logosfoundation.org/instrum_gwr/synchrochord/datasheets/Worm_Wheels_Section%25209.pdf).
- [A. V. Karvelis, "Self-locking worm gears: fact or fiction?", *Machine Design*, 1 March 2000](https://www.machinedesign.com/mechanical-drives/self-locking-worm-gears-fact-or-fiction).
- Worm self-locking condition μ ≥ cos φn tan λ and the efficiency
  formula: the standard textbook form (for example Shigley's
  *Mechanical Engineering Design*, worm gears chapter). This research
  read it in lecture notes, not in the book.
- [TMC2209 datasheet rev 1.09](https://www.analog.com/media/en/technical-documentation/data-sheets/TMC2209_datasheet_rev1.09.pdf),
  §6.7 "Freewheeling and Passive Braking", p. 46. Read from the copy in
  [slimcdk/esphome-custom-components](https://github.com/slimcdk/esphome-custom-components/blob/master/esphome/components/tmc2209/docs/TMC2209_datasheet_rev1.09.pdf).
- This repository: [hardware/gearbox/README.md](../../hardware/gearbox/README.md),
  [HARDWARE.md](../../HARDWARE.md), [RIG_GUIDE.md](../../RIG_GUIDE.md),
  [2026-11-21-speed-limit.md](2026-11-21-speed-limit.md),
  [2026-11-21-42hs60-speed-limit.md](2026-11-21-42hs60-speed-limit.md).
