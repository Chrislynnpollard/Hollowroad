import csv
from copy import deepcopy
import json
import os
import sys
import tempfile
import threading
import unittest
from pathlib import Path
from unittest.mock import patch

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

from PIL import Image, ImageChops
from PySide6.QtCore import QProcess
from PySide6.QtWidgets import QApplication, QFileDialog, QMessageBox
from companion_data import WoodlandProject
from dev_companion import Companion


class ProjectTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.project = WoodlandProject()

    def test_runtime_assets_and_map(self):
        self.assertEqual(self.project.map_image().size, tuple(self.project.world["pixel_size"]))
        self.assertGreater(len(self.project.images), 100)
        self.assertEqual(len(self.project.bank_positions()), 3)
        for name, image in self.project.images.items():
            self.assertEqual(image.size, tuple(self.project.manifest[name]["size"]))
            self.assertTrue(set(image.getchannel("A").tobytes()) <= {0, 255})

    def test_all_equipment_poses(self):
        weapons = [name for name, meta in self.project.manifest.items()
                   if meta.get("kind") == "equipment"
                   and meta.get("category") in {"sword", "bow", "staff", "axe"}]
        shields = [name for name, meta in self.project.manifest.items()
                   if meta.get("kind") == "equipment" and meta.get("category") == "shield"]
        for direction in ("north", "east", "south", "west"):
            for pose in ("idle", "action"):
                base = self.project.equipment_preview(direction, pose)
                for weapon in weapons:
                    armed = self.project.equipment_preview(direction, pose, weapon)
                    self.assertEqual(armed.size, (64, 64))
                    self.assertNotEqual(armed.tobytes(), base.tobytes(), weapon)
                for shield_name in shields:
                    defended = self.project.equipment_preview(direction, pose, None, shield_name)
                    self.assertNotEqual(defended.tobytes(), base.tobytes(), shield_name)
                for tier in range(1, 4):
                    armored = self.project.equipment_preview(
                        direction, pose, cloth_chest_tier=tier, cloth_pants_tier=tier)
                    self.assertNotEqual(armored.tobytes(), base.tobytes(),
                                        "%s %s cloth tier %d" % (direction, pose, tier))

        north = self.project.equipment_preview("north", "idle")
        weapon = self.project.equipment_preview("north", "idle", "equip_sword_short")
        shield = self.project.equipment_preview("north", "idle", None, "equip_shield_iron")
        weapon_bounds = ImageChops.difference(weapon, north).getbbox()
        shield_bounds = ImageChops.difference(shield, north).getbbox()
        self.assertIsNotNone(weapon_bounds)
        self.assertIsNotNone(shield_bounds)
        self.assertGreater((weapon_bounds[0] + weapon_bounds[2]) / 2, 32)
        self.assertLess((shield_bounds[0] + shield_bounds[2]) / 2, 32)

    def test_collision_reachability(self):
        image, reached, total = self.project.reachability_image()
        self.assertEqual(image.size, tuple(self.project.world["pixel_size"]))
        self.assertEqual(reached, total)
        self.assertGreater(total, 1000)

    def test_cave_map_resources_and_reachability(self):
        cave = self.project.map_image("cave")
        self.assertEqual(cave.size, (768, 768))
        expected = Image.open(self.project.directory / "previews" / "gloam_tunnels_map.png").convert("RGB")
        self.assertEqual(cave.convert("RGB").tobytes(), expected.tobytes())
        self.assertEqual(cave.getpixel((0, 0)), (0, 0, 0, 255))
        collision = self.project.cave_collision_image()
        self.assertEqual(collision.size, (768, 768))
        image, reached, total = self.project.reachability_image("cave")
        self.assertEqual(image.size, (768, 768))
        self.assertEqual(reached, total)
        resources = self.project.foraging_positions("cave")
        self.assertEqual(sum(kind == "mushroom" for kind, _, _ in resources), 12)
        self.assertEqual(sum(kind == "flint" for kind, _, _ in resources), 10)
        self.assertGreater(sum(kind == "herb" for kind, _, _ in self.project.foraging_positions()), 0)


class WindowTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.app = QApplication.instance() or QApplication([])

    def setUp(self):
        self.window = Companion()
        self.addCleanup(self.window.close)

    def test_startup_is_idle(self):
        self.assertIsNone(self.window.worker)
        self.assertFalse(self.window.connected)
        self.assertFalse(self.window.continuous.isChecked())
        self.assertEqual(self.window.duration.value(), 60)
        self.assertFalse(self.window.command_button.isEnabled())

    def test_game_data_typed_edit_search_and_validation(self):
        editor = self.window.game_data
        editor.populate(("Items", ["APPLE", "heal"]))
        self.assertIs(editor.editors.currentWidget(), editor.integer)
        self.assertLessEqual(editor.editors.maximumHeight(), 40)
        editor.integer.setValue(7)
        editor.apply_field()
        self.assertEqual(editor.store.documents["Items"]["APPLE"]["heal"], 7)
        self.assertTrue(editor.store.dirty)
        editor.search.setText("apple heal")
        self.assertFalse(editor.tree.currentItem().isHidden())
        editor.populate(("Monsters", ["wood_rat", "runtime_id"]))
        self.assertFalse(editor.apply_button.isEnabled())
        editor.store.documents["Gameplay"]["recovery"]["REST_START_PERCENT"] = 95
        with patch.object(editor, "rebuildRequested") as signal:
            editor.save_and_rebuild()
            signal.emit.assert_not_called()
        self.assertIn("Save failed", editor.status.text())

    def test_game_data_drop_and_placement_rows(self):
        editor = self.window.game_data
        rows = editor.store.documents["Drop Tables"]["ordinary"]
        count = len(rows)
        editor.populate(("Drop Tables", ["ordinary"]))
        editor.add_row()
        self.assertEqual(len(rows), count+1)
        editor.remove_row()
        self.assertEqual(len(rows), count)
        editor.populate(("Item Placements", []))
        editor.add_row()
        self.assertEqual(len(editor.store.documents["Item Placements"]), 1)
        self.assertTrue(editor.validate())

    def test_game_data_previews_draft_crafting_and_xp(self):
        from PySide6.QtWidgets import QTableWidget
        editor = self.window.game_data
        editor.populate(("Gameplay", ["crafting", "CHICKEN_HAT_FEATHERS"]))
        editor.integer.setValue(9)
        editor.apply_field()
        editor.show_balance_preview()
        self.assertIsNotNone(editor.balance_dialog)
        progression = editor.balance_dialog.findChild(QTableWidget, "levels")
        recipes = editor.balance_dialog.findChild(QTableWidget, "recipes")
        self.assertEqual(progression.rowCount(), 99)
        self.assertEqual(progression.item(1, 1).text(), "83")
        self.assertEqual(recipes.item(0, 2).text(), "9")
        editor.balance_dialog.close()

    def test_cave_builder_paints_and_undoes_one_stroke(self):
        from cave_editor import CaveBuilderWidget
        editor = CaveBuilderWidget(self.window.project, self.window)
        self.addCleanup(editor.close)
        self.assertIsNone(editor.validation_error)
        x, y = editor.store.documents["Cave Layout"]["entrance"]
        editor.tool_choice.setCurrentText("Paint floor")
        editor.variant_choice.setCurrentIndex(2)
        editor.map_clicked(x*16+8, y*16+8)
        editor.map_dragged((x+1)*16+8, y*16+8)
        editor.finish_stroke()
        self.assertEqual(len(editor.store.undo_stack), 1)
        self.assertEqual(editor.draft_data["floor_variants"][y*48+x], 2)
        editor.undo_edit()
        self.assertFalse(editor.store.dirty)
        self.assertEqual(editor.store.documents["Cave Layout"]["tile_overrides"], [])

    def test_cave_builder_blocks_disconnected_save(self):
        from cave_editor import CaveBuilderWidget
        editor = CaveBuilderWidget(self.window.project, self.window)
        self.addCleanup(editor.close)
        editor.tool_choice.setCurrentText("Paint floor")
        editor.map_clicked(8, 8)
        editor.finish_stroke()
        self.assertIn("unreachable floor", editor.validation_error)
        with patch.object(editor, "rebuildRequested") as signal:
            editor.save_and_rebuild()
            signal.emit.assert_not_called()
        self.assertIn("Save failed", editor.status.text())
        editor.undo_edit()
        self.assertIsNone(editor.validation_error)

    def test_cave_builder_shape_points_and_fixed_slots(self):
        editor = self.window.cave_builder
        editor.layer_choice.setCurrentText("Rooms")
        original = len(editor.store.documents["Cave Layout"]["rooms"][0]["polygon"])
        editor.selected_cell = (21, 43)
        editor.add_point()
        self.assertEqual(len(editor.store.documents["Cave Layout"]["rooms"][0]["polygon"]), original+1)
        editor.remove_point()
        self.assertEqual(len(editor.store.documents["Cave Layout"]["rooms"][0]["polygon"]), original)
        editor.layer_choice.setCurrentText("Corridors")
        editor.selected_cell = (18, 30)
        editor.add_point()
        points = editor.store.documents["Cave Layout"]["corridors"][0]["points"]
        self.assertTrue(all(start[0] == end[0] or start[1] == end[1] for start, end in zip(points, points[1:])))
        editor.undo_edit()
        editor.layer_choice.setCurrentText("Mushrooms")
        self.assertFalse(editor.add_button.isEnabled())
        self.assertFalse(editor.remove_button.isEnabled())

    def test_cave_rebuild_jobs_include_source_compilers(self):
        with patch.object(self.window, "run_jobs") as run:
            self.window.rebuild_world_maps()
        jobs = run.call_args.args[0]
        scripts = [Path(arguments[0]).name for _program, arguments in jobs]
        self.assertIn("build_cave_map.py", scripts)
        self.assertLess(scripts.index("build_cave_map.py"), scripts.index("generate_woodland_header.py"))

    def test_cave_builder_preserves_prop_asset_and_enemy_level(self):
        editor = self.window.cave_builder
        editor.layer_choice.setCurrentText("Props")
        props = editor.store.documents["Cave Layout"]["props"]
        index = next(index for index, row in enumerate(props) if row[0] != editor.prop_asset.itemText(0))
        editor.slot_choice.setCurrentIndex(editor.slot_choice.findData(index))
        original = deepcopy(props[index])
        self.assertEqual(editor.prop_asset.currentText(), original[0])
        editor.move_selected(original[1], original[2]+1)
        self.assertEqual(editor.store.documents["Cave Layout"]["props"][index][0], original[0])
        editor.undo_edit()
        editor.layer_choice.setCurrentText("Enemies")
        level = editor.store.documents["Cave Spawns"][0]["level"]
        editor.move_selected(7, 9)
        spawn = editor.store.documents["Cave Spawns"][0]
        self.assertEqual((spawn["x"], spawn["y"], spawn["level"]), (120, 152, level))
        self.assertFalse(editor.add_button.isEnabled())
        editor.undo_edit()

    def test_cave_builder_marks_the_selected_geometry_point(self):
        editor = self.window.cave_builder
        editor.layer_choice.setCurrentText("Corridors")
        point = editor.store.documents["Cave Layout"]["corridors"][0]["points"][0]
        self.assertIsNotNone(editor.source_marker)
        self.assertEqual(editor.source_marker.rect().x(), point[0]*16+1)
        self.assertGreaterEqual(editor.point_choice.minimumContentsLength(), 17)

    def test_game_data_undo_redo_and_change_review(self):
        from PySide6.QtWidgets import QTreeWidget
        editor = self.window.game_data
        editor.populate(("Items", ["APPLE", "heal"]))
        editor.integer.setValue(7)
        editor.apply_field()
        self.assertTrue(editor.undo_button.isEnabled())
        self.assertEqual(editor.changes_button.text(), "Changes (1)")
        editor.show_changes()
        changes = editor.changes_dialog.findChild(QTreeWidget, "pendingChanges")
        self.assertEqual(changes.topLevelItem(0).text(1), "4")
        self.assertEqual(changes.topLevelItem(0).text(2), "7")
        editor.changes_dialog.close()
        editor.undo_button.click()
        self.assertEqual(editor.store.value("Items", ["APPLE", "heal"]), 4)
        self.assertTrue(editor.redo_button.isEnabled())
        editor.redo_button.click()
        self.assertEqual(editor.store.value("Items", ["APPLE", "heal"]), 7)
        editor.revert_button.click()
        self.assertFalse(editor.store.dirty)
        editor.populate(("Item Placements", []))
        editor.add_row()
        editor.undo_edit()
        self.assertEqual(editor.store.documents["Item Placements"], [])
        editor.redo_edit()
        self.assertEqual(len(editor.store.documents["Item Placements"]), 1)

    def test_canvas_places_item_without_touching_source(self):
        editor = self.window.world_builder
        before = len(editor.placement_data.documents["Item Placements"])
        editor.tool_choice.setCurrentText("Place item")
        editor.map_clicked(300, 300)
        row = editor.placement_data.documents["Item Placements"][-1]
        self.assertEqual((row["x"], row["y"], row["item"]), (296, 296, "APPLE"))
        self.assertEqual(len(editor.visible_placements()), before+1)
        editor.remove_placement()
        self.assertEqual(len(editor.placement_data.documents["Item Placements"]), before)

    def test_world_builder_edits_t2_cells_props_and_spawns_in_memory(self):
        editor = self.window.world_builder
        self.assertEqual(editor.map_choice.count(), 49)
        self.assertGreaterEqual(editor.map_choice.findData("mossgate_market"),0)
        editor.map_choice.setCurrentIndex(editor.map_choice.findData("slateback_reach"))
        self.assertEqual(editor.data.current["world"]["chunk"], [0, -2])

        editor.tool_choice.setCurrentText("Paint tile")
        editor.tile_choice.setCurrentIndex(editor.tile_choice.findData(22))
        editor.map_clicked(40, 40)
        self.assertEqual(editor.data.current["world"]["tile_ids"][2 * 48 + 2], 22)

        editor.tool_choice.setCurrentText("Place prop")
        editor.prop_slot.setCurrentIndex(editor.prop_slot.findData("prop_092"))
        editor.prop_asset.setCurrentIndex(editor.prop_asset.findData("upland_herbs"))
        editor.map_clicked(300, 300)
        placed = next(prop for prop in editor.data.current["world"]["objects"]
                      if prop["id"] == "prop_092")
        self.assertEqual((placed["asset"], placed["x"], placed["y"]), ("upland_herbs", 296, 296))

        editor.tool_choice.setCurrentText("Place spawn")
        editor.spawn_slot.setCurrentIndex(0)
        editor.spawn_enemy.setCurrentIndex(editor.spawn_enemy.findData("great_grizzly"))
        editor.map_clicked(400, 400)
        spawn = editor.data.current["world"]["encounter_markers"][0]
        self.assertEqual((spawn["x"], spawn["y"], spawn["enemy"]), (408, 408, "great_grizzly"))

        enemy_id = editor.data.add_enemy_definition(
            "bog_wyrm", "Bog Wyrm", hp_base=70, hp_per_level=4,
            damage_base=5, damage_per_step=2, damage_step_levels=4,
            attack_interval_ms=2400)
        editor._populate_enemy_choices()
        self.assertGreaterEqual(editor.spawn_enemy.findData(enemy_id), 0)
        editor.spawn_enemy.setCurrentIndex(editor.spawn_enemy.findData(enemy_id))
        editor.apply_spawn()
        self.assertEqual(editor.data.current["world"]["encounter_markers"][0]["enemy"], enemy_id)

        editor.selected_cell = (10, 11)
        editor.prop_asset.setCurrentIndex(editor.prop_asset.findData("upland_herbs"))
        editor.add_prop_button.click()
        added = editor.data.current["world"]["objects"][-1]
        self.assertEqual((added["id"], added["asset"], added["x"], added["y"]),
                         ("prop_301", "upland_herbs", 168, 184))
        editor.remove_prop_button.click()
        self.assertTrue(added["disabled"])

    def test_live_marker_and_filtered_events(self):
        record = {"kind": "telemetry", "received_at": "2026-10-14T00:00:00+00:00", "device":
                  {"type": "state", "mode": "walking", "x": 100, "y": 200, "goal_x": 300,
                   "goal_y": 400, "hp": 10, "max_hp": 10, "skill": "Attack", "goal": "bank", "reason": "deposit"}}
        self.window.receive_record(record)
        self.window.refresh_live_view()
        self.assertEqual(self.window.hero_marker.pos().x(), 100)
        self.assertEqual(self.window.target_marker.pos().y(), 400)
        self.window.event_filter.setCurrentText("Banking")
        self.assertTrue(self.window.matches_filter({"kind": "telemetry", "device": {"type": "bank_deposit"}}))
        self.assertFalse(self.window.matches_filter({"kind": "telemetry", "device": {"type": "player_attack"}}))

    def test_cave_map_selector_and_live_marker(self):
        self.window.map_area.setCurrentIndex(1)
        self.assertEqual(self.window.scene.sceneRect().width(), 768)
        self.assertIn("cave props", self.window.map_label.text())
        self.assertEqual(len(self.window.overlay_items["Foraging"]), 22)
        self.assertEqual(len(self.window.overlay_items["Encounters"]), 1)
        self.window.receive_record({"kind": "telemetry", "device": {
            "type": "state", "mode": "cave", "inside_cave": 1, "x": 120, "y": 140,
            "goal_x": 240, "goal_y": 260}})
        self.window.refresh_live_view()
        self.assertTrue(self.window.hero_marker.isVisible())
        self.assertEqual(self.window.hero_marker.pos().x(), 120)
        self.window.map_area.setCurrentIndex(0)
        self.assertFalse(self.window.hero_marker.isVisible())

    def test_session_and_event_export(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "hero-20261014T000000Z-abcdef12-0001.jsonl"
            row = {"kind": "telemetry", "session": "abcdef123456", "received_at": "2026-10-14T00:00:00Z",
                   "device": {"type": "decision", "goal": "bank"}}
            source.write_text(json.dumps(row) + "\n")
            self.window.receive_record(row, str(source))
            exported = Path(directory) / "export.jsonl"
            with patch.object(QFileDialog, "getSaveFileName", return_value=(str(exported), "")):
                self.window.export_session()
            self.assertEqual(json.loads(exported.read_text()), row)
            csv_path = Path(directory) / "events.csv"
            with patch.object(QFileDialog, "getSaveFileName", return_value=(str(csv_path), "")):
                self.window.export_events()
            with csv_path.open() as stream:
                rows = list(csv.reader(stream))
            self.assertEqual(rows[1][1], "decision")

    def test_process_success_and_failure(self):
        self.window.run_jobs([(sys.executable, ["-c", "print('companion process test')"])], "test")
        self.assertTrue(self.window.process.waitForFinished(5000))
        self.assertFalse(self.window.job_busy)
        self.assertIn("COMPLETE: test", self.window.build_output.toPlainText())
        self.window.run_jobs([(sys.executable, ["-c", "raise SystemExit(3)"])], "test")
        self.assertTrue(self.window.process.waitForFinished(5000))
        self.assertFalse(self.window.job_busy)
        self.assertIn("exit code 3", self.window.build_output.toPlainText())

    def test_flash_waits_for_recorder_shutdown(self):
        from types import SimpleNamespace
        stop = threading.Event()
        self.window.worker = SimpleNamespace(stop=stop, isRunning=lambda: not stop.is_set())
        with patch.object(QMessageBox, "question", return_value=QMessageBox.StandardButton.Yes), \
                patch.object(self.window, "execute_flash") as flash:
            self.window.flash()
            self.assertTrue(stop.is_set())
            self.assertTrue(self.window.pending_flash)
            flash.assert_not_called()
            self.window.recording_finished()
            flash.assert_called_once()

    def test_memory_deltas_are_saved(self):
        self.window.metrics = {"ram": 100, "flash": 1000}
        self.window.job_output = "RAM: used 150 bytes\nFlash: used 900 bytes\n"
        with tempfile.TemporaryDirectory() as directory, patch("dev_companion.ROOT", Path(directory)):
            self.window.update_build_metrics()
            self.assertIn("+50 B", self.window.build_metrics.text())
            self.assertIn("-100 B", self.window.build_metrics.text())
            stored = json.loads((Path(directory) / "logs" / "companion-build-metrics.json").read_text())
            self.assertEqual(stored, {"ram": 150, "flash": 900})


if __name__ == "__main__":
    unittest.main()
