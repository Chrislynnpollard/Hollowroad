"""Read authoritative map metadata and indexed sprites without modifying firmware."""

import json
from landscape import compose as compose_landscape, profile as landscape_profile, visual_tree, tile_asset, building_collisions
import re
from collections import deque
from pathlib import Path

from PIL import Image
from PIL import ImageDraw
import numpy as np

ROOT = Path(__file__).resolve().parents[1]

ARMOR_VARIANTS = {row['name'].lower(): row['base'].lower()
                  for row in json.loads((ROOT/'assets/woodland/armor_progression.json').read_text())}

ARMOR_VARIANTS.update({row['name'].lower():row['name'].lower() for row in json.loads((ROOT/'assets/woodland/early_rare_equipment.json').read_text())['armor']})
ARMOR_VARIANTS.update({row['name'].lower():row['name'].lower() for row in json.loads((ROOT/'assets/woodland/woodland_rare_equipment.json').read_text())['armor']})

ARMOR_PREVIEW_PRESETS = {
    "Scavenger vest": {"chest_item": "scavenger_vest"},
    "Trailwarden leggings": {"legs_item": "trailwarden_leggings"},
    "Runekeeper vestments": {"chest_item": "runekeeper_vestments"},
    "Ranger hood": {"head_item": "ranger_hood"},
    "Runestitched hood": {"head_item": "runestitched_hood"},
    "Iron kettle helm": {"head_item": "iron_kettle_helm"},
    "None": {},
    "Chicken set": {"chicken_hat": True, "chicken_pants": True},
    "Homespun cloth set": {"cloth_chest_tier": 1, "cloth_pants_tier": 1},
    "Woven cloth set": {"cloth_chest_tier": 2, "cloth_pants_tier": 2},
    "Enchanted cloth set": {"cloth_chest_tier": 3, "cloth_pants_tier": 3},
    "Leather set": {"cloth_chest_tier": 4, "leather_cap": True, "leather_pants": True},
    "Quarry Iron helm": {"quarry_helm": True},
    "Quarry Iron mail": {"cloth_chest_tier": 5},
    "Quarry Iron greaves": {"quarry_greaves": True},
    "Quarry Iron set": {"cloth_chest_tier": 5, "quarry_helm": True, "quarry_greaves": True},
}

for _row in json.loads((ROOT/'assets/woodland/armor_progression.json').read_text()):
    ARMOR_PREVIEW_PRESETS[_row['name'].replace('_',' ').title()] = {
        _row['slot'].lower()+'_item': _row['name'].lower()}


