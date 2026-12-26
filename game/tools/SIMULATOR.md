# Cardputer Simulator

Run the simulator from the repository root with the companion virtual
environment:

```sh
./.venv-companion/bin/python tools/sim_device.py
```

The launcher compiles a host executable from `src/main.cpp` and the simulator
M5 platform shim. It calls the firmware's real `setup()` and `loop()`, renders
the device-sized 135x240 framebuffer, and writes the firmware telemetry stream
to a raw JSONL pane. The simulator starts minimized and continues running;
restore it from the taskbar when the gameplay view is needed. The game state is stored in a simulator-only Preferences
file under the operating system's application-data directory; it never uses or
modifies the connected device's NVS. The live chunk overview shows the current
chunk, biome ring, and diagonal `*` boss/rare sites.

Use the on-screen A and B buttons, WASD/arrow keys, or hold the movement
controls. A taps to inspect and a long press opens the menu; B suggests the next
skill. The X/Y sliders feed the firmware's IMU input while Tilt is enabled in
the game menu. Speed and pause controls are available in the toolbar. **Reset
Hero to Level 1** (or `Ctrl+Shift+R`) erases the simulator hero, inventory,
equipment, bank, map progress, and local account unlocks, then restarts with
a fresh level-1 hero. This is a complete simulator-save erase. In-game death
and retirement instead retain the soulbound Foreman's Axe unlock.
The default 96x turbo setting executes ordinary 33 ms firmware steps inside
each display frame, preserving movement/combat timing and complete event logs.
At speeds above 8x, bulky state snapshots are sampled about four times per
wall-clock second while decisions, combat, XP, drops, travel, and other events
remain lossless. The 32x option is useful when the 96x screen changes too
quickly to watch. Use 1x when judging animation pacing.

`equipment_change` is emitted for each runtime gear transition, with the slot,
old/new item IDs and names, and the source (such as `loot_pickup`,
`manual_inventory`, or `bank_upgrade`). `drop` records ground loot spawns;
`drop_expired`, `pickup`, `surplus_sale`, and `bank_deposit` describe its later
handling. There is currently no voluntary inventory-discard action or
discard event.

Telemetry records include the context needed to reconstruct autonomous play.
Environment snapshots include the day phase, light level, cycle offset, torch
ownership, and whether the hero must seek shelter. The cycle advances in game
time, so speed controls accelerate it along with movement and combat.
Decision events carry health, position, chunk, inventory load, and target
details, plus the active hero, preferred skill, and challenge journey. A
`path_plan` follows each changed decision with the navigation grid cells,
weighted route cost, first waypoint, and an explicit reachability result.
Enemy decisions identify whether the hero picked the nearest target, the
highest-level challenge target, or an enemy already in attack range.
`path_failure`, `stuck`, and `path_recovery` distinguish disconnected goals
from movement that stops making progress. Batch summaries aggregate time spent
by goal/reason/skill/journey/selection rule and count reachable plans, failures, stalls, and
recoveries. These are observation-only additions; autonomous behavior is
unchanged. Combat events identify the enemy and report health, accuracy, damage,
armor, distance, and remaining arrows or runes. Snapshots include carried and
banked item counts, all resource totals, equipped cloth and chicken armor, all
surface enemies including chickens, cave enemies, and named ground drops with
expiry and respawn timers. Event names and existing fields remain stable so
older JSONL readers can ignore the additional fields.

For focused autonomous combat observation, press **C** or use **Combat focus**.
This simulator-only control holds Attack training for one simulated hour; at
96x that is 37.5 seconds of wall-clock time. It does not change the save format
or physical-firmware controls.
Reset Hero clears only the simulator's local Preferences. It never erases the
connected Cardputer.

The firmware's **Field Controls > Test speed** setting cycles between 1x and
4x on both the Stick and simulator. It advances complete gameplay steps and
resets to 1x at startup. The simulator toolbar remains the preferred control
for PC speedruns because it offers speeds through 96x.

## Independent Death Runs

From the game repository, run 50 independent seeded worlds with:

```sh
python3 tools/simulator/run_batch.py logs/death-batch --runs 50 --frames 10000 --speed 96 --seed 1
```

The output directory must not already exist. Each run stops after the first
hero death or the frame limit, whichever comes first. The limit counts simulator
display frames, not individual game ticks: at 96x, 10,000 frames cover at most
about 8.8 game hours. A hero surviving the limit is reported as `frame_limit`,
not as a death. Each numbered directory has isolated simulator NVS, SD data and
`telemetry.jsonl`; `summary.json` records seeds, stop reasons and death records.
The summary is updated after every completed run. The inn may change the focused
hero, so a run ends at the first death in that world, not necessarily the original
hero. The host simulator uses a larger telemetry queue for accelerated snapshots;
this does not change the physical device's queue. These are host results, not
hardware performance measurements.

## Chunk World

The current 48x48 overworld is chunk `(0,0)`. Other chunks use signed
`(chunkX, chunkY)` coordinates. Their biome tier is the Chebyshev ring:
`max(abs(chunkX), abs(chunkY))`. This keeps all chunks on a ring at the same
challenge tier while allowing loops around that tier. The four diagonal
coordinates `(±tier, ±tier)` on each nonzero ring are marked as boss/rare sites.

Crossing one of the four existing road mouths moves to the adjacent chunk and
arrives at its paired opposite-edge road. The character save is version 13. Explicit legacy layouts migrate versions
1-12; pre-chunk saves start in `(0,0)`, v12 adds Deadfall Yard discovery
flags, and v13 adds spell knowledge and the material pouch. The game keeps recent chunk-local trees,
forage nodes, enemies, dropped items, and campfire state in an eight-chunk RAM
cache. The player's current chunk coordinate and discovery flags persist across
reboot; older chunk-local state can reset after reboot or cache eviction.

