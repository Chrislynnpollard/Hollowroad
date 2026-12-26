# Engine handoff

1. Load the asset manifest and choose either PNG or indexed8 exports. Do not load both into device RAM.
2. The 32×32 tilemap is row-major, one byte per tile in woodland_roads.tiles.bin. Tile 0 is valid. Each tile covers 16×16 world pixels. In the Tiled file, GIDs are instead tile index + 1.
3. Draw visible terrain, then sort props and actors together by world foot Y. Place sprite top-left at `(worldX-pivotX-cameraX, worldY-pivotY-cameraY)`. Clip to 128×128. Draw UI last. Avoid drawing all actors after all trees.
4. Use asset collision shapes or precomputed maps/collisions.json. Collisions cover trunks/bases, not canopies. Actor radii are suggestions for your existing engine.
5. Select `hero_{melee|ranged|magic}_{south|west|east|north}_{idle|attack}`. Directions describe actor facing. Gameplay determines aim, projectile origins and hitboxes; do not infer them from pixels. Preserve the same pivot when switching style.
6. Encounter markers and quiet zones are suggested placement data only. They do not implement spawns. Three one-rat locations allow travel between fights; enforce your own leash, cooldown and spawn rules. Item names are art IDs, with no imposed stat values.
7. PNG textures require nearest-neighbor sampling and binary alpha. Do not rescale runtime assets to fit arbitrary atlas cells.

## Indexed8 storage

Each rgb565/*.idx8 file contains width*height bytes, row-major. Index 0 skips the pixel. palette.bin contains 64 unsigned RGB565 values, little-endian. Read values as `lo | hi << 8`. They are color values, not already byte-swapped SPI transfer bytes. Follow your display library's swap convention.

A renderer can iterate visible pixels, skip index zero and write palette[index] to its RGB565 framebuffer. Keep source indices in flash or stream files; there is no need to expand the whole pack into RGB565 RAM. Atlas PNGs are convenience alternatives, not extra required assets.

## Limitations and validation

The native PNGs, palette and binary exports are checked for exact round-trip equality; sprite dimensions, atlas bounds and map reachability are checked by tools/validate_pack.py. The asset pack has not been integrated or device-tested against your independently modified engine. Collision sizes and animation timing are starting values. Hero idle/attack poses are supplied, but no dedicated hero walk cycle.
