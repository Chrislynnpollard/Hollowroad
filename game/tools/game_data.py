"""Validated source settings shared by the editor and C++ header generator."""

from __future__ import annotations

import json
import math
import shutil
import subprocess
import tempfile
from copy import deepcopy
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
RULES_PATH = Path("assets/woodland/game_rules.json")
ITEMS_PATH = Path("assets/woodland/item_definitions.json")
DROPS_PATH = Path("assets/woodland/drop_tables.json")
PLACEMENTS_PATH = Path("assets/woodland/item_placements.json")
CAVE_SPAWNS_PATH = Path("assets/woodland/cave_spawns.json")
CAVE_LAYOUT_PATH = Path("assets/woodland/maps/gloam_tunnels_layout.json")
HEALING_ITEMS = {"APPLE", "HEALTH_POTION", "TRAIL_BREAD", "HEARTY_STEW", "GREATER_HEALTH_POTION"}
SHOP_ITEMS = {
    'RUSTGUARD_SABRE', 'QUARRY_CLEAVER', 'DAWNSTEEL_LONGSWORD', 'ASH_SHORTBOW', 'HORN_RECURVE', 'MOONSTRING_LONGBOW', 'EMBERWOOD_WAND', 'AMBERFOCUS_STAFF', 'ASTRAL_CROOK',
    'PADDED_COIF', 'PADDED_VEST', 'PADDED_LEGGINGS', 'MARSH_HOOD', 'MARSH_JACKET', 'MARSH_LEGGINGS', 'ACOLYTE_HOOD', 'ACOLYTE_ROBES', 'ACOLYTE_LEGGINGS', 'IRONWATCH_HELM', 'IRONWATCH_MAIL', 'IRONWATCH_GREAVES', 'DUSKTRACKER_HOOD', 'DUSKTRACKER_JACKET', 'DUSKTRACKER_LEGGINGS', 'STARWOVEN_HOOD', 'STARWOVEN_ROBES', 'STARWOVEN_LEGGINGS',
    "BRAMBLE_SPEAR",
    "RANGER_HOOD", "RUNESTITCHED_HOOD", "IRON_KETTLE_HELM",
    "WOOD_SHIELD", "IRON_SHIELD", "CHIPPED_SWORD", "SHORT_SWORD", "BOW",
    "MOSSWATCH_FANGBLADE", "WAYSTONE_LONGBOW", "BRAMBLETHORN_STAFF", "STONEBLOOM_AXE",
    "CLOTH_CHEST_1", "CLOTH_CHEST_2", "CLOTH_CHEST_3", "CLOTH_PANTS_1", "CLOTH_PANTS_2",
    "CLOTH_PANTS_3", "LEATHER_JACKET", "WOOD_CLUB", "SLING", "CARVED_STAFF", "BARK_BUCKLER",
    "TRAIL_BREAD", "HEARTY_STEW", "GREATER_HEALTH_POTION", "FOCUS_TONIC",
}
MULTI_PICKUP_ITEMS = {
    "APPLE", "HEALTH_POTION", "STRENGTH_POTION", "ARROW", "ARROW_BUNDLE", "TEAL_RUNE",
    "AMBER_RUNE", "GOLD", "LOG", "CAVE_MUSHROOM", "FORAGED_HERBS", "FLINT", "RUNESTONE",
    "CHICKEN_FEATHER", "TRAIL_BREAD", "HEARTY_STEW", "GREATER_HEALTH_POTION", "FOCUS_TONIC",
    "TOAD_SKIN", "VENOM_BLADDER", "TAWNY_CAPS", "FROG_BONE_CHARM", "RAGGED_SCARF",
    "LEATHER_SCRAPS", "COPPER_RING", "STOLEN_PURSE", "RAT_CLAWS", "COARSE_WHISKERS",
    "RUNE_SPLINTER", "DARK_RESIN",
}
DROP_TABLES = ("ordinary", "boss", "imp", "chicken", "quarry", "scavenger", "trailwarden", "runekeeper", "beetle", "crab", "sprout")
RULE_GROUPS = {
    "movement": {name: ("float", 0.1, 100.0) for name in (
        "HERO_SPEED", "RAT_CHASE_SPEED", "RAT_RETURN_SPEED", "BEAR_CHASE_SPEED",
        "BEAR_RETURN_SPEED", "CAVE_BEAR_CHASE_SPEED", "CAVE_BEAR_RETURN_SPEED")},
    "timers": {name: ("uint32_t", 100, 86400000) for name in (
        "RAT_RESPAWN_MS", "CHICKEN_RESPAWN_MS", "BOSS_RESPAWN_MS", "ITEM_LIFETIME_MS",
        "CAMPFIRE_BURN_MS", "TREE_RESPAWN_MS", "CAVE_MUSHROOM_RESPAWN_MS", "FORAGE_RESPAWN_MS")},
    "recovery": {name: ("uint8_t", 0, 99) for name in (
        "REST_START_PERCENT", "REST_END_PERCENT", "APPLE_RESERVE", "SHOP_LOG_TARGET",
        "WOODCUT_LOG_TARGET", "CAVE_MUSHROOM_TARGET", "CAVE_FLINT_TARGET")},
    "economy": {name: ("uint16_t", 0, 65535) for name in (
        "AXE_PRICE", "TORCH_PRICE", "TORCH_GOLD_RESERVE")},
}
RULE_GROUPS["day_night"] = {
    name: ("uint32_t", 1000, 3600000) for name in (
        "DAY_PHASE_DAY_MS", "DAY_PHASE_DUSK_MS", "DAY_PHASE_NIGHT_MS", "DAY_PHASE_DAWN_MS")}
