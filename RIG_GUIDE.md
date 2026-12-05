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

This is the first version of the rig firmware (ticket #31). It has only
the serial console and the `move`, `stop` and `status` commands. The
driver UART, the encoder, the limit switch, MQTT and the test profiles
come in later tickets.

The driver is disabled after each move. Hold at idle stays off until the
firmware sets `IHOLD` through UART (ticket #33).

**Bench result, 2026-11-21.** On the present test board, with the
17HS4401 gearbox unit and no load, `move 24000 150` turned the output
one revolution. `move -24000 150` turned it back to the start mark.

Set Vref to 1.92 V before the first move, if the coil is approximately
1.5 Ω. For a coil of approximately 2.6 Ω, refer to
[Setting Vref](HARDWARE.md#setting-vref-current-limit). At 1.2 V, the gearbox unit
did not turn at 150 µs, and it only vibrated at 1000 µs. A free motor
turned correctly, so the board and the firmware were not the cause.
Also make sure that the 24 V supply is on: without VM, the firmware
reports each move as complete, but the motor does not turn.

**WARNING:** Do not hang a load on the rig with this version. The driver
is disabled between the moves, and the load can turn the gearbox
backwards.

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
connects J9 pin 3 (D0) to J4 pin 4 (`TMC_UART`).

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
| 4.7 kΩ resistor (`RS-C-4K7-5%-0.5W`) | 1 (+2) | DS18B20 pull-up, in the harness. Add 2 for SDA and SCL if the AS5600 module has no pull-ups. | Have |
| JST XH 5-pin housing and crimp contacts | 1 | The plug for J8 | Check |
| 2.54 mm Dupont housings and crimp contacts | 4 positions | The plugs for J9 pins 1, 2, 4 and 5 | Check |
| U.FL antenna, 2.4 GHz | 1 | Wi-Fi (ticket #36) | Have |
| 5 L water container (80 g empty) | 1 | Test load | Have |
| AS5600 module HW-993 | 1 (+1 spare) | Angle of the spool tube, on bracket 2. It must operate at 3.3 V (VDD5V and VDD3V3 connected together). | Have |
| Diametric magnet, Ø4 × 1.5 mm | 1 | In the end of the spool tube (pocket Ø4.2 × 1.6 mm) | Have |
| DS18B20, TO-92 or a probe in a 6 mm metal tube | 1 | Motor case temperature | Have |
| Ball bearing 61804-2RS1 | 1 | Bracket 2, for the journal of the spool tube | Check |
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

The printed parts are in `hardware/rig/stl/`. The DS18B20 clip goes on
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
| `move <steps> <interval_us>` | Turn the motor by `<steps>` microsteps. A positive value turns in the + direction. A negative value turns in the − direction. `<interval_us>` is the step interval at cruise, from 40 to 1000 µs. |
| `stop` | Decelerate and stop the move. |
| `status` | Show the state (`idle` or `moving`) and the position in microsteps. |

The ramp is the same as on the blind: the first step is at 500 µs, and
the acceleration has 800 steps. At 1/8 microstep through the 1:15
reduction, one output revolution is 24 000 microsteps. The rig rejects a
move of more than 400 000 microsteps.

The words are case-sensitive. The rig rejects a command that is not
correct and tells you why.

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

The rig writes each record as one line: the topic, a space, and a JSON
object. Later, the MQTT adapter (ticket #36) sends the same records to
the broker. The topics then also contain the unit, for example
`rig/<unit>/move` (ticket #33).

| Topic | When | Fields |
|---|---|---|
| `rig/status` | At each change of state, and for `status` | `state`, `position` |
| `rig/move` | At the end of each move | `from`, `target`, `end`, `interval_us`, `completed` |
| `rig/reply` | The answer to a command | `ok`, `text` |

An example session:

```text
move 24000 150
rig/status {"state":"moving","position":0}
rig/move {"from":0,"target":24000,"end":24000,"interval_us":150,"completed":true}
rig/status {"state":"idle","position":24000}
move 100 20
rig/reply {"ok":false,"text":"move: interval_us must be 40..1000"}
```

`completed` is `false` when `stop` stopped the move before the target.

## Host tests

The command parser, `rig_ctl` and the record text have host tests in
`test/test_rig_ctl/`. Run all the host tests:

```bash
pio test -e native
```
