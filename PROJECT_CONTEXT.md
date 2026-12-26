# Hollow Road Cardputer context

## Portable repository (2026-12-26)

The firmware now builds from the `game/` snapshot in this repository rather
than an adjacent Idle Atom checkout. The snapshot includes that checkout's
current tracked and untracked source, development tools, tests, and art; its
Git history, local environments, logs, and SD saves are excluded. Its base
commit was `f3486e23f7087b33de664bd4c612e0c7622e3573`, with subsequent local
changes included. The matching SD artwork is `game/sdcard/hollowroad/equipment.pak`.
The older entries below are historical and may describe the former layout.
See the root README for portable build and SD installation instructions.

## Two graveyard enemy types (2026-12-25, not flashed)

User clarification: retain a slow enemy and add a separate fast, wide-search
skeleton; do not turn every existing revenant into a hunter. Grave Revenant
(ID 11) keeps 12px/s movement, original stats and its original grave activation/
leash. Bone Stalker (ID 12) is separate: 20px/s patrol, 24px/s pursuit, 160px
collision-clear sight, ten seconds of last-seen memory, no grave leash. It sweeps
12 cemetery path points when not tracking and navigates around obstacles. It
never pursues the hero beyond the grounds/fence. Hero speed is 18px/s on grass,
27px/s on roads, so routes still matter. Hunting uses the shared nav scratch grid
with 32-cell cached routes, at most one replan/second/actor; no extra full nav map.

Stalkers occupy grave slots 1/4/7 (levels 17/20/23), with five slow-revenant slots.
A shared three-active/rising cap permits at most two slow and one fast, reserving
room so slow spawns cannot fill every slot and exclude hunters. Existing staggered
35% chances, three-second emergence, keeper-before-spawn ordering, closed gate,
dawn cleanup and no-shadow rules remain. Stalkers have 6+2*level HP, damage
1+floor(level/7), 1700ms attacks and the existing optional scarf material roll.
They reuse the skeletal directional sprites with a pale/cold runtime palette and
150ms pose cadence (slow revenants 240ms). No extra art payload or save migration.
The SD pack remains 438676 bytes.

Tests: old refuge points are found within a simulated three-minute night; cached
routes stay walkable/inside the fence; last sighting is not updated when unseen;
slow grave leash, load/dawn resets and both spawn caps are checked. Graveyard,
hunter, multi-combat and enemy-distribution/generator suites pass. Firmware build
passes at 2,395,831 / 3,145,728 bytes flash (76.2%) and 219,972 / 327,680 bytes
static RAM (67.1%): +2360 flash/+832 RAM from the prior build. No hardware upload.

Updated captured real-loop run: `logs/graveyard-stalker-2026-12-25/`, same seed 49
and staged level-20/torch scenario as before, AI takes over after 65 seconds.
Four undead rose over the night, never more than three active, one simultaneously
engaged in this run. A level-23 stalker acquired/lost/reacquired the hero, fought,
and was killed. Thirteen hero attacks, eight enemy attacks/five hits; minimum
13/29 HP, survived dawn at 22/29 HP. No early spawns, dropped telemetry, path
failures or stuck events. Avoidance occupied about 41 seconds after AI handoff,
versus about 5 seconds in the prior slow-only seed; some waiting remains. Full
3:35 video, 55-second normal-speed highlights, screenshot and telemetry retained.
This is initial host tuning, not hardware timing or comprehensive balance evidence.


## Graveyard captured host session (2026-12-25)

Added repeatable host capture tools `tools/run_graveyard_session.cpp` and
`tools/capture_graveyard_session.py`. They run the real firmware loop with a copied
SD art pack and isolated NVS/SD, script ordinary Cardputer key inputs, then release
control to AI. Video includes the existing simulator GUI's separate Qt text layer.
No firmware gameplay changes or hardware access in this pass.

Final capture: game repo `logs/graveyard-session-2026-12-25-final/` (full 215-second
MP4, 55-second highlights, screenshots, telemetry, frame/grave trace, summary and
validation). Seed 49; staged level-20 hero with torch and modest gear/supplies,
15 seconds before night, just inside the gate at (288,344). Deliberately waits,
walks east/south, and releases manual control after 65 seconds. Spawns/damage are
not forced. Three revenants rose, maximum three active, one engaged; six hero
attacks and three enemy attacks, two enemy hits, minimum 23/29 HP. Hero escaped,
survived dawn and recovered to full HP. No early spawns, dropped telemetry, path
failures or stuck events. Dawn cleared enemies and opened the gate.

A shorter staged stay (AI after 36 seconds) avoided combat completely. The final
run also spent much of the remaining night waiting in a safe area after escaping;
this is a balance observation, not evidence that group combat or every spawn seed
is balanced. Captures are host gameplay, not physical Cardputer recordings/timing.
The launcher and encoding pipeline were exercised end to end; no firmware upload.


## Multi-attacker decisions (2026-12-25, not flashed)

Basic attacks now retain the last attacked, living, engaged enemy while it remains
in weapon range and passes sanctuary/spear line-of-sight rules. Focus is transient,
per hero, separated by cave/surface, and cleared on surface map selection. Leaving
range, dying or disengaging releases focus. With an engaged enemy within 80px,
normal attacks and Fireblast avoid pulling uninvolved enemies into the fight.
Fireblast retains its existing area damage; attack timers/damage are unchanged.

Autonomous heroes retreat from three nearby engaged enemies at any HP, or two at
75% HP or below. While already recovering, the two-enemy threshold is 90% to avoid
oscillation after healing. Surface group retreat goes directly to the shop shelter,
clearing gathering/crafting goals; cave retreat uses the ladder. Graveyard escape
and waiting-for-dawn decisions retain priority inside the locked grounds. Heroes
continue returning fire on engaged attackers while retreating. Manual movement is
not overridden by group pressure. Telemetry reports `outnumbered_retreat`.

No save schema or SD artwork changes. Thresholds are initial tuning, not a claim
of long-run difficulty balance or hardware performance. Focused coverage lives in
`tests/test_multi_combat.py` / `.cpp` alongside existing retreat/spell regressions.

Validation: multi-combat, retreat self-defense, spells, day/night and graveyard
regressions pass. Firmware build passes at 2,393,471 / 3,145,728 bytes flash (76.1%)
and 219,140 / 327,680 bytes static RAM (66.9%). No device upload performed.


## Groundskeeper's private shack (2026-12-25, not flashed)

The keeper now lives in a small thatched shack at (176,300), beside the cemetery
entrance outside the fence. It reuses the existing frontier cottage art and
replaces the old keeper-garden landmark, preserving prop/landmark counts. Static
building collision and a story-only interaction apply at every hour: no interior,
unlock condition, player entry window, key, countdown or shelter benefit.

Dusk warnings explicitly mention rising dead and refuse shelter; a final warning
accompanies late dusk. At nightfall the gate closes and the keeper walks from it
to his own door, disappearing inside with his lantern. This is a six-second
visual beat on the existing world clock, not a timed player objective. Every
grave remains dormant until he is inside, including early-night cached loads.
His door remains visually closed; narrative text describes it shutting and the
bolt sliding home. A trapped hero hears "You stayed. You are alone." Inspecting
the shack after his retreat gives no answer and recalls his warning.

Keeper rendering, interaction, moving lantern and frame invalidation share the
same position/visibility helpers. Cosmetic roster visitors leave at dusk and
cannot appear in Hollowrest overnight, preserving the solitude. The keeper
returns at dawn; the shack remains permanently inaccessible. Other districts'
visitor behavior is unchanged. No new art payload, SD-pack change or save schema.

Review frames: `assets/woodland/previews/graveyard/shack_day.png`,
`keeper_retreat.png`, and `shack_locked.png` in that same directory. Source map:
`tools/build_graveyard_map.py`; behavior: `src/graveyard_runtime.h`.
The graveyard regression now checks all-hours shack collision/interaction,
walkable retreat, keeper-before-enemy ordering, lantern disappearance, no phantom
keeper interaction, and dusk/night visitor suppression.

Validation: graveyard, roster/live-world and day/night regressions pass; map
previews regenerated and inspected. The Cardputer firmware build passes at
2,392,723 / 3,145,728 bytes flash (76.1%) and 219,140 / 327,680 bytes static RAM
(66.9%). No device upload performed.

## Required SD card / single game target (2026-12-25)

User clarification: the game requires an SD card; do not develop or maintain a
separate SD-free version or spend content work on supporting cardless play.
The wrapper already enforces this: `src/game_main.cpp` returns before
`hollowRoadSetup()` if `storageBegin()` fails, and never activates the game loop.
Resident-versus-SD artwork configurations mentioned in prior validation are host
test configurations, not separate game releases. Resident assets and read-error
fallbacks currently in source do not provide a playable cardless build. Keep one
SD-required firmware target; artwork may use resident or streamed storage as
appropriate to its dimensions and working-memory cost.

## Hollowrest haunted graveyard (2026-12-25, not flashed)

Added Hollowrest at chunk (0,-4), north of Bracken Verge, preserving the existing
48 districts. The 640x368 enclosed burial field has wide loop paths, a single
north gate, and a road around the outside so other districts remain accessible.
Facilities are outside the cemetery. The groundskeeper patrols by day, approaches
the gate at dusk and warns visitors, locks it at night, and opens it at dawn.
Collision and navigation both respect closure; a visitor in the doorway remains
on their side. Autonomous heroes leave at dusk or evade inside until dawn.

There are no surface enemies during day/dusk/dawn. Eight graves can produce level
16–23 Grave Revenants (enemy ID 11), with a maximum of three rising/alive at once.
Staggered opportunities roll 35%, retrying every 20–45 seconds. A three-second
soil disturbance reveals the creature before activation. Revenants move at
12px/s versus the hero's 18px/s, with short local pursuit. Dawn clears enemies
and telegraphs without loot, including when loading a cached map. Normal loot
and optional ragged scarves reuse existing items; no new equipment or save schema.
User clarification: graveyard enemies are ground-rising skeletons/undead only,
never shadows. All eight authored encounters are skeletal Grave Revenants and
the shadow transformation rule now explicitly excludes the graveyard map.

Original art/prompt retained under the game's `assets/woodland/source/graveyard/`.
The built-in imagegen atlas is normalized by `tools/prepare_graveyard.py`.
`tools/build_graveyard_map.py` owns map geometry; companion edits use the
`graveyard_district.json` profile and its rebuild now includes this map. Regenerate
`src/woodland_assets.h` normally. Critical structures, keeper, and one fallback
enemy frame remain resident; seven enemy frames stream through the existing SD
cache. The new project SD pack is 438676 bytes (+7168); it must accompany the
firmware when eventually deployed. Nothing has been copied to hardware.

Review map: `assets/woodland/previews/hollowrest_graveyard.png` in the game repo;
artwork and firmware-rendered day/night/rising frames: `previews/graveyard/` in
the woodland pack. Focused resident/SD tests cover phase changes, sparse spawning,
gate collision/nav, doorway safety, interior connectivity and exterior bypass,
AI refuge selection, cached daytime cleanup, missing-SD visuals and map rebuild.

Validation passed: resident/SD graveyard suite; enemy distribution and isolated
ring rebuild; day/night, shadow, frontier, SD artwork and Cardputer chunk-cache
regressions; 13 world-builder and nine frontier asset tests. Full world atlas
includes the new northern district. Firmware `pio run -e cardputer-hollowroad`
passes at 2391627/3145728 flash (76.0%) and 219140/327680 static RAM (66.9%).