RULE_GROUPS["day_night"].update({name: ("uint8_t", 0, 254) for name in (
    "NIGHT_LIGHT_LEVEL", "NIGHT_SHELTER_LIGHT_LEVEL")})
RULE_GROUPS["combat"] = {
    **{name: ("float", 1, 120) for name in ("MELEE_RANGE", "RANGED_RANGE", "MAGIC_RANGE", "YEW_BOW_RANGE")},
    **{name: ("uint16_t", 100, 10000) for name in (
        "MELEE_DELAY_MS", "RANGED_DELAY_MS", "MAGIC_DELAY_MS", "STEEL_SWORD_DELAY_MS")},
    **{name: ("uint8_t", 0, 20) for name in (
        "STEEL_SWORD_DAMAGE", "RUNED_SWORD_DAMAGE", "WAR_BOW_DAMAGE", "ELDER_STAFF_DAMAGE",
        "ARCHMAGE_STAFF_DAMAGE", "REINFORCED_BOW_ACCURACY", "KNIGHT_SWORD_ACCURACY",
        "RARE_WEAPON_POWER", "STRENGTH_BONUS", "FOCUS_BONUS", "CHEST_ARMOR_PER_TIER",
        "LEATHER_PANTS_ARMOR", "LEATHER_CAP_ARMOR", "QUARRY_HELM_ARMOR", "QUARRY_GREAVES_ARMOR")},
    "TEAL_STAFF_RUNE_PRESERVE_PERCENT": ("uint8_t", 0, 100),
    "POTION_DURATION_MS": ("uint32_t", 100, 3600000),
}
RULE_GROUPS["loot"] = {name: ("uint8_t", 0, 100) for name in (
    "BONUS_DROP_PERCENT", "FOOD_DROP_PERCENT", "REGIONAL_GEAR_DROP_PERCENT",
    "RARE_WEAPON_DROP_PERCENT", "RAT_MATERIAL_DROP_PERCENT", "IMP_ARMOR_DROP_PERCENT")}
RULE_GROUPS["cave"] = {
    "CAVE_BEAR_REROLL_MS": ("uint32_t", 100, 86400000),
    "CAVE_BEAR_CHANCE": ("uint8_t", 0, 100),
    "CAVE_BEAR_X": ("float", 4, 764), "CAVE_BEAR_Y": ("float", 4, 764),
    **{name: ("uint8_t", 1, 255) for name in (
        "CAVE_BEAR_ACTIVATION_RADIUS", "CAVE_BEAR_LEASH_RADIUS", "CAVE_BEAR_LEVEL",
        "CAVE_BEAR_HP_BASE", "CAVE_BEAR_HP_PER_LEVEL", "CAVE_BEAR_DAMAGE_BASE",
        "CAVE_BEAR_DAMAGE_STEP_LEVELS", "CAVE_IMP_ACTIVATION_RADIUS", "CAVE_IMP_LEASH_RADIUS")},
    "CAVE_IMP_RESPAWN_MS": ("uint32_t", 100, 86400000),
}
RULE_GROUPS["gathering"] = {name: ("uint16_t", 100, 10000) for name in (
    "WOOD_AXE_SWING_MS", "IRON_AXE_SWING_MS", "STONEBLOOM_SWING_MS",
    "CHOP_VISUAL_MS", "FORAGE_VISUAL_MS", "MINE_VISUAL_MS", "TREE_FALL_VISUAL_MS")}
