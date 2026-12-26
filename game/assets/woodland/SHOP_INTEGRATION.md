# Imp cabin integration

The original pack README, ENGINE_HANDOFF and STYLE_LOCK were reviewed before integration. The existing overhead cabin at (136,119), woodland map, roads, collision shapes, hero poses and 64-color palette remain the production reference. Runtime art stays at native scale on the current StickS3 screen; the interior is 128×128 world pixels.

Approach the cabin door at (136,128) and tap A (or serial `e`) to enter. A inside exits. Without manual movement, the hero visits when an active-style upgrade is affordable, including packed loot value, or when at least 15 gold of spare loot is ready to sell. After entering, the hero approaches the counter, trades automatically, and leaves after about eight seconds. Visits have a 60-second cooldown. Combat and outdoor actor simulation stop inside. Saving inside records a safe position outside the door; reboot returns there.

Each kill drops 4–9 gold alongside the existing apple and optional bonus item. Collected duplicate equipment and excess consumables are packed as resale credit, converted to spendable gold at the counter. Short swords and iron shields sell for 8 gold, other spare loot for 3. Gold caps at 999,999. These values are gameplay tuning, not asset-pack metadata.

Automatic purchases prioritize the current combat style's weapon, then shields, then unfinished weapons from the other two styles. “All 20 upgrades owned” appears only when sword, shield, bow and staff have all reached tier five. The hero remains at the counter for twelve seconds so one visit can complete several affordable purchases. Existing loot never downgrades equipment and supplies only early tier-one or tier-two gear. Sword tiers cost 20/45/90/170/300 gold, bow 25/50/100/180/320, staff 25/55/110/200/350, and shield 15/40/80/150/260. Weapon tiers increase existing combat damage/accuracy; shield tiers use the existing defence calculation. Equipment changes retain the established baked-in hero silhouettes, so tiers three through five are statistical upgrades with named shop offers.

The shop now displays its current offer or completed trade in a panel above the inventory footer. Stock visibly travels from the counter to the hero, the imp bobs and reacts during a trade, and shelves, crates, equipment, potions, gold and paired lanterns furnish the room. The normal transient message panel is hidden indoors so it cannot cover the merchant panel.

At 45% health or below, automatic play cancels a shop trip and routes the hero to the cold camp at (88,174). The hero sits at (103,178), faces the fire and heals every 2.2 seconds until reaching 90% health. The flame is drawn only while the hero is seated there; both map campfires remain cold at all other times. Away from the fire, passive healing takes 18 seconds per point. Potions are substantially rarer and auto-use only at 20% health or below; apples are reserved for 12% health or below.

Version-one NVS saves migrate all previous XP, inventory, equipment and coordinates into version two, with zero starting gold, staff tier and resale credit. No device flashing is part of this integration.

## Artwork pipeline

Run `python3 tools/prepare_shop_assets.py` from the repository. Source files default to the parent directory `/home/t490/Idle Atom`; `--source-dir` accepts another location. Pillow is the only image dependency. The modular imp sheet supplies coins, merchant, counter, crate and lantern; the rundown tile sheet supplies a floor tile. The large cabin composition is a composition reference, not a flattened runtime background. Measured crop recipes and provenance are in shop_sources.json.

Exports use nearest-neighbor reduction, binary alpha and nearest exact locked-palette colors. Sprite contracts are recorded in assets.json, indexed exports in rgb565/index.json. The six additions occupy 3,200 indexed bytes and reuse the existing palette. `previews/shop_native.png` and `shop_4x.png` compare additions against the original hero and cabin. Individual native PNGs are in sprites/.

After changing art, run `python3 tools/validate_shop_assets.py`, then `python3 tools/generate_woodland_header.py`. Firmware uses generated indexed arrays in flash, without loading source images or atlases into RAM.

## Verification

`g++ -std=c++11 tests/test_world.cpp -o /tmp/test-world` and `/tmp/test-world` check encounter, camp and cabin-door reachability. `g++ -std=c++11 tests/test_shop.cpp -o /tmp/test-shop` and `/tmp/test-shop` check affordability, upgrade ordering, invalid offers and gold limits. `python3 tests/test_save_migration.py` checks the actual save routines for legacy migration, new-format round trips and safe cabin save coordinates. `pio run` builds the StickS3 firmware. Hardware tilt behavior, visual readability and interaction timing still need a device playthrough.
