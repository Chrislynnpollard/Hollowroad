#pragma once

#include <stdint.h>
#include <math.h>
#include <string.h>

#include "woodland_assets.h"
#include "game_rules.h"

constexpr float WORLD_EDGE = 4.0f;
constexpr float ACTOR_CLEARANCE = 4.0f;
constexpr float ROAD_SPEED_MULTIPLIER = gameRules::ROAD_SPEED_MULTIPLIER;

struct CraftingStation { uint16_t x, y, approachX, approachY; };
// All chunk maps share this clear facility pad beside the central bank. Since
// the same map geometry is selected at every biome tier, each tier has a local
// station without sending the hero home to craft.
static const CraftingStation craftingStation = {328, 284, 328, 304};

struct ChickenSpawn { uint16_t x, y; };
constexpr uint8_t CHICKEN_COUNT = 4;
// A small flock beside the starting camp gives a new hero a safe first hunt.
static const ChickenSpawn chickenSpawns[CHICKEN_COUNT] = {
    {286, 344}, {310, 353}, {334, 340}, {315, 374}
};

// Coordinate-stable texture choice: camera movement and gameplay RNG cannot
// reshuffle artwork. Tile class and collision remain in the original 0..63 map.
inline uint8_t sceneryVariant(uint32_t column, uint32_t row, uint32_t seed) {
    uint32_t value=column*0x1f123bb5u ^ row*0x5f356495u ^ seed*0x9e3779b9u;
    value^=value>>16;value*=0x7feb352du;value^=value>>15;
    return value&3;
}

// Shared by collision and the navigation lattice; phase changes rebuild nav.
inline bool graveyardGateClosed = false;
inline bool atGraveyardMap() { return strcmp(worldZoneId, "hollowrest_graveyard") == 0; }
inline bool graveyardGateBlocks(float x, float y) {
    return atGraveyardMap() && graveyardGateClosed
        && x > 252.01f && x < 323.99f && y > 328.01f && y < 341.99f;
}

inline bool canWalk(float x, float y) {
    if (graveyardGateBlocks(x,y)) return false;
    if (x < WORLD_EDGE || y < WORLD_EDGE
        || x > WORLD_WIDTH - WORLD_EDGE || y > WORLD_HEIGHT - WORLD_EDGE) return false;

    // Solid water tiles include actor clearance; boardwalks (48..63) stay dry.
    if(worldSceneryTiles) {
        int x0=(int)(x-ACTOR_CLEARANCE+.01f)/16,x1=(int)(x+ACTOR_CLEARANCE-.01f)/16;
        int y0=(int)(y-ACTOR_CLEARANCE+.01f)/16,y1=(int)(y+ACTOR_CLEARANCE-.01f)/16;
        for(int ty=y0;ty<=y1;++ty)for(int tx=x0;tx<=x1;++tx) {
            uint8_t tile=worldSceneryTiles[ty*WORLD_TILE_COLUMNS+tx];
            if(tile>=32 && tile<48)return false;
        }
    }

    for (uint8_t i = 0; i < bankChests.count; i++) {
        if (x > bankChests[i].x - 16 && x < bankChests[i].x + 16
            && y > bankChests[i].y - 12 && y < bankChests[i].y + 8) return false;
    }
    if (x > craftingStation.x - 16 && x < craftingStation.x + 16
        && y > craftingStation.y - 12 && y < craftingStation.y + 8) return false;

    // Grid centers can lie exactly on an inflated collision boundary.
    // Allow 0.01 pixels for float integration around those corners.
    for (uint16_t i = 0; i < WORLD_COLLISION_COUNT; i++) {
        const WorldCollision &shape = worldCollisions[i];
        if (shape.ellipse) {
            float dx = (x - shape.x) / (shape.w + ACTOR_CLEARANCE - .01f);
            float dy = (y - shape.y) / (shape.h + ACTOR_CLEARANCE - .01f);
            if (dx * dx + dy * dy < 1.0f) return false;
        } else if (x > shape.x - ACTOR_CLEARANCE + .01f && x < shape.x + shape.w + ACTOR_CLEARANCE - .01f
                   && y > shape.y - ACTOR_CLEARANCE + .01f && y < shape.y + shape.h + ACTOR_CLEARANCE - .01f) {
            return false;
        }
    }
    return true;
}