## Autonomous decision and route telemetry (2026-12-25, built, not flashed)

Decision events now include the active hero, preferred skill, challenge journey
and whether a selected enemy is engaged. A `path_plan` is emitted for each
changed decision with the navigation cells, weighted route cost, first waypoint
and reachability; path failures identify missing cells, route-build failure or a
disconnected map. Death-run summaries aggregate decision time by goal/reason/
skill/journey/selection rule and count route failures, stalls and recoveries. A six-site
regression now walks from each new-enemy site's entry road into actual attack
range using the runtime navigation and collision functions. These additions are
telemetry/tests only and do not alter autonomous choices.

## Simulator gear-change telemetry (2026-12-25, built, not flashed)

Telemetry now emits lossless `equipment_change` events for runtime gear changes,
including slot, old/new item IDs and names, and source. Loot auto-equips are
identified as `loot_pickup`; manual inventory, bank upgrades, and equipment
constraint changes have their own source values. This adds observability only:
the hero still has no voluntary inventory-discard action. Ground loot lifecycle
continues to use `drop`, `pickup`, and `drop_expired`. The schema is documented
in `tools/SIMULATOR.md`. Focused gear/enemy/quarry tests, simulator telemetry
validation, and the Cardputer firmware build pass. No device upload occurred.

## Enemy distribution and level gaps (2026-12-25, built, not flashed)

Reviewed all 48 authored surrounding maps. Previously T3 repeated the same
scavenger/toad/rat mix at levels 13–20, leaving base levels 21–24 and 26–30 absent.
Four existing but unconnected sprite families now have enemy definitions and
runtime dispatch: Bristle Boar (ID 7), Slateback Wolf (8), Carrion Hawk (9), and
White Tusk (10, corner boss). Existing movement/attack systems are reused; charge
and dive are animation poses, not new movement mechanics. Boar/wolf normal
material rolls use existing leather scraps; hawks use feathers (30%). Generic
ordinary/boss rewards remain. No new items or changes to 1% equipment chances.

Forty T2/T3 maps now have habitat-specific encounter overrides. Wolves favor
ridges/groves, boars fields/bracken, hawks exposed stone, and toads/crabs/sprouts
wetlands. Dry outer districts no longer receive automatic toads. T1 and home
encounters are unchanged. T2 stays levels 11–20; T3 ordinary enemies span 16–28,
with the gentler Mossgate approach at 16–23 and corner bosses at 29–30. Every
base level 1–30 is now represented across the authored rings. The existing level
30 cap is unchanged; this is not a level-31+ expansion. Outer encounter levels
are assigned by depth from the inward edge, preserving all positions and counts.

Removed Slatehook's hardcoded level-15 override: it now uses its authored level
25. Quarry identity, art, fight rules and rewards are unchanged. The Mossgate
sanctuary remains free of encounter spawns. Some eligible rat slots can still
become Rune Keepers with their existing +2 level modifier.

Updated district source profiles as well as map JSON. Fixed the T2/final-frontier
decorative dressing sequence so it reapplies authored encounter overrides rather
than replacing slots 1 and 4 with the old generic pair. A full isolated map rebuild
is tested against every authored encounter record. No save layout changes or
migration work. New enemy art was already resident in the generated asset catalog;
the SD pack remains 431508 bytes, with no new art dependency.

Audit tool: `tools/audit_encounters.py`; per-map output:
`assets/woodland/previews/enemy_distribution.json`. Existing-art animation review:
`assets/woodland/previews/enemy_roster.png`, regenerated by
`tools/render_enemy_roster.py`. `tests/test_enemy_distribution.py/.cpp` validate
habitats, all base levels, generator round trips, 48-map runtime spawns, species
poses, town safety, Slatehook's actual level and animal material dispatch.


Validation passes: the distribution suite, isolated rebuild of all surrounding
maps, T2/frontier gameplay and navigation, quarry rewards, shadow behavior,
woodland enemy dispatch, Cardputer chunk cache, 13 world-builder tests and nine
frontier asset tests. The older frontier fixture was updated for existing shop
checkout phases and current named-equipment stats/art; no shop or gear behavior
was changed in this pass. Firmware: 2364807/3145728 flash (75.2%),
219084/327680 static RAM (66.9%): +396 flash bytes, unchanged static RAM.
No device flash, SD copy, erase or serial session. Host checks do not measure
hardware performance or establish long-run difficulty balance.

## Second scarce batch and woodland enemies (2026-12-25, built, not flashed)

Added another 18 loot-only items: nine weapons (three per combat style) and
Fernweave, Stonepatch and Rainthread three-piece armor sets. The catalog is now
142 items (new IDs 124–141). These are early-game sidegrades, aimed at levels
1/5/10, without equip gates or new passives. Each item has one independent 1%
drop roll from its assigned species; no shop stock, bonus-pool entry, guaranteed
run reward or pity mechanic. Six independent rolls mean about 94.1% of kills
yield none of that species' six new rares. Existing item chances are unchanged.

| Enemy / rare pool | Melee | Ranged | Magic | Armor |
| --- | --- | --- | --- | --- |
| Thorn Beetle / beetle | Needlebark Knife | Willowisp Bow | Acorn Wand | Fernweave hood/jacket/leggings |
| Burrow Crab / crab | Pebblehead Hammer | Staghorn Bow | Flintroot Staff | Stonepatch coif/jacket/leggings |
| Mistcap Sprout / sprout | Rainsteel Cutlass | Sedge Recurve | Mistglass Crook | Rainthread hood/robes/leggings |

Three new enemy definitions (IDs 4–6) use existing movement/melee AI with separate
HP, damage and attack intervals (1450/2300/1800 ms). Each has twelve original
32x32 directional idle/walk/attack sprites. They replace encounter slot 3 in six
first-ring maps: beetles in Rootbound/Sunward, crabs in Stonebloom/Fernwater,
sprouts in Mosswatch/Waystone. Encounter counts/positions and boss/warden/shadow
slots are unchanged. Source district overrides retain the assignments on rebuild.
Rune Keeper selection now considers eligible wood-rat slots only, so a new
species cannot consume its candidate location without spawning a keeper.
Additional material drops use existing herbs/flint/mushroom items (30%).

All new equipment and enemy art uses the existing fixed 32-slot SD cache. The
matching pack is now 431508 bytes (508 sprites, 431492 payload bytes). Explicit
manifest storage="sd" supports the new enemy assets; earlier enemy art remains
resident. Missing SD artwork displays `SD artwork unavailable`; the new enemies
fall back to resident rat artwork and regain their own sprites after recovery.
Copy the regenerated `sdcard/hollowroad/equipment.pak` with the matching firmware
at deployment. No card copy, flash, erase or serial session was performed.

Source stats/drop mirror: `assets/woodland/woodland_rare_equipment.json`.
Built-in imagegen source atlases and exact prompts:
`assets/woodland/source/woodland_rares/`. Importers:
`tools/prepare_woodland_rares.py`, `tools/prepare_woodland_enemies.py`, then
`tools/game_data.py` and `tools/generate_woodland_header.py`. Native previews:
`assets/woodland/previews/woodland_rares/`. Armor preserves existing masks/pivots;
weapons have occupied grip points, with upright staffs anchored to their shafts.

Progress v20, roster header v10, hero record v9 (664 bytes), death loot v10,
shared-bank schema v23. Per-hero bank records are 592 bytes; their existing v1
metadata validates itemCount=142. No migration readers added; incompatible
formats are rejected. Character generation and fresh-start token unchanged.

Validation: 287 equipment cases/2296 frames match companion and SD rendering;
new item gameplay, bank/save/death-loot round trips, species-specific real kills,
scarcity, six authored spawns, 36 enemy poses, SD/resident sprite equality and
missing-pack fallback/recovery pass. Prior rare/armor/weapon suites, current-save
integrity, SD corruption/recovery, 14 game-data tests, 13 world-builder tests and
starting-ring checks pass. Enemy armor, timber, spear, quarry, bow, shop, manual
control and Cardputer chunk regressions pass. Hardware timing/cache pressure is
not measured.


Firmware build passes at 2364411/3145728 flash bytes (75.2%) and
219084/327680 static RAM bytes (66.9%): +6632 flash / +4000 RAM versus the
previous batch. The pack grows by 119808 bytes. Runtime allocations are additional.

## SD artwork and low-level rare batch (2026-12-25, built, not flashed)

Implemented the user's requested sequence: SD-backed equipment art, then nine
low-level weapons and nine armor pieces (three complete sets). Save compatibility
was explicitly waived for rapid development; new formats reject old records.

Cardputer equipment/item artwork is now read from `/hollowroad/equipment.pak` on
SD into a fixed 32-slot cache (1024 bytes per slot, 33036 bytes including metadata
and counters). All 382 selected sprites occupy 311684 payload bytes; pack size is
311700 bytes. Scene art, base hero, palette and sprite geometry remain in flash.
The generator emits the matching header and `sdcard/hollowroad/equipment.pak`.
Copy that file to the game card along with the matching firmware when deploying;
no card copy or upload was performed. See `sdcard/README.md` for exact procedure.

The cache warms equipped armor directions/poses and held weapons on outfit/map
changes. Visible loot, menus and other actors load on demand; closed inventory
art is not loaded just because it is carried. LRU eviction bounds memory, no
runtime application-flash writes, no per-pixel SD access. Missing/mismatched packs
and invalid payloads fail safely, show `SD equipment art unavailable`, omit
unavailable layers and retry after three seconds. Pack header identity/length,
per-sprite checksum and palette bounds are checked. This is synchronous miss I/O;
actual SD latency, runtime heap and busy-scene cache behavior need device testing.

| Enemy's existing loot table | Melee | Ranged | Magic | Armor set |
| --- | --- | --- | --- | --- |
| Hedge Scavenger | Tinleaf Dirk | Reedwhistle Bow | Dewdrop Wand | Amberguard coif/jacket/leggings |
| Mossback Toad | Rivet Mace | Briarhook Bow | Cinderbud Staff | Briarhide hood/jacket/leggings |
| Rune Keeper | Copperthorn Sabre | Foxtrail Recurve | Glowcap Crook | Candleglow hood/robes/leggings |

Each of the six new items in a table has an independent 1% drop chance. Existing
rewards retain their chances. New items are loot-only (buy=0, sellable), no level
equip gate, aimed at roughly levels 1–15 through modest stats and speed tradeoffs.
No new special combat mechanics. Definitions/stats/drop-source mirror lives in
`assets/woodland/early_rare_equipment.json`. IDs 106–123; total catalog 124.
Melee selector codes 12–14; ranged/magic 11–13; head 13–15; chest/legs 14–16.

Original built-in imagegen atlases and exact prompts are retained in
`assets/woodland/source/early_rares/`; `tools/prepare_early_rares.py` normalizes
art to the locked palette and existing grip/garment masks. New armor has golden
brown, burgundy and ivory/violet appearances. Previews are under
`assets/woodland/previews/early_rares/`. All 239 cases (1912 frames) match the
independent companion renderer AND the real SD-pack/cache renderer byte-for-byte.
The 48 new cases cover weapons, full outfits and old/new mixed garments/shields.
These are normal idle/action poses, not captures of every combat animation.

