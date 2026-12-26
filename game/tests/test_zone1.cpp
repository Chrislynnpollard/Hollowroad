#include <assert.h>
#include <stdio.h>
#include "../src/world.h"

static NavGrid nav;

static void reachable(float startX, float startY, float x, float y) {
    int32_t start = navCellNear(nav, startX, startY);
    int32_t goal = navCellNear(nav, x, y);
    assert(start >= 0 && goal >= 0);
    navBuild(nav, goal);
    assert(nav.distance[start] != NAV_UNREACHABLE);
}

static void canLeaveFormerSnag(float x, float y, float goalX, float goalY) {
    float startX = x;
    float startY = y;
    for (int step = 0; step < 40; step++) {
        float pointX, pointY;
        assert(navNextPoint(nav, x, y, goalX, goalY, pointX, pointY));
        float dx = pointX - x;
        float dy = pointY - y;
        float distance = hypotf(dx, dy);
        assert(distance > 0);
        float amount = fminf(distance, .9f);
        movePlayer(x, y, dx / distance * amount, dy / distance * amount);
    }
    assert(hypotf(x - startX, y - startY) > 8);
}

static bool canNavigateTo(float &x, float &y, float goalX, float goalY) {
    for (int step = 0; step < 12000; step++) {
        if (hypotf(goalX - x, goalY - y) <= 6) return true;
        float pointX, pointY;
        if (!navNextPoint(nav, x, y, goalX, goalY, pointX, pointY)) return false;
        float dx = pointX - x, dy = pointY - y, distance = hypotf(dx, dy);
        if (distance <= 0) return false;
        float amount = fminf(distance, .594f);
        float oldX = x, oldY = y;
        movePlayer(x, y, dx / distance * amount, dy / distance * amount);
        if (hypotf(x - oldX, y - oldY) < .01f) return false;
    }
    return false;
}

static int inwardDistance(int x, int y, int chunkX, int chunkY) {
    int distance = 768;
    if (chunkX < 0) distance = std::min(distance, 768 - x);
    if (chunkX > 0) distance = std::min(distance, x);
    if (chunkY < 0) distance = std::min(distance, 768 - y);
    if (chunkY > 0) distance = std::min(distance, y);
    return distance;
}

struct ZoneProfile {
    int16_t x, y;
    const WorldProp *props;
    bool corner;
};

int main() {
    const auto *homeProps = worldProps;
    const ZoneProfile profiles[] = {
        {-1, -1, mosswatch_hollowProps, true},
        { 0, -1, oldwood_approachProps, false},
        { 1, -1, waystone_groveProps, true},
        {-1,  0, rootbound_trailProps, false},
        { 1,  0, fernwater_crossingProps, false},
        {-1,  1, bramble_denProps, true},
        { 0,  1, sunward_pathProps, false},
        { 1,  1, stonebloom_clearingProps, true},
    };
    for (const auto &profile : profiles) {
        selectWorldMap(profile.x, profile.y);
        assert(worldProps == profile.props && worldProps != homeProps);
        assert(worldEncounterBonuses);
        assert(bankChests.count == 4);
        navInit(nav);
        if (profile.x == 0 && profile.y == -1) {
            canLeaveFormerSnag(370.5f, 43.6f, 280.0f, 768.0f);
            float x = 332.0f, y = 194.8f;
            assert(canNavigateTo(x, y, bankChests[0].x, bankChests[0].y + 18));
        }

        // Props and facilities may border a road, but their actor-clearance
        // footprint must never consume the road's 8-pixel navigation spine.
        for (int y = 4; y < WORLD_HEIGHT; y += NAV_CELL) {
            for (int x = 4; x < WORLD_WIDTH; x += NAV_CELL) {
                uint8_t tile = worldTiles[(y / WORLD_TILE_SIZE) * WORLD_TILE_COLUMNS
                                          + x / WORLD_TILE_SIZE];
                if (tile >= 4 && tile < 20) {
                    if (!canWalk(x, y)) fprintf(stderr, "blocked road (%d,%d) at %d,%d\n", profile.x, profile.y, x, y);
                    assert(canWalk(x, y));
                }
            }
        }

        const float exits[][2] = {{280, 4}, {764, 168}, {280, 764}, {4, 168}};
        for (auto &exit : exits) {
            assert(canWalk(exit[0], exit[1]));
            reachable(280, 756, exit[0], exit[1]);
        }
        for (auto &chest : bankChests) reachable(280, 756, chest.x, chest.y + 16);
        for (int i = 0; i < ENCOUNTER_COUNT; i++) {
            assert(canWalk(encounters[i].x, encounters[i].y));
            reachable(280, 756, encounters[i].x, encounters[i].y);
            assert(worldEncounterBonuses[i] <= 3);
            if (i != 7 && inwardDistance(encounters[i].x, encounters[i].y,
                                         profile.x, profile.y) <= 256)
                assert(worldEncounterBonuses[i] == 0);
        }
        int bosses = 0;
        for (int i = 0; i < ENCOUNTER_COUNT; i++) bosses += encounters[i].boss;
        assert(bosses == (profile.corner ? 1 : 0));
        for (int i = 0; i < LANDMARK_COUNT; i++)
            reachable(280, 756, landmarks[i].x, landmarks[i].y + 14);

        for (int i = 0; i < WORLD_PROP_COUNT; i++) {
            if (i == 296) continue;
            if (profile.corner && (i == 14 || i == 31 || i == 54 || i == 68
                                   || i == 177 || i == 178)) continue;
            if (inwardDistance(woodland_fieldProps[i].x, woodland_fieldProps[i].y,
                               profile.x, profile.y) <= 32) {
                if (worldProps[i].asset != woodland_fieldProps[i].asset)
                    fprintf(stderr, "inward prop changed at chunk (%d,%d), slot %d\n",
                            profile.x, profile.y, i);
                assert(worldProps[i].asset == woodland_fieldProps[i].asset);
                assert(worldProps[i].x == woodland_fieldProps[i].x);
                assert(worldProps[i].y == woodland_fieldProps[i].y);
            }
        }
        for (int y = 0; y < 48; y++) {
            for (int x = 0; x < 48; x++) {
                if (profile.corner && x >= 32 && x <= 40 && y >= 1 && y <= 9)
                    continue;
                if (inwardDistance(x * 16 + 8, y * 16 + 8,
                                   profile.x, profile.y) <= 32)
                    assert(worldTiles[y * 48 + x] == woodland_fieldTiles[y * 48 + x]);
            }
        }
    }
    selectWorldMap(0, 0);
    assert(worldProps == homeProps && !worldEncounterBonuses && bankChests.count == 3);
    selectWorldMap(4, 0);
    assert(worldProps == woodland_fieldProps && !worldEncounterBonuses && bankChests.count == 3);
    puts("PASS: all eight tier-1 maps have connected portals, inward transitions, and corner rooms.");
}