// Older saves can predate a shoreline or a relocated prop. Find the nearest
// open navigation-cell center only when their stored position is obstructed.
inline bool recoverSurfacePosition(float &x, float &y) {
    if (canWalk(x, y)) return false;
    float best = 1e30f, bestX = x, bestY = y;
    for (int cy = 4; cy < WORLD_HEIGHT; cy += 8) {
        for (int cx = 4; cx < WORLD_WIDTH; cx += 8) {
            float d = (cx-x)*(cx-x) + (cy-y)*(cy-y);
            if (d < best && canWalk(cx, cy)) { best = d; bestX = cx; bestY = cy; }
        }
    }
    x = bestX; y = bestY;
    return best < 1e30f;
}

inline void movePlayer(float &x, float &y, float dx, float dy) {
    // Half-pixel integration prevents faster road steps from skipping the
    // final valid point beside a collision or chunk boundary.
    int steps = (int)ceilf(fmaxf(fabsf(dx), fabsf(dy)) * 2.0f);
    if (steps < 1) steps = 1;
    for (int i = 0; i < steps; i++) {
        if (canWalk(x + dx / steps, y)) x += dx / steps;
        if (canWalk(x, y + dy / steps)) y += dy / steps;
    }
}

inline uint8_t worldTileAt(float x, float y) {
    int column = (int)(x / WORLD_TILE_SIZE);
    int row = (int)(y / WORLD_TILE_SIZE);
    if (column < 0) column = 0;
    if (row < 0) row = 0;
    if (column >= WORLD_TILE_COLUMNS) column = WORLD_TILE_COLUMNS - 1;
    if (row >= WORLD_TILE_ROWS) row = WORLD_TILE_ROWS - 1;
    return worldTiles[row * WORLD_TILE_COLUMNS + column];
}

inline bool isRoadTile(uint8_t tile) {
    return tile >= 4 && tile < 20;
}

inline float worldTravelSpeedMultiplier(float x, float y) {
    return isRoadTile(worldTileAt(x, y)) ? ROAD_SPEED_MULTIPLIER : 1.0f;
}

constexpr uint8_t NAV_CELL = 8;
constexpr uint8_t NAV_COLUMNS = WORLD_WIDTH / NAV_CELL;
constexpr uint8_t NAV_ROWS = WORLD_HEIGHT / NAV_CELL;
constexpr uint16_t NAV_CELLS = NAV_COLUMNS * NAV_ROWS;
#if defined(CARDPUTER_HOLLOWROAD) || defined(IDLEATOM_SIMULATOR)
constexpr uint16_t NAV_QUEUE_CAPACITY = 1024;
#else
#error "Hollow Road navigation target must be Cardputer"
#endif
constexpr uint16_t NAV_UNREACHABLE = 0xffff;
constexpr uint8_t NAV_OPEN = 1;
constexpr uint8_t NAV_EAST = 2;
constexpr uint8_t NAV_SOUTH = 4;
constexpr uint8_t NAV_QUEUED = 8;

inline uint16_t navLastPeakQueued = 0;

#ifndef NAV_PERF_NOW
#define NAV_PERF_NOW() 0u
#endif
struct NavPerf { uint32_t count, totalUs, maxUs; };
inline NavPerf navInitPerf{}, navBuildPerf{};
inline void navPerfAdd(NavPerf &perf, uint32_t started) {
    uint32_t us = NAV_PERF_NOW() - started;
    perf.count++;
    perf.totalUs += us;
    if (us > perf.maxUs) perf.maxUs = us;
}

