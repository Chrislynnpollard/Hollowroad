# Repository layout note

This directory is a snapshot of the Idle Atom development tree bundled with
the Hollow Road firmware wrapper. Build and SD installation instructions are
in the [root README](../README.md); older paths and release notes below are
historical. Local logs, virtual environments, SD saves, and Git history are not
included.

## SD artwork deployment checks — 2026-12-25 (not flashed)

Local equipment.pak validated: 438676 bytes, 515 streamed sprites, signature
1786943164, including every palette index and FNV payload checksum. New
`tools/install_sd_art.py check|install --card-root MOUNT` validates the generated
header/pack pair and installs only artwork through a checked/flushed temporary
file and replacement. CLI installation requires a mounted directory; tests use
isolated temporary card roots. Rejects linked destinations; leaves saves intact.
Wrapper tools/flash_cardputer.sh now validates the local pack before uploading
and explicitly reminds that upload does not copy SD files. Firmware startup
opens/checks the header even in text mode and logs success or specific failure.
An open failure is not proof of an absent file; actual device card is not exposed
as host storage. No device copy or upload performed in this pass. See sdcard/README.md.

## Autonomous boss caution — 2026-12-25 (not flashed)

Following three early deaths to the starting grizzly, autonomous training-target,
basic-attack and Fireblast selection now avoid unengaged bosses unless the active
combat skill and Defence both meet the boss level. A nearby engaged boss beyond
that readiness triggers existing shelter/cave-exit retreat even at full health.
Self-defence remains possible while moving away; manual play can initiate boss
fights. Boss stats/aggro and ordinary enemy eligibility are unchanged. This is a
conservative AI policy, not proof every logged death was an intentional pull.
Regression tests/test_boss_caution.cpp covers readiness, spell pulls, retreat,
self-defence, manual override and prepared heroes. Cave-loot fixes remain included.
No fresh-start token change; these changes have not been uploaded.

## Cave loot stall fix — 2026-12-25 (not flashed)

Live fresh-run logs show Wren II stationary at (680,136) from 20:58 through at
least 21:59, with unchanged XP/gold/HP and rotating preferences. Confirmed shared
loop bug: cave AI selects dropped loot but only the surface branch ran
collectItems. Cave ticks now run pickup/expiry after cave updates, including
combat/gather early returns, while guarding against transitions out of the cave.
Navigation finishes at the exact goal within its tile, not the tile center
(which can be outside the nine-pixel loot radius). Cave target selection ignores
expired, unwalkable or uncarryable drops; gold remains collectible with a full bag.
No teleport/reset/save migration. Current firmware fresh-start token unchanged.
Regression tests/test_cave_loot_runtime.cpp fails on old code at first pickup and
passes real 20x collection, off-center pickup, expiry, invalid target and exit.

Existing device SD_ART missing/unreadable means equipment.pak could not open.
Loader now distinguishes a failed existence check (`pack not found`) from an
existing path that cannot open (`open error`); host tests simulate both and
recovery. Existence failure can also reflect media trouble. No SD card is exposed
as a mounted filesystem here; pack replacement remains unperformed. Matching
file is sdcard/hollowroad/equipment.pak; retain the card's other saves/cache files.
Three clustered early deaths are confirmed grizzly attacks, but path/intent
telemetry is insufficient to prove the initiation cause; no balance adjustment.

## Requested accelerated fresh boot — 2026-12-25

Wrapper build now sets HOLLOWROAD_FRESH_START_ID=2026122501UL (one-time roster,
bank and death-loot reset; existing account unlock policy retained),
HOLLOWROAD_BOOT_SPEED=20 and HOLLOWROAD_BOOT_TEXT=1. Generic/host defaults remain
1x and graphics unless these flags are supplied. Fresh-start host test covers
20x/text defaults and reset-once/reboot-preserves-progress behavior.
Hardware upload/boot status is recorded in the wrapper PROJECT_CONTEXT.md.

## Keeper firewood and SD diagnostics — 2026-12-25 (not flashed)

Hollowrest has six ordinary dead trees inside the burial field, off the main
escape loops. The visible keeper accepts eight normal logs for 100 gold (40 wood value + 60 clearing labor) during
DAY only, once per world day across the roster. Demand persists in Preferences
`keeperpaid` and resets when the shared world clock wraps; no save migration.
Delivery uses existing inventory/gold and checkpoints the roster. Shack access
is still permanently blocked. Dusk cancels autonomous chopping inside the gate.
Woodcutting heroes with an axe, woodcutting 10 and defence 16 occasionally choose
the keeper as a challenge destination when at least six game minutes of daylight
remain. The explicit journey routes north to (0,-4), delivers, then returns home;
nightfall or exhausted demand cancels the journey. Manual delivery also works.
`tests/test_keeper_firewood.cpp` exercises payment, persisted quota, day checks,
tree reachability and actual movement/chopping/delivery.

`src/equipment_storage.h` retains strict pack identity and per-sprite checks,
now with specific `SD_ART` fault/recovery serial lines and a reason in the footer.
Repeated identical faults log at most once per minute; retry remains three
seconds. Missing/unreadable, wrong size, bad header, wrong pack signature, read
failure and corrupt sprite are distinguished. The SD pack must match firmware;
no card access or upload was performed. Current saved logs cannot identify the
existing footer's cause because the earlier loader emitted no diagnosis.

# IdleAtom AI Handoff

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

User clarification: ship one SD-required game, not an optional-card or SD-free
edition. Do not add cardless-play support. The Cardputer wrapper already rejects
startup before game setup if SD mounting or the game directory fails. Existing
resident/SD host test configurations are verification tools, not separate game
versions; existing resident sprites/read-error fallbacks do not make the game
playable without SD. Choose resident versus streamed assets for runtime memory
and size constraints, not to support a cardless edition.

## Hollowrest haunted graveyard (2026-12-25, not flashed)

Added a dedicated authored map at (0,-4), directly north of Bracken Verge.
The original 48 surrounding districts are unchanged. A 640x368 burial field
occupies the southern part of the map: 106 props, 32px loop paths, one 64px north
gate, and an exterior road bypass connecting all four chunk exits. Facilities
remain outside the enclosure. No new equipment, save layout or migration.

Day/dusk/dawn have no surface enemies here. Graveyard encounters are exclusively
ground-rising skeletal undead. Shadows are explicitly excluded from this map's
night transformation rule. The keeper patrols outside the gate,
approaches it during dusk, warns visitors, closes it exactly at NIGHT and opens
it at DAWN. The gate participates in both continuous collision and nav-grid
construction; closure keeps a doorway visitor on their existing side. Graveyard
nav flags bypass the static chunk cache. Cached enemies reconcile with daylight
before movement/combat. Autonomous heroes leave at dusk; if trapped at night,
they choose reachable interior refuges or wait for dawn rather than targeting an
unreachable bank/shop. Manual heroes retain control. Existing night duration is
three game minutes; existing torch and darkness rules apply.

Enemy ID 11, Grave Revenant, levels 16–23: eight possible burial sites, maximum
three alive/rising. Initial opportunities stagger by 4s starting at 8s; dormant
graves retry every 20–45s with a 35% disturbance chance. Each successful roll
shakes a mound for 3s and reveals the upper body during the latter half before
activation. Revenants move at 12px/s (hero 18px/s), activate within 48px of their
grave and leash at 80px plus the existing 32px disengagement margin. Standard
ordinary loot, optional ragged scarf (30%); no rat material fallthrough or new
rare equipment pool. Dawn clears combat and rising effects without kill rewards.

`src/graveyard_runtime.h` owns lifecycle/keeper/escape behavior. The generated
map's fences, entrance and runtime gate coordinates are a shared geometry
contract; update collision tests when changing them. `selectSurfaceWorldMap`
sets the current gate phase before runtime position recovery/nav construction.

Art was made with built-in imagegen: retained atlas and exact prompt are in
`assets/woodland/source/graveyard/`. Run `tools/prepare_graveyard.py` to quantize
it, `tools/build_graveyard_map.py` to rebuild geometry, then
`tools/generate_woodland_header.py`. The companion includes the map and rebuild
step; source-backed edits live in `maps/graveyard_district.json` under the art
pack. Fences/gates/keeper/tombstones and one south-facing revenant fallback are
resident so a missing SD never hides obstacles or enemies. Seven animation
frames stream through the existing cache. Updated `sdcard/hollowroad/equipment.pak`
is 438676 bytes (+7168); deploy it with the corresponding firmware later.

Review: `assets/woodland/previews/hollowrest_graveyard.png` and `previews/graveyard/`
under the woodland pack (artwork and actual renderer day/night/rising frames).
`tests/test_graveyard.py` builds resident and SD configurations and checks map
rebuild stability, day/night lifecycle, gate collision and nav connectivity,
doorway safety, exterior bypass, enemy spawn limits, AI goals, chunk reload and
missing-SD fallback. No device upload or serial session.

Validation passed: resident/SD graveyard suite; enemy distribution and isolated
ring rebuild; day/night, shadow, frontier, SD artwork and Cardputer chunk-cache
regressions; 13 world-builder and nine frontier asset tests. Full world atlas
includes the new northern district. Firmware `pio run -e cardputer-hollowroad`
passes at 2391627/3145728 flash (76.0%) and 219140/327680 static RAM (66.9%).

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

User requested a lightweight text dashboard before any mouse-jiggler/HID work,
plus 20x. V toggles transient textOnlyMode (also advertised in Field Controls).
The normal-play render path bypasses world graphics and redraws every 250 real
milliseconds, or immediately after input invalidation, showing hero, HP/gold/bag,
preferred skill/XP, area/phase, goal/reason, interaction hint and recent events.
Existing inventory, bank, interactions, roster viewer, controls and retirement
keep their normal UI. Renderer transitions invalidate cached frames.

Speed cycles 1x/10x/20x/1x and still resets to 1x on restart; graphics is the boot
default. No simulation rules, save layouts, fresh-start ID or USB/HID settings
changed. Only the focused hero progresses; real-minute checkpoint throttling and
30-real-minute skill holds remain. Performance logs add view=text/graphics;
their fps field is the tick rate, not the dashboard refresh rate.

Menu tests pass for 20x clocks/hold boundaries, dashboard layout, refresh timing
and wall-clock wrap, UI round trips and unchanged progress across view changes.
Live-world tests pass with actual 20x rooster kills and Woodcutting XP/log output
in text mode, frozen saves and checkpoint throttling. Manual controls and
Cardputer storage/migration also pass. A host-only moving-scene benchmark gave
125 dashboard submissions versus 1,000 graphics submissions over 1,000 render
calls; host fonts/SPI are not modeled, so hardware speedup is unverified.
Clean firmware build: 209,676 bytes RAM, 1,872,715 bytes application flash.
Uploaded the 1,873,120-byte binary at 08:57 with hashes verified, preserving NVS.
Watchdog reset exited the bootloader; hardware boot at 08:58:08 restored all four
heroes and Richter's earned levels. Zeus remains the previously focused hero.
Recorder active; new view=graphics telemetry confirms 1x/about 30 ticks per
second. Actual text/20x hardware performance comparison remains pending.

## Richter fresh start and upload (2026-12-18 08:12 local)

User confirmed retaining four heroes, focusing Richter, and clearing old
characters, banks and dropped loot. The Cardputer wrapper now enables one-time
`HOLLOWROAD_FRESH_START_ID=2026121808UL`: startup removes character preferences
and both SD death-loot files, creates four level-one heroes, names slot 0 Richter,
saves the roster/empty banks and commits `freshstart`. Account unlocks and
unrelated settings survive. The same token never resets later progress;
removal/save failures abort startup before committing the token. Character
cleanup now removes both atomic record slots as well as legacy saves.

The new seed/reset/resume regression passes, verifying old-data removal,
account/settings preservation and persistence after reboot. Existing Cardputer
storage/migration and live-world combat/gathering suites pass. Clean build:
209,668 bytes RAM, 1,871,423 bytes application flash. Uploaded the 1,871,824-byte
binary with hashes verified; no whole-NVS erase. Current timer fixes, loot armor
and roadside inns are included, superseding their earlier unflashed status.
Watchdog reset exited the bootloader; hardware logs at 08:12:17 confirm Richter
and three other level-one heroes, empty banks/loot, then normal rat combat and
loot collection. Recorder active, initially 1x/about 30 FPS.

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

