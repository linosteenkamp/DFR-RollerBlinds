# Wrap-spring brake concept: print files

These files are a first test of a wrap-spring no-back brake (issue #42).
The source is the Fusion design "Wrap-spring brake concept" in the
project BlindsController2. The spring comes from a 32 mm chain-blind
control unit (wire 1.1 mm, outside diameter 18.5 mm, length 10 mm).

The files are in the assembly frame of the gearbox. Turn each part in
the slicer as the table shows.

| File | Part | Print orientation |
|---|---|---|
| `drum-shaft-extension.stl` | The shaft extension with the brake cavity and the output rib. The rib is 12.5 mm wide at the spring and 14 mm wide at the wall, the same as the rib of the chain unit. The rib goes down to the floor of the cavity. The tube-fin slot is on the same side as the rib, so the rib is the floor of the slot. The outside is the same as `../stl/shaft-attachment.stl`, turned 180°. The lip at the gearbox end is removed, so that the drum goes over the input sleeve. | Floor on the bed, cavity open at the top. |
| `input-sleeve.stl` | The input sleeve. The C wall is 2.15 mm thick, the same as the chain unit. The opening for the spring tangs has radial edges at ±54.5° (18.9 mm wide at the outside). Fillets: 1.2 mm at the two corners of the opening, 0.8 mm at the inside root of the wall. Its key engages the slot in the driven gear. | On its side: axis flat on the bed, opening up. Use tree supports. Refer to the note below. |
| `input-sleeve-wide-opening.stl` | The same sleeve with the opening at ±60°. Use it if the tangs do not go into the opening of `input-sleeve.stl`. | The same as `input-sleeve.stl`. |
| `core-d16.0.stl`, `core-d16.2.stl`, `core-d16.4.stl` | The fixed core, in three diameters. A flange (18.2 mm, 1.2 mm thick) at the gearbox end stops the spring. The D-hole has 5 crush ribs: 2 on the flat (0.2 mm into the boss) and 3 on the round (0.1 mm into the boss). The ribs prevent free turn of the core on the boss. The first 1.5 mm at the flange end has no ribs, so that the core starts straight. Push the core onto the boss, flange end first. | Flange on the bed. |
| `driven-gear-60t-bore12.stl` | The driven gear with a 12.4 mm bore and a recess for a 6701ZZ bearing. | The same as `../stl/driven-gear-60t.stl`. |
| `gear-housing-lid-left-boss.stl`, `gear-housing-lid-right-boss.stl` | New lids with the fixed boss: 12 mm in the gear, then 10 mm with a flat, and an M5 tapped hole (4.2 mm, 11 mm deep) at the end. The 628/7 pin is replaced. Made from "Gear Housing Lid" version 7 (more clearance for the driven gear). | Flat outer face on the bed, boss up. |

The new lids are copies. The lids in `../stl/` and `../fusion/` did not change.

## Grip test of the core

1. Print the three cores.
2. Push the spring onto each core by hand.
3. Turn the spring in the direction that tightens it.
4. Keep the smallest core that the spring grips with no slip.

## Free play

The model gives these angles before a part touches a spring tang:

- The drum: ±5.75°.
- The input sleeve: ±1.75°.

The model has the tangs at ±50° from the rib. Measure the real tangs.
If the sleeve does not fit on the spring, use `input-sleeve-wide-opening.stl`.

The drum cavity is larger for the thick C wall. The radial clearance
between the sleeve and the drum is 0.25 mm. The drum wall is 2.4 mm
thick. Under the tube-fin slot, the rib gives 2.45 mm of material.
Above the rib (2.7 mm), the slot opens into the cavity. The tube fin
does not touch the sleeve there.

## Print orientation of the input sleeve

Print the input sleeve on its side. When the motor drives, the torque
goes through the C wall and bends it away from the plate. An upright
print puts a layer line at the root of the wall, and the first test
sleeve broke there. On its side, no layer line crosses the root.

If the sleeve rubs in the drum, sand the round outside lightly.

## Parts that are not in this folder

- Bought parts: one 6701ZZ bearing (12 × 18 × 4), one M5 × 10 screw and
  one M5 fender washer (DIN 9021, 5.3 × 15 × 1.2). The washer holds the
  drum on. Its outside diameter must be 14 to 16.5 mm.
