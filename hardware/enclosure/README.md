# Carrier board enclosure

This is the 3D-printed enclosure for the carrier board rev A
(`hardware/carrier-board/`). The source of truth is the Fusion design
**Carrier Board Enclosure** in the Fusion project `BlindsController2`.
All the files in this folder were exported on 2026-12-03 from version 11
of that design.

![Back wall and motor wall](renders/enclosure-back-left.png)
![Front wall and keypad wall](renders/enclosure-front-right.png)

The renders do not show the lid or the board.

## Files

| File | Content |
|---|---|
| `carrier-board-enclosure.step` | The base, the lid and the reference body of the board |
| `fusion/carrier-board-enclosure.f3d` | The Fusion archive of the design |
| `stl/enclosure-base.stl` | The base with the raised labels, for printing |
| `stl/enclosure-lid.stl` | The lid, for printing |

The STL files use millimetres and the coordinates of the design. The
floor of the base is at z = −2.5 mm. The underside of the lid is at
z = 30 mm. Turn the lid upside down in the slicer before you print it.

## Dimensions

| Item | Value |
|---|---|
| Inner size of the base | 116 × 64 × 30 mm |
| Outer size of the base, without the tabs | 121 × 69 × 32.5 mm |
| Outer size of the base, with the tabs | 152 × 69 × 32.5 mm |
| Wall, floor and lid thickness | 2.5 mm |
| Standoffs | 4, Ø6 × 4 mm, with a Ø1.8 × 5.5 mm hole |
| Clearance above the standoffs | 26 mm (for the TMC2209 heatsink) |
| Lid bosses | 4, Ø6 mm, in the corners, with a Ø1.8 × 10 mm hole |
| Holes in the lid | 4, Ø2.4 mm |

The standoffs align with the four M3 holes of the board. The board is
80 × 50 mm, and the corner holes are 4 mm from each edge. The USB-C edge
of the board is toward the back wall. The Ø1.8 mm holes are for M2
self-tapping screws.

## Connectors

Each external connector is a 15EDGWC through-wall plug with a 3.81 mm
pitch and a flange. The cutouts agree with the panel cutout drawing of
the seller:

- Cutout width: P × 3.81 + 11 + 0.2 mm (P is the number of pins).
- Cutout height: 12.1 + 0.2 mm.
- Flange screw holes: Ø2.3 mm, P × 3.81 + 16.45 mm between the centres.
  Use M2.5 screws. The screws cut their thread in the wall.
- The line of the flange screw holes is 4.85 mm above the bottom of the
  cutout and 20 mm above the floor.

| Connector | Wall | Position | Board connector |
|---|---|---|---|
| Power, 15EDGWC-2P | Back | 20 mm from the left end | J1 |
| Motor, 15EDGWC-4P | Left | Centre | J7 |
| Keypad, 15EDGWC-5P | Right | Centre | J8 |

The Ø2.3 mm holes are a design choice for M2.5 screws. The drawing of the
panel cutout gives no hole diameter.

## Labels

Raised labels are on the outer face of each connector wall, below the
flange. The text is Arial Black. The pin labels are 2.6 mm high, and the
names of the connectors are 3 mm high. The text is 0.4 mm above the face
of the wall. Each pin has a vertical label. The name of the connector is
below the pin labels.

The strokes of the letters are approximately 0.8 mm wide, which is two
lines of a 0.4 mm nozzle. Thus the printer can make each stroke clearly.
The labels are a part of the base body.

| Wall | Name | Pin labels, from left to right when you look at the wall |
|---|---|---|
| Back | 24V DC IN | 24V, GND |
| Left | MOTOR | A1, A2, B1, B2 |
| Right | KEYPAD | GND, LED, FN, UP, DN |

Connect each wire inside the enclosure to the plug position that its
label shows. The motor labels agree with J7. The keypad labels agree with
J8. The positive pin of the power plug has the label "24V", not "+24V",
because "+24V" is too long for the space below the flange.

These slicer settings make the labels clearer:

- Use a layer height of 0.12 mm or less for the bottom 12 mm of the
  base. Use the variable layer height function of the slicer.
- Use the Arachne wall generator.
- Do not put the seam on a wall that has labels.

## Wall mounting

You can attach the enclosure to a wall in two orientations. Each
orientation has two tabs, at diagonal positions on the left and right
walls. No tab is out of the plane of the other mounting face.

| Mount | Face on the wall | Tab positions |
|---|---|---|
| A | Underside | Left wall 50 mm from the front, right wall 12 mm from the front |
| B | Front wall | Left wall 6.5 mm above the floor, right wall 22 mm above the floor |

Do not put the back wall on the wall. The power connector is on the back
wall.

Each tab is 14 mm wide and 4 mm thick. Each tab has a Ø4.5 mm hole 8.5 mm
from the wall of the enclosure, with a 90° countersink of Ø8.5 mm. The
countersink is on the side away from the wall. Use 3.5 mm or 4 mm
countersunk screws with 5 mm Fischer plugs.

For mount B, install the screw of the right tab before you connect the
keypad plug. The path of that screw is near the keypad plug.

## Limits

- The enclosure has no vents. The TMC2209 heatsink was warm in the soak
  on an open bench.
- The enclosure has no opening for the USB-C connector of the XIAO.
  Remove the lid to flash the XIAO through USB.
- The enclosure was not printed or test-fitted.