Banks now use 520-byte per-hero records in alternating `b0a`/`b0b`…`b3a`/`b3b`
keys with a last-written `bankcommit` header (v1, itemCount=124). This removes the
old combined-bank size limit; partial writes leave the committed generation
readable. Current hero records 628 bytes (v8), roster header v9, progress v19,
death loot v9, shared-bank schema v22. Character generation and fresh-start token
are unchanged. Old roster/progress/bank/death migration readers were removed,
including large static scratch arrays. Current-save and corruption tests replace
obsolete migration expectations. Account unlock handling is unchanged.

Final firmware: 2357779/3145728 flash bytes (75.0%), 215084/327680 static RAM bytes
(65.6%). Versus the prior 106-item build: 243288 fewer flash bytes and 22552 fewer
static RAM bytes, despite 18 new items and the cache. Framebuffer/runtime allocations
are additional. Build passes; equipment, rare-content, current-save integrity,
SD fault/recovery, cache, prior armor/weapon and 14 game-data checks pass. Enemy
armor, timber, spear, quarry, bow, shop visits, manual controls and Cardputer chunk
regressions pass. Host tests use the shared Cardputer simulator profile (the
platform adapter defines CARDPUTER_HOLLOWROAD). No flash, erase or serial run.

## Rapid-development save policy (2026-12-24)

User explicitly waived save migration and backward compatibility during rapid
development. Upcoming storage/catalog changes may use a new save layout without
legacy migration readers. Continue validating current-format saves and safely
reject incompatible records rather than interpreting them as the new layout.
This supersedes older migration requirements below. No device erase, upload or
save reset was performed by this policy update.

## Content-first weapon batch (2026-12-24, built, not flashed)

User wants existing game content fleshed out before adding new features. Added
three melee, three ranged and three magic weapons, using the existing combat,
shop, equipment and projectile systems. No new mechanics or SD art streaming.
Shop stock uses the same highest-combat-skill unlock as the armor batch; wearing
gear is unrestricted. These are shop items, without new drop-table rolls.

| Unlock | Melee | Ranged | Magic |
| --- | --- | --- | --- |
| 10 | Rustguard Sabre | Ash Shortbow | Emberwood Wand |
| 35 | Quarry Cleaver | Horn Recurve | Amberfocus Staff |
| 70 | Dawnsteel Longsword | Moonstring Longbow | Astral Crook |

Stats/price mirror: assets/woodland/weapon_progression.json; authoritative runtime
properties are src/equipment_catalog.h, with prices generated from
item_definitions.json. Faster/lighter and slower/heavier choices use independent
power, delay and accuracy. Existing named weapon passives remain as before;
new items have no new passive effects. Existing generic bow-draw visuals remain.
Melee selectors 9–11, ranged/magic 8–10; explicit held-asset dispatch avoids tier
array indexing, and load sanitization retains the new selectors.

Nine distinct 16x16 indexed held sprites double as inventory icons: 2304 bytes
of raw pixel data, with no per-direction image duplication. Built-in imagegen
source/reference/layout/prompt live in assets/woodland/source/weapon_batch/.
Regenerate with tools/prepare_weapon_batch.py then
tools/generate_woodland_header.py. The exporter fits each cell to established
native bounds/palette and records an occupied grip near the existing hand point.
Old armor and weapon art is unchanged. Native review sheets are under
assets/woodland/previews/weapon_batch/. All nine items alone plus every new
armor set (and all six shields across melee sets) are included in 63 new cases.
All 191 equipment cases/1528 idle/action frames match companion rendering.
These are host normal-pose checks, not hardware captures of every special phase.

Item IDs 97–105 append to the previous catalog; total 106. Progress stays v18 /
generation 2, no fresh-start token change. Shared bank v21, private bank v7,
hero disk/header/record v9/v8/v7, death loot v8. Explicit 97-item migration
readers retain previous 79/76/73/72-item readers. New weapon tests pass on desktop
and Cardputer profiles: stats, cooldowns, ammo/rune use, shop thresholds, full-bag
swaps, role choice, banking, all-item save/death-loot round trips, prior roster,
bank and death-loot migration, and checksum rejection. Armor progression in
both profiles, legacy shared saves, enemy armor drops, bow runtime and 14
game-data checks also pass.

Resource facts: artwork/tables are compiled into application flash, not streamed
from SD. Live inventory/bank counts and migration scratch consume RAM; hero/bank
persistence uses NVS. SD contains chunk snapshots and death loot. Board flash is
8 MiB but current application partition is 3 MiB. Final firmware uses 2601067
bytes flash (82.7%) and 237636 bytes static RAM (72.5%): +12892 flash / +13368 RAM
versus Starwoven. This includes catalog growth and migration buffers; sprite
bytes alone understate cost. Build totals do not measure runtime free heap or
performance. Current per-hero record is 592 bytes; four private banks together
are 1720 bytes, below the 1984-byte Preferences limit. Under the existing bank
layout that limit allows at most 122 item types; further expansion beyond that
needs a storage layout change. No firmware upload or device benchmark performed.

## Distinct Starwoven artwork (2026-12-24, built, not flashed)

User requested a clear Starwoven/Acolyte distinction and approved the other sets.
Starwoven now has dedicated dark slate-blue/charcoal cloth, pale silver trim and
star details on its hood/robes, plus matching leggings. Added three inventory
icons and 24 directional idle/action layers. Acolyte and the other sets retain
their original artwork; gameplay stats, prices, item IDs and save formats remain.

Source atlas created with built-in imagegen is saved under
assets/woodland/source/starwoven/generated.png; prompt.txt records the exact
prompt, reference.png/layout.json record the input sheet. The reproducible
exporter tools/prepare_starwoven_assets.py normalizes each generated cell to its
original bounds, locked palette and exact garment alpha mask, preserving pivots
and protecting skin/neighboring slots. It appends new assets without rewriting
old sprites. Run it, then tools/generate_woodland_header.py. Equipment and item
rendering use the new assets; companion aliases now resolve Starwoven directly.

Asset checks cover all 27 exports, masks/pivots, PNG/indexed consistency, palette
limits and visible color differences even at RGB332 depth. All 128 equipment
cases/1024 frames match the independent companion previews, including full sets,
weapons/shields and mixed armor. Native sheets were visually inspected; updated
previews are in assets/woodland/previews/armor_review, with a focused comparison
in assets/woodland/previews/starwoven/armor_sets.png. Normal poses are covered;
this is not a device capture or exhaustive special-animation review.

Firmware build passes: RAM remains 224268 bytes (68.4%); flash 2588175 bytes
(82.3%). No upload performed. This supersedes the earlier shared-art note for
Starwoven only.

## Equipped armor visual review (2026-12-24)

Added 48 composite outfits to the native equipment renderer and pixel-comparison
suite: all six new complete sets, each with a runed sword/tower shield, war bow,
archmage staff or wood axe, plus all 18 new pieces mixed with older armor and a
runed sword/shield. All four directions and idle/action poses are checked: 128
catalog cases, 1024 frames total. Independent companion expectations live in
assets/woodland/armor_review_cases.json. Both rendering tests pass; firmware
build passes with unchanged memory usage. No gameplay/artwork fixes were needed.

Visual review found no displaced garments, grips or incorrect shield layering
in the exported examples. These are host-rendered normal equipment poses, not
hardware captures or a review of every animated spell/bow/gathering phase.
The sets reuse existing garment art; Acolyte/Starwoven and Marsh/Dusktracker have
similar silhouettes, and some pieces are visually identical.

Preview sheets: assets/woodland/previews/armor_review/{armor_sets,
armor_sword_shield,armor_bow,armor_staff,armor_axe,armor_mixed,progression_armor}.png.
Regenerate with tools/render_equipment.py --output
assets/woodland/previews/armor_review and repeatable --group selections.
No upload performed.

## Armor across level ranges (2026-12-24, built, not flashed)

Added 18 shop armor items (IDs 79–96), grouped into six head/chest/leg sets.
Unlocks use the hero's highest Attack, Strength, Defence, Ranged or Magic level;
HP and gathering levels do not unlock stock. Earlier sets remain available.
These are purchase thresholds, not wearing requirements; role changes and
recovered death loot keep working. Existing equipment/drop tables are unchanged.

| Shop level | Set | Total armor | Armor accuracy bonus | Full-set price |
| --- | --- | --- | --- | --- |
| 1 | Padded coif, vest, leggings | 6 | — | 38g |
| 10 | Marsh hood, jacket, leggings | 10 | 14 ranged | 150g |
| 20 | Acolyte hood, robes, leggings | 10 | 30 magic | 280g |
| 35 | Ironwatch helm, mail, greaves | 23 | — | 690g |
| 50 | Dusktracker hood, jacket, leggings | 18 | 32 ranged | 1120g |
| 70 | Starwoven hood, robes, leggings | 18 | 40 magic | 1720g |

The existing 40 accuracy cap still includes weapon bonuses. Automatic shopping
uses the same unlocks as manual shop stock; manual checkout rechecks eligibility.
Prices and independent item stats live in item_definitions.json and
src/equipment_catalog.h. assets/woodland/armor_progression.json mirrors the new
catalog for companion aliases and validation; tests assert stats/prices agree.
All pieces reuse established icons and directional garment art (no new bitmap
assets). Companion presets and native rendering checks include each new item.

Catalog size is 97. Progress remains v18/generation 2; no reset-token change.
Shared bank v20, private bank v6, hero disk/header/record v8/v7/v6, death loot v7.
Explicit 79-item readers preserve deployed saves alongside earlier readers,
including carried/worn gear, four private banks and checksummed SD death loot.
Head selectors extend through 12, chest/leg selectors through 13. Character
load sanitization preserves them. Cardputer hero records are 572 bytes and the
four-bank record is 1576 bytes, both below the 1984-byte Preferences limit.

Validation: new progression tests pass in desktop and Cardputer host profiles,
covering all unlock boundaries, purchases, full-bag swaps, banking, role changes,
all-item save/death-loot round trips, 79-item roster/bank migration and corrupted
checksums. Legacy saves, loot armor, timber, item equipment, manual controls,
shop visits and Cardputer chunk/storage regressions pass. All 80 equipment
render cases match companion previews; 14 game-data tests pass. Firmware builds
with 224268 bytes static RAM (68.4%) and 2561027 bytes flash (81.4%). No upload or
hardware performance test. The wrapper's invalid pasted shell command on the
first platformio.ini line was commented out to restore builds, not executed.

## Woodland art consistency (2026-12-18, built, not flashed)

Reviewed regional scenes against the delivered props. The eight procedural tree
variants were visibly flatter than the established detailed woodland artwork.
Replaced them with indexed derivatives of the existing dead-tree, sparse-fir,
birch and dense-fir _a/_b sprites, with small crown offsets and edge protection.
This restores weathered bark, irregular branching and clustered foliage. Source
is `tools/prepare_landscape_assets.py`; regenerate assets then woodland header.
All 32×48 canvases, [16,46] anchors, palette colours and opaque pixel counts are
preserved; root pixels are unchanged. No IDs, collision, harvesting or saves change.

