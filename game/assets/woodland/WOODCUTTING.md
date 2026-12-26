# Woodcutting integration

The source sheet is `source/woodcutting_source.png`. Run
`python3 tools/prepare_woodcutting_assets.py` to slice and palette-lock the axe
and firewood into native 16×16 PNG and indexed exports, then regenerate
`src/woodland_assets.h`.

The four `source/stump_*_source.png` files feed
`python3 tools/prepare_tree_stumps.py`, which creates the native 24×24 stump
variants before header generation.

Each tier has three standing-tree models: the original plus `_a` and `_b`.
`source/tree_variants_source.png` feeds `tools/prepare_tree_variants.py`, and
`tools/distribute_tree_variants.py` assigns them deterministically across both
the runtime JSON map and the editable Tiled map. All three models in a family
share one tier, collision footprint, log type, and matching stump.

The automatic game loop buys a 10-gold wood axe, walks to a reachable side of
an unlocked tree, swings until it falls, and collects the dropped logs. Each
tree keeps its type while felled and uses a matching stump. Trees regrow after
90 seconds. The RuneScape-style tiers are:

| Existing tree art | Tier | Level | Base swings | Logs | XP per log |
| --- | --- | ---: | ---: | ---: | ---: |
| Dead tree | Normal | 1 | 3 | 2 | 25 |
| Sparse fir | Oak | 15 | 5 | 3 | 38 |
| Birch | Maple | 45 | 7 | 4 | 100 |
| Dense fir | Yew | 60 | 10 | 5 | 175 |

The hero ignores locked tiers, prefers the highest unlocked tier, and falls
back to lower trees when that tier is temporarily depleted. Skill above a
tier's requirement gradually reduces its swing count, down to half its base.
The home map has 20 normal trees, including replacements for 18 dense firs near
the settlement. Their prop slots and collision footprints are unchanged. The
other tiers remain available. Autonomous woodcutters aim to fill their bag
before banking, unless another priority interrupts them.

Oak, maple and yew drop distinct, nonstackable timber items rather than normal
firewood. Their sell values are 9, 16 and 25 gold. The crafting station uses them
with flint, leather scraps or rune splinters for six existing equipment recipes
defined in `src/wood_crafting.h`. Useful recipe ingredients are reserved from
surplus sales and can be retrieved from the bank. Only normal logs fuel campfires.
Run `python3 tools/prepare_timber_assets.py` to export the tinted timber icons,
then regenerate the item data and woodland header.

When health falls below 45%, the hero secures fuel before returning to camp.
One log lights the campfire for 60 seconds, and the flame is drawn only while
the hero is sitting beside it. The imp sells emergency logs for 5 gold and
keeps up to three logs stocked during ordinary shop visits.
