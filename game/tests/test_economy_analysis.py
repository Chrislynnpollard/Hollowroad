import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from analyze_economy import analyze


class EconomyAnalysisTests(unittest.TestCase):
    def test_reports_hourly_balances_and_sustained_zero_purchase_price(self):
        with tempfile.TemporaryDirectory(prefix="idleatom-economy-test-") as directory:
            path = Path(directory) / "telemetry.jsonl"
            records = [
                {"type": "simulator_seed", "seed": 17},
                {"type": "pickup", "name": "gold coins", "taken": 12},
                {"type": "surplus_sale", "gold_earned": 5},
                {"type": "shop_item_purchase", "price": 20},
                {"type": "wizard_purchase", "purchase": "Mend lesson", "price": 100, "amount": 1},
                {"type": "wizard_purchase", "purchase": "woodland balm", "price": 50, "amount": 10},
                {"type": "spell_cast", "text": "mend"},
                {"type": "spell_cast", "text": "fireblast"},
                {"type": "spell_damage", "damage": 2, "killed": 0},
                {"type": "spell_damage", "damage": 1, "killed": 1},
                {"type": "spell_material_found", "text": "ember_dust"},
                {"type": "spell_state", "learned": 3, "balm": 2, "ember_dust": 4},
                {"type": "death"},
                {"type": "state", "ms": 0, "gold": 0, "purchase_price": 20},
                {"type": "state", "ms": 60 * 60 * 1000, "gold": 100, "purchase_price": 0},
                {"type": "state", "ms": 3 * 60 * 60 * 1000, "gold": 500, "purchase_price": 0},
            ]
            path.write_text("".join(json.dumps(record) + "\n" for record in records))
            result = analyze(path)
            path.write_text("".join(json.dumps(record) + "\n" for record in records[:-1]))
            partial = analyze(path)

        self.assertEqual(result["seed"], 17)
        self.assertEqual(result["gold_pickups"], 12)
        self.assertEqual(result["sale_revenue"], 5)
        self.assertEqual(result["purchase_total"], 20)
        self.assertEqual(result["wizard_total"], 150)
        self.assertEqual(len(result["wizard_purchases"]), 2)
        self.assertEqual(result["spell_casts"], {"mend": 1, "fireblast": 1})
        self.assertEqual(result["spell_damage"], 3)
        self.assertEqual(result["spell_kills"], 1)
        self.assertEqual(result["material_finds"], {"ember_dust": 1})
        self.assertEqual(result["spell_pouch"], {"learned": 3, "balm": 2, "ember_dust": 4})
        self.assertEqual(result["deaths"], 1)
        self.assertEqual(result["first_sustained_zero_purchase_hour"], 1)
        self.assertEqual([point["hour"] for point in result["checkpoints"]], [1, 3])
        self.assertEqual(result["end_gold"], 500)
        self.assertEqual([point["hour"] for point in partial["checkpoints"]], [1])
        self.assertIsNone(partial["first_sustained_zero_purchase_hour"])


if __name__ == "__main__":
    unittest.main()
