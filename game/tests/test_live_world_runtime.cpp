#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <cstdio>

static void testRosterRestartCooldowns() {
    gameClock = sim::runtime.now = 8 * 60 * 60 * 1000;
    activeHero = runtimeHero = 0;
    insideShop = insideTownBank = insideCave = bankOpen = menu = inventoryOpen = false;
    resting = seekingShop = seekingBank = seekingCraft = false;
    progress.chunkX = townBank.chunkX;
    progress.chunkY = townBank.chunkY;
    progress.worldTimeMs = 0;
    progress.style = STYLE_MELEE;
    progress.skillXp[SKILL_ATTACK] = xpTable[33];
    progress.skillXp[SKILL_STRENGTH] = xpTable[23];
    progress.skillXp[SKILL_DEFENCE] = xpTable[22];
    progress.skillXp[SKILL_HITPOINTS] = xpTable[31];
    progress.woodcutXp = xpTable[18];
    progress.swordTier = 2;
    progress.axeTier = 1;
    preferredSkill = PREFER_STRENGTH;
    px = mossgate.arrivalX; py = mossgate.arrivalY;
    playerAttackAt = gameClock + 900;
    nextChopAt = gameClock + 1000;
    nextBankVisitAt = gameClock + 30000;
    nextActivityReviewAt = gameClock + ACTIVITY_REVIEW_MS;
    invulnerableUntil = strengthUntil = focusUntil = gameClock + 5000;
    lastRegenAt = autoGoalCheckedAt = gameClock;
    spellRuntime.mendReady = spellRuntime.fireReady = gameClock + 12000;
    spellCast = {CAST_FIRE, gameClock};
    captureHero(heroes[0]);
    for (uint8_t i = 1; i < HERO_COUNT; ++i) {
        heroes[i] = heroes[0];
        heroes[i].progress.gold += i;
        heroes[i].lives += i;
    }
    assert(saveHeroRoster());
    HeroRuntime saved[HERO_COUNT];
    memcpy(saved, heroes, sizeof(saved));

    gameClock = sim::runtime.now = 1000;
    assert(loadHeroRoster());
    for (uint8_t i = 0; i < HERO_COUNT; ++i) {
        assert(memcmp(&saved[i].progress, &heroes[i].progress, sizeof(Progress)) == 0);
        assert(memcmp(saved[i].packed, heroes[i].packed, sizeof(saved[i].packed)) == 0);
        assert(saved[i].lives == heroes[i].lives && saved[i].preferred == heroes[i].preferred);
    }
    for (uint8_t i = 0; i < HERO_COUNT; ++i) {
        if (i != activeHero) assert(switchControlledHeroTo(i, gameMillis()));
        assert(timeReached(gameMillis(), playerAttackAt));
        assert(timeReached(gameMillis(), nextChopAt));
        assert(timeReached(gameMillis(), spellRuntime.fireReady));
        assert(!strengthActive(gameMillis()) && !focusActive(gameMillis()));
        progress.learnedSpells = 0;
        progress.hp = maxPlayerHp();
        manualControl = false;
        selectWorldMap(progress.chunkX, progress.chunkY);
        navInit(nav);
        for (auto &enemy : rats) enemy.alive = enemy.engaged = false;
        spawnChicken(CHICKEN_COUNT - 1, gameMillis());
        Rat &rooster = rats[CHICKEN_START + CHICKEN_COUNT - 1];
        px = rooster.x + 10; py = rooster.y;
        testSpeed = i < 2 ? (i ? 10 : 1) : 20;
        textOnlyMode = i >= 2;
        lastTick = lastCheckpointWallAt = millis();
        uint32_t started = gameMillis();
        while (rooster.alive && gameMillis() - started < 15000) {
            sim::runtime.now += 50;
            loop();
        }
        assert(!rooster.alive);
        assert(!insideShop && !mossgateInnStartedAt[runtimeHero]);

        for (auto &enemy : rats) {
            enemy.alive = enemy.engaged = false;
            enemy.respawnAt = gameMillis() + 60000;
        }
        for (auto &tree : treeStates) tree = {};
        for (auto &item : groundItems) item = {};
        progress.hp = maxPlayerHp();
        progress.chickenFeathers = 0;
        for (auto tier : {TREE_NORMAL, TREE_OAK, TREE_MAPLE, TREE_YEW})
            setInventoryCount(treeLogItem(tier), 0);
        resting = seekingShop = seekingBank = seekingCraft = false;
        challengeDrive.journey = CHALLENGE_IDLE;
        suggestSkill(PREFER_WOODCUTTING);
        float treeX, treeY;
        assert(chooseTree(treeX, treeY));
        uint8_t logItem = treeLogItem(treeTier(worldProps[chopTarget].asset));
        px = treeX; py = treeY;
        uint32_t woodXp = progress.woodcutXp;
        started = gameMillis();
        while (progress.woodcutXp == woodXp && gameMillis() - started < 15000) {
            sim::runtime.now += 50;
            loop();
        }
        if (progress.woodcutXp == woodXp)
            fprintf(stderr, "hero=%u speed=%u pos=%.1f,%.1f tree=%d nextChop=%u now=%u goal=%s/%s shop=%u bank=%u message=%s\n",
                i, testSpeed, px, py, chopTarget, nextChopAt, gameMillis(),
                telemetryGoal, telemetryReason, insideShop, bankOpen, message);
        assert(progress.woodcutXp > woodXp);
        bool logsDropped = false;
        for (const auto &item : groundItems)
            logsDropped |= item.active && item.type == logItem;
        assert(logsDropped || inventoryCount(logItem) > 0);
    }

    // Switching within a boot must not reset a legitimate attack cooldown.
    playerAttackAt = gameMillis() + 1000;
    uint32_t cooldown = playerAttackAt;
    uint8_t chosen = activeHero;
    assert(switchControlledHeroTo((chosen + 1) % HERO_COUNT, gameMillis()));
    assert(switchControlledHeroTo(chosen, gameMillis()));
    assert(playerAttackAt == cooldown && !timeReached(gameMillis(), playerAttackAt));
}

