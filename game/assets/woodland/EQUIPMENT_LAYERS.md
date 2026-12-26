# Modular hero equipment

The player is drawn as a 32×32 equipment-free base sprite plus one or two 16×16
attachment sprites. All layers use pivot-based world placement and the locked
64-color woodland palette.

## Base poses

`hero_base_<direction>_<state>` contains north, east, south, and west views for
`idle` and `action`. The action pose extends the main hand so the same pose can
hold a weapon or tool. The base contains cloth clothing, bare hands, and no
weapon, shield, or armor.

## Equipment catalog

The current catalog contains five separate sprites for each sword, shield, bow,
and staff tier, plus `equip_axe_wood`. Tier arrays are generated in
`woodland_assets.h`, allowing saved equipment tiers to select art directly.
Tier zero draws bare hands. Melee also draws the equipped shield in the off hand.
When the hero reaches a selected tree, the wood axe temporarily replaces the
combat weapon for the full chopping cycle.

## Adding equipment

Add source art to an equal cell in `source/equipment_catalog_source.png`, update
the named row in `tools/prepare_equipment_assets.py`, then run:

```sh
python3 tools/prepare_equipment_assets.py
python3 tools/generate_woodland_header.py
pio run
```

The preparation step slices source art, removes soft alpha, maps every opaque
pixel to the locked palette, writes native PNG and indexed payloads, and creates
native and enlarged review sheets.
