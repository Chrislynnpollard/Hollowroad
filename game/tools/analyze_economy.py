#!/usr/bin/env python3
"""Summarize gold balances and upgrade spending from simulator JSONL telemetry."""

from __future__ import annotations

import argparse
import json
from pathlib import Path

HOUR_MS = 60 * 60 * 1000
CHECKPOINTS_HOURS = (1, 3, 6, 12, 24, 48, 72)
ITEM_NAMES = {
    3: "wood shield", 4: "iron shield", 5: "chipped sword", 6: "short sword",
    7: "bow", 17: "Mosswatch Fangblade", 18: "Waystone Longbow",
    19: "Bramblethorn Staff", 20: "Stonebloom Axe",
    22: "cloth chest I", 23: "cloth chest II", 24: "cloth chest III",
    25: "cloth pants I", 26: "cloth pants II", 27: "cloth pants III",
}


def analyze(path: Path) -> dict:
    states = []
    purchases = []
    wizard_purchases = []
    spell_casts = {}
    spell_damage = 0
    spell_kills = 0
    material_finds = {}
    spell_pouch = {}
    gold_pickups = 0
    sale_revenue = 0
    deaths = 0
    seed = None
    equipment_by_ms = {}
    skills = {}

    with path.open(encoding="utf-8") as stream:
        for line in stream:
            try:
                event = json.loads(line)
            except json.JSONDecodeError:
                continue
            kind = event.get("type")
            if kind == "simulator_seed":
                seed = event.get("seed")
            elif kind == "skill":
                skills[event.get("name", "?")] = event.get("level")
            elif kind == "equipment":
                equipment_by_ms[event.get("ms", 0)] = event
            elif kind == "state":
                states.append({**event, "skills": skills.copy()})
            elif kind == "shop_item_purchase":
                purchases.append(event)
            elif kind == "wizard_purchase":
                wizard_purchases.append(event)
            elif kind == "spell_cast":
                spell = event.get("text", "unknown")
                spell_casts[spell] = spell_casts.get(spell, 0) + 1
            elif kind == "spell_damage":
                spell_damage += event.get("damage", 0)
                spell_kills += bool(event.get("killed"))
            elif kind == "spell_material_found":
                material = event.get("text", "unknown")
                material_finds[material] = material_finds.get(material, 0) + 1
            elif kind == "spell_state":
                spell_pouch = {
                    "learned": event.get("learned", 0),
                    "balm": event.get("balm", 0),
                    "ember_dust": event.get("ember_dust", 0),
                }
            elif kind == "death":
                deaths += 1
            elif kind == "pickup" and event.get("name") == "gold coins":
                gold_pickups += event.get("taken", 0)
            elif kind == "surplus_sale":
                sale_revenue += event.get("gold_earned", 0)

    if not states:
        raise ValueError(f"{path}: no state snapshots found")

    for state in states:
        equipment = equipment_by_ms.get(state.get("ms"), {})
        state["equipment"] = equipment

    duration_ms = states[-1].get("ms", 0)
    quiet_start = None
    quiet_hours = 2
    for state in states:
        if state.get("purchase_price", 0) == 0:
            if quiet_start is None:
                quiet_start = state["ms"]
            if state["ms"] - quiet_start >= quiet_hours * HOUR_MS:
                break
        else:
            quiet_start = None
    else:
        quiet_start = None

    checkpoints = []
    for hour in CHECKPOINTS_HOURS:
        target_ms = hour * HOUR_MS
        if target_ms > duration_ms:
            if hour != 24 or duration_ms < 23 * HOUR_MS:
                continue
            state = states[-1]
        else:
            state = next((item for item in reversed(states) if item.get("ms", 0) <= target_ms), None)
        if state is None:
            continue
        checkpoints.append({
            "hour": hour if target_ms > duration_ms else state.get("ms", 0) / HOUR_MS,
            "gold": state.get("gold", 0),
            "purchase_price": state.get("purchase_price", 0),
            "attack": state["skills"].get("Attack"),
            "woodcutting": state["skills"].get("Woodcutting"),
            "tier": state.get("biome_tier", 0),
            "chunk": (state.get("chunk_x", 0), state.get("chunk_y", 0)),
            "equipment": {
                key: state["equipment"].get(key)
                for key in ("sword", "shield", "bow", "axe", "cloth_chest", "cloth_pants")
            },
        })

    return {
        "file": str(path),
        "seed": seed,
        "duration_hours": duration_ms / HOUR_MS,
        "gold_pickups": gold_pickups,
        "sale_revenue": sale_revenue,
        "deaths": deaths,
        "end_gold": states[-1].get("gold", 0),
        "peak_gold": max(state.get("gold", 0) for state in states),
        "purchases": purchases,
        "wizard_purchases": wizard_purchases,
        "wizard_total": sum(purchase.get("price", 0) for purchase in wizard_purchases),
        "spell_casts": spell_casts,
        "spell_damage": spell_damage,
        "spell_kills": spell_kills,
        "material_finds": material_finds,
        "spell_pouch": spell_pouch,
        "purchase_total": sum(purchase.get("price", 0) for purchase in purchases),
        "first_sustained_zero_purchase_hour": (
            quiet_start / HOUR_MS if quiet_start is not None else None
        ),
        "checkpoints": checkpoints,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="+", type=Path, help="simulator telemetry JSONL files")
    args = parser.parse_args()

    for log in args.logs:
        result = analyze(log)
        print(f"{log}: seed={result['seed']} duration={result['duration_hours']:.2f}h "
              f"end={result['end_gold']}g peak={result['peak_gold']}g "
              f"gold_pickups={result['gold_pickups']}g sales={result['sale_revenue']}g "
              f"purchases={len(result['purchases'])} total_spent={result['purchase_total']}g "
              f"wizard_spent={result['wizard_total']}g deaths={result['deaths']}")
        if result["spell_casts"] or result["spell_pouch"]:
            print(f"  spells: casts={result['spell_casts']} damage={result['spell_damage']} "
                  f"kills={result['spell_kills']} material_finds={result['material_finds']} "
                  f"pouch={result['spell_pouch']}")
        quiet = result["first_sustained_zero_purchase_hour"]
        if quiet is not None:
            print(f"  No desired gear purchase for 2h from {quiet:.2f}h (firewood may still be bought).")
        for state in result["checkpoints"]:
            print(f"  {state['hour']:4.1f}h: {state['gold']:>5}g, next={state['purchase_price']:>3}g, "
                  f"Attack={state['attack']}, Woodcutting={state['woodcutting']}, "
                  f"tier={state['tier']} chunk={state['chunk']} gear={state['equipment']}")
        for purchase in result["wizard_purchases"]:
            print(f"  wizard at {purchase.get('ms', 0) / HOUR_MS:.2f}h: "
                  f"{purchase.get('purchase')} x{purchase.get('amount', 1)} for {purchase.get('price')}g")
        for purchase in result["purchases"]:
            print(f"  purchase at {purchase.get('ms', 0) / HOUR_MS:.2f}h: "
                  f"{ITEM_NAMES.get(purchase.get('item'), 'item ' + str(purchase.get('item')))} "
                  f"for {purchase.get('price')}g")


if __name__ == "__main__":
    main()
