# Woodland map expansion

The runtime world is now 48×48 tiles (768×768 pixels). The original 32×32 district remains in the center at an offset of (+128,+128), with only three former grass tiles converted into road to connect its north and west approaches. Eight new tile rows or columns surround every old edge. Version-one and version-two saves migrate their player position by the same offset when first loaded, then save as version three.

The outer woodland uses a connected road circuit with four links into the original roads. Four additional rat encounters, two camps, two ponds and two rune landmarks distribute activity around the new area. Ground remains a one-byte tile grid. All trees, landmarks, drops and actors remain separate foot-Y-sorted overlays with base-only collision geometry.

Navigation still uses 8×8 cells, but path distances are weighted: roads cost 1, bare earth costs 2 and grass costs 5. This makes the hero accept a modest road detour while retaining the ability to cross clear woodland. Loot targets have a progress watchdog. If the hero fails to get closer for 1.8 seconds, that drop is ignored for ten seconds while another goal is selected.

Six new native props come from `source/woodland_variety_source.png`: `birch_sapling`, `mushroom_patch`, `rune_stone_moss`, `fern_patch`, `twisted_roots` and `woodland_pond`. The source sheet was generated with the built-in image generator using `reference/style_anchor.png` and the original asset catalog as style and scale references. `tools/expand_woodland.py` crops the source cells, reduces them with nearest-neighbor sampling, locks every visible pixel to the original 64-color palette, records pivots and collision shapes, rebuilds map data and renders previews.

Run `python3 tools/expand_woodland.py`, `python3 tools/generate_woodland_header.py`, and `python3 tools/validate_expanded_woodland.py` after editing the expansion. The preserved source map is stored as `maps/base_woodland_32.json` with its matching tile binary. `maps/woodland_roads.json` and `.tiles.bin` remain the runtime sources; `woodland_roads.tmj` contains the expanded ground and point layers for props and encounters.
