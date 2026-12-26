# Gloam Tunnels

The third area is a separate 48×48 tile interior reached through the stone
entrance at `(704,42)` in the Gloamwood. Its winding one-tile passages connect
ten larger chambers. At 768×768 pixels it matches the overworld dimensions,
while retaining independent map data. Cave collision and breadth-first pathfinding operate on
the interior grid, independently of the outdoor navigation map.

The terrain uses four seamless 16×16 packed-earth variants selected from tile
coordinates at render time, so visual variety costs no extra map bytes. A tile
stores only walkable or blocked. Blocked space renders as pure black darkness;
thin north, east, south, and west rock overlays are drawn on walkable tiles only
where they meet that darkness. This keeps room and passage silhouettes readable
without outlining every floor tile.

Twelve mushroom patches disappear when gathered and respawn after 60 seconds.
Cave mushrooms are a stackable 28-slot inventory item, are included in save
version 5, and can be deposited in the shared bank. Version 4 character saves
and version 2 banks migrate without losing existing items.

Heroes with a short sword or better make an automatic cave trip when combined
carried and banked mushrooms are below 12. They visit each available patch and
then cross the full tunnel system to a hidden cellar ladder. Discovering and
climbing it enters the imp cabin; leaving the cabin returns to the overworld,
forming a complete travel loop. Ladder discovery persists in save version 6.
Players may also use A at either cave exit.

A rare dark grizzly may occupy the large eastern chamber. Its presence is
rolled at 35%, with a ten-minute delay before another roll, and persists across
area transitions until defeated. The cave map JSON records its den, activation
radius, leash and availability settings for the development companion.

The two ends have separate native art. `cave_ladder_up` is surrounded by rough
cave stone and rises from the cave floor. `cabin_ladder_down` is framed by warm
wood planks and descends through the cabin floor. After discovery, pressing A
beside the cabin hatch returns to the cave, so the connection works both ways.

Rebuild the area with:

```sh
python3 tools/prepare_cave_assets.py
python3 tools/prepare_cave_terrain_assets.py
python3 tools/generate_woodland_header.py
python3 tools/build_cave_map.py
pio run
```