class WoodlandProject:
    def __init__(self, root=ROOT):
        self.root = Path(root)
        self.directory = self.root / "assets" / "woodland"
        self.reload()

    def reload(self):
        self.manifest = json.loads((self.directory / "assets.json").read_text())["assets"]
        self.index = json.loads((self.directory / "rgb565" / "index.json").read_text())["assets"]
        self.world = json.loads((self.directory / "maps" / "woodland_roads.json").read_text())
        self.cave = json.loads((self.directory / "maps" / "gloam_tunnels.json").read_text())
        self.collisions = json.loads((self.directory / "maps" / "collisions.json").read_text())["shapes"]
        compose_landscape(self.world, "woodland_roads")
        self.collisions.extend(building_collisions(self.world, self.manifest))
        palette = (self.directory / "rgb565" / "palette.bin").read_bytes()
        if len(palette) != 128:
            raise ValueError("Expected 64 RGB565 palette entries")
        self.palette = []
        for offset in range(0, 128, 2):
            color = int.from_bytes(palette[offset:offset + 2], "little")
            red, green, blue = color >> 11, (color >> 5) & 63, color & 31
            self.palette.append((red * 255 // 31, green * 255 // 63, blue * 255 // 31))
        self.images = {}
        for name, info in self.index.items():
            data = (self.directory / "rgb565" / info["file"]).read_bytes()
            width, height = info["width"], info["height"]
            if len(data) != width * height or any(value >= 64 for value in data):
                raise ValueError("Invalid indexed sprite: " + name)
            rgba = bytes(component for value in data
                         for component in (*self.palette[value], 0 if value == 0 else 255))
            self.images[name] = Image.frombytes("RGBA", (width, height), rgba)
        if len(self.world["tile_ids"]) != self.world["width"] * self.world["height"]:
            raise ValueError("Map tile count does not match its dimensions")
        if len(self.cave["tiles"]) != self.cave["width"] * self.cave["height"]:
            raise ValueError("Cave tile count does not match its dimensions")

    def map_dimensions(self, area="world"):
        if area == "cave":
            return tuple(value * self.cave["tile_size"] for value in (self.cave["width"], self.cave["height"]))
        return tuple(self.world["pixel_size"])

    def map_image(self, area="world", cave_data=None):
        if area == "cave":
            data = self.cave if cave_data is None else cave_data
            tile_size = data["tile_size"]
            columns = data["width"]
            rows = data["height"]
            width, height = columns*tile_size, rows*tile_size
            image = Image.new("RGBA", (width, height), (0, 0, 0, 255))
            floor_assets = ("cave_floor_plain", "cave_floor_pebbles",
                            "cave_floor_cracks", "cave_floor_damp")
            edge_assets = ("cave_edge_north", "cave_edge_east",
                           "cave_edge_south", "cave_edge_west")
            directions = ((0, -1), (1, 0), (0, 1), (-1, 0))
            for index, tile in enumerate(data["tiles"]):
                if not tile:
                    continue
                column, row = index % columns, index // columns
                position = (column * tile_size, row * tile_size)
                variation = data["floor_variants"][index]
                image.alpha_composite(self.images[floor_assets[variation]], position)
                for edge_asset, (dx, dy) in zip(edge_assets, directions):
                    neighbor_x, neighbor_y = column + dx, row + dy
                    if (neighbor_x < 0 or neighbor_y < 0 or neighbor_x >= columns or neighbor_y >= rows
                            or not data["tiles"][neighbor_y * columns + neighbor_x]):
                        image.alpha_composite(self.images[edge_asset], position)
            for asset, x, y in data["props"]:
                self._composite_centered(image, asset, x * tile_size + tile_size // 2,
                                         y * tile_size + tile_size // 2)
            for x, y in data["mushrooms"]:
                self._composite_centered(image, "cave_mushrooms", x * tile_size + tile_size // 2,
                                         y * tile_size + tile_size // 2)
            for x, y in data["flint"]:
                self._composite_centered(image, "flint_shards", x * tile_size + tile_size // 2,
                                         y * tile_size + tile_size // 2)
            self._composite_centered(image, "cave_ladder_up", *data["ladder"])
            return image
        tile_size = self.world["tile_size"]
        columns = self.world["width"]
        image = Image.new("RGBA", tuple(self.world["pixel_size"]), (0, 0, 0, 255))
        scenery = compose_landscape(self.world, "woodland_roads")
        scenic_profile = landscape_profile("woodland_roads")
        for index, tile in enumerate(scenery if scenery is not None else self.world["tile_ids"]):
            key = tile_asset(scenic_profile['theme'],tile,index%self.world['width'],index//self.world['width'],scenic_profile['seed']) if scenery is not None else "tile_%02d" % tile
            sprite = self.images[key]
            image.alpha_composite(sprite, ((index % columns) * tile_size, (index // columns) * tile_size))
        for prop in sorted(self.world["objects"], key=lambda value: value["y"]):
            if prop.get("disabled"): continue
            asset = visual_tree(prop["asset"], prop["x"], prop["y"], scenic_profile["seed"]) if scenic_profile else prop["asset"]
            pivot = self.manifest[asset]["pivot"]
            image.alpha_composite(self.images[asset], (prop["x"] - pivot[0], prop["y"] - pivot[1]))
        return image

    def _composite_centered(self, image, asset, x, y):
        sprite = self.images[asset]
        pivot = self.manifest[asset]["pivot"]
        image.alpha_composite(sprite, (x - pivot[0], y - pivot[1]))

    def cave_collision_image(self):
        tile_size = self.cave["tile_size"]
        columns = self.cave["width"]
        width, height = self.map_dimensions("cave")
        image = Image.new("RGBA", (width, height), (0, 0, 0, 0))
        draw = ImageDraw.Draw(image)
        for index, tile in enumerate(self.cave["tiles"]):
            if tile == 0:
                x = (index % columns) * tile_size
                y = (index // columns) * tile_size
                draw.rectangle((x, y, x + tile_size - 1, y + tile_size - 1), fill=(209, 45, 65, 90))
        return image

    def foraging_positions(self, area="world"):
        if area == "cave":
            tile_size = self.cave["tile_size"]
            positions = [("mushroom", x * tile_size + tile_size // 2, y * tile_size + tile_size // 2)
                         for x, y in self.cave["mushrooms"]]
            positions.extend(("flint", x * tile_size + tile_size // 2, y * tile_size + tile_size // 2)
                             for x, y in self.cave["flint"])
            return positions
        foraging_assets = {"mushroom_patch", "fern_patch", "gloam_mushrooms", "thorn_bush"}
        return [("herb" if item["asset"] in {"fern_patch", "thorn_bush"} else "mushroom",
                 item["x"], item["y"])
                for item in self.world["objects"] if item["asset"] in foraging_assets]

    def bank_positions(self):
        return [tuple(position) for position in self.world["bank_chests"]]

    def equipped_hero(self, style, direction, state, equipment=None):
        name = "hero_%s_%s_%s" % (style, direction, state)
        image = self.images[name].copy()
        if equipment:
            meta = self.manifest[equipment]
            hero_pivot = self.manifest[name]["pivot"]
            offset = (hero_pivot[0] - meta["pivot"][0], hero_pivot[1] - meta["pivot"][1])
            image.alpha_composite(self.images[equipment], offset)
        return image

    def equipment_preview(self, direction, state, weapon=None, shield=None,
                          cloth_chest_tier=0, cloth_pants_tier=0,
                          chicken_hat=False, chicken_pants=False,
                          leather_cap=False, leather_pants=False,
                          quarry_helm=False, quarry_greaves=False, head_item=None, chest_item=None, legs_item=None):
        name = "hero_base_%s_%s" % (direction, state)
        attachments = json.loads((self.directory / "equipment_attachments.json").read_text())
        facing = ("north", "east", "south", "west").index(direction)
        pose = ("idle", "action").index(state)
        image = Image.new("RGBA", (64, 64))
        foot = (32, 54)

        def layer(asset, dx=0, dy=0, mirror=False):
            pivot = self.manifest[asset]["pivot"]
            sprite = self.images[asset]
            if mirror:
                sprite = sprite.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
            image.alpha_composite(sprite, (foot[0] + dx - pivot[0], foot[1] + dy - pivot[1]))

        def held(asset, slot, mirror):
            gx, gy = attachments["grips"][asset]
            if mirror:
                gx = self.images[asset].width - 1 - gx
            hx, hy = attachments[slot][pose][facing]
            pivot = self.manifest[asset]["pivot"]
            layer(asset, hx + pivot[0] - gx, hy + pivot[1] - gy, mirror)

        if shield and facing == 0:
            held(shield, "off_hand", attachments["shield_mirror"][facing])
        layer(name)
        legs_item=ARMOR_VARIANTS.get(legs_item,legs_item)
        chest_item=ARMOR_VARIANTS.get(chest_item,chest_item)
        head_item=ARMOR_VARIANTS.get(head_item,head_item)
        if legs_item:
            layer("equip_%s_%s_%s" % (legs_item, direction, state))
        elif quarry_greaves:
            layer("equip_quarry_greaves_%s_%s" % (direction, state))
        elif leather_pants:
            layer("equip_leather_pants_%s_%s" % (direction, state))
        elif cloth_pants_tier:
            layer("equip_cloth_pants_%d_%s_%s" % (cloth_pants_tier, direction, state))
        elif chicken_pants:
            layer("equip_chicken_pants_%s_%s" % (direction, state))
        if chest_item:
            layer("equip_%s_%s_%s" % (chest_item, direction, state))
        elif cloth_chest_tier:
            if cloth_chest_tier >= 5:
                layer("equip_quarry_mail_%s_%s" % (direction, state))
            elif cloth_chest_tier == 4:
                layer("equip_leather_jacket_%s_%s" % (direction, state))
            else:
                layer("equip_cloth_chest_%d_%s_%s" % (cloth_chest_tier, direction, state))
        if head_item:
            layer("equip_%s_%s_%s" % (head_item, direction, state))
        elif quarry_helm:
            layer("equip_quarry_helm_%s_%s" % (direction, state))
        elif leather_cap:
            layer("equip_leather_cap_%s_%s" % (direction, state))
        elif chicken_hat:
            layer("equip_chicken_hat_%s_%s" % (direction, state))
        if weapon:
            held(weapon, "main_hand", attachments["weapon_mirror"][facing])
        if shield and facing != 0:
            held(shield, "off_hand", attachments["shield_mirror"][facing])
        return image

    def walkable(self, x, y):
        width, height = self.world["pixel_size"]
        blocked = (x < 4) | (y < 4) | (x > width - 4) | (y > height - 4)
        for bank_x, bank_y in self.bank_positions():
            blocked |= (x > bank_x-16) & (x < bank_x+16) & (y > bank_y-12) & (y < bank_y+8)
        for shape in self.collisions:
            if shape["shape"] == "ellipse":
                cx, cy = shape["center"]
                rx, ry = shape["radii"]
                blocked |= ((x-cx)/(rx+4))**2 + ((y-cy)/(ry+4))**2 < 1
            else:
                left, top, span_x, span_y = shape["rect"]
                blocked |= (x > left-4) & (x < left+span_x+4) & (y > top-4) & (y < top+span_y+4)
        return ~blocked

    def reachability_image(self, area="world"):
        if area == "cave":
            tile_size = self.cave["tile_size"]
            rows, columns = self.cave["height"], self.cave["width"]
            open_cells = np.asarray(self.cave["tiles"], dtype=np.uint8).reshape(rows, columns) != 0
            seen = np.zeros((rows, columns), dtype=bool)
            entrance_x, entrance_y = self.cave["entrance"]
            start = (entrance_y // tile_size, entrance_x // tile_size)
            pending = deque([start])
            seen[start] = True
            while pending:
                row, column = pending.popleft()
                for dy, dx in ((-1, 0), (0, 1), (1, 0), (0, -1)):
                    next_row, next_column = row + dy, column + dx
                    if (0 <= next_row < rows and 0 <= next_column < columns
                            and open_cells[next_row, next_column] and not seen[next_row, next_column]):
                        seen[next_row, next_column] = True
                        pending.append((next_row, next_column))
            rgba = np.zeros((rows, columns, 4), dtype=np.uint8)
            rgba[seen] = (34, 181, 122, 75)
            rgba[open_cells & ~seen] = (236, 153, 37, 180)
            rgba[~open_cells] = (209, 45, 65, 120)
            image = Image.fromarray(rgba).resize((columns * tile_size, rows * tile_size), Image.Resampling.NEAREST)
            return image, int(seen.sum()), int(open_cells.sum())
        width, height = self.world["pixel_size"]
        rows, columns = height // 8, width // 8
        y, x = np.mgrid[0:rows, 0:columns] * 8 + 4
        open_cells = self.walkable(x, y)
        east = self.walkable(x+4, y)
        south = self.walkable(x, y+4)
        seen = np.zeros((rows, columns), dtype=bool)
        spawn = self.world["spawn"]
        start = (spawn["y"] // 8, spawn["x"] // 8)
        if not open_cells[start]:
            candidates = np.argwhere(open_cells)
            start = tuple(candidates[np.argmin(np.sum((candidates-np.array(start))**2, axis=1))])
        pending = deque([start])
        seen[start] = True
        while pending:
            row, column = pending.popleft()
            for dy, dx in ((-1, 0), (0, 1), (1, 0), (0, -1)):
                next_row, next_column = row+dy, column+dx
                if not (0 <= next_row < rows and 0 <= next_column < columns):
                    continue
                edge = east[row, min(column, next_column)] if dx else south[min(row, next_row), column]
                if edge and open_cells[next_row, next_column] and not seen[next_row, next_column]:
                    seen[next_row, next_column] = True
                    pending.append((next_row, next_column))
        rgba = np.zeros((rows, columns, 4), dtype=np.uint8)
        rgba[seen] = (34, 181, 122, 75)
        rgba[open_cells & ~seen] = (236, 153, 37, 180)
        rgba[~open_cells] = (209, 45, 65, 120)
        return Image.fromarray(rgba).resize((width, height), Image.Resampling.NEAREST), int(seen.sum()), int(open_cells.sum())