Updated `assets/woodland/STYLE_LOCK.md`: muted woodland colours, detailed props,
quiet ground, upper-left light, native pixel scale and restrained effect accents.
Removed references to unavailable anchor images and corrected Cardputer viewport.
Before/after: `assets/woodland/previews/landscape/tree_style_comparison.png`.
Palette/anchor checks, four terrain tests and landscape source tests pass.
Native regional rendering/recovery checks pass, and all map previews regenerated.
Firmware build succeeds; no upload performed.

## Readable action particles (2026-12-18, built, not flashed)

Gathering particles now run for 620 real milliseconds independently of 1x/10x/20x
simulation speed: wood chips, rune sparks and forage leaves. Successful melee
hits add a short slash/spark burst; enemy defeats add a rising dust puff. Existing
fireballs, arrows, gathering poses and tree-fall gameplay timing are retained.

`src/action_visual.h` defines a bounded four-effect pool (96 bytes). Entries are
scoped to hero, chunk and cave; scene clearing discards them. Repeated actions of
the same kind allow the existing effect to finish; a full pool skips additional
cosmetic events. Render invalidation tracks real-time frames and expiration.
No gameplay RNG, damage, harvesting cadence, drops, persistence or save layout
changes. This is code-drawn pixel art with no additional sprite assets.

`tests/test_action_effects.cpp` checks wall-clock duration, repeat suppression,
scene/hero isolation, wraparound, clearing, distinct animation frames and RNG
preservation. Gathering, bow and spell runtime regressions pass; gathering tests
now advance both clocks before actions. `tools/render_action_effects.py` creates
`assets/woodland/previews/actions/effects.gif` and `effects.png` through native
firmware rendering. PlatformIO build passes: RAM 209,924 bytes (+96), flash
2,549,847 bytes (81.1%). No upload or device performance measurement performed.

## Rounded road bends (2026-12-18, built, not flashed)

The four elbow road masks now use quarter-circle surfaces in all eight regional
sets and all four texture variants. Dirt wheel ruts follow the bend. Straight
roads, junctions and full-width boardwalk geometry retain their existing shapes.
Each curve keeps the original eight-pixel road mouths, so neighbouring tiles
connect. This changes generated artwork only: map topology, movement, collision,
RNG, saves, sprite IDs and asset counts are unchanged.

Source: `road_pixel` in `tools/prepare_landscape_assets.py`; regenerate that script
then `tools/generate_woodland_header.py`. `tools/render_road_curves.py` creates
`assets/woodland/previews/landscape/road_curves.png`. Tests cover all four curve
mouths and connected surfaces, texture variation and matching borders. Landscape
source and all-49-map navigation/recovery checks pass; native regional rendering
also passes with gameplay RNG preserved. Full-map previews regenerated.
Firmware build passes with unchanged 209,828 bytes RAM and 2,548,943 bytes flash
(81.0%). No upload performed.

## Terrain texture variation (2026-12-18, built, not flashed)

All eight regional terrain sets now have four texture variants per tile class:
2,048 indexed tiles total, including 1,536 new variants. Ground uses less uniform
speckling and varied grass/flower placement; roads have varied wear; water uses
muted, irregular ripples and shoreline reeds; boardwalks have different knots.
Connection edges remain identical across variants of each road/water tile.

A stable coordinate/region hash selects variants without touching gameplay RNG.
The 64 tile classes, compact map arrays, collision, navigation, resource placement
and save layouts are unchanged. Existing sprite IDs remain stable. Runtime,
map previews, world editor and companion use the same selection. Art remains
compiled into firmware, rather than streamed from SD.

Regenerate with `tools/prepare_landscape_assets.py`, then
`tools/generate_woodland_header.py`. `tools/render_tile_variation.py` produces
`assets/woodland/previews/landscape/variation_comparison.png` using the retained
before snapshot; `tools/render_landscape.py` renders eight native regional views.
Terrain tests verify all four patterns differ, connection edges match, and hash
fixtures/distribution agree. All 49 maps pass navigation/collision checks;
native rendering preserves RNG and validates wet hero/loot recovery. Landscape
source tests (3), texture tests (2), companion tests (23) and editor tests (13)
pass. PlatformIO build succeeds: 209,828 bytes static RAM (unchanged),
2,548,943 bytes flash (81.0%). No firmware upload performed.

## Settlement NPC population (2026-12-18, built, not flashed)

Added 26 named locals and two generic shop-customer roles, supplementing the
three walking Mossgate residents, merchants and teller. Fifteen outdoor actors
populate Home, Oldwood, Fernwater, Sunward, Stonebloom, Old Quarry, the farm route
and Mossgate; interiors receive assistants, inn patrons and bank customers.
New actors stand at authored positions and face nearby heroes. They have no
collision, combat targeting, economic simulation, daily schedules or save state.

Enter/E talks within 23 pixels, with two alternating lines per NPC and a name/
role header. Existing service/door/ladder/campfire/crafting actions take priority.
Ambient chatter is limited to once per 45 real seconds per hero and suppressed
by combat, messages, menus, banking and inn rest. Dialogue display duration scales
with the current 1x/10x/20x setting to allow roughly four real seconds of reading.
Rendering and dialogue leave gameplay RNG untouched; no save layouts changed.

`src/settlement_npcs.h` contains placements, identity, dialogue and visibility;
`src/settlement_npc_render.h` uses the three existing directional townsfolk sets.
Actors join outdoor depth sorting or indoor foreground/background layers.
Mossgate Inn now shares the wide shop/inn renderer so its three patrons remain
visible; its existing welcome, paid rest and trading logic is retained. Bank
and shop counters and entrances retain their original coordinates.

`tools/render_settlement_npcs.py` produces
`assets/woodland/previews/npcs/screens.png`; population details are recorded in
`assets/woodland/NPCS.md`. NPC tests pass for all new outdoor positions and
routes, room visibility, dialogue, service priority, cooldown, RNG preservation,
20x readability and indoor text bounds. Manual-control, hero-voice, Mossgate
journey/inn and roadside-inn regressions pass. Firmware builds at 209,828 bytes
static RAM (+136) and 2,140,267 bytes flash (68.0%). No upload performed.


## Buildings and settlement character (2026-12-18, built, not flashed)

Added seven structures: covered crafting workshops at Home, Stonebloom Clearing
and Old Quarry Road; hunters’/pilgrim shelters at Rootbound Trail, Mosswatch
Hollow and Waystone Grove; and a thatched smallholding at Sunward Path.
Twelve existing merchant façades now use region-appropriate cottages or inns.
Oldwood and Fernwater have two-storey slate-roofed inns with red awnings; their
existing paid rest, trading and cellar behavior is unchanged. Other replacements
use slate timber cottages or warm thatch. New cottages/shelters are scenery;
workshops enclose existing crafting pads rather than introducing new recipes.

Uses existing indexed frontier building art, adding no texture data. Authoring
is `assets/woodland/maps/building_profiles.json`, applied by the shared landscape
composer. Additions append stable prop slots without reusing resource IDs;
existing merchant props retain their slot and foot anchor. No save migration or
reset-token change. Home's legacy collision list gains the workshop footprint,
also reflected in companion collision previews. Building slots are idempotent
when previews recompose a map. Narrow road bends at Stonebloom/Quarry retain their
full clearance; Home's workshop leaves the fence-side passage connected.

Native renderer previews: `assets/woodland/previews/buildings/screens.png`,
regenerated by `tools/render_buildings.py`. Source/slot checks, building entrance
and render tests, roadside inn behavior, timber crafting/migration, and the
23-test companion / 13-test world editor suites pass. Full walking checks across
all 49 maps also pass, with peak navigation queue 290/1024. Firmware builds at
209,692 bytes static RAM and 2,137,067 bytes application flash (67.9%).
No upload performed. See `assets/woodland/BUILDINGS.md` for placement details.


## Regional scenery and water (2026-12-18, built, not flashed)

The user authorized a full artwork/map variety pass. All 49 authored surface
maps now select one of eight scenic themes: moss, meadow, fen, slate, autumn,
farmland, village and ash. Added 512 palette-indexed terrain tiles, including
regional road textures, flowers, grasses, stones, shores and boardwalks, plus
two cosmetic tree silhouettes for each of the four harvesting tiers. Theme
seeds make dressing deterministic; rendering does not consume gameplay RNG.

Ten maps have solid water and walkable road crossings: Fernwater Crossing,
Sagewater Hollow, Coldwater Trail, Mossfen Crossing, Emberreed Fen, Sunken Mile,
Rainbarrow Fields, Mosswatch Hollow, Bramble Den and Mossgate Farmsteads.
Both movement and the optimized navigation lattice include water clearance.
Offline composition reserves facilities, encounters and runestone approaches,
and relocates small props to dry ground while retaining ordered prop IDs,
asset identities, disabled flags and logical road masks. Original map JSON is
unchanged; the derived prop coordinates/collisions are generated together.
Loaded outdoor heroes and newly materialized death loot recover to nearby open
ground when older coordinates are obstructed. No save layouts, reset tokens,
item drops or harvesting requirements changed.

Source: `assets/woodland/maps/landscape_profiles.json`, `tools/landscape.py`,
`tools/prepare_landscape_assets.py`; regenerate with that asset script followed
by `tools/generate_woodland_header.py`. Map previews and the desktop editor use
the shared scenic composer. `tools/render_landscape.py` captures native 240x135
firmware frames; `tools/render_woodland_map.py --all` renders the full atlas.
The scenic tiles still live in application flash: SD artwork streaming is not
implemented or required for this set. SD retains its existing cache/loot role.

Firmware build: 209,692 bytes static RAM (+16) and 2,136,987 bytes application
flash (67.9%). Full all-map walking regression passes for resources, banks,
crafting, shop/cave entrances, with a peak navigation queue of 290/1024.
New tests cover water/navigation agreement, dry position recovery, persistent
loot, rendering RNG and deterministic source/save identity preservation.
Timber crafting/migration and roadside inn regressions pass. Native previews:
`assets/woodland/previews/landscape/screens.png`; full world:
`assets/woodland/previews/world_atlas.png`. No upload performed for this change.


## Text dashboard and 20x experiment (2026-12-18, flashed 08:57 local)

User chose a switchable text dashboard first, with no USB mouse movement, and
an additional 20x speed. V toggles dashboard/graphics, also from Field Controls;
the menu title advertises the shortcut. Graphics remains the boot default.
The dashboard shows hero/control/speed, HP/gold/bag, preferred skill/XP, area and
sky phase, AI goal/reason, interaction hint and four recent log entries.
Normal gameplay bypasses the world renderer and refreshes at most every 250 real
milliseconds; input invalidation redraws immediately. Existing inventory, bank,
interaction, roster log, controls and retirement screens retain their normal UI.
Closing a screen invalidates the appropriate renderer so stale frames do not
survive view changes.

Speed now cycles 1x -> 10x -> 20x -> 1x. Neither display mode nor speed persists
across reboot. Tick cadence, per-speed simulation updates, real-minute saves,
30-real-minute player skill holds and frozen inactive heroes are unchanged.
No save layouts, fresh-start token, USB mode or HID settings changed; Richter
will not be reset. Performance logs add view=text/graphics; fps remains the game
tick rate, while push counts show actual display submissions.

