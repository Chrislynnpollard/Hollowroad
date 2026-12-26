#include <cassert>
#include <filesystem>
#include <string>

#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"

static void assertTextVisible(const char* expected) {
    for (const auto& command : sim::runtime.lastText) {
        if (command.text.find(expected) == std::string::npos) continue;
        assert(command.x >= 0 && command.y >= 0);
        assert(command.x + static_cast<int>(command.text.size()) * 6 <= SCREEN_W);
        assert(command.y + 8 <= SCREEN_H);
        return;
    }
    fprintf(stderr, "Missing visible text: %s\n", expected);
    assert(false);
}

static void saveFrame(const char* name) {
    if (sim::runtime.output.empty()) return;
    std::filesystem::copy_file(sim::runtime.output / "screen.rgb565",
                               sim::runtime.output / (std::string(name) + ".rgb565"),
                               std::filesystem::copy_options::overwrite_existing);
}

int main(int argc, char** argv) {
    assert(gameColor332(0x0000) == 0x00);
    assert(gameColor332(0xffff) == 0xff);
    assert(gameColor332(0x00f8) == 0xe0);
    assert(gameColor332(0xe007) == 0x1c);
    assert(gameColor332(0x1f00) == 0x03);
    static_assert(SCREEN_W == 240 && SCREEN_H == 135, "Cardputer viewport must be landscape");
    static_assert(NAV_CELL == 8, "Cardputer navigation retains the validated game grid");
    static_assert(NAV_QUEUE_CAPACITY == 1024 && sizeof(NavGrid) < 30000,
                  "Cardputer navigation queue must reserve measured headroom");
    char temporary[] = "/tmp/hollowroad-chunk-test-XXXXXX";
    char* directory = mkdtemp(temporary);
    assert(directory);
    SD.root = directory;
    sim::runtime.nvs = std::filesystem::path(directory) / "save.nvs";
    setup();
    assert(activeHero == 0 && runtimeHero == 0);
    static_assert(HERO_COUNT == 4, "Cardputer roster must contain four heroes");
    static_assert(sizeof(HeroDiskState) <= 4000, "Legacy four-hero roster remains migratable");
    static_assert(sizeof(HeroRecord) < 1900, "Atomic hero blobs must fit Preferences");
    static_assert(sizeof(DeathLootDiskState) > 1900, "Death loot should demonstrate SD is required");
    for (uint8_t hero = 0; hero < HERO_COUNT; ++hero) assert(heroes[hero].alive);
    assert(std::strcmp(heroes[0].name, "Hercules") == 0);
    assert(std::strcmp(heroes[1].name, "Zeus") == 0);
    assert(std::strcmp(heroes[2].name, "Achilles") == 0);
    assert(std::strcmp(heroes[3].name, "Odysseus") == 0);
    progress.skillXp[SKILL_ATTACK] = 12345;
    assert(saveHeroRoster());
    assert(!storage.isKey("heroes") && storage.isKey("roster")
           && storage.getUInt("generation", 0) == CHARACTER_GENERATION);
    HeroRosterHeader committedHeader;
    assert(storage.getBytes("roster", &committedHeader, sizeof(committedHeader)) == sizeof(committedHeader));
    assert(validCurrentRoster(committedHeader));
    assert(storage.remove("generation"));
    assert(validHeroRosterExists());
    initializeLevelOne(progress, WORLD_SPAWN_X, WORLD_SPAWN_Y);
    assert(initializeHeroRoster(false, 0));
    assert(progress.skillXp[SKILL_ATTACK] == 12345);
    assert(storage.getUInt("generation", 0) == CHARACTER_GENERATION);
    assert(!storage.isKey("heroes"));
    assert(storage.isKey("roster"));
    assert(storage.remove("roster"));
    for (uint8_t hero = 0; hero < HERO_COUNT; ++hero) {
        assert(storage.remove(heroStorageKey(hero)) || !storage.isKey(heroStorageKey(hero)));
        assert(storage.remove(heroSlotKey(hero, 0)) || !storage.isKey(heroSlotKey(hero, 0)));
        assert(storage.remove(heroSlotKey(hero, 1)) || !storage.isKey(heroSlotKey(hero, 1)));
    }
    progress.skillXp[SKILL_ATTACK] = 23456;
    progress.gold = 321;
    px = 401;
    py = 222;
    assert(initializeHeroRoster(false, 100));
    assert(progress.skillXp[SKILL_ATTACK] == 23456 && progress.gold == 321);
    assert(px == 401 && py == 222 && activeHero == 0);
    assert(heroes[0].progress.skillXp[SKILL_ATTACK] == 23456);
    for (uint8_t hero = 1; hero < HERO_COUNT; ++hero)
        assert(heroes[hero].progress.skillXp[SKILL_ATTACK] == 0);
    if (argc > 1) {
        sim::runtime.output = argv[1];
        std::filesystem::create_directories(sim::runtime.output);
    }

    progress.chunkX = 1;
    progress.chunkY = 0;
    selectWorldMap(1, 0);
    navInit(nav);
    resetChunkRuntime(0);
    assert(cacheCurrentChunkRuntime());
    int savedSlot = chunkCacheIndex.find({1, 0});
    assert(savedSlot >= 0);
    uint8_t savedVersion = chunkCacheIndex.version(savedSlot);
    SD.failWrite = true;
    assert(!cacheCurrentChunkRuntime());
    assert(chunkCacheIndex.find({1, 0}) == savedSlot);
    assert(chunkCacheIndex.version(savedSlot) == savedVersion);
    SD.failWrite = false;
    chunkCacheFault = false;

    progress.chunkX = 0;
    progress.chunkY = 0;
    selectWorldMap(0, 0);
    navInit(nav);
    resetChunkRuntime(0);
    px = 764;
    py = 168;
    activeBankChest = 1;
    SD.failRead = true;
    assert(!transitionWorldChunk(2, 0, 100));
    assert(progress.chunkX == 0 && progress.chunkY == 0);
    assert(px == 764 && py == 168 && activeBankChest == 1);
    assert(chunkCacheFault);

    chunkCacheFault = false;
    progress.chunkX = 1;
    progress.chunkY = 0;
    selectWorldMap(1, 0);
    navInit(nav);
    insideShop = true;
    selection = 8;
    activateMenuItem();
    assert(progress.chunkX == 1 && progress.chunkY == 0 && insideShop);
    assert(chunkCacheFault);

    hollowRoadSetActive(true);
    menu = inventoryOpen = bankOpen = confirmRetire = false;
    insideShop = true;
    assert(hollowRoadServiceFlushRequested());
    assert(!hollowRoadServiceFlushRequested());
    insideShop = false;
    assert(!hollowRoadServiceFlushRequested());
    bankOpen = true;
    assert(hollowRoadServiceFlushRequested());
    bankOpen = false;
    hollowRoadSetKeys(false, false, false, false, false, false, true);
    assert(menu && selection == 0);
    hollowRoadSetKeys(false, false, false, false, false, false, false);
    hollowRoadSetKeys(false, true, false, false, false, false, false);
    assert(selection == 1);
    hollowRoadSetKeys(false, true, false, false, false, false, false);
    assert(selection == 1);
    hollowRoadSetKeys(false, false, false, true, false, false, false);
    assert(selection == 6);
    hollowRoadSetKeys(false, false, true, false, false, false, false);
    assert(selection == 1);
    hollowRoadSetKeys(false, false, false, false, false, true, false);
    assert(!menu);
    hollowRoadSetKeys(true, false, false, true, false, false, false);
    float dx = 0, dy = 0;
    readManualInput(0.1f, dx, dy);
    assert(dx > 0 && dy < 0);
    hollowRoadSetActive(false);
    readManualInput(0.1f, dx, dy);
    assert(dx == 0 && dy == 0);

    hollowRoadSetActive(true);
    progress.apples = 10;
    inventoryOpen = true;
    inventorySelection = 0;
    hollowRoadSetKeys(false, true, false, false, false, false, false);
    assert(inventorySelection == 7);
    hollowRoadSetKeys(false, false, false, true, false, false, false);
    assert(inventorySelection == 8);
    progress.apples = 1;
    inventorySelection = 0;
    hollowRoadSetKeys(true, false, false, false, false, false, false);
    assert(inventorySelection <= inventorySlotsUsed());
    inventoryOpen = false;
    bankOpen = true;
    bankSelection = 0;
    hollowRoadSetKeys(false, true, false, false, false, false, false);
    assert(bankSelection == 6);
    hollowRoadSetActive(false);

    const uint8_t invalidSave[] = {1, 2, 3};
    uint8_t preserved[sizeof(invalidSave)] = {};
    assert(storage.putBytes("bank", invalidSave, sizeof(invalidSave)) == sizeof(invalidSave));
    assert(loadBank());
    assert(!storage.isKey("bank"));
    assert(storage.putBytes("packed", invalidSave, sizeof(invalidSave)) == sizeof(invalidSave));
    assert(loadBank());
    assert(storage.isKey("packed"));
    assert(storage.remove("packed"));
    assert(storage.putBytes("account", invalidSave, sizeof(invalidSave)) == sizeof(invalidSave));
    assert(!loadAccountProgress());
    assert(storage.getBytes("account", preserved, sizeof(preserved)) == sizeof(preserved));
    assert(std::memcmp(invalidSave, preserved, sizeof(preserved)) == 0);

    progress.chunkX = progress.chunkY = 0;
    selectWorldMap(0, 0);
    navInit(nav);
    resetChunkRuntime(0);
    px = WORLD_SPAWN_X;
    py = WORLD_SPAWN_Y;
    insideShop = insideTownBank = insideCave = false;
    bankOpen = inventoryOpen = confirmRetire = false;
    menu = false;
    hasRendered = false;
    render(9999);
    assertTextVisible("HP");
    for (int half = 0; half < 2; ++half) {
        int nonzero = 0;
        for (int y = HUD_H; y < SCREEN_H; ++y)
            for (int x = half * SCREEN_W / 2; x < (half + 1) * SCREEN_W / 2; ++x)
                nonzero += pixels[y * pixelStride + x] != 0;
        assert(nonzero > 100);
    }
    saveFrame("world");
    menu = true;
    selection = menuItemCount - 1;
    hasRendered = false;
    render(10000);
    assertTextVisible("FIELD CONTROLS");
    assertTextVisible("Retire hero");
    assertTextVisible("Arrows select Enter/E use Del back");
    saveFrame("menu");

    menu = false;
    confirmRetire = true;
    hasRendered = false;
    render(10001);
    assertTextVisible("RETIRE HERO?");
    assertTextVisible("Arrows choose Enter OK Del back");
    saveFrame("confirm");

    confirmRetire = false;
    inventoryOpen = true;
    inventorySelection = 0;
    progress.apples = 1;
    hasRendered = false;
    render(10002);
    assertTextVisible("INVENTORY");
    assertTextVisible("Arrows select  Enter/E use  Del back");
    saveFrame("inventory");

    inventoryOpen = false;
    bankOpen = true;
    bankSelection = BANK_ITEM_TYPE_COUNT - 1;
    hasRendered = false;
    render(10003);
    assertTextVisible("BANK");
    assertTextVisible("Carried");
    assertTextVisible("Arrows select Enter/E actions Del back");
    saveFrame("bank");

    bankOpen = false;
    insideShop = true;
    px = 64;
    py = 88;
    hasRendered = false;
    render(10004);
    assertTextVisible("GOBLIN HUT");
    assertTextVisible("Enter/E: trade");
    saveFrame("shop");

    SD.failRead = false;
    chunkCacheFault = false;
    insideShop = false;
    menu = false;
    bankOpen = false;
    progress.chunkX = progress.chunkY = 0;
    px = WORLD_SPAWN_X;
    py = WORLD_SPAWN_Y;
    progress.gold = 123;
    packedEquipment[ITEM_STEEL_SWORD] = 1;
    bankStore.counts[ITEM_LOG] = 42;
    sharedDiscoveryFlags = DEADFALL_CLAIMED;
    captureHero(heroes[activeHero]);
    heroes[1].progress.chunkX = 1;
    heroes[1].progress.chunkY = 0;
    heroes[1].x = 128;
    heroes[1].y = 160;
    assert(switchControlledHero(20000));
    assert(activeHero == 1 && runtimeHero == 1);
    assert(progress.chunkX == 1 && progress.chunkY == 0);
    assert(bankStore.counts[ITEM_LOG] == 0);
    bankStore.counts[ITEM_LOG] = 11;
    progress.gold = 7;
    packedEquipment[ITEM_STEEL_SWORD] = 0;
    captureHero(heroes[activeHero]);
    assert(switchControlledHero(20000));
    assert(activeHero == 2);
    assert(bankStore.counts[ITEM_LOG] == 0);
    progress.gold = 8;
    captureHero(heroes[activeHero]);
    assert(switchControlledHero(20000));
    assert(activeHero == 3);
    assert(bankStore.counts[ITEM_LOG] == 0);
    progress.gold = 9;
    captureHero(heroes[activeHero]);
    assert(switchControlledHero(20000));
    assert(activeHero == 0 && progress.gold == 123);
    assert(packedEquipment[ITEM_STEEL_SWORD] == 1);
    assert(progress.chunkX == 0 && progress.chunkY == 0);
    assert(bankStore.counts[ITEM_LOG] == 42);
    assert((progress.discoveryFlags & DEADFALL_CLAIMED) != 0);
    assert(switchControlledHero(20000));
    assert(activeHero == 1 && bankStore.counts[ITEM_LOG] == 11);
    assert(switchControlledHero(20000));
    assert(switchControlledHero(20000));
    assert(switchControlledHero(20000));
    assert(activeHero == 0 && bankStore.counts[ITEM_LOG] == 42);
    packedEquipment[ITEM_RUNED_SWORD] = 1;
    uint8_t slots[INVENTORY_SLOT_COUNT];
    buildInventorySlots(slots);
    assert(std::find(slots, slots + INVENTORY_SLOT_COUNT, ITEM_RUNED_SWORD)
           != slots + INVENTORY_SLOT_COUNT);
    assert(equipInventoryItem(ITEM_RUNED_SWORD));
    assert(equippedItem(progress,GEAR_SWORD) == ITEM_RUNED_SWORD && packedEquipment[ITEM_RUNED_SWORD] == 0);

    assert(activateHeroRuntime(1, 20500));
    bankOpen = automaticBanking = inventoryOpen = true;
    assert(activateHeroRuntime(0, 20500));
    assert(!bankOpen && !automaticBanking && !inventoryOpen);

    uint32_t clockBeforeBackground = progress.worldTimeMs;
    int backgroundX = heroes[1].x;
    int backgroundY = heroes[1].y;
    Progress offMapBefore = heroes[1].progress;
    uint32_t logLinesBefore = gameLogVersion;
    sim::runtime.now += 15000;
    updateRosterVisitor(millis());
    assert(activeHero == 0 && runtimeHero == 0);
    assert(progress.worldTimeMs == clockBeforeBackground);
    assert(heroes[1].x == backgroundX && heroes[1].y == backgroundY);
    assert(memcmp(&heroes[1].progress, &offMapBefore, sizeof(Progress)) == 0);
    assert(gameLogVersion == logLinesBefore);

    char shortActiveName[sizeof(heroes[activeHero].name)];
    char shortNextName[sizeof(heroes[(activeHero + 1) % HERO_COUNT].name)];
    memcpy(shortActiveName, heroes[activeHero].name, sizeof(shortActiveName));
    memcpy(shortNextName, heroes[(activeHero + 1) % HERO_COUNT].name, sizeof(shortNextName));
    snprintf(heroes[activeHero].name, sizeof(heroes[activeHero].name), "Maximilianus-XV");
    snprintf(heroes[(activeHero + 1) % HERO_COUNT].name,
             sizeof(heroes[(activeHero + 1) % HERO_COUNT].name), "Alexandros-XIV");
    hollowRoadToggleLog();
    render(21000);
    assertTextVisible("HEROES");
    assertTextVisible("Maximilianus-XV");
    assertTextVisible("Alexandros-XIV");
    assertTextVisible("L or DEL close");
    saveFrame("log_view");
    hollowRoadToggleLog();
    assert(!logViewOpen && !hasRendered);

    render(21001);
    assertTextVisible("Maximilianus-XV");
    menu = true;
    selection = 4;
    hasRendered = false;
    render(21002);
    assertTextVisible("Hero: Maximilian");
    assertTextVisible("Light: Medium");
    assertTextVisible("Speed:");
    menu = false;
    memcpy(heroes[activeHero].name, shortActiveName, sizeof(shortActiveName));
    memcpy(heroes[(activeHero + 1) % HERO_COUNT].name, shortNextName, sizeof(shortNextName));

    hollowRoadSetActive(true);
    progress.clothChestTier = 1;
    memset(packedEquipment + ITEM_CLOTH_CHEST_1, 0, 3 * sizeof(packedEquipment[0]));
    packedEquipment[ITEM_CLOTH_CHEST_2] = 1;
    assert(equipInventoryItem(ITEM_CLOTH_CHEST_2));
    assert(progress.clothChestTier == 2 && packedEquipment[ITEM_CLOTH_CHEST_2] == 0);
    assert(packedEquipment[ITEM_CLOTH_CHEST_1] == 1);
    assert(!equipInventoryItem(ITEM_CLOTH_CHEST_2));
    progress.swordTier = 2;
    packedEquipment[ITEM_SHORT_SWORD] = 1;
    packedEquipment[ITEM_CHIPPED_SWORD] = 0;
    assert(equipInventoryItem(ITEM_SHORT_SWORD));
    assert(progress.swordTier == 3 && packedEquipment[ITEM_CHIPPED_SWORD] == 1);
    assert(preferredSkill == PREFER_ATTACK && progress.style == STYLE_MELEE);

    hollowRoadKey('k');
    assert(skillsOpen);
    hasRendered = false;
    render(21000);
    assertTextVisible("Hitpoints");
    assertTextVisible("Enter/E train");
    saveFrame("skills");
    hollowRoadSetKeys(false, true, false, false, false, false, false);
    hollowRoadSetKeys(false, false, false, false, false, false, false);
    hollowRoadSetKeys(false, false, false, false, true, false, false);
    hollowRoadSetKeys(false, false, false, false, false, false, false);
    assert(skillsSelection == 1 && preferredSkill == PREFER_STRENGTH);
    hollowRoadSetKeys(false, false, false, false, false, true, false);
    hollowRoadSetKeys(false, false, false, false, false, false, false);
    assert(!skillsOpen);

    hollowRoadKey('m');
    assert(manualControl && heroManual());
    float manualX = px, manualY = py;
    for (int step = 0; step < 20; ++step) updateHero(0.05f, 0, 0);
    assert(px == manualX && py == manualY);
    hollowRoadKey('m');
    assert(!manualControl);

    int acceleratedX[HERO_COUNT], acceleratedY[HERO_COUNT];
    Progress acceleratedProgress[HERO_COUNT];
    for (uint8_t hero = 0; hero < HERO_COUNT; ++hero) {
        acceleratedX[hero] = heroes[hero].x;
        acceleratedY[hero] = heroes[hero].y;
        acceleratedProgress[hero] = heroes[hero].progress;
    }
    uint32_t acceleratedClock = progress.worldTimeMs;
    gameClock = 22000;
    for (uint16_t tick = 0; tick < 1800; ++tick) {
        constexpr uint32_t ELAPSED_MS = 250;
        bool wasOffMap[HERO_COUNT]{};
        float beforeX[HERO_COUNT], beforeY[HERO_COUNT];
        for (uint8_t hero = 1; hero < HERO_COUNT; ++hero) {
            wasOffMap[hero] = heroes[hero].progress.chunkX != progress.chunkX
                || heroes[hero].progress.chunkY != progress.chunkY;
            beforeX[hero] = heroes[hero].x;
            beforeY[hero] = heroes[hero].y;
        }
        gameClock += ELAPSED_MS;
        sim::runtime.now += ELAPSED_MS;
        for (uint8_t step = 0; step < 4; ++step)
            acceleratedClock = (acceleratedClock + ELAPSED_MS) % DAY_CYCLE_MS;
        progress.worldTimeMs = acceleratedClock;
        updateRosterVisitor(millis());
        assert(activeHero == 0 && runtimeHero == 0);
        assert(progress.worldTimeMs == acceleratedClock);
        for (uint8_t hero = 1; hero < HERO_COUNT; ++hero)
            if (wasOffMap[hero]) {
                if (heroes[hero].x != beforeX[hero] || heroes[hero].y != beforeY[hero])
                    fprintf(stderr, "off-map hero %u changed at tick %u: %.2f,%.2f -> %.2f,%.2f now chunk %d,%d active %d,%d\n",
                            hero, tick, (double)beforeX[hero], (double)beforeY[hero], (double)heroes[hero].x,
                            (double)heroes[hero].y, heroes[hero].progress.chunkX,
                            heroes[hero].progress.chunkY, progress.chunkX, progress.chunkY);
                assert(heroes[hero].x == beforeX[hero] && heroes[hero].y == beforeY[hero]);
            }
    }
    for (uint8_t hero = 0; hero < HERO_COUNT; ++hero) assert(heroes[hero].alive);
    assert(progress.worldTimeMs == acceleratedClock);

    std::string firstName = heroes[activeHero].name;
    uint32_t firstLives = heroes[activeHero].lives;
    progress.apples = 3;
    progress.logs = 2;
    progress.arrows = 7;
    progress.clothChestTier = 2;
    progress.chickenPants = 1;
    packedEquipment[ITEM_RUNED_SWORD] = 1;
    bankStore.counts[ITEM_LOG] = 42;
    bankStore.counts[ITEM_HEALTH_POTION] = 5;
    progress.hp = 0;
    handlePlayerDeath(22000);
    assert(progress.hp > 0 && heroes[activeHero].lives == firstLives + 1);
    assert(std::strcmp(heroes[activeHero].name, firstName.c_str()) != 0);
    assert(bankStore.counts[ITEM_LOG] == 0 && bankStore.counts[ITEM_HEALTH_POTION] == 0);
    assert(heroBanks[activeHero].counts[ITEM_LOG] == 0);
    DeathLootSite *deathSite = nullptr;
    for (auto &site : deathLootSites) if (site.active) deathSite = &site;
    assert(deathSite);
    assert(deathSite->counts[ITEM_APPLE] == 3);
    assert(deathSite->counts[ITEM_LOG] == 2);
    assert(deathSite->counts[ITEM_RUNED_SWORD] == 1);
    assert(deathSite->counts[ITEM_ARROW] == 7 && deathSite->counts[ITEM_ARROW_BUNDLE] == 0);
    assert(deathSite->counts[ITEM_CLOTH_CHEST_2] == 1);
    assert(deathSite->counts[ITEM_CHICKEN_PANTS] == 1);
    assert((progress.discoveryFlags & DEADFALL_CLAIMED) != 0);
    assert(saveHeroBanks());
    heroBanks[1].counts[ITEM_LOG] = 777;
    assert(loadHeroBanks());
    assert(heroBanks[1].counts[ITEM_LOG] == 11);
    saveDeathLootSites();
    DeathLootSite persistedSites[DEATH_LOOT_SITE_COUNT];
    memcpy(persistedSites, deathLootSites, sizeof(persistedSites));
    for (auto &site : deathLootSites) site = {};
    loadDeathLootSites();
    assert(memcmp(persistedSites, deathLootSites, sizeof(persistedSites)) == 0);
    SD.failWrite = true;
    if (deathLootSites[0].active) deathLootSites[0].counts[ITEM_LOG]++;
    saveDeathLootSites();
    SD.failWrite = false;
    for (auto &site : deathLootSites) site = {};
    loadDeathLootSites();
    assert(memcmp(persistedSites, deathLootSites, sizeof(persistedSites)) == 0);
    materializeDeathLootSites();
    GroundItem *applePile = nullptr;
    for (auto &item : groundItems)
        if (item.active && item.type == ITEM_APPLE && item.deathSite >= 0) applePile = &item;
    assert(applePile);
    px = applePile->x;
    py = applePile->y;
    collectItems(23000);
    assert(progress.apples >= 3);
    assert(deathLootSites[applePile->deathSite].counts[ITEM_APPLE] == 0);

    HeroRuntime savedActive = heroes[activeHero];
    HeroRecord activeRecord;
    HeroRosterHeader savedHeader;
    assert(storage.getBytes("roster", &savedHeader, sizeof(savedHeader)) == sizeof(savedHeader));
    assert(storage.getBytes(heroSlotKey(activeHero, savedHeader.generation & 1),
                            &activeRecord, sizeof(activeRecord)) == sizeof(activeRecord));
    assert(validHeroRecord(activeRecord, activeHero, savedHeader.generation));
    assert(memcmp(&savedActive, &activeRecord.hero, sizeof(savedActive)) == 0);
    HeroRecord futureRecord = activeRecord;
    futureRecord.generation++;
    futureRecord.hero.progress.gold += 500;
    futureRecord.checksum = checksumHero(futureRecord.hero);
    assert(storage.putBytes(heroSlotKey(activeHero, futureRecord.generation & 1),
                            &futureRecord, sizeof(futureRecord)) == sizeof(futureRecord));
    heroes[(activeHero + 1) % HERO_COUNT].progress.gold = 999;
    assert(loadHeroRoster());
    assert(heroes[(activeHero + 1) % HERO_COUNT].progress.gold != 999);
    assert(activeHero == 0);

    std::filesystem::remove_all(directory);
}