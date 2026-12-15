# Wrap-spring brake concept: print files

These files are a first test of a wrap-spring no-back brake (issue #42).
The source is the Fusion design "Wrap-spring brake concept" in the
project BlindsController2. The spring comes from a 32 mm chain-blind
control unit (wire 1.1 mm, outside diameter 18.5 mm, length 10 mm).

The files are in the assembly frame of the gearbox. Turn each part in
the slicer as the table shows.

| File | Part | Print orientation |
|---|---|---|
| `drum-shaft-extension.stl` | The shaft extension with the brake cavity and the output rib. The outside is the same as `../stl/shaft-attachment.stl`. | Floor on the bed, cavity open at the top. |
| `input-sleeve.stl` | The input sleeve. Its key engages the slot in the driven gear. | Open end of the wall on the bed, key at the top. |
| `core-d16.0.stl`, `core-d16.2.stl`, `core-d16.4.stl` | The fixed core, in three diameters. | Large end on the bed. |
| `driven-gear-60t-bore12.stl` | The driven gear with a 12.4 mm bore and a recess for a 6701ZZ bearing. | The same as `../stl/driven-gear-60t.stl`. |
| `gear-housing-lid-left-boss.stl`, `gear-housing-lid-right-boss.stl` | New lids with the fixed boss: 12 mm in the gear, then 10 mm with a flat, and an M5 tapped hole (4.2 mm, 11 mm deep) at the end. The 628/7 pin is replaced. | Flat outer face on the bed, boss up. |

The new lids are copies. The lids in `../stl/` and `../fusion/` did not change.

## Grip test of the core

1. Print the three cores.
2. Push the spring onto each core by hand.
3. Turn the spring in the direction that tightens it.
4. Keep the smallest core that the spring grips with no slip.

## Parts that are not in this folder

- Bought parts: one 6701ZZ bearing (12 × 18 × 4), one M5 × 10 screw and
  one M5 fender washer (DIN 9021, 5.3 × 15 × 1.2). The washer holds the
  drum on. Its outside diameter must be 14 to 16.5 mm.