## Saved action timers after restart (2026-12-18, not flashed)

Hero records contained absolute action deadlines from the previous game clock.
After restarting, a long-lived save could block counterattacks for hours; live
Elin traces show rooster damage followed by repeated paid inn recovery with no
player attacks. Roster loading now resets session-relative timers for all heroes,
including attacks/chopping, activity and bank reviews, recovery, navigation
tracking and spell state. Old casts, ground fire and potion effects expire on
restart. Challenge scheduling uses the existing loaded-chunk journey policy.
Same-boot hero activation retains normal cooldowns; frozen inactive saves are
still not simulated. Progress/gear/inventory/lives and serialized layouts remain
unchanged.

`tests/test_live_world_runtime.cpp` reproduces an eight-hour-old saved attack
deadline after a one-second restart. It checks all four restored heroes against
the full-health Mossgate rooster in the real loop at 1x/10x, without inn visits,
and preserves same-boot attack cooldowns and progression across loading. Each
restored hero then selects Woodcutting at an eligible tree and must gain XP and
produce dropped/carried logs within 15 game seconds; this exercises the saved
chopping deadline behind the reported tree stall.

Validation passes on Cardputer and ordinary host profiles, alongside storage,
legacy-save migration, inn, menu and spell suites. Clean firmware build passes
(199,636 bytes RAM, 1,834,367 bytes flash). Not uploaded or hardware-verified;
the device remains on the 06:29 skill-choice/shadow-label build. The low frame
rate observed beside the tree has not been separately diagnosed.

## Player skill hold and shadow messages (2026-12-17, not flashed)

Explicit skill choices (menu cycle, skill list, or weapon equipment selection)
hold off autonomous skill reviews for 30 wall-clock minutes at either speed.
The 200-banked-log cutoff no longer overrides a live player choice, so Woodcutting
does not disappear from the cycle immediately after closing the menu. Field
Controls displays its full name. A live-log trace identified another skipped-cycle
cause: empty-rune combat reset Magic to Attack before the next cycle press.
During an active player hold, emergency weapon fallback now retains the Magic
preference and resumes it after combat or when runes return. Fallback combat XP
uses the actual style. Autonomous empty-rune behavior remains unchanged.
The existing runtime suggestion deadline uses wall time, gated by a transient
per-hero activation flag: switching heroes does not pause expiry, and restart or
death clears it. Save structs and versions are unchanged; old saved deadlines
cannot activate a new hold.

Generic humanoid combat text no longer implies a shadow: hits, misses and deaths
use isShadow(), otherwise the enemy's configured name. This fixes daytime Hedge
Scavengers being called shadows without changing actual night-form timing.
Cardputer M logs include sky phase and cycle clock to distinguish future real
shadow encounters. Dawn still changes the night encounter back into a rat.

Validation: menu regressions pass on both profiles; Cardputer shadow, manual UI,
equipment, day/night, frozen-save/checkpoint, spell and inn suites pass. Menu
tests cover fallback XP/restoration, every cycle entry, 30-minute real-time holds
at 1x/10x, timer wrap, switching and death. The additional challenge suite fails
its armor-rating assertion at test_challenge_runtime.cpp:241 even with isolated
SD; unrelated armor code/tests were left unchanged. Clean firmware build passes
(199,636 bytes RAM, 1,834,127 bytes flash). Not uploaded.

## Timber follow-up verification (2026-12-18, not flashed)

Expanded `tests/test_timber_runtime.cpp` covers incomplete recipes, duplicate
prevention, full-bag withdrawal refusal, bank ingredient retrieval, surplus-sale
reserves, mixed timber banking, and ordinary-log-only campfire/fuel errands.
All pass alongside its six recipes and migration/persistence checks. Updated
the gathering regression to expect oak logs from oak trees; it passes, including
animation and RNG checks. Corrected the woodcutting document's axe price to 10g.
Firmware build passes at 199,636 bytes static RAM and 1,834,127 bytes flash.
No upload or hardware verification in this follow-up.

## Tiered-log integration completion (2026-12-17, not flashed)

Completed the unfinished oak/maple/yew item integration so the runtime compiles:
76 catalog entries, generated item stats and palette-locked timber icons.
`tools/prepare_timber_assets.py` tints the existing firewood icon; regenerate
`tools/game_data.py` and `tools/generate_woodland_header.py` afterward.
The existing distinct log drops, six wood-equipment recipes and ingredient
reserves are retained. Normal logs remain campfire fuel.

Character Progress stays v18 and generation 2. Shared bank v18, private bank v4,
hero disk/header/record v6/v5/v4 and death loot v5 accommodate the larger item
arrays. Explicit readers preserve both previous 72- and 73-item records; original
item IDs are unchanged. Version tags distinguish old hero layouts even where
structure padding gives them equal byte sizes.

Tiered-log/crafting/migration tests passed on both host profiles, along with
legacy saves, item equipment, Cardputer storage, game-data, spear, shadow and
day/night checks. Clean firmware build passed: 199,588 bytes static RAM (60.9%)
and 1,827,115 bytes application flash (58.1%). No device upload or hardware test.

## Gathering bank policy (2026-12-17)

Autonomous woodcutters use their available inventory slots instead of stopping
at 12 logs, and bank rather than restock their usual apple reserve. Foragers
keep existing stack sizes and bank after 50 carried mushrooms, herbs and flint
combined, or a full bag. Routine shopping and resupply wait until the batch
is complete; recovery and emergency needs remain prioritized. If a full bank
cannot accept the foraging batch, surplus sales provide a fallback. Feather
surplus counting respects the existing 16-feather reserve. No save layout or
manual controls changed.
Activity changes and unavailable resources can still interrupt a batch.
Focused host tests and the clean firmware build passed; a short autonomous
simulation did not reach either batch threshold. No upload or hardware test.

## Bramble spear (2026-12-17, not flashed)

The 73rd item is a two-handed bramble spear (shop buy 55 / sell 14), with
power 3, 30-pixel reach and a 1,300-game-ms attack delay. It uses melee skills
and the existing melee selector (code 8), with an explicit spear weapon kind.
Attack training values its reach; defensive training favors a sword/shield.
Equipping it physically stows the shield, and switching to a one-handed weapon
restores the best carried shield. A full bag can refuse the extra stowed piece.
Bank swaps move displaced gear directly into storage. Torches take priority:
heroes use an owned one-handed melee weapon, or bare hands if none is available,
and can choose the spear again when the torch is stowed. Spear attacks require
an unobstructed path and do not kite; healthy cave heroes hold attack range while
low-health retreat still takes priority.

`tools/prepare_bramble_spear.py` contains authored pixel patterns for the icon
and held shaft. Regenerate that export, then `tools/generate_woodland_header.py`.
The renderer rotates the shaft for four facings and uses a 320-real-ms thrust
independent of game speed. `tools/render_spear.py` runs the actual game tests in
the Cardputer host profile and generates `assets/woodland/previews/spear/bramble_spear.png`.
No new AI image generation or runtime asset loading is involved.

Character Progress stays v18 and generation 2 (no fresh-run boundary). Item IDs
0–71 remain fixed; spear is 72. Shared bank v17, private bank v3, hero disk/header/
record v5/v4/v3 and death loot v4 carry 73 counts. Explicit old-layout readers
retain 72-item banks, packed inventories, checksummed roster records and death
loot, plus the older supported roster forms. Atomic alternating roster commits
and SD death-loot checksums remain. SD migration buffers are static to avoid
the device task-stack overflow fixed in November. Firmware is built locally;
no upload or hardware validation has been performed for this change.

Validation: spear runtime/migration checks, legacy save migration, item equipment,
Cardputer chunk/storage, shop visits, roster visitors, day/night, shadow, retreat,
game-data and equipment-rendering tests passed. The day/night fixture now enters
the existing checkout phase instead of assuming an instant purchase. Firmware
build passed: 189,740 bytes static RAM (57.9%) and 1,816,663 bytes flash (57.8%).
These are host/build results, not hardware measurements.

## Passive hero voice (2026-12-02)

`src/hero_voice_runtime.h` adds text-only first-person thoughts based on current
gathering, mining, recovery, errands, travel and night-shelter decisions. It runs
once per displayed tick after visitor updates, with a 25-45 second wall-time gap
per focused hero. Independent deterministic selection does not consume gameplay
RNG. Passing named Mossgate residents (Rowan, Bess, Alden) or a named roster
visitor can trigger a greeting; proximity edges and a two-minute greeting gap
prevent repeated greetings while lingering. Passive text never replaces an active
event message and stays silent during engaged threats, menus, bank panels and
shop interiors. Existing text display and logs are reused, with wrapped lines
and a separate `hero_voice` telemetry record. Voice state is transient, resets on
a new life, and does not change saves or advance inactive heroes. No artwork is
added. `tests/test_hero_voice_runtime.cpp` covers selection, priority, silence,
greetings, cooldowns, wrapping, life resets and unchanged RNG.

## Survival and shopping follow-up (2026-12-02)

Autonomous cave heroes latch low-health retreat until they reach the ladder,
ignoring loot and gathering targets even after a small heal. Manual cave
gathering is unchanged. Heroes can defend against engaged enemies during errands
or challenge travel, and threatened magic users without runes switch to a
usable weapon even when they have uncrafted runestones. Low-health recovery
still takes priority. Wizard material restocking now requires enough spare gold
for five units; lessons and the gold reserve are unchanged. Inn, cave, wizard,
and shop host tests cover these changes. The device log showed repeated rooster
attacks and inn visits, but hardware verification of these fixes is pending.

## Menu feedback and viewport (2026-11-30)

Enter cycles skill/control/hero/speed/brightness in place. `activateMenuItem`
keeps the menu open for settings and forces a redraw; action rows still close
it. Hero shows the current selection (bounded to ten characters), and speed
and brightness show their applied values. The always-visible item footer is
removed, with outdoor/cave camera centering and ambient lighting extended to
the full remaining height. The hut's bottom trade-status strip is retained.
Menu and Cardputer runtime tests cover persistent settings, current-value text,
hero selection and the larger world viewport. Tests for the older instantaneous
shop transaction now follow the automatic browse/checkout sequence.

## Automatic hut shopping (2026-11-30)

Non-Mossgate automatic visits now sell at the counter, walk to the shelf chosen
by existing purchase priorities, browse for 2.3 seconds, return to the imp, and
check out after a 1.3-second pause. One item is selected per visit. The selected
item appears above the hero. Need, capacity, price and funds are rechecked at
checkout; browsing itself never grants items or deducts gold. Manual control or
leaving cancels the selection. Night shelter remains available at the exit only
when no usable home campfire or local lamp is available; otherwise the shopper
leaves after checkout for the better shelter.

On Cardputer, Enter/E at a shop counter opens explicit services: buy from a
paged, priced item list, sell surplus under the existing reserve policy, or
leave. The Wayfarer Inn also offers welcome/paid supper and rest in Manual.
Manual purchases use the listed prices and capacity checks; the autonomous
torch-readiness/reserve policy does not restrict a player's explicit purchase.
Del returns one level or cancels unfinished inn rest without charging.
Doors/ladders have nearby action prompts; Enter no longer exits from arbitrary
shop positions. Manual movement through the doorway also exits. Bank Enter/E
opens separate deposit/withdraw choices, including withdrawal when already
carrying that item. Context menus hold the hero but keep world time running.
Gameplay hotkeys cannot act through menus, and retirement defaults to Cancel.
UI state is transient; save layouts and automatic shopping remain unchanged.
`tests/test_manual_controls_runtime.cpp` exercises these paths and checks
rendered text bounds at the native 240 x 135 size.
`shop_visit.h` and `shop_visit_runtime.h` hold transient per-hero visit state;
save layouts are unchanged. Existing sales and purchase operations are shared
through `performShopTrade`, with purchases disabled during the initial sale.
`tests/test_shop_visit_runtime.cpp` covers the automatic path, funding sales,
checkout timing, changed needs, cancellation and independent hero state.

