#define IDLEATOM_SIMULATOR
#define HOLLOWROAD_FRESH_START_ID 2026122501UL
#define HOLLOWROAD_BOOT_SPEED 20
#define HOLLOWROAD_BOOT_TEXT 1
#include "../src/main.cpp"
#include <cassert>

int main(int argc, char **argv) {
    assert(argc == 3);
    std::filesystem::create_directories(argv[1]);
    SD.root = argv[1];
    sim::runtime.nvs = std::filesystem::path(argv[1]) / "save.nvs";
    setup();
    assert(testSpeed==20 && textOnlyMode);
    assert(activeHero == 0 && runtimeHero == 0);
    assert(strcmp(heroes[0].name, "Richter") == 0);
    assert(storage.getUInt("freshstart", 0) == HOLLOWROAD_FRESH_START_ID);

    if (strcmp(argv[2], "seed") == 0) {
        accountProgress.unlocks |= ACCOUNT_FOREMAN_AXE;
        assert(saveAccountProgress());
        assert(storage.putUInt("keep-setting", 73) == sizeof(uint32_t));
        progress.gold = 98765;
        progress.woodcutXp = xpTable[40];
        for (uint8_t i = 1; i < HERO_COUNT; ++i) {
            heroes[i].progress.gold = 98765;
            heroes[i].progress.woodcutXp = xpTable[40];
            for (auto &count : heroBanks[i].counts) count = 5;
        }
        for (auto &count : bankStore.counts) count = 5;
        assert(saveHeroBanks());
        assert(saveHeroRoster());
        assert(saveHeroRoster());
        deathLootSites[0].active = true;
        deathLootSites[0].counts[ITEM_LOG] = 50;
        saveDeathLootSites();
        saveDeathLootSites();
        assert(!deathLootFault);
        assert(storage.remove("freshstart"));
        puts("PASS: seeded old heroes, banks and both SD death-loot records");
        return 0;
    }

    assert(hasForemanAxe());
    assert(storage.getUInt("keep-setting", 0) == 73);
    for (const auto &hero : heroes) {
        assert(hero.alive && hero.lives == 1);
        assert(hero.progress.woodcutXp == 0);
        for (auto xp : hero.progress.skillXp) assert(xp == 0);
    }
    for (const auto &bank : heroBanks) {
        assert(bank.saleCredit == 0);
        for (auto count : bank.counts) assert(count == 0);
    }
    for (const auto &site : deathLootSites) assert(!site.active);
    assert(!SD.exists("/hollowroad/deathloot_0.bin"));
    assert(!SD.exists("/hollowroad/deathloot_1.bin"));

    if (strcmp(argv[2], "reset") == 0) {
        for (const auto &hero : heroes) assert(hero.progress.gold != 98765);
        progress.gold = 12345;
        assert(saveHeroRoster());
        puts("PASS: fresh Richter roster; old heroes/banks/loot cleared; account/settings preserved");
    } else {
        assert(strcmp(argv[2], "resume") == 0);
        assert(progress.gold == 12345);
        puts("PASS: reboot retains Richter's new progress instead of resetting again");
    }
}
