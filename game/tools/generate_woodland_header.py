#!/usr/bin/env python3
"""Generate compact C++ tables from the Woodland Expansion indexed exports."""

from __future__ import annotations

import json
import re
import struct
import zlib
from pathlib import Path

from world_builder_data import PROP_SLOT_CAPACITY
from landscape import compose as compose_landscape, profile as landscape_profile, THEMES, building_collisions

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets" / "woodland"
INDEX = ASSETS / "rgb565" / "index.json"
PALETTE = ASSETS / "rgb565" / "palette.bin"
MAP_JSON = ASSETS / "maps" / "woodland_roads.json"
MAP_TILES = ASSETS / "maps" / "woodland_roads.tiles.bin"
COLLISIONS = ASSETS / "maps" / "collisions.json"
MANIFEST = ASSETS / "assets.json"
OUTPUT = ROOT / "src" / "woodland_assets.h"


def symbol(name: str) -> str:
    return "ASSET_" + re.sub(r"[^A-Za-z0-9]+", "_", name).upper()


def emit_bytes(output, name: str, values: bytes, width: int = 16) -> None:
    output.write(f"static const uint8_t {name}[{len(values)}] = {{\n")
    for offset in range(0, len(values), width):
        line = ", ".join(f"0x{value:02x}" for value in values[offset : offset + width])
        output.write(f"    {line},\n")
    output.write("};\n\n")


def emit_u16(output, name: str, values: list[int], width: int = 12) -> None:
    output.write(f"static const uint16_t {name}[{len(values)}] = {{\n")
    for offset in range(0, len(values), width):
        line = ", ".join(f"0x{value:04x}" for value in values[offset : offset + width])
        output.write(f"    {line},\n")
    output.write("};\n\n")


def emit_world_props(output, name, objects):
    if len(objects) > PROP_SLOT_CAPACITY:
        raise ValueError(f"{name}: exceeds {PROP_SLOT_CAPACITY} runtime prop slots")
    output.write(f"static const WorldProp {name}[{PROP_SLOT_CAPACITY}] = {{\n")
    for index, obj in enumerate(objects):
        if obj.get("id") != f"prop_{index:03d}":
            raise ValueError(f"{name}: prop IDs must remain contiguous and ordered")
        if obj.get("disabled"):
            output.write("    {WORLD_PROP_DISABLED, 65535, 65535},\n")
        else:
            output.write(f"    {{{symbol(obj['asset'])}, {obj['x']}, {obj['y']}}},\n")
    for _ in range(PROP_SLOT_CAPACITY - len(objects)):
        output.write("    {WORLD_PROP_DISABLED, 65535, 65535},\n")
    output.write("};\n")


def enemy_definition_ids(definitions):
    ordered = sorted(definitions.items(), key=lambda item: item[1]["runtime_id"])
    if [definition["runtime_id"] for _, definition in ordered] != list(range(len(ordered))):
        raise ValueError("enemy runtime IDs must be unique and contiguous from zero")
    for identifier, definition in ordered:
        name = definition.get("name", "")
        if not isinstance(name, str) or not name.isascii() or not name.isprintable() or not 1 <= len(name) <= 24 or '"' in name or "\\" in name:
            raise ValueError(f"{identifier}: invalid enemy display name")
        if definition.get("behavior") not in {"skirmisher", "brute"}:
            raise ValueError(f"{identifier}: unsupported enemy behavior")
        if not isinstance(definition.get("boss"), bool) or not isinstance(definition.get("rare_site_only"), bool):
            raise ValueError(f"{identifier}: invalid enemy role flags")
        if not (1 <= definition["hp_base"] <= 200 and 0 <= definition["hp_per_level"] <= 8
                and definition["hp_base"] + definition["hp_per_level"] * 30 <= 255
                and 1 <= definition["damage_base"] <= 60
                and 0 <= definition["damage_per_step"] <= 20
                and 1 <= definition["damage_step_levels"] <= 30
                and 500 <= definition["attack_interval_ms"] <= 10000):
            raise ValueError(f"{identifier}: invalid enemy combat values")
    return {identifier: definition["runtime_id"] for identifier, definition in ordered}, ordered