RULE_GROUPS["crafting"] = {
    "CRAFTED_RUNE_TARGET": ("uint8_t", 1, 255),
    "RUNE_RUNESTONE_COST": ("uint16_t", 1, 999),
    "CHICKEN_HAT_FEATHERS": ("uint16_t", 1, 999),
    "CHICKEN_PANTS_FEATHERS": ("uint16_t", 1, 999),
    **{name: ("uint16_t", 0, 10000) for name in ("CHICKEN_HAT_XP", "CHICKEN_PANTS_XP", "RUNE_CRAFT_XP")},
    "CRAFT_DURATION_MS": ("uint32_t", 100, 60000),
}
RULE_GROUPS["progression"] = {
    "XP_LINEAR_FACTOR": ("float", 0, 100),
    "XP_EXP_FACTOR": ("float", 1, 10000),
    "XP_EXP_BASE": ("float", 1, 4),
    "XP_EXP_LEVEL_DIVISOR": ("float", 1, 100),
    "XP_STEP_DIVISOR": ("float", 0.1, 1000),
    "STARTING_HP": ("uint8_t", 1, 100),
    "HP_PER_LEVEL": ("uint8_t", 0, 2),
}
RULE_GROUPS["spells"] = {
    **{name: ("uint16_t", 1, 10000) for name in (
        "MEND_LESSON_PRICE", "FIRE_LESSON_PRICE", "BALM_PRICE", "EMBER_PRICE")},
    "SPELL_STOCK_TARGET": ("uint16_t", 3, 99), "SPELL_GOLD_RESERVE": ("uint32_t", 0, 100000),
    "FIRE_RADIUS": ("float", 1, 120), "MEND_HEAL": ("uint8_t", 1, 60),
    "MEND_COOLDOWN_MS": ("uint32_t", 100, 3600000),
    **{name: ("uint8_t", 1, 60) for name in ("FIRE_INITIAL_DAMAGE", "FIRE_TICK_DAMAGE", "FIRE_TICKS")},
    "FIRE_TICK_INTERVAL_MS": ("uint32_t", 100, 60000),
}
RULE_GROUPS["town"] = {
    "MOSSGATE_INN_PRICE": ("uint16_t", 0, 65535),
    "MOSSGATE_INN_REST_MS": ("uint32_t", 100, 3600000),
    "MOSSGATE_COMBAT_LEVEL": ("uint8_t", 1, 99), "MOSSGATE_DEFENCE_LEVEL": ("uint8_t", 1, 99),
    "MOSSGATE_RESIDENT_SPEED": ("float", 0.1, 50),
}
RULE_GROUPS["world"] = {
    "ROAD_SPEED_MULTIPLIER": ("float", 0.1, 5),
    **{name: ("uint32_t", 100, 3600000) for name in (
        "SHOP_COOLDOWN_MS", "CAMPFIRE_HEAL_INTERVAL_MS", "PASSIVE_HEAL_INTERVAL_MS", "EAT_COOLDOWN_MS")},
}