int main() {
    char temporary[] = "/tmp/hollowroad-live-XXXXXX";
    assert(mkdtemp(temporary));
    SD.root = temporary;
    sim::runtime.nvs = std::filesystem::path(temporary) / "save.nvs";
    setup();
    activeHero = runtimeHero = 0;
    captureHero(heroes[0]);
    for (uint8_t i = 1; i < HERO_COUNT; ++i) {
        heroes[i].progress.chunkX = progress.chunkX + 1;
        heroes[i].preferred = PREFER_WOODCUTTING;
        heroes[i].progress.axeTier = 1;
        heroes[i].progress.woodcutXp = 0;
    }
    // Neither same-map nor distant saves participate in simulation anymore.
    heroes[1].progress.chunkX=progress.chunkX;
    heroes[1].progress.hp=1;
    HeroRuntime frozen[HERO_COUNT];
    memcpy(frozen,heroes,sizeof(heroes));
    manualControl=true;
    for(uint8_t speed:{1,10,20}) {
        testSpeed=speed;
        textOnlyMode=speed==20;
        for(int i=0;i<120;++i) {
            sim::runtime.now+=1000;
            loop();
        }
    }
    saveProgress(gameMillis());
    assert(validHeroRosterExists());
    for(uint8_t i=1;i<HERO_COUNT;++i)
        assert(memcmp(&frozen[i],&heroes[i],sizeof(HeroRuntime))==0);

    // Menus and all informational overlays permit regeneration and world time.
    manualControl = true;
    for (int overlay = 0; overlay < 3; ++overlay) {
        menu = overlay == 0; inventoryOpen = overlay == 1; skillsOpen = overlay == 2;
        progress.hp = 1;
        lastRegenAt = 0;
        gameClock = 100000;
        sim::runtime.now += 33;
        lastTick = sim::runtime.now - 33;
        auto before = gameClock;
        loop();
        assert(gameClock > before);
        assert(progress.hp > 1);
        assert(overlay != 0 || menu);
        assert(overlay != 1 || inventoryOpen);
        assert(overlay != 2 || skillsOpen);
    }
    // Cosmetic visitor updates leave live overlay state alone.
    heroes[1].progress.chunkX = progress.chunkX;
    heroes[1].progress.chunkY = progress.chunkY;
    inventoryOpen = true; skillsOpen = false; menu = true;
    inventorySelection = 3; bankSelection = 2;
    sim::runtime.now += 1000;
    updateRosterVisitor(millis());
    assert(inventoryOpen && menu && inventorySelection == 3 && bankSelection == 2);
    assert(runtimeHero == activeHero);
    heroes[1].progress.chunkX++;
    // Frequent dirty/urgent requests cannot bypass real-time checkpoint cadence.
    for(uint8_t speed:{1,10,20}) {
        testSpeed=speed;
        lastCheckpointWallAt = sim::runtime.now;
        auto checkpoint = lastCheckpointWallAt;
        for (int i = 0; i < 100; ++i) {
            saveSoon = true;
            sim::runtime.now += 33;
            loop();
        }
        assert(lastCheckpointWallAt == checkpoint);
        sim::runtime.now += SAVE_INTERVAL_MS;
        loop();
        assert(lastCheckpointWallAt == sim::runtime.now);
    }
    testRosterRestartCooldowns();
    printf("PASS: live overlays, frozen inactive saves, checkpoint throttle and reboot combat/gathering; hero=%zu bytes\n", sizeof(HeroRuntime));
    printf("Per hero: bank=%zu nav-cache=%zu bytes\n", sizeof(HeroBankState), sizeof(NavFlagCache));
}
