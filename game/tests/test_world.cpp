#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/world.h"
#include "../src/chunk_world.h"
#include "../src/shop.h"
#include "../src/activity.h"
#include "../src/bank.h"
#include "../src/telemetry.h"
#include <string>

static NavGrid nav;

static bool walkTo(float &x, float &y, float goalX, float goalY, float maximumStep = 0.6f, float arrival = 10.0f) {
    for (int step = 0; step < 20000; step++) {
        if (hypotf(goalX - x, goalY - y) < arrival) return true;
        float pointX, pointY;
        if (!navNextPoint(nav, x, y, goalX, goalY, pointX, pointY)) return false;
        float dx = pointX - x;
        float dy = pointY - y;
        float distance = hypotf(dx, dy);
        if (distance <= 0.0f) return false;
        float stepSize = fminf(distance, maximumStep);
        movePlayer(x, y, dx / distance * stepSize, dy / distance * stepSize);
    }
    return false;
}

int main(int argc, char **argv) {
    assert(canWalk(craftingStation.approachX, craftingStation.approachY));
    assert(!canWalk(craftingStation.x, craftingStation.y));
    char escaped[128];
    const char *sample = "hero \"chop\"\\bank\nHP\t\001";
    assert(telemetryEscape(sample, escaped, sizeof(escaped)));
    assert(strcmp(escaped, "hero \\\"chop\\\"\\\\bank\\u000aHP\\u0009\\u0001") == 0);
    if (argc > 1 && strcmp(argv[1], "--telemetry-json") == 0) {
        printf("{\"type\":\"message\",\"text\":\"%s\"}\n", escaped);
        return 0;
    }
    char tiny[2];
    assert(!telemetryEscape("\n", tiny, sizeof(tiny)));
    assert(telemetryEscape("", tiny, sizeof(tiny)));
    TelemetryQueue queue;
    assert(queue.push("first"));
    assert(queue.size == 6 && memcmp(queue.data, "first\n", 6) == 0);
    queue.consume(6);
    std::string large(TelemetryQueue::capacity - 2, 'a');
    assert(queue.push(large.c_str()));
    assert(!queue.push("b") && queue.dropped == 1);
    queue.consume(TelemetryQueue::capacity - 2);
    assert(queue.push("bc"));
    const char *expectedQueue = "\nbc\n";
    assert(queue.size == 4);
    for (size_t index = 0; index < queue.size; index++) {
        assert(queue.data[(queue.head + index) % TelemetryQueue::capacity] == expectedQueue[index]);
    }
    queue.clear();
    assert(queue.size == 0 && queue.head == 0);
    struct FakeTransport {
        int room = 0;
        size_t limit = 2;
        unsigned writes = 0;
        int availableForWrite() { return room; }
        size_t write(const uint8_t *, size_t count) { writes++; return count < limit ? count : limit; }
    } transport;
    unsigned wakes = 0;
    assert(queue.push("test"));
    assert(drainTelemetry(queue, transport, [&] { wakes++; }) == 0);
    assert(wakes == 1 && transport.writes == 0 && queue.size == 5);
    transport.room = 4;
    assert(drainTelemetry(queue, transport, [&] { wakes++; }) == 2);
    assert(queue.size == 3 && queue.data[queue.head] == 's');
    transport.limit = 256;
    assert(drainTelemetry(queue, transport, [&] { wakes++; }) == 3);
    assert(queue.size == 0 && wakes == 1);
    assert(!activityReviewDue(1000, 1000 + SUGGESTION_DURATION_MS));
    assert(activityReviewDue(1000 + SUGGESTION_DURATION_MS, 1000 + SUGGESTION_DURATION_MS));
    assert(activityReviewDue(20, 0xfffffff0u));
    assert(woodcuttingUseful(199) && !woodcuttingUseful(200));
    assert(!bankBatchReady(1, 11, 3, 12));
    assert(!bankBatchReady(5, 15, 3, 12));
    assert(bankBatchReady(6, 16, 3, 12));
    assert(bankBatchReady(1, 26, 3, 12));
    assert(bankBatchReady(9, 20, 12, 12));
    assert(!bankBatchReady(0, 26, 3, 12));
    assert(inventorySaleNeeded(28, 8, false));
    assert(inventorySaleNeeded(18, 8, true));
    assert(!inventorySaleNeeded(18, 8, false));
    assert(!inventorySaleNeeded(28, 0, true));
    assert(!woodcuttingUseful(65536));
    assert(bankDestination(true, 0, 1) == 0);
    assert(bankDestination(true, 1, 0) == 1);
    assert(bankDestination(false, 0, 1) == 1);
    assert(navigationProgressed(20.0f));
    assert(!navigationProgressed(0.2f));
    struct TestProgress {
        uint32_t skillXp[6];
        uint8_t hp;
        uint32_t woodcutXp;
        uint32_t gold;
        uint16_t logs;
        uint16_t x, y;
    } fresh = {{100, 200, 300, 400, 500, 600}, 43, 9000, 7000, 12, 0, 0};
    initializeLevelOne(fresh, WORLD_SPAWN_X, WORLD_SPAWN_Y);
    for (uint32_t xp : fresh.skillXp) assert(xp == 0);
    assert(fresh.hp == 10 && fresh.woodcutXp == 0 && fresh.gold == 0 && fresh.logs == 0);
    assert(maximumHitpoints(1) == 10 && maximumHitpoints(2) == 11 && maximumHitpoints(99) == 108);
    assert(fresh.x == WORLD_SPAWN_X && fresh.y == WORLD_SPAWN_Y);
    uint8_t levels[PREFERRED_SKILL_COUNT] = {10, 3, 5, 7, 9, 1, 8};
    assert(chooseAutonomousSkill(levels, PREFER_ATTACK, true) == PREFER_WOODCUTTING);
    assert(chooseAutonomousSkill(levels, PREFER_WOODCUTTING, false) == PREFER_STRENGTH);
    assert(chooseAutonomousSkill(levels, PREFER_ATTACK, false) == PREFER_STRENGTH);
    uint8_t equalLevels[PREFERRED_SKILL_COUNT] = {1, 1, 1, 1, 1, 1, 1};
    PreferredSkill automatic = PREFER_ATTACK;
    for (uint8_t expected = 1; expected < PREFERRED_SKILL_COUNT; expected++) {
        automatic = chooseAutonomousSkill(equalLevels, automatic, true);
        assert(automatic == expected);
    }
    uint16_t carried = 1, stored = 20;
    assert(moveFromBank(carried, stored, 5, 28) == 4);
    assert(carried == 5 && stored == 16);
    assert(moveFromBank(carried, stored, 5, 28) == 0);
    assert(moveFromBank(carried, stored, 10, 2) == 2);
    assert(carried == 7 && stored == 14);
    assert(logsNeededForPurchase(20, 0, 12, 3, 5) == 0);
    assert(logsNeededForPurchase(20, 20, 12, 3, 5) == 0);
    assert(logsNeededForPurchase(20, 31, 12, 3, 5) == 3);
    assert(logsNeededForPurchase(0, 100, 12, 3, 5) == 9);
    PreferredSkill preference = PREFER_ATTACK;
    for (uint8_t expected = 1; expected < PREFERRED_SKILL_COUNT; expected++) {
        preference = nextPreferredSkill(preference);
        assert(preference == expected);
    }
    assert(nextPreferredSkill(preference) == PREFER_ATTACK);
    assert(preferredCombatStyle(PREFER_STRENGTH) == 0);
    assert(preferredCombatStyle(PREFER_DEFENCE) == 0);
    assert(preferredCombatStyle(PREFER_RANGED) == 1);
    assert(preferredCombatStyle(PREFER_MAGIC) == 2);
    assert(preferredCombatSkill(PREFER_DEFENCE) == 2);
    assert(preferredCombatSkill(PREFER_WOODCUTTING) == 0);
    assert(preferredCombatSkill(PREFER_FORAGING) == 0);
    struct LogInventory { uint16_t logs; uint32_t gold; } inventory = {12, 20};
    assert(sellExcessLogs(inventory, 3, 5) == 9);
    assert(inventory.logs == 3 && inventory.gold == 65);
    assert(sellExcessLogs(inventory, 3, 5) == 0);
    inventory.logs = 2;
    assert(sellExcessLogs(inventory, 3, 5) == 0 && inventory.logs == 2);
    inventory = {12, GOLD_CAP - 1};
    assert(sellExcessLogs(inventory, 3, 5) == 9 && inventory.gold == GOLD_CAP);
    navInit(nav);
    assert(canWalk(WORLD_SPAWN_X, WORLD_SPAWN_Y));
    bool checkedRoadSpeed = false;
    bool checkedGroundSpeed = false;
    for (int y = 8; y < WORLD_HEIGHT; y += WORLD_TILE_SIZE) {
        for (int x = 8; x < WORLD_WIDTH; x += WORLD_TILE_SIZE) {
            if (isRoadTile(worldTileAt(x, y))) {
                assert(worldTravelSpeedMultiplier(x, y) == ROAD_SPEED_MULTIPLIER);
                assert(navTravelCost((y / NAV_CELL) * NAV_COLUMNS + x / NAV_CELL) == 2);
                checkedRoadSpeed = true;
            } else {
                assert(worldTravelSpeedMultiplier(x, y) == 1.0f);
                assert(navTravelCost((y / NAV_CELL) * NAV_COLUMNS + x / NAV_CELL) == 3);
                checkedGroundSpeed = true;
            }
        }
    }
    assert(checkedRoadSpeed && checkedGroundSpeed);
    float recordedX = 499.050995f, recordedY = 420.000153f;
    if (!walkTo(recordedX, recordedY, bankChests[1].x, bankChests[1].y + 18)) {
        printf("FAIL: recorded bank route stalled at %.2f,%.2f\n", recordedX, recordedY);
        return 1;
    }
    for (int column = 0; column < 11; column++) {
        for (int row = 0; row < 11; row++) {
            float x = 499.051f + column * .009f;
            float y = 419.951f + row * .009f;
            assert(walkTo(x, y, bankChests[1].x, bankChests[1].y + 18, .594f, 6.0f));
        }
    }
    float previousStallX = 158.6f, previousStallY = 252.0f;
    assert(walkTo(previousStallX, previousStallY, bankChests[0].x, bankChests[0].y + 18, .594f, 6.0f));
    float bankTreeGapX = 332.0f, bankTreeGapY = 194.8f;
    assert(walkTo(bankTreeGapX, bankTreeGapY, bankChests[0].x, bankChests[0].y + 18, .594f, 6.0f));
    for (const auto &chest : bankChests) {
        assert(!canWalk(chest.x, chest.y));
        assert(canWalk(chest.x, chest.y + 18));
        const SpriteInfo &sprite = spriteInfo[ASSET_BANK_CHEST_CLOSED];
        for (uint8_t y = 0; y < sprite.height; y += 2) {
            for (uint8_t x = 0; x < sprite.width; x += 2) {
                int worldX = chest.x - sprite.pivotX + x;
                int worldY = chest.y - sprite.pivotY + y;
                uint8_t tile = worldTiles[(worldY / WORLD_TILE_SIZE) * WORLD_TILE_COLUMNS
                                          + worldX / WORLD_TILE_SIZE];
                assert(tile < 4 || tile >= 20);
            }
        }
        float x = WORLD_SPAWN_X, y = WORLD_SPAWN_Y;
        assert(walkTo(x, y, chest.x, chest.y + 18, .594f, 6.0f));
    }

    const float exitX[] = {280, 764, 280, 4};
    const float exitY[] = {4, 168, 764, 168};
    const float arrivalX[] = {280, 12, 280, 756};
    const float arrivalY[] = {756, 168, 12, 168};
    for (uint8_t exit = 0; exit < 4; exit++) {
        float x = WORLD_SPAWN_X, y = WORLD_SPAWN_Y;
        if (!walkTo(x, y, exitX[exit], exitY[exit], .594f, 7.0f)) {
            printf("FAIL: could not reach chunk road exit %u\n", exit);
            return 1;
        }
        assert(canWalk(arrivalX[exit], arrivalY[exit]));
    }

    assert(canWalk(SHOP_DOOR_X, SHOP_DOOR_Y));
    assert(canWalk(231, 306)); // shifted campfire rest position
    uint8_t bosses = 0;
    for (uint8_t i = 0; i < ENCOUNTER_COUNT; i++) bosses += encounters[i].boss;
    assert(bosses == 1);
    uint16_t treeCount = 0;
    for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) {
        const WorldProp &prop = worldProps[i];
        bool tree = prop.asset == ASSET_TREE_DEAD || prop.asset == ASSET_TREE_DEAD_A
            || prop.asset == ASSET_TREE_DEAD_B || prop.asset == ASSET_FIR_DENSE
            || prop.asset == ASSET_FIR_DENSE_A || prop.asset == ASSET_FIR_DENSE_B
            || prop.asset == ASSET_FIR_SPARSE || prop.asset == ASSET_FIR_SPARSE_A
            || prop.asset == ASSET_FIR_SPARSE_B || prop.asset == ASSET_BIRCH_SAPLING
            || prop.asset == ASSET_BIRCH_SAPLING_A || prop.asset == ASSET_BIRCH_SAPLING_B
            || prop.asset == ASSET_GLOAM_PINE_A || prop.asset == ASSET_GLOAM_PINE_B
            || prop.asset == ASSET_GLOAM_PINE_C || prop.asset == ASSET_GLOAM_BLACKWOOD;
        if (!tree) continue;
        uint8_t tile = worldTiles[(prop.y / WORLD_TILE_SIZE) * WORLD_TILE_COLUMNS
                                  + prop.x / WORLD_TILE_SIZE];
        assert(tile < 4 || tile >= 20);
        treeCount++;
    }
    assert(treeCount > 0);
    float doorX=WORLD_SPAWN_X, doorY=WORLD_SPAWN_Y;
    assert(walkTo(doorX, doorY, SHOP_DOOR_X, SHOP_DOOR_Y));
    for (uint8_t i = 0; i < ENCOUNTER_COUNT; i++) {
        float x = WORLD_SPAWN_X;
        float y = WORLD_SPAWN_Y;
        if (!walkTo(x, y, encounters[i].x, encounters[i].y)) {
            printf("FAIL: could not walk from spawn to encounter %u\n", i);
            return 1;
        }
        assert(walkTo(x, y, SHOP_DOOR_X, SHOP_DOOR_Y));
        if (!walkTo(x, y, WORLD_SPAWN_X, WORLD_SPAWN_Y)) {
            printf("FAIL: could not walk back to camp from encounter %u\n", i);
            return 1;
        }
    }

    for (uint8_t i = 0; i < LANDMARK_COUNT; i++) {
        float x = WORLD_SPAWN_X;
        float y = WORLD_SPAWN_Y;
        // Landmark props are solid; walking near them is enough to inspect.
        if (!walkTo(x, y, landmarks[i].x, landmarks[i].y + 14)) {
            printf("FAIL: could not reach landmark %s\n", landmarks[i].name);
            return 1;
        }
    }

    uint8_t reachableThornBushes = 0;
    for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) {
        if (worldProps[i].asset != ASSET_THORN_BUSH) continue;
        float x = WORLD_SPAWN_X;
        float y = WORLD_SPAWN_Y;
        assert(walkTo(x, y, worldProps[i].x, worldProps[i].y, .594f, 11.0f));
        reachableThornBushes++;
    }
    assert(reachableThornBushes > 0);

    printf("PASS: spawn walkable; all %u encounters and %u landmarks reachable on foot.\n",
           ENCOUNTER_COUNT, LANDMARK_COUNT);
    return 0;
}
