# Research: StealthChop2 or SpreadCycle for the blind motor

Researched on 2026-12-13. The owner said: "not sure StealthChop is
relevant for our use case; at faster speeds it is really loud and
vibrates". This document finds which chopper mode of the TMC2209 is
correct for this blind, why StealthChop2 becomes loud at speed, and
what to do. The three candidates are SpreadCycle only, a hybrid with
`TPWMTHRS`, and better StealthChop2 settings.

The sources are the TMC2209 datasheet, the BIGTREETECH (BTT) TMC2209
V1.3 schematic and manual, the motor data sheets and listings, the
bench results of 2026-12-09 and 2026-12-13, and the code of this
repository. Each claim has a source. An item without a primary source
has the mark **(judgement)**.

## Answer

**StealthChop2 is the wrong mode for the travel moves of this blind.
Use SpreadCycle for the travel moves.**

- **StealthChop2 has a hard top speed at its voltage corner.** Above
  the corner, the PWM amplitude is at its limit (255), and the driver
  cannot regulate the current. The bench slip points agree with this
  corner for the two motors. Refer to
  [The bench against the voltage corner](#the-bench-against-the-voltage-corner).
- **SpreadCycle continues far above that corner.** On the bench,
  SpreadCycle was clean to 60 µs on the 42HS60 (StealthChop2: 100 µs)
  and to 40 µs on the 17HS4401 (StealthChop2: 70 µs). This is
  1.7 times the speed on each motor. The owner also rated SpreadCycle
  the smoothest and quietest at these speeds.
- **The datasheet says the same.** StealthChop2 is for "stand still and
  slow motion". "For high velocity consider SpreadCycle" (§6, p. 38).
  SpreadCycle "will give better performance in medium to high velocity
  range for motors and applications which tend to resonance" (§7,
  p. 48).
- **The blind runs in the band where StealthChop2 is weak.** The
  default cruise is 150 µs (235–250 motor rpm). The 42HS60 corner in
  StealthChop2 is approximately 330 rpm (114 µs). The firmware floor
  is 60 µs (540–625 rpm). The bench showed that StealthChop2 cannot
  run the 42HS60 at 90 µs, and it cannot run the 17HS4401 at 60 µs.
