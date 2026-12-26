# Foraging

Foraging is a selectable and autonomous training activity. While selected, the
hero routes between outdoor resource patches and cave nodes, harvesting each
when in range. It also gathers opportunistically while following other routes.
XP uses the standard level curve and is shown alongside the other skills.

Woodland mushroom patches yield one mushroom and 12 XP. Fern patches and thorn
bushes yield one herb bundle and 8 XP. Outdoor nodes disappear for 90 seconds.
Cave mushroom patches yield one mushroom and 12 XP, while the ten flint nodes
yield one flint and 10 XP; cave nodes respawn after 60 seconds.

Mushrooms, herbs, and flint are stackable inventory and shared-bank items.
Natural resource harvesting grants Foraging XP; combat drops remain ordinary
loot, and tree felling remains Woodcutting. Flint is reserved as an arrowhead
component for the future crafting system.
Save version 7 stores Foraging XP and carried materials. Bank version 4 adds
the two material stacks while migrating all previous contents.

Source art lives in `source/foraging_items_source.png`. Rebuild with:

```sh
python3 tools/prepare_foraging_assets.py
python3 tools/generate_woodland_header.py
python3 tools/build_cave_map.py
pio run
```
