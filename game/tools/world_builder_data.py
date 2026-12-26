"""Source-backed map editing operations for the desktop world builder."""

from __future__ import annotations

import json
import os
from pathlib import Path
import tempfile


PROP_SLOT_CAPACITY = 320


class WorldBuilderData:
    def __init__(self, root):
        self.pack = Path(root) / "assets" / "woodland"
        self.reload_catalog()
        self.current = None

    def reload_catalog(self):
        self.assets = set(json.loads((self.pack / "assets.json").read_text())["assets"])
        self.enemy_definitions_path = self.pack / "enemy_definitions.json"
        self.enemy_definitions_source = self.enemy_definitions_path.read_text()
        self.enemy_definitions = json.loads(self.enemy_definitions_source)
        self.enemy_definitions_dirty = False
        self.tier1_path = self.pack / "maps" / "tier1_districts.json"
        self.tier2_path = self.pack / "maps" / "tier2_districts.json"
        self.frontier_path = self.pack / "maps" / "tier3_ring.json"
        self.frontier_detail_path = self.pack / "maps" / "frontier_districts.json"
        self.frontier = json.loads(self.frontier_path.read_text()) if self.frontier_path.exists() else {}
        self.home_path = self.pack / "maps" / "home_settlement.json"
        self.tier1 = json.loads(self.tier1_path.read_text())
        self.tier2 = json.loads(self.tier2_path.read_text())
        self.home = json.loads(self.home_path.read_text())
        self.maps = [("woodland_roads", "T0 Home", "home", None)]
        self.maps.extend((name, f"T1 · {name.replace('_', ' ').title()}", "tier1", name)
                         for name in self.tier1)
        self.maps.extend((name, f"T2 · {name.replace('_', ' ').title()}", "tier2", name)
                         for name in self.tier2)
        self.maps.extend((name,f"T3 · {name.replace('_',' ').title()}","frontier",name) for name in self.frontier)
        self.maps.append(("hollowrest_graveyard", "Hollowrest Graveyard", "graveyard", None))

    def load_map(self, name):
        entry = next((item for item in self.maps if item[0] == name), None)
        if entry is None:
            raise KeyError(f"unknown world map: {name}")
        _, label, kind, profile_name = entry
        path = self.pack / "maps" / f"{name}.json"
        world = json.loads(path.read_text())
        if kind == "graveyard":
            config_path=self.pack / "maps/graveyard_district.json"
            document=json.loads(config_path.read_text())
            profile=document
        elif kind == "home":
            document = json.loads(self.home_path.read_text())
            profile = document
            config_path = self.home_path
        elif kind == "tier1":
            document = json.loads(self.tier1_path.read_text())
            profile = document[profile_name]
            config_path = self.tier1_path
        elif kind == "frontier":
            ring_document=json.loads(self.frontier_path.read_text())
            detail_document=json.loads(self.frontier_detail_path.read_text())
            config_path=self.frontier_detail_path if profile_name in detail_document else self.frontier_path
            document=detail_document if profile_name in detail_document else ring_document
            profile=document[profile_name]
        else:
            document = json.loads(self.tier2_path.read_text())
            profile = document[profile_name]
            config_path = self.tier2_path
        self.current = {
            "name": name, "label": label, "kind": kind, "profile_name": profile_name,
            "map_path": path, "world": world, "config_path": config_path,
            "document": document, "profile": profile,
            "original_source": config_path.read_text(),
        }
        return self.current

    @property
    def dirty(self):
        return (self.enemy_definitions_dirty or self.current is not None
                and self.current["document"] != json.loads(self.current["original_source"]))

    def set_tile(self, column, row, tile):
        current = self._current()
        world = current["world"]
        if not 0 <= column < world["width"] or not 0 <= row < world["height"]:
            raise ValueError("tile coordinate is outside the map")
        if not 0 <= tile < 24:
            raise ValueError("tile ID must be in the supported range 0..23")
        world["tile_ids"][row * world["width"] + column] = tile
        overrides = current["profile"].setdefault("tile_overrides", [])
        override = next((entry for entry in overrides
                         if entry.get("x") == column and entry.get("y") == row), None)
        if override is None:
            overrides.append({"x": column, "y": row, "tile": tile})
        else:
            override["tile"] = tile

    def set_prop(self, prop_id, asset, x, y):
        current = self._current()
        if asset not in self.assets:
            raise ValueError(f"unknown asset: {asset}")
        if not (0 <= int(x) <= 768 and 0 <= int(y) <= 768):
            raise ValueError("prop coordinates must stay inside the world")
        prop = next((entry for entry in current["world"]["objects"]
                     if entry["id"] == prop_id), None)
        if prop is None:
            raise ValueError(f"unknown prop slot: {prop_id}")
        prop["asset"], prop["x"], prop["y"] = asset, int(x), int(y)
        prop.pop("disabled", None)
        override = {key: value for key, value in prop.items()
                    if key in ("id", "asset", "x", "y", "landmark", "disabled")}
        self._save_prop_override(override)

    def add_prop(self, asset, x, y):
        current = self._current()
        if asset not in self.assets:
            raise ValueError(f"unknown asset: {asset}")
        if not (0 <= int(x) <= 768 and 0 <= int(y) <= 768):
            raise ValueError("prop coordinates must stay inside the world")
        objects = current["world"]["objects"]
        prop = next((entry for entry in objects if entry.get("disabled")), None)
        if prop is None:
            if len(objects) >= PROP_SLOT_CAPACITY:
                raise ValueError(f"prop slot capacity is {PROP_SLOT_CAPACITY}")
            prop_id = f"prop_{len(objects):03d}"
            if any(entry["id"] == prop_id for entry in objects):
                raise ValueError(f"prop slot already exists: {prop_id}")
            prop = {"id": prop_id}
            objects.append(prop)
        prop.update({"asset": asset, "x": int(x), "y": int(y)})
        prop.pop("disabled", None)
        prop_id = prop["id"]
        self._save_prop_override(prop.copy())
        return prop_id

    def remove_prop(self, prop_id):
        current = self._current()
        prop = next((entry for entry in current["world"]["objects"]
                     if entry["id"] == prop_id), None)
        if prop is None:
            raise ValueError(f"unknown prop slot: {prop_id}")
        if prop.get("landmark"):
            raise ValueError("landmark prop slots cannot be removed")
        prop["disabled"] = True
        self._save_prop_override({"id": prop_id, "disabled": True})

    def _save_prop_override(self, override):
        props = self._current()["profile"].setdefault("props", [])
        existing = next((entry for entry in props if entry["id"] == override["id"]), None)
        if existing is None:
            props.append(override)
        else:
            if "disabled" not in override:
                existing.pop("disabled", None)
            existing.update(override)

    def add_enemy_definition(self, identifier, name, *, hp_base, hp_per_level,
                             damage_base, damage_per_step, damage_step_levels,
                             attack_interval_ms, boss=True, rare_site_only=False):
        if not identifier or any(char not in "abcdefghijklmnopqrstuvwxyz0123456789_" for char in identifier):
            raise ValueError("enemy ID must use lowercase letters, digits, and underscores")
        if identifier in self.enemy_definitions:
            raise ValueError(f"enemy ID already exists: {identifier}")
        if not name or len(name) > 24 or not name.isascii() or not name.isprintable():
            raise ValueError("enemy name must contain 1 to 24 printable ASCII characters")
        values = (hp_base, hp_per_level, damage_base, damage_per_step,
                  damage_step_levels, attack_interval_ms)
        if not (1 <= hp_base <= 200 and 0 <= hp_per_level <= 8
                and hp_base + hp_per_level * 30 <= 255
                and 1 <= damage_base <= 60 and 0 <= damage_per_step <= 20
                and 1 <= damage_step_levels <= 30
                and 500 <= attack_interval_ms <= 10000):
            raise ValueError("enemy combat values are outside supported bounds")
        runtime_id = max(definition["runtime_id"] for definition in self.enemy_definitions.values()) + 1
        if runtime_id > 255:
            raise ValueError("enemy definition ID capacity reached")
        self.enemy_definitions[identifier] = {
            "runtime_id": runtime_id, "name": name,
            "behavior": "brute" if boss else "skirmisher", "boss": bool(boss),
            "rare_site_only": bool(rare_site_only) if boss else False, "hp_base": hp_base,
            "hp_per_level": hp_per_level, "damage_base": damage_base,
            "damage_per_step": damage_per_step, "damage_step_levels": damage_step_levels,
            "attack_interval_ms": attack_interval_ms,
        }
        self.enemy_definitions_dirty = True
        return identifier

    def update_enemy_definition(self, identifier, name, *, hp_base, hp_per_level,
                                damage_base, damage_per_step, damage_step_levels,
                                attack_interval_ms, boss=True, rare_site_only=False):
        existing = self.enemy_definitions.get(identifier)
        if existing is None:
            raise ValueError(f"unknown enemy ID: {identifier}")
        if not name or len(name) > 24 or not name.isascii() or not name.isprintable():
            raise ValueError("enemy name must contain 1 to 24 printable ASCII characters")
        if not (1 <= hp_base <= 200 and 0 <= hp_per_level <= 8
                and hp_base + hp_per_level * 30 <= 255
                and 1 <= damage_base <= 60 and 0 <= damage_per_step <= 20
                and 1 <= damage_step_levels <= 30
                and 500 <= attack_interval_ms <= 10000):
            raise ValueError("enemy combat values are outside supported bounds")
        existing.update({
            "name": name, "behavior": "brute" if boss else "skirmisher", "boss": bool(boss),
            "rare_site_only": bool(rare_site_only) if boss else False, "hp_base": hp_base,
            "hp_per_level": hp_per_level, "damage_base": damage_base,
            "damage_per_step": damage_per_step, "damage_step_levels": damage_step_levels,
            "attack_interval_ms": attack_interval_ms,
        })
        self.enemy_definitions_dirty = True
        return identifier

    def set_encounter(self, slot, **values):
        current = self._current()
        encounters = current["world"]["encounter_markers"]
        if not 0 <= slot < len(encounters):
            raise ValueError("encounter slot is outside the map")
        allowed = {"x", "y", "enemy", "level_bonus", "activation_radius", "leash_radius"}
        if values.keys() - allowed:
            raise ValueError("unsupported encounter fields")
        values.setdefault("x", encounters[slot]["x"])
        values.setdefault("y", encounters[slot]["y"])
        values.setdefault("enemy", encounters[slot].get("enemy", "wood_rat"))
        values.setdefault("level_bonus", encounters[slot].get("level_bonus", 0))
        values.setdefault("activation_radius", encounters[slot]["activation_radius"])
        values.setdefault("leash_radius", encounters[slot]["leash_radius"])
        if values["enemy"] not in self.enemy_definitions:
            raise ValueError(f"unsupported encounter type: {values['enemy']}")
        if not (0 <= values["x"] <= 768 and 0 <= values["y"] <= 768
                and 0 <= values["level_bonus"] <= 30
                and 4 <= values["activation_radius"] <= 120
                and 8 <= values["leash_radius"] <= 256):
            raise ValueError("encounter values are outside supported bounds")
        encounter = encounters[slot]
        encounter.update(values)
        overrides = current["profile"].setdefault("encounters", [])
        override = next((entry for entry in overrides if entry.get("slot") == slot), None)
        values = {"slot": slot, **{key: encounter[key] for key in allowed if key in values}}
        if override is None:
            overrides.append(values)
        else:
            override.update(values)

    def save(self):
        current = self._current()
        config_path = current["config_path"]
        if config_path.read_text() != current["original_source"]:
            raise ValueError("map source changed outside this editor; reload before saving")
        if self.enemy_definitions_dirty and self.enemy_definitions_path.read_text() != self.enemy_definitions_source:
            raise ValueError("enemy source changed outside this editor; reload before saving")
        self._atomic_save(config_path, current["document"])
        current["original_source"] = config_path.read_text()
        if self.enemy_definitions_dirty:
            self._atomic_save(self.enemy_definitions_path, self.enemy_definitions)
            self.enemy_definitions_source = self.enemy_definitions_path.read_text()
            self.enemy_definitions_dirty = False

    @staticmethod
    def _atomic_save(path, document):
        fd, temporary = tempfile.mkstemp(prefix=path.name, dir=path.parent)
        try:
            with os.fdopen(fd, "w", encoding="utf-8") as stream:
                json.dump(document, stream, indent=2)
                stream.write("\n")
            os.replace(temporary, path)
        finally:
            if os.path.exists(temporary):
                os.unlink(temporary)

    def _current(self):
        if self.current is None:
            raise RuntimeError("select a map before editing")
        return self.current


