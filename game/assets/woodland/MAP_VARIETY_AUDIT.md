# Surface-map variety audit — 2026-12-18

Planning audit only: no map geometry, artwork, collision or gameplay changed. All 49 authored surface chunks were inspected for source composition; the existing first-ring contact sheet was also reviewed visually. Outer-map recommendations below are source-based proposals, not claims of a visual playtest.

## Findings

- SD currently backs chunk state and death loot. Indexed sprites and authored maps are still compiled into flash and read directly by the renderer. Larger SD art libraries require a loader with bounded caching; do not add per-sprite SD reads inside the frame loop.
- Current firmware uses about 1.87 MB of its 3 MB application partition. More small indexed assets can fit without first building SD streaming. The Cardputer has no PSRAM; storage does not increase working memory.
- Three variants already exist for each harvestable tree tier. Add silhouettes, canopy shapes and regional placement, preserving log type, level, XP, stump matching and stable prop IDs.
- Many maps reuse the same road/cabin arrangement and similar terrain colours. Most non-home maps use only 19–21 distinct tile IDs. More props alone will not resolve this.
- Small woodland_pond props exist, including four in Fernwater. There is no convincing connected river/lake landscape in the first-ring overview. Make water readable through shoreline tiles, banks and crossings.
- Introduce coherent regional road materials: village earth, root/leaf woodland paths, wet mud/boardwalks, and rocky gravel/paving. Blend between chunks at shared exits.
- Place flowers and ground cover in habitat-shaped clusters, with open areas between them. Keep collision-free decoration out of navigation and preserve readable loot/enemies.

## Chunk-by-chunk proposals

