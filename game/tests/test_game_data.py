from copy import deepcopy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import shutil

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from game_data import (DROPS_PATH, ITEMS_PATH, RULES_PATH, GameDataStore,
                       render_items, render_rules, validate_items, validate_rules, preview_balance)


class GameDataTests(unittest.TestCase):
    def setUp(self):
        self.rules = json.loads((ROOT / RULES_PATH).read_text())

    def test_edit_reaches_compiled_rules(self):
        self.rules["movement"]["HERO_SPEED"] = 23.5
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "check.cpp"
            source.write_text(render_rules(self.rules)
                              + '\nstatic_assert(gameRules::HERO_SPEED == 23.5f);\nint main() {}\n')
            subprocess.run(["g++", "-std=c++17", "-fsyntax-only", str(source)], check=True)

    def test_invalid_rules_are_rejected(self):
        for group, name, value in (("movement", "HERO_SPEED", float("nan")),
                                   ("timers", "RAT_RESPAWN_MS", 0),
                                   ("economy", "AXE_PRICE", True),
                                   ("economy", "AXE_PRICE", 1.5),
                                   ("recovery", "REST_START_PERCENT", 95),
                                   ("progression", "XP_EXP_LEVEL_DIVISOR", 1.0),
                                   ("progression", "XP_STEP_DIVISOR", 1000.0),
                                   ("progression", "STARTING_HP", 101),
                                   ("crafting", "RUNE_RUNESTONE_COST", 0)):
            with self.subTest(name=name, value=value):
                document = deepcopy(self.rules)
                document[group][name] = value
                with self.assertRaises(ValueError):
                    validate_rules(document)
        document = deepcopy(self.rules)
        document["progression"].update(STARTING_HP=100, HP_PER_LEVEL=2)
        with self.assertRaisesRegex(ValueError, "HP exceeds"):
            validate_rules(document)

    def test_changed_crafting_costs_reach_shared_helpers(self):
        self.rules["crafting"]["RUNE_RUNESTONE_COST"] = 3
        self.rules["crafting"]["CHICKEN_HAT_FEATHERS"] = 9
        self.rules["crafting"]["CHICKEN_PANTS_FEATHERS"] = 14
        self.rules["progression"]["HP_PER_LEVEL"] = 2
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            (folder / "game_rules.h").write_text(render_rules(self.rules))
            for name in ("crafting.h", "progression.h", "activity.h"):
                shutil.copyfile(ROOT / "src" / name, folder / name)
            source = folder / "check.cpp"
            source.write_text('''#include "crafting.h"
#include "activity.h"
#include <cassert>
int main() {
    uint16_t stones=14, runes=0;
    assert(!canCraftBasicRunes(2,0));
    assert(canCraftBasicRunes(3,0));
    assert(craftBasicRunes(stones,runes)==4 && stones==2 && runes==4);
    assert(craftBasicRunes(stones,runes)==0);
    uint32_t feathers=23, hat=0, pants=0;
    assert(craftChickenHat(feathers,hat) && feathers==14);
    assert(craftChickenPants(feathers,pants) && feathers==0);
    assert(maximumHitpoints(10)==28);
}
''')
            binary = folder / "check"
            subprocess.run(["g++", "-std=c++17", str(source), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)

    def test_preview_uses_draft_rules_without_writing_source(self):
        before = (ROOT / "src/game_rules.h").read_bytes()
        preview = preview_balance(self.rules)
        self.assertEqual(len(preview["levels"]), 99)
        self.assertEqual(preview["levels"][1], {"level": 2, "total_xp": 83, "next_level_xp": 91, "max_hp": 11})
        self.assertEqual(preview["recipes"][0]["cost"], 6)
        self.rules["progression"]["XP_STEP_DIVISOR"] = 8.0
        self.rules["progression"]["HP_PER_LEVEL"] = 2
        self.rules["crafting"]["CHICKEN_HAT_FEATHERS"] = 9
        preview = preview_balance(self.rules)
        self.assertEqual(preview["levels"][1]["total_xp"], 41)
        self.assertEqual(preview["levels"][1]["max_hp"], 12)
        self.assertEqual(preview["recipes"][0]["cost"], 9)
        self.assertEqual((ROOT / "src/game_rules.h").read_bytes(), before)

    def test_item_values_and_drop_rows_generate(self):
        items = json.loads((ROOT / ITEMS_PATH).read_text())
        drops = json.loads((ROOT / DROPS_PATH).read_text())
        items["APPLE"]["heal"] = 7
        drops["ordinary"][0]["maximum"] = 11
        header = render_items(items, drops)
        self.assertIn("{7,0,2,0}", header)
        self.assertIn("{ITEM_GOLD,100,4,11}", header)
        for field, value in (("chance", 101), ("minimum", 12), ("item", "MISSING")):
            invalid = deepcopy(drops)
            invalid["ordinary"][0][field] = value
            with self.assertRaises(ValueError):
                validate_items(items, invalid)

    def test_project_catalog_validates(self):
        store = GameDataStore(ROOT)
        store.validate()
        self.assertFalse(store.dirty)
        store.set_value("Items", ["APPLE", "heal"], 7)
        self.assertTrue(store.dirty)
        self.assertEqual(store.value("Items", ["APPLE", "heal"]), 7)
        with self.assertRaises(ValueError):
            store.set_value("Monsters", ["wood_rat", "runtime_id"], 2)

    def test_authored_items_runtime(self):
        with tempfile.TemporaryDirectory() as directory:
            binary = Path(directory) / "runtime"
            subprocess.run(["g++", "-std=c++17", "-O2", str(ROOT / "tests/test_game_data_runtime.cpp"),
                            "-o", str(binary)], check=True)
            subprocess.run([str(binary), str(Path(directory) / "output")], check=True)

    def test_stale_source_is_not_overwritten(self):
        with tempfile.TemporaryDirectory() as directory:
            store = GameDataStore(ROOT)
            path = Path(directory) / "rules.json"
            path.write_text(store.originals["Gameplay"])
            store.paths["Gameplay"] = path
            store.set_value("Gameplay", ["movement", "HERO_SPEED"], 23.0)
            path.write_text('{"external": true}')
            with self.assertRaisesRegex(ValueError, "changed outside"):
                store.save()
            self.assertEqual(json.loads(path.read_text()), {"external": True})

    def test_edit_history_revert_and_pending_changes(self):
        store = GameDataStore(ROOT)
        store.set_value("Items", ["APPLE", "heal"], 7)
        self.assertEqual(store.pending_changes(), [{"document": "Items", "path": ["APPLE", "heal"],
                                                   "before": 4, "after": 7}])
        store.undo()
        self.assertEqual(store.value("Items", ["APPLE", "heal"]), 4)
        self.assertFalse(store.dirty)
        store.redo()
        self.assertEqual(store.value("Items", ["APPLE", "heal"]), 7)
        store.revert_field("Items", ["APPLE", "heal"])
        self.assertFalse(store.dirty)
        store.undo()
        self.assertEqual(store.value("Items", ["APPLE", "heal"]), 7)
        store.set_value("Items", ["APPLE", "heal"], 8)
        self.assertFalse(store.redo_stack)

    def test_removed_rows_are_undoable(self):
        store = GameDataStore(ROOT)
        original = deepcopy(store.documents["Drop Tables"]["ordinary"])
        store.edit_row("Drop Tables", ["ordinary"], 0)
        self.assertEqual(len(store.documents["Drop Tables"]["ordinary"]), len(original)-1)
        store.undo()
        self.assertEqual(store.documents["Drop Tables"]["ordinary"], original)
        store.redo()
        self.assertEqual(len(store.documents["Drop Tables"]["ordinary"]), len(original)-1)

    def test_cave_draft_validation_and_undo(self):
        store = GameDataStore(ROOT)
        x, y = store.documents["Cave Layout"]["entrance"]
        store.set_cave_tile(x, y, False)
        with self.assertRaisesRegex(ValueError, "placement outside"):
            store.validate()
        store.undo()
        store.validate()
        self.assertFalse(store.dirty)
        with self.assertRaisesRegex(ValueError, "dimensions"):
            store.set_value("Cave Layout", ["width"], 64)

    def test_cave_save_checks_fresh_external_enemy_data(self):
        store = GameDataStore(ROOT)
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            for name in ("Cave Layout", "Cave Spawns"):
                path = folder / (name.replace(" ", "_")+".json")
                path.write_text(store.originals[name])
                store.paths[name] = path
            x, y = store.documents["Cave Layout"]["entrance"]
            store.set_cave_tile(x, y, True, 2)
            before = store.paths["Cave Layout"].read_text()
            external = deepcopy(store.documents["Cave Spawns"])
            external[0].update(x=8, y=8)
            store.paths["Cave Spawns"].write_text(json.dumps(external))
            with self.assertRaisesRegex(ValueError, "enemy slot 1"):
                store.save()
            self.assertEqual(store.paths["Cave Layout"].read_text(), before)
            external = deepcopy(store.documents["Cave Spawns"])
            external[0]["level"] = 5
            store.paths["Cave Spawns"].write_text(json.dumps(external))
            self.assertEqual(store.save(), ["Cave Layout"])
            self.assertEqual(store.documents["Cave Spawns"][0]["level"], 5)

    def test_cave_brush_merges_at_history_capacity(self):
        store = GameDataStore(ROOT)
        for value in range(10, 110):
            store.set_value("Items", ["APPLE", "heal"], value)
        self.assertEqual(len(store.undo_stack), 100)
        x, y = store.documents["Cave Layout"]["entrance"]
        store.set_cave_tiles([(x, y)], True, 2)
        store.set_cave_tiles([(x+1, y)], True, 2, merge=True)
        store.set_cave_tiles([(x, y-1)], True, 2, merge=True)
        self.assertEqual(len(store.undo_stack), 100)
        store.undo()
        self.assertEqual(store.documents["Cave Layout"]["tile_overrides"], [])

    def test_undo_after_save_makes_a_new_pending_edit(self):
        store = GameDataStore(ROOT)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "items.json"
            path.write_text(store.originals["Items"])
            store.paths["Items"] = path
            store.set_value("Items", ["APPLE", "heal"], 7)
            self.assertEqual(store.save(), ["Items"])
            self.assertFalse(store.dirty)
            store.undo()
            self.assertTrue(store.dirty)
            self.assertEqual(store.pending_changes()[0]["before"], 7)
            self.assertEqual(json.loads(path.read_text())["APPLE"]["heal"], 7)


if __name__ == "__main__":
    unittest.main()