## Landscape goblin hut (2026-11-29)

`src/hut_render.h` renders non-Mossgate shops as a fixed 240-pixel-wide trading
den between the HUD and bottom bar. Staggered timber planks, a worn runner,
salvage rack/work mat, potion shelf, animated stove and lantern surround a
central merchant counter with a ledger and coins. The title is on the back
wall; status and exit instructions use the bottom bar instead of covering the
hero with the portrait-era panel. Mossgate's Wayfarer Inn keeps its own path.
Shop coordinates are projected onto this stage without changing movement,
trading, cellar interaction coordinates, or saves. The discovered cellar ladder
and trade transfers use the same projection as the hero. The scene uses existing
sprites and procedural pixel drawing, with no new image buffers or assets.
`python3 tools/render_hut.py` tests the shared renderer and exports native,
enlarged and animated previews under `assets/woodland/previews/hut/`. It overlays
captured text with the installed Cardputer M5GFX 5x7 font. The shop unit test and
Cardputer chunk runtime suite cover trading and room integration.

## Bow presentation (2026-11-29)

`src/bow_visual.h` and `src/bow_render.h` replace the ranged attack beam with
a 180 ms bowstring draw, 160 ms arrow flight, and 520 ms embedded-arrow/ground
impact. Four transient visual slots keep same-map hero shots independent.
Arrows have a wooden shaft, steel point and pale fletching; hit arrows follow
living targets and killing shots retain their impact position. Map reset clears
the effects, and the render signature advances them every 40 ms.
This is presentation only: damage still resolves at the original attack tick,
including lethal hits before the visual reaches the target. Save formats,
ammunition consumption, hit rolls and cooldowns are unchanged.
`python3 tools/render_bow.py` runs `tests/test_bow_runtime.cpp` on simulator and
Cardputer host profiles and exports four directional GIFs plus a contact sheet
under `assets/woodland/previews/bow/`. These are host previews, not hardware
timing verification.

This file is the project map for AI coding agents. It is not player-facing
documentation. IdleAtom is a private, single-user game; do not add marketing,
public product copy, or player onboarding text unless asked.

Read this file and `AGENTS.md` before making changes. Then inspect `git status`
and the current source; this handoff can lag the working tree.

## Current State

### Cardputer Gameplay Integration

Hardware boot-loop diagnosis (2026-11-28): the loopTask stack canary fired in
`loadDeathLootSites` while opening SD records. Its two disk-record scratch
buffers now use static storage instead of the 8 KB task stack. Persistence
formats and record selection are unchanged; the Cardputer chunk runtime test
covers restoration and fallback from a corrupt newer death-loot generation.

The separate `~/projects/cardputer-wardriver` project builds a gameplay-only Cardputer target from this source. It has no GPS, Wi-Fi, wardriving, radio, or logger runtime. Cardputer starts directly into a 240 x 135 landscape game with an SD-backed chunk cache. A fresh roster contains Hercules, Zeus, Achilles, and Odysseus in one shared world with shared unlock state, timer, enemies, resources, and chunk cache. Every hero has a private bank at the existing bank access points; the old shared bank is discarded. Death wipes that private bank. All carried/equipped items and gold become non-expiring world loot in the death chunk, so any living hero can collect it. Incompatible old character state falls back to the fresh four-hero roster. `tests/test_cardputer_chunk_runtime.cpp` covers cache failures, controls, landscape rendering, switching, cross-chunk restoration, background updates, persistence, private banks, and death loot.

Clean the Cardputer environment before rebuilding after edits to game source or headers because PlatformIO may not track the external include. Cardputer telemetry is disabled with a 512-byte queue. Its navigation queue is bounded at 1,024 cells based on a measured 278-cell peak while retaining the original 8 px grid; StickS3 and simulator retain their original layouts and queue capacities.

The Cardputer game framebuffer now uses RGB332 (8-bit), retaining 240 x 135 resolution but reducing color precision. Direct sprite writes and ambient lighting use conversion helpers; StickS3 and simulator keep RGB565. This addresses the reported game framebuffer allocation failure after Wi-Fi recovered and is not yet hardware-verified.

PlatformIO's pioarduino and official ESP32 platforms can conflict over their global Arduino framework directory; building this StickS3 target may require restoring the Cardputer's pinned Arduino 3.3.7 afterward.

### Source-Backed Game Data Tools

The companion now has a searchable **Game Data** tab alongside World Builder.
It edits typed fields in source JSON, validates before saving, rejects stale
external changes, and can save then run the map/header regeneration pipeline.
Game Data also provides a 100-step Undo/Redo history for field and row edits,
last-saved field reversion, changed-source markers and a Saved/Draft change review.
Saving updates the comparison baseline without discarding history; undoing a
saved edit creates a new unsaved change. Reloading clears history.
Runtime IDs and map chunk topology are read-only; generated headers are not
edited by the UI. Unsaved data survives automatic post-build reloads, district
switching prompts before losing edits, and a visible window prompts on close.

- `assets/woodland/game_rules.json` owns movement, respawn/gathering timers,
  recovery thresholds, economy, day/night, combat ranges/cadence/equipment traits,
  cave bear stats, spell costs/effects, inn/readiness and resident-speed settings.
  Its progression group now owns XP-curve coefficients, starting HP and HP per
  level. The existing 99-level cap and saved XP fields are unchanged. Validation
  rejects non-increasing/overflowing curves and impossible level-99 HP values.
  The crafting group owns feather costs, rune runestone cost/stock target,
  Defence/Magic XP awards and craft duration for the three existing recipes.
  Recipe identities, equipment outputs and material kinds remain fixed.
- `item_definitions.json` owns all 69 stable item IDs' healing, stocked-item buy
  prices, sell prices and optional-drop weights. Inapplicable healing/buy fields
  are read-only. Gear tiers, use actions and shop progression remain code-owned.
- `drop_tables.json` owns ordinary/boss/imp/chicken/quarry drop rows, percent
  chances and inclusive quantity ranges. Regional gear and special material
  selection remain rules, with common roll chances exposed in game rules.
- `cave_spawns.json` owns six stable cave-imp position/level slots.
- `maps/gloam_tunnels_layout.json` owns cave room polygons, orthogonal corridors,
  resource/prop positions, entrance/ladder, floor treatments and optional painted
  `tile_overrides`. Rare-encounter exports are derived from gameplay rules rather
  than duplicate layout constants.
- `item_placements.json` owns up to 128 ground-item locations, chunk/area,
  quantity and respawn delay. World Builder's Place item tool adds/moves/removes
  outdoor placements; Game Data also edits cave placements and exact coordinates.
  Runtime skips blocked points and full drop pools. Spawn cooldowns use RAM only,
  so restarting resets them; no save version changes. Equipment rows are single
  pieces; arrow quantities represent existing five-arrow/fifteen-arrow pickups.
- All five district source documents and monster definitions appear in the
  parameter tree, including routes, clearings, landmarks, residents and patrols.
  Structural map slot editing remains in World Builder. Detailed frontier builds
  now apply tile and encounter overrides, rather than silently dropping them.

`tools/game_data.py` validates these sources and generates `src/game_rules.h`
and `src/game_items.h`. The standard `generate_woodland_header.py` entry point
calls it automatically. Both firmware and the native simulator consume the
generated C++ values. Source saves require rebuild/recompile to affect a running
game; they do not hot-patch a device or simulator. Save formats and technical
capacities, AI algorithms, arbitrary new crafting recipes, and
special-case reward/encounter logic are not a universal editable schema yet.
Do not claim every literal or rule in the game is exposed.

**Cave Builder** provides a sprite-backed visual view of those sources. It supports
floor/wall brushes with one Undo step per stroke, moving resources/props/enemies/
entry/ladder/bear/items, adding/removing rooms and props, arbitrary room vertices,
orthogonal corridor bends/widths, and crack/damp patches. The parameter tree gives
exact coordinates and values; room vertices use tile corners, other tile-authored
placements use centers, and enemy/item positions remain pixels. Resource slots
(12 mushrooms, 10 flint) and six imp slots are fixed; moving them preserves indices.
Cave item placements retain their surface chunk key, since both mine entrances
share one cave geometry.

`tools/cave_data.py` is the import-safe layout compiler and cave header emitter
used by the builder and editor. Save validation rejects disconnected floor,
blocked entry/ladder, unreachable resources/enemies/items, duplicate resource
positions and invalid passages. Invalid drafts stay inspectable and undoable;
isolated floor is highlighted. Cross-editor saves refresh unchanged dependency
files before validation, so an old terrain editor cannot silently strand a newly
moved enemy. Dirty files with external edits still refuse overwrite.

Save + rebuild now runs `build_cave_map.py` before `generate_woodland_header.py`.
It regenerates `gloam_tunnels.json`, `src/cave_map.h` and previews from source,
then updates gameplay headers. It does not flash hardware. Coverage includes an
edited entrance/resource/terrain draft compiled against actual C++ cave collision
and navigation; default geometry also retains source-to-runtime parity.

**Preview balance** compiles `tools/preview_balance.cpp` against isolated draft
rules and the shared `src/progression.h`, `src/activity.h` and `src/crafting.h`
helpers. It shows all 99 XP/HP levels plus recipe cost/output/XP/time tables,
without saving source or replacing production headers. It requires the simulator's
`g++` compiler. Default progression is tested against every original XP threshold.
Loaded XP remains unchanged when tuning the curve, so a curve edit can change the
effective level and maximum HP of an existing hero on the next build/startup.

Run the tool with `.venv-companion/bin/python tools/dev_companion.py`.
Focused gates: `python3 tests/test_game_data.py`,
`python3 tests/test_world_builder.py`, and
`.venv-companion/bin/python tests/test_companion.py`.

Simulator death batches (2026-12-02): `tools/simulator/run_batch.py` builds the
Cardputer host simulator and runs independent seeded worlds until first hero death
or a configurable display-frame cap. Per-run NVS, SD and JSONL logs are isolated;
`summary.json` records the seed, reason and duration after each completed run.
See `tools/SIMULATOR.md`. The active hero can change during inn handoffs.

### Recovery self-defense (2026-12-02, not flashed)

Live recorder showed Sable repeatedly taking wood-rat attacks with no visible
retaliation. Detailed decision telemetry was disabled, so the exact live state
cannot be proven from that capture. A confirmed defect in nearestRatInRange
prevented all targeting during recovery. Recovering heroes now target only
already-engaged attackers within weapon range, including cave attackers, while
autonomous movement continues toward recovery. They do not initiate new fights
and shop/bank interiors suppress targeting. No damage, loot or save rules change.
`tests/test_retreat_defense.cpp` exercises attacking and uninterrupted retreat.

### Focused hero and roster visitors (2026-12-02, not flashed)

Current requirement supersedes simultaneous hero simulation and remote training.
Only the focused runtime receives movement, combat, gathering, vitals, XP or
inventory updates. Removed remote_training.h and the background simulation swap
loop. Live menus still advance the focused hero/world. Inactive saved heroes,
including inn sleepers, are frozen; daylight wakes a sleeper only when focused.
The existing inn handoff can change focus to another awake hero.

`src/roster_visitors.h` provides one cosmetic surface visitor at a time. Its
snapshot contains only name, equipped item IDs, held style, facing and display
position, plus source index. It owns no HP, inventory, bank, AI or save state and
never enters combat/collision targets. Rendering shows the saved equipment and
name label. Gatherers stand near trees/forage; other visitors use bank-side rest
stops. Novices stay out of tier-2+ regions (10 levels per region tier). Active/dead
heroes are excluded. Visits use real-time cadence: initial 15-second delay,
45-second stay, 120-second gap, every third opportunity quiet. Indoors suppresses
visitors and changing focus/map clears them. No SD access or game-RNG consumption
is added by the cosmetic scheduler. Selecting a saved hero restores its actual
position and private bank, never the clone's display coordinates.

Four saved slots and existing save versions remain. Active death still drops
carried/worn loot, clears that hero's private bank, and replaces the slot with a
new level-one character under the existing permadeath/replacement behavior; this
pass does not add a larger roster or dead-hero archive. Navigation cache capacity
is now explicitly four chunks, independent of future roster size.

