import json
from copy import deepcopy
from io import StringIO
from pathlib import Path
import sys
import tempfile
import unittest
import shutil
import subprocess
from contextlib import redirect_stdout
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from generate_woodland_header import emit_world_props, enemy_definition_ids
from world_builder_data import (
    WorldBuilderData, apply_encounter_overrides, apply_prop_overrides, apply_tile_overrides,
)


class WorldBuilderDataTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="idleatom-world-builder-")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        maps = self.root / "assets" / "woodland" / "maps"
        maps.mkdir(parents=True)
        pack = self.root / "assets" / "woodland"
        (pack / "assets.json").write_text(json.dumps({"assets": {"tree": {}, "herb": {}}}))
        (pack / "enemy_definitions.json").write_text(json.dumps({
            "wood_rat": {"runtime_id": 0, "name": "Wood Rat", "behavior": "skirmisher",
                            "boss": False, "rare_site_only": False, "hp_base": 6,
                            "hp_per_level": 2, "damage_base": 1, "damage_per_step": 1,
                            "damage_step_levels": 5, "attack_interval_ms": 1500},
            "great_grizzly": {"runtime_id": 1, "name": "Great Grizzly", "behavior": "brute",
                                "boss": True, "rare_site_only": True, "hp_base": 45,
                                "hp_per_level": 3, "damage_base": 4, "damage_per_step": 1,
                                "damage_step_levels": 3, "attack_interval_ms": 2100},
        }))
        world = {
            "width": 2, "height": 2, "tile_size": 16, "pixel_size": [32, 32],
            "tile_ids": [0, 0, 0, 0],
            "objects": [{"id": "prop_000", "asset": "tree", "x": 8, "y": 8}],
            "encounter_markers": [{"x": 8, "y": 8, "enemy": "wood_rat",
                                   "level_bonus": 0, "activation_radius": 20, "leash_radius": 40}],
        }
        for name in ("woodland_roads", "grove", "ridge"):
            (maps / f"{name}.json").write_text(json.dumps(world))
        (maps / "home_settlement.json").write_text(json.dumps({"props": []}))
        (maps / "tier1_districts.json").write_text(json.dumps({"grove": {"chunk": [0, -1]}}))
        (maps / "tier2_districts.json").write_text(json.dumps({"ridge": {"chunk": [0, -2]}}))
        self.editor_data = WorldBuilderData(self.root)

    def test_edits_round_trip_to_source_profile(self):
        self.editor_data.load_map("ridge")
        self.editor_data.set_tile(1, 0, 7)
        self.editor_data.set_prop("prop_000", "herb", 24, 8)
        self.editor_data.set_encounter(0, x=24, y=8, enemy="great_grizzly", level_bonus=12,
                                       activation_radius=30, leash_radius=64)
        self.editor_data.save()

        saved = json.loads((self.root / "assets/woodland/maps/tier2_districts.json").read_text())
        profile = saved["ridge"]
        self.assertEqual(profile["tile_overrides"], [{"x": 1, "y": 0, "tile": 7}])
        self.assertEqual(profile["props"], [{"id": "prop_000", "asset": "herb", "x": 24, "y": 8}])
        self.assertEqual(profile["encounters"], [{
            "slot": 0, "x": 24, "y": 8, "enemy": "great_grizzly", "level_bonus": 12,
            "activation_radius": 30, "leash_radius": 64,
        }])

    def test_added_and_removed_props_preserve_stable_slots(self):
        source_world = json.loads((self.root / "assets/woodland/maps/ridge.json").read_text())
        self.editor_data.load_map("ridge")
        self.assertEqual(self.editor_data.add_prop("herb", 16, 16), "prop_001")
        self.editor_data.remove_prop("prop_000")
        self.editor_data.save()

        profile = json.loads((self.root / "assets/woodland/maps/tier2_districts.json").read_text())["ridge"]
        apply_prop_overrides(source_world, profile)
        self.assertEqual([prop["id"] for prop in source_world["objects"]], ["prop_000", "prop_001"])
        self.assertTrue(source_world["objects"][0]["disabled"])
        self.assertEqual(source_world["objects"][1]["asset"], "herb")
        self.assertFalse(source_world["objects"][1]["disabled"])

    def test_builder_applies_source_overrides(self):
        world = {"width": 2, "height": 2, "tile_ids": [0, 0, 0, 0],
                 "encounter_markers": [{"x": 0, "y": 0, "enemy": "wood_rat"}]}
        profile = {"tile_overrides": [{"x": 1, "y": 1, "tile": 9}],
                   "encounters": [{"slot": 0, "enemy": "great_grizzly", "level_bonus": 11}]}
        apply_tile_overrides(world, profile)
        apply_encounter_overrides(world, profile)
        self.assertEqual(world["tile_ids"], [0, 0, 0, 9])
        self.assertEqual(world["encounter_markers"][0]["enemy"], "great_grizzly")
        self.assertEqual(world["encounter_markers"][0]["level_bonus"], 11)

    def test_new_boss_profile_is_saved_and_assignable(self):
        self.editor_data.load_map("ridge")
        enemy_id = self.editor_data.add_enemy_definition(
            "bog_wyrm", "Bog Wyrm", hp_base=70, hp_per_level=4,
            damage_base=5, damage_per_step=2, damage_step_levels=4,
            attack_interval_ms=2400)
        self.editor_data.set_encounter(0, enemy=enemy_id)
        self.editor_data.update_enemy_definition(
            enemy_id, "Bog Wyrm", hp_base=80, hp_per_level=4,
            damage_base=6, damage_per_step=2, damage_step_levels=4,
            attack_interval_ms=2400)
        self.editor_data.save()

        saved_definitions = json.loads((self.root / "assets/woodland/enemy_definitions.json").read_text())
        saved_map = json.loads((self.root / "assets/woodland/maps/tier2_districts.json").read_text())
        self.assertEqual(saved_definitions[enemy_id]["runtime_id"], 2)
        self.assertEqual(saved_definitions[enemy_id]["hp_base"], 80)
        self.assertEqual(saved_map["ridge"]["encounters"][0]["enemy"], enemy_id)

    def test_enemy_definition_ids_are_stable_and_contiguous(self):
        lookup, ordered = enemy_definition_ids(self.editor_data.enemy_definitions)
        self.assertEqual(lookup, {"wood_rat": 0, "great_grizzly": 1})
        self.assertEqual([definition["name"] for _, definition in ordered],
                         ["Wood Rat", "Great Grizzly"])

    def test_runtime_prop_table_is_fixed_capacity_and_padded(self):
        output = StringIO()
        emit_world_props(output, "testProps", [
            {"id": "prop_000", "asset": "tree", "x": 8, "y": 8},
            {"id": "prop_001", "asset": "tree", "x": 16, "y": 16, "disabled": True},
        ])
        lines = output.getvalue().splitlines()
        self.assertEqual(lines[0], "static const WorldProp testProps[320] = {")
        self.assertTrue(any(line.strip() == "{WORLD_PROP_DISABLED, 65535, 65535}," for line in lines))
        self.assertEqual(sum(line.strip().endswith("},") for line in lines), 320)

    def test_rejects_invalid_editor_values(self):
        self.editor_data.load_map("grove")
        with self.assertRaises(ValueError): self.editor_data.set_tile(2, 0, 1)
        with self.assertRaises(ValueError): self.editor_data.set_prop("prop_000", "missing", 8, 8)
        with self.assertRaises(ValueError): self.editor_data.set_encounter(0, enemy="white_tusk")

    def test_external_map_edit_is_not_overwritten(self):
        self.editor_data.load_map("ridge")
        path = self.editor_data.current["config_path"]
        self.editor_data.set_tile(0, 0, 7)
        path.write_text('{"external": true}')
        with self.assertRaisesRegex(ValueError, "changed outside"):
            self.editor_data.save()
        self.assertEqual(json.loads(path.read_text()), {"external": True})

    def test_detailed_frontier_rebuild_retains_editor_overrides(self):
        import build_frontier_maps as builder
        maps = self.root / "rebuilt_maps"
        shutil.copytree(ROOT / "assets/woodland/maps", maps)
        path = maps / "frontier_districts.json"
        source = json.loads(path.read_text())
        source["mossgate_market"]["tile_overrides"] = [{"x": 1, "y": 1, "tile": 21}]
        source["mossgate_market"]["encounters"] = [{"slot": 0, "enemy": "great_grizzly", "level_bonus": 14}]
        path.write_text(json.dumps(source))
        with patch.object(builder, "MAPS", maps), patch.object(builder, "PROFILE", path), \
                patch.object(builder, "RING", maps / "tier3_ring.json"), redirect_stdout(StringIO()):
            builder.build()
        rebuilt = json.loads((maps / "mossgate_market.json").read_text())
        self.assertEqual(rebuilt["tile_ids"][49], 21)
        self.assertEqual(rebuilt["encounter_markers"][0]["enemy"], "great_grizzly")
        self.assertEqual(rebuilt["encounter_markers"][0]["level_bonus"], 14)