def validate_rules(document):
    if not isinstance(document, dict) or document.keys() != RULE_GROUPS.keys():
        raise ValueError("game rules must contain the supported setting groups")
    for group, fields in RULE_GROUPS.items():
        values = document[group]
        if not isinstance(values, dict) or values.keys() != fields.keys():
            raise ValueError(f"{group}: missing or unknown settings")
        for name, (cpp_type, low, high) in fields.items():
            value = values[name]
            if (isinstance(value, bool) or not isinstance(value, (int, float))
                    or not math.isfinite(value) or not low <= value <= high
                    or (cpp_type != "float" and not isinstance(value, int))):
                raise ValueError(f"{group}.{name}: expected {cpp_type} in {low}..{high}")
    recovery = document["recovery"]
    if recovery["REST_START_PERCENT"] >= recovery["REST_END_PERCENT"]:
        raise ValueError("rest start must be below rest end")
    night = document["day_night"]
    if night["NIGHT_LIGHT_LEVEL"] >= night["NIGHT_SHELTER_LIGHT_LEVEL"]:
        raise ValueError("night light must be below shelter light threshold")
    cave = document["cave"]
    if cave["CAVE_BEAR_HP_BASE"] + cave["CAVE_BEAR_LEVEL"] * cave["CAVE_BEAR_HP_PER_LEVEL"] > 255:
        raise ValueError("cave bear HP exceeds runtime storage")
    if cave["CAVE_BEAR_DAMAGE_BASE"] + cave["CAVE_BEAR_LEVEL"] // cave["CAVE_BEAR_DAMAGE_STEP_LEVELS"] > 255:
        raise ValueError("cave bear damage exceeds runtime storage")
    spells = document["spells"]
    if spells["SPELL_STOCK_TARGET"] * max(spells["BALM_PRICE"], spells["EMBER_PRICE"]) > 65535:
        raise ValueError("spell stock purchase price exceeds runtime storage")
    progression = document["progression"]
    total = 0
    for level in range(1, 99):
        step = math.floor((level * progression["XP_LINEAR_FACTOR"]
                          + progression["XP_EXP_FACTOR"] * progression["XP_EXP_BASE"] ** (
                              level / progression["XP_EXP_LEVEL_DIVISOR"])) / progression["XP_STEP_DIVISOR"])
        if step < 1:
            raise ValueError("XP curve must require at least one XP per level")
        total += step
        if total > 199000000:
            raise ValueError("XP curve must fit below the 200 million saved-XP cap")
    if progression["STARTING_HP"] + 98 * progression["HP_PER_LEVEL"] > 255:
        raise ValueError("level-99 HP exceeds runtime storage")
    return document


def render_rules(document):
    validate_rules(document)
    lines = ["#pragma once", "#include <stdint.h>", "", "namespace gameRules {"]
    for group, fields in RULE_GROUPS.items():
        for name, (cpp_type, _low, _high) in fields.items():
            value = document[group][name]
            literal = f"{float(value)}f" if cpp_type == "float" else str(value)
            lines.append(f"constexpr {cpp_type} {name} = {literal};")
    lines.extend(["}", ""])
    return "\n".join(lines)


def preview_balance(document, root=ROOT):
    header = render_rules(document)
    compiler = shutil.which("g++")
    if compiler is None:
        raise ValueError("balance preview requires g++ (the simulator compiler)")
    root = Path(root)
    with tempfile.TemporaryDirectory(prefix="idleatom-balance-") as directory:
        folder = Path(directory)
        (folder / "game_rules.h").write_text(header)
        for name in ("progression.h", "activity.h", "crafting.h"):
            shutil.copyfile(root / "src" / name, folder / name)
        binary = folder / "preview"
        try:
            subprocess.run([compiler, "-std=c++17", "-O2", "-I", str(folder),
                            str(root / "tools/preview_balance.cpp"), "-o", str(binary)],
                           capture_output=True, text=True, check=True, timeout=30)
            result = subprocess.run([str(binary)], capture_output=True, text=True, check=True, timeout=5)
        except subprocess.CalledProcessError as error:
            raise ValueError("shared runtime preview failed: " + (error.stderr or "invalid XP thresholds or recipe")) from error
        except subprocess.TimeoutExpired as error:
            raise ValueError("shared runtime preview timed out") from error
    return json.loads(result.stdout)