Gate: `python3 tests/test_roster_visitors.py` covers name/equipment rendering,
noncombat snapshots, schedules/location eligibility, frozen same-map/distant saves,
private-bank conservation, selection/persistence and live overlays/checkpoints.
Updated inn and Cardputer chunk runtime tests retain death-loot/bank coverage.

### Starting area landscape (2026-12-02, not flashed)

The requested scope is home plus the first ring of eight maps. The source
profiles home_settlement.json and tier1_districts.json now specify asymmetric
forest masses, open clearings, species mixes and deterministic composition seeds.
`tools/dress_starting_forests.py` composes these offline into the existing map
JSON; there is no random map generation or new allocation on the device.

Mosswatch has two mossy groves around a hollow and ruined walls; Oldwood has
worked timber lots and cart/firewood remains; Waystone has birch islands and
cairns; Rootbound has a diagonal deadwood belt and root burrows; Fernwater has
an open pond basin and reed/pool accents; Bramble has a sheltered hunting bowl;
Sunward has open grassland, small copses and old pasture remains; Stonebloom has
rock gardens between sparse tree islands. Home keeps its orchard/chicken yard
and gains open commons and garden/cart accents. Distinct broad ground patches
replace the shared field patchwork inside the first-ring borders.

Prop IDs/capacities remain fixed. Retired tree slots are disabled tombstones,
not removed entries; gathering density is intentionally lower in open districts.
Road mouths, encounters, boss rules, facilities and resource yields remain.
The known Oldwood cabin-to-bank approach is explicitly reserved in keep_clear.
Home collision and Tiled exports exclude/hide disabled trees. Outer rings and
underground maps are unchanged; rebuilding their generators later can inherit
this updated first-ring source, so revalidate them if deliberately regenerated.

Rebuild: tidy_world_layout.py, build_zone1_maps.py, generate_woodland_header.py.
Render: `.venv-companion/bin/python tools/render_starting_ring.py` writes
`assets/woodland/previews/starting_ring.png`. Verify with
`tests/test_starting_ring.py`, `tests/test_world_builder.py`, and the actual C++
world-layout/zone-one navigation suites compiled with CARDPUTER_HOLLOWROAD.
The existing SD runtime cache remains bounded to eight recent chunks with one
snapshot buffer in RAM; this change does not add SD map streaming or unlimited
persistent chunk history. Authored geometry remains compiled into firmware.

### Item equipment and specialist headgear (2026-12-01)

Equipment is selected by named item identity and independent properties in
`src/equipment_catalog.h`, rather than comparing tier numbers. Weapon power,
swing delay, armor and ranged/magic accuracy are explicit values. Historical
Progress selector fields retain their names for renderer/layout compatibility;
their numeric order is not a quality rank. Regional enemy tiers still control
encounter/drop tables; they are not equipment ratings.

The three new head items are ranger hood (2 armor, 12 ranged accuracy),
runestitched hood (1 armor, 14 magic accuracy), and iron kettle helm (4 armor).
Quarry helm has 5 armor, so the new higher selector values do not replace it
universally. All three have shop prices, cavern-imp drops, icons and eight
worn layers each. Generate native pixel art with
`python3 tools/prepare_specialist_headgear.py`, then regenerate woodland_assets.h.
`python3 tools/render_headgear.py` runs both host profiles and writes the preview
at `assets/woodland/previews/headgear/headgear.png`.

Equipped items and packed spares are separate physical copies. Swapping returns
the old piece to inventory or the private bank. Only equipped items enable
traits. Automatic choices score equipment for the selected activity; banking
retrieves useful alternatives and shops compare affordable named items.
Automatic sales preserve one unique alternative and sell duplicates. Manual
weapon selection changes combat style. Death drops include both worn gear and
packed copies. Rendering uses the selected identity for active and other heroes.

The user explicitly authorized fresh runs across this change. Character generation
2 rejects the prior generation at normal startup; character save is v18, bank
v16, with 72 item counts. Hero disk state/header/record versions are 4/3/2,
private-bank record version 2 and death-loot version 3. Old heroes, private banks
and incompatible death loot are reset; account unlocks remain. This is a firmware
startup boundary, not a flash erase. Legacy direct-load tests remain for historical
formats but do not bypass the normal generation check. Four-hero count is unchanged.

Focused validation: `tests/test_item_equipment_runtime.cpp` (via render_headgear),
`tests/test_equipment_rendering.py`, `tests/test_quarry_armor_runtime.py`,
`tests/test_cardputer_chunk_runtime.py`, menu/shop/live-world runtime checks,
`tests/test_save_migration.py` and the Cardputer firmware build. This update has
not been uploaded to hardware.

### Quarry Iron armor

Quarry Iron helm, mail and greaves are implemented items (IDs 66–68), each with
a dedicated 16×16 icon and eight equipped layers: four directions, idle/action.
The set uses the existing head/chest/legs slots, improves total armor by eight
over a full leather set, and supports pickup, manual equipment replacement,
inventory, selling and banking. Slatehook at Old Quarry Road guarantees all
three pieces along with a steel sword, steel shield, greater health potion,
focus tonic and 95–135 gold. This dedicated eight-drop bundle replaces his
generic boss rewards; other bosses retain their existing tables.

Source artwork and the built-in imagegen prompt are
`assets/woodland/source/quarry_armor_{source.png,prompt.json}`. Export with
`python3 tools/prepare_quarry_armor_assets.py`, then regenerate using
`python3 tools/generate_woodland_header.py`. The exporter fits the generated
helmet over the existing hood mask and palette-locks every sprite. The companion
Armor selector and real C++ equipment renderer include individual pieces and
the full set. `previews/quarry_armor_4x.png` and `quarry_icons_8x.png` are under
`assets/woodland/`.

Current saves use alternating, checksummed per-hero NVS records and private
banks. See the fresh-generation policy above; previous migration-only release
behavior no longer describes normal startup. Keep roster buffers static to avoid
overflowing the device loop stack.
Focused checks: `tests/test_quarry_armor_assets.py`,
`tests/test_quarry_armor_runtime.py`, and `tests/test_equipment_rendering.py`.

### Cavern imp animation

The six Gloam Tunnels enemies use twelve dedicated 32×32 cavern-imp frames,
with north/east/south/west idle, walk and claw-attack poses. The merchant keeps
its original shop artwork. Walking alternates every 180ms; claws use the existing
100–240ms attack window. The render-cache signature includes the selected imp
frame, so poses also update while the hero is stationary. Combat, drops, spawns
and save layouts are unchanged.

Built-in imagegen source and exact prompt are
`assets/woodland/source/cavern_imp_source.png` and `cavern_imp_prompt.json`.
Run `python3 tools/prepare_cavern_imp_assets.py`, followed by
`python3 tools/generate_woodland_header.py`. All frames share a scale, a (16,30)
foot pivot, binary alpha and the existing 64-color palette. Native/enlarged sheets
and the actual host cave renderer contact sheet are in `assets/woodland/previews/`
as `cavern_imp_native.png`, `cavern_imp_5x.png` and `cavern_imp_ingame.png`.
`python3 tests/test_cavern_imp_assets.py` checks PNG/indexed parity, framing,
distinct frames, runtime timing including rollover, and all twelve cave views.

### Expanded consumables

Four custom-art supplies extend the recovery ladder. Trail bread heals 6 HP,
hearty stew heals 12 HP, and greater health potions heal 20 HP. Focus tonic
adds two max hit to ranged and magic attacks for 60 seconds, matching the
existing melee strength potion role. Ordinary enemies have a 12% chance to
drop bread in T0/T1 or stew in T2+, while bosses guarantee a greater potion and
focus tonic. Once basic equipment is covered, merchants sell the four supplies
for 5g, 14g, 30g, and 20g. Automatic healing reserves greater potions for deep
injuries and prefers stew or bread before apples when their healing is useful.
The source atlas and exact built-in imagegen prompt live at
`assets/woodland/source/frontier/consumables_{source.png,prompt.json}`.

### Old Quarry Road anchor

Old Quarry Road `(-3,2)` is the western T3 destination. Its ring profile authors
a timbered mine entrance, quarry crane, ore carts, cut stone, four renewable
copper-veined outcrops, a foreman board, and Foreman Mara. The outcrops use the
shared outdoor gathering loop, yield three flint, and respawn with other forage
nodes. The mine entrance joins the existing Gloam Tunnels through a second
surface doorway; leaving returns to the quarry approach, so firmware and the
simulator continue to share one cave implementation.

Encounter slot 7 becomes Slatehook, a fixed level-15 humanoid quarry boss even
though this is not a diagonal rare-site chunk. He uses the normal boss lifecycle
and the dedicated Quarry Iron reward bundle described above. Source art and
the reproducible built-in prompt live under `assets/woodland/source/frontier/`;
`prepare_frontier_assets.py` exports the six palette-locked quarry props.
Coverage is in `tests/test_frontier_assets.py`, `tests/test_frontier_runtime.cpp`,
and the all-map navigation test.

### Mossgate destination and Wayfarer Inn

Mossgate names the settlement reached through the northern T3 approach, not the
entire T3 ring: Bracken Verge `(0,-3)` → Farmsteads `(1,-3)` → Market
`(2,-3)`. Source `frontier_districts.json` authors its west gate, acorn banners,
Wayfarer monument, inn sign, flowers, three decorative residents, outskirts
encounter positions, and a sanctuary rectangle. Broad tree clearings are separate
from paved yards so green breaks remain. Existing prop IDs and 320-slot capacity
are preserved. All authored facilities/resources remain reachable.

`src/mossgate_runtime.h` owns arrival, readiness, sanctuary and inn behavior.
The exploration drive continues from Slateback to Mossgate once the active
combat skill reaches 24, Defence 16, and the hero has chest armor, a torch and
food/potion supplies. This is an autonomy threshold; manual travel is open.
The route travels north to Bracken Verge and east through Farmsteads. Loaded
approach saves resume it; successful arrivals explore for five minutes and can
return home using generic chunk-edge routing. Reached, prepared heroes can
later choose a direct town journey from home.

Town-center hostile pursuit and player auto-targeting are suppressed; wild
encounters remain around the outskirts. Arrival shows a short card and records
`MOSSGATE_REACHED` (bit 8) in the existing `discoveryFlags`. The Wayfarer Inn
reuses the merchant interior/trade behavior, adding a five-second full-health
stay. Completed dusk/night/dawn stays leave the clock running normally and the
hero rests until daylight; an eligible active hero is selected for control. The
handoff prefers nearby combat, then heroes outdoors. Sleeping heroes do not earn
remote-training XP. Sleep state is transient and ends on restart. First
completed stay is free; later stays cost 25g. Payment, welcome flag
(bit 16) and healing occur together at completion. Cancellation/restart cannot
charge for an unfinished stay. Hurt or nighttime eligible town heroes prefer the
inn; lamps remain free campfire-equivalent fallback shelter. Meal/rest suspends ordinary
food consumption and passive healing until completion.

Save layouts are character v16 / bank v14. New discovery bits round-trip and
are cleared with character death, like the existing discovery state. No new NVS
fields or permanent account unlocks are added. Four new source-backed landmarks
and the built-in image generation prompt are saved under
`assets/woodland/source/frontier/mossgate_*`; regenerate using the established
frontier preparation → map build → header pipeline. Behavior coverage lives in
`tests/test_mossgate_runtime.cpp`, including actual autonomous travel, single
arrival, safe town center, free/paid/cancelled inn stays and save round-trip.

### Mossgate walk-in bank

Mossgate Market now has a dedicated bank exterior at `(144,498)`, entered from
`(144,516)`. `frontier_districts.json` authors the building and bank entrance;
`build_frontier_maps.py` makes the existing bank navigation point its doorway,
and `generate_woodland_header.py` emits `townBank`. The exterior chest is hidden
only on this map. Other districts retain their original outdoor chests.
`prepare_frontier_assets.py` exports the palette-locked 96x80 bank sprite from
`source/frontier/bank_source.png`; the exact built-in image generation prompt is
saved beside it as `bank_generation_prompt.json`.

