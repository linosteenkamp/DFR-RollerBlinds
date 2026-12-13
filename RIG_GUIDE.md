# Gearbox test rig guide

This guide tells you how to wire the test rig board, and how to build,
flash and use the test rig firmware.
The test rig measures the top speed and the wear of a gearbox unit. The
design is in the spec
[docs/superpowers/specs/2026-11-21-gearbox-test-rig-design.md](docs/superpowers/specs/2026-11-21-gearbox-test-rig-design.md)
(the master copy is issue #27).

The rig firmware is a separate PlatformIO env in this repository. It has
no Zigbee and no keypad. It uses the same `motion`, `ramp` and
`rf_switch` modules as the blind firmware.

## Status

The rig firmware has the serial console, the driver UART (ticket #33),
the unit selection, the hold rules, Wi-Fi and MQTT (ticket #36), and the
top limit switch with the home step (ticket #35), the temperature and
driver-prewarning pauses (ticket #37), the AS5600 lost-step check
with the interrupted-run check (ticket #34), and the weight, the
baseline step, the backlash measurement and the summary of each unit
(ticket #38). The test profiles come in later tickets.

The firmware writes the TMC2209 registers through UART and reads them
back. After a move, the driver stays enabled at the hold current
(`IHOLD` 16), so that the load cannot turn the gearbox backwards. Only
`release` and a driver fault disable the driver.

**Bench result, 2026-11-21 (ticket #31, before UART).** On the old test
board, with the 17HS4401 gearbox unit and no load, `move 24000 150`
turned the output one revolution. `move -24000 150` turned it back to
the start mark.

Set Vref to 1.92 V before the first move. The firmware sets
`I_scale_analog`, so Vref is the scale of the current, and `IRUN`
sets the current of each unit. At 1.2 V, the gearbox unit did not turn
at 150 µs, and it only vibrated at 1000 µs.

**WARNING:** Do not hang a load on the rig before you test the limit
switch (refer to [Bench check of the limit switch](#bench-check-of-the-limit-switch)).
On `bench1`, the switch is on its NO contact. Then a broken switch wire
does not stop the rig, and the container can go into the spool.

## Wiring

Since 2026-12-05, the rig board is the first carrier board rev A
(`bench1` in z2m). The XIAO, the TMC2209, the 5 V regulator and the
USB backfeed diode are on the carrier board. Thus the rig adds only a
1 kΩ resistor, a wire, a header and the harness to the sensors.

This diagram shows the rig on the carrier board, with the pin map of the
spec. The parts in teal are new for the rig. The other parts are the
carrier board as it is.

![Rig board wiring](docs/wiring/rig-wiring.svg)

This diagram shows the single-wire UART of the driver. D10 sends
through 1 kΩ, and D0 receives on the same wire. On the carrier board,
the 1 kΩ is a 0603 resistor across JP1. A wire on the bottom side
connects J9 pin 3 (D0) to J4 pin 4 (`TMC_UART`). On `bench1`, the 1 kΩ
is in a wire from D10 to the first PDN pin, and a second wire connects
J9 pin 3 to the same pin. This is electrically the same.

![The driver UART line: D10 through 1 kΩ, D0 direct, to the first PDN pin](docs/wiring/rig-uart.svg)

The AS5600 is on D6 (SDA) and D2 (SCL). The keypad RC filter of the
carrier board puts 100 nF on D3, D4 and D5. These capacitors make the
I²C edges too slow. The filter on D3 is satisfactory for the limit
switch. The rig has no status LED, because D2 is SCL.

**The HTML page is the master.** `docs/wiring/rig-wiring.html` has the
two diagrams, the XIAO header table, the connectors, the steps that
prepare the carrier board and the checks before power. Open it in a
browser. To change the wiring:

1. Change the HTML.
2. Extract the SVGs again:

   ```bash
   python3 tools/extract_wiring_svg.py docs/wiring/rig-wiring.html
   ```

3. Commit the HTML and the SVGs together.

The pin map is in three places: the spec, the HTML page, and
`src/rig_main.c`. If you change a pin, change the three places. Then
extract the SVGs again.

## Parts list

"Have" means that you have the part now. "Buy" means that you must get
it. "Check" means that you possibly have it: make sure before you order.

| Part | Quantity | Function | Status |
|---|---|---|---|
| Carrier board rev A, `bench1`, with its XIAO ESP32C6 and TMC2209 V1.3 | 1 | The rig board | Have |
| Gearbox unit with a 17HS4401 | 1 | Unit 1 | Have |
| Gearbox unit with a 42HS60-1504JA05-D20-03 | 1 | Unit 2 | Have |
| Motor cable for each unit, with a label | 2 | J7 to the motor. The two cables are not interchangeable. | Have |
| KW11-2 microswitch with a roller lever | 1 | Top limit switch, in the V-guide | Have |
| 24 V PSU (LRS-50-24) | 1 | Power, to J1 | Have |
| 1 kΩ resistor, 0603 | 1 | UART TX, across JP1 | Buy |
| 1×7 male header, 2.54 mm | 1 | J9 | Check |
| 4.7 kΩ resistor (`RS-C-4K7-5%-0.5W`) | 1 (+2) | DS18B20 pull-up, in the harness or on the carrier board (only one). Add 2 for SDA and SCL if the AS5600 module has no pull-ups. | Have |
| JST XH 5-pin housing and crimp contacts | 1 | The plug for J8 | Check |
| 2.54 mm Dupont housings and crimp contacts | 4 positions | The plugs for J9 pins 1, 2, 4 and 5 | Check |
| U.FL antenna, 2.4 GHz | 1 | Wi-Fi (ticket #36) | Have |
| 5 L water container (80 g empty) | 1 | Test load | Have |
| AS5600 module HW-993 | 1 (+1 spare) | Angle of the spool tube, on bracket 2. It must operate at 3.3 V (VDD5V and VDD3V3 connected together). | Have |
| Diametric magnet, Ø5.9 × 2.5 mm, N35SH | 1 | In the end of the spool tube (pocket Ø6.1 × 2.5 mm). The Ø4 × 1.5 mm magnet of the AS5600 kit is too weak: the status shows `none`. | Have |
| DS18B20, TO-92 or a probe in a 6 mm metal tube | 1 | Motor case temperature | Have |
| Printed bushing, bore 20.10 mm (`hardware/rig/stl/rig-bushing-bore-20.10.stl`) | 1 | Bracket 2, for the journal of the spool tube. It replaces the ball bearing 61804-2RS1, which had too much play. A bore of 20.25 mm is also in the folder. | Have |
| 4-core cable | 0.5 m | AS5600 to J8 and J9 | Buy |
| 2-core and 3-core cable | 1 m each | KW11-2 to J8, DS18B20 to J9 | Check |
| Braided cord, 2 mm (for example Dyneema), rated 20 kg or more | 3 m | Spool to the container. Tie it to the centre of the handle bar. | Buy |
| M4 bolts, nuts and washers. Measure the length on the housing. | 4 | Gearbox housing to bracket 1 | Buy |
| M2.5 × 8 screws with washers | 4 | HW-993 to bracket 2 (Ø2.1 pilot holes, Ø4.1 holes in the module) | Buy |
| M2 screws and nuts | 2 | KW11-2 to the V-guide | Buy |
| Countersunk wood screws, 4 × 20 mm | 8 | The feet of the two brackets | Buy |
| Countersunk wood screws, 4 × 16 mm | 7 | The cord slot insert (3) and the V-guide (4, from below) | Buy |
| Cable tie, 200 × 4.8 mm, nylon | 1 | Holds the DS18B20 clip on the motor | Check |
| Thermal paste | 1 | Between the DS18B20 and the motor case | Check |
| Board, 200 × 900 × 20 mm, and 2 clamps | 1 | The rig base on the work surface | Have |
| Soft pad (foam or a towel) | 1 | Under the container, in case it falls | Check |

The printed parts are in `hardware/rig/stl/`, and the print plates are
in `hardware/rig/print/`. Refer to
[hardware/rig/README.md](hardware/rig/README.md). The DS18B20 clip goes on
the top face of the motor, at the middle of the motor length. Put a
small quantity of thermal paste on the sensor. Then tighten the cable
tie in the groove above the sensor. Print the clip in PETG or ASA,
because the motor case can be hotter than the softening temperature of
PLA.

## Build and flash

**CAUTION: Connect USB before the 24 V supply.** When 24 V is on, the
buck puts approximately 4.7 V on the USB VBUS line through the 1N5822.
A USB-C port on the Mac then does not start the connection, and the
board does not appear. This occurred on 2026-11-21 with the Mac
connected directly.

1. Disconnect the 24 V supply.
2. Connect the XIAO ESP32C6 of the rig board to the Mac with a USB-C cable.
3. If macOS asks "Allow accessory to connect?", click Allow.
4. Connect the 24 V supply.
5. Build the rig firmware, flash it, and open the serial monitor:

   ```bash
   pio run -e seeed_xiao_esp32c6_rig -t upload -t monitor
   ```

6. Make sure that the monitor shows the line `test rig ready`.

The env `seeed_xiao_esp32c6_rig` sets two build values:

- `FW_APP=rig` selects the rig source files in `src/CMakeLists.txt`.
- `RAMP_MIN_CRUISE_US=40u` sets the fastest step interval to 40 µs for
  the speed sweep. The blind keeps 60 µs. A build of the rig that
  does not get this flag stops with an error.

To put the blind firmware back on the board, flash the env
`seeed_xiao_esp32c6_zigbee`. Refer to [DEVELOPER_GUIDE.md](DEVELOPER_GUIDE.md).

## Serial commands

Type a command in the serial monitor. Then push the Enter key. The monitor
shows what you type (`monitor_echo = yes`).

| Command | Effect |
|---|---|
| `move <steps> <interval_us>` | Turn the motor by `<steps>` microsteps. A positive value turns in the + direction. A negative value turns in the − direction. `<interval_us>` is the step interval at cruise, from 40 to 1000 µs. The rig accepts a move only when a unit is set and the driver is ready. |
| `stop` | Decelerate and stop the move. The driver holds after the stop. |
| `status` | Show the state, the position, the unit, the driver, and the last `DRV_STATUS` and `SG_RESULT`. |
| `unit <1\|2>` | Set the installed unit. Refer to [Change the unit](#change-the-unit). |
| `release` | Disable the driver. The motor turns freely. The next `move` enables it again. |
| `continue` | Clear a driver fault. The firmware writes the registers again. |
| `mode <stealth\|spread>` | Select StealthChop2 (the default, as on the blind) or SpreadCycle. The mode is not kept after a reset. |
| `home` | Find the top limit switch, and set position 0. Refer to [The home step](#the-home-step). |
| `tolerance <microsteps>` | Set the lost-step tolerance of the installed unit, 6 to 24 000. NVS keeps it. The default is 128. Refer to [Lost steps](#lost-steps). |
| `temp <pause_c> <resume_c>` | Set the limits of the temperature pause, in °C, until the next reset. The default is `temp 65 55`. Refer to [The pause](#the-pause). |
| `weight <kg>` | Set the load on the cord, 0 to 20 kg, for example `weight 4` or `weight 0.75`. NVS keeps it. Each record carries it. |
| `pad <mm>` | Set the depth of the floor pad below position 0, 100 to 1750 mm. NVS keeps it. The default is 1600. |
| `baseline` | Measure the normal difference and set the tolerance of the unit. Refer to [The baseline step](#the-baseline-step). |
| `backlash` | Measure the backlash with the load on the pad. Refer to [The backlash measurement](#the-backlash-measurement). |
| `summary` | Send the totals and the fault log of the unit. Refer to [The summary](#the-summary). |

The ramp is the same as on the blind: the first step is at 500 µs, and
the acceleration has 800 steps. At 1/8 microstep through the 1:15
reduction, one output revolution is 24 000 microsteps. The rig rejects a
move of more than 400 000 microsteps.

The words are case-sensitive. The rig rejects a command that is not
correct and tells you why.

### Units

| Unit | Motor | `IRUN` | Current (RMS, Vref 1.92 V) |
|---|---|---|---|
| 1 | 17HS4401 | 31 | 1.36 A |
| 2 | 42HS60 | 27 | 1.19 A |

The two units use `IHOLD` 16, `IHOLDDELAY` 6 (a gradual decrease of
approximately 2 s) and `TPWMTHRS` 0. NVS keeps the unit (namespace
`rig`). The blind firmware uses the namespace `blind`, so the rig does
not change the blind data of the board.

### Change the unit

**CAUTION: Put the container on the soft pad before you send
`release`. When the driver is disabled, the load can turn the gearbox
backwards.**

1. Lower the container onto the soft pad.
2. Send `release`.
3. Disconnect the 24 V supply.
4. Remove the 4 M4 bolts, and replace the gearbox unit.
5. Connect the motor cable of the new unit to J7.
6. Connect the 24 V supply.
7. Send `unit 1` or `unit 2`.
8. Make sure that the reply shows the correct motor and `IRUN`.

After a unit change, the status shows `"home_required":true`. Send
`home`.

### The driver

The firmware examines the driver each second.

| Driver state | Meaning | What the rig does |
|---|---|---|
| `down` | No unit, no reply (no VM), or a register read back with a wrong value | It rejects `move`. It tries to write the registers again each second. |
| `ready` | The registers were written and read back | It accepts `move`. |
| `fault` | Overtemperature (`ot`), a short circuit (`s2g`, `s2vs`), `drv_err`, or an open load | It stops the move and disables the driver. It rejects `move` until `continue`. |

The datasheet says that the open-load flags (`ola`, `olb`) can be wrong
at standstill and in fast motion. Thus an open load is a fault only in a
move at 300 µs or slower, and only when two reads in sequence show it.

When VM goes off and on, the TMC2209 sets all its registers to their
reset values (`GSTAT.reset`). The firmware stops the move and writes the
registers again. Three failed reads in sequence also stop the move.

### Bench check of the UART

1. Connect USB, then 24 V.
2. Send `unit 1`.
3. Make sure that the reply shows `driver ready`.
4. Send `status`. Make sure that `"driver":"ready"` is in the status.
5. Send `move 24000 300`. After the move, turn the output shaft by hand.
   The motor resists the turn.
6. Send `release`. Turn the output shaft by hand. It turns freely.
7. Disconnect the 24 V supply. Make sure that an event `driver_down`
   comes in 3 seconds.
8. Connect the 24 V supply. Make sure that an event `driver_ready`
   comes.

If the driver stays `down` with the text `write 0x00 failed (0x108)`,
the echo is not correct. Measure the 1 kΩ from D10 to J4 pin 4 and the
wire from J9 pin 3 to J4 pin 4. Then install the XIAO, and measure its
D0 pin to J9 pin 3. Expect 0 Ω. On `bench1`, a bad contact in the XIAO
socket gave 260 kΩ. With the text `read 0x02 failed (0x107)`, the driver
does not reply. Make sure that VM is 24 V.

### The top limit switch

The KW11-2 connects D3 (J8 pin 3) to GND (J8 pin 1). The firmware reads
it each 1 ms, with a 10 ms filter. "Open" means that the container is at
the top.

| Wiring | At the top | A broken wire |
|---|---|---|
| NC contact (the spec) | Stops the rig | Stops the rig |
| NO contact (`bench1` now) | Stops the rig | **Is not found** |

`LIMIT_NORMALLY_OPEN` in `src/rig_main.c` selects the contact. It is
`true` for `bench1`. Move the wire to NC, then set it to `false`.

When the switch opens outside a home step, the rig stops the motor at
the next step, with no ramp. The driver holds. The rig sends the event
`limit_fault`. Then:

- The rig rejects a move up. It accepts `home`.
- The rig accepts a move down.
- `continue` clears the fault, but only when the switch is closed.

### The home step

`home` sets position 0 at the top limit switch. + is up.

1. The rig lifts at 300 µs until the switch opens. Then it stops at once.
2. It moves down at 1000 µs until the switch closes. Position 0 is where
   the switch closes.
3. It moves down 2400 microsteps more, clear of the switch.
4. It sends the event `home_done`, and the status shows
   `"home_required":false`.

When the switch is open at the start, the rig starts at step 2. A home
step also clears a limit fault. `stop`, a fault, or a switch that opens
in step 3 ends the home step with the event `home_failed`. The rig also
sends `home_failed` when the switch does not open in 400 000
microsteps, or does not close in 24 000 microsteps.

### Bench check of the limit switch

1. Send `move 120000 300`. Push the lever. The motor stops at once, and
   the event `limit_fault` comes.
2. Release the lever. Send `move 100 300`. The rig rejects it.
3. Send `continue`. The reply shows `the limit fault is clear`.
4. Send `home`. Push the lever for 2 s, then release it. The motor stops,
   then turns slowly down, then stops. The event `home_done` comes.
5. With NC wiring only: disconnect a switch wire. The event
   `limit_fault` comes.

**Bench result, 2026-12-06 (`bench1`, 17HS4401 with no gearbox, switch
on NO).** Steps 1 to 4 passed. Step 5 is not possible with NO wiring.

### The pause

The pause protects the PETG housing and the driver. A DS18B20 on D1 (J9
pin 4) reads the motor case temperature each 2 s. The rig pauses for
each of these causes:

| Cause | Pause | Continue |
|---|---|---|
| The motor case is at or above 65 °C | Yes | Below 55 °C |
| The driver prewarning `otpw` is set in `DRV_STATUS` | Yes | When `otpw` is clear |
| No valid temperature for 10 s (no sensor, a CRC error, a broken wire) | Yes | At the next valid read |

A pause does not stop the current move. The move finishes, and the
driver holds at `IHOLD`. Then the rig rejects `move` and `home`, and the
reply gives the cause. The rig sends the event `pause` with the cause,
and the event `resume` when the pause ends. The status and the `move`
record have `temp_c` (`null` when there is no valid temperature), and
the status has `paused`.

A DS18B20 reads 85.0 °C at power-on, before its first conversion. The
rig ignores this value.

The 4.7 kΩ pull-up goes from J9 pin 4 (DQ) to J9 pin 1 (3V3). If the
pull-up goes to a different pin, DQ stays low and the rig pauses with
"no temperature".

### Bench check of the pause

1. Send `status`. Make sure that `temp_c` shows the room temperature.
2. Send `temp 30 28`.
3. Hold the probe in your hand. Above 30 °C, the event `pause` comes.
4. Release the probe. Below 28 °C, the event `resume` comes.
5. Reset the rig. The limits go back to 65 °C and 55 °C.

**Bench result, 2026-12-06 (`bench1`).** The room read 26.0 °C. The
rig paused at 30.4 °C and continued at 27.9 °C. In a second check with
24 V and the motor, the rig paused at 30.3 °C during `move -400000 300`.
The move finished at its target, the driver held, and the rig rejected
the next `move` with the cause. It continued at 27.9 °C. The `otpw`
pause has host tests only.

### Lost steps

An AS5600 reads the angle of the spool tube (output). A diametric
magnet (Ø5.9 × 2.5 mm) is in the end of the tube. The
sensor is in bracket 2. One output revolution is 4096 counts and
24 000 microsteps, so one count is 5.86 microsteps.

During each move, a sampler reads the angle and the step count each
1 ms. The first sample of the move sets the offset. When the angle and
the steps differ by more than the tolerance, the rig stops the motor at
the next step, with no ramp. The driver holds. The rig sends a
`rig/<unit>/loss` record with the position, the move, the size of the
loss and the angle. A loss sets `"home_required":true`, because the
step count is then wrong.

The tolerance is 128 microsteps (about 22 counts) for each unit until
the baseline step (ticket #38) sets it. The tolerance must be more
than the backlash and the lag in a ramp. At the first sample of a
move, the gears can be against the other side. At 64 microsteps, each
reversal stopped with a false loss. A unit keeps its value in NVS:
a unit that has a value from before this change keeps it. Send
`tolerance 128` to change it. The status shows `angle`,
`magnet` and `tolerance`.

| `magnet` | Meaning |
|---|---|
| `ok` | The angle is correct |
| `none` | The AS5600 finds no magnet: the gap is too large, or the magnet is not diametric |
| `weak`, `strong` | The magnet is too far or too near |
| `no_reply` | No I²C reply from the AS5600 |

**CAUTION: Make sure that `magnet` is `ok` before a test.** With
`none`, the angle does not follow the output, and each move stops with
a false loss.

`ENC_SIGN` in `src/rig_main.c` is +1: the angle increases with a move
up. A bench check on 2026-12-06 confirmed it.

### The interrupted-run check

NVS keeps the state of the last move: "moving" at the start, and the
position and the angle at the end. At boot, when the first angle is
available:

- If a move did not end (a power loss or a reset in a move), the rig
  sends the event `interrupted_run`. A home step is necessary.
- If the angle changed by more than the tolerance while the rig was
  off, the rig sends `interrupted_run`. A home step is necessary.
- If not, the rig sends `run_restored` and uses the position from NVS.
  A home step is not necessary.

The rig restores a position only after a home step. A unit change, a
loss, or an end of a move with no good angle stores the position as
not known.

The rig sends the boot event before MQTT is connected. The publish
queue keeps the records until the connection comes up (16 records).
Thus the broker gets the event after `rig/online true`, also after a
power loss with no USB (ticket #41).

### Bench check of the AS5600

1. Send `status`. Make sure that `"magnet":"ok"`.
2. Send `move 6000 300`. The angle increases by about 1024 counts.
3. Send `move -6000 300`. The angle goes back.
4. Send long moves at the speeds of the next test. Make sure that no
   move stops with a false loss.

**Bench result, 2026-12-06 (`bench1`).** With the magnet held by hand
against the chip, `magnet` was `ok`. A move with the magnet held still
stopped after 73 microsteps with a loss of −66. In the rig, the magnet
was 1.5 mm from the chip and the status showed `none`: the angle moved
only 55 % of the real turn. The spool tube nose was made 0.75 mm longer
(about 0.75 mm gap). Do the check again after the new tube is printed.

**Bench result, 2026-12-08 (`bench1`, 42HS60 on unit 2).** With the
Ø5.9 × 2.5 mm magnet and the printed bushing, `magnet` was `ok`. Four
moves of 6000 microsteps changed the angle by 1023, 1017, 1026 and 1024
counts. After one revolution the angle was 3 counts from the start.
The backlash was approximately 53 microsteps (9 counts). With the
tolerance at 64, each reversal stopped with a false loss. At 128, the
moves had no false loss:

| Load | StealthChop | SpreadCycle |
|---|---|---|
| None | 100 µs | 60 µs (40 µs: lag more than 128, no lost step) |
| Container with approximately 0.75 L | 90 µs (80 µs: real lost steps) | 50 µs (40 µs: lag more than 128, no lost step) |

To find a real lost step after a loss, move back slowly to a known
position and compare the angle. The test with the full 5 L is not
done.

### The baseline step

The baseline step measures the normal difference between the angle and
the steps, and sets the tolerance from it (spec, stories 27 to 29).

1. Hang the heaviest weight of the next test.
2. Send `weight <kg>` with that weight.
3. Send `home`.
4. Send `baseline`.

The rig does 3 cycles of 2 revolutions down and up at 300 µs. Then it
sets the tolerance to the largest difference plus 2 counts (12
microsteps). NVS keeps the tolerance for the unit. The record
`rig/<unit>/baseline` gives the result:

- `peak`: the largest difference, in microsteps.
- `tolerance`: the new tolerance.
- `single_stall`: `true` when the rig always finds one motor stall (32
  microsteps). This is true only when 32 less `peak` is more than the
  tolerance.

The status shows `"baseline_required":true` until a unit has a
baseline. The test profiles (tickets #39 and #40) will not start on
such a unit. A `tolerance` command after the baseline overrides the
value.

**CAUTION: Do not use the baseline tolerance for a speed test.** The
baseline is at 300 µs. At a high speed, the lag in a ramp was more than
128 microsteps with no lost step (bench, 2026-12-08). Ticket #39 sets
the tolerance of the speed test.

The moves of a procedure use a tolerance of 256 microsteps. A tooth
jump (133 or 400 microsteps) or a series of stalls stops the procedure
with the event `baseline_failed` or `backlash_failed`.

### The backlash measurement

The backlash measurement puts the container on the floor pad, so that
the cord is slack (spec, stories 35 to 37).

1. Put the soft pad under the container.
2. Make sure that `pad` is the distance from position 0 to the pad.
3. Send `home`.
4. Send `backlash`.

The rig lowers the container to the pad depth and 10 mm more, at 300
µs. Then it does 3 repeats of a slow move up and a slow move down, 1200
microsteps each, at 1000 µs. Each move starts with a reversal. The
motor turns through the gap before the output moves, so the largest
difference of the move is the backlash. These moves have no loss check.
Then the rig winds the container back up to the start position.

The record `rig/<unit>/backlash` gives the result:

- `values`: the 3 repeats, in microsteps. Each is the mean of the move
  up and the move down.
- `mean` and `spread` (the largest value less the smallest).
- `baseline`: the first good measurement of the unit. NVS keeps it.
- `ratio`: `mean` divided by `baseline`.
- `load_on`: `true` when the mean is less than 2 counts. Then the load
  probably still hangs, and the value is not a backlash. Make `pad`
  larger.
- `saturated`: `true` when a value got to the length of the move. Then
  the backlash can be larger than the value.

A result with `load_on` or `saturated` does not become the baseline.
On the bench of 2026-12-08, the backlash of the 42HS60 unit with no
load was approximately 53 microsteps.

The rig converts the pad depth with 106.8 mm of cord for each
revolution (the cord on the 32 mm tube). More layers of cord on the
tube make each revolution longer.

### The summary

NVS keeps a summary for each unit. The two units never mix.

- `starts`: the moves started.
- `reversals`: the moves in the other direction from the move before.
- `cycles`: the wear-test cycles (ticket #40).
- `revs`: the output revolutions.
- `run_h`: the hours with the motor in motion.
- `faults`: the entries added to the fault log.

The status shows these totals. The fault log keeps the last 32
entries: each `loss`, `driver_fault`, `driver_down`, `limit_fault`,
`interrupted_run`, `home_failed` and `procedure_failed`. Each entry has
the time from SNTP (`t`, UTC seconds; 0 before SNTP set the clock), the
kind (`k`) and a value (`v`). The rig saves the summary at each fault,
after each 10 minutes of motor time, and at a unit change.

`summary` sends the fault log in up to 4 records `rig/<unit>/summary`,
with 8 entries in each, the oldest first. Each record has the totals,
`part` and `parts`.

## Network (Wi-Fi and MQTT)

The rig takes commands from MQTT and sends its records to the Mosquitto
broker on the Pi (`192.168.1.3:1883`). A logger on the Pi writes the
records to a file. After the provisioning, the rig needs USB only to
flash new firmware.

The broker has a user `rig` for the rig. Its password is in
`~/.config/dfr-rig/rig.env` on the Mac (mode 600). This file is not in
the repository.

### Provision the rig

1. Add the Wi-Fi settings to `~/.config/dfr-rig/rig.env`:

   ```text
   RIG_WIFI_SSID=<the network name>
   RIG_WIFI_PASS=<the network password>
   ```

   The ESP32-C6 uses only 2.4 GHz. A value that starts with `op://` is a
   1Password reference, and the script reads it with `op read`.
2. Close the serial monitor.
3. Run the provisioning script:

   ```bash
   ~/.platformio/penv/bin/python tools/rig_provision.py
   ```

The script sends `wifi` and `mqtt`, resets the rig, and sends `net`
until MQTT is up. It never shows a password.

**CAUTION: Put the load on the floor before a reset.** At a reset, the
driver is disabled until the next move. A load can then turn the gearbox
backwards.

### Network commands (serial only)

| Command | Effect |
|---|---|
| `wifi <ssid> <password>` | Save the Wi-Fi settings. Use `""` as the password for an open network. |
| `mqtt <uri> <user> <password>` | Save the broker settings, for example `mqtt mqtt://192.168.1.3:1883 rig <password>`. |
| `net` | Show Wi-Fi, MQTT, the time, and the saved settings. It never shows a password. |

A word can be in double quotes, for a space in it. A word cannot contain
a double quote. The rig uses new settings at the next reset. These three
commands do not operate from MQTT: a password must not go through the
broker.

### MQTT topics

| Topic | Direction | Content |
|---|---|---|
| `rig/cmd` | To the rig | One command line, for example `move 24000 150`. All the commands except `wifi`, `mqtt` and `net`. |
| `rig/reply`, `rig/status`, `rig/<unit>/...` | From the rig | The records in [Output](#output). `rig/status` is retained. |
| `rig/online` | From the rig | `true` (retained) when the rig connects. The broker sets `false` when the rig disconnects. |

Send a command from the Pi:

```bash
mosquitto_pub -h localhost -u rig -P <password> -t rig/cmd -m "status"
```

If `net` shows `wifi down` and the log shows `wifi down (reason 201)`,
the rig did not find the network. Make sure that the antenna is fully
engaged on the U.FL connector. On 2026-12-06 the rig found no network
at all until the antenna was installed again. The ESP32-C6 uses only
2.4 GHz.

When Wi-Fi or the broker stops, the rig continues. It keeps the
records in a queue of 16, and sends them when the network returns.
When the queue is full, it drops the new records. The serial console
continues to show all the records.

### The logger on the Pi

The service `rig-logger` writes each `rig/#` message to
`~/rig-log/rig.log` on the Pi. Each line has the time, the topic and
the JSON. The service file is `tools/rig-logger/rig-logger.service`.
The broker password is in `~/.config/rig-logger-xdg/mosquitto_sub`
(mode 600) on the Pi. The service does not change z2m or Mosquitto.

To install it again:

1. Copy the service file to `/etc/systemd/system/` on the Pi.
2. Write `-u rig` and `-P <password>` on two lines in
   `~/.config/rig-logger-xdg/mosquitto_sub`.
3. Start the service:

   ```bash
   sudo systemctl daemon-reload
   sudo systemctl enable --now rig-logger
   ```

To read the log:

```bash
tail -f ~/rig-log/rig.log
```

The file has no rotation. Examine its size during long tests.

## Cycle script

`tools/rig_cycle.py` runs back-and-forth cycles through the serial
console. Each cycle is one move forward and one move back. The script
stops at a move that is not complete, at a rejected command, or when the
position does not come back to the start.

1. Close the serial monitor. Only one program can use the port.
2. Run the script, for example 50 cycles of ±10 revolutions at 100 µs:

   ```bash
   ~/.platformio/penv/bin/python tools/rig_cycle.py --cycles 50 --revs 10 --interval 100
   ```

3. To stop, push Ctrl+C. The script sends `stop`.

The script rests 30 s after each move (`--pause`). The driver is
disabled during the rest, so the motor cools. With 2 s of rest, a
17HS4401 at 100 µs became too hot to hold after 7 cycles of ±10
revolutions.

The firmware has no feedback. The script cannot see a stall, so watch
the mark.

## Output

The rig writes each record as one line on the serial console: the topic,
a space, and a JSON object. It also sends each record to the broker,
with the same topic and JSON. The topics of a unit have the unit number
in them.

| Topic | When | Fields |
|---|---|---|
| `rig/status` | At each change of state, and for `status` | `state`, `position`, `unit`, `motor`, `driver`, `enabled`, `mode`, `home_required`, `drv_status`, `sg_result`, `limit`, `limit_fault`, `homing`, `temp_c`, `paused`, `angle`, `magnet`, `tolerance`, `weight`, `baseline_required`, `procedure`, `starts`, `reversals`, `cycles`, `revs`, `run_h`, `faults` |
| `rig/<unit>/move` | At the end of each move | `from`, `target`, `end`, `interval_us`, `completed`, `temp_c`, `weight` |
| `rig/<unit>/event` | `driver_ready`, `driver_down`, `driver_fault`, `limit_fault`, `home_done`, `home_failed`, `pause`, `resume`, `interrupted_run`, `run_restored`, `baseline_failed`, `backlash_failed` | `event`, `drv_status`, `text`, `weight` |
| `rig/<unit>/loss` | At a lost step | `position`, `from`, `target`, `interval_us`, `loss`, `angle`, `tolerance`, `weight` |
| `rig/<unit>/baseline` | At the end of a baseline step | `cycles`, `interval_us`, `peak`, `tolerance`, `single_stall`, `weight` |
| `rig/<unit>/backlash` | At the end of a backlash measurement | `values`, `mean`, `spread`, `baseline`, `ratio`, `pad_mm`, `load_on`, `saturated`, `weight` |
| `rig/<unit>/summary` | For `summary` | `part`, `parts`, the totals, `log` (`t`, `k`, `v`), `weight` |
| `rig/reply` | The answer to a command | `ok`, `text` |

An example session:

```text
unit 1
rig/1/event {"event":"driver_ready","drv_status":"0x00000000","text":""}
rig/reply {"ok":true,"text":"unit: 1 (17HS4401, IRUN 31), driver ready, a home step is required"}
rig/status {"state":"idle","position":0,"unit":1,"motor":"17HS4401","driver":"ready","enabled":false,"mode":"stealth","home_required":true,"drv_status":"0x00000000","sg_result":0,"limit":"closed","limit_fault":false,"homing":false,"temp_c":26.0,"paused":false,"angle":1205,"magnet":"ok","tolerance":64}
move 24000 150
rig/status {"state":"moving","position":0,...}
rig/1/move {"from":0,"target":24000,"end":24000,"interval_us":150,"completed":true}
rig/status {"state":"idle","position":24000,...,"enabled":true,...}
```

`completed` is `false` when `stop` or a fault stopped the move before
the target.

## Host tests

The command parser, `rig_ctl` and the record text have host tests in
`test/test_rig_ctl/`. The TMC2209 datagrams and register values have
host tests in `test/test_tmc2209/`. The network commands have host
tests in `test/test_rig_net/`. Run all the host tests:

```bash
pio test -e native
```