def generate(root=ROOT):
    root = Path(root)
    document = json.loads((root / RULES_PATH).read_text())
    output = render_rules(document)
    items = json.loads((root / ITEMS_PATH).read_text())
    drops = json.loads((root / DROPS_PATH).read_text())
    item_output = render_items(items, drops)
    output += "namespace gameRules {\n"
    output += f"constexpr uint16_t LOG_PRICE = {items['LOG']['sell']};\n"
    output += f"constexpr uint16_t APPLE_SELL_PRICE = {items['APPLE']['sell']};\n}}\n"
    placements = json.loads((root / PLACEMENTS_PATH).read_text())
    spawns = json.loads((root / CAVE_SPAWNS_PATH).read_text())
    validate_placements(placements, items)
    validate_cave_spawns(spawns)
    from cave_data import compile_layout, validate_navigation
    assets = json.loads((root / "assets/woodland/assets.json").read_text())["assets"]
    cave = compile_layout(json.loads((root / CAVE_LAYOUT_PATH).read_text()), assets, rules=document)
    validate_navigation(cave, spawns, document, placements)
    output += "namespace gameRules {\nstruct CaveSpawn { uint16_t x, y; uint8_t level; };\n"
    output += "static constexpr CaveSpawn caveSpawns[] = {" + ",".join(
        "{%d,%d,%d}" % (spawn["x"], spawn["y"], spawn["level"]) for spawn in spawns) + "};\n}\n"
    item_output += "struct AuthoredItemPlacement { int16_t chunkX, chunkY; uint16_t x, y; uint8_t item, amount; uint32_t respawnMs; bool inCave; };\n"
    item_output += f"constexpr uint16_t AUTHORED_ITEM_COUNT = {len(placements)};\n"
    item_output += "static const AuthoredItemPlacement authoredItemPlacements[] = {\n"
    for row in placements:
        item_output += "    {%d,%d,%d,%d,ITEM_%s,%d,%d,%s},\n" % (
            *row["chunk"], row["x"], row["y"], row["item"], row["amount"],
            row["respawn_ms"], "true" if row["in_cave"] else "false")
    if not placements:
        item_output += "    {0,0,0,0,0,0,0,false},\n"
    item_output += "};\n"
    (root / "src/game_rules.h").write_text(output)
    (root / "src/game_items.h").write_text(item_output)


def validate_items(items, drops):
    expected = json.loads((ROOT / ITEMS_PATH).read_text())
    if not isinstance(items, dict) or items.keys() != expected.keys():
        raise ValueError("item IDs are fixed by the save format")
    for name, fields in items.items():
        bounds = {"heal": 255, "buy": 65535, "sell": 65535, "bonus_weight": 255}
        if not isinstance(fields, dict) or fields.keys() != bounds.keys():
            raise ValueError(f"{name}: unsupported item fields")
        for field, high in bounds.items():
            value = fields[field]
            if type(value) is not int or not 0 <= value <= high:
                raise ValueError(f"{name}.{field}: expected integer in 0..{high}")
        if name not in HEALING_ITEMS and fields["heal"]:
            raise ValueError(f"{name} does not have a healing use action")
        if (name not in SHOP_ITEMS and fields["buy"] != 0) or (name in SHOP_ITEMS and fields["buy"] == 0):
            raise ValueError(f"{name}: only stocked items have a nonzero shop price")
    if not any(item["bonus_weight"] for item in items.values()):
        raise ValueError("at least one bonus drop weight must be nonzero")
    if not isinstance(drops, dict) or drops.keys() != set(DROP_TABLES):
        raise ValueError("missing or unknown drop tables")
    for name, rows in drops.items():
        if not isinstance(rows, list) or not 1 <= len(rows) <= 8:
            raise ValueError(f"{name}: drop tables require 1..8 rows")
        for row in rows:
            if (not isinstance(row, dict) or row.keys() != {"item", "chance", "minimum", "maximum"}
                    or row["item"] not in items
                    or any(type(row[key]) is not int for key in ("chance", "minimum", "maximum"))
                    or not 0 <= row["chance"] <= 100
                    or not 1 <= row["minimum"] <= row["maximum"] <= 255):
                raise ValueError(f"{name}: invalid drop row: {row}")
            if row["item"] not in MULTI_PICKUP_ITEMS and row["maximum"] != 1:
                raise ValueError("equipment drops must contain one piece per row")