struct NavGrid {
    uint8_t flags[NAV_CELLS];
    uint16_t distance[NAV_CELLS];
    uint16_t queue[NAV_QUEUE_CAPACITY];
    int32_t goalCell;
};

inline float navCellX(uint16_t cell) { return (cell % NAV_COLUMNS) * NAV_CELL + NAV_CELL / 2.0f; }
inline float navCellY(uint16_t cell) { return (cell / NAV_COLUMNS) * NAV_CELL + NAV_CELL / 2.0f; }

inline uint8_t navTravelCost(uint16_t cell) {
    uint16_t x = cell % NAV_COLUMNS;
    uint16_t y = cell / NAV_COLUMNS;
    uint8_t tile = worldTiles[(y * NAV_CELL / WORLD_TILE_SIZE) * WORLD_TILE_COLUMNS
                              + x * NAV_CELL / WORLD_TILE_SIZE];
    // Costs represent elapsed travel time: roads are 1.5x faster, so a
    // three-cell off-road route costs the same as a two-cell road route.
    return isRoadTile(tile) ? 2 : 3;
}

inline void navInit(NavGrid &grid) {
    uint32_t perfStarted = NAV_PERF_NOW();
    // Every canWalk probe used by the grid lies on a 4 px lattice, so each
    // obstacle only needs testing against the lattice points it can cover.
    constexpr int LX = NAV_COLUMNS * 2 + 1, LY = NAV_ROWS * 2 + 1;
    static uint8_t blocked[(LX * LY + 7) / 8];
    memset(blocked, 0, sizeof(blocked));
    auto markArea = [&](float minX, float maxX, float minY, float maxY, auto &&inside) {
        int i0 = (int)floorf(minX / 4.0f) - 1, i1 = (int)ceilf(maxX / 4.0f) + 1;
        int j0 = (int)floorf(minY / 4.0f) - 1, j1 = (int)ceilf(maxY / 4.0f) + 1;
        if (i0 < 0) i0 = 0;
        if (j0 < 0) j0 = 0;
        if (i1 > LX - 1) i1 = LX - 1;
        if (j1 > LY - 1) j1 = LY - 1;
        for (int j = j0; j <= j1; j++) {
            for (int i = i0; i <= i1; i++) {
                if (!inside(i * 4.0f, j * 4.0f)) continue;
                uint32_t bit = (uint32_t)j * LX + i;
                blocked[bit >> 3] |= (uint8_t)(1u << (bit & 7));
            }
        }
    };
    if (worldSceneryTiles) {
        for (int row = 0; row < WORLD_TILE_ROWS; ++row) {
            for (int column = 0; column < WORLD_TILE_COLUMNS; ++column) {
                uint8_t tile = worldSceneryTiles[row * WORLD_TILE_COLUMNS + column];
                if (tile < 32 || tile >= 48) continue;
                float x0 = column*16 - ACTOR_CLEARANCE + .01f;
                float y0 = row*16 - ACTOR_CLEARANCE + .01f;
                float x1 = (column+1)*16 + ACTOR_CLEARANCE - .01f;
                float y1 = (row+1)*16 + ACTOR_CLEARANCE - .01f;
                markArea(x0, x1, y0, y1, [&](float x, float y) {
                    return x > x0 && x < x1 && y > y0 && y < y1;
                });
            }
        }
    }
    auto markBox = [&](float x, float y) {
        markArea(x - 16, x + 16, y - 12, y + 8, [&](float px, float py) {
            return px > x - 16 && px < x + 16 && py > y - 12 && py < y + 8;
        });
    };
    for (uint8_t i = 0; i < bankChests.count; i++) markBox(bankChests[i].x, bankChests[i].y);
    markBox(craftingStation.x, craftingStation.y);
    for (uint16_t i = 0; i < WORLD_COLLISION_COUNT; i++) {
        const WorldCollision &shape = worldCollisions[i];
        if (shape.ellipse) {
            float rx = shape.w + ACTOR_CLEARANCE - .01f, ry = shape.h + ACTOR_CLEARANCE - .01f;
            markArea(shape.x - rx, shape.x + rx, shape.y - ry, shape.y + ry, [&](float px, float py) {
                float dx = (px - shape.x) / rx, dy = (py - shape.y) / ry;
                return dx * dx + dy * dy < 1.0f;
            });
        } else {
            float x0 = shape.x - ACTOR_CLEARANCE + .01f, x1 = shape.x + shape.w + ACTOR_CLEARANCE - .01f;
            float y0 = shape.y - ACTOR_CLEARANCE + .01f, y1 = shape.y + shape.h + ACTOR_CLEARANCE - .01f;
            markArea(x0, x1, y0, y1, [&](float px, float py) {
                return px > x0 && px < x1 && py > y0 && py < y1;
            });
        }
    }
    auto walkable = [&](int i, int j) {
        float x = i * 4.0f, y = j * 4.0f;
        if (graveyardGateBlocks(x,y)) return false;
        if (x < WORLD_EDGE || y < WORLD_EDGE
            || x > WORLD_WIDTH - WORLD_EDGE || y > WORLD_HEIGHT - WORLD_EDGE) return false;
        uint32_t bit = (uint32_t)j * LX + i;
        return !(blocked[bit >> 3] & (1u << (bit & 7)));
    };
    for (uint16_t cell = 0; cell < NAV_CELLS; cell++) {
        grid.flags[cell] = walkable((cell % NAV_COLUMNS) * 2 + 1, (cell / NAV_COLUMNS) * 2 + 1) ? NAV_OPEN : 0;
    }
    for (uint16_t cell = 0; cell < NAV_CELLS; cell++) {
        if (!(grid.flags[cell] & NAV_OPEN)) continue;
        uint8_t column = cell % NAV_COLUMNS;
        uint8_t row = cell / NAV_COLUMNS;
        if (column + 1 < NAV_COLUMNS && (grid.flags[cell + 1] & NAV_OPEN)
            && walkable(column * 2 + 2, row * 2 + 1)) {
            grid.flags[cell] |= NAV_EAST;
        }
        if (row + 1 < NAV_ROWS && (grid.flags[cell + NAV_COLUMNS] & NAV_OPEN)
            && walkable(column * 2 + 1, row * 2 + 2)) {
            grid.flags[cell] |= NAV_SOUTH;
        }
    }
    grid.goalCell = -1;
    navPerfAdd(navInitPerf, perfStarted);
}

