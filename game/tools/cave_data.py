"""Import-safe compilation and validation of authored cave geometry."""

from __future__ import annotations

from copy import deepcopy
from collections import deque
import math

WIDTH = HEIGHT = 48
TILE_SIZE = 16


def integer(value, low, high):
    return type(value) is int and low <= value <= high


def tile_point(point, label, boundary=False):
    high = WIDTH if boundary else WIDTH-1
    if not isinstance(point, (list, tuple)) or len(point) != 2 or not all(integer(value, 0, high) for value in point):
        raise ValueError(f"{label}: expected a tile coordinate in 0..{high}")
    return tuple(point)


def inside(x, y, polygon):
    odd = False
    for (ax, ay), (bx, by) in zip(polygon, polygon[1:]+polygon[:1]):
        if (ay > y) != (by > y) and x < (bx-ax)*(y-ay)/(by-ay)+ax:
            odd = not odd
    return odd


def compile_layout(layout, assets=None, check_placements=True, rules=None):
    if not isinstance(layout, dict):
        raise ValueError("cave layout must be an object")
    if any(type(layout.get(key)) is not int for key in ("width", "height", "tile_size")) or (
            layout["width"], layout["height"], layout["tile_size"]) != (WIDTH, HEIGHT, TILE_SIZE):
        raise ValueError("cave layout must remain 48x48 at 16 pixels per tile")
    rooms = layout.get("rooms")
    if not isinstance(rooms, list) or not 1 <= len(rooms) <= 64:
        raise ValueError("cave requires 1..64 rooms")
    for room in rooms:
        if not isinstance(room, dict):
            raise ValueError("room must be an object with a polygon")
        polygon = room.get("polygon")
        if not isinstance(polygon, list) or not 3 <= len(polygon) <= 128:
            raise ValueError("room polygons require 3..128 vertices")
        for point in polygon:
            tile_point(point, "room vertex", boundary=True)
        area = sum(ax*by-bx*ay for (ax, ay), (bx, by) in zip(polygon, polygon[1:]+polygon[:1]))
        if area == 0:
            raise ValueError("room polygon has zero area")
    floor = {(x, y) for y in range(HEIGHT) for x in range(WIDTH)
             if any(inside(x+.5, y+.5, room["polygon"]) for room in rooms)}
    passages = set()
    corridors = layout.get("corridors")
    if not isinstance(corridors, list) or len(corridors) > 128:
        raise ValueError("invalid corridor list")
    for corridor in corridors:
        if not isinstance(corridor, dict):
            raise ValueError("corridor must be an object with points and width")
        width = corridor.get("width")
        points = corridor.get("points")
        if not integer(width, 2, 8) or not isinstance(points, list) or not 2 <= len(points) <= 128:
            raise ValueError("corridors require 2..128 points and width 2..8")
        for point in points:
            tile_point(point, "corridor point")
        for (ax, ay), (bx, by) in zip(points, points[1:]):
            if ax != bx and ay != by:
                raise ValueError("corridor segments must be orthogonal")
            for y in range(min(ay, by), max(ay, by)+1):
                for x in range(min(ax, bx), max(ax, bx)+1):
                    passages.update((x+dx, y+dy) for dy in range(width) for dx in range(width))
    floor.update(passages)
    if any(not (0 <= x < WIDTH and 0 <= y < HEIGHT) for x, y in floor):
        raise ValueError("floor outside world bounds")
    overrides = layout.get("tile_overrides", [])
    if not isinstance(overrides, list) or len(overrides) > WIDTH*HEIGHT:
        raise ValueError("invalid cave tile override list")
    by_cell = {}
    for override in overrides:
        if not isinstance(override, dict) or override.keys() != {"x", "y", "floor", "variant"}:
            raise ValueError("cave tile overrides require x, y, floor and variant")
        point = tile_point([override["x"], override["y"]], "tile override")
        if type(override["floor"]) is not bool or not integer(override["variant"], 0, 3) or point in by_cell:
            raise ValueError("invalid or duplicate cave tile override")
        by_cell[point] = override
        if override["floor"]:
            floor.add(point)
        else:
            floor.discard(point)
    for key in ("crack_patches", "damp_patches"):
        patches = layout.get(key)
        if not isinstance(patches, list) or len(patches) > 128:
            raise ValueError(f"invalid {key}")
        for patch in patches:
            if not isinstance(patch, list) or len(patch) != 3 or not integer(patch[2], 0, 48):
                raise ValueError(f"invalid {key} radius")
            tile_point(patch[:2], key)
    props = layout.get("props")
    if not isinstance(props, list) or len(props) > 255:
        raise ValueError("cave props exceed runtime capacity")
    for prop in props:
        if not isinstance(prop, list) or len(prop) != 3 or not isinstance(prop[0], str):
            raise ValueError("invalid cave prop")
        name, x, y = prop
        tile_point([x, y], "cave prop")
        if not name or any(character not in "abcdefghijklmnopqrstuvwxyz0123456789_" for character in name):
            raise ValueError("invalid cave prop asset ID")
        if assets is not None and name not in assets:
            raise ValueError(f"unknown cave prop asset: {name}")
        if check_placements and (x, y) in passages:
            raise ValueError("decorations must leave connecting passages open")
    for kind, count in (("mushrooms", 12), ("flint", 10)):
        points = layout.get(kind)
        if not isinstance(points, list) or len(points) != count:
            raise ValueError(f"preserve the {count} stable {kind} slots")
        for point in points:
            tile_point(point, kind)
        if len(set(map(tuple, points))) != count:
            raise ValueError(f"duplicate {kind} placements")
    for key in ("entrance", "ladder"):
        tile_point(layout.get(key), key)
    for point in layout["mushrooms"]+layout["flint"]+[layout["ladder"], layout["entrance"]]+[prop[1:] for prop in props]:
        if check_placements and tuple(point) not in floor:
            raise ValueError(f"placement outside cave floor: {point}")
    variants = []
    for y in range(HEIGHT):
        for x in range(WIDTH):
            edge = any((x+dx, y+dy) not in floor for dx, dy in ((0, -1), (1, 0), (0, 1), (-1, 0)))
            variant = 1 if edge and (x*7+y*11) % 3 else 0
            if any((x-cx)**2+(y-cy)**2 <= radius*radius for cx, cy, radius in layout["crack_patches"]):
                variant = 2
            if any((x-cx)**2+(y-cy)**2 <= radius*radius for cx, cy, radius in layout["damp_patches"]):
                variant = 3
            if (x, y) in by_cell:
                variant = by_cell[(x, y)]["variant"]
            variants.append(variant if (x, y) in floor else 0)
    rare = []
    if rules is not None:
        cave = rules["cave"]
        rare.append({"id": "dark_grizzly", "x": cave["CAVE_BEAR_X"], "y": cave["CAVE_BEAR_Y"],
                     "spawn_chance": cave["CAVE_BEAR_CHANCE"], "reroll_ms": cave["CAVE_BEAR_REROLL_MS"],
                     "activation_radius": cave["CAVE_BEAR_ACTIVATION_RADIUS"],
                     "leash_radius": cave["CAVE_BEAR_LEASH_RADIUS"]})
    return {"width": WIDTH, "height": HEIGHT, "tile_size": TILE_SIZE,
            "tiles": [int((x, y) in floor) for y in range(HEIGHT) for x in range(WIDTH)],
            "floor_variants": variants, "mushrooms": deepcopy(layout["mushrooms"]),
            "props": deepcopy(props), "flint": deepcopy(layout["flint"]),
            "entrance": [value*TILE_SIZE+8 for value in layout["entrance"]],
            "ladder": [value*TILE_SIZE+8 for value in layout["ladder"]],
            "rare_encounters": rare}


