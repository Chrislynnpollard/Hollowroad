#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>

int main(int argc, char **argv) {
    assert(argc == 2);
    sim::runtime.output = argv[1];
    sim::runtime.nvs = sim::runtime.output / "save.nvs";
    std::filesystem::create_directories(sim::runtime.output);
    setup();
    uint32_t originalXp = 0;
    for (uint8_t level = 1; level < 99; level++) {
        originalXp += (uint32_t)floorf((level + 300.0f * powf(2.0f, level / 7.0f)) / 4.0f);
        assert(xpTable[level+1] == originalXp);
        assert(levelForXp(originalXp) == level+1);
        assert(levelForXp(originalXp-1) == level);
    }
    progress.chunkX = progress.chunkY = 0;
    insideShop = insideTownBank = insideCave = false;
    selectWorldMap(0, 0);
    for (auto &item : groundItems) item.active = false;
    AuthoredItemPlacement entry = {0, 0, (uint16_t)WORLD_SPAWN_X, (uint16_t)WORLD_SPAWN_Y,
                                   ITEM_APPLE, 1, 2000, false};
    uint32_t due = 0;
    updateAuthoredGroundItems(1000, &entry, 1, &due);
    assert(groundItems[0].active && groundItems[0].type == ITEM_APPLE);
    updateAuthoredGroundItems(1100, &entry, 1, &due);
    assert(!groundItems[1].active);
    groundItems[0].active = false;
    updateAuthoredGroundItems(1200, &entry, 1, &due);
    assert(!groundItems[0].active);
    updateAuthoredGroundItems(3200, &entry, 1, &due);
    assert(groundItems[0].active);
    groundItems[0].active = false;
    progress.chunkX = 1;
    updateAuthoredGroundItems(9000, &entry, 1, &due);
    assert(!groundItems[0].active);
    progress.chunkX = 0;
    insideShop = true;
    updateAuthoredGroundItems(9000, &entry, 1, &due);
    assert(!groundItems[0].active);
    insideShop = false;
    for (auto &item : groundItems) item.active = true;
    updateAuthoredGroundItems(9000, &entry, 1, &due);
    assert(groundItems[1].type != ITEM_APPLE || groundItems[1].x != entry.x);
    assert(itemDefinitions[ITEM_APPLE].heal == 4);
    assert(shopItemOffer(ITEM_TRAIL_BREAD).price == itemDefinitions[ITEM_TRAIL_BREAD].buy);
    progress.apples = 0;
    assert(pickupItem(ITEM_APPLE, 3) == 3 && progress.apples == 3);
    progress.apples = 19;
    assert(pickupItem(ITEM_APPLE, 3) == 1 && progress.apples == 20);
    progress.healthPotions = 0;
    assert(pickupItem(ITEM_HEALTH_POTION, 2) == 2 && progress.healthPotions == 2);
    progress.flint = 0;
    assert(pickupItem(ITEM_FLINT, 7) == 7 && progress.flint == 7);
    puts("PASS: authored items, respawn, chunk/indoor exclusions, and source-backed item stats.");
}