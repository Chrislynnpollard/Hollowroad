#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <assert.h>
#include <stdio.h>

static void advanceUntilChunk(int16_t x, int16_t y, int maximumFrames) {
    for (int frame = 0; frame < maximumFrames; frame++) {
        sim::runtime.now += 33;
        loop();
        if (progress.chunkX == x && progress.chunkY == y) return;
    }
    fprintf(stderr, "timed out seeking (%d,%d), at (%d,%d) pos %.1f,%.1f journey %u goal %s/%s\n",
            x, y, progress.chunkX, progress.chunkY, px, py, challengeDrive.journey,
            telemetryGoal, telemetryReason);
    assert(false && "autonomous challenge travel timed out");
}

static void quietEncounters() {
    for (auto &rat : rats) {
        rat.alive = false;
        rat.engaged = false;
        rat.respawnAt = sim::runtime.now + 10000000;
    }
}

int main(int argc, char **argv) {
    assert(argc == 3);
    sim::runtime.output = argv[1];
    sim::runtime.nvs = argv[2];
    std::filesystem::create_directories(sim::runtime.output);
    setup();

    for (uint8_t slot = 0; slot < CHICKEN_COUNT; slot++) {
        const Rat &chicken = rats[CHICKEN_START + slot];
        assert(chicken.alive && chicken.isChicken && chicken.level == 1 && chicken.hp == 3);
        assert(!chicken.engaged);
    }
    rats[CHICKEN_START].x = px + 6;
    rats[CHICKEN_START].y = py;
    updateChickens(millis());
    assert(!rats[CHICKEN_START].engaged); // chickens never initiate combat

    int appleTree = -1;
    for (int i = 0; i < WORLD_PROP_COUNT; i++) {
        if (worldProps[i].asset == ASSET_APPLE_TREE) { appleTree = i; break; }
    }
    assert(appleTree >= 0);
    progress.apples = 0;
    px = worldProps[appleTree].x;
    py = forageApproachY(appleTree);
    updateOutdoorForaging(millis());
    assert(progress.apples == 2 && !forageStates[appleTree].active);

    int firstForage = -1, secondForage = -1;
    for (int i = 0; i < WORLD_PROP_COUNT; i++) {
        if (!isForageProp(worldProps[i].asset)) continue;
        if (firstForage < 0) firstForage = i;
        else { secondForage = i; break; }
    }
    assert(firstForage >= 0 && secondForage >= 0);
    forageTarget = rejectedForageTarget = -1;
    px = worldProps[firstForage].x; py = worldProps[firstForage].y;
    float forageX, forageY;
    assert(chooseForagingTarget(forageX, forageY));
    assert(forageTarget == firstForage);
    px = worldProps[secondForage].x; py = worldProps[secondForage].y;
    assert(chooseForagingTarget(forageX, forageY));
    assert(forageTarget == firstForage); // retain the chosen node while travelling
    rejectedForageTarget = firstForage;
    forageTargetRetryAt = millis() + 10000;
    forageTarget = -1;
    assert(chooseForagingTarget(forageX, forageY));
    assert(forageTarget != firstForage); // watchdog rejection selects another node

    int runeStone = -1;
    for (int i = 0; i < WORLD_PROP_COUNT; i++) {
        if (worldProps[i].asset == ASSET_RUNE_STONE_MOSS) { runeStone = i; break; }
    }
    assert(runeStone >= 0 && isRunestoneProp(worldProps[runeStone].asset));
    uint16_t runestonesBefore = progress.runestones;
    uint32_t magicXpBefore = progress.skillXp[SKILL_MAGIC];
    progress.style = STYLE_MAGIC;
    px = worldProps[runeStone].x;
    py = worldProps[runeStone].y + 30;
    runestoneTarget = runeStone;
    playerAttackAt = 0;
    for (uint8_t strike = 0; strike < 3; strike++) {
        updateRunestoneMining(sim::runtime.now);
        sim::runtime.now += 900;
    }
    gameClock = sim::runtime.now;
    assert(progress.runestones == runestonesBefore + 1);
    assert(progress.skillXp[SKILL_MAGIC] == magicXpBefore + 24);
    assert(!forageStates[runeStone].active);

    progress.chunkX = 0;
    progress.chunkY = -1;
    preferredSkill = PREFER_FORAGING;
    challengeDrive.journey = CHALLENGE_EXPLORE_OLDWOOD;
    challengeDrive.exploreUntil = millis();
    float travelX, travelY;
    assert(chooseChallengeTravel(travelX, travelY));
    assert(challengeDrive.journey == CHALLENGE_SEEK_GROVE);
    assert(travelX == 768 && travelY == 168);
    assert(strcmp(telemetryReason, "seek_richer_growth") == 0);

    progress.chunkX = progress.chunkY = 0;
    progress.skillXp[SKILL_ATTACK] = xpTable[20];
    progress.skillXp[SKILL_STRENGTH] = xpTable[20];
    progress.skillXp[SKILL_DEFENCE] = xpTable[20];
    progress.skillXp[SKILL_HITPOINTS] = xpTable[20];
    progress.swordTier = 2;
    progress.shieldTier = 2;
    px = WORLD_SPAWN_X;
    py = WORLD_SPAWN_Y;
    progress.hp = maxPlayerHp();
    preferredSkill = PREFER_ATTACK;
    resting = seekingShop = seekingBank = seekingCave = false;
    nextShopVisitAt = nextBankVisitAt = nextCaveVisitAt = sim::runtime.now + 1000000;
    selectWorldMap(0, 0);
    navInit(nav);
    resetChunkRuntime(sim::runtime.now);
    quietEncounters();
    for (auto &item : groundItems) item.active = false;
    challengeDrive.journey = CHALLENGE_IDLE;
    challengeDrive.confidence = challengeDrive.threshold;
    challengeDrive.nextDecisionAt = sim::runtime.now;

    advanceUntilChunk(0, -1, 30000);
    assert(challengeDrive.journey == CHALLENGE_EXPLORE_OLDWOOD);

    quietEncounters();
    challengeDrive.exploreUntil = sim::runtime.now;
    advanceUntilChunk(1, -1, 30000);
    assert(challengeDrive.journey == CHALLENGE_EXPLORE_GROVE);
    for (int frame = 0; frame < 120; frame++) {
        sim::runtime.now += 33;
        loop();
        assert(progress.chunkX == 1 && progress.chunkY == -1);
    }

    quietEncounters();
    challengeDrive.exploreUntil = sim::runtime.now;
    advanceUntilChunk(0, -2, 60000);
    assert(challengeDrive.journey == CHALLENGE_EXPLORE_TIER2);
    assert(worldProps == slateback_reachProps);
    assert(chunkBiomeTier({progress.chunkX, progress.chunkY}) == 2);

    quietEncounters();
    challengeLearnCaution(challengeDrive, sim::runtime.now, true);
    advanceUntilChunk(0, 0, 60000);
    assert(challengeDrive.journey == CHALLENGE_IDLE);
    assert(challengeDrive.confidence == 0);

    quietEncounters();
    progress.hp = std::max<uint8_t>(1, maxPlayerHp() / 5);
    resting = true;
    rats[0].alive = true;
    rats[0].isBoss = false;
    rats[0].isCaveBear = false;
    rats[0].level = 1;
    rats[0].hp = ratMaxHp(rats[0].level);
    rats[0].x = px + 10;
    rats[0].y = py;
    playerAttackAt = 0;
    uint8_t enemyHp = rats[0].hp;
    assert(nearestRatInRange() == -1);
    updateCombat(millis());
    assert(rats[0].hp == enemyHp && !rats[0].engaged);


    progress.chunkX = 1;
    progress.chunkY = -1;
    selectWorldMap(1, -1);
    resetChunkRuntime(sim::runtime.now);
    int bossIndex = -1;
    for (uint8_t index = 0; index < ENCOUNTER_COUNT; index++) {
        if (rats[index].isBoss) { bossIndex = index; break; }
    }
    assert(bossIndex >= 0);
    rats[bossIndex].alive = false;
    rats[bossIndex].respawnAt = sim::runtime.now + BOSS_RESPAWN_MS;
    uint32_t bossDeadline = rats[bossIndex].respawnAt;
    cacheCurrentChunkRuntime();
    progress.chunkX = progress.chunkY = 0;
    selectWorldMap(0, 0);
    resetChunkRuntime(sim::runtime.now);
    progress.chunkX = 1;
    progress.chunkY = -1;
    selectWorldMap(1, -1);
    loadChunkRuntime(sim::runtime.now);
    assert(!rats[bossIndex].alive && rats[bossIndex].respawnAt == bossDeadline);
    assert(BOSS_RESPAWN_MS == 30UL * 60UL * 1000UL);

    progress.style = STYLE_MAGIC;
    preferredSkill = PREFER_MAGIC;
    progress.hp = maxPlayerHp();
    progress.runes = progress.runestones = 0;
    resting = seekingShop = seekingBank = false;
    rats[0].alive = true;
    rats[0].engaged = false;
    rats[0].isBoss = rats[0].isCaveBear = false;
    rats[0].level = 1;
    rats[0].hp = ratMaxHp(1);
    rats[0].x = px + 10;
    rats[0].y = py;
    assert(nearestRatInRange() == -1);
    progress.runestones = 1;
    assert(nearestRatInRange() == -1);
    uint32_t magicBeforeCraft = progress.skillXp[SKILL_MAGIC];
    px = craftingStation.approachX;
    py = craftingStation.approachY;
    seekingCraft = true;
    useCraftingStation(sim::runtime.now);
    assert(progress.runestones == 0 && progress.runes == 1);
    assert(progress.skillXp[SKILL_MAGIC] == magicBeforeCraft + 2);
    rats[0].x = px + 10;
    rats[0].y = py;
    assert(!seekingCraft && nearestRatInRange() == 0);
    rats[0].hp = 60;
    playerAttackAt = 0;
    playerAttack(sim::runtime.now, 0);
    assert(progress.runestones == 0 && progress.runes == 0);
    assert(rats[0].engaged);
    progress.bowTier = 0;
    respondToEmptyMagic(sim::runtime.now);
    assert(progress.style == STYLE_MELEE && preferredSkill == PREFER_ATTACK);

    progress.runes = 0;
    uint8_t taken = pickupItem(ITEM_TEAL_RUNE, 3);
    assert(taken == 3 && progress.runes == 3);
    assert(runeKeeperEncounterIndex() >= 0);

    ensureCaveImps(sim::runtime.now);
    for (uint8_t slot=0;slot<CAVE_IMP_COUNT;slot++) {
        const Rat &imp=rats[CAVE_IMP_START+slot];
        assert(imp.alive && imp.isCaveImp && imp.level==caveImpSpawns[slot].level);
    }
    assert(pickupItem(ITEM_CLOTH_CHEST_2)==1 && progress.clothChestTier==2);
    assert(pickupItem(ITEM_CLOTH_PANTS_3)==1 && progress.clothPantsTier==3);
    assert(clothArmorRating()==7);
    assert(clothChestOverlayAssetIds[1][2][0] == ASSET_EQUIP_CLOTH_CHEST_2_SOUTH_IDLE);
    assert(clothPantsOverlayAssetIds[2][3][1] == ASSET_EQUIP_CLOTH_PANTS_3_WEST_ACTION);
    progress.chickenFeathers = 16;
    progress.chickenHat = progress.chickenPants = 0;
    useCraftingStation(sim::runtime.now);
    assert(progress.chickenHat == 1 && progress.chickenFeathers == 10);
    useCraftingStation(sim::runtime.now);
    assert(progress.chickenPants == 1 && progress.chickenFeathers == 0);
    assert(chickenHatOverlayAssetIds[0][1] == ASSET_EQUIP_CHICKEN_HAT_NORTH_ACTION);
    assert(chickenPantsOverlayAssetIds[3][0] == ASSET_EQUIP_CHICKEN_PANTS_WEST_IDLE);
    assert(clothArmorRating() >= 2);
    progress.clothChestTier=0;
    assert(nextCaveImpArmorDrop()==ITEM_CLOTH_CHEST_1);
    assert(pickupItem(ITEM_CLOTH_CHEST_1)==1 && progress.clothChestTier==1);
    assert(nextCaveImpArmorDrop()==ITEM_LEATHER_JACKET);
    assert(pickupItem(ITEM_LEATHER_JACKET)==1 && progress.clothChestTier==4);
    assert(nextCaveImpArmorDrop()==ITEM_LEATHER_CAP);
    assert(pickupItem(ITEM_LEATHER_CAP)==1 && progress.chickenHat==2);
    assert(nextCaveImpArmorDrop()==ITEM_LEATHER_PANTS);
    assert(pickupItem(ITEM_LEATHER_PANTS)==1 && progress.chickenPants==2);
    assert(nextCaveImpArmorDrop()==SHOP_ITEM_NONE && clothArmorRating()==14);
    assert(leatherCapOverlayAssetIds[0][1] == ASSET_EQUIP_LEATHER_CAP_NORTH_ACTION);
    assert(leatherPantsOverlayAssetIds[3][0] == ASSET_EQUIP_LEATHER_PANTS_WEST_IDLE);
    pickupItem(ITEM_CLOTH_CHEST_1);
    assert(packedEquipment[ITEM_CLOTH_CHEST_1]==1);

    progress.skillXp[SKILL_ATTACK] = 123456;
    progress.gold = 999;
    progress.swordTier = 5;
    progress.chunkX = progress.chunkY = 1;
    bankStore.counts[ITEM_GOLD] = 500;
    bankStore.counts[ITEM_MOSSWATCH_FANGBLADE] = 1;
    packedEquipment[ITEM_WAYSTONE_LONGBOW] = 1;
    challengeDrive.confidence = 12;
    progress.hp = 0;
    handlePlayerDeath(sim::runtime.now);
    assert(progress.hp == STARTING_HP);
    assert(progress.skillXp[SKILL_ATTACK] == 0 && progress.gold == 0);
    assert(progress.swordTier == 0 && progress.chunkX == 0 && progress.chunkY == 0);
    assert(progress.clothChestTier == 0 && progress.clothPantsTier == 0);
    assert(progress.chickenFeathers == 0 && progress.chickenHat == 0 && progress.chickenPants == 0);
    assert(bankStore.counts[ITEM_GOLD] == 0 && bankStore.counts[ITEM_MOSSWATCH_FANGBLADE] == 0);
    assert(packedEquipment[ITEM_WAYSTONE_LONGBOW] == 0);
    assert(challengeDrive.confidence == 0 && preferredSkill < PREFERRED_SKILL_COUNT);
    assert(storage.getUInt("generation", 0) == CHARACTER_GENERATION);
    assert(storage.getBytesLength("save") == sizeof(SaveBlob));
    assert(storage.isKey("roster") && storage.isKey("banks") && !storage.isKey("bank"));
}