def emit_zone_maps(output, base, manifest, enemy_definitions):
    """Emit alternate map tables and shared firmware/simulator selection."""
    enemy_ids, ordered_enemies = enemy_definition_ids(enemy_definitions)
    bank_profiles=json.loads((ROOT / "assets/woodland/maps/frontier_districts.json").read_text())
    _bank_name,bank_profile=next((n,p) for n,p in bank_profiles.items() if "bank_building" in p)
    bx,by=bank_profile["bank_building"]["door"];cx,cy=bank_profile["chunk"]
    output.write("struct TownBankInfo { int16_t chunkX,chunkY; uint16_t doorX,doorY; };\n")
    output.write(f"static const TownBankInfo townBank = {{{cx},{cy},{bx},{by}}};\n\n")
    destination=bank_profile["destination"]
    west,north,east,south=destination["sanctuary"];ax,ay=destination["arrival"];mx,my=destination["monument_approach"]
    output.write("struct MossgateInfo { uint16_t west,north,east,south,arrivalX,arrivalY,monumentX,monumentY; };\n")
    output.write(f"static const MossgateInfo mossgate = {{{west},{north},{east},{south},{ax},{ay},{mx},{my}}};\n\n")
    residents=bank_profile["residents"]
    patrols=bank_profile.get("resident_patrols",[])
    if len(patrols)!=len(residents) or any(len(route)<2 for route in patrols):
        raise ValueError("Mossgate residents require at least two patrol waypoints each")
    offsets=[];waypoints=[]
    for route in patrols:
        offsets.append((len(waypoints),len(route)))
        for x,y in route:
            if not (west<=x<=east and north<=y<=south):
                raise ValueError("Mossgate resident patrol leaves the sanctuary")
            waypoints.append((x,y))
    output.write("struct MossgateWaypoint { uint16_t x,y; };\n")
    output.write("static const MossgateWaypoint mossgateResidentPatrols[] = {"
                 + ",".join("{%d,%d}"%(x,y) for x,y in waypoints) + "};\n")
    output.write("struct MossgateResident { uint16_t x,y; uint8_t cloth,direction,patrolStart,patrolCount; };\n")
    output.write("static const MossgateResident mossgateResidents[] = {"
                 + ",".join("{%s,%d,%d}"%(",".join(map(str,r)),start,count)
                            for r,(start,count) in zip(residents,offsets)) + "};\n\n")
    output.write("struct EnemyDefinition { const char *name; uint16_t hpBase; uint8_t hpPerLevel; "
                 "uint8_t damageBase, damagePerStep, damageStepLevels; uint16_t attackIntervalMs; "
                 "uint8_t boss, rareSiteOnly; };\n")
    output.write(f"constexpr uint16_t ENEMY_DEFINITION_COUNT = {len(ordered_enemies)};\n")
    for identifier, definition in ordered_enemies:
        output.write(f"constexpr uint8_t ENEMY_{identifier.upper()} = {definition['runtime_id']};\n")
    output.write("static const EnemyDefinition enemyDefinitions[ENEMY_DEFINITION_COUNT] = {\n")
    for identifier, definition in ordered_enemies:
        name = definition["name"].replace("\\", "\\\\").replace('"', '\\"')
        output.write(f"    {{\"{name}\", {definition['hp_base']}, {definition['hp_per_level']}, "
                     f"{definition['damage_base']}, {definition['damage_per_step']}, "
                     f"{definition['damage_step_levels']}, {definition['attack_interval_ms']}, "
                     f"{int(definition['boss'])}, {int(definition['rare_site_only'])}}}, // {identifier}\n")
    output.write("};\n\n")
    output.write("struct BankChest { uint16_t x, y; };\n"
                 "constexpr uint8_t MAX_BANK_CHEST_COUNT = 4;\n"
                 "struct BankChestList {\n"
                 "    const BankChest *data; uint8_t count;\n"
                 "    const BankChest *begin() const { return data; }\n"
                 "    const BankChest *end() const { return data + count; }\n"
                 "    const BankChest &operator[](uint8_t i) const { return data[i]; }\n"
                 "};\n")
    def emit_banks(name, world):
        chests = world.get("bank_chests", base["bank_chests"])
        if not 1 <= len(chests) <= 4 or len({tuple(p) for p in chests}) != len(chests):
            raise ValueError(f"{name}: invalid bank layout")
        output.write(f"static const BankChest {name}BankChests[] = {{"
                     + ",".join(f"{{{x},{y}}}" for x,y in chests) + "};\n")
        return len(chests)
    home_bank_count = emit_banks("base", base)
    output.write(f"static BankChestList bankChests = {{baseBankChests, {home_bank_count}}};\n")
    profiles = []
    for name in (
        "woodland_field",
        "mosswatch_hollow", "oldwood_approach", "waystone_grove",
        "rootbound_trail", "fernwater_crossing", "bramble_den",
        "sunward_path", "stonebloom_clearing",
        *json.loads((ASSETS / "maps/tier2_districts.json").read_text()),
        *json.loads((ASSETS / "maps/tier3_ring.json").read_text()),
        "hollowrest_graveyard",
    ):
        world = json.loads((ASSETS / "maps" / f"{name}.json").read_text())
        for key in ("encounter_markers", "quiet_zones"):
            if len(world[key]) != len(base[key]):
                raise ValueError(f"{name}: {key} must preserve runtime slot count")
        if len(world["objects"]) > PROP_SLOT_CAPACITY:
            raise ValueError(f"{name}: exceeds {PROP_SLOT_CAPACITY} runtime prop slots")
        for key in ("width", "height", "tile_size", "pixel_size", "quiet_zones", "spawn"):
            if world[key] != base[key]:
                raise ValueError(f"{name}: {key} must match shared world geometry")
        if len(world["tile_ids"]) != world["width"] * world["height"]:
            raise ValueError(f"{name}: invalid tile count")
        if any(tile < 0 or tile >= 24 for tile in world["tile_ids"]):
            raise ValueError(f"{name}: invalid terrain tile")
        bank_count = emit_banks(name, world)
        emit_bytes(output, name + "Tiles", bytes(world["tile_ids"]))
        scenic=compose_landscape(world,name)
        if scenic is not None:emit_bytes(output,name+"Scenery",bytes(scenic))
        emit_world_props(output, name + "Props", world["objects"])
        output.write(f"static const EncounterInfo {name}Encounters[] = {{\n")
        for e in world["encounter_markers"]:
            if e["enemy"] not in enemy_ids:
                raise ValueError(f"{name}: unknown enemy definition {e['enemy']}")
            output.write(f"    {{{e['x']}, {e['y']}, {e['activation_radius']}, "
                         f"{e['leash_radius']}, {int(enemy_definitions[e['enemy']]['boss'])}, "
                         f"{enemy_ids[e['enemy']]}}},\n")
        output.write("};\n")
        bonuses = ", ".join(str(e.get("level_bonus", 0)) for e in world["encounter_markers"])
        output.write(f"static const uint8_t {name}Bonuses[] = {{{bonuses}}};\n")
        marks = [o for o in world["objects"] if o.get("landmark") and not o.get("disabled")]
        if len(marks) != sum(bool(o.get("landmark")) and not o.get("disabled") for o in base["objects"]):
            raise ValueError("landmark count changed")
        output.write(f"static const LandmarkInfo {name}Landmarks[] = {{\n")
        for o in marks:
            output.write(f"    {{{o['x']}, {o['y']}, \"{o['landmark']}\"}},\n")
        output.write("};\n")
        output.write(f"static const WorldCollision {name}Collisions[] = {{\n")
        count = 0
        for o in world["objects"]:
            if o.get("disabled"):
                continue
            meta = manifest["assets"][o["asset"]]
            shape = meta.get("collision")
            if not shape:
                continue
            ox, oy = o["x"] - meta["pivot"][0], o["y"] - meta["pivot"][1]
            if shape["shape"] == "rect":
                x, y, w, h = shape["rect"]
                ellipse = 0
            else:
                x, y = shape["center"]
                w, h = shape["radii"]
                ellipse = 1
            output.write(f"    {{{ellipse}, {x+ox}, {y+oy}, {w}, {h}}},\n")
            count += 1
        output.write("};\n\n")
        profiles.append((name, count, world.get("chunk"), world.get("terrain_set", "woodland"), bank_count))
    tier2 = [(name,chunk) for name,_,chunk,terrain,_ in profiles if terrain=="tier2_upland"]
    emit_bytes(output,"baseScenery",bytes(compose_landscape(base,"woodland_roads")))
    output.write("static const uint8_t *worldSceneryTiles=baseScenery;\n"
                 "static const uint16_t *worldSceneryAssets=landscapeTileAssets[6];\n"
                 "static uint16_t worldScenerySeed="+str(landscape_profile("woodland_roads")["seed"])+";\n")
    output.write("struct Tier2MapInfo { int16_t x,y; const WorldProp *props; const char *name; };\n")
    output.write(f"constexpr uint8_t TIER2_MAP_COUNT = {len(tier2)};\n")
    output.write("static const Tier2MapInfo tier2Maps[TIER2_MAP_COUNT] = {\n")
    for name,(x,y) in tier2:
        output.write(f"    {{{x},{y},{name}Props,\"{name}\"}},\n")
    output.write("};\n")
    frontier = [(name,chunk) for name,_,chunk,terrain,_ in profiles if terrain.startswith("tier3_")]
    output.write(f"constexpr uint8_t FRONTIER_MAP_COUNT = {len(frontier)};\n")
    output.write("static const Tier2MapInfo frontierMaps[FRONTIER_MAP_COUNT] = {\n")
    for name,(x,y) in frontier:
        output.write(f"    {{{x},{y},{name}Props,\"{name}\"}},\n")
    output.write("};\n")
    output.write("static const char *worldZoneId = \"woodland_roads\";\n"
                 "static const char *worldZoneName = \"Woodland\";\n")
    output.write("static const uint8_t *worldTiles = baseWorldTiles;\n"
                 "static const uint16_t *worldTileAssetIds = tileAssetIds;\n"
                 "static const WorldProp *worldProps = baseWorldProps;\n"
                 "static const LandmarkInfo *landmarks = baseLandmarks;\n"
                 "static const EncounterInfo *encounters = baseEncounters;\n"
                 "static const WorldCollision *worldCollisions = baseWorldCollisions;\n"
                 "static uint16_t WORLD_COLLISION_COUNT = BASE_WORLD_COLLISION_COUNT;\n"
                 "static const uint8_t *worldEncounterBonuses = nullptr;\n\n"
                 "inline void selectWorldMap(int16_t chunkX, int16_t chunkY) {\n"
                 "    worldTiles = baseWorldTiles; worldTileAssetIds = tileAssetIds;\n"
                 "    worldSceneryTiles=baseScenery; worldSceneryAssets=landscapeTileAssets[6];\n"
                 "    worldScenerySeed="+str(landscape_profile("woodland_roads")["seed"])+";\n"
                 "    worldProps = baseWorldProps;\n"
                 "    landmarks = baseLandmarks; encounters = baseEncounters;\n"
                 "    worldCollisions = baseWorldCollisions;\n"
                 "    WORLD_COLLISION_COUNT = BASE_WORLD_COLLISION_COUNT;\n"
                 "    worldEncounterBonuses = nullptr;\n"
                 "    worldZoneId = \"woodland_roads\"; worldZoneName = \"Woodland\";\n"
                 f"    bankChests = {{baseBankChests, {home_bank_count}}};\n")
    for name, count, chunk, tier2_terrain, bank_count in profiles:
        tile_table = {"tier2_upland":"tier2TileAssetIds", "tier3_verge":"frontierVergeTileAssetIds",
                      "tier3_farms":"frontierFarmsTileAssetIds", "tier3_hamlet":"frontierHamletTileAssetIds"}.get(tier2_terrain,"tileAssetIds")
        condition = "chunkX != 0 || chunkY != 0" if chunk is None else f"chunkX == {chunk[0]} && chunkY == {chunk[1]}"
        bonuses = "nullptr" if chunk is None else f"{name}Bonuses"
        scenic=landscape_profile(name)
        scenic_select=(f"        worldSceneryTiles={name}Scenery; worldSceneryAssets=landscapeTileAssets[{THEMES.index(scenic['theme'])}]; worldScenerySeed={scenic['seed']};\n"
                       if scenic else "        worldSceneryTiles=nullptr; worldScenerySeed=0;\n")
        output.write(f"    if ({condition}) {{\n"
                     f"        worldTiles = {name}Tiles; worldTileAssetIds = {tile_table};\n"
                     f"{scenic_select}"
                     f"        worldProps = {name}Props;\n"
                     f"        landmarks = {name}Landmarks; encounters = {name}Encounters;\n"
                     f"        worldCollisions = {name}Collisions; WORLD_COLLISION_COUNT = {count};\n"
                     f"        worldEncounterBonuses = {bonuses};\n"
                     f"        worldZoneId = \"{name}\"; worldZoneName = \"{name.replace('_',' ').title()}\";\n"
                     f"        bankChests = {{{name}BankChests, {bank_count}}};\n"
                     "    }\n")
    output.write("}\n")


