#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"

#include <assert.h>
#include <stdio.h>

static void tapA() {
    M5.BtnA.setPressed(true);
    M5.BtnA.setPressed(false);
    handleButtons(millis());
}

static void tapB() {
    M5.BtnB.setPressed(true);
    handleButtons(millis());
    M5.BtnB.setPressed(false);
}

int main(int argc, char **argv) {
    assert(argc == 3);
    sim::runtime.output = argv[1];
    sim::runtime.nvs = argv[2];
    SD.root = sim::runtime.output / "sd";
    std::filesystem::create_directories(sim::runtime.output);
    setup();

    static_assert(TILT_AXES_SWAPPED);
    static_assert(!TILT_REVERSE_X && !TILT_REVERSE_Y);

    tapA();
    assert(menu && selection == 0);
    tapA();
    assert(selection == 1);
    preferredSkill = PREFER_ATTACK;
    tapB();
    assert(menu && preferredSkill != PREFER_ATTACK);

    menu = true;
    selection = 5;
    activateMenuItem();
    assert(testSpeed == 10 && menu);
    menu = true;
    activateMenuItem();
    assert(testSpeed == 20 && menu);
    activateMenuItem();
    assert(testSpeed == 1 && menu);

    selection = 6;
    brightness = 140;
    for (uint8_t expected : {70, 220, 140}) {
        activateMenuItem(); assert(menu && brightness == expected);
    }
    selection = 4;
    uint8_t initialHero = activeHero;
    activateMenuItem();
    assert(menu && activeHero == (initialHero + 1) % HERO_COUNT);
    switchControlledHeroTo(initialHero, gameMillis());
    menu = false;
    for(uint8_t speed:{1,10,20}) {
        testSpeed=speed;
        uint32_t clockBefore=gameClock,worldBefore=progress.worldTimeMs;
        lastTick=sim::runtime.now;sim::runtime.now+=33;
        loop();
        assert(gameClock-clockBefore==33u*speed);
        assert(progress.worldTimeMs==(worldBefore+33u*speed)%DAY_CYCLE_MS);
    }
    testSpeed = 1;

    menu = true;
    selection = menuItemCount - 1;
    activateMenuItem();
    assert(confirmRetire && !menu);
    tapA();
    assert(!confirmRetire && menu && selection == menuItemCount - 1);

    progress.apples = 1;
    progress.healthPotions = 1;
    progress.strengthPotions = 1;
    progress.hp = 2;
    inventoryOpen = true;
    inventorySelection = 0;
    useSelectedInventoryItem(millis());
    assert(progress.apples == 0 && progress.hp == 6);
    useSelectedInventoryItem(millis());
    assert(progress.healthPotions == 0 && progress.hp == maxPlayerHp());
    useSelectedInventoryItem(millis());
    assert(progress.strengthPotions == 0 && strengthActive(millis()));

    progress.healthPotions = 1;
    inventorySelection = 0;
    useSelectedInventoryItem(millis());
    assert(progress.healthPotions == 1);
    inventorySelection = inventorySlotsUsed();
    useSelectedInventoryItem(millis());
    assert(!inventoryOpen);

    progress.skillXp[SKILL_ATTACK] = 100;
    menu = true;
    selection = menuItemCount - 1;
    activateMenuItem();
    assert(confirmRetire);
    tapB();
    assert(!confirmRetire && !menu && progress.skillXp[SKILL_ATTACK] == 0);

    progress.hp = 4;
    progress.apples = 6;
    progress.logs = 0;
    resting = true;
    px = CAMP_SEAT_X;
    py = CAMP_SEAT_Y;
    campfireBurnUntil = 0;
    lastRegenAt = millis();
    nextEatAt = 0;
    updateVitals(millis());
    assert(progress.hp == 8 && progress.apples == 5);
    sim::runtime.now += 1800;
    updateVitals(millis());
    assert(progress.hp == 8 && progress.apples == 5);
    assert(!campfireBurning(millis()));

    progress.hp = 4;
    progress.apples = 6;
    resting = true;
    px = CAMP_SEAT_X;
    py = CAMP_SEAT_Y;
    float goalX, goalY;
    assert(chooseGoal(goalX, goalY));
    assert(strcmp(telemetryReason, "cold_camp_funding") == 0);
    assert(progress.apples == 6);

    const uint8_t applesForLog = (LOG_PRICE + APPLE_SELL_PRICE - 1) / APPLE_SELL_PRICE;
    const uint32_t goldAfterSale = applesForLog * APPLE_SELL_PRICE;
    progress.apples = APPLE_RESERVE + applesForLog;
    progress.hp = maxPlayerHp();
    resting = false;
    assert(desiredPurchasePrice() == LOG_PRICE);
    assert(chooseGoal(goalX, goalY));
    assert(strcmp(telemetryGoal, "shop") == 0);
    assert(strcmp(telemetryReason, "emergency_supplies") == 0);

    manualControl = false;
    enterShop(millis()); px = 64; py = 88;
    uint32_t visitStart = millis();
    bool sawSale = false;
    while (millis() - visitStart < 25000 && !progress.logs) {
        sim::runtime.now += 100;
        gameClock = millis();
        updateShop(millis(), .1f, 0, 0);
        if (progress.apples == APPLE_RESERVE && !progress.logs) {
            assert(progress.gold == goldAfterSale); sawSale = true;
        }
    }
    assert(sawSale && progress.apples == APPLE_RESERVE
           && progress.gold == goldAfterSale - LOG_PRICE && progress.logs == 1);
    insideShop = false;
    assert(chooseGoal(goalX, goalY));
    assert(strcmp(telemetryReason, "light_cold_fire") == 0);
    px = CAMP_SEAT_X;
    py = CAMP_SEAT_Y;
    updateVitals(millis());
    assert(progress.logs == 0 && campfireBurning(millis()) && !seekingCampfireFuel);

    progress.chunkX = 0;
    progress.chunkY = -1;
    selectWorldMap(0, -1);
    insideCave = true;
    menu = true;
    selection = 8;
    activateMenuItem();
    assert(!insideCave && progress.chunkX == 0 && progress.chunkY == 0);
    assert(px == WORLD_SPAWN_X && py == WORLD_SPAWN_Y);

    // Every menu choice survives an AI update, even with ample banked logs.
    insideShop = insideTownBank = insideCave = bankOpen = inventoryOpen = false;
    manualControl = false;
    for (auto &enemy : rats) enemy.alive = enemy.engaged = false;
    progress.axeTier = 1;
    bankStore.counts[ITEM_LOG] = BANK_LOG_TARGET;
    for (bool bowFallback : {false, true}) {
        suggestSkill(PREFER_MAGIC);
        progress.hp = maxPlayerHp();
        progress.runes = 0;
        progress.bowTier = bowFallback ? 1 : 0;
        progress.arrows = bowFallback ? 10 : 0;
        progress.nightFlags = 0;
        rats[0].alive = rats[0].engaged = true;
        respondToEmptyMagic(gameMillis());
        assert(preferredSkill == PREFER_MAGIC);
        assert(progress.style == (bowFallback ? STYLE_RANGED : STYLE_MELEE));
        assert(actualTrainingSkill() == (bowFallback ? SKILL_RANGED : SKILL_ATTACK));
        uint32_t magicXp = progress.skillXp[SKILL_MAGIC];
        Skill fallbackSkill = bowFallback ? SKILL_RANGED : SKILL_ATTACK;
        uint32_t fallbackXp = progress.skillXp[fallbackSkill];
        awardDamageXp(1);
        assert(progress.skillXp[SKILL_MAGIC] == magicXp);
        assert(progress.skillXp[fallbackSkill] == fallbackXp + 4);
        if (bowFallback) progress.runes = 1;
        else rats[0].alive = rats[0].engaged = false;
        respondToEmptyMagic(gameMillis());
        assert(progress.style == STYLE_MAGIC);
        rats[0].alive = rats[0].engaged = false;
        cycleStyle();
        assert(preferredSkill == PREFER_WOODCUTTING);
    }
    preferredSkill = PREFER_ATTACK;
    for (PreferredSkill expected : {PREFER_STRENGTH, PREFER_DEFENCE, PREFER_RANGED,
             PREFER_MAGIC, PREFER_WOODCUTTING, PREFER_FORAGING, PREFER_ATTACK}) {
        menu = true;
        selection = 1;
        activateMenuItem();
        assert(preferredSkill == expected);
        if (expected == PREFER_WOODCUTTING) {
            hasRendered = false;
            render(gameMillis());
            bool displayed = false;
            for (const auto &text : sim::runtime.lastText)
                displayed |= text.text.find("Skill: Woodcutting") != std::string::npos;
            assert(displayed);
        }
        menu = false;
        updateActivityPreference(gameMillis());
        assert(preferredSkill == expected);
    }

    // Player choices last 30 wall minutes at every speed, including timer wrap.
    for (uint8_t speed : {1, 10, 20}) {
        for (uint32_t wallStart : {10000u, UINT32_MAX - 900000u}) {
            testSpeed = speed;
            sim::runtime.now = wallStart;
            suggestSkill(PREFER_WOODCUTTING);
            assert(skillSuggestionRemainingMs() == 1800000);
            sim::runtime.now += 1799999;
            gameClock += 1799999u * speed;
            updateActivityPreference(gameMillis());
            assert(preferredSkill == PREFER_WOODCUTTING);
            assert(skillSuggestionRemainingMs() == 1);
            sim::runtime.now++;
            gameClock += speed;
            updateActivityPreference(gameMillis());
            assert(preferredSkill != PREFER_WOODCUTTING);
            assert(skillSuggestionRemainingMs() == 0);
        }
    }

    sim::runtime.now = 10000;
    gameClock = 10000;
    suggestSkill(PREFER_WOODCUTTING);
    uint8_t chosenHero = activeHero;
    switchControlledHero(gameMillis());
    suggestSkill(PREFER_DEFENCE);
    sim::runtime.now += 60000;
    switchControlledHeroTo(chosenHero, gameMillis());
    assert(preferredSkill == PREFER_WOODCUTTING);
    assert(skillSuggestionRemainingMs() == 1740000);
    menu = false;
    updateActivityPreference(gameMillis());
    assert(preferredSkill == PREFER_WOODCUTTING);
    handlePlayerDeath(gameMillis());
    assert(skillSuggestionRemainingMs() == 0);

    hollowRoadSetActive(true);
    menu = inventoryOpen = skillsOpen = bankOpen = confirmRetire = false;
    insideShop = insideTownBank = insideCave = false;
    interactionPanel = InteractionPanel::NONE;
    suggestSkill(PREFER_WOODCUTTING);
    const auto containsText = [](const char *needle) {
        for (const auto &command : sim::runtime.lastText)
            if (command.text.find(needle) != std::string::npos) return true;
        return false;
    };
    hollowRoadKey('v');
    assert(textOnlyMode);
    for (uint32_t wallStart : {10000u, UINT32_MAX - 100u}) {
        sim::runtime.now = wallStart;
        hasRendered = false;
        progress.gold = 19321;
        render(gameMillis());
        assert(containsText("TEXT ") && containsText("Woodcutting"));
        assert(containsText("G19321"));
        for (const auto &command : sim::runtime.lastText) {
            assert(command.x >= 0 && command.y >= 0);
            assert(command.x + command.text.size() * 6 <= SCREEN_W);
            assert(command.y + 8 <= SCREEN_H);
        }
        progress.gold++;
        sim::runtime.now += 249;
        render(gameMillis());
        assert(containsText("G19321") && !containsText("G19322"));
        sim::runtime.now++;
        render(gameMillis());
        assert(containsText("G19322"));
    }
    Progress beforeViewChange = progress;
    hollowRoadSetKeys(false, false, false, false, false, false, true);
    hollowRoadSetKeys(false, false, false, false, false, false, false);
    assert(menu);
    render(gameMillis());
    assert(containsText("FIELD CONTROLS") && containsText("V: Text"));
    hollowRoadSetKeys(false, false, false, false, false, true, false);
    hollowRoadSetKeys(false, false, false, false, false, false, false);
    render(gameMillis());
    assert(containsText("TEXT "));
    hollowRoadKey('i');
    assert(inventoryOpen);
    render(gameMillis());
    assert(!containsText("TEXT "));
    hollowRoadKey('i');
    render(gameMillis());
    assert(containsText("TEXT "));
    hollowRoadKey('v');
    assert(!textOnlyMode);
    render(gameMillis());
    assert(!containsText("TEXT "));
    assert(memcmp(&beforeViewChange, &progress, sizeof(progress)) == 0);

    puts("PASS: menu, 1x/10x/20x clocks and holds, text dashboard throttle/wrap and controls.");
}