class CaveLayoutTests(unittest.TestCase):
    def setUp(self):
        self.layout = json.loads((ROOT / "assets/woodland/maps/gloam_tunnels_layout.json").read_text())

    def test_compiler_preserves_current_runtime_cave(self):
        from cave_data import compile_layout
        expected = json.loads((ROOT / "assets/woodland/maps/gloam_tunnels.json").read_text())
        rules = json.loads((ROOT / "assets/woodland/game_rules.json").read_text())
        self.assertEqual(compile_layout(self.layout, rules=rules), expected)

    def test_floor_overrides_are_source_backed(self):
        from cave_data import compile_layout
        x, y = self.layout["entrance"]
        self.layout["tile_overrides"] = [{"x": x, "y": y, "floor": True, "variant": 2}]
        self.assertEqual(compile_layout(self.layout)["floor_variants"][y*48+x], 2)
        self.layout["tile_overrides"][0]["floor"] = False
        with self.assertRaisesRegex(ValueError, "placement outside"):
            compile_layout(self.layout)

    def test_isolated_floor_and_blocked_enemy_are_rejected(self):
        from cave_data import compile_layout, validate_navigation
        data = compile_layout(self.layout)
        spawns = json.loads((ROOT / "assets/woodland/cave_spawns.json").read_text())
        rules = json.loads((ROOT / "assets/woodland/game_rules.json").read_text())
        self.assertEqual(len(validate_navigation(data, spawns, rules)), sum(data["tiles"]))
        spawns[0]["x"] = spawns[0]["y"] = 8
        with self.assertRaisesRegex(ValueError, "enemy slot 1"):
            validate_navigation(data, spawns, rules)
        self.layout["tile_overrides"] = [{"x": 0, "y": 0, "floor": True, "variant": 0}]
        with self.assertRaisesRegex(ValueError, "unreachable floor"):
            validate_navigation(compile_layout(self.layout))

    def test_edited_cave_reaches_native_collision_and_navigation(self):
        from cave_data import compile_layout, validate_navigation, render_header
        self.layout["entrance"] = [23, 45]
        self.layout["mushrooms"][0] = [24, 46]
        self.layout["tile_overrides"] = [{"x": 23, "y": 45, "floor": True, "variant": 2}]
        rules = json.loads((ROOT / "assets/woodland/game_rules.json").read_text())
        spawns = json.loads((ROOT / "assets/woodland/cave_spawns.json").read_text())
        data = compile_layout(self.layout, rules=rules)
        validate_navigation(data, spawns, rules)
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            (folder / "cave_map.h").write_text(render_header(data))
            for name in ("cave.h", "game_rules.h"):
                shutil.copyfile(ROOT / "src" / name, folder / name)
            source = folder / "check.cpp"
            source.write_text('''#include "woodland_assets.h"
#include "cave.h"
#include <cassert>
bool walk(float gx,float gy) {
    float x=CAVE_ENTRY_X,y=CAVE_ENTRY_Y;
    for(int tick=0;tick<6000 && hypotf(x-gx,y-gy)>7;tick++) {
        float targetX,targetY;
        if(!caveNextPoint(x,y,gx,gy,targetX,targetY))return false;
        float dx=targetX-x,dy=targetY-y,distance=hypotf(dx,dy);
        if(distance==0)return false;
        moveCavePlayer(x,y,dx/distance*.6f,dy/distance*.6f);
    }
    return hypotf(x-gx,y-gy)<=7;
}
int main() {
    assert(CAVE_ENTRY_X==376 && CAVE_ENTRY_Y==728);
    assert(caveMushroomSpawns[0].x==392 && caveMushroomSpawns[0].y==744);
    assert(caveFloorVariants[45*48+23]==2);
    assert(caveCanWalk(CAVE_ENTRY_X,CAVE_ENTRY_Y));
    for(const auto &point:caveMushroomSpawns) assert(walk(point.x,point.y));
    for(const auto &point:caveFlintSpawns) assert(walk(point.x,point.y));
    assert(walk(CAVE_LADDER_X,CAVE_LADDER_Y));
    assert(walk(CAVE_BEAR_X,CAVE_BEAR_Y));
}
''')
            binary = folder / "check"
            subprocess.run(["g++", "-std=c++17", "-O2", "-I", str(ROOT / "src"),
                            str(source), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    unittest.main()