#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <assert.h>
#include <stdio.h>
#include <vector>

// Exercise the actual navigation and harvesting approaches on every authored
// surface, rather than inferring access from an unoccupied target tile.
int main() {
    int failures = 0;
    uint16_t peakQueued = 0;
    std::vector<WorldChunkCoord> chunks = {{0,0}, {-1,-1}, {0,-1}, {1,-1}, {-1,0},
                                          {1,0}, {-1,1}, {0,1}, {1,1}, {4,0}};
    for (const auto &profile : tier2Maps) chunks.push_back({profile.x,profile.y});
    for (const auto &profile : frontierMaps) chunks.push_back({profile.x,profile.y});
    for (const auto &chunk : chunks) {
        selectWorldMap(chunk.x, chunk.y);
        if (worldEncounterBonuses) {
            for (const auto &chest : bankChests)
                for (int i = 0; i < ENCOUNTER_COUNT; i++)
                    assert(hypotf(chest.x - encounters[i].x, chest.y + 18 - encounters[i].y)
                           > encounters[i].leashRadius + 16);
        }
        navInit(nav);
        px = WORLD_SPAWN_X; py = WORLD_SPAWN_Y;
        // All profiles, including the fallback, must join without a lateral
        // offset and leave the complete actor-width road spine clear.
        assert(worldTiles[17] == 9 && worldTiles[47*48+17] == 9);
        assert(worldTiles[10*48] == 14 && worldTiles[10*48+47] == 14);
        for (int y = 4; y < WORLD_HEIGHT; y += NAV_CELL)
            for (int x = 4; x < WORLD_WIDTH; x += NAV_CELL)
                if (isRoadTile(worldTileAt(x, y)) && !canWalk(x,y)) { fprintf(stderr,"(%d,%d) blocked road %d,%d\n",chunk.x,chunk.y,x,y); failures++; }
        auto reachable = [&](float x, float y, const char *kind, int index, float radius = 0) {
            int start = navCellNear(nav, px, py), goal = navCellNear(nav, x, y);
            if (goal >= 0) navBuild(nav, goal);
            if (navLastPeakQueued > peakQueued) peakQueued = navLastPeakQueued;
            bool ok = start >= 0 && goal >= 0 && nav.distance[start] != NAV_UNREACHABLE;
            if (radius > 0 && ok) {
                float tx = px, ty = py;
                for (int step = 0; step < 20000 && hypotf(tx-x, ty-y) > radius; step++) {
                    float nx, ny;
                    if (!navNextPoint(nav, tx, ty, x, y, nx, ny)) break;
                    float dx = nx-tx, dy = ny-ty, d = hypotf(dx, dy);
                    if (d == 0) break;
                    float ox = tx, oy = ty, amount = fminf(d, .594f);
                    movePlayer(tx, ty, dx/d*amount, dy/d*amount);
                    if (hypotf(tx-ox, ty-oy) < .001f) break;
                }
                ok = hypotf(tx-x, ty-y) <= radius;
                if (!ok) fprintf(stderr, "stalled %.1f,%.1f -> ", tx, ty);
            } else ok = ok && canWalk(x, y);
            if (!ok) {
                fprintf(stderr, "(%d,%d) inaccessible %s %d at %.0f,%.0f\n",
                       chunk.x, chunk.y, kind, index, x, y);
                failures++;
            }
        };
        for (int i = 0; i < WORLD_PROP_COUNT; i++) {
            const auto &p = worldProps[i];
            if (isForageProp(p.asset)) reachable(p.x, forageApproachY(i), "forage", i, 11);
            if (isRunestoneProp(p.asset)) reachable(p.x, p.y + 30, "runestone", i);
            if (isChoppableTree(p.asset)) {
                float x = p.x, y = p.y;
                if (!treeApproach(i, x, y)) { failures++; fprintf(stderr, "(%d,%d) tree %d at %u,%u has no approach\n", chunk.x, chunk.y, i, p.x, p.y); }
                else reachable(x, y, "tree", i);
            }
        }
        if (chunk.x == 0 && chunk.y == 0) {
            int normalTrees = 0;
            for (int i = 0; i < WORLD_PROP_COUNT; i++)
                if (i != wizardTreeIndex() && treeTier(worldProps[i].asset) == TREE_NORMAL)
                    normalTrees++;
            assert(normalTrees >= 20);
        }
        for (int i = 0; i < bankChests.count; i++)
            reachable(bankChests[i].x, bankChests[i].y + 18, "bank", i, 6);
        if (chunk.x == 0 && chunk.y == 0) {
            for (int i = 0; i < CHICKEN_COUNT; i++)
                reachable(chickenSpawns[i].x, chickenSpawns[i].y, "chicken yard", i);
            reachable(CAMP_SEAT_X, CAMP_SEAT_Y, "camp seat", 0);
        }
        reachable(craftingStation.approachX, craftingStation.approachY, "craft", 0);
        reachable(SHOP_DOOR_X, SHOP_DOOR_Y, "shop", 0);
        reachable(CAVE_APPROACH_X, CAVE_APPROACH_Y, "cave", 0);
    }
    assert(failures == 0);
#ifdef CARDPUTER_HOLLOWROAD
    fprintf(stderr, "Cardputer navigation peak queue: %u / %u cells\n", peakQueued, NAV_CELLS);
#endif
    assert(peakQueued < 1024);
    puts("PASS: all authored maps and fallback resources and facilities are reachable.");
}