inline bool navNeighbor(const NavGrid &grid, uint16_t cell, uint8_t direction, uint16_t &next) {
    uint8_t column = cell % NAV_COLUMNS;
    uint8_t row = cell / NAV_COLUMNS;
    switch (direction) {
        case 0:
            if (row == 0) return false;
            next = cell - NAV_COLUMNS;
            return grid.flags[next] & NAV_SOUTH;
        case 1:
            if (column + 1 >= NAV_COLUMNS) return false;
            next = cell + 1;
            return grid.flags[cell] & NAV_EAST;
        case 2:
            if (row + 1 >= NAV_ROWS) return false;
            next = cell + NAV_COLUMNS;
            return grid.flags[cell] & NAV_SOUTH;
        default:
            if (column == 0) return false;
            next = cell - 1;
            return grid.flags[next] & NAV_EAST;
    }
}

inline int32_t navCellNear(const NavGrid &grid, float x, float y) {
    int column = (int)(x / NAV_CELL);
    int row = (int)(y / NAV_CELL);
    for (int radius = 0; radius <= 3; radius++) {
        int32_t best = -1;
        float bestDistance = 1e9f;
        for (int dy = -radius; dy <= radius; dy++) {
            for (int dx = -radius; dx <= radius; dx++) {
                if (abs(dx) != radius && abs(dy) != radius) continue;
                int c = column + dx;
                int r = row + dy;
                if (c < 0 || r < 0 || c >= NAV_COLUMNS || r >= NAV_ROWS) continue;
                uint16_t cell = r * NAV_COLUMNS + c;
                if (!(grid.flags[cell] & NAV_OPEN)) continue;
                float distance = hypotf(navCellX(cell) - x, navCellY(cell) - y);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = cell;
                }
            }
        }
        if (best >= 0) return best;
    }
    return -1;
}