def apply_prop_overrides(world, profile):
    objects = world["objects"]
    by_id = {prop["id"]: prop for prop in objects}
    for override in profile.get("props", []):
        prop_id = override.get("id")
        if not isinstance(prop_id, str) or not prop_id.startswith("prop_"):
            raise ValueError("invalid prop slot: %r" % (override,))
        try:
            slot = int(prop_id[5:])
        except ValueError as error:
            raise ValueError("invalid prop slot: %r" % (override,)) from error
        if f"prop_{slot:03d}" != prop_id or slot > PROP_SLOT_CAPACITY - 1:
            raise ValueError("invalid prop slot: %r" % (override,))
        allowed = {"id", "asset", "x", "y", "landmark", "disabled"}
        if override.keys() - allowed:
            raise ValueError("unsupported prop override: %r" % (override,))
        prop = by_id.get(prop_id)
        if prop is None:
            if slot != len(objects) or slot != len(by_id):
                raise ValueError("new prop slots must be appended without gaps")
            if not all(key in override for key in ("asset", "x", "y")):
                raise ValueError("new prop slots require an asset and coordinates")
            prop = {"id": prop_id}
            objects.append(prop)
            by_id[prop_id] = prop
        if "disabled" in override and not isinstance(override["disabled"], bool):
            raise ValueError("prop disabled flag must be boolean")
        prop.update({key: value for key, value in override.items() if key != "id"})
        prop["disabled"] = override.get("disabled", False)


def apply_tile_overrides(world, profile):
    for override in profile.get("tile_overrides", []):
        x, y, tile = override.get("x"), override.get("y"), override.get("tile")
        if not (isinstance(x, int) and isinstance(y, int) and isinstance(tile, int)
                and 0 <= x < world["width"] and 0 <= y < world["height"] and 0 <= tile < 24):
            raise ValueError("invalid tile override: %r" % (override,))
        world["tile_ids"][y * world["width"] + x] = tile


def apply_encounter_overrides(world, profile):
    allowed = {"x", "y", "enemy", "level_bonus", "activation_radius", "leash_radius"}
    for override in profile.get("encounters", []):
        slot = override.get("slot")
        if not isinstance(slot, int) or not 0 <= slot < len(world["encounter_markers"]):
            raise ValueError("invalid encounter slot: %r" % (override,))
        fields = override.keys() - {"slot"}
        if fields - allowed:
            raise ValueError("unsupported encounter override: %r" % (override,))
        world["encounter_markers"][slot].update({key: override[key] for key in fields})