Menu tests pass for all three clocks and real-time hold boundaries, dashboard
text bounds, 250 ms redraw boundary/wrap, menu/inventory round trips and unchanged
progress across view changes. Real-loop regressions pass with actual 20x combat
and Woodcutting XP/log production in text mode, frozen saves and checkpoint
throttling; manual controls and storage/migration suites also pass.
In a host-only moving scene, 1,000 render calls produced 125 dashboard pushes
versus 1,000 graphics pushes. This is not a Cardputer timing measurement: host
font calls and SPI transfer are not modeled. Clean firmware build passes at
209,676 bytes RAM and 1,872,715 bytes application flash.

Uploaded the 1,873,120-byte binary at 08:57 with flash hashes verified; NVS was
not erased. A watchdog reset exited the post-upload bootloader. Hardware boot at
08:58:08 confirms all four heroes restored without another fresh start, including
Richter's earned levels. Zeus was focused before upload and remains focused.
The recorder is active. New telemetry confirms view=graphics, speed 1x and about
30 ticks/second. V/text and 20x on-device performance comparison remains pending.

## Richter fresh start and upload (2026-12-18 08:12 local)

User confirmed keeping four heroes, naming the focused hero Richter, and clearing
the old characters, private banks and dropped loot. The wrapper enables the
one-time `HOLLOWROAD_FRESH_START_ID=2026121808UL` request. Startup removes character
preferences (including both atomic hero slots) and both SD death-loot records,
creates the normal four level-one heroes, names slot 0 Richter, saves the empty
banks, then commits the `freshstart` token. Account unlocks and unrelated device
settings are preserved. Later reboots with the same token keep the new progress.
Removal/save errors abort startup without marking the reset complete.

The seed/reset/resume host regression verifies clearing old heroes/banks/loot,
preserving account/settings, and keeping Richter's new progress on a later boot.
Existing Cardputer storage/migration and live-world combat/gathering suites pass.
Clean firmware build passes at 209,668 bytes RAM and 1,871,423 bytes application
flash. Uploaded the 1,871,824-byte binary with flash hashes verified at 08:11.
No whole-NVS erase was used. This upload includes the current tree's timer fixes,
enemy-dropped armor and roadside inns, superseding their earlier unflashed notes.

A watchdog reset exited the post-upload bootloader. Hardware logs at 08:12:17
confirm the fresh-start token was saved, active Richter, four heroes with all
skills level 1, empty banks and death loot. Richter then attacked and defeated a
Wood Rat normally. Recorder is active; initial runtime is 1x at about 30 FPS.

## Roadside inns (2026-12-18, not flashed)

Oldwood Approach (0,-1) and Fernwater Crossing (1,0) now offer supper/rest in
their existing cabins: Oldwood Inn costs 10g and Fernwater Inn 15g. The same
cabins retain trading, hut interiors, cellar ladders and exterior geometry.
Local recovery chooses these inns before a distant home retreat when affordable;
it does not send heroes across chunks to find an inn. Home remains an imp shop.
Mossgate retains its discovery requirement, free first stay and 25g later stays.
Roadside payments neither require nor consume Mossgate's saved welcome flag.

The shared inn routine runs before hut shopping, supports manual priced rest,
charges only on completion, heals to full and sleeps until daylight overnight.
Existing awake-hero handoff, frozen inactive saves and uninterrupted world time
remain. Roadside names appear in greetings, menus and hut signs; logs distinguish
roadside stays. Per-hero transient sleep/timers reuse the existing Mossgate-named
fields. No saved-layout changes, new art assets or map/collision changes.

New roadside tests cover both destinations, door reachability, local recovery,
prices, cancellation, insufficient funds, overnight payment/wake, manual service
through updateShop, menu bounds, cave prompts and preservation of the welcome.
Roadside, existing inn/handoff, Mossgate, manual controls, hut and day/night
suites all pass. Firmware build passes at 209,668 bytes RAM and 1,870,935 bytes application flash.
No upload or hardware test.

## Loot armor interaction audit (2026-12-18)

Expanded loot-armor regressions pass for pairwise manual swaps against every
other item in the same slot, including full bags and unchanged head/weapon/shield
slots. Tests cover mixed-wardrobe role changes, item conservation, deposit and
capacity-limited withdrawal, reserve-aware surplus selling, full-bank swap
refusal, direct bank upgrades and bramble-spear shield rules. Magic and ranged
outfits combine accuracy bonuses correctly, including the existing 40-point cap.
Existing migration and death-loot round trips still pass in the same suite.

Rendering checks now cover 62 cases, adding full Runekeeper and Trailwarden
outfits in all four directions and both poses. Both pass pixel comparisons with
the firmware renderer; combined outfit sheets were visually inspected. Firmware
build passes unchanged at 209,668 bytes RAM and 1,870,619 bytes flash. No gameplay
fix was needed; this audit adds regression coverage. Not uploaded.

## Enemy-dropped armor (2026-12-18, not flashed)

Added three drop-only equipment items, IDs 76–78. Existing IDs are unchanged.
Hedge Scavengers drop Scavenger Vest at 12% (chest, armor 4, ranged accuracy 1,
sell 12g). Mossback Toads drop Trailwarden Leggings at 4% (legs, armor 4,
ranged accuracy 10, sell 35g). Rune Keepers drop Runekeeper Vestments at 15%
(chest, armor 4, magic accuracy 16, sell 45g). These rolls augment existing loot;
ordinary species rolls exclude bosses, chickens, cave enemies, Briar Jack and
shadows. No shop or generic bonus drops. Existing role-aware equipment selection,
manual swaps, inventory limits, banking and death loot apply.

New worn/icon variants derive from the established indexed garment assets through
`tools/prepare_loot_armor.py`, preserving directional silhouettes and pivots with
palette tints and stitched accents. Regenerate game data and woodland headers
after asset preparation. Companion preview supports chest_item/legs_item, and
all 60 equipment preview cases match the firmware renderer. Visual review sheet:
`assets/woodland/previews/loot_armor/armor.png` in the gameplay repository.

Catalog size is 79. Progress stays v18/generation 2; chest selectors 6/7 and leg
selector 7 identify the new armor. Shared bank v19, private bank v5, hero disk/
header/record v7/v6/v5, death loot v6. Explicit 76-item migration readers preserve
the prior timber-era layouts alongside older readers. SD migration buffers stay
static. Focused tests cover drops through lethal-hit resolution, equipment swaps,
full bags, old record checksum rejection, 76-item conversion and equipped/carried/
banked/death-loot round trips. Legacy-save migration (including the 76-item
shared bank), timber, equipment, Cardputer storage, game-data and rendering suites
pass. Firmware build passes at 209,668 bytes static RAM (64.0%) and 1,870,619
bytes application flash (59.5%). No device upload or hardware test.

## Restarted-hero combat and chopping timers (2026-12-18, not flashed)

Live logs showed Elin repeatedly taking rooster hits and paying 25 gold for inn
healing without counterattacking. A save/load regression reproduced an absolute
playerAttackAt deadline from an eight-hour-old session blocking combat after the
game clock restarted at one second. The same timer-clock mismatch can affect
gathering, activity/bank reviews, spell readiness and temporary effects.

Roster loading now resets boot-relative action/review/recovery/navigation timers
for every loaded hero, not just the focused one. Old casts, ground fire and
temporary potion effects expire on restart instead of retaining old deadlines.
Journey scheduling follows the existing loaded-chunk policy. Progress, gear,
inventory, names, life counts and save layouts are preserved. Ordinary hero
switching does not reset cooldowns or grant additional attacks.

The regression loads all four saved heroes and uses the real game loop at 1x
and 10x to defeat a full-health Mossgate rooster without entering an inn; it also
checks preserved progress and same-boot attack cooldowns. Each restored hero then
selects Woodcutting at an eligible tree and must gain XP and produce actual logs
within 15 game seconds. This covers the saved chopping deadline that can leave a
hero standing beside a tree without swinging.

Validation passes on Cardputer and ordinary host profiles. Storage, legacy-save
migration, inn, menu and spell suites also pass. Clean firmware build passes at
199,636 bytes static RAM and 1,834,367 bytes application flash. The device still
has the 06:29 upload; this timer fix has not been hardware-verified or uploaded.
The low frame rate observed beside the tree remains a separate unverified issue.

## Upload (2026-12-18 06:29 local)

Uploaded the skill-choice duration, cycle/fallback and shadow-label fixes below.
The 1,834,528-byte firmware upload succeeded with flash hashes verified; NVS
was not erased. The recorder restarted and reconnected. Immediate application
boot output was not captured; power-cycle without G0 if needed.
This supersedes the earlier "not flashed" status for these fixes.
The overnight counterattack stall and frequent partial banking remain unresolved;
this upload does not claim to fix them.

## Tiered timber verification (2026-12-18, not flashed)

Woodcutting produces ordinary logs at level 1, oak at 15, maple at 45 and
yew at 60. Oak/maple/yew sell for 9/16/25 gold and each occupies one bag slot.
Six crafting-station recipes make existing equipment: oak supplies the bramble
spear and wooden shield, maple the reinforced bow and elder staff, and yew the
yew bow and archmage staff. Recipes also require flint, leather scraps or rune
splinters; exact costs live in `src/wood_crafting.h` in the gameplay repository.
The hero reserves useful ingredients from surplus sales and retrieves banked
ingredients when a recipe fits. Campfires and fuel errands use ordinary logs.

The catalog has 76 items. Progress remains v18/generation 2; shared bank v18,
private bank v4, hero disk/header/record v6/v5/v4 and death loot v5 expand item
arrays with explicit readers for previous 72- and 73-item layouts.

Expanded timber runtime tests pass for six recipes, duplicate prevention,
incomplete ingredients, bank withdrawal capacity, surplus-sale reserves, mixed
log banking, ordinary-log fuel selection, migration and persistence. Gathering
animation/drop checks pass. Firmware build passes at 199,636 bytes static RAM
and 1,834,127 bytes application flash. This verification did not upload firmware.

## Skill-choice duration and shadow labels (2026-12-17, not flashed)

Player-selected skills now hold for 30 real minutes regardless of game speed.
The transient per-hero activation flag gates a wall-time deadline in the existing
runtime field; saved pre-reboot deadlines are ignored, with no disk-layout change.
Hero switching retains the choice but does not pause its real-time expiry.
Death/restart clears the hold. Automatic reviews, including the 200-banked-log
cutoff, cannot override an active choice. Emergency actions remain unchanged.
The Field Controls Skill row shows the full Woodcutting label.

Live logs reproduced the skipped Woodcutting entry: Magic without runes changed
the preference to Attack during a fight, so the next cycle restarted at Strength.
Active player Magic choices now retain their preference while temporarily using
a bow/melee fallback, and resume Magic after combat or when runes return. Fallback
damage/kill XP follows the actual combat style, not the retained Magic preference.
The Skill cycle already included Woodcutting; a full log stock could also
immediately switch it away after closing the menu. Regressions cover both causes.
Combat text also called all generic humanoids shadows, including daytime Hedge
Scavengers. Shadow wording now requires isShadow(), while scavengers use their
actual name for hits, misses and deaths. Night-only shadow form is unchanged,
including the existing dawn transformation rather than literal despawn.
Device message logs now include phase and cycle clock for future field checks.
Earlier live logs lack that phase data, so they cannot prove an out-of-phase
true-shadow encounter.