def render_items(items, drops):
    validate_items(items, drops)
    lines = ["#pragma once", "", "struct ItemDefinition { uint8_t heal; uint16_t buy, sell; uint8_t bonusWeight; };",
             "static const ItemDefinition itemDefinitions[ITEM_TYPE_COUNT] = {"]
    order = json.loads((ROOT / ITEMS_PATH).read_text())
    for name in order:
        item = items[name]
        lines.append("    {%d,%d,%d,%d}," % tuple(item[key] for key in ("heal", "buy", "sell", "bonus_weight")))
    lines.append("};")
    for index, name in enumerate(order):
        lines.append(f'static_assert(ITEM_{name} == {index}, "item save ID changed");')
    lines.append(f'static_assert(ITEM_TYPE_COUNT == {len(order)}, "item catalog incomplete");')
    lines.append("struct ConfiguredDrop { uint8_t item, chance, minimum, maximum; };")
    for name, rows in drops.items():
        lines.append(f"static const ConfiguredDrop {name}Drops[] = {{")
        for row in rows:
            lines.append("    {ITEM_%s,%d,%d,%d}," % tuple(row[key] for key in ("item", "chance", "minimum", "maximum")))
        lines.append("};")
    return "\n".join(lines) + "\n"


def integer(value, low, high):
    return type(value) is int and low <= value <= high


def validate_placements(rows, items):
    if not isinstance(rows, list) or len(rows) > 128:
        raise ValueError("item placements must be a list of at most 128 entries")
    for row in rows:
        if (not isinstance(row, dict)
                or row.keys() != {"chunk", "x", "y", "item", "amount", "respawn_ms", "in_cave"}
                or not isinstance(row["chunk"], list) or len(row["chunk"]) != 2
                or not all(integer(value, -32768, 32767) for value in row["chunk"])
                or not integer(row["x"], 4, 764) or not integer(row["y"], 4, 764)
                or row["item"] not in items or not integer(row["amount"], 1, 255)
                or not integer(row["respawn_ms"], 1000, 86400000)
                or type(row["in_cave"]) is not bool):
            raise ValueError(f"invalid item placement: {row}")
        if row["item"] not in MULTI_PICKUP_ITEMS and row["amount"] != 1:
            raise ValueError("equipment placements must contain one piece")


def validate_cave_spawns(rows):
    if not isinstance(rows, list) or len(rows) != 6:
        raise ValueError("the cave requires its six stable enemy slots")
    for row in rows:
        if (not isinstance(row, dict) or row.keys() != {"x", "y", "level"}
                or not integer(row["x"], 4, 764) or not integer(row["y"], 4, 764)
                or not integer(row["level"], 1, 30)):
            raise ValueError(f"invalid cave spawn: {row}")


