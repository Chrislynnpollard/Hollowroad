#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"

#include <cassert>
#include <filesystem>

int main(int argc, char **argv) {
    sim::runtime.output = argc > 1 ? argv[1] : "/tmp/idleatom-shadow-runtime";
    sim::runtime.nvs = argc > 2 ? argv[2] : "/tmp/idleatom-shadow-runtime.nvs";
    std::filesystem::create_directories(sim::runtime.output);
    setup();
    insideShop = insideTownBank = insideCave = false;
    progress.chunkX = progress.chunkY = 0;
    progress.worldTimeMs = 0;
    spawnRat(2, 1000);
    Rat &shadow = rats[2];
    shadow.isRuneKeeper = shadow.isBoss = shadow.isCampWarden = shadow.isQuarryBoss = false;
    shadow.enemyDefinition = 0;
    updateRats(1000, 0);
    assert(!shadow.isHumanoid);
    progress.worldTimeMs = DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS - 1;
    updateRats(1000, 0);
    assert(!shadow.isHumanoid);
    progress.worldTimeMs++;
    updateRats(1000, 0);
    assert(isShadow(shadow));
    progress.worldTimeMs += DAY_PHASE_NIGHT_MS;
    updateRats(1000, 0);
    assert(!shadow.isHumanoid);
    progress.worldTimeMs = DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS;
    shadow.isRuneKeeper = shadow.isHumanoid = true;
    updateRats(1000, 0);
    assert(shadow.isHumanoid && !isShadow(shadow));
    shadow.isRuneKeeper = false;
    updateRats(1000, 0);

    float lightX = 0, lightY = 0;
    px = WORLD_SPAWN_X; py = WORLD_SPAWN_Y;
    progress.nightFlags = NIGHT_TORCH_OWNED;
    assert(shadowLightAt(px, py, 1000, lightX, lightY));
    shadow.x = px + 10; shadow.y = py; shadow.engaged = true;
    progress.hp = maxPlayerHp(); invulnerableUntil = 0; shadow.attackAt = 0;
    ratAttack(1000, 2);
    assert(progress.hp == maxPlayerHp() && shadow.attackAt == 0);
    updateRats(1000, 0);
    assert(!shadow.engaged);
    bool retreated = false;
    for (int y = 40; y < WORLD_HEIGHT - 40 && !retreated; y += 12) {
        for (int x = 40; x < WORLD_WIDTH - 50 && !retreated; x += 12) {
            if (!canWalk(x, y) || !canWalk(x + 10, y) || !canWalk(x + 14, y)) continue;
            px = x; py = y; shadow.x = x + 10; shadow.y = y; shadow.engaged = true;
            updateRats(1000, 0.1f);
            retreated = shadow.x > x + 10;
            assert(!shadow.engaged);
        }
    }
    assert(retreated);
    progress.nightFlags = 0;
    bool foundDark = false;
    for (int y = 40; y < WORLD_HEIGHT - 40 && !foundDark; y += 12) {
        for (int x = 40; x < WORLD_WIDTH - 50 && !foundDark; x += 12) {
            if (shadowLightAt(x, y, 1000, lightX, lightY)
                || shadowLightAt(x + 10, y, 1000, lightX, lightY)) continue;
            px = x; py = y; shadow.x = x + 10; shadow.y = y;
            shadow.attackAt = 0; shadow.tongueAt = 0;
            ratAttack(1000, 2);
            foundDark = shadow.attackAt > 1000;
        }
    }
    assert(foundDark);
    campfireBurnUntil = 5000;
    assert(shadowLightAt(CAMPFIRE_X, CAMPFIRE_Y, 1000, lightX, lightY));
    campfireBurnUntil = 0;
    assert(shadowLightAt(SHOP_DOOR_X - 19, SHOP_DOOR_Y - 14, 1000, lightX, lightY));
    bool foundLamp = false;
    for (const auto &profile : frontierMaps) {
        progress.chunkX = profile.x; progress.chunkY = profile.y;
        selectWorldMap(profile.x, profile.y);
        for (uint16_t index = 0; index < WORLD_PROP_COUNT; index++) {
            if (worldProps[index].asset == ASSET_FRONTIER_LANTERN_POST) {
                assert(shadowLightAt(worldProps[index].x, worldProps[index].y, 1000, lightX, lightY));
                foundLamp = true;
                break;
            }
        }
        if (foundLamp) break;
    }
    assert(foundLamp);

    // A daytime humanoid scavenger must not be reported as a night shadow.
    progress.worldTimeMs = 0;
    progress.nightFlags = 0;
    for (auto &xp : progress.skillXp) xp = xpTable[99];
    Rat &scavenger = rats[0];
    scavenger = {};
    scavenger.alive = scavenger.isHumanoid = true;
    scavenger.enemyDefinition = 3;
    scavenger.level = 1;
    scavenger.x = px; scavenger.y = py;
    invulnerableUntil = 0;
    bool sawHit = false, sawMiss = false;
    for (int attempt = 0; attempt < 128 && !(sawHit && sawMiss); ++attempt) {
        progress.hp = maxPlayerHp();
        scavenger.attackAt = 0;
        ratAttack(1000, 0);
        assert(strstr(message, enemyDefinitions[3].name));
        assert(!strstr(message, "shadow"));
        sawHit |= progress.hp < maxPlayerHp();
        sawMiss |= progress.hp == maxPlayerHp();
    }
    assert(sawHit && sawMiss);
    scavenger.hp = 0;
    resolveEnemyDamage(1000, 0, 1, false);
    assert(strstr(message, enemyDefinitions[3].name));
    assert(!strstr(message, "shadow"));
    puts("PASS: shadows appear only at night and avoid light");
}