inline void navBuild(NavGrid &grid, uint16_t goal) {
    uint32_t perfStarted = NAV_PERF_NOW();
    uint16_t peakQueued = 0;
    for (uint16_t cell = 0; cell < NAV_CELLS; cell++) grid.distance[cell] = NAV_UNREACHABLE;
    uint16_t head = 0;
    uint16_t tail = 0;
    uint16_t queued = 1;
    grid.distance[goal] = 0;
    grid.queue[tail++] = goal;
    grid.flags[goal] |= NAV_QUEUED;
    while (queued) {
        uint16_t cell = grid.queue[head];
        head = (head + 1) % NAV_QUEUE_CAPACITY;
        queued--;
        grid.flags[cell] &= ~NAV_QUEUED;
        for (uint8_t direction = 0; direction < 4; direction++) {
            uint16_t next;
            if (!navNeighbor(grid, cell, direction, next)) continue;
            uint16_t candidate = grid.distance[cell] + navTravelCost(next);
            if (candidate < grid.distance[next]) {
                grid.distance[next] = candidate;
                if (!(grid.flags[next] & NAV_QUEUED)) {
                    if (queued >= NAV_QUEUE_CAPACITY) {
                        for (uint16_t i = 0; i < NAV_CELLS; ++i) grid.distance[i] = NAV_UNREACHABLE;
                        grid.goalCell = -1;
                        navLastPeakQueued = NAV_QUEUE_CAPACITY;
                        navPerfAdd(navBuildPerf, perfStarted);
                        return;
                    }
                    grid.queue[tail] = next;
                    tail = (tail + 1) % NAV_QUEUE_CAPACITY;
                    queued++;
                    if (queued > peakQueued) peakQueued = queued;
                    grid.flags[next] |= NAV_QUEUED;
                }
            }
        }
    }
    navLastPeakQueued = peakQueued;
    grid.goalCell = goal;
    navPerfAdd(navBuildPerf, perfStarted);
}

// Returns the next point to walk toward on the road/clearing grid; false when unreachable.
inline bool navNextPoint(NavGrid &grid, float x, float y, float goalX, float goalY,
                         float &pointX, float &pointY) {
    int32_t goal = navCellNear(grid, goalX, goalY);
    int32_t here = navCellNear(grid, x, y);
    if (goal < 0 || here < 0) return false;
    if (goal != grid.goalCell) navBuild(grid, goal);
    if (grid.distance[here] == NAV_UNREACHABLE) return false;
    if (here == goal) {
        pointX = goalX;
        pointY = goalY;
        return true;
    }

    uint16_t best = here;
    for (uint8_t direction = 0; direction < 4; direction++) {
        uint16_t next;
        if (navNeighbor(grid, here, direction, next) && grid.distance[next] < grid.distance[best]) {
            best = next;
        }
    }
    if (best == here) return false;
    // The grid validates cardinal edges. A diagonal from an off-center actor
    // can still cut through the corner of a trunk. Finish entering this cell
    // before turning whenever the direct segment is obstructed.
    float nextX = navCellX(best), nextY = navCellY(best);
    int samples = (int)ceilf(hypotf(nextX - x, nextY - y) * 2.0f);
    for (int sample = 1; sample <= samples; sample++) {
        float t = (float)sample / samples;
        if (!canWalk(x + (nextX - x) * t, y + (nextY - y) * t)) {
            pointX = navCellX(here);
            pointY = navCellY(here);
            return true;
        }
    }
    // Aim at the next cell center in both axes. Forced axis alignment can pin
    // an actor against a collision boundary even when that next cell is open;
    // movePlayer's separated-axis collision response provides the safe slide.
    pointX = navCellX(best);
    pointY = navCellY(best);
    return true;
}