`src/town_bank_runtime.h` handles room entry, walking to the teller, and exit.
The normal `openBank` transaction UI/storage remains shared with every chest.
Automatic visits now walk indoors, transfer at the counter, and walk back out;
manual visits use the same entrance, with the normal inspect action at the
counter and exit. The room is fully lit, suppresses outdoor combat and carried
torches, and does not change bank or character layouts. Indoor saves persist the
outdoor entrance and chunk, so loading resumes safely outside. Save loading now
selects the saved map before checking position collisions. A warm door lantern
marks the bank entrance after dark. Runtime coverage
is in `tests/test_town_bank_runtime.cpp`; all-map access covers the new doorway.

### Complete T3 frontier ring

`tier3_ring.json` catalogs all 24 chunks where
`max(abs(chunkX),abs(chunkY)) == 3`. The three detailed Mossgate maps retain
their dedicated source profiles. The other 21 districts are generated from the
adjacent navigation-proven T2 district, then receive T3 verge/farm/hamlet ground,
level-12 frontier encounters, and ten theme-specific props. Themes cover ruins,
quarries, hunter camps, trade roads, farms, wetlands, and heath. The four T3
corners retain a level-15 great-grizzly rare encounter in slot 7.

`build_frontier_maps.py` validates complete and unique ring coordinates before
generation. Runtime selection, the world builder, map renderer, asset tests, and
the atlas all read the same ring catalog. `tier3_ring.png` is the generated visual
review. All road mouths, runtime prop/encounter slots, banks, resources, shops,
caves, and workbenches retain the shared geometry and are checked for access by
`tests/test_world_layout.cpp`. Chunks at T4 and beyond still use the generic field.

### Town lamp shelter

Authored `frontier_lantern_post` props now emit warm 88-pixel local light when
`dayNightNeedsShelter` is true (late dusk/night/early dawn), with a small animated
lamp core. `nightArtLights` is bounded to `MAX_NIGHT_ART_LIGHTS` (12), including
existing torch, fire, wizard, cabin and spell sources. Rendering uses no RNG.
Within 32 pixels of a post's foot, an outdoor hero receives campfire recovery
(1 HP / 2200 ms, no food or fuel). `usingCampfire()` now includes this lamp
shelter; sitting still requires `resting` and the existing danger/cast checks.
Night shelter priority is an available/affordable local inn, a usable home
campfire (lit or supplied by carried/banked normal logs), then local lamplight,
with the imp as the last resort. Local lamps still avoid an unnecessary return
journey; this does not add inn travel or change inn access/payment rules.
Injured torch owners can also rest by a lamp. Daytime and indoor lamp healing
are excluded; shoppers can plan an outdoor lamp destination before leaving.
Saves and source artwork are unchanged. `tests/test_town_lamps_runtime.cpp`
checks light falloff, reachable rest goals, fuel-free healing and exclusions.

### Leather jacket and Mossback tongue follow-up

`tools/prepare_leather_jacket_assets.py` authors the jacket plus a matching
leather cap and leather pants for all eight hero poses. Built-in imagegen concept
art and its exact prompt are preserved under `assets/woodland/source/`; runtime
overlays are rebuilt against the exact hero masks, preserving hands and held
equipment. The companion and firmware equipment renderers cover all three pieces.

Cave imps no longer choose cloth quality from imp level. Their 35% equipment
roll follows the hero's useful progression: the first chest drop is a homespun
cloth tunic, the second is the leather jacket, then an owned chicken hat and
chicken pants become eligible for replacement by the leather cap and pants.
Once the set is complete, that roll yields a health potion. Existing cloth tiers
remain valid for shops and old saves. Character v16 retains the existing armor fields by
using chicken head/leg values `1` for feather gear and `2` for leather. Leather
rates 2 armor on the head and 4 on the legs; a complete leather set rates 14.

Mossbacks retain melee and gain a 64-pixel tongue lash outside their 20-pixel
melee zone. It commits to a target position, winds up 450 ms, reaches impact at
590 ms, retracts by 890 ms, and has a separate 4800 ms cooldown. The toad stops
walking during the lash; moving more than 9 pixels from the aim point dodges.
Shared scenery collision blocks the line. Normal enemy accuracy, armor,
defence XP, death handling and invulnerability apply at impact. The lash cannot
hit twice or continue after death/disengagement. Its transient fields live in
`Rat` and the existing RAM chunk cache; persistent saves are unchanged.
`tests/test_toad_tongue_runtime.cpp` tests combat/cancellation and captures frames;
`tools/render_toad_tongue_review.py <capture directory>` makes the review GIF.

### Frontier art and settlement pass (local, not flashed)

The frontier pack adds 140 palette-matched native assets: 24 directional enemy
frames, 32 woodland/building props, 12 material icons, and 72 terrain tiles.
Generated source PNGs, exact built-in image_gen prompts, authored slicing cuts,
and loot catalog live in `assets/woodland/source/frontier/`. Native previews,
animation GIFs, and simulator day/night comparisons are under
`assets/woodland/previews/frontier/`.

Mossback Toad and Hedge Scavenger use shared firmware/simulator combat and
existing skirmisher movement, with separate stats, four directions, and idle,
walk, and attack poses. T1/T2 slots 1 and 4 introduce them without replacing
bosses or the Deadfall Warden. Twelve real material ItemTypes follow the leather
jacket at indices 32–43. Toad/scavenger kills drop one themed material; ordinary
rats have a 25% material chance and rune keepers drop one themed material.
Materials stack to 999, take one inventory slot per type, auto-bank, and sell
for 2–10 gold each through existing merchant funding behavior. They are trade
loot; they do not add crafting recipes.

The north road reaches Bracken Verge `(0,-3)`, then Mossgate Farmsteads `(1,-3)`,
then Mossgate Market `(2,-3)`. These are the detailed destination maps within
the complete authored T3 ring, transitioning dirt roads into broken cobbles and a paved market. Building
exteriors reuse the existing merchant service; the smithy, well, and stalls are
scenery. Existing resource IDs and border road mouths remain stable. Town maps
have the central shared-bank chest and preserve the standard workbench/cave
approaches. Woodland dressing is also applied to the existing T1/T2 districts.

Character v16 extends v15 with the equipment-tier migration marker; v15 extends
v14 with twelve material counts. Bank v14 currently carries 66 types, including
starter equipment and consumables; bank v13 extends v12's 50 types to 58 for the T4/T5 equipment drops. Bank v12
extends v11's 46 types to 50 for the T3 equipment drops. Bank v11
extends v10's 44 types to 46 for the leather cap and pants. Explicit
v8/v9/v10 bank migrations preserve old stacks and equipment, including legacy packed equipment. Character
v1–v14 migrations initialize all material counts to zero, and v1-v15 saves
shift nonzero weapon/shield tiers once. Runtime chunk state
remains the existing eight-entry RAM cache.

Regeneration order after source changes:
```
python3 tools/prepare_frontier_assets.py
python3 tools/build_zone1_maps.py
python3 tools/build_tier2_maps.py
python3 tools/build_frontier_maps.py
python3 tools/generate_woodland_header.py
```
Run other relevant map builders before the final frontier pass when changing
their source inputs. The companion rebuild pipeline includes the frontier pass.
Checks: `tests/test_frontier_assets.py`, `tests/test_frontier_runtime.cpp`,
`tests/test_save_migration.py`, and `tests/test_world_layout.cpp`; the runtime
test writes real day/night framebuffer captures under its output directory.


- Target device: M5StickS3, ESP32-S3, Arduino, M5Unified/M5GFX.
- Main branch is the v1 line. The last v1 tag is `v1`; newer work may be local
  and uncommitted. Check Git before assuming a change is published.
- Firmware source of truth is `src/main.cpp`; the current implementation is a
  135x240 game with combat, skills, autonomous activities, banking, merchant,
  Woodcutting, Foraging, a Gloamwood district, and Gloam Tunnels.
- `src/main.cpp` currently owns most runtime state and game-loop orchestration.
  It is large and globals are shared across systems; avoid moving code without
  first mapping its state and call dependencies.
- Overworld chunks use 48x48 tile maps. The center map
  (`assets/woodland/maps/woodland_roads.json`) contains the central Woodland
  and the harder Gloamwood district. The cave
  is a separate 48x48 interior (`gloam_tunnels.json`).
- Chunk-world work adds signed `(chunkX, chunkY)` coordinates. The current map
  is chunk `(0,0)`; biome tier is `max(abs(chunkX), abs(chunkY))`. Each nonzero
  square ring has four diagonal special sites `(±tier, ±tier)`. The four road mouths line up across neighboring chunks: north/south at
  x=280, east/west at y=168. All eight tier-1 maps override the template;
  All sixteen tier-2 maps are authored, including Slateback Reach `(0,-2)`.
  Chunks beyond tier 2 reuse the undressed woodland field template. Crossings preserve the road axis and arrive
  12 pixels inside the neighboring map.
- Chunk X increases east; chunk Y increases south. The center and first two
  rings look like this (`*` is a special site):

  ```text
  2*  2   2   2  2*
  2   1*  1   1* 2
  2   1   0   1  2
  2   1*  1   1* 2
  2*  2   2   2  2*
  ```
- Zone 1 has authored logging, moss, rune, root, wetland, bramble, meadow,
  and stone districts, with aligned border mouths and per-encounter bonuses of 0-2
  instead of the default +5 tier jump. Waystone Grove has a stone-marked boss
  clearing with a +3 bonus on the existing boss base level. Its southern
  encounters retain base difficulty. Other unauthored chunks retain old scaling.
- Each special diagonal chunk has a boss encounter and a 10% chance for its local rare
  weapon: Mosswatch Fangblade (northwest), Waystone Longbow (northeast),
  Bramblethorn Staff (southwest), or Stonebloom Axe (southeast). These are
  carried and banked as distinct items, use unique generated sprites, and have
  tier-7 power above the shop's tier-5 equipment cap. Defeated bosses remain
  unavailable for 30 game minutes; their cooldown follows the chunk through
  the eight-entry runtime cache.
- Character save version is 14; versions 1-13 migrate explicitly. The day/night
  phase and torch unlock persist; v13 and older saves begin at daytime without a
  torch. Death resets character upgrades and torch ownership but preserves the
  world clock. Bank format is version 8; v1-v7 bank blobs and
  older packed-equipment arrays migrate explicitly. Player position/chunk,
  skills, equipment, and carried materials persist. Bank contents persist separately.
- The outdoor cycle has 15-minute day and 3-minute dusk/night/dawn phases using
  simulation time. Native palette-locked animated torches, lanterns, campfire
  flames and sky-phase icons accompany blue night shading and local warm light.
  The torch occupies the actual off hand below 224 illumination and in caves:
  its sprite uses off-hand anchors, shields are hidden and lose all defence bonus,
  and two-handed bows cannot fire. A ranged preference falls back to melee and
  earns Attack XP until daylight or shop shelter frees the hand, then resumes the
  bow. Staff/melee attacks and spells use the remaining hand. Campfire
  flames remain visible for the full burn timer, including when the hero leaves
  the seat. The cabin has a hanging lantern; the shop uses animated lanterns.
  Unlit heroes prefer the local inn, then a usable home campfire, then a local
  lamp, and shelter with the imp only as a last resort. Shoppers with a usable
  fire or lamp leave after checkout rather than waiting indoors all night;
  the imp sells a persistent torch after basic armor/shield essentials. Darkness
  increases ordinary outdoor enemy respawn frequency; bosses and cave enemies
  keep their authored timers. Cycle, phase, light, and shelter state are emitted
  in simulator telemetry.
- Death is permanent for the current hero. It clears character progress,
  carried items, bank contents, and runtime challenge knowledge, then creates
  and immediately saves a new level-1 hero at the center camp. Account unlocks
  survive death/retirement: a bound Foreman's Axe is granted to the next hero.
- Recent chunk-local trees, forage nodes, enemies, drops, and campfire state are
  cached in RAM for up to eight chunks. That cache is not persisted and can be
  evicted; do not describe remote chunks as permanently simulated yet.