Validation: menu regressions pass on Cardputer and ordinary host profiles,
covering both fallback weapons/XP, all cycle entries, 30-real-minute expiry at
1x/10x, timer wrap, hero switching and death cleanup. Shadow, manual controls,
item equipment, day/night, frozen-save/checkpoint, spells and inn suites pass.
The additional challenge suite reaches an unrelated armor-rating assertion
(`clothArmorRating()==7` at test_challenge_runtime.cpp:241), also with isolated
SD storage; left untouched. Clean firmware build passes at 199,636 bytes static
RAM and 1,834,127 bytes application flash. Not uploaded.

## Upload (2026-12-17 19:49 local)

Uploaded the tested manual-interaction/menu and 1x/10x speed changes below.
Flash hashes verified; NVS was not erased. The recorder was paused and restored,
and reconnected afterward. No application boot output was captured immediately
after reset; power-cycle without G0 if needed. Device 10x performance remains
unmeasured. This upload supersedes the earlier "not flashed" status below.

## Speed options (2026-12-17, not flashed)

The Field Controls Speed row now switches between 1x and 10x instead of 1x/4x;
restart still defaults to 1x. Save formats and real-minute checkpoint cadence
are unchanged. Menu tests verify both exact clock ratios; frozen-hero and
checkpoint-throttle tests cover both speeds.

Paired real-loop host runs used the same seed and 90,000 gameplay steps each
(49.5 game minutes, spanning two day/night cycles). Both survived, preserved
three unfocused hero records byte-for-byte, and matched sampled final XP, HP,
gold, carried/banked log counts, chunk and position. Fake wall time was 49.5
minutes at 1x versus 4.95 minutes at 10x. Menu and frozen-hero/checkpoint tests passed;
the natural runs also triggered an immediate Deadfall reward save, as intended.
Clean firmware build passed at 199,628 bytes RAM and 1,833,815 bytes flash.

This is not a device performance result. The existing 80-ms movement-delta cap
can still distort movement relative to timers on slow frames. At 10x a routine
checkpoint interval represents about ten game minutes of potential power-loss
rollback. No upload or device 10x benchmark was performed.

## Manual interactions and menus (2026-12-17, not flashed)

User chose contextual action menus for manual shop/inn services. Cardputer
Enter/E selects the current UI action rather than interacting through an
overlay. Gameplay hotkeys are blocked in menus. Shop counters open priced,
paged buying and reserve-aware surplus selling; Mossgate adds explicit
welcome/paid supper and rest, cancellable before completion without payment.
Purchases reuse catalog prices, capacity checks and item pickup/equipment logic.
Explicit player torch purchases do not require the AI's armor/reserve readiness.

Enter/E exits at shop doorways, not arbitrary room coordinates. Manual movement
through the doorway also exits. Nearby prompts cover doors, ladders, banking,
crafting, fire/rest and manual chopping. Bank item actions explicitly choose
deposit or withdrawal, even when some of the same item is already carried.
Inventory selection stays on real items, menu columns navigate consistently,
and retirement defaults to Cancel with a separate explicit Retire selection.

Context services hold the hero, not world time. Ordinary menus still run the
world/hero under the existing policy. Auto resumes on closing services unless
Manual was selected with M. Automatic shopping, inn handoff, shelter rules and
save layouts remain; interaction/rest UI state is transient and cleared on
focus changes/death. The latest flashed firmware is still the upload below.

Validation: new manual-control regressions and existing Cardputer chunk/storage,
menu, shop-visit, hut, inn, Mossgate and day/night suites passed. Ordinary-host
menu/hut suites passed. New screens have native text-bound checks and were
visually inspected with the device font. Menu/Mossgate test SD paths are now
isolated to prevent one fixture's death loot contaminating another. Clean build
passed: 199,628 bytes RAM (60.9%), 1,833,815 bytes flash (58.3%). Not uploaded.

## Upload (2026-12-17 19:07 local)

Uploaded the current firmware, including the shelter-priority, tiered-log and
beginner-tree changes below. Flash hashes verified; NVS was not erased.
The existing recorder was paused and restored successfully. It reconnected,
but no application boot output was captured immediately afterward; hardware
runtime confirmation remains pending. Power-cycle without G0 if needed.

## Night shelter priority (2026-12-17, not flashed)

The shelter order is now an available/affordable Mossgate inn, the home
campfire (already burning or supplied by carried/banked normal logs), then a
local lamp, with the imp as the last resort. Existing inn access, welcome stay,
prices and travel rules remain; this does not send novices to distant Mossgate.
Torch owners can still continue outdoors. A late-dusk torch purchase no longer
overrides an available fire. Shoppers finish checkout, then leave for a usable
fire or lamp instead of automatically staying indoors until morning.
Shadow timing/despawn behavior is unchanged by this follow-up.

Validation: seven 12-minute controlled real-loop scenarios and a fresh 48-minute
world passed trace assertions with no deaths or out-of-phase shadows. The
stocked/bank-fuel cases never entered the shop; a shopper with one log left,
burned it for 60 seconds, then returned only after fuel ran out. An unaffordable
town shopper left for a lamp, while an eligible hero slept at the inn. Related
day/night, inn, Mossgate, lamp, shop and shadow tests passed; the day/night test
also passed the ordinary host profile. Clean firmware build passed at 199,588
bytes RAM (60.9%) and 1,827,263 bytes flash (58.1%). No upload.

## Nighttime simulation audit (2026-12-17)

This audit predates the shelter-priority follow-up above. A 33-ms timing sweep
across two cycles in three chunks (261,819 checks) found shadow form only during the minimum-light
night phase: cycle minutes 18:00 through 21:00. At dawn the same living enemy
changes back into a rat; health, position and engagement remain, so this is not
a true despawn. The existing shadow test verifies form/light avoidance, not
actual enemy removal.

Six late-dusk resource-controlled real-loop fixtures and three unmodified
48-minute autonomous worlds reproduced imp-shop sheltering. No torch and no
normal firewood routes home heroes to the imp; one log delays that until the
60-second fire expires. Bank firewood avoids the shop, and buying/owning a torch
allows nighttime activity. A routine shopper already inside can also remain
there despite carrying logs. The hut's exit phase waits on illumination, not
the shadow phase: shelter ends around cycle minute 22:08.6 (early dawn), whereas
shadow form ends at 21:00. Natural long shop waits were about 278-319 game seconds.
No out-of-phase visible shadows or deaths were observed in the three worlds.
These are host results, not hardware observations.

## Tiered-log integration completion (2026-12-17, not flashed)

Completed the unfinished oak/maple/yew item update that blocked nighttime
simulation builds. The catalog has 76 items with generated stats and tinted
firewood icons. Existing distinct drops and six equipment recipes are retained.
Shared/private banks are v18/v4, hero disk/header/record v6/v5/v4, death loot v5;
72- and 73-item records migrate explicitly. Character Progress remains v18,
generation 2, with no reset. Tiered-log/crafting/persistence tests passed on both
host profiles; related item, save, storage, night and game-data checks passed.
Clean firmware build: 199,588 bytes RAM (60.9%), 1,827,115 bytes flash (58.1%).
No firmware upload or hardware test.

## Starting woodcutting trees (2026-12-17)

The home map replaces 18 higher-level dense firs with level-1 trees in the
same prop slots and collision footprints, increasing its normal-tree count
from two to 20 while retaining higher tiers. Other chunks are unchanged.
The Cardputer navigation test and clean firmware build passed. In a controlled
home-only simulation, the first full-log bank visit took 100 game seconds
instead of 708; this is not a natural-play benchmark. Existing unrelated map
checks still fail on disabled-border/collision assumptions and district log
variant counts. Firmware was not uploaded or tested on hardware.

## Gathering bank policy (2026-12-17)

Autonomous woodcutters aim to fill their 28-slot inventory instead of banking
after 12 logs, and do not reserve or routinely gather apples.
Foragers retain existing stack sizes and bank a combined batch of 50 carried
mushrooms, herbs and flint, or when the bag fills. Ordinary shopping and
resupply do not interrupt these batches; recovery and emergency needs still
take priority. A bank that cannot accept the gathered batch falls back to
selling surplus. Manual control and save layouts are unchanged.
Normal activity changes and a lack of eligible resources can still end a batch
early. Focused host tests and the clean firmware build passed. One short
simulation did not reach either batch threshold. No upload or hardware test.

## Bramble spear (2026-12-17, not flashed)

Added a two-handed bramble spear in the shared game: 55 gold at shops, power 3,
30-pixel reach versus ordinary melee's 18, and a 1,300-game-ms thrust interval.
It trains existing melee skills; its explicit weapon kind uses melee selector 8.
The shield is stowed as a real inventory piece and restored when switching to
one-handed gear. Bank swaps conserve pieces, and full bags can reject the extra
stowed item. A carried torch forces an owned one-handed weapon or bare hands.
Attack-oriented equipment selection values reach; defence favors sword/shield.
Healthy cave heroes stop at spear range, while low-health retreat is preserved.
Spear attacks check the path for obstacles and do not kite.

Authored indexed spear/icon art follows the existing pixel-art export pipeline.
Four-facing thrust animation lasts 320 real milliseconds, independent of game
speed. Adjacent `tools/render_spear.py` tests the Cardputer host profile and produces
`assets/woodland/previews/spear/bramble_spear.png`.

The catalog now has 73 items; prior IDs are unchanged. Character save v18 and
generation 2 remain; no character reset. Bank v17, private bank v3, hero disk/
header/record v5/v4/v3 and death loot v4 have explicit migration from the previous
72-item records. Old checksums are validated before conversion. SD migration
scratch buffers stay static. No device upload or hardware verification this pass.

Validation: spear runtime/migration checks, legacy save migration, item equipment,
Cardputer chunk/storage, shop visits, roster visitors, day/night, shadow, retreat,
game-data and equipment-rendering tests passed. The day/night fixture now enters
the existing checkout phase instead of assuming an instant purchase. Firmware
build passed: 189,740 bytes static RAM (57.9%) and 1,816,663 bytes flash (57.8%).
These are host/build results, not hardware measurements.

## Passive hero voice (2026-12-02)

The shared game now has a text-only passive voice framework. The focused hero
occasionally expresses thoughts related to gathering, recovery, errands and
travel, and may greet a nearby named Mossgate resident or roster visitor.
Wall-time cooldowns, proximity tracking and independent line selection keep
chatter sparse without changing gameplay RNG. Existing event messages, danger
and open UI panels take priority. State is transient per hero; saves and frozen
inactive heroes are unchanged. Existing message rendering and logging are reused;
no artwork was added. This change has not been uploaded or verified on hardware.

## Survival and shopping follow-up (2026-12-02)

The focused hero now prioritizes a persistent cave-ladder retreat at low health
instead of gathering. Engaged enemies can be targeted in self-defense during
errands or challenge travel; threatened magic users with no runes can switch
weapons even if they have uncrafted runestones. Wizard material visits require
funds for at least five units, reducing repeated single-item trips. Existing
night shelter and frozen inactive heroes are unchanged. A device log showed a
repeated rooster/inn cycle, but these changes have not been flashed or verified
on hardware. Focused cave, inn, spell, and shop checks and the firmware build
passed.

## Scope

This repository is now a Cardputer-only Hollow Road firmware wrapper. The sole `cardputer-hollowroad` environment compiles the adjacent `/home/t490/Idle Atom/IdleAtom` gameplay source. There are no secondary firmware modes in this project.

## Architecture