def reachable_cells(data):
    start = tuple(int(value)//TILE_SIZE for value in data["entrance"])
    floor = {(index % WIDTH, index // WIDTH) for index, tile in enumerate(data["tiles"]) if tile}
    if start not in floor:
        return set()
    reached = {start}
    queue = deque([start])
    while queue:
        x, y = queue.popleft()
        for dx, dy in ((0, -1), (1, 0), (0, 1), (-1, 0)):
            neighbor = x+dx, y+dy
            if neighbor in floor and neighbor not in reached:
                reached.add(neighbor)
                queue.append(neighbor)
    return reached


def render_header(data):
    lines = ["#pragma once", "#include <stdint.h>", "",
             "constexpr uint8_t CAVE_COLUMNS=48, CAVE_ROWS=48, CAVE_TILE_SIZE=16;",
             "constexpr uint16_t CAVE_WIDTH=768, CAVE_HEIGHT=768;",
             "static const uint16_t caveFloorAssets[4]={ASSET_CAVE_FLOOR_PLAIN,ASSET_CAVE_FLOOR_PEBBLES,ASSET_CAVE_FLOOR_CRACKS,ASSET_CAVE_FLOOR_DAMP};",
             "static const uint16_t caveEdgeAssets[4]={ASSET_CAVE_EDGE_NORTH,ASSET_CAVE_EDGE_EAST,ASSET_CAVE_EDGE_SOUTH,ASSET_CAVE_EDGE_WEST};"]
    for symbol, values in (("caveTiles", data["tiles"]), ("caveFloorVariants", data["floor_variants"])):
        lines.append(f"static const uint8_t {symbol}[2304]={{")
        for row in range(HEIGHT):
            lines.append("    " + ",".join(map(str, values[row*WIDTH:(row+1)*WIDTH])) + ",")
        lines.append("};")
    lines.append("struct CavePoint { uint16_t x,y; };")
    for kind, symbol, count_name in (("mushrooms", "caveMushroomSpawns", "CAVE_MUSHROOM_COUNT"),
                                     ("flint", "caveFlintSpawns", "CAVE_FLINT_COUNT")):
        points = data[kind]
        lines.append(f"static const CavePoint {symbol}[{len(points)}]={{"
                     + ",".join(f"{{{x*16+8},{y*16+8}}}" for x, y in points) + "};")
        lines.append(f"constexpr uint8_t {count_name}={len(points)};")
    props = data["props"]
    lines.append("struct CaveProp { uint16_t asset; uint16_t x,y; };")
    lines.append(f"static const CaveProp caveProps[{max(1, len(props))}]={{"
                 + (",".join(f"{{ASSET_{asset.upper()},{x*16+8},{y*16+8}}}" for asset, x, y in props)
                    if props else "{0,0,0}") + "};")
    lines.append(f"constexpr uint8_t CAVE_PROP_COUNT={len(props)};")
    for kind, symbol in (("entrance", "ENTRY"), ("ladder", "LADDER")):
        x, y = data[kind]
        lines.append(f"constexpr uint16_t CAVE_{symbol}_X={x},CAVE_{symbol}_Y={y};")
    return "\n".join(lines) + "\n"


def validate_navigation(data, spawns=(), rules=None, placements=()):
    reached = reachable_cells(data)
    total = sum(data["tiles"])
    if len(reached) != total or not reached:
        raise ValueError(f"cave has unreachable floor: {len(reached)}/{total} cells connected to entrance")
    def actor_point(x, y, label):
        if (isinstance(x, bool) or isinstance(y, bool) or not isinstance(x, (int, float))
                or not isinstance(y, (int, float)) or not math.isfinite(x) or not math.isfinite(y)
                or not (4 <= x < WIDTH*TILE_SIZE-4 and 4 <= y < HEIGHT*TILE_SIZE-4)):
            raise ValueError(f"{label}: outside actor-safe cave bounds")
        corners = {(int(x+dx)//TILE_SIZE, int(y+dy)//TILE_SIZE) for dx in (-4, 4) for dy in (-4, 4)}
        if not corners <= reached:
            raise ValueError(f"{label}: blocked or unreachable with actor clearance")
    actor_point(*data["entrance"], "entrance")
    actor_point(*data["ladder"], "ladder")
    for kind in ("mushrooms", "flint"):
        for index, (x, y) in enumerate(data[kind]):
            actor_point(x*TILE_SIZE+8, y*TILE_SIZE+8, f"{kind} slot {index+1}")
    for index, (asset, x, y) in enumerate(data["props"]):
        actor_point(x*TILE_SIZE+8, y*TILE_SIZE+8, f"prop {index+1} ({asset})")
    for index, spawn in enumerate(spawns):
        actor_point(spawn["x"], spawn["y"], f"cave enemy slot {index+1}")
    if rules is not None:
        actor_point(rules["cave"]["CAVE_BEAR_X"], rules["cave"]["CAVE_BEAR_Y"], "cave bear")
    for index, placement in enumerate(placements):
        if placement["in_cave"]:
            actor_point(placement["x"], placement["y"], f"ground item {index+1}")
    return reached