- Tier-2 artwork is staged as the 24-tile `tier2_upland` production tileset:
  eight ground treatments and all sixteen N/E/S/W road masks. Its Tiled
  descriptor records the `max(abs(x),abs(y)) == 2` ring rule and uses the same
  aligned road mouths as tier 1. All sixteen Tier-2 maps are runtime-selected
  from `tier2_districts.json`. Existing rats and grizzly boss encounters retain
  their current rules; enemy-specific upland spawning/combat remains pending.
- The first tier-2 enemy art set is the Bristle Boar, with palette-locked
  north/east/south/west idle, walk, and charge frames. The asset table is
  generated into firmware, but spawning and combat behavior remain deferred to a gameplay slice.
- The Slateback Wolf is the second completed tier-2 enemy set, with matching
  directional idle, walk, and lunging bite frames. It is also asset-only until
  tier-2 encounter behavior is implemented.
- The Carrion Hawk is the third completed tier-2 enemy set, with directional
  perched, flying, and diving frames. It remains asset-only with the other
  tier-2 enemies.
- White-Tusk is the first completed tier-2 boss art set, using 52-pixel
  directional idle, walk, and charge frames. Tier-2 loot art now includes boar
  hide, boar tusks, Slateback pelts, wolf fangs, Carrion Hawk feathers, and the
  boss-only tier-8 Ivory Goreblade. Drop tables and crafting recipes are still
  deferred with tier-2 gameplay.
- Tier-2 resource artwork includes active and depleted pairs for windpine,
  slate oak, upland herbs, and runestone outcrops. Their collision footprints
  are capped for actor-width clearance. All T2 maps now place these resources,
  using the existing oak/yew woodcutting tiers and herb/runestone gathering rules.
- The on-device Field Controls menu has a nonpersistent `Test speed` toggle.
  It switches between 1x and 10x. At 10x it runs ten gameplay steps per rendered frame, accelerating
  movement, combat, AI, gathering, respawns, and cooldowns together. Every
  restart returns it to 1x. Routine checkpoints remain once per real minute;
  inactive heroes remain frozen. This is a test mode, not a hardware performance
  guarantee: slow frames retain the existing 80-ms movement-delta cap.
- `tools/sim_device.py` runs the real `setup()`/`loop()` on a host M5 shim. It
  provides a screen, controls, simulated IMU, raw telemetry, isolated local
  Preferences, and a chunk-grid view. The running simulator never opens USB
  unless the user explicitly requests device save export.
- Firmware command `v` exports the raw saved Preferences read-only. Direct
  device-to-PC transfer requires a device running firmware with that command;
  that firmware has not necessarily been flashed.

## Architecture

| Path | Responsibility |
| --- | --- |
| `src/main.cpp` | Runtime globals, boot/save migration, activity selection, world/cave/shop loops, combat, telemetry snapshots, rendering, input |
| `src/world.h` | Overworld collision and weighted navigation; selected bank tables come from generated map metadata |
| `src/chunk_world.h` | Chunk tier, diagonal special-site rule, edge portal pairings |
| `src/cave.h`, `src/cave_map.h` | Cave collision/pathfinding and generated cave layout/resources |
| `src/activity.h` | Skill preference and autonomous skill selection policies |
| `src/bank.h` | Inventory slot, bank stack, and batch-transfer helpers |
| `src/account_progress.h` | Versioned account unlock layout, separate from character death/reset |
| `src/night_art.h` | Native light sprite tables, torch placement, bounded local lights; shading precedes HUD/menu |
| `src/gathering.h` | Tool cadence and bounded transient gathering-effect state/lifetimes |
| `src/spells_runtime.h`, `src/spell_visual.h` | Tree wizard sales, spell casting/release, cast-phase timing, bounded ground burn and spell rendering |
| `src/shop.h` | Upgrade progression and sale/purchase policies |
| `src/telemetry.h` | Bounded JSONL queue, escaping, and USB drain behavior |
| `src/woodland_assets.h` | Generated firmware assets, world props, collisions, encounters |
| `tools/simulator/` | Native host shim and device-save package transfer |
| `tools/sim_device.py` | PySide6 desktop simulator shell |
| `tools/dev_companion.py`, `tools/companion_data.py` | Map/equipment/telemetry development companion |
| `tools/world_editor.py`, `tools/world_builder_data.py` | Clickable source-backed map editor and stable prop/enemy profile authoring |
| `tools/game_data.py`, `tools/game_data_editor.py` | Validated gameplay/item/drop/placement catalog, header generation, searchable typed data editor |
| `tools/render_equipment.py`, `tools/render_equipment.cpp` | Equipment contact sheets using the actual firmware hero renderer |
| `tools/log_hero_serial.py`, `tools/hero_logger_gui.py` | PC serial capture and log inspection |

Map/runtime data comes from the JSON/Tiled and asset files under
`assets/woodland/`; `tools/generate_woodland_header.py` emits
`src/woodland_assets.h`. The cave builder emits `gloam_tunnels.json`, `src/cave_map.h`, and cave previews
from the authored `assets/woodland/maps/gloam_tunnels_layout.json`.

`tools/build_zone1_maps.py` builds all eight maps in the tier-1 ring from
`woodland_field.json`, with authored district routes, glades, props, and bank
stops in `tier1_districts.json`. `tools/dress_tier1.py` composes those layers and
moves obstructing props onto nearby verges. Prop IDs are append-only and generated
maps share a fixed 320-entry runtime table; removal uses a disabled tombstone so
saved gathering/tree state never shifts. Road spines, bank/workbench pads,
encounter positions, and resource approaches
stay open. Large perimeter loops have been replaced by four connecting routes
and gathering-stop branches. Border road mouths remain aligned, with a 32-pixel
field approach; the corner boss rooms keep their fixed encounters and four rune
markers. Encounter bonuses/respawns and location-based gathering yields remain
unchanged. Runtime selects the generated map after save load and on transitions,
then rebuilds navigation before restoring the eight-entry chunk cache.

The companion's World Builder tab edits T0/T1/T2/T3 source profiles: terrain cells,
prop/resource slots, encounter positions, and enemy assignments. `enemy_definitions.json`
provides stable runtime IDs and editable HP/damage/attack cadence; new bosses use
existing brute behavior and visuals, so they require no new AI implementation.
Save source writes district profiles and enemy definitions; Save + rebuild runs
`tidy_world_layout.py`, `build_zone1_maps.py`, `build_tier2_maps.py`,
`build_gloamwood_region.py`, `build_frontier_maps.py`, `build_cave_map.py`, then `generate_woodland_header.py`.

Bank locations are now JSON map data, generated as a selected `BankChestList`
with a maximum of four chests. T0 and the field fallback retain three chests.
T1 has four: central `(288,284)`, southern `(552,644)`, eastern `(648,264)`,
and an authored western resource stop. Each T2 district inherits the four-stop
layout of its nearest T1 approach map. The eastern T1 chest moved away from its old adjacent rat
spawn. T1/T2 bank approaches lie outside each encounter's leash plus 16 pixels,
and chest sprites cannot share a 135x240 viewport. Banking UI, collision,
nearest-bank choice, and previews use the same selected table; chunk changes
reset the selected chest and invalid stale indices are rejected. Every chest
accesses the existing shared bank store. Bank v8 is unchanged; character v12 adds persistent discovery state. This slice is built and host-tested; it has not been uploaded.


`tools/build_tier2_maps.py` builds all sixteen second-ring maps from
`assets/woodland/maps/tier2_districts.json` and adjacent authored T1 maps. The
layout JSON is also the catalog for header generation and map rendering.
Coherent slate, dry-grass, sage, and soil patches replace per-tile scatter;
windpine/slate-oak growth blends through a 160-320-pixel inward treeline.
Named districts have glades, gathering spurs, outcrops, and four bank stops.
Upland resource placement additionally opens two standing sides around trunks;
the C++ walking suite checks actual approaches rather than trusting that
placement approximation. All map capacities stay at 301 props / 8 encounters.
Corner sites retain the existing level-20 grizzly and rare-weapon rules;
ordinary encounters retain +10 to +12 bonuses. Boar/wolf/hawk/White-Tusk AI and
loot remain a separate pending gameplay slice. The eight-entry nonpersistent
RAM cache is unchanged; discovery completion lives in the character save.

The generated `tier2Maps` catalog is exercised by `tests/test_tier2.cpp` and
`tests/test_world_layout.cpp`. `tests/test_tier2_runtime.cpp` traverses the full
ring, switches selected tables/banks, and restores a saved corner chunk; it is
included in `tests/test_simulator.py`. `render_woodland_map.py --all` produces a
5x5 surface atlas with a cave side panel, `tier2_ring.png`, and a comparison
against the captured `tier2_before.png`. T2 map names appear on entry and at
the district landmark. The T2 exposed-earth tile (23) is now continuous soil;
its preparation script, indexed bytes, atlas, previews, and header must be
regenerated together when editing that terrain art.

Deadfall Yard is a one-time-per-hero discovery in Oldwood `(0,-1)`.
`maps/logging_camp.json` owns the sign/cache/approach coordinates and encounter
slot; `tier1_districts.json` dresses the logging spur with stumps, timber,
crates, and broken fences. The builder places the guardian before route
clearance and reserves the paybox approach. The paybox is a separate runtime
crate, not a fifth bank chest. Slot 0 becomes Briar Jack, a fixed level-6
humanoid wearing homespun and holding a wood axe. He uses normal combat,
activation/leash, retreat, and recovery rules. Cleared guardians stay dead for
that hero, including after cache eviction/reboot; death starts a new camp fight.
Other chunks retain their encounters.
Passive proximity discovers the yard; Inspect explains the sign/locked cache.
After higher-priority recovery, trading, and loose loot, healthy supplied
combatants of preferred combat level 5+ investigate the sign and guardian.
Melee needs a short sword; ranged/magic need a weapon and ammunition. Explicit
return-home journeys and gathering preferences do not start the fight.
After victory the hero approaches the paybox automatically: 60 gold and an
Foreman's Axe are kept, while six logs, two health potions, and one homespun tunic are
credited to the shared bank even with a full pack. Normal purse/bank caps apply.
Found/cleared/claimed bits live in character v12; explicit `V11Progress` and
`V11SaveBlob` preserve v11 equipment fields. Death/retirement resets discovery
with the rest of the character. The axe unlock lives separately in the
version-1 `account` Preferences blob (`AccountProgress`, explicit magic/version/
reserved word/unlock bits). `axeTier` 1 is the shop axe and 2 is Foreman's Axe;
the v12 layout and bank v8 layout remain unchanged. Startup promotes an old
claimed Deadfall reward to an account unlock, reapplies it after loading a
character, and preserves it across generation resets. In-game death/retirement
removes only character/bank keys (never the account key), resets chunk state, and
starts the new hero with axe tier 2. The camp and ordinary paybox rewards reset
per hero; the tool unlock is permanent within that local account save.
`save_export` and save-transfer packages include optional `account` bytes and
checksum them; old six-key exports/packages remain supported. Explicit full
NVS deletion or replacement of the whole simulator save also replaces account
state. Runtime cache stays eight.
`tests/test_logging_camp_runtime.cpp`, included in `tests/test_simulator.py`,
checks actual autonomous walking/combat/recovery, low-HP/return-home priorities,
full-inventory claims, no repeat rewards, eviction, and saved startup. Its
combat fixture now uses level 5, short sword, wooden shield, basic cloth and
one potion rather than a level-15 character; restore/death/new-generation
processes verify the soulbound tool and renewed guardian.
`tools/render_logging_camp.py` runs that host scenario in temporary NVS and
exports `previews/deadfall_yard.png`; it never accesses the device. It overlays
simulator text with a host font, so typography is illustrative rather than an
exact hardware font capture.

