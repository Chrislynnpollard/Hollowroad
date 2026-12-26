#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>

int main(int argc, char **argv) {
    auto output = std::filesystem::path(argc > 1 ? argv[1] : "/tmp/idleatom-inn-runtime");
    std::filesystem::create_directories(output);
    sim::runtime.output = output;
    sim::runtime.nvs = output / "save.nvs";
#ifdef CARDPUTER_HOLLOWROAD
    SD.root = output;
#endif
    setup();
    progress.chunkX = townBank.chunkX; progress.chunkY = townBank.chunkY;
    selectWorldMap(progress.chunkX, progress.chunkY);
    insideShop = insideTownBank = insideCave = resting = false;
    seekingShop = seekingBank = seekingCraft = false;
    chopTarget = -1; challengeDrive.journey = CHALLENGE_IDLE;
    progress.style = STYLE_MELEE; px = mossgate.arrivalX; py = mossgate.arrivalY;
    for (auto &enemy : rats) enemy.alive = false;
    Rat &rooster = rats[CHICKEN_START];
    rooster = {}; rooster.alive = rooster.isChicken = rooster.isRooster = true;
    rooster.x = px + 10; rooster.y = py;
    seekingCraft = true;
    assert(nearestRatInRange() < 0);
    rooster.engaged = true;
    assert(nearestRatInRange() == CHICKEN_START);
    seekingCraft = false; chopTarget = 0;
    assert(nearestRatInRange() == CHICKEN_START);
    progress.style = STYLE_MAGIC; progress.runes = 0; progress.runestones = 1;
    progress.bowTier = 0; progress.hp = maxPlayerHp();
    respondToEmptyMagic(1000);
    assert(progress.style == STYLE_MELEE && nearestRatInRange() == CHICKEN_START);
    rooster.hp = 10; rooster.level = 1; rooster.attackAt = 100000;
    playerAttackAt = 0;
    updateCombat(1000);
    assert(playerAttackAt > 1000);
    resting = true;
    assert(nearestRatInRange() == CHICKEN_START);
    resting = false; chopTarget = -1; rooster.alive = false;
    progress.discoveryFlags = MOSSGATE_REACHED | MOSSGATE_INN_WELCOME;
    insideShop = true; insideTownBank = insideCave = false;
    const uint32_t times[] = {123456, DAY_PHASE_DAY_MS + 1000,
        DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS + 1000,
        DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS + DAY_PHASE_NIGHT_MS + 1000};
    for (uint32_t time : times) {
        progress.worldTimeMs = time; progress.gold = 100; progress.hp = 1;
        mossgateInnStartedAt[runtimeHero] = 0;
        mossgateInnSleeping[runtimeHero] = false;
        assert(updateMossgateInn(10000, false));
        assert(updateMossgateInn(15000, false));
        assert(progress.worldTimeMs == time && progress.gold == 75 && progress.hp == maxPlayerHp());
    }
    progress.worldTimeMs = times[2]; progress.gold = 100; progress.hp = 1;
    mossgateInnStartedAt[runtimeHero] = 0;
    mossgateInnSleeping[runtimeHero] = false;
    assert(updateMossgateInn(20000, false));
    assert(!updateMossgateInn(22000, true));
    assert(progress.worldTimeMs == times[2] && progress.gold == 100 && progress.hp == 1);

    gameClock = sim::runtime.now = 30000;
    activeHero = runtimeHero = 0;
    progress.worldTimeMs = times[2]; progress.gold = 100; progress.hp = 1;
    progress.discoveryFlags = MOSSGATE_REACHED | MOSSGATE_INN_WELCOME;
    insideShop = true; resting = false;
    for (uint8_t index = 0; index < HERO_COUNT; ++index) {
        mossgateInnStartedAt[index] = 0;
        mossgateInnSleeping[index] = false;
        heroes[index].alive = true;
        heroes[index].progress.hp = 10;
        heroes[index].progress.chunkX = 0;
        heroes[index].progress.chunkY = 0;
        heroes[index].x = WORLD_SPAWN_X;
        heroes[index].y = WORLD_SPAWN_Y;
        heroes[index].insideShop = heroes[index].insideTownBank = heroes[index].insideCave = false;
    }
    heroes[1].insideShop = true;
    heroes[3].alive = false;
    innHandoffHero = HERO_COUNT;
    assert(updateMossgateInn(30000, false));
    assert(updateMossgateInn(35000, false));
    assert(activeHero == 0 && mossgateInnSleeping[0] && innHandoffHero == 0);
    handoffInnHero(35000);
    assert(activeHero == 2 && runtimeHero == 2 && mossgateInnSleeping[0]);
    assert(progress.worldTimeMs == times[2] && heroes[0].insideShop);
    heroes[0].preferred = PREFER_ATTACK;
    uint32_t sleepingXp = heroes[0].progress.skillXp[SKILL_ATTACK];
    updateRosterVisitor(millis());
    assert(heroes[0].progress.skillXp[SKILL_ATTACK] == sleepingXp);
    progress.worldTimeMs = DAY_CYCLE_MS - 1;
    wakeMossgateInnSleepers();
    assert(mossgateInnSleeping[0] && heroes[0].insideShop);
    progress.worldTimeMs = 0;
    wakeMossgateInnSleepers();
    assert(mossgateInnSleeping[0] && heroes[0].insideShop);
    // A saved sleeper stays unchanged until selected again.
    assert(switchControlledHeroTo(0,35500));
    wakeMossgateInnSleepers();
    assert(!mossgateInnSleeping[0] && !resting);
    assert(switchControlledHeroTo(2,35600));


    for (uint8_t index = 0; index < HERO_COUNT; ++index) {
        heroes[index].alive = false;
        mossgateInnSleeping[index] = true;
    }
    heroes[activeHero].alive = true;
    innHandoffHero = activeHero;
    handoffInnHero(36000);
    assert(activeHero == 2 && mossgateInnSleeping[2] && !heroes[3].alive);

    for (uint8_t index = 0; index < HERO_COUNT; ++index) {
        heroes[index].alive = false;
        mossgateInnSleeping[index] = false;
        mossgateInnStartedAt[index] = 0;
    }
    heroes[2].alive = heroes[1].alive = true;
    heroes[1].progress.hp = 10;
    heroes[1].progress.chunkX = heroes[1].progress.chunkY = 0;
    heroes[1].insideShop = heroes[1].insideTownBank = heroes[1].insideCave = false;
    progress.chunkX = townBank.chunkX; progress.chunkY = townBank.chunkY;
    selectWorldMap(progress.chunkX, progress.chunkY); navInit(nav);
    insideShop = true; insideTownBank = insideCave = false;
    manualControl = bankOpen = inventoryOpen = menu = false;
    progress.worldTimeMs = times[2]; progress.gold = 100; progress.hp = 1;
    progress.discoveryFlags = MOSSGATE_REACHED | MOSSGATE_INN_WELCOME;
    px = 64; py = 88;
    gameClock = 50000; sim::runtime.now = 50033; lastTick = 50000;
    mossgateInnStartedAt[2] = 45000;
    loop();
    assert(activeHero == 1 && runtimeHero == 1 && mossgateInnSleeping[2]);
    assert(progress.worldTimeMs == times[2] + 33);
    puts("PASS: inn keeps world time, hands off to an awake hero, and wakes sleepers at daylight");
}