| Chunk | Map | Proposed identity |
| --- | --- | --- |
| -3,-3 | frostroot watch | Pale grasses and frost-tinted stones around dark trees and a watch landmark. |
| -2,-3 | windscar pass | Exposed rock cut with wind-shaped tree silhouettes and very little ground clutter. |
| -1,-3 | bracken crown | Elevated bracken clearings with orange-brown ground cover and exposed ridge stones. |
| 0,-3 | bracken verge | A bracken-lined approach toward Mossgate, with increasingly maintained road verges. |
| 1,-3 | mossgate farmsteads | Field boundaries, crop rows and orchard groups; maintained dirt lanes. |
| 2,-3 | mossgate market | Stone streets, planted verges and distinct shop forecourts; preserve the sanctuary. |
| 3,-3 | eastgate bluffs | Rock ledges and an old gate landmark; use elevation shading, not new vertical movement. |
| -3,-2 | slatewind rise | Wind-scoured slate ridge, bent trees and streaked pale grasses. |
| -2,-2 | cairnwatch hollow | A ring of low cairns around a sheltered hollow, moss and worn stone paths. |
| -1,-2 | windpine ascent | Pine-dominated groves, needle litter and a stony winding ascent. |
| 0,-2 | slateback reach | Long dark slate outcrops, grey gravel and sparse tree silhouettes. |
| 1,-2 | broken cairns | Broken stone piles and old paving; scattered pale grasses with sparse trees. |
| 2,-2 | stonehorn crown | A distinctive horn-shaped rock landmark amid scree and hardy trees. |
| 3,-2 | copperleaf road | Copper-coloured leaf litter, warm tree accents and an old cart road. |
| -3,-1 | coldwater trail | Rocky stream banks and a cold blue pool; wet stones instead of generic grass. |
| -2,-1 | highroot shelf | A rocky shelf edged with exposed roots; open center and denser lower margins. |
| -1,-1 | mosswatch hollow | Mossy oak groves; shaded wet hollows, fern clusters and exposed roots. |
| 0,-1 | oldwood approach | Logging road with wheel ruts, stacked timber and coppiced oak; give the inn a cleared yard. |
| 1,-1 | waystone grove | Pale birch/maple groves; stone-paved approaches to runestones and blue woodland flowers. |
| 2,-1 | sagewater hollow | A broad pond with sage-green banks, lilies and a clear waterside route. |
| 3,-1 | rainbarrow fields | Shallow rain pools, grass-covered burial mounds and muddy road edges. |
| -3,0 | ravenwood edge | Dark canopy islands with dead branches and a bright open boundary strip. |
| -2,0 | rivenstone pass | Split rock formations framing a narrow, visibly navigable gravel pass. |
| -1,0 | rootbound trail | Narrow root-lined paths between irregular groves; leaf litter and fallen branches. |
| 0,0 | woodland roads | Village green; packed earth roads, verge flowers and a small well. Preserve beginner tree access. |
| 1,0 | fernwater crossing | A readable stream with a bridge or shallow ford, gravel banks and reeds; inn beside the crossing. |
| 2,0 | eastern scree | Broad scree fans and sparse scrub; gravel tracks through exposed stone. |
| 3,0 | sunken mile | A partially flooded old road with stone remnants and a dry bypass. |
| -3,1 | mossfen crossing | A winding marsh channel with a short boardwalk and mossy banks. |
| -2,1 | bracken rise | Fern-covered slopes with stony switchbacks and small oak copses. |
| -1,1 | bramble den | Dense thorn edges around clear hunting spaces; dark leaf litter and tangled woodland margins. |
| 0,1 | sunward path | Broad sunny meadow, light dusty road, golden grasses and scattered wildflowers. |
| 1,1 | stonebloom clearing | Rock gardens with white flowers, gravel paths and isolated tree clusters. |
| 2,1 | ambergrass steppe | Golden grassland with sparse wind-shaped trees, dusty tracks and ochre earth. |
| 3,1 | emberreed fen | Rust-coloured reeds, dark pools and a raised dry track. |
| -3,2 | old quarry road | Crushed-stone roadway, abandoned stone blocks and quarry spoil heaps. |
| -2,2 | thornwind den | Thorn-enclosed clearings with windblown litter and a distinctive den entrance. |
| -1,2 | southwind heath | Open heath with purple flowers and scattered wind-shaped trees. |
| 0,2 | sunbleached trail | Pale dry soil, bleached fallen trunks and a broken dusty track. |
| 1,2 | runestone terrace | Ordered stone terraces, pale flowers and small maple stands around rune sites. |
| 2,2 | stonebloom heights | Larger stone gardens than the clearing, pale blooms and sparse highland trees. |
| 3,2 | ashgrove march | Ash-grey earth patches, charred deadwood and recovering green saplings. |
| -3,3 | westwall thicket | Dense woodland against a ruined wall; mossy stone breaks identify the route. |
| -2,3 | blackbriar verge | Deep thorn thickets framing clear routes; dark soil and purple flowers at the edges. |
| -1,3 | duskroot fields | Long grassy clearings divided by dark root groves and low hedges. |
| 0,3 | longmeadow reach | Long open meadow with flowering bands and isolated shade trees. |
| 1,3 | redfern heath | Rust-red fern beds, low heather and peaty paths with little tall growth. |
| 2,3 | southbarrow downs | Rolling grassy shapes, ancient barrows and chalky road patches. |
| 3,3 | cinderwatch corner | A scorched clearing with a distinctive standing ruin and black gravel. |

## Implementation sequence

1. Make Fernwater a pilot: shoreline/stream tiles, one crossing, reeds and a distinct road surface. Validate walking, combat approach, bank/inn access and shared exit seams.
2. Apply the visual vocabulary to home plus its eight neighbours, checking native 240×135 views as well as full-map sheets.
3. Extend by region across the remaining 40 chunks using the proposals above; retain distinct landmarks and negative space.
4. Add more tree silhouettes per tier only where they improve regional identity. Avoid making tier recognition harder.
5. Profile device rendering before animated water or dense decoration. Add an SD asset pack/cache when measured flash requirements justify it.

Water implementation must define collision explicitly: solid water, walkable crossings, reachable banks and enemy routes. Update source profiles/maps and their generators together; preserve existing prop slots and saves.

## Implemented pass (2026-12-18)

All 49 surface maps now use the deterministic regional scenery profiles. Eight
terrain sets, eight additional tree silhouettes and solid water in ten regions
are generated and previewed through the shared landscape composer. Road masks
and ordered prop identities remain stable; dry placement and navigation checks
pass across the complete surface world. See `previews/landscape/screens.png`
for actual firmware views and `previews/world_atlas.png` for the full atlas.
SD asset streaming remains future work; this complete set fits application flash.