Gathering cadence and transient-effect lifetimes live in `src/gathering.h`.
Shop/Foreman/Stonebloom swing delays are 850/720/650 ms; Stonebloom additionally
retains its one-hit reduction. Tool upgrades do not bypass tree levels or
change yields/XP. Chopping records an impact event, shakes the trunk, sends
deterministic wood chips outward, and rotates the original indexed canopy
around its foot for 650 ms over the stump. Gameplay felling/yields remain
immediate, so this presentation does not delay log drops. Axe art rotates
around its authored grip and the foreman tool uses a distinct palette.
Successful outdoor/cave foraging shows a compressed reaching pose and leaf
motes with a 360 ms automatic pause; manual input, nearby combat, and low HP
override that pause. Runestone strikes add deterministic sparks/fragments.
Effects consume no gameplay random numbers, use bounded transient state, and
clear on map/interior changes and death. The renderer invalidates stationary
effect frames at 40 ms intervals; transformed sampling is integer-based after
one sin/cos calculation per layer. Host tests are not ESP32 timing evidence.
`tests/test_gathering_runtime.cpp` exercises real gathering, cadence, visible
frame changes, RNG isolation and interruption. `tools/render_gathering.py`
exports GIFs/contact sheet under `previews/gathering/` using those C++ frames.

Autonomous challenge travel is inferred from the loaded chunk on startup and is
otherwise runtime-only. Successful fights, harvesting,
and higher-tier tree felling build confidence. Once healthy and confident, the
hero may take the north road to Oldwood for stronger targets; combat training
may continue east into Waystone Grove. During an expedition, combat target
choice favors the highest-level living enemy, while Woodcutting retains its
highest unlocked tree preference. Damage of at least one third of maximum HP
ends the expedition and starts a five-minute caution period. A completed return
home clears accumulated confidence and pauses new challenge starts for ten
minutes, so local training resumes before the next expedition. This is learned
hesitation rather than boss gating: the hero may try the same challenge later.
Enemy levels are fixed by encounter position and biome tier; they do not follow
the hero's combat skills. Each ordinary biome ring adds five levels, while
authored zone maps can specify smaller per-encounter steps for a gentler border.
The rare cave bear is always level 18.
The home camp has four level-1 chickens as the opening combat loop. Chickens
never engage first, have 3 HP, and only make a one-damage peck with 10%
accuracy after being attacked; combat levels 1-3 prefer this flock over rats.
Two nearby apple trees yield two apples apiece, show a fruitless state after
harvest, and regrow on the outdoor forage timer. A hero carrying fewer than
three apples gathers from them before choosing another fight.
Chickens drop 2-4 feathers. At the workbench, six feathers craft a starter hat
and ten craft starter pants, awarding 12 and 20 Defence XP respectively. Both
pieces have four-direction idle/action overlays. Cloth pants replace chicken
pants until leather pants drop; the leather cap replaces the feather hat.
Outdoor gathering value follows the map tier. Home forage nodes yield one item,
tier-1 nodes yield two, and diagonal boss/rare chunks add one more. Tree felling
uses the same location bonus for logs and XP. Gathering-focused expeditions
continue from Oldwood into Waystone Grove to seek its richer corner growth.
The home wizard occupies the nearest accessible authored tree to camp (currently
189,262; doorstep 189,284), marked by a lit hollow and WIZARD sign. That tree is
excluded from woodcutting. Healthy autonomous heroes visit after obtaining basic
chest armor and a shield, keeping 45g for essentials. Mend costs 100g, Fireblast
200g; woodland balm costs 5g, ember dust 8g. Below three materials the hero buys
up to ten, subject to the reserve. Lessons do not include free materials. Visits
happen at home or locally in T3, with 1.5s between transactions. T3 wizards use
the nearest walkable authored tree to the local spawn, with the same prices,
reserve and stock targets; their trees are protected from chopping. The selected
tree cache follows the selected map rather than retaining the home tree index.
The existing chunk-local imp shop remains available on the T3 approach and farms
(road imp), while Mossgate retains its Wayfarer Inn and shared supply counter.
These local transactions never change chunk coordinates or require a home trip.

T3 chunks host three Mossgate hens and one aggressive rooster beside the local
crafting/bank pad. All have 12 HP and respawn after 12 seconds. Hens drop 12–20
feathers; the rooster drops 20–28, engages within 48px, chases at 26px/s, and
returns to its flock when the hero leaves its 80px leash. Its peck has 65%
accuracy and 2 base damage. Town sanctuary still excludes wild encounters;
only an engaged rooster can be auto-targeted within it. Home chickens retain
level 1 / 3 HP, passive behavior, and 2–4 feather drops. Save layouts unchanged.

Town residents now use dedicated four-direction villager sprites with a small
walking bob, retaining their source-authored collision-aware patrols. This
removes the previous walk pose indexing beyond the two-entry hero pose table.
Wizard vendors have a source-backed timber storefront beneath their existing
protected tree. The shop remains open-fronted and uses the existing trade
approach and collision geometry. Mirrored birds use their actual selected
species art rather than the home chicken sprite.

Built-in imagegen source and exact prompt: `source/frontier/town_life_source.png`
and `town_life_generation_prompt.json`. Authored pixel cuts/sizes/pivots are in
`town_life.json`. Regenerate with `python3 tools/prepare_town_life_assets.py`,
then `python3 tools/generate_woodland_header.py`. The beginner asset preparation
also runs the town pass so it cannot overwrite the new hen with the old recolor.
Preview: `assets/woodland/previews/frontier/town_life_4x.png`.


Both spells work with every weapon/style and without basic-attack runes. Mend
uses one balm, heals 4 HP at <=50% health with at least 4 HP missing, and has a
25s cooldown. Both casts consume materials on commitment, resolve after a visible
wind-up, suppress normal attacks, and pause autonomous travel briefly (manual
movement remains available). Mend resolves after 280ms and pauses auto movement
for 650ms. Fireblast charges for 440ms, travels for 200ms, then resolves at the
chosen ground position; auto movement resumes after 820ms. Normal enemies keep
acting during casts. No spell overlaps a previous cast's recovery. Map/interior
transitions cancel pending casts and clear patches without refunding materials.
Fireblast uses one dust, has 56px range and a 12s cooldown, and
avoids single targets below 5 HP. Its 22px-radius impact deals 2 damage, followed
by three 1-damage pulses over three seconds at the fixed impact location. Only
the primary target and already engaged enemies are affected; leaving the area
stops subsequent damage. One bounded patch is active at a time. Spell damage
shares normal kill/loot/respawn handling and grants Magic XP. Mend grants 8 Magic
XP. At 30% per harvest/kill, learned-spell material finds come from woodland
herbs (balm), runestones and cave imps/rune keepers (dust).
The character's separate 99-per-material pouch appears in Inventory and persists
in save v13 with learned spell bits. It does not consume ordinary bag slots and
cannot be banked or sold; bank v8 is unchanged. Death clears knowledge, materials,
and cooldowns. Travel clears the visual effects and ground patch, retaining spell
cooldowns; cooldowns are runtime-only across restarts. Native-sized effects use deterministic
rune circles, converging motes, a planted/sheathed hero pose, release recoil,
Mend's rising green/gold helix, and Fireblast's projectile, impact ring/sparks,
160ms one-pixel camera shake, and irregular ground flames. Scorch/runes draw
beneath actors; cast/projectile/flame effects draw above them. Rendering never
consumes gameplay RNG. `tools/render_spells.py` builds the shared C++ renderer
harness and exports walk/attack/Mend/Fireblast GIFs for all four facings plus
contact sheets under `previews/spells/`; run with `.venv-companion/bin/python`.
`wizard_purchase`,
`spell_cast`, `spell_release`, `spell_damage`, `spell_material_found`, and `spell_state` telemetry
support economy inspection. Host integration coverage is in
`tests/test_spells_runtime.cpp`, included in `tests/test_simulator.py`.

Moss rune stones are renewable Magic-training nodes and remain visible while
depleted. Mining one takes three free magic blasts, awards 8 Magic XP per blast,
and yields low-tier runestone material based on the chunk's resource yield. One
runestone crafts one basic rune, and every magic attack consumes exactly one
rune. Crafting is physical: every chunk has a workbench beside the central bank
chest, the hero walks there, crafts up to ten runes, and gains 2 Magic XP per
rune. Runes are no longer created during an attack. With neither resource available, the hero
seeks a rune stone while safe and cannot cast at enemies. The ordinary encounter
nearest a rune stone has a 20% chance per spawn to become a teal-lit rune keeper,
two levels stronger than that encounter and carrying 2-4 ready-to-cast runes.
If magic runs dry during a fight, a healthy hero switches to a supplied bow or
melee; below 55% HP the hero breaks away and recovers instead.
The Gloam Tunnels contain six fixed-level cavern imps spread across successive
rooms. Each imp has a 35% cloth drop roll and can drop a chest or pants piece.
Levels 4-5 drop homespun tier 1, levels 6-8 woven tier 2, and levels 9+ enchanted
tier 3. The best equipped piece in each slot reduces enemy accuracy and damage;
lower and duplicate pieces remain ordinary bankable equipment. Equipped cloth
renders as separate chest and pants layers over the base hero for every facing
and idle/action pose, beneath held weapons and front-facing shields. The base
hero wears only a small loincloth and boots, so a new level-1 hero visibly
starts without armor and each equipped cloth slot supplies its own garment.

Run `./.venv-companion/bin/python tools/render_equipment.py` to regenerate
`assets/woodland/previews/equipment/{armor,weapons,shields,loadouts}.png`.
The host exporter calls `heroPose`, `equippedWeaponAsset`, and `drawPlayer`
directly, using generated indexed art and the runtime RGB565 palette. It does
not call setup, access saves, or connect to hardware. Sheets cover all current
cloth/chicken pieces, shop/rare held items, four facings, both poses, and full
melee loadouts, plus a labeled preview of the staged Ivory Goreblade asset
(this does not make that item obtainable/equippable in gameplay).
`equipment_attachments.json` is the authoritative source for painted item grips,
hand/forearm anchors per facing and pose, and mirroring. Header generation
requires a grip for every equipment asset; runtime aligns the reflected grip
to the selected hand rather than aligning the inventory sprite pivot.
North/east weapons point outward to the right and south/west to the left.
The companion reads the same attachment source, including chicken armor and
cloth-over-chicken pants precedence. `tests/test_equipment_rendering.py` compares
all 352 rendered views pixel-for-pixel between the companion and C++ renderer,
and checks grip coverage/opacity. The original contact sheets are retained in
`previews/equipment/before/` for visual comparison.
Chicken overlay preparation now uses native head/cloth-leg silhouettes with
palette-locked cap/comb and feather shading; inventory icons stay separate.
Cloth tiers retain their existing color progression. No save layouts change.

Outdoor roads increase the hero's actual movement speed by 50%. Navigation uses
matching time costs (road 2, off-road 3), so road use follows estimated arrival
time rather than a separate road-seeking rule.
Generated asset IDs are 16-bit throughout the renderer, world props, cave props,
inventory icons, and equipment tables. The asset pack can therefore grow past
255 entries without collapsing future armor into shared sprites.
If collision rounding produces zero movement for 1.8 seconds, the navigation
watchdog recenters the hero in the nearest validated open cell and rebuilds the
route.
Foraging keeps its chosen node until it is harvested or navigation rejects it;
rejected nodes are skipped briefly before becoming eligible again. Chunk
transitions place the hero 12 pixels inside the destination so an arrival cannot
immediately retrigger the exit behind it.

T0 retains three banks at home `(288,284)`, the southern circuit `(560,690)`,
and the east spur `(560,210)`, with no two visible in one device viewport.
The T1 district layer supplies its own four-stop tables as described above. Trees leave the road spines and interaction pads open.
Small forage nodes use a southern approach; navigation checks turns for trunk
corner clipping and tolerates 0.01-pixel rounding at rectangular and elliptical
collision boundaries.
The western runestone and corner-arena stones have open mining approaches.
Cave geometry is authored as eleven irregular chamber polygons joined by
passages at least two tiles wide in `gloam_tunnels_layout.json`. The builder
rejects decorations in connecting passage cells. Damp grotto and cracked mineral
floor treatments are authored as broad patches; generated `caveFloorVariants`
is used by runtime rendering, the companion, and the preview. The 31 decorative props stay
nonblocking, matching existing cave behavior. Resource counts remain 12 mushroom
nodes / 10 flint nodes, grouped around chamber edges; fixed imp/bear positions,
levels, entrance `(376,744)`, and cellar ladder `(104,88)` stay unchanged.
`tests/test_cave.cpp` checks every floor tile connects to the entrance and walks
all resources from the entrance through the cellar ladder, plus every imp room
and the bear den. `gloam_tunnels_comparison.png` compares the new cave with the
captured pre-redesign overview `gloam_tunnels_before.png`.

