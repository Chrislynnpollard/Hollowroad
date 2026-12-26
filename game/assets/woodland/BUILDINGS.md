# Building placement pass — 2026-12-18

Seven new structures and twelve existing merchant/inn façade replacements.
Uses the existing woodland-palette frontier art, extending its use into the
inner regions without adding texture memory.

## Added structures

| Area | Structure | Foot position | Role |
| --- | --- | --- | --- |
| Rootbound Trail | Trail shelter | 136, 408 | Scenery; no new interior or service |
| Mosswatch Hollow | Reed gatherer shelter | 424, 224 | Scenery; no new interior or service |
| Sunward Path | Roadside smallholding | 240, 584 | Scenery; no new interior or service |
| Waystone Grove | Pilgrim shelter | 328, 432 | Scenery; no new interior or service |
| Stonebloom Clearing | Stoneworkers workshop | 320, 284 | Existing crafting station |
| Old Quarry Road | Quarry workshop | 320, 284 | Existing crafting station |
| Woodland Roads | Home workshop | 328, 292 | Existing crafting station |

## Existing façades

Oldwood and Fernwater use the two-storey wayside inn with slate roofing,
chimneys and a red awning. Their existing rest prices, trading and cellar access
remain active. Sunward, Bracken Rise and Longmeadow use warm thatched cottages.
Rootbound, Waystone, Stonebloom, Sagewater, Old Quarry Road, Coldwater and
Windscar use slate-roofed timber cottages; these retain the existing shop logic.

Wilderness density is deliberate: additional full-size houses would displace
trees or crowd roads in many outer regions. Hunters’ shelters fill selected
woodland clearings; settlements keep their existing wells, stalls and bank.

## Sources and verification

Edit `maps/building_profiles.json`, then run `tools/generate_woodland_header.py`.
`tools/landscape.py` applies the same additions to firmware and desktop previews.
Added props append to unused slots; existing resource IDs, disabled flags and
save layouts remain stable. Workshop footprints are included in both firmware
navigation and the companion collision overlay. No new landmark slots are used.

`tools/render_buildings.py` runs the firmware-based placement/entrance test and
writes `previews/buildings/screens.png`. Full-world route tests cover roads,
resources, crafting, banks and existing entrances. No firmware upload is part
of this change.
