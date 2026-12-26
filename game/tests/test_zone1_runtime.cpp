#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <assert.h>

static void assertForageYield(uint8_t expected) {
    for (int i = 0; i < WORLD_PROP_COUNT; i++) {
        if (!isForageProp(worldProps[i].asset) || !forageStates[i].active) continue;
        uint8_t item = forageItemForProp(worldProps[i].asset);
        uint16_t before = inventoryCount(item);
        uint32_t xpBefore = progress.foragingXp;
        px = worldProps[i].x;
        py = worldProps[i].y;
        updateOutdoorForaging(millis());
        assert(inventoryCount(item) == before + expected);
        assert(progress.foragingXp > xpBefore);
        return;
    }
    assert(false && "map has no active forage node");
}

int main(int argc, char **argv) {
    assert(argc >= 3);
    sim::runtime.output = argv[1];
    sim::runtime.nvs = argv[2];
    std::filesystem::create_directories(sim::runtime.output);
    setup();
    if (argc > 3) {
        assert(progress.chunkX == 0 && progress.chunkY == -1);
        assert(worldProps == oldwood_approachProps);
        assert(challengeDrive.journey == CHALLENGE_EXPLORE_OLDWOOD);
        assert(challengeDrive.exploreUntil > millis());
        assert(nav.goalCell == -1);
        assert(rats[6].level == 7); // familiar southern encounter, no tier jump
        assert(!rats[7].isBoss);
        return 0;
    }
    px = 280; py = 4;
    assert(transitionWorldChunk(0, -2, millis()));
    assert(worldProps == oldwood_approachProps);
    assert(progress.chunkX == 0 && progress.chunkY == -1);
    assert(px == 280 && py == 756 && canWalk(px, py));
    assert(rats[6].level == 7 && !rats[7].isBoss);
    assert(chunkForageYield({progress.chunkX, progress.chunkY}) == 2);
    assertForageYield(2);
    assert(bankChests.count == 4);
    px = bankChests[3].x; py = bankChests[3].y + 18;
    assert(canWalk(px,py) && nearestBankChest() == 3);
    beginBankTrip();
    assert(seekingBank && activeBankChest == 3);
    openBank(3, false);
    assert(bankOpen && activeBankChest == 3);
    render(millis());
    closeBank();
    treeStates[18].chopped = true;
    rats[0].hp = 1;
    px = 764; py = 168;
    assert(transitionWorldChunk(2, 0, millis()));
    assert(worldProps == waystone_groveProps);
    assert(progress.chunkX == 1 && progress.chunkY == -1);
    assert(px == 12 && py == 168 && canWalk(px, py));
    assert(rats[7].isBoss && rats[7].level == 13);
    assert(chunkForageYield({progress.chunkX, progress.chunkY}) == 3);
    assertForageYield(3);
    progress.skillXp[SKILL_ATTACK] = xpTable[30];
    spawnRat(7, millis());
    assert(rats[7].level == 13); // player levels never raise enemy stats
    assert(!treeStates[18].chopped);
    px = 4; py = 168;
    assert(transitionWorldChunk(-2, 0, millis()));
    assert(worldProps == oldwood_approachProps);
    assert(treeStates[18].chopped && rats[0].hp == 1);
    assert(nav.goalCell == -1); // old map path distances cannot survive the switch
    activeBankChest = 3;
    px = 280; py = 764;
    assert(transitionWorldChunk(0,2,millis()));
    assert(progress.chunkY == 0 && bankChests.count == 3 && activeBankChest == 0);
    openBank(3,false); // A stale index from the previous chunk is rejected.
    assert(!bankOpen);
    px = 280; py = 4;
    assert(transitionWorldChunk(0,-2,millis()));
    assert(bankChests.count == 4);
    saveProgress(millis());
}