| File | Responsibility |
| --- | --- |
| `src/game_main.cpp` | M5Cardputer boot, keyboard, SD mount, framebuffer, game loop |
| `src/hollowroad.cpp/.h` | Compile wrapper and public game API |
| `src/storage.cpp/.h` | SD mount and `/hollowroad` directory validation |
| `include/config.h` | Cardputer SPI pins and firmware identity |
| `tools/record_serial.py` | Persistent USB runtime log recorder |
| `platformio.ini` | Sole Cardputer build environment |

The target is Cardputer-Adv / Stamp-S3A / ESP32-S3FN8, 8 MB flash, no PSRAM, 240 x 135 RGB332 display. SD SPI is SCK 40, MISO 39, MOSI 14, CS 12 at 25 MHz.

## Game Persistence

Four heroes share one world clock, discoveries, chunk runtime, enemies, resources, and persistent death loot. Each hero has personal progression, equipment, position, AI state, and private bank storage. Hero records are versioned and committed through alternating NVS slots to stay below the Preferences blob limit. Death loot is stored on SD with alternating checksummed generations. Chunk snapshots are also SD-backed.

Only the focused hero runs gameplay. Inactive heroes remain frozen saves; optional
named NPC visitors are cosmetic equipment snapshots. The December 2 roster visitor
notes below supersede the earlier live-world remote-training behavior. The Cardputer
host profile must keep the same 240 x 135 dimensions, bounded 1,024-cell
navigation queue, 512-byte telemetry buffer, and 1,984-byte Preferences value
limit as hardware.

## Artwork (2026-11-28)

Quarry Iron helm, mail and greaves are integrated into loot, equipment, inventory,
banking and persistence, with directional equipped layers. Cavern imps now use
twelve dedicated directional idle/walk/claw frames instead of merchant artwork.
Source images, exact generation prompts, reproducible exporters and host previews
live in the adjacent game repository. Its Quarry armor, equipment rendering and
cavern imp test suites cover these assets. Assets are currently compiled into
firmware; this pass does not add SD asset loading or on-device generation.

The desktop **Hollow Road Workspace** launcher opens both repositories through
`hollow-road.code-workspace`.

## Runtime Logging

2026-11-30 review: the latest recorder file has a long capture gap between
approximately 04:57 and 16:42, so it is not evidence of continuous all-day
behavior. Recent captured gameplay ran at 4x; the active hero moved and gained
XP. Off-map heroes were largely stationary, consistent with the early return
above. Sampled performance reached 21 saves per roughly five-second window and
209 ms maximum ticks, with free heap around 87.7 KB and no captured panic or
NVS-full error. These are observations, not a diagnosis of every slow tick.

Menu/UI changes (2026-11-30): Enter cycles skill, control, hero, speed and
brightness without closing the menu. Rows show the current values, including
the active hero rather than the next one. Del closes it. The inventory item
footer is removed; outdoor/cave rendering and ambient lighting extend to the
screen bottom, with the hero centered in the larger viewport. Hut trade status
is retained. Build and host verification precede upload; this UI change is not
yet flashed.

Automatic hut shopping (2026-11-30): heroes independently sell at the counter,
visit the relevant shelf, browse for 2.3 seconds, and return for checkout. One
selected item per visit; money/items change only at checkout after revalidation.
Manual control or leaving cancels the selection. Transient per-hero visit state
does not change save layouts. The adjacent game's shop-visit runtime test
covers the sequence and cancellation.

Goblin hut (2026-11-29): non-Mossgate shop interiors now use a fixed full-width
landscape stage with distinct salvage and potion/stove corners, a central
counter and rug, and a bottom status bar. Existing shop movement/trading/save
coordinates are projected into the new layout; cellar access remains intact.
The adjacent game's `tools/render_hut.py` produces tests and previews. This
overhaul was flashed with verified hashes on 2026-11-30. The device remained
in ROM download mode after reset; runtime verification awaits a power-cycle.

Bow presentation (2026-11-29): the adjacent game source now renders a bowstring
draw, short arrow flight, and brief embedded-arrow impact instead of the yellow
ranged beam. The effects are transient per hero and do not change save formats
or combat resolution timing. `tools/render_bow.py` in the game repository tests
both host profiles and generates directional previews. This change requires a
new firmware upload; it was included in the verified 2026-11-30 upload, but
its visuals have not yet been verified on hardware.

`tools/record_serial.py` is run by the enabled `cardputer-recorder.service` and appends to `logs/latest.log`. Serial output is non-blocking. `B` is boot, `R` is restored hero detail, `P` is performance, `S` is a slow frame, `H` is a hero snapshot, `E` is an event, `M` is a game message, and `T` is remote-hero progress.

## Build And Validation

```sh
pio run -e cardputer-hollowroad
pio run -e cardputer-hollowroad -t clean
pio run -e cardputer-hollowroad -t upload
```

The gameplay project uses its native C++ host tests in `~/Idle Atom/IdleAtom/tests`, including the Cardputer runtime and asset suites. Clean before building after external source changes if PlatformIO reuses stale objects. On this S3, power-cycle after upload if it remains in the ROM bootloader.

Preserve ignored backups and do not expose private log or save contents in reports.

The 2026-11-28 hardware boot loop decoded to `loadDeathLootSites`: two local
SD record buffers exhausted the 8 KB loopTask stack inside VFS open. These
scratch buffers now use static storage; on-disk formats remain unchanged.
Pause `cardputer-recorder.service` before flashing or using esptool, then restart
it afterward to prevent competing serial readers.

## Flash and save-storage recovery (2026-11-29)

USB enumeration failed with descriptor error -71 on two laptop ports; replacing
the cable restored `/dev/ttyACM0` and a verified firmware upload.
The subsequent "Game could not start" error was traced to
`nvs_set_blob ... h0b NOT_ENOUGH_SPACE` during hero roster initialization.
The former `huge_app.csv` reserved only 20 KB for NVS.

`partitions.csv` now reserves 128 KB for NVS at `0x400000` on the 8 MB chip.
Application, OTA metadata, SPIFFS and coredump offsets stay unchanged. The old
NVS region (`0x9000`, length `0x5000`) is left untouched for recovery.
Existing devices must migrate saves BEFORE installing the new partition table:
stop the recorder, back up all 8 MB of flash, validate the device's actual
partition table, copy its old NVS bytes to the start of a 128 KB image padded
with `0xff`, write and verify that image at `0x400000`, then install the new
partition table. Never repeat migration from the old region after gameplay has
resumed on the new layout; it would restore stale saves. Normal future uploads
use the new table and preserve the migrated NVS. Private recovery images live
under ignored `backups/flash-recovery/`.

The connected device was migrated successfully on 2026-11-29: full 8 MB backup,
byte-preserving NVS copy with erased-page padding, hash-verified writes of the
new NVS and partition table, and successful hardware boot with runtime telemetry
and no startup/save-space errors during the 20-second observation. The firmware
build also passed. The recorder was restarted afterward.

The 2026-11-30 upload includes automatic shelf visits, the hut redesign and bow
visuals. Build, shop-visit, hut and Cardputer runtime checks passed. All flash
writes verified; serial reported `waiting for download` after reset. Recorder
was restarted. Power-cycle without G0 to launch the application.

## Live world and remote training (2026-11-30, built locally, not flashed)

Menus, inventory and skills no longer pause active gameplay or same-map background
heroes. Manual movement input remains captured by overlays. A bank customer stays
at the counter while world time/vitals continue. Background runtime swaps preserve
active overlay state and selection. There is no menu safety pause.

`src/remote_training.h` in the adjacent game keeps 16 bytes of transient accounting
per hero. Distant living heroes repeat ten-minute game-time training batches in
their selected skill. Initial tuning is 60 XP/game minute, or 90 for woodcutting
with axe tier >=2; woodcutting requires an axe. This is practice XP only: no loot,
resource depletion, combat damage, HP XP or consumable usage. Rates are provisional,
not hardware-measured balance. Checkpoints and becoming visible/controlled settle
partial batches; integer fractional credit avoids checkpoint-dependent rounding.
No powered-off catch-up. Save layouts and four-hero roster remain unchanged.

Routine saves coalesce to once per 60 real seconds, independent of game speed;
`saveSoon` no longer bypasses that cadence. Explicit lifecycle/switch saves remain,
as do chunk eviction snapshots. Each checkpoint writes a coherent hero roster.
Power loss can lose progress since the last checkpoint. Automatic hero rotation
and expanding the roster are not implemented in this first pass. Expansion needs
save migration, roster UI changes, and decoupling navigation cache size from hero
count before claiming a hardware capacity.

Validation: new live-world runtime suite covers batched/fractional XP, visibility
handoff, dead/tool-less heroes, checkpoint settlement and throttle, live overlays,
and preserving overlays during background swaps. Existing menu, Cardputer chunk
runtime and save migration checks also pass; firmware build passes. No upload.

Upload update (2026-11-30 17:15 local): live-world, remote-training, checkpoint and menu/footer changes uploaded successfully via PlatformIO on /dev/ttyACM0. All flash hashes verified; existing NVS region was not erased. Recorder restarted and connected, but no application boot/performance output appeared during the following 15 seconds. Hardware runtime confirmation remains pending; power-cycle without G0 if the display remains blank.

Bow/runestone follow-up (2026-11-30, not flashed): bow presentation now uses real milliseconds, with 260 ms draw, 300 ms flight and 650 ms impact. Larger 12-pixel flight arrows and 9-pixel embedded shafts improve readability. Accelerated attacks keep combat/ammo timing unchanged, but let an existing visual finish instead of restarting it; presentation may represent several rapid attacks. Rune mining no longer draws a hero-to-node beam: a local 200-game-ms sparkle is accepted only when its deadline is within 200 ms, rejecting stale future deadlines restored from earlier game clocks. Bow host tests cover accelerated attack visual retention, render invalidation with separate wall/game clocks, and stale/wrapped rune-effect deadlines. Both host profiles and firmware build pass; previews regenerated with updated phase labels.

Workspace flashing convenience (2026-11-30): workspace and folder settings disable
PlatformIO project switching when changing editor tabs. Toolbar buttons now run
explicit `Cardputer: Build` and `Cardputer: Flash` tasks from this wrapper's
`.vscode/tasks.json`. The flash task invokes `tools/flash_cardputer.sh`, pins the
project directory and `cardputer-hollowroad` environment, pauses the recorder if
active and restores it on success or failure. An inactive recorder stays inactive.
The script works from other working directories. Shell syntax, workspace JSON and
mocked success/failure/recorder-state checks pass without touching hardware. Reload
the VS Code workspace to refresh toolbar settings if necessary.


## Item equipment and fresh runs (2026-12-01, not flashed)

Inn handoff (2026-12-01, not flashed): inn stays no longer skip the shared clock.
After the meal, a hero rests until daylight while control moves to another living,
awake hero when available, preferring nearby combat and then outdoor activity.
Sleeping heroes do not receive remote-training XP. Inn sleep is transient across
restart; no save layout changes. The adjacent game's `tests/test_inn_runtime.cpp`
covers the clock, handoff and wake-up.

Shadow behavior (2026-12-01, not flashed): the ordinary shadow encounter appears
only in the full night phase, returning to its normal enemy form at dawn. Shadows
avoid lit torches, campfires, cabin/bank lanterns and town lamps and cannot attack
into their light. Rune keepers and other humanoids are unaffected. The adjacent
game's `tests/test_shadow_runtime.cpp` covers the phase and light rules.

