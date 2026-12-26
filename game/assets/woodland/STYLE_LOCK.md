# Locked art direction — Hollow Road Woodland v1

Delivered native sprites and `palette.json` are the production reference for subsequent packs. The original reference images mentioned in earlier versions of this document are not present in this checkout; use the delivered detailed props and native scene previews.

## Keep fixed

- Overhead woodland RPG view with visible tops and short front faces. No isometric diamonds, side-on platformer perspective, or perspective horizon.
- Cardputer viewport 240×135 (original reference viewport 128×128); tiles 16×16; hero and rat canvases 32×32; drops 16×16. Never add detail that only reads in enlarged source sheets.
- Hero: gray hood, muted rust-brown cloak, dark boots, worn travel pack. Preserve proportions across equipment changes.
- Melee silhouette: blade and shield. Ranged: curved bow and quiver. Magic: staff and restrained teal/amber glow. Equipment is baked into each style sprite in this pack; terrain and props remain shared.
- Rat: quadrupedal, heavy brown body, low head, rounded ears, long bare tail. No human stance, clothing or weapons.
- Desaturated olive grass, deep charcoal-green firs, earth-brown roads, moss and weathered timber. Accents are small warm amber lights, potion red and rune teal.
- Use the exact 64 palette entries in palette.json. Entry zero is transparent; duplicate visible colors are allowed. Never use alpha gradients, blur, smooth scaling or antialiasing in runtime assets.
- Small clustered pixels, dark outlines primarily on silhouettes, restrained highlights from upper left. Avoid bright candy colors and smooth vector-looking contours.
- Plain unobtrusive ground leaves silhouettes readable; detailed props sit beside travel routes.

## Asset contract

Every new sprite needs a stable asset name, native canvas size, foot/pivot anchor and optional collision shape in assets.json. Transparent padding is intentional. Preserve it. Road connections use N=1, E=2, S=4, W=8; matching edge portals must meet exactly. Props are separate cutouts, not baked into ground tiles. No character or drop belongs in a terrain tile.

Keep new trees, rubble and weapons consistent with existing scales. Reuse current grass, road tiles and props before creating variants. Limit the next pack to genuinely new silhouettes or animations. Review both native 1× and nearest-neighbor 4× views next to existing sprites before accepting a variant.

## Future artwork brief

Use the relevant delivered sprite sheet and native scene previews as references. Request original dark muted woodland pixel art, matching this camera, proportions, hood/cloak, palette and chunky clusters. Generate separate objects on transparency, then normalize to the native grid and locked palette. Generated large sheets are source material, not automatically pixel-exact runtime assets. Do not change palette, zoom or viewpoint to accommodate a new asset; simplify its silhouette instead.

## Consistency review — 2026-12-18

Use the delivered detailed woodland props as the standard across the whole game.
Buildings and rocks have weathered surfaces; heroes and creatures have dark,
readable silhouettes; trees must have the same clustered detail. Terrain stays
quieter so these subjects read at native device size. Bright teal/amber/white
accents belong primarily to brief effects and small points of interest.

The procedural landscape trees had drifted toward flat brown trunks, circular
leaf blobs and stacked geometric fir triangles. Replaced all eight with variants
of the delivered dead-tree, sparse-fir, birch and dense-fir pixel art. Retain bark
fissures, tapered branching, irregular foliage, dark root silhouettes and sparse
upper-left highlights. Bare trees remain bare and keep their harvesting identity.

Author variants from each family's existing indexed art, preserving its 32×48
canvas and [16,46] foot. Small crown offsets supply silhouette variety; never
replace shaded clusters with line primitives or flat circles. Existing detailed
_a/_b sprites are the generator inputs. Do not mirror directional lighting or
introduce smooth filtering. Review at 1× in a real scene and 4× against the family.
Regional colour differences, rounded roads and readable combat effects remain
intentional; share pixel scale, materials and lighting across regions.