class GameDataStore:
    def __init__(self, root=ROOT):
        self.root = Path(root)
        self.documents = {}
        self.originals = {}
        self.paths = {}
        self.reload()

    @property
    def dirty(self):
        return any(document != json.loads(self.originals[name])
                   for name, document in self.documents.items())

    def reload(self):
        sources = {
            "Gameplay": RULES_PATH, "Items": ITEMS_PATH, "Drop Tables": DROPS_PATH,
            "Item Placements": PLACEMENTS_PATH, "Cave Spawns": CAVE_SPAWNS_PATH,
            "Cave Layout": CAVE_LAYOUT_PATH,
            "Monsters": Path("assets/woodland/enemy_definitions.json"),
        }
        for filename in ("home_settlement", "tier1_districts", "tier2_districts",
                         "tier3_ring", "frontier_districts"):
            sources["Maps / " + filename] = Path(f"assets/woodland/maps/{filename}.json")
        documents, originals, paths = {}, {}, {}
        for name, relative in sources.items():
            path = self.root / relative
            if not path.exists():
                continue
            text = path.read_text()
            documents[name], originals[name], paths[name] = json.loads(text), text, path
        self.documents, self.originals, self.paths = documents, originals, paths
        self.undo_stack = []
        self.redo_stack = []

    def value(self, name, path):
        value = self.documents[name]
        for key in path:
            value = value[key]
        return value

    def set_value(self, name, path, value):
        if not path:
            raise ValueError("select a field, not a document")
        if path[-1] in ("runtime_id", "id") or "chunk" in path and name != "Item Placements":
            raise ValueError("runtime IDs and map topology are fixed")
        if name == "Cave Layout" and path[0] in ("width", "height", "tile_size"):
            raise ValueError("cave dimensions are fixed by runtime capacities")
        original = self.value(name, path)
        if type(original) is not type(value):
            raise ValueError("field type cannot change")
        parent = self.value(name, path[:-1])
        parent[path[-1]] = deepcopy(value)
        self._record_change(name, path, original, value)

    def _record_change(self, name, path, before, after):
        if before == after:
            return
        self.undo_stack.append((name, list(path), deepcopy(before), deepcopy(after)))
        del self.undo_stack[:-100]
        self.redo_stack.clear()

    def edit_row(self, name, path, index, row=None):
        if not (name == "Item Placements" and not path
                or name == "Drop Tables" and len(path) == 1
                or name == "Cave Layout" and len(path) == 1 and path[0] in (
                    "props", "rooms", "corridors", "crack_patches", "damp_patches", "tile_overrides")):
            raise ValueError("this source list has fixed runtime slots")
        rows = self.value(name, path)
        before = deepcopy(rows)
        if row is None:
            del rows[index]
        else:
            rows.insert(index, deepcopy(row))
        self._record_change(name, path, before, rows)

    def _restore_change(self, change, value):
        name, path, _before, _after = change
        if path:
            self.value(name, path[:-1])[path[-1]] = deepcopy(value)
        else:
            self.documents[name] = deepcopy(value)
        return name, path

    def undo(self):
        if not self.undo_stack:
            return None
        change = self.undo_stack.pop()
        self.redo_stack.append(change)
        return self._restore_change(change, change[2])

    def redo(self):
        if not self.redo_stack:
            return None
        change = self.redo_stack.pop()
        self.undo_stack.append(change)
        return self._restore_change(change, change[3])

    def revert_field(self, name, path):
        original = json.loads(self.originals[name])
        try:
            for key in path:
                original = original[key]
        except (KeyError, IndexError, TypeError) as error:
            raise ValueError("field was not present in the last saved source") from error
        self.set_value(name, path, original)

    def set_cave_tile(self, x, y, floor, variant=0):
        self.set_cave_tiles([(x, y)], floor, variant)

    def set_cave_tiles(self, cells, floor, variant=0, merge=False):
        from cave_data import tile_point
        if type(floor) is not bool or not integer(variant, 0, 3):
            raise ValueError("invalid cave floor or variant")
        overrides = deepcopy(self.documents["Cave Layout"]["tile_overrides"])
        indices = {(value["x"], value["y"]): index for index, value in enumerate(overrides)}
        for x, y in cells:
            tile_point([x, y], "paint cell")
            row = {"x": x, "y": y, "floor": floor, "variant": variant}
            if (x, y) in indices:
                overrides[indices[(x, y)]] = row
            else:
                indices[(x, y)] = len(overrides)
                overrides.append(row)
        changed = self.documents["Cave Layout"]["tile_overrides"] != overrides
        previous = self.undo_stack[-1] if self.undo_stack else None
        if (merge and changed and previous is not None
                and previous[:2] == ("Cave Layout", ["tile_overrides"])
                and previous[3] == self.documents["Cave Layout"]["tile_overrides"]):
            self.documents["Cave Layout"]["tile_overrides"] = deepcopy(overrides)
            self.undo_stack[-1] = (previous[0], previous[1], previous[2], deepcopy(overrides))
            self.redo_stack.clear()
        else:
            self.set_value("Cave Layout", ["tile_overrides"], overrides)

    def pending_changes(self):
        changes = []
        def compare(name, path, before, after):
            if before == after:
                return
            if isinstance(before, dict) and isinstance(after, dict):
                for key in dict.fromkeys([*before, *after]):
                    compare(name, path + [key], before.get(key), after.get(key))
            elif isinstance(before, list) and isinstance(after, list):
                for index in range(max(len(before), len(after))):
                    compare(name, path + [index], before[index] if index < len(before) else None,
                            after[index] if index < len(after) else None)
            else:
                changes.append({"document": name, "path": path,
                                "before": deepcopy(before), "after": deepcopy(after)})
        for name, document in self.documents.items():
            compare(name, [], json.loads(self.originals[name]), document)
        return changes

    def validate(self):
        from generate_woodland_header import enemy_definition_ids
        validate_rules(self.documents["Gameplay"])
        validate_items(self.documents["Items"], self.documents["Drop Tables"])
        validate_placements(self.documents["Item Placements"], self.documents["Items"])
        validate_cave_spawns(self.documents["Cave Spawns"])
        monsters = self.documents["Monsters"]
        for monster in monsters.values():
            name = monster["name"]
            if not isinstance(name, str) or not name.isascii() or not name.isprintable() or not 1 <= len(name) <= 24 or '"' in name or "\\" in name:
                raise ValueError("monster names require 1..24 printable ASCII characters without quotes or backslashes")
        enemy_definition_ids(monsters)
        from world_builder_data import apply_encounter_overrides, apply_prop_overrides, apply_tile_overrides
        assets = json.loads((self.root / "assets/woodland/assets.json").read_text())["assets"]
        from cave_data import compile_layout, validate_navigation
        cave = compile_layout(self.documents["Cave Layout"], assets, rules=self.documents["Gameplay"])
        validate_navigation(cave, self.documents["Cave Spawns"], self.documents["Gameplay"],
                    self.documents["Item Placements"])
        for name, document in self.documents.items():
            if not name.startswith("Maps / "):
                continue
            profiles = {"woodland_roads": document} if name.endswith("home_settlement") else document
            for map_name, profile in profiles.items():
                if "stage" in profile and profile["stage"] not in ("verge", "farms", "hamlet"):
                    raise ValueError(f"{map_name}: unsupported frontier terrain stage")
                world = json.loads((self.root / f"assets/woodland/maps/{map_name}.json").read_text())
                apply_prop_overrides(world, profile)
                apply_tile_overrides(world, profile)
                apply_encounter_overrides(world, profile)
                for prop in world["objects"]:
                    if prop["asset"] not in assets or not integer(prop["x"], 0, 768) or not integer(prop["y"], 0, 768):
                        raise ValueError(f"{map_name}: invalid prop")
                for marker in world["encounter_markers"]:
                    if (marker["enemy"] not in monsters
                            or not integer(marker["x"], 4, 764) or not integer(marker["y"], 4, 764)
                            or not integer(marker.get("level_bonus", 0), 0, 30)
                            or not integer(marker["activation_radius"], 4, 120)
                            or not integer(marker["leash_radius"], 8, 256)):
                        raise ValueError(f"{map_name}: invalid encounter")
                if "resident_patrols" in profile:
                    routes = profile["resident_patrols"]
                    west, north, east, south = profile["destination"]["sanctuary"]
                    if len(routes) != len(profile["residents"]):
                        raise ValueError("every town resident needs a patrol")
                    for resident, route in zip(profile["residents"], routes):
                        if len(resident) != 4 or not integer(resident[2], 0, 2) or not integer(resident[3], 0, 3):
                            raise ValueError("invalid resident cloth tier or direction")
                        if len(route) < 2 or route[0] != resident[:2] or any(
                                not (west <= point[0] <= east and north <= point[1] <= south) for point in route):
                            raise ValueError("resident patrol must start at its resident and stay inside the sanctuary")

    def save(self):
        from world_builder_data import WorldBuilderData
        changed = [name for name, document in self.documents.items()
                   if document != json.loads(self.originals[name])]
        effective = dict(self.documents)
        refreshed = {}
        for name, path in self.paths.items():
            text = path.read_text()
            if text == self.originals[name]:
                continue
            if name in changed:
                raise ValueError(f"{name} changed outside this editor; reload before saving")
            effective[name] = json.loads(text)
            refreshed[name] = text
        current = self.documents
        self.documents = effective
        try:
            self.validate()
        finally:
            self.documents = current
        for name in changed:
            WorldBuilderData._atomic_save(self.paths[name], self.documents[name])
            self.originals[name] = self.paths[name].read_text()
        for name, text in refreshed.items():
            self.documents[name] = effective[name]
            self.originals[name] = text
        if refreshed:
            self.undo_stack = [change for change in self.undo_stack if change[0] not in refreshed]
            self.redo_stack = [change for change in self.redo_stack if change[0] not in refreshed]
        return changed


if __name__ == "__main__":
    generate()