The user authorized resetting saves after major changes and confirmed that hero
death is intentional. Equipment now uses named item properties instead of treating
selector values as quality tiers. The adjacent game's equipment_catalog.h defines
power, attack delay, armor and accuracy. Heroes choose gear for their activity;
swaps conserve physical pieces, only worn gear enables traits, and automatic sales
keep unique alternatives while selling duplicates. Shop purchases and private-bank
retrieval use the same item scoring. Existing numeric Progress fields are opaque
identity selectors retained internally, not stat multipliers.

New ranger hood (2 armor / 12 ranged accuracy), runestitched hood (1 armor /
14 magic accuracy), and iron kettle helm (4 armor) have directional equipped art,
icons, prices and cavern-imp drops. Quarry helm remains the defensive 5-armor
choice. Reinforced/yew/war bow art now matches its named item.

Character generation 2 starts fresh heroes and private banks on first boot from
the previous generation; account unlocks remain. Current character save v18 and
bank v16 carry 72 item counts. Hero disk/header/record versions are 4/3/2,
private-bank records 2 and death loot 3. Incompatible prior death-loot records are
rejected. No hardware erase or upload was performed. Four heroes and the existing
live-world/training/checkpoint model remain in place.

Validation: item ownership/role selection/reset/save/death tests pass in both host
profiles; equipment rendering and Quarry art comparisons pass. Menu, shop, chunk,
live-world, Quarry runtime and save-migration checks pass. PlatformIO build passes
with 180,500 bytes static RAM (55.1%) and 1,810,915 bytes flash (57.6%). These are
build/host results, not device timing measurements.


## Starting area landscape (2026-12-02, not flashed)

User clarified the map overhaul means spawn/home plus the first ring, not the
whole surface. The nine maps now use distinct offline-composed groves, clearings
and landmark groups: moss hollow, logging lots, birch/rune meadow, deadwood belt,
pond basin, hunting bowl, grassland and stone gardens around an open home yard.
First-ring terrain uses broad authored ground shapes instead of inherited field
scatter. Source profiles, generators, exported collision/Tiled data and the
compiled map header are updated. No new runtime map generation or asset loading.

Tree density is deliberately lower in clearings. Existing prop slots remain
stable with disabled tombstones; map exits and encounter/facility rules remain.
A reservation keeps the Oldwood cabin-to-bank approach open. Outer rings and
caves were not rebuilt. Geometry still lives in flash; the existing SD cache is
bounded to eight recent chunks, with its index in RAM, not unlimited permanent
storage for every visited chunk. This pass does not change that cache or save
formats. Preview: adjacent game assets/woodland/previews/starting_ring.png.

Validation: first-ring portal/seam/bank/encounter navigation, district variety
and stable-slot checks, and all 13 world-builder checks pass. Firmware build
passes at 180,508 bytes static RAM (55.1%) and 1,803,999 bytes flash (57.3%).
Final map previews are regenerated. No upload or device timing test performed.


## Focused hero and cosmetic roster visitors (2026-12-02, not flashed)

User wants a permadeath roster with only the focused hero progressing. Removed
both same-map background simulation and off-map batch XP. Inactive saves and
private banks remain untouched, including inn sleepers until selected. Menus
still run the focused hero/world; existing inn handoff can select an awake hero.

One occasional NPC snapshot shows another living saved hero's name and equipped
items near a suitable tree/forage point or bank-side stop. No HP, AI, inventory,
combat participation, collision, bank access or save mutation. Visits use wall
time: 15-second initial delay, 45-second appearance, 120-second gap, every third
opportunity empty. No visitors indoors; focus/map changes clear the snapshot.
Novices are excluded from tier-2+ regions. Selecting a hero restores the real
save and private bank rather than its cosmetic NPC coordinates.

Four saved slots and all save formats remain. Existing active death behavior
still spills carried/worn loot, wipes the private bank and starts a new level-one
character in that slot. No dead-hero archive or roster expansion in this first
pass. Nav-cache capacity is fixed at four independently of roster size. Removed
remote_training.h; new module is roster_visitors.h. User reports boot mode, but
has not explicitly requested upload of this change; no device writes performed.

Validation: visitor/frozen-save/live-menu tests, inn handoff/wake checks and the
Cardputer chunk/private-bank/death-loot runtime suite pass. Name output and copied
equipment are checked by the host renderer. PlatformIO firmware build passes:
180,460 bytes static RAM (55.1%), 1,803,443 bytes flash (57.3%). No upload.

Upload update (2026-12-02): Current focused-hero visitors, starting-ring maps,
item equipment and preceding local changes uploaded using tools/flash_cardputer.sh
to /dev/ttyACM0. All image hashes verified and the recorder restarted. No game
boot output was observed immediately after reconnect; hardware startup remains
unconfirmed. The upload did not erase the NVS partition, but the previously
documented generation-2 fresh-run boundary applies on first boot.

Simulator batch testing (2026-12-02): the adjacent game's
`tools/simulator/run_batch.py` runs independent seeded Cardputer host simulations,
stopping at the first hero death or a configurable display-frame limit. Each run
has isolated NVS, SD and JSONL telemetry; `summary.json` records completion. Inn
handoffs can change the focused hero, so a run is a world rather than necessarily
one uninterrupted hero. See `tools/SIMULATOR.md` in the game repository.
The host-only telemetry buffer is larger to retain accelerated snapshot bursts;
the Cardputer telemetry buffer remains 512 bytes.


## Recovery self-defense (2026-12-02, not flashed)

Live logs show Sable repeatedly attacked by a wood rat, eventually moving away
and returning to the shop. Detailed decision telemetry was disabled, so recovery
state at the exact encounter is not confirmed. Source and host reproduction show
that resting completely blocked targeting even against an engaged attacker.
Recovering heroes can now hit already-engaged enemies in range while continuing
toward safety, without initiating fights. Shops/bank interiors remain safe.
See adjacent game tests/test_retreat_defense.cpp. No device upload this pass.

## Hollowrest firewood and log review (2026-12-25, not flashed)

Adjacent game now has six reachable cemetery dead trees and a daytime keeper
job: eight normal logs for 100 gold (40 for wood, 60 for clearing), one shared
delivery per world day. Persistent
Preferences key `keeperpaid`; daily wrap resets demand. Eligible woodcutting
heroes occasionally travel there; dusk ends work and prompts escape. Shack
remains inaccessible. No save migration. See game README and keeper test.

SD artwork failures now show a specific footer reason and rate-limited SD_ART
serial diagnostics, preserving strict pack/checksum validation and retry.
Existing device failure is unconfirmed without card access or new diagnostics.
Saved logs reviewed read-only in logs/review-2026-12-25: recorder disconnected
11:40–20:10, gameplay slice ends 20:18:28; no crash strings, heap 46824–47268,
minimum 41908 and largest block 31732 stable, max tick 301 ms at 20x. No evidence
about stability during the missing hours. No flash or serial recorder started.

## Continued log review (2026-12-25, read-only)

Snapshot in logs/review-2026-12-25-continued covers 20:10:55–20:41:44 local.
Heap 46676–47268, minimum 41908 and biggest block 31732 remain stable; no crash
strings. 25 paid inn stays in human messages (400 gold), active hero progresses
without a recorded death. Median sampled FPS 10.2 at 20x; slowest tick 377 ms.
Correction to earlier performance inference: 1843/2802 slow records have no
nav rebuild/init, so navigation does not explain most stalls. Need finer update
timers to identify cost; not implemented here. 18 truncated performance records,
repeated USB session notices, and disabled detailed telemetry limit conclusions.
SD artwork cause remains unknown; diagnostic firmware has not been uploaded.

## Fresh text-mode 20x upload (2026-12-25 20:45 local)

User explicitly requested flash, fresh heroes, text mode and 20x. Uploaded
2,398,784-byte firmware via tools/flash_cardputer.sh; flash hashes verified.
Wrapper flags: HOLLOWROAD_FRESH_START_ID=2026122501UL,
HOLLOWROAD_BOOT_SPEED=20, HOLLOWROAD_BOOT_TEXT=1. The reset token is persisted
once; subsequent boots preserve the new roster. Account unlock policy retained.
Host reset/boot/reboot test passes. Generic build defaults remain 1x/graphics.
A watchdog reset exited the ROM loader. Live boot at 20:45:51 confirms four
fresh level-1 heroes (Richter, Zeus, Achilles, Odysseus), empty banks/death loot,
active Richter. Recorder resumed; logs/cardputer-20261225-204550.log.
Live P records at 20:45:56 and 20:46:01 confirm spd=20 and view=text.
Initial tick rate 3.4–6.1 FPS: updates, not dashboard drawing, dominate; this
fresh-run workload is not directly comparable to the earlier high-level hero.
No SD_ART line in the initial text-mode slice; streamed graphics were not
exercised, so artwork health is still unverified.

## Fresh-run findings (2026-12-25 21:35 local, read-only)

logs/review-2026-12-25-fresh records a live cave AI stall: active Wren II at
(680,136), HP11/gold7/XP832 unchanged from 20:58:01–21:35:36, repeatedly changing
training preference. Exact path/target cause unconfirmed; no fix/upload this pass.
SD_ART missing/unreadable repeats: failure opening /hollowroad/equipment.pak,
not a reported signature mismatch. Actual card still needs inspection.
Four hero deaths occurred earlier; three clustered near starting-area (566,68).
No crash/reboot logged; current 30 FPS coincides with stall, not normal workload.

## Cave stall repair (2026-12-25, built locally; not flashed)

Latest log still shows Wren II stalled through 21:59. Reproduced cave loot pickup
failure: loop ran collectItems only on surface, despite cave AI targeting drops.
Added cave pickup/expiry, exact within-tile goal navigation, and filtering for
expired/unwalkable/uncarryable cave loot. Real 20x regression fails before fix and
passes after. Fresh-start ID remains 2026122501UL; no new reset requested.
SD diagnostic now separates failed exists check from existing-but-unopenable
pack. Actual SD is not mounted on host, so replacement not performed. Three
clustered early deaths are grizzly attacks; initiation cause remains uncertain.

## Boss caution follow-up (2026-12-25, not flashed)

Autonomous heroes no longer select unengaged bosses for training/basic attacks/
Fireblast until active combat skill and Defence meet boss level. A nearby engaged
overpowering boss triggers early shelter/cave-exit retreat, with self-defence.
Manual play still allows initiation; ordinary wildlife and boss stats unchanged.
Regression covers spell pull prevention, full-health retreat and overrides.
Includes prior cave loot fix; fresh-start token unchanged. SD pack replacement
still requires actual card access; no hardware upload in this follow-up.

## SD deployment follow-up (2026-12-25, not flashed)

Confirmed firmware upload workflow never installs equipment.pak onto SD. Local
pack validates against generated header: 438676 bytes, 515 sprite payloads,
signature 1786943164. New game tools/install_sd_art.py checks or safely replaces
only artwork on an explicitly mounted card; corrupt/mismatched source and
symlink rejection plus save-preservation tests pass. Flash wrapper now performs
local preflight and reminds about separate SD installation. Firmware checks the
artwork header on startup even in text mode. Actual SD is not host-mounted;
physical inspection/replacement remains pending card-reader access. No upload.
