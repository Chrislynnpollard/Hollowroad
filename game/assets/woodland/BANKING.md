# Woodland banking

Three shared wooden bank chests stand near camp, the central fork, and the
western entrance to the Gloamwood. The first two remain in the original
woodland while the third serves the second district. They use collision-aware approach points and switch from the
closed to open sprite while accessed.

The inventory follows a 28-slot grid. Apples, potions, and logs occupy one
slot each. Arrows and runes stack. Gold remains in the purse, and equipped
weapons and armour remain worn. Spare dropped shields, swords, and bows occupy
slots and can be banked. At 26 occupied slots the hero walks to the nearest
chest and sorts supplies while retaining five apples, two health potions, one
strength potion, three campfire logs, and ammunition for the active style.
Woodcutting focus also banks automatically after gathering twelve logs.

Automatic banking restores useful supplies and equips a better banked tier
when possible. Sale credit and spare gear can be held at the bank, then
withdrawn when their value is needed for a planned shop upgrade. The activity
planner treats 200 banked logs as a sufficient reserve and can switch focus to
the lowest combat skill afterward.

Open `Inventory` from the field menu. Near a chest, tap A to open the bank.
In either grid, tap A to advance the selection. In the bank, B deposits the
selected carried stack or withdraws it when none is carried. Hold A to close.

The source sheet is `source/bank_chest_source.png`. Run
`python3 tools/prepare_bank_assets.py`, regenerate `src/woodland_assets.h`,
and run `python3 tools/validate_bank_assets.py` after artwork changes.
