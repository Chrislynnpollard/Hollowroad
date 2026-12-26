"""Protect T0's identity and its unchanged connections to neighboring maps."""
import json
from pathlib import Path
import unittest

MAPS = Path(__file__).resolve().parents[1] / "assets/woodland/maps"


def load(name):
    return json.loads((MAPS / f"{name}.json").read_text())


class HomeSettlementTests(unittest.TestCase):
    def test_settlement_keeps_the_field_border_and_runtime_slots(self):
        home, field = load("woodland_roads"), load("woodland_field")
        self.assertEqual(home["spawn"], field["spawn"])
        self.assertEqual(home["quiet_zones"], field["quiet_zones"])
        self.assertEqual(home["encounter_markers"], field["encounter_markers"])
        self.assertEqual([p["id"] for p in home["objects"]], [p["id"] for p in field["objects"]])
        for y in range(48):
            for x in range(48):
                if x < 4 or y < 4 or x >= 44 or y >= 44:
                    self.assertEqual(home["tile_ids"][y*48+x], field["tile_ids"][y*48+x])
        for a, b in zip(home["objects"], field["objects"]):
            if min(b["x"], b["y"], 768-b["x"], 768-b["y"]) <= 64:
                self.assertEqual(a, b)

    def test_new_yard_is_unique_to_home(self):
        home = load("woodland_roads")
        self.assertEqual(sum(p["asset"] == "apple_tree" for p in home["objects"]), 2)
        self.assertEqual(sum(p["asset"].startswith("fence_broken") for p in home["objects"]), 5)
        for name in ("woodland_field", "oldwood_approach", "waystone_grove", "mosswatch_hollow",
                     "rootbound_trail", "fernwater_crossing", "bramble_den", "sunward_path",
                     "stonebloom_clearing", "slateback_reach"):
            with self.subTest(map=name):
                fences = [(p["x"],p["y"]) for p in load(name)["objects"] if p["asset"].startswith("fence_broken")]
                home_fences = [(p["x"],p["y"]) for p in home["objects"] if p["asset"].startswith("fence_broken")]
                self.assertNotEqual(fences, home_fences)

    def test_home_has_accessible_beginner_trees_and_higher_tiers(self):
        home = load("woodland_roads")
        trees = [p for p in home["objects"] if not p.get("disabled")]
        normal = [p for p in trees if p["asset"] in ("tree_dead", "tree_dead_a", "tree_dead_b")]
        self.assertGreaterEqual(len(normal), 20)
        spawn = home["spawn"]
        nearby = [p for p in normal if (p["x"]-spawn["x"])**2 + (p["y"]-spawn["y"])**2 <= 250**2]
        self.assertGreaterEqual(len(nearby), 12)
        for family in ("fir_sparse", "birch_sapling", "fir_dense"):
            self.assertTrue(any(p["asset"].startswith(family) for p in trees), family)
        tiled = json.loads((MAPS / "woodland_roads.tmj").read_text())
        tiled_props = next(layer for layer in tiled["layers"] if layer["name"] == "Props")["objects"]
        for prop, point in zip(home["objects"], tiled_props):
            self.assertEqual(point["name"], prop["asset"])


if __name__ == "__main__":
    unittest.main()