- **The blind firmware also never completes the StealthChop2 automatic
  tuning.** The driver is disabled at idle. Thus AT#1 never occurs
  ([2026-11-26-motor-whine.md](2026-11-26-motor-whine.md#6-automatic-tuning-at1-never-occurs)).
  The rig holds the driver after each move, so the rig StealthChop2
  results are a best case. The installed blinds are worse.

**What to do, in sequence:**

1. **Use SpreadCycle only for the blind.** The driver is disabled at
   idle. Thus the main advantage of StealthChop2 (silent standstill) has
   no value on this blind. Do the low-speed listen test first
   ([Recommended bench tests](#recommended-bench-tests), test 1).
2. **Select SpreadCycle with no firmware change:** install a 20 kΩ
   resistor at `R7` on the BTT TMC2209 V1.3. This connects `SPREAD` to
   `VIO`. The schematic says "R7=20K SpreadCycle, R7=NC StealthChop".
   An alternative is the UART (carrier board `JP1`) and
   `GCONF.en_SpreadCycle = 1` at each boot. Refer to
   [How to select SpreadCycle on the blind](#how-to-select-spreadcycle-on-the-blind).
3. **Keep the chopper defaults first.** Tune `CHOPCONF` only if the rig
   shows a hum at low or medium speed. Refer to
   [SpreadCycle settings for 24 V](#spreadcycle-settings-for-24-v).
4. **Do not use the hybrid mode (`TPWMTHRS`) on the blind** unless
   test 1 shows that SpreadCycle is loud at the jog speed. The change
   between the modes occurs in each ramp, at 75 rpm or more. The
   datasheet says that the jerk is negligible only at "1 to a few 10
   RPM" (§6.5, p. 45).
5. **Do not spend time on StealthChop2 tuning for speed.** Tuning cannot
   move the voltage corner. It can only make the motion below the corner
   quieter.

## Background

### The operating points

At 1/8 microstep, the motor has 1600 steps for each revolution
([HARDWARE.md](../../HARDWARE.md), pin table, `MS1`/`MS2`):

```
motor rpm            = 60 000 000 / (interval_us × 1600) = 37 500 / interval_us
full-step frequency  = 1 000 000 / (interval_us × 8)
electrical frequency = motor rpm × 50 / 60           (50 pole pairs)
TSTEP (12 MHz clock) = interval_us × 12 / 32 = 0.375 × interval_us
```

The real step period is longer than the alarm value. The ISR sets the
timer count to zero after its latency and after the 3 µs STEP pulse
([src/motion.c](../../src/motion.c), `timer_cb()`). The measured mean
cost is approximately 9.6 µs for each step
([2026-11-26-motor-whine.md](2026-11-26-motor-whine.md#from-35-s-to-the-step-interval)).
The table gives the nominal value and the value with this cost.

| Interval (µs) | Motor rpm (nominal) | Motor rpm (+9.6 µs) | Full steps/s | Electrical Hz | `TSTEP` (+9.6 µs) |
|---|---|---|---|---|---|
| 500 (`START_US`) | 75 | 74 | 250 | 63 | 191 |
| 300 (`JOG_CRUISE_US`) | 125 | 121 | 417 | 104 | 116 |
| 200 | 188 | 179 | 625 | 156 | 79 |
| 150 (`RAMP_DEFAULT_CRUISE_US`) | 250 | 235 | 833 | 208 | 60 |
| 100 | 375 | 342 | 1250 | 312 | 41 |
| 90 | 417 | 377 | 1389 | 347 | 37 |
| 80 | 469 | 419 | 1563 | 391 | 34 |
| 70 | 536 | 471 | 1786 | 446 | 30 |
| 60 (`RAMP_MIN_CRUISE_US`, blind) | 625 | 539 | 2083 | 521 | 26 |
| 50 | 750 | 629 | 2500 | 625 | 22 |
| 40 (`RAMP_MIN_CRUISE_US`, rig) | 938 | 756 | 3125 | 781 | 19 |

`TSTEP` "always relates to 1/256 step, independent of the actual MRES"
(datasheet §5.2, `TSTEP`, p. 28). At 1/8 microstep, one STEP pulse is
32 steps of 1/256. Thus `TSTEP` = period × fCLK / 32. The internal
clock is "pre-programmed by factory clock trimming to the default clock
frequency of 12MHz and differs between individual ICs" (§5.1.1,
otp0.0–0.4, p. 27). Thus read `TSTEP` on the driver before you write a
threshold. The datasheet says the same: "Read out TSTEP when moving at
the desired velocity and program the resulting value to TPWMTHRS"
(§6.5, p. 45).

### The motors

| Value | 17HS4401 (unit 1) | 42HS60-1504 (unit 2) | StepperOnline 17HE19-2004S (E Series, 55 N·cm, 2 A, 48 mm) |
|---|---|---|---|
| Rated current | 1.7 A/phase | 1.5 A/phase | 2.0 A/phase |
| Phase resistance | 1.5 Ω ±10% | 2.5 Ω ±10% | 1.3 Ω |
| Inductance | 2.8 mH ±20% (1 kHz) | 6.0 mH ±20% | 2.4 mH ±20% (1 kHz) |
| Holding torque | 43 N·cm | 7 kg·cm = 0.69 N·m | 55 N·cm |
| Back-EMF constant (§6.4 formula), RMS | 0.126 V/(rad/s) | 0.230 V/(rad/s) | 0.138 V/(rad/s) |
| Rig current (Vref 1.92 V) | `IRUN` 31, 1.36 A RMS | `IRUN` 27, 1.19 A RMS | — |

Sources: 17HS4401: the Handson Technology 17HS4401S data sheet. 42HS60:
the vendor sources in
[2026-11-21-42hs60-speed-limit.md](2026-11-21-42hs60-speed-limit.md#motor-data)
(no manufacturer data sheet was found). 17HE19-2004S: the StepperOnline
listing. The StepperOnline site refused access to this research
("Access denied"). Thus the 1.3 Ω and 2.4 mH values come from the
search index copy of the listing. Confirm them with a multimeter.

The back-EMF constant is `CBEMF = HoldingTorque / (2 × ICOILNOM)`
(datasheet §6.4, "Understanding the back EMF constant of a motor",
p. 44).

The coil resistance of the 17HS4401 on unit 1 is not recorded. A
"US-17HS4401S" motor in the fleet measured 3.0 Ω
([HARDWARE.md](../../HARDWARE.md#setting-vref-current-limit)). Measure
unit 1 before you trust the numbers for that motor.

### What the code does now

- **The rig** writes `GCONF` from `tmc_gconf()`: `I_scale_analog = 1`,
  `pdn_disable = 1`, `multistep_filt = 1`, and `en_SpreadCycle` from
  the `mode` command ([src/tmc2209.c](../../src/tmc2209.c)). It writes
  `TPWMTHRS = 0`, `TPOWERDOWN = 20`, `IHOLD = 16`, `IHOLDDELAY = 6`
  ([src/rig_ctl.c](../../src/rig_ctl.c), `configure()`).
- **The rig does not set the chopper.** It reads `CHOPCONF` and writes
  it back with `vsense = 0` only (`tmc_chopconf()`). Thus `TOFF`,
  `TBL`, `HSTRT` and `HEND` are the values of the chip after a reset.
  The rig never writes `PWMCONF`.
- **The rig mode is not kept.** `mode` sets `r->spread`. After a reset
  the mode is StealthChop2 again ([RIG_GUIDE.md](../../RIG_GUIDE.md#serial-commands)).
- **The rig holds the driver after each move** (`drv_hold(true)` in
  `begin_move_tol()`). The current stays at `IRUN` for approximately
  0.5 s after standstill (`TPOWERDOWN` 20 = 437 ms, after the 87 ms
  standstill detection). Thus AT#1 can occur on the rig after the
  first move.
- **The blind has no UART.** `PDN` is not connected, and the `SPREAD`
  input has the factory setting (StealthChop2)
  ([HARDWARE.md](../../HARDWARE.md), pin table). The blind disables the
  driver at the last step of each move (`motion.c`, `s_hold_at_idle`
  is false). Thus AT#1 never occurs on a blind.

## Findings

### 1. How StealthChop2 drives the motor

- StealthChop2 "is based on a voltage mode PWM". "In case of standstill
  and at low velocities, the motor is absolutely noiseless". "The motor
  operates free of vibration at low velocities" (§6, p. 38).
- The coil voltage must increase with speed, because of the back-EMF.
  "With rising motor velocity, the motor generates an increasing back
  EMF voltage. [...] It reduces the PWM voltage effective at the coil
  resistance and thus current decreases" (§6.4, p. 43).
- The amplitude is `PWM_SCALE_SUM`, from 0 to 255. Figure 6.5 (p. 41)
  and Figure 6.6 (p. 43) show "PWM reaches max. amplitude" at 255.
  After that point: "Current may drop due to high velocity" and the
  current "drops (depends on motor load)".
- The regulator is slow. `PWM_REG` sets the "maximum PWM amplitude
  change per half wave" (§5.5.2, `PWMCONF`, p. 35). The datasheet also
  says: "As StealthChop uses voltage mode driving, status flags based
  on current measurement respond slower, respectively the driver reacts
  delayed to sudden changes of back EMF, like on a motor stall" (§6.6,
  p. 45).
- The open-load flags can come on "from a high velocity motion where
  the back EMF reaches the supply limit" (§6.6.1, p. 45).

### 2. How SpreadCycle drives the motor

- "SpreadCycle is a cycle-by-cycle current control. Therefore, it can
  react extremely fast to changes in motor velocity or motor load.
  SpreadCycle will give better performance in medium to high velocity
  range for motors and applications which tend to resonance" (§7,
  p. 48).
- "SpreadCycle at higher velocity for high dynamics and highest peak
  velocity at low vibration. [...] It offers smooth operation and good
  resonance dampening over a wide range of speed and load" (§1.4,
  p. 7).
- "For applications requiring high velocity motion, SpreadCycle may
  bring more stable operation in the upper velocity range" (§6.5,
  p. 44).

### 3. Why StealthChop2 becomes loud and vibrates at speed

The datasheet does not give one cause for "loud at speed". These are
the causes that the sources support, in sequence of probable weight.

1. **Loss of current control near the voltage corner.** At the corner,
   `PWM_SCALE_SUM` reaches 255. The current then falls, and the phase
   of the current against the voltage changes with the load (§6.4,
   §6.5). The motor then runs as an open-loop voltage drive. A
   voltage-driven stepper has little electrical damping. Thus the
   mid-band resonance of the motor and the gearbox can grow
   (judgement, general stepper theory; agrees with §7, p. 48). The
   result is noise, vibration and then a slip.
2. **The automatic tuning is not complete.** AT#1 needs "Motor in
   standstill and actual current scale (CS) is identical to run current
   (IRUN)", for up to 130 ms (§6.1, p. 38). The blind never gives this.
   AT#2 needs "a velocity, where a significant amount of back EMF is
   generated", typically "60-300 RPM", and "up to 400 fullsteps" from
   the OTP default `PWM_GRAD` 14 (§6.1, p. 38). The blind ramp is only
   800 microsteps (100 full steps, `ACCEL_STEPS` in
   [src/main.c](../../src/main.c)). AT#2 also needs
   `PWM_SCALE_SUM < 4 × PWM_OFS_AUTO × (IRUN+1)/32` (§5.5.2, p. 35).
   At a fast cruise, this condition is false. Thus the cruise cannot
   tune the gradient.
3. **The gradient is probably too low for the 42HS60.** The first
   estimate is `PWM_GRAD = CBEMF × 2π × fCLK × 1.46 / (VM × MSPR)`
   (§6.4, p. 43). With 24 V, 12 MHz and MSPR = 51 200, this gives
   approximately 11 for the 17HS4401 and 21 for the 42HS60. The OTP
   default is 14 (§5.1.1, otp1.0–1.3, p. 27). Thus an untuned 42HS60
   gets too little voltage at speed, and its current falls before the
   corner (calculation from the datasheet formula; the effect is
   judgement).
4. **The 17HS4401 run current is near the StealthChop2 lower limit.**
   `I_LowerLimit = tBLANK × fPWM × VM / RCOIL` (§6.3.1, p. 42). At 24 V,
   35.1 kHz and 1.5 Ω, the limit is 0.75 A, 1.12 A, 1.50 A or 1.87 A for
   `TBL` = 16, 24, 32 or 40 clocks. The OTP default is `TBL = %10`
   (32 clocks) (§5.1.1, otp0.7, p. 27). Unit 1 runs at 1.36 A RMS
   (1.93 A peak). "The motor current in automatic tuning phase AT#1 must
   exceed this lower limit" (p. 42). Thus AT#1 can give a poor
   `PWM_OFS_AUTO` on unit 1. For the 17HE19-2004S (1.3 Ω), the limit at
   32 clocks is 1.73 A. This is near or above the run current of that
   motor at Vref 1.92 V (1.36 A RMS, 1.93 A peak). The datasheet does
   not say if the limit is an RMS or a peak value.
5. **A mechanical resonance of the motor and the housing.** On a blind
   with StealthChop2, the 17HS4401S whine had a minimum at
   `travel_time` 47 s and became louder above and below that value
   ([2026-11-26-motor-whine.md](2026-11-26-motor-whine.md#bench-result-2026-11-26)).
   This cause is present in the two modes. The noise is not monotonic
   with speed. On unit 2 in SpreadCycle, the noise increased from 60 µs
   to 80 µs. Thus a resonance band is also near 70–80 µs (470–535 rpm)
   on that unit (bench 2026-12-13; the cause is judgement).

### 4. The bench against the voltage corner

The model of the earlier research finds the speed where the driver can
no longer supply the full current: `(I·R + E)² + (ωe·L·I)² ≤ Vmax²`,
with peak values
([2026-11-21-42hs60-speed-limit.md](2026-11-21-42hs60-speed-limit.md#torque-model)).
For StealthChop2, `Vmax = VM × 248/256 = 23.3 V` peak (§6.4, `UPWM`,
p. 43). This research ran the same model again for this document.

| Motor | StealthChop2 corner (model) | StealthChop2 on the bench | SpreadCycle on the bench |
|---|---|---|---|
| 42HS60, `IRUN` 27 | 329 rpm (114 µs) | Clean at 100 µs (342–375 rpm). Slip at 90 µs (377–417 rpm). | Clean at 60 µs (539–625 rpm). Slip at 50 µs (629–750 rpm). |
| 17HS4401, `IRUN` 31 | 636 rpm (59 µs) | Clean at 70 µs (471–536 rpm). Slip at 60 µs (539–625 rpm), 2–4.58 kg. | Clean at 40 µs (756–938 rpm), up to 4.58 kg; 3 full cycles of 1.44 m passed. |
| 17HE19-2004S, 1.36 A RMS | 682 rpm (55 µs) | Not tested | Not tested |

(The rpm ranges are "with the 9.6 µs cost" to "nominal".)

**Result:** the StealthChop2 slip point is at the modeled corner for
the two motors: just above it for the 42HS60, and just below it for the
17HS4401. SpreadCycle runs 1.5–1.9 times faster than the corner. The
slip speed did not change with the load. Thus the limit is electrical
(the current control), not the torque at the gear (judgement, from the
bench facts).

**Why SpreadCycle goes past the corner (judgement).** The voltage limit
is the same supply. But in saturation, a cycle-by-cycle current
chopper applies the full bridge voltage for most of each half wave.
The fundamental of a square wave is 4/π (1.27) times its amplitude.
StealthChop2 limits the voltage to a sine of 0.97 × VM. With
Vmax = 4/π × 24 V = 30.6 V, the same model puts the corner of the
42HS60 at 446 rpm and the zero-torque speed at 897 rpm (42 µs). This
agrees with the clean 60 µs and the slip at 50 µs. The model is
approximate. The rig measurement is the reference.

### 5. The cost of SpreadCycle

- **Chopper noise at standstill and very low speed.** The datasheet
  tuning flow checks "Audible Chopper noise?" at standstill and at
  medium velocity (Figure 16.2, p. 71). On the blind, the driver is
  disabled at idle. Thus there is no standstill noise. On the rig, the
  driver holds. Thus the rig is louder at standstill than a blind.
- **A hum at medium speed if the hysteresis is too low.** "At medium
  velocities (i.e., 100 to 400 fullsteps per second), a too low
  hysteresis setting will lead to increased humming and vibration of
  the motor" (§7.1, p. 49). The blind ramp starts at 250 full steps/s,
  and the jog runs at 417 full steps/s. Thus listen at these speeds.
- **No StallGuard4 and no CoolStep.** `SG_RESULT` is "Intended for
  StealthChop mode, only" (§5.3, p. 29). CoolStep is enabled "only with
  StealthChop" (§5.3, `TCOOLTHRS`, p. 29). The blind does not use them.
  A future sensorless stall detection would need StealthChop2.
- **No freewheel and no passive brake option** at `IHOLD = 0`: "Only
  available with StealthChop enabled" (p. 47). The blind does not use
  them.

## Options

### Option A: SpreadCycle only (recommended)

| For | Against |
|---|---|
| 1.7 times the top speed of StealthChop2 on the two motors (bench) | Possible chopper noise or hum at low speed (not tested yet) |
| The owner rated it the smoothest and quietest at speed | No StallGuard4 for a future stall detection |
| Current control in each chopper cycle: fast reaction to a load step (§7, p. 48) | A hardware change on each blind (`R7`), or UART |
| No dependence on AT#1 or AT#2, and no lower current limit | |

### Option B: the hybrid mode with `TPWMTHRS`

StealthChop2 runs while `TSTEP ≥ TPWMTHRS`. The driver changes to
SpreadCycle when the speed is higher (§5.2, `TPWMTHRS`, p. 28). The
comparison has a hysteresis of 1/16 (`TSTEP`, p. 28).

| Change at (interval) | Motor rpm | `TPWMTHRS` (12 MHz) | Effect on the blind |
|---|---|---|---|
| 450 µs | 83 | 170 | StealthChop2 only in the first steps of each ramp |
| 250 µs | 150 | 94 | Jog (300 µs) in StealthChop2; travel in SpreadCycle |
| 200 µs | 188 | 75 | Same, with a higher change speed (more jerk) |

Write `TPWMTHRS = 0.375 × (interval + 9.6)`, then confirm with a read
of `TSTEP` at that speed. Do not put the threshold near `JOG_CRUISE_US`
(300 µs, `TSTEP` ≈ 116). The jog would then change mode at random.

Facts against this option on the blind:

- "Use a low transfer velocity to avoid a jerk at the switching point.
  [...] At low velocities (1 to a few 10 RPM), it can be completely
  neglected for most motors" (§6.5, p. 45). The blind ramp starts at
  75 rpm. Thus each move crosses the threshold above that band.
- "Neither the velocity threshold nor the supply voltage must be
  considerably changed during the phase while the chopper is switched
  to a different mode, because otherwise the motor might lose steps"
  (§6.5, p. 45).
- `PWM_LIM` limits the current jerk on the return to StealthChop2.
  "Reduce the value to yield a lower current jerk" (p. 47). The flow
  says "do not go below about 5" (Figure 16.2, p. 71). The default
  is 12.
- The blind needs UART for a free value. The OTP table gives only 200,
  300, 400, 500, 800, 1200 or 4000 (§5.1.1, otp1.5–1.7, p. 26). The
  smallest value, 200, is a change at approximately 530 µs (70 rpm).
  OTP bits cannot be cleared (§5.1.1, p. 26).
- The blind spends almost all of a move at cruise. Thus the hybrid
  mode helps only the jog and the first part of each ramp (judgement).

### Option C: better StealthChop2 settings

These settings can make the motion below the corner quieter. They
cannot move the corner. All of them need UART.

| Setting | Value to try | Reason |
|---|---|---|
| Dwell at `IRUN` after enable | ≥ 200 ms at standstill before the first move | AT#1 (§6.1, p. 38; Figure 6.2, p. 39) |
| `TBL` | `%00` or `%01` | Lowers the lower current limit (p. 42). "%00 or %01 is recommended for most applications" (p. 33) |
| `PWM_GRAD` | Read `PWM_GRAD_AUTO` (0x72) after a tuned move; write it with `pwm_autograd = 0` | "To reduce amplitude jitter" (§6.2, p. 40) |
| `PWM_FREQ` | `%10` (46.9 kHz) | Moves the output frequency (23.4 kHz) above hearing. It also raises the lower current limit (p. 42) |
| `PWM_REG` | Keep 8 (OTP default); increase if the current lags in the ramps | p. 35, p. 40 |

## How to select SpreadCycle on the blind

`GCONF.en_SpreadCycle`: "A high level on the pin SPREAD inverts this
flag" (§5.1, p. 23; also "The input SPREAD is XORed to this flag",
p. 47). There are three methods.

1. **Resistor `R7` (no firmware change).** The BTT TMC2209 V1.3
   schematic connects `SPREAD` through `R7` to `VIO`. The
   note on the schematic says: "R7=20K SpreadCycle", "R7=NC
   StealthChop". Install a 20 kΩ 0402 or 0603 resistor at `R7`
   (confirm the size on the board). HARDWARE.md calls this pad `SPRE`
   on the bottom of the module.
2. **UART at each boot.** On the carrier board, close `JP1` (spare D10
   to `PDN`). Then write `GCONF` with `en_SpreadCycle = 1` and the
   `CHOPCONF` value at each boot and after each VM power-up. The rig
   code (`tmc2209.c`, `tmc_uart.c`, `configure()`) shows the method.
   This method also permits Option B and the `CHOPCONF` tuning.
3. **OTP (permanent).** OTP bit otp2.7 (`otp_en_SpreadCycle`) sets the
   reset default to SpreadCycle (§5.1.1, p. 26). This needs a UART
   connection one time. It cannot be undone. With otp2.7 = 1, the OTP
   bits 1.0–1.7 and 2.0 then hold `CHOPCONF` defaults, not StealthChop2
   defaults.

**CAUTION:** do not install `R7` on the rig module. The pin inverts the
`mode` command of the rig, and `mode stealth` then selects SpreadCycle.

## SpreadCycle settings for 24 V

**Start with the reset value.** `CHOPCONF` resets to `0x10000053`
(§5.5, p. 32): `TOFF` 3, `HSTRT` 5 (adds 6), `HEND` 0 (−3), `intpol` 1.
The OTP also sets `TBL` (`%10` with OTP 0, §5.1.1, p. 27). The register
table shows `TBL = %00` in the reset value. The datasheet is not
consistent. Read `CHOPCONF` on the rig to know the real value.

Datasheet guidance:

- "A chopper frequency in the range of 16 kHz to 30 kHz gives a good
  result for most motors when using SpreadCycle" (§7, p. 48).
- `TOFF = (tOFF × fCLK − 24) / 32`. For 25 kHz at 12 MHz, `TOFF` = 3
  (§7.1, p. 49).
- "Choosing a low to medium default value for the hysteresis (for
  example, effective hysteresis = 4) normally fits most applications"
  (§7.1, p. 50). The example gives `HEND` = 0 and `HSTRT` = 6 for an
  effective hysteresis of 4 with decrement (p. 51).
- "Highest motor velocities sometimes benefit from setting TOFF to 1 or
  2 and a short TBL of 1 or 0" (p. 50). `TOFF` = 1 is for "use only
  with TBL ≥ 2" (p. 34).
- The basic configuration of the flow is "TOFF=5, TBL=2, HSTART=0,
  HEND=0". Then "increase HEND (max. 15)" until the current zero
  crossing is smooth (Figure 16.2, p. 71).
- The application note AN-001 "Parameterization of spreadCycle" has the
  full procedure. This research could not read it (the analog.com
  server did not answer).

Values to try, in sequence. All keep `intpol` = 1, `vsense` = 0,
`MRES` = 0 (the pins set 1/8):

| Set | `TOFF` | `TBL` | `HSTRT` | `HEND` | Hysteresis (start → end) | `CHOPCONF` | Purpose |
|---|---|---|---|---|---|---|---|
| S0 | 3 | chip | 5 | 0 | 3 → −3 | Present value (read it) | Reference |
| S1 | 3 | `%01` | 6 | 0 | 4 → −3 | `0x10008063` | Datasheet example, 25 kHz, short blank |
| S2 | 3 | `%01` | 4 | 5 | 7 → 2 | `0x100082C3` | More hysteresis, if S1 hums at 100–400 full steps/s |
| S3 | 2 | `%01` | 6 | 0 | 4 → −3 | `0x10008062` | High-speed hint (p. 50) |
| S4 | 5 | `%10` | 0 | 0 | 1 → −3 | `0x10010005` | Flow start value (p. 71), lower chopper frequency |

The slow decay time is (24 + 32 × `TOFF`) clocks: 10.0 µs at `TOFF` 3,
7.3 µs at 2 and 15.3 µs at 5. This research did not calculate the
chopper frequency for each motor. It depends on the inductance, the
current and the speed (§7, p. 48).

**The rig cannot write these values now.** It writes only `vsense`.
Add a rig command that writes one register (for example
`reg <addr> <value>`), and add `TSTEP` (0x12), `PWM_SCALE` (0x71),
`PWM_AUTO` (0x72) and `CHOPCONF` (0x6C) to `status`. This is a small
change in `rig_cmd.c` and `rig_ctl.c` (judgement).

## Recommended bench tests

Use the rig with the present firmware for tests 1–3. Position 0 is the
top limit. A positive move is up (`RIG_UP` = 1 in
[include/rig_ctl.h](../../include/rig_ctl.h)). Thus a move from −74401
to −26401 is the lift (48 000 microsteps, two output revolutions,
approximately 0.21 m of cord on the Ø34 mm spool).

**Preparation (for each unit and each load):**

1. Send `unit 1` or `unit 2`.
2. Send `weight <kg>`.
3. Send `home`.
4. Send `move -74401 300`.

**Test 1: SpreadCycle at low speed (the open question).**

1. Send `mode spread`.
2. Send `move 48000 1000`. Then send `move -48000 1000`.
3. Do step 2 again at 500, 300, 200 and 150 µs.
4. Send `mode stealth`. Do steps 2 and 3 again.
5. Rate the noise of each move from 1 to 5. Record the rating.
6. Ignore the noise at standstill. The rig holds the driver, but a
   blind does not.

If SpreadCycle is not louder than StealthChop2 at 300 µs and 500 µs,
choose Option A. If it is louder only at these slow speeds, try S1 and
S2 (test 4), then Option B.

**Test 2: the noise map in SpreadCycle.**

1. Send `mode spread`.
2. Lift and lower at 150, 120, 100, 90, 80, 70, 60 and 50 µs (and 40 µs
   on unit 1). Use `move 48000 <us>` and `move -48000 <us>`.
3. Rate the noise of each move. Mark the resonance bands.
4. Do this at 0 kg and at the heaviest load.

Use the result to choose `travel_time` values that avoid the bands.

**Test 3: the margin at the floor speed.**

1. Send `mode spread`. Hang the heaviest load (4.58 kg).
2. Do 3 cycles of `move 48000 <us>` and `move -48000 <us>` at the
   candidate floor. Use 70 µs for unit 2 and 50 µs for unit 1.
3. A loss record fails the test.

**CAUTION:** the slip speed does not change with load. Thus a speed
margin is necessary, not only a torque margin. A floor of 1.25 times the
slip interval is a reasonable start (judgement): ≥ 63 µs for the 42HS60
(slip at 50 µs). The rig did not find the slip point of unit 1 in
SpreadCycle.

**Test 4 (needs the `reg` command): the cause and the tuning.**

1. In StealthChop2, read `PWM_SCALE` at 150, 120, 100 and 90 µs on
   unit 2. `PWM_SCALE_SUM` at 255 before the slip confirms the voltage
   limit (§5.5, p. 32).
2. Read `PWM_AUTO` after 10 moves. Compare `PWM_GRAD_AUTO` with the
   estimates (11 and 21).
3. In SpreadCycle, write S1, S2, S3 and S4. Repeat test 1 and test 2
   for each set.
4. For Option B, write `TPWMTHRS` = 94, then 170. Repeat test 1. Listen
   for a jerk in each ramp.

## Open points

- The SpreadCycle noise at low speed (500–1000 µs and the jog at
  300 µs) is not measured. Test 1 decides between Option A and B.
- The `CHOPCONF` value of the rig drivers is not recorded. The
  datasheet gives two different `TBL` defaults.
- The coil resistance of the unit 1 motor is not recorded.
- The 17HE19-2004S values come from a search index copy of a retailer
  listing. No data sheet was read.
- The AN-001 application note and the TMC2209 calculation sheet were
  not read. The analog.com server did not answer on 2026-12-13.
- After a decision, HARDWARE.md needs a change. It says now that
  SpreadCycle "is loud" (pin table, `SPREAD` note). The bench does not
  agree at the speeds of the blind. This document does not change it.
- The rig resets to StealthChop2 at each power-up. If Option A is the
  decision, the rig default can change to SpreadCycle (judgement).

## Sources

- [TMC2209 datasheet rev 1.09 (2023-FEB-16), Analog Devices](https://www.analog.com/media/en/technical-documentation/data-sheets/TMC2209_datasheet_rev1.09.pdf).
  The analog.com server did not answer. This research read the copy in
  [slimcdk/esphome-custom-components](https://github.com/slimcdk/esphome-custom-components/blob/master/esphome/components/tmc2209/docs/TMC2209_datasheet_rev1.09.pdf)
  (86 pages, SHA-256 `1d9e8eed…7b0893`, the same file as the earlier
  research). Sections used: §1.4 (p. 6–7), §5.1 `GCONF` (p. 23),
  `OTP_PROG` (p. 24), §5.1.1 OTP (p. 26–27), §5.2 `IHOLD_IRUN`,
  `TPOWERDOWN`, `TSTEP`, `TPWMTHRS` (p. 28), §5.3 (p. 29), §5.5
  `CHOPCONF`, `PWM_SCALE`, `PWM_AUTO` (p. 32–34), §5.5.2 `PWMCONF`
  (p. 35–36), §5.5.3 `DRV_STATUS` (p. 37), §6 and §6.1 (p. 38–39),
  §6.2 (p. 40), §6.3 (p. 40–41), §6.3.1 (p. 42), §6.4 (p. 42–44),
  §6.5 (p. 44–45), §6.6 (p. 45), p. 47 (StealthChop parameters), §7
  and §7.1 (p. 48–51), §13.3 (p. 65), §16 Figures 16.1 and 16.2
  (p. 70–71).
- [AN-001: Parameterization of spreadCycle, Analog Devices](https://www.analog.com/en/resources/app-notes/an-001.html)
  (not read: the server did not answer; the datasheet refers to it on
  p. 50).
- [BIGTREETECH TMC2209 V1.3 schematic](https://github.com/bigtreetech/BIGTREETECH-Stepper-Motor-Driver/blob/master/TMC2209/V1.3/Schematic/TMC2209%20V1.3-SCH.pdf)
  (`SPREAD` through `R7` to `VIO`: "R7=20K SpreadCycle, R7=NC
  StealthChop"; sense resistors 0R11; `PDN_UART` 20 kΩ to GND).
- [BIGTREETECH TMC2209 V1.3 User Manual v1.00, 2024-01-26](https://github.com/bigtreetech/BIGTREETECH-Stepper-Motor-Driver/blob/master/TMC2209/V1.3/manual/BIGTREETECH%20TMC2209%20V1.3%20User%20Manual.pdf)
  (12–28 V, 2 A peak, UART default, `R10` pads).
- [Handson Technology 17HS4401S data sheet](https://www.handsontec.com/dataspecs/17HS4401S.pdf)
  (1.7 A, 1.5 Ω ±10%, 2.8 mH ±20%, 43 N·cm, 54 g·cm²).
- 42HS60-1504: the DEWO, Lunyee, Amazon and Jkong sources listed in
  [2026-11-21-42hs60-speed-limit.md](2026-11-21-42hs60-speed-limit.md#sources)
  (1.5 A, 2.5 Ω, 6 mH, 7 kg·cm).
- [StepperOnline 17HE19-2004S, 5-pack listing](https://www.omc-stepperonline.com/5-pcs-e-series-nema-17-bipolar-55ncm-77-88oz-in-2a-42x48mm-4-wires-w-1m-cable-connector-5-17he19-2004s)
  (55 N·cm, 2.0 A, 1.3 Ω, 2.4 mH; access refused, values from the
  search index).
- Bench results of 2026-12-09 and 2026-12-13 on the rig (`bench1`),
  given by the owner, and [RIG_GUIDE.md](../../RIG_GUIDE.md) (bench
  result of 2026-12-08).
- This repository: [src/tmc2209.c](../../src/tmc2209.c),
  [include/tmc2209.h](../../include/tmc2209.h),
  [src/tmc_uart.c](../../src/tmc_uart.c),
  [src/motion.c](../../src/motion.c),
  [src/rig_ctl.c](../../src/rig_ctl.c),
  [include/rig_ctl.h](../../include/rig_ctl.h),
  [src/rig_main.c](../../src/rig_main.c),
  [src/main.c](../../src/main.c),
  [include/ramp.h](../../include/ramp.h),
  [HARDWARE.md](../../HARDWARE.md),
  [RIG_GUIDE.md](../../RIG_GUIDE.md),
  [2026-11-21-speed-limit.md](2026-11-21-speed-limit.md),
  [2026-11-21-42hs60-speed-limit.md](2026-11-21-42hs60-speed-limit.md),
  [2026-11-26-motor-whine.md](2026-11-26-motor-whine.md).