`assets/woodland/maps/woodland_field.json` is the editable field foundation.
Fence and fallen-log directions use the original east-west sprites plus
mirrored and two diagonal ground orientations. The diagonal fence art keeps
its posts upright; it is not a rotated billboard. Source art and built-in
imagegen prompts are in `assets/woodland/source/*_upright_source.png` and
`woodland_prop_orientations.prompts.json`. Run
`python3 tools/prepare_woodland_prop_variants.py` after editing those sources;
it palette-locks six added sprites and emits independent ground collision
ellipses, mirrored pivots, indexed bytes, and a direction contact sheet.
`home_settlement.json` places returning fence sections at the chicken run;
`tier1_districts.json` gives the logging-yard boundary and fallen timber
deliberate directions. T2 inherits those source-map placements before its
normal route-clearance pass. Regenerate home, T1, T2, then the header/previews
after changing placement. Props remain at 301 stable slots per map, and save
formats are unaffected. `tests/test_woodland_prop_variants.py` protects asset
exports/placement and `tests/test_world_layout.cpp` checks actual walk access.
`home_settlement.json` supplies T0-only clearing polygons, worn paths, road
changes, and prop overrides, applied by `tools/dress_home_settlement.py`.
The home yard clears the workbench footprint, frames the orchard/flock with
open broken-fence runs, and shifts trees into groves north/east of the cabin.
All prop IDs/slots, encounters, facilities, quiet zones, and the outer 64 pixels
remain stable. Unauthored chunks now select generated `woodland_field` tables
without home dressing, keeping default tier scaling. Tier-1/T2 builders use the
same field foundation, so the new settlement does not repeat around the ring.
Current save layouts are character v16 / bank v14 (see frontier art pass below).

After editing the field foundation or home dressing, regenerate in this order:

```sh
python3 tools/tidy_world_layout.py
python3 tools/build_zone1_maps.py
python3 tools/build_tier2_maps.py
python3 tools/generate_woodland_header.py
./.venv-companion/bin/python tools/build_cave_map.py # when changing cave source
./.venv-companion/bin/python tools/render_woodland_map.py --all
```

`tidy_world_layout.py` builds home JSON, tile binary, Tiled props/ground,
and collisions from the field foundation plus the settlement overlay. The
legacy expansion script is historical authoring input; it does not update the
field foundation. `--all` renders every authored surface and a separate cave panel to
`assets/woodland/previews/world_atlas.png`. Runtime banks, workbench, and cave
mouth are included. Unauthored chunks share the tested field fallback geometry.
`tests/test_world_layout.cpp` checks all authored maps plus fallback road
clearance, border alignment, resource/facility access, and bank separation; it
also runs through `tests/test_simulator.py`. `python3 tests/test_home_settlement.py`
protects home-only dressing, unchanged border geometry, and stable entity slots.
`--all` also produces `home_settlement_comparison.png`, `tier1_ring.png`, and
`tier1_comparison.png` at matching before/after scales. `tier1_before.png` is
the captured pre-district ring baseline. This slice is built and host-tested; no firmware has been uploaded.

Render previews with:

```sh
./.venv-companion/bin/python tools/render_woodland_map.py --map oldwood_approach
./.venv-companion/bin/python tools/render_woodland_map.py --map waystone_grove
# The renderer accepts each of the other six tier-1 map names as well.
```

## Build And Tests

Build firmware:

```sh
pio run -e m5stack-sticks3
```

Core tests:

```sh
g++ -std=c++17 -Wall -Wextra tests/test_bank.cpp -o /tmp/test_bank && /tmp/test_bank
g++ -std=c++17 -Wall -Wextra tests/test_cave.cpp -o /tmp/test_cave && /tmp/test_cave
g++ -std=c++17 -Wall -Wextra tests/test_world.cpp -o /tmp/test_world && /tmp/test_world
g++ -std=c++17 -Wall -Wextra tests/test_chunks.cpp -o /tmp/test_chunks && /tmp/test_chunks
g++ -std=c++17 -Wall -Wextra tests/test_zone1.cpp -o /tmp/test_zone1 && /tmp/test_zone1
g++ -std=c++17 -Wall -Wextra tests/test_challenge.cpp -o /tmp/test_challenge && /tmp/test_challenge
g++ -std=c++17 -Wall -Wextra tests/test_rare_weapons.cpp -o /tmp/test_rare_weapons && /tmp/test_rare_weapons
g++ -std=c++17 -Wall -Wextra tests/test_rune_enemy.cpp -o /tmp/test_rune_enemy && /tmp/test_rune_enemy
python3 tests/test_save_migration.py
python3 tests/test_simulator.py
./.venv-companion/bin/python tests/test_companion.py
./.venv-companion/bin/python tests/test_world_builder.py
./.venv-companion/bin/python tests/test_serial_logger.py
```

Run the desktop simulator:

```sh
./.venv-companion/bin/python tools/sim_device.py
```

Use **Reset Hero to Level 1** in the simulator toolbar, or press
`Ctrl+Shift+R`, to erase only the simulator save and restart from zero.

Night art is authored as exact native pixel rows in
`assets/woodland/source/night_lights.json`, reusing the existing 64-color palette.
Run `.venv-companion/bin/python tools/prepare_night_assets.py`, then
`python3 tools/generate_woodland_header.py`. The export appends 16 asset IDs;
existing assets, item IDs, map slots, save layouts are unchanged. Torch hand occupancy changes combat equipment availability.
`.venv-companion/bin/python tests/test_night_assets.py` checks source/indexed/PNG
round trips, pivots, transparency and distinct animation frames.
`tools/render_night.py` captures the shared C++ renderer into
`previews/night/` (day/dusk/night, four torch facings, camp, shop, cave, spell).
Lighting uses at most six visible screen-local sources, squared-distance falloff,
and no allocations or random draws; hardware frame timing remains unmeasured.
Resting at the fire now stows weapon/shield visuals and compresses the layered
hero into a relaxed pose, with a 4.8-second one-pixel breathing cycle. Movement,
a nearby engaged enemy, or casting immediately overrides the pose. A torch still
occupies the off hand while resting. Dusk/dawn receive a gentle warm tint, and the
torch glow eases in below the equip threshold without delaying hand restrictions.
Native flame cadence is source-authored in `night_lights.json`: torch 180ms,
lantern 300ms, campfire 240ms; the exporter writes manifest timings and the header
generator emits matching constants. The fire has two faint smoke wisps and sparse
embers. Its final eight seconds fade toward coals when no refuel is available,
followed by five seconds of visual-only afterglow. This never extends fuel or
healing timers. A stocked seated hero keeps steady light through automatic refuels.
`render_night.py` also exports `cycle_timelapse.gif`, `camp_evening.gif`,
`camp_coals.gif`, and `torch_walk.gif`. The timelapse samples the world clock faster
than animation time for visual review; it is not an autonomous gameplay run.

`tools/run_night_scenarios.cpp` runs actual `setup()`/`loop()` at 33ms steps,
without screen-file I/O or duplicated game rules. Compile with `g++ -std=c++17 -O2`;
arguments are a fresh output directory, `camp|low_fuel|torch|fresh`, and a seed.
It refuses existing scenario saves. Temporary simulator NVS stays outside the
repository; JSON summaries and minute/transition traces are copied under
`previews/night/runs/`. The current four checks total 78 simulated minutes with
zero deaths: the supplied camp case rested 180s and burned three logs, the
low-fuel case rested 60s then sheltered with the imp, and the torch case bought
one torch and respected light/hand transitions. The fresh seed-2 run covered two
full 24-minute cycles and spent only 24s by the fire: torch ownership continues
to permit nighttime adventuring, so night is not a mandatory camp break.

## Refactoring Direction

Refactor incrementally. Keep the device and simulator executing the same game
logic; do not fork mechanics into a second simulator implementation.

1. Extract save blob definitions, validation, and migration into a persistence
   module. Preserve byte-compatible v1-v9 migration tests and simulator NVS
   round trips.
2. Extract pure combat/entity rules next; keep runtime scheduling and rendering
   in `main.cpp` until ownership is clear.
3. Extract goal arbitration/activity routing behind an explicit context only
   after the persistence and combat seams are tested.
4. Extract rendering last; keep the 135x240 framebuffer output stable for the
   host simulator and the physical screen.

Do not combine a broad `main.cpp` rewrite with new chunk or save behavior. Each
slice should have a focused test and preserve the firmware build.

### Live world / remote training — 2026-11-30 (not uploaded)

Overlays no longer pause gameplay: menu/inventory/skills allow AI, enemies and
vitals to advance. Manual controls remain routed to the overlay. Bank customers
stay at the counter while the world advances. Same-map background runtime swaps
preserve controlled-hero overlay flags and selection.

`src/remote_training.h` adds transient 16-byte per-hero arithmetic accounting.
Distant living heroes repeat ten-game-minute practice batches using their current
preferred skill, with partial settlement at checkpoints and activation/visibility.
Initial rates: 60 XP/game minute, 90 for axe tier >=2 woodcutting, no woodcutting
without an axe. Practice grants only selected-skill XP, no loot/HP XP/damage/world
changes. Exact fractional credit survives repeated settlements in RAM. Powered-off
time is not awarded. Existing XP fields persist rewards; no NVS layout changes.
Routine checkpoints now run every 60 wall-clock seconds; saveSoon is coalesced.
Explicit lifecycle/switch saves and SD chunk eviction snapshots remain immediate.

Four heroes remain the baseline. Automatic rotation and roster expansion are not
yet implemented. Hero count currently also sizes nav flag caches, bank slots,
legacy migration structs and fixed UI rows, so expansion needs a separate migration
and cache/UI pass rather than increasing HERO_COUNT. The new runtime test prints
per-hero RAM sizes; host timing is not evidence of hardware frame rate.

Validation: `g++ -std=c++17 -O2 tests/test_live_world_runtime.cpp -o /tmp/test_live_world`
then `/tmp/test_live_world`; menu, Cardputer chunk-runtime and save-migration suites,
and wrapper PlatformIO firmware build. Not flashed.

Upload update (2026-11-30 17:15 local): live-world, remote-training, checkpoint and menu/footer changes uploaded successfully via PlatformIO on /dev/ttyACM0. All flash hashes verified; existing NVS region was not erased. Recorder restarted and connected, but no application boot/performance output appeared during the following 15 seconds. Hardware runtime confirmation remains pending; power-cycle without G0 if the display remains blank.

Bow/runestone follow-up (2026-11-30, not flashed): bow presentation now uses real milliseconds, with 260 ms draw, 300 ms flight and 650 ms impact. Larger 12-pixel flight arrows and 9-pixel embedded shafts improve readability. Accelerated attacks keep combat/ammo timing unchanged, but let an existing visual finish instead of restarting it; presentation may represent several rapid attacks. Rune mining no longer draws a hero-to-node beam: a local 200-game-ms sparkle is accepted only when its deadline is within 200 ms, rejecting stale future deadlines restored from earlier game clocks. Bow host tests cover accelerated attack visual retention, render invalidation with separate wall/game clocks, and stale/wrapped rune-effect deadlines. Both host profiles and firmware build pass; previews regenerated with updated phase labels.

Shadow follow-up (2026-12-01, not flashed): the ordinary shadow encounter appears
only during the full night phase and otherwise uses its normal enemy form. Shadows
retreat from lit torches, burning campfires, cabin and bank lanterns, and lit town
lamps; they cannot attack into those light areas. Other humanoid enemies remain
unchanged. `tests/test_shadow_runtime.cpp` covers phase changes and light behavior.

Inn handoff (2026-12-01, not flashed): overnight stays no longer advance the sky
clock. After the meal, the resting hero remains at the inn until daylight while
control switches to a living, awake hero if available; manual input can interrupt
rest. Per-hero inn timers prevent background visits from colliding. No save layout
changes; `tests/test_inn_runtime.cpp` covers clock, selection, rest and wake-up.