def main() -> None:
    from game_data import generate
    generate(ROOT)
    index = json.loads(INDEX.read_text())
    manifest = json.loads(MANIFEST.read_text())
    enemy_definitions = json.loads((ASSETS / "enemy_definitions.json").read_text())
    world = json.loads(MAP_JSON.read_text())
    collisions = json.loads(COLLISIONS.read_text())
    # Home uses a pre-authored collision list; append the new building shapes
    # alongside its composed prop list, preserving every existing shape.
    compose_landscape(world, "woodland_roads")
    collisions["shapes"].extend(building_collisions(world, manifest["assets"]))
    palette_bytes = PALETTE.read_bytes()
    if len(palette_bytes) != 64 * 2:
        raise ValueError("palette.bin must contain 64 RGB565 colors")
    palette = [palette_bytes[i] | palette_bytes[i + 1] << 8 for i in range(0, len(palette_bytes), 2)]
    asset_names = list(index["assets"])
    asset_ids = {name: i for i, name in enumerate(asset_names)}

    # Equipment grows with the catalog; keep scenery/UI resident in firmware.
    streamed = {name for name in asset_names if name.startswith(('equip_', 'item_'))
                or manifest['assets'][name].get('kind') in ('equipment', 'equipment_overlay', 'item')
                or manifest['assets'][name].get('storage') == 'sd'}
    payload = bytearray()
    locations = {}
    def fnv(data):
        value = 2166136261
        for byte in data:
            value = ((value ^ byte) * 16777619) & 0xffffffff
        return value
    for name in asset_names:
        if name not in streamed:
            continue
        data = (INDEX.parent / index['assets'][name]['file']).read_bytes()
        if len(data) > 1024 or any(c >= 64 for c in data):
            raise ValueError(f'invalid cache sprite: {name}')
        locations[name] = (16 + len(payload), fnv(data))
        payload.extend(data)
    signature = zlib.crc32(json.dumps(locations, sort_keys=True).encode() + payload)
    pack_header = struct.pack('<4sIII', b'HRAR', 1, signature, len(payload))
    pack_path = ROOT / 'sdcard/hollowroad/equipment.pak'
    pack_path.parent.mkdir(parents=True, exist_ok=True)
    pack_path.write_bytes(pack_header + payload)

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    with OUTPUT.open("w", encoding="ascii", newline="\n") as output:
        output.write("#pragma once\n\n#include <stdint.h>\n\n")
        output.write(f"constexpr uint16_t WORLD_WIDTH = {world['pixel_size'][0]};\n")
        output.write(f"constexpr uint16_t WORLD_HEIGHT = {world['pixel_size'][1]};\n")
        output.write(f"constexpr uint8_t WORLD_TILE_SIZE = {world['tile_size']};\n")
        output.write(f"constexpr uint8_t WORLD_TILE_COLUMNS = {world['width']};\n")
        output.write(f"constexpr uint8_t WORLD_TILE_ROWS = {world['height']};\n")
        output.write(f"constexpr uint16_t ASSET_COUNT = {len(asset_names)};\n\n")

        output.write("enum AssetId : uint16_t {\n")
        for name in asset_names:
            output.write(f"    {symbol(name)},\n")
        output.write("};\n\n")

        output.write("#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR) || defined(HOLLOWROAD_TEST_SD_ART)\n#define HOLLOWROAD_SD_ART 1\n#endif\n")
        output.write(f"constexpr uint32_t EQUIPMENT_PACK_SIGNATURE = {signature}u;\nconstexpr uint32_t EQUIPMENT_PACK_BYTES = {len(payload)+16}u;\n")
        for name, info in index["assets"].items():
            data = (INDEX.parent / info["file"]).read_bytes()
            expected = info["width"] * info["height"]
            if len(data) != expected or len(data) != info["bytes"]:
                raise ValueError(f"invalid payload size for {name}")
            if name in streamed:
                output.write('#ifndef HOLLOWROAD_SD_ART\n')
            emit_bytes(output, symbol(name).lower() + "_pixels", data)
            if name in streamed:
                output.write('#else\n#define '+symbol(name).lower()+'_pixels nullptr\n#endif\n')

        emit_u16(output, "worldPalette", palette)

        output.write("struct SpriteInfo { const uint8_t *pixels; uint8_t width, height, pivotX, pivotY; uint32_t offset, checksum; };\n")
        output.write("static const SpriteInfo spriteInfo[ASSET_COUNT] = {\n")
        for name, info in index["assets"].items():
            meta = manifest["assets"][name]
            width, height = info["width"], info["height"]
            pivot_x, pivot_y = meta["pivot"]
            output.write(
                f"    {{{symbol(name).lower()}_pixels, {width}, {height}, {pivot_x}, {pivot_y}, {locations.get(name, (0,0))[0]}u, {locations.get(name, (0,0))[1]}u}}, // {name}\n"
            )
        output.write("};\n\n")

        for family in ("torch", "lantern", "campfire"):
            cadence = manifest["assets"][f"night_{family}_0"]["frame_ms"]
            output.write(f"constexpr uint16_t NIGHT_{family.upper()}_FRAME_MS = {cadence};\n")
        output.write("\n")

        for stage in ("verge","farms","hamlet"):
            names=[f"tier3_{stage}_tile_{i:02}" for i in range(24)]
            output.write(f"static const uint16_t frontier{stage.title()}TileAssetIds[24] = {{")
            output.write(", ".join(symbol(name) for name in names))
            output.write("};\n")

        output.write("static const uint16_t landscapeTileAssets[8][256] = {\n")
        for theme in THEMES:
            output.write("    {"+", ".join(symbol(f"landscape_{theme}_{n:02}"+(f"_v{v}" if v else "")) for v in range(4) for n in range(64))+"},\n")
        output.write("};\n")
        tile_ids = MAP_TILES.read_bytes()
        camp = json.loads((ASSETS / "maps/logging_camp.json").read_text())
        output.write("struct LoggingCampInfo { int16_t chunkX, chunkY; uint8_t encounter; int16_t signX, signY, cacheX, cacheY, approachX, approachY; };\n")
        values = [*camp["chunk"], camp["encounter"], *camp["sign"], *camp["cache"], *camp["approach"]]
        output.write("static const LoggingCampInfo loggingCamp = {" + ", ".join(map(str, values)) + "};\n\n")
        expected_tiles = world["width"] * world["height"]
        if len(tile_ids) != expected_tiles:
            raise ValueError(f"expected {expected_tiles} tile IDs, found {len(tile_ids)}")
        emit_bytes(output, "baseWorldTiles", tile_ids)

        output.write("struct WorldProp { uint16_t asset; uint16_t x, y; };\n")
        output.write("constexpr uint16_t WORLD_PROP_DISABLED = 0xffff;\n")
        for obj in world["objects"]:
            if not obj.get("disabled") and obj["asset"] not in asset_ids:
                raise ValueError(f"missing prop asset {obj['asset']}")
        emit_world_props(output, "baseWorldProps", world["objects"])
        output.write(f"constexpr uint16_t WORLD_PROP_COUNT = {PROP_SLOT_CAPACITY};\n\n")

        encounters = world["encounter_markers"]
        tile_names = sorted(name for name in asset_names if name.startswith("tile_"))
        if max(tile_ids) >= len(tile_names):
            raise ValueError("tilemap references a missing tile")
        output.write(f"static const uint16_t tileAssetIds[{len(tile_names)}] = {{\n    ")
        output.write(", ".join(symbol(name) for name in tile_names))
        output.write("\n};\n\n")
        tier2_tile_names = sorted(name for name in asset_names if name.startswith("tier2_tile_"))
        if len(tier2_tile_names) != 24:
            raise ValueError(f"expected 24 tier-2 terrain tiles, found {len(tier2_tile_names)}")
        output.write(f"static const uint16_t tier2TileAssetIds[{len(tier2_tile_names)}] = {{\n    ")
        output.write(", ".join(symbol(name) for name in tier2_tile_names))
        output.write("\n};\n\n")

        output.write(f"constexpr uint16_t WORLD_SPAWN_X = {world['spawn']['x']};\n")
        output.write(f"constexpr uint16_t WORLD_SPAWN_Y = {world['spawn']['y']};\n\n")

        quiet = world["quiet_zones"]
        output.write("struct QuietZone { uint16_t x, y, radius; };\n")
        output.write(f"static const QuietZone quietZones[{len(quiet)}] = {{\n")
        for zone in quiet:
            output.write(f"    {{{zone['x']}, {zone['y']}, {zone['radius']}}},\n")
        output.write("};\n")
        output.write(f"constexpr uint8_t QUIET_ZONE_COUNT = {len(quiet)};\n\n")

        landmarks = [obj for obj in world["objects"] if obj.get("landmark")]
        output.write("struct LandmarkInfo { uint16_t x, y; const char *name; };\n")
        output.write(f"static const LandmarkInfo baseLandmarks[{len(landmarks)}] = {{\n")
        for obj in landmarks:
            output.write(f"    {{{obj['x']}, {obj['y']}, \"{obj['landmark']}\"}},\n")
        output.write("};\n")
        output.write(f"constexpr uint8_t LANDMARK_COUNT = {len(landmarks)};\n\n")

        output.write("struct EncounterInfo { uint16_t x, y; uint8_t activationRadius, leashRadius, boss, enemyDefinition; };\n")
        output.write(f"static const EncounterInfo baseEncounters[{len(encounters)}] = {{\n")
        enemy_ids, _ = enemy_definition_ids(enemy_definitions)
        for encounter in encounters:
            if encounter["enemy"] not in enemy_ids:
                raise ValueError(f"unknown enemy definition {encounter['enemy']}")
            output.write(
                f"    {{{encounter['x']}, {encounter['y']}, {encounter['activation_radius']}, "
                f"{encounter['leash_radius']}, {int(enemy_definitions[encounter['enemy']]['boss'])}, "
                f"{enemy_ids[encounter['enemy']]}}}, // {encounter['id']}\n"
            )
        output.write("};\n")

        output.write("\nstatic const uint16_t grizzlyAssetIds[4][3] = {\n")
        for direction in ("north", "east", "south", "west"):
            output.write("    {")
            names = [f"grizzly_{direction}_{state}" for state in ("idle", "walk", "swipe")]
            output.write(", ".join(symbol(name) for name in names))
            output.write("},\n")
        output.write("};\n")

        output.write("\nstatic const uint16_t darkGrizzlyAssetIds[4][3] = {\n")
        for direction in ("north", "east", "south", "west"):
            output.write("    {")
            names = [f"dark_grizzly_{direction}_{state}" for state in ("idle", "walk", "swipe")]
            output.write(", ".join(symbol(name) for name in names))
            output.write("},\n")
        output.write("};\n")
        output.write("\nstatic const uint16_t bristleBoarAssetIds[4][3] = {\n")
        for direction in ("north", "east", "south", "west"):
            output.write("    {")
            names = [f"bristle_boar_{direction}_{state}" for state in ("idle", "walk", "charge")]
            output.write(", ".join(symbol(name) for name in names))
            output.write("},\n")
        output.write("};\n")
        output.write("\nstatic const uint16_t slatebackWolfAssetIds[4][3] = {\n")
        for direction in ("north", "east", "south", "west"):
            output.write("    {")
            names = [f"slateback_wolf_{direction}_{state}" for state in ("idle", "walk", "bite")]
            output.write(", ".join(symbol(name) for name in names))
            output.write("},\n")
        output.write("};\n")
        output.write("\nstatic const uint16_t carrionHawkAssetIds[4][3] = {\n")
        for direction in ("north", "east", "south", "west"):
            output.write("    {")
            names = [f"carrion_hawk_{direction}_{state}" for state in ("perched", "fly", "dive")]
            output.write(", ".join(symbol(name) for name in names))
            output.write("},\n")
        output.write("};\n")
        output.write("\nstatic const uint16_t whiteTuskAssetIds[4][3] = {\n")
        for direction in ("north", "east", "south", "west"):
            output.write("    {")
            names = [f"white_tusk_{direction}_{state}" for state in ("idle", "walk", "charge")]
            output.write(", ".join(symbol(name) for name in names))
            output.write("},\n")
        output.write("};\n")
        output.write("\nstatic const uint16_t tier2LootAssetIds[6] = {\n    ")
        output.write(", ".join(symbol(name) for name in (
            "boar_hide", "boar_tusk", "slateback_pelt", "wolf_fangs",
            "carrion_feathers", "equip_rare_ivory_goreblade")))
        output.write("\n};\n")
        output.write("\nstatic const uint16_t tier2ResourceAssetIds[4][2] = {\n")
        for active, depleted in (("windpine", "windpine_stump"),
                                 ("slate_oak", "slate_oak_stump"),
                                 ("upland_herbs", "upland_herbs_picked"),
                                 ("tier2_runestone", "tier2_runestone_chipped")):
            output.write(f"    {{{symbol(active)}, {symbol(depleted)}}},\n")
        output.write("};\n")
        output.write(f"constexpr uint8_t ENCOUNTER_COUNT = {len(encounters)};\n\n")

        shapes = collisions["shapes"]
        output.write("struct WorldCollision { uint8_t ellipse; int16_t x, y, w, h; };\n")
        output.write(f"static const WorldCollision baseWorldCollisions[{len(shapes)}] = {{\n")
        for shape in shapes:
            if shape["shape"] == "rect":
                x, y, width, height = shape["rect"]
                output.write(f"    {{0, {x}, {y}, {width}, {height}}},\n")
            else:
                x, y = shape["center"]
                radius_x, radius_y = shape["radii"]
                output.write(f"    {{1, {x}, {y}, {radius_x}, {radius_y}}},\n")
        output.write("};\n")
        output.write(f"constexpr uint16_t BASE_WORLD_COLLISION_COUNT = {len(shapes)};\n\n")

        output.write("static const uint16_t heroAssetIds[3][4][2] = {\n")
        for style in ("melee", "ranged", "magic"):
            output.write("    {\n")
            for direction in ("north", "east", "south", "west"):
                idle = f"hero_{style}_{direction}_idle"
                attack = f"hero_{style}_{direction}_attack"
                output.write(f"        {{{symbol(idle)}, {symbol(attack)}}},\n")
            output.write("    },\n")
        output.write("};\n\n")

        output.write("static const uint16_t heroBaseAssetIds[4][2] = {\n")
        for direction in ("north", "east", "south", "west"):
            output.write(f"    {{{symbol(f'hero_base_{direction}_idle')}, {symbol(f'hero_base_{direction}_action')}}},\n")
        output.write("};\n\n")

        directions = ("north", "east", "south", "west")
        for slot in ("chest", "pants"):
            output.write(f"static const uint16_t cloth{slot.title()}OverlayAssetIds[3][4][2] = {{\n")
            for tier in range(1, 4):
                output.write("    {\n")
                for direction in directions:
                    idle = f"equip_cloth_{slot}_{tier}_{direction}_idle"
                    action = f"equip_cloth_{slot}_{tier}_{direction}_action"
                    output.write(f"        {{{symbol(idle)}, {symbol(action)}}},\n")
                output.write("    },\n")
            output.write("};\n\n")

        output.write("static const uint16_t leatherJacketOverlayAssetIds[4][2] = {\n")
        for direction in directions:
            idle = f"equip_leather_jacket_{direction}_idle"
            action = f"equip_leather_jacket_{direction}_action"
            output.write(f"    {{{symbol(idle)}, {symbol(action)}}},\n")
        output.write("};\n\n")

        for slot in ("cap", "pants"):
            output.write(f"static const uint16_t leather{slot.title()}OverlayAssetIds[4][2] = {{\n")
            for direction in directions:
                idle = f"equip_leather_{slot}_{direction}_idle"
                action = f"equip_leather_{slot}_{direction}_action"
                output.write(f"    {{{symbol(idle)}, {symbol(action)}}},\n")
            output.write("};\n\n")

        for slot in ("hat", "pants"):
            output.write(f"static const uint16_t chicken{slot.title()}OverlayAssetIds[4][2] = {{\n")
            for direction in directions:
                idle = f"equip_chicken_{slot}_{direction}_idle"
                action = f"equip_chicken_{slot}_{direction}_action"
                output.write(f"    {{{symbol(idle)}, {symbol(action)}}},\n")
            output.write("};\n\n")

        for slot in ("helm", "mail", "greaves"):
            output.write(f"static const uint16_t quarry{slot.title()}OverlayAssetIds[4][2] = {{\n")
            for direction in directions:
                idle = f"equip_quarry_{slot}_{direction}_idle"
                action = f"equip_quarry_{slot}_{direction}_action"
                output.write(f"    {{{symbol(idle)}, {symbol(action)}}},\n")
            output.write("};\n\n")

        equipment_tiers = {
            "sword": ("club", "chipped", "short", "steel", "knight", "runed"),
            "shield": ("bark_buckler", "wood", "iron", "steel", "tower", "runed"),
            "bow": ("sling", "hunting", "reinforced", "yew", "war", "runed"),
            "staff": ("carved_staff", "oak", "runed", "elder", "teal", "archmage"),
        }
        attachments = json.loads((ASSETS / "equipment_attachments.json").read_text())
        wearable = {name for name, meta in manifest["assets"].items() if meta.get("kind") == "equipment"}
        if set(attachments["grips"]) != wearable:
            raise ValueError("Every held equipment asset must have an authored grip")
        output.write("struct EquipmentAnchor { int8_t x, y; };\n")
        for key, name in (("main_hand", "heroMainHand"), ("off_hand", "heroOffHand")):
            output.write(f"static const EquipmentAnchor {name}[2][4] = {{\n")
            for pose in attachments[key]:
                output.write("    {" + ", ".join(f"{{{x},{y}}}" for x,y in pose) + "},\n")
            output.write("};\n")
        for key, name in (("weapon_mirror", "heroWeaponMirror"), ("shield_mirror", "heroShieldMirror")):
            output.write(f"static const bool {name}[4] = {{" + ", ".join(str(v).lower() for v in attachments[key]) + "};\n")
        output.write("struct EquipmentGrip { uint16_t asset; int8_t x, y; };\n")
        output.write("static const EquipmentGrip equipmentGrips[] = {\n")
        for name, (x,y) in attachments["grips"].items():
            output.write(f"    {{{symbol(name)}, {x}, {y}}},\n")
        output.write("};\n\n")
        for category, tiers in equipment_tiers.items():
            output.write(f"static const uint16_t {category}EquipmentAssetIds[6] = {{")
            output.write(", ".join(symbol(f"equip_{category}_{tier}") for tier in tiers))
            output.write("};\n")
        output.write("\n")
        output.write("static const uint16_t rareWeaponAssetIds[4] = {")
        output.write(", ".join(symbol(f"equip_rare_{name}") for name in (
            "mosswatch_fangblade", "waystone_longbow", "bramblethorn_staff", "stonebloom_axe")))
        output.write("};\n\n")

        output.write("static const uint16_t ratAssetIds[4][3] = {\n")
        for direction in ("north", "east", "south", "west"):
            output.write("    {")
            names = [f"rat_{direction}_{state}" for state in ("idle", "walk", "bite")]
            output.write(", ".join(symbol(name) for name in names))
            output.write("},\n")
        output.write("};\n")

        for enemy,table in (("mossback_toad","mossbackToadAssetIds"),("hedge_scavenger","hedgeScavengerAssetIds"),("cavern_imp","cavernImpAssetIds"),("thorn_beetle","thornBeetleAssetIds"),("burrow_crab","burrowCrabAssetIds"),("mistcap_sprout","mistcapSproutAssetIds")):
            output.write(f"static const uint16_t {table}[4][3] = {{\n")
            for direction in ("north","east","south","west"):
                output.write("    {"+", ".join(symbol(f"{enemy}_{direction}_{state}") for state in ("idle","walk","attack"))+"},\n")
            output.write("};\n")

        emit_zone_maps(output, world, manifest, enemy_definitions)

    print(f"Wrote {OUTPUT.relative_to(ROOT)} ({OUTPUT.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