Chunks outside the first ring reuse the existing overworld template. All eight
tier-1 coordinates have dedicated layouts and fixed encounter bonuses. Their
center-facing edges remain familiar, and the four diagonal chunks contain
boss/rare clearings. Successful training builds an appetite for challenge, so
the autonomous hero can travel north into Oldwood and may continue east to the
Grove during combat training. A hit worth at least one third of maximum HP
sends him home and delays another challenge attempt for five minutes.
Loading a save in either zone-one map restores the matching expedition intent.
Enemy levels are fixed by encounter and location. Ordinary biome rings add five
levels, authored zone maps use explicit bonuses, and the cave bear is level 18.
Outdoor forage nodes yield one item at home, two in tier 1, and three in a
tier-1 corner room. Trees receive the same location bonus to their log roll.
Foraging and Woodcutting expeditions continue into Waystone Grove for that
richer gathering area.
Road tiles move the hero 50% faster. Navigation compares matching travel-time
costs, so it chooses a road only when the speed gain repays the detour.
Foraging commits to one node until it is collected or the navigation watchdog
rejects it, and transition arrivals are inset to prevent doorway bouncing.

## Save Transfer

The simulator can import an exported device package with **Load save package**.
To request a read-only export from a Cardputer running firmware with the save
transfer command, use **Export from Cardputer and load**, or run:

```sh
./.venv-companion/bin/python tools/simulator/save_transfer.py export \
  --port /dev/ttyACM0 --output idleatom-device-save.json
```

The exporter sends `v` over USB serial and saves the exact `save`, `bank`,
`packed`, `bankcredit`, `activity`, `generation`, and `account` Preferences bytes
in a SHA-256-checked package. The account blob carries soulbound unlocks;
older six-key packages remain supported. In-game character resets preserve
the account key instead of clearing the whole Preferences namespace.
Close the serial logger first if it owns the port. An
existing logger archive containing a `save_export` event can also be converted:

```sh
./.venv-companion/bin/python tools/simulator/save_transfer.py from-log \
  logs/hero/session.jsonl --output idleatom-device-save.json
```

The simulator models buttons, serial movement commands, virtual time, game
rendering primitives, accelerometer input, and persistent Preferences. It does
not emulate ESP32 radio or CPU timing; gameplay decisions and progression still
run through the firmware source.

Run the simulator smoke and save round-trip tests with:

```sh
python3 tests/test_simulator.py
```

Analyze an autonomous economy run from its telemetry file with:

```sh
./.venv-companion/bin/python tools/analyze_economy.py /tmp/run/telemetry.jsonl
```

The report includes gold at simulated-hour checkpoints, gear purchases, skill
levels, and the first two-hour stretch with no desired purchase. Firewood can
still be bought after gear progression is complete.

Wizard purchases are reported separately as `wizard_spent`, with lesson/material
transactions listed alongside gear purchases. The sustained-zero-purchase metric
continues to describe gear only. Spell knowledge and pouch counts are emitted as
`spell_state`; `spell_cast` and `spell_damage` record actual usage.

Night art previews: run `.venv-companion/bin/python tools/render_night.py` for
`previews/night/contact.png` and native-rendered GIFs. A lit torch occupies the
off hand: shields lose their bonus and bows switch to one-handed melee until
the torch can be stowed. Telemetry includes `torch_in_hand` and `active_shield`.

For continuous visual review, `render_night.py` also exports a dusk-to-dawn
time-lapse, a longer quiet campfire loop, a last-log/ember fade, and a torch walk.
The time-lapse advances the environment clock faster than flame animation.
Autonomous run evidence is separate in `previews/night/runs/summary.json`.
`tools/run_night_scenarios.cpp` runs the real loop for 10-minute camp, low-fuel,
and torch fixtures, or 48 minutes for a fresh hero; compile with C++17 and use a
fresh temporary output directory so device or existing simulator saves are untouched.

## Graveyard session capture

Run a repeatable staged visit with the real firmware `setup()` / `loop()`,
Cardputer key adapter, SD artwork, and isolated saves:

```sh
./.venv-companion/bin/python tools/capture_graveyard_session.py logs/graveyard-capture --seed 49 --auto-after-ms 65000
```

The output directory must be new. Requires g++, ffmpeg and the companion's
PySide6 environment. The harness copies `sdcard/hollowroad/equipment.pak` into its
own SD directory; it never accesses a physical device or existing simulator save.
It stages a level-20 hero with a torch, modest equipment and supplies just inside
the gate, 15 seconds before night. The hero deliberately waits through the warning,
walks east/south using actual key inputs, then switches to autonomous control.
`--auto-after-ms` defaults to 36000; 65000 permits a longer reckless stay near a
grave. Spawns, combat, damage, escape decisions and the world clock remain normal.
The maximum session is 215 seconds, stopping early if the focused hero dies.

Outputs include `graveyard-session.mp4` at normal playback speed, six screenshots,
`telemetry.jsonl`, `capture.jsonl`, `text-frames.jsonl`, `summary.json`, and isolated
NVS/SD files. Frames are sampled every 99 ms; the capture uses the same Qt text
painting as the simulator GUI and nearest-neighbor enlargement. It is silent.
Temporary raw RGB is removed only after successful encoding/screenshot extraction.
This is captured host gameplay, not a recording or performance test of hardware.
