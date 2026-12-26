import json
from pathlib import Path
import struct
import sys
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "simulator"))

from save_transfer import checksum, package_from_event, validate_package, write_simulator_nvs
from run_batch import summarize_telemetry


class SimulatorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temporary = tempfile.TemporaryDirectory(prefix="idleatom-simulator-test-")
        cls.addClassCleanup(cls.temporary.cleanup)
        cls.binary = Path(cls.temporary.name) / "sim_device"
        subprocess.run([
            "g++", "-std=c++17", "-O2", str(ROOT / "tools" / "simulator" / "device.cpp"),
            "-o", str(cls.binary),
        ], check=True)

    def test_mossgate_destination_and_inn(self):
        binary=Path(self.temporary.name)/"test_mossgate"
        subprocess.run(["g++","-std=c++17","-O2",str(ROOT/"tests/test_mossgate_runtime.cpp"),"-o",str(binary)],check=True)
        subprocess.run([str(binary),str(Path(self.temporary.name)/"mossgate")],check=True,capture_output=True)

    def test_walk_in_town_bank(self):
        binary=Path(self.temporary.name)/"test_town_bank"
        subprocess.run(["g++","-std=c++17","-O2",str(ROOT/"tests/test_town_bank_runtime.cpp"),"-o",str(binary)],check=True)
        subprocess.run([str(binary),str(Path(self.temporary.name)/"town_bank")],check=True,capture_output=True)
        subprocess.run([str(binary),str(Path(self.temporary.name)/"town_bank"),"restore"],check=True,capture_output=True)

    def test_town_lamp_light_and_rest(self):
        binary=Path(self.temporary.name)/"test_town_lamps"
        subprocess.run(["g++","-std=c++17","-O2",str(ROOT/"tests/test_town_lamps_runtime.cpp"),"-o",str(binary)],check=True)
        subprocess.run([str(binary),str(Path(self.temporary.name)/"town_lamps")],check=True,capture_output=True)

    def test_toad_tongue_attack(self):
        binary=Path(self.temporary.name)/"test_toad_tongue"
        subprocess.run(["g++","-std=c++17","-O2",str(ROOT/"tests/test_toad_tongue_runtime.cpp"),"-o",str(binary)],check=True)
        subprocess.run([str(binary),str(Path(self.temporary.name)/"tongue")],check=True,capture_output=True)

    def test_frontier_maps_drops_and_material_banking(self):
        directory = Path(self.temporary.name) / "frontier"
        binary = Path(self.temporary.name) / "test_frontier"
        subprocess.run(["g++", "-std=c++17", "-O2", str(ROOT / "tests/test_frontier_runtime.cpp"),
                        "-o", str(binary)], check=True)
        subprocess.run([str(binary), str(directory)], check=True, capture_output=True)

    def test_zone1_runtime_transitions_cache_and_saved_startup(self):
        root = Path(self.temporary.name) / "zone1"
        root.mkdir()
        binary = root / "test_zone1_runtime"
        subprocess.run([
            "g++", "-std=c++17", "-O2", str(ROOT / "tests/test_zone1_runtime.cpp"),
            "-o", str(binary),
        ], check=True)
        args = [str(binary), str(root / "output"), str(root / "save.nvs")]
        subprocess.run(args, check=True, capture_output=True)
        subprocess.run(args + ["restore"], check=True, capture_output=True)

    def test_logging_camp_discovery_and_saved_reward(self):
        root = Path(self.temporary.name) / "logging_camp"
        root.mkdir()
        binary = root / "test_logging_camp"
        subprocess.run([
            "g++", "-std=c++17", "-O2", str(ROOT / "tests/test_logging_camp_runtime.cpp"),
            "-o", str(binary),
        ], check=True)
        args = [str(binary), str(root / "output"), str(root / "save.nvs")]
        subprocess.run(args, check=True, capture_output=True)
        subprocess.run(args + ["restore"], check=True, capture_output=True)
        subprocess.run(args + ["reborn"], check=True, capture_output=True)
        subprocess.run(args + ["generation"], check=True, capture_output=True)
        subprocess.run(args + ["reborn"], check=True, capture_output=True)
        subprocess.run(args + ["legacy"], check=True, capture_output=True)
        subprocess.run(args + ["restore"], check=True, capture_output=True)
        subprocess.run(args + ["reborn"], check=True, capture_output=True)

    def test_wizard_and_all_style_spells(self):
        root = Path(self.temporary.name) / "spells"
        root.mkdir()
        binary = root / "test_spells"
        subprocess.run(["g++", "-std=c++17", "-O2", str(ROOT / "tests/test_spells_runtime.cpp"),
                        "-o", str(binary)], check=True)
        subprocess.run([str(binary), str(root / "frames"), str(root / "save.nvs")],
                       check=True, capture_output=True)

    def test_day_night_cycle_and_dark_enemy_respawns(self):
        binary = Path(self.temporary.name) / "test_day_night"
        subprocess.run([
            "g++", "-std=c++17", "-O2", str(ROOT / "tests/test_day_night.cpp"),
            "-o", str(binary),
        ], check=True)
        subprocess.run([str(binary)], check=True)
        runtime_binary = Path(self.temporary.name) / "test_day_night_runtime"
        subprocess.run([
            "g++", "-std=c++17", "-O2", str(ROOT / "tests/test_day_night_runtime.cpp"),
            "-o", str(runtime_binary),
        ], check=True)
        subprocess.run([
            str(runtime_binary), str(Path(self.temporary.name) / "night-frames"),
            str(Path(self.temporary.name) / "night-save.nvs"),
        ], check=True, capture_output=True)

    def test_gathering_effects_and_tool_cadence(self):
        root=Path(self.temporary.name)/"gathering"
        root.mkdir()
        binary=root/"test_gathering"
        subprocess.run(["g++","-std=c++17","-O2",str(ROOT/"tests/test_gathering_runtime.cpp"),"-o",str(binary)],check=True)
        subprocess.run([str(binary),str(root/"frames"),str(root/"save.nvs")],check=True,capture_output=True)

    def test_autonomous_challenge_route_and_cautious_return(self):
        root = Path(self.temporary.name) / "challenge"
        root.mkdir()
        binary = root / "test_challenge_runtime"
        subprocess.run([
            "g++", "-std=c++17", "-O2", str(ROOT / "tests/test_challenge_runtime.cpp"),
            "-o", str(binary),
        ], check=True)
        subprocess.run([
            str(binary), str(root / "output"), str(root / "save.nvs"),
        ], check=True, capture_output=True)

    def test_menu_inventory_taps_and_retirement(self):
        root = Path(self.temporary.name) / "menu"
        root.mkdir()
        binary = root / "test_menu_runtime"
        subprocess.run([
            "g++", "-std=c++17", "-O2", str(ROOT / "tests/test_menu_runtime.cpp"),
            "-o", str(binary),
        ], check=True)
        result = subprocess.run([
            str(binary), str(root / "output"), str(root / "save.nvs"),
        ], check=True, capture_output=True, text=True)
        self.assertIn("PASS: tap menu", result.stdout)

    def test_tier2_north_map_selection_and_resources(self):
        root = Path(self.temporary.name) / "tier2"
        root.mkdir()
        binary = root / "test_tier2"
        subprocess.run([
            "g++", "-std=c++17", "-O2", str(ROOT / "tests/test_tier2.cpp"),
            "-o", str(binary),
        ], check=True)
        result = subprocess.run([str(binary)], check=True, capture_output=True, text=True)
        self.assertIn("PASS: T2 map selection", result.stdout)

    def test_whole_world_resource_and_facility_access(self):
        binary = Path(self.temporary.name) / "test_world_layout"
        subprocess.run([
            "g++", "-std=c++17", "-O2", str(ROOT / "tests/test_world_layout.cpp"),
            "-o", str(binary),
        ], check=True)
        subprocess.run([str(binary)], check=True, capture_output=True)

    def test_tier2_ring_transitions_and_saved_startup(self):
        root = Path(self.temporary.name) / "tier2-ring"
        root.mkdir()
        binary = root / "test_tier2_runtime"
        subprocess.run([
            "g++", "-std=c++17", "-O2", str(ROOT / "tests/test_tier2_runtime.cpp"),
            "-o", str(binary),
        ], check=True)
        args = [str(binary), str(root / "output"), str(root / "save.nvs")]
        subprocess.run(args, check=True, capture_output=True)
        subprocess.run(args + ["restore"], check=True, capture_output=True)

    def run_simulator(self, directory, nvs, input_text=""):
        directory.mkdir(parents=True, exist_ok=True)
        return subprocess.run([
            str(self.binary), str(directory), str(nvs), "--headless-frames", "3",
        ], input=input_text, text=True, capture_output=True, check=True)

    def test_eight_x_speedrun_keeps_complete_telemetry(self):
        root = Path(self.temporary.name)
        output = root / "speedrun"
        output.mkdir()
        result = subprocess.run([
            str(self.binary), str(output), str(root / "speedrun.nvs"),
            "--headless-frames", "450",
        ], input="SPEED 8\n", text=True, capture_output=True, check=True)
        self.assertIn("SIM_DONE frames=450", result.stdout)
        records = [json.loads(line) for line in (output / "telemetry.jsonl").read_text().splitlines()]
        self.assertGreater(len(records), 1000)
        self.assertEqual(max(record.get("dropped", 0) for record in records), 0)
        sequences = [record["seq"] for record in records]
        self.assertTrue(all(right == left + 1 for left, right in zip(sequences, sequences[1:])))

    def test_ninety_six_x_turbo_keeps_events_and_throttles_snapshots(self):
        root = Path(self.temporary.name)
        output = root / "turbo"
        output.mkdir()
        result = subprocess.run([
            str(self.binary), str(output), str(root / "turbo.nvs"),
            "--headless-frames", "150",
        ], input="SPEED 96\n", text=True, capture_output=True, check=True)
        self.assertIn("SIM_DONE frames=150", result.stdout)
        records = [json.loads(line) for line in (output / "telemetry.jsonl").read_text().splitlines()]
        self.assertEqual(max(record.get("dropped", 0) for record in records), 0)
        sequences = [record["seq"] for record in records]
        self.assertTrue(all(right == left + 1 for left, right in zip(sequences, sequences[1:])))
        states = [record["ms"] for record in records if record.get("type") == "state"]
        self.assertGreater(len(states), 10)
        self.assertTrue(any(right - left >= 20000 for left, right in zip(states, states[1:])))
        equipment = next(record for record in records if record.get("type") == "equipment")
        self.assertTrue({"chicken_hat", "chicken_pants", "armor_rating"} <= equipment.keys())
        resources = next(record for record in records if record.get("type") == "resources")
        self.assertTrue({"arrows", "runes", "runestones", "chicken_feathers"} <= resources.keys())
        chickens = [record for record in records
                    if record.get("type") == "enemy" and record.get("kind") == "chicken"]
        self.assertEqual(len(chickens), 4 * len(states))
        self.assertTrue(all("respawn_remaining_ms" in chicken for chicken in chickens))
        decision = next(record for record in records if record.get("type") == "decision")
        self.assertTrue({"hp", "max_hp", "distance", "chunk_x", "target_kind", "hero_index",
                         "preferred_skill", "journey", "selection_rule", "target_engaged"} <= decision.keys())
        path_plan = next(record for record in records if record.get("type") == "path_plan")
        self.assertTrue({"reachable", "weighted_cost", "start_cell", "goal_cell",
                         "decision_generation"} <= path_plan.keys())

    def test_decision_summary_reports_context_time_and_path_outcomes(self):
        log_path = Path(self.temporary.name) / "decision-summary.jsonl"
        records = [
            {"type": "decision", "ms": 100, "hero_index": 0, "goal": "enemy",
             "reason": "combat_training", "preferred_skill": "Attack",
             "journey": "explore_grove", "selection_rule": "highest_level_then_nearest",
             "target_kind": "mistcap_sprout"},
            {"type": "path_plan", "ms": 100, "reachable": True},
            {"type": "decision", "ms": 250, "hero_index": 0, "goal": "camp",
             "reason": "low_hp_recovery", "preferred_skill": "Attack",
             "journey": "return_home", "selection_rule": "goal_priority", "target_kind": "none"},
            {"type": "path_plan", "ms": 250, "reachable": False,
             "failure_reason": "disconnected"},
            {"type": "stuck", "ms": 400},
        ]
        log_path.write_text("".join(json.dumps(record) + "\n" for record in records), encoding="utf-8")
        summary = summarize_telemetry(log_path, 500)
        self.assertIsNone(summary["death"])
        decisions = summary["decision_summary"]
        self.assertEqual(decisions["transitions"], 2)
        self.assertEqual([row["duration_ms"] for row in decisions["time_by_decision"]], [250, 150])
        self.assertEqual(decisions["time_by_decision"][0]["journey"], "return_home")
        paths = decisions["path_plans"]
        self.assertEqual((paths["total"], paths["reachable"], paths["unreachable"]), (2, 1, 1))
        self.assertEqual(paths["unreachable_reasons"], {"disconnected": 1})
        self.assertEqual(paths["stuck"], 1)

    def test_simulator_seed_varies_initial_enemy_layout(self):
        root = Path(self.temporary.name)
        enemy_layouts = []
        for seed in (101, 202):
            output = root / f"seed-{seed}"
            result = subprocess.run([
                str(self.binary), str(output), str(root / f"seed-{seed}.nvs"),
                "--headless-frames", "150", "--seed", str(seed),
            ], input="SPEED 96\n", text=True, capture_output=True, check=True)
            self.assertIn("SIM_DONE frames=150", result.stdout)
            records = [json.loads(line) for line in (output / "telemetry.jsonl").read_text().splitlines()]
            seed_event = next(record for record in records if record.get("type") == "simulator_seed")
            self.assertEqual(seed_event["seed"], seed)
            enemy_layouts.append(tuple(
                (record.get("id"), record.get("level"), record.get("x"), record.get("y"))
                for record in records if record.get("type") == "enemy"
            ))
        self.assertNotEqual(enemy_layouts[0], enemy_layouts[1])

    def test_batch_isolated_frame_limited_runs(self):
        output = Path(self.temporary.name) / "batch"
        subprocess.run([sys.executable, str(ROOT / "tools/simulator/run_batch.py"),
                        str(output), "--runs", "2", "--frames", "2", "--speed", "1",
                        "--seed", "42"], check=True, capture_output=True, text=True)
        summary = json.loads((output / "summary.json").read_text())
        self.assertEqual([run["seed"] for run in summary["runs"]], [42, 43])
        self.assertTrue(all(run["reason"] == "frame_limit" and run["frames"] == 2
                            and run["death"] is None for run in summary["runs"]))
        for index in (1, 2):
            run = output / f"run-{index:04d}"
            self.assertTrue((run / "telemetry.jsonl").exists())
            self.assertTrue((run / "preferences.bin").exists())
            self.assertTrue((run / "sd").exists())

    def test_batch_stops_on_first_death(self):
        output = Path(self.temporary.name) / "batch-death"
        subprocess.run([sys.executable, str(ROOT / "tools/simulator/run_batch.py"),
                        str(output), "--runs", "1", "--frames", "1000", "--speed", "96",
                        "--seed", "1"], check=True, capture_output=True, text=True)
        run = json.loads((output / "summary.json").read_text())["runs"][0]
        self.assertEqual(run["reason"], "death")
        self.assertLess(run["frames"], 1000)
        self.assertEqual(run["death"]["type"], "death")
        self.assertEqual(run["death"]["ms"], run["game_ms"])
        self.assertEqual(run["death"]["dropped"], 0)

    def test_death_detection(self):
        binary = Path(self.temporary.name) / "test_simulator_death"
        subprocess.run(["g++", "-std=c++17", "-O2", str(ROOT / "tests/test_simulator_death.cpp"),
                        "-o", str(binary)], check=True)
        subprocess.run([str(binary), str(Path(self.temporary.name) / "death")],
                       check=True, capture_output=True)
        records = [json.loads(line) for line in
               (Path(self.temporary.name) / "death" / "telemetry.jsonl").read_text().splitlines()]
        self.assertTrue(any(record.get("type") == "death" for record in records))
        self.assertEqual(max(record.get("dropped", 0) for record in records), 0)

    def test_real_firmware_frame_and_save_transfer_round_trip(self):
        root = Path(self.temporary.name)
        first_output = root / "first"
        first_nvs = root / "first.nvs"
        result = self.run_simulator(first_output, first_nvs, "FOCUS_COMBAT\nSERIAL v\n")
        self.assertIn("SIM_DONE frames=3", result.stdout)
        self.assertEqual((first_output / "screen.rgb565").stat().st_size, 135 * 240 * 2)
        self.assertTrue(json.loads((first_output / "screen-text.json").read_text()))

        records = [json.loads(line) for line in (first_output / "telemetry.jsonl").read_text().splitlines()]
        state = next(record for record in records if record.get("type") == "state")
        self.assertEqual(state["max_hp"], 10)
        self.assertGreater(state["suggestion_remaining_ms"], 3500000)
        self.assertEqual((state["chunk_x"], state["chunk_y"], state["biome_tier"]), (0, 0, 0))
        export = next(record for record in records if record.get("type") == "save_export")
        package = package_from_event(export)
        self.assertEqual(validate_package(package)["save"], export["save"])
        saved_progress = bytearray.fromhex(package["entries"]["save"])
        struct.pack_into("<I", saved_progress, 8, 83)
        package["entries"]["save"] = saved_progress.hex()
        package["checksum_sha256"] = checksum(package["entries"])

        imported_nvs = root / "imported.nvs"
        write_simulator_nvs(package, imported_nvs)
        encoded = imported_nvs.read_bytes()
        count = struct.unpack_from("<I", encoded)[0]
        self.assertEqual(count, 7)
        self.assertEqual(validate_package(package)["account"], export["account"])

        second_output = root / "second"
        second = self.run_simulator(second_output, imported_nvs)
        self.assertIn("SIM_DONE frames=3", second.stdout)
        records = [json.loads(line) for line in (second_output / "telemetry.jsonl").read_text().splitlines()]
        self.assertTrue(any(record.get("type") == "skill" and record.get("name") == "Attack"
                    and record.get("xp") == 83 and record.get("level") == 2 for record in records))

    def test_package_checksum_rejects_modified_saved_bytes(self):
        package = {
            "format": "idleatom-save-v1",
            "entries": {key: "00" for key in ("save", "bank", "packed", "bankcredit", "activity", "generation")},
        }
        package["checksum_sha256"] = checksum(package["entries"])
        package["entries"]["save"] = "01"
        with self.assertRaisesRegex(ValueError, "checksum"):
            validate_package(package)

    def test_legacy_save_package_and_soulbound_account_checksum(self):
        entries = {key: "00" for key in ("save", "bank", "packed", "bankcredit", "activity", "generation")}
        package = {"format":"idleatom-save-v1", "entries":entries, "checksum_sha256":checksum(entries)}
        self.assertEqual(validate_package(package),entries)
        entries["account"]="0100"
        package["checksum_sha256"]=checksum(entries)
        self.assertEqual(validate_package(package)["account"],"0100")
        entries["account"]="0200"
        with self.assertRaisesRegex(ValueError,"checksum"):
            validate_package(package)

    def test_reset_order_stops_firmware_before_erasing_save(self):
        source = (ROOT / "tools" / "sim_device.py").read_text()
        restart = source[source.index("    def restart_simulator"):
                         source.index("    def reset_hero")]
        self.assertLess(restart.index('self.process.write(b"QUIT\\n")'),
                        restart.index("self.nvs_path.unlink(missing_ok=True)"))
        reset = source[source.index("    def reset_hero"):
                       source.index("    def import_save_package")]
        self.assertIn("self.restart_simulator(clear_save=True)", reset)


if __name__ == "__main__":
    unittest.main()
