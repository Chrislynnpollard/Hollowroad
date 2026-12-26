#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>

int main(int argc, char **argv) {
    assert(argc == 2);
    std::filesystem::path dir = argv[1];
    assert(!std::filesystem::exists(dir));
    std::filesystem::create_directories(dir);
    sim::runtime.output = dir;
    sim::runtime.nvs = dir / "preferences.bin";
    SD.root = dir / "sd";
    setup();
    insideShop = insideTownBank = insideCave = false;
    for (auto tier : {TREE_NORMAL, TREE_OAK, TREE_MAPLE, TREE_YEW}) {
        progress = {};
        progress.hp = maxPlayerHp();
        progress.axeTier = 1;
        progress.woodcutXp = xpTable[treeTierInfo[tier].requiredLevel];
        memset(packedEquipment, 0, sizeof(packedEquipment));
        int tree = -1;
        for (int i = 0; i < WORLD_PROP_COUNT; ++i)
            if (treeTier(worldProps[i].asset) == tier && i != wizardTreeIndex()) { tree = i; break; }
        assert(tree >= 0);
        chopTarget = tree;
        treeStates[tree] = {};
        treeStates[tree].hits = treeTierInfo[tier].baseHits - 1;
        px = worldProps[tree].x; py = worldProps[tree].y + 20;
        nextChopAt = 0;
        for (auto &item : groundItems) item = {};
        uint32_t xp = progress.woodcutXp;
        updateWoodcutting(5000);
        uint8_t expected = treeLogItem(tier);
        unsigned logs = 0;
        for (auto &item : groundItems) if (item.active) {
            assert(item.type == expected);
            logs += item.amount;
        }
        assert(logs && progress.woodcutXp == xp + logs * treeTierInfo[tier].xpPerLog);
        assert(pickupItem(expected, 28) == 28 && inventorySlotsUsed() == 28);
        assert(pickupItem(expected) == 0);
    }
    for (const auto &recipe : woodRecipes) {
        progress = {};
        progress.hp = maxPlayerHp();
        memset(packedEquipment, 0, sizeof(packedEquipment));
        bankStore = {};
        const auto *gear = gearDefinition(recipe.output);
        preferredSkill = gear->slot == GEAR_BOW ? PREFER_RANGED
            : gear->slot == GEAR_STAFF ? PREFER_MAGIC : PREFER_ATTACK;
        progress.style = preferredCombatStyle(preferredSkill);
        setInventoryCount(recipe.timber, recipe.logs);
        setInventoryCount(recipe.material, recipe.amount);
        assert(nextWoodRecipe(false) == &recipe);
        craftingUntil = 0;
        useCraftingStation(10000);
        assert(inventoryCount(recipe.timber) == 0 && inventoryCount(recipe.material) == 0);
        assert(equippedItem(progress, gear->slot) == recipe.output);
    }

    auto resetItems = [&]() {
        progress={};progress.hp=maxPlayerHp();
        memset(packedEquipment,0,sizeof(packedEquipment));bankStore={};
        preferredSkill=PREFER_RANGED;progress.style=STYLE_RANGED;
        resting=seekingShop=seekingBank=seekingCraft=seekingCampfireFuel=false;
        craftingUntil=campfireBurnUntil=0;
        insideShop=insideTownBank=insideCave=false;
    };
    // Incomplete recipes consume nothing; successful crafting is not repeated.
    resetItems();packedEquipment[ITEM_MAPLE_LOG]=6;
    useCraftingStation(20000);assert(packedEquipment[ITEM_MAPLE_LOG]==6);
    setInventoryCount(ITEM_LEATHER_SCRAPS,2);
    useCraftingStation(20000);assert(equippedItem(progress,GEAR_BOW)==ITEM_REINFORCED_BOW);
    packedEquipment[ITEM_MAPLE_LOG]=6;setInventoryCount(ITEM_LEATHER_SCRAPS,2);
    useCraftingStation(30000);
    assert(packedEquipment[ITEM_MAPLE_LOG]==6 && inventoryCount(ITEM_LEATHER_SCRAPS)==2);
    assert(!packedEquipment[ITEM_REINFORCED_BOW]);
    // All-or-nothing ingredient withdrawal respects the available bag space.
    resetItems();bankStore.counts[ITEM_MAPLE_LOG]=12;bankStore.counts[ITEM_LEATHER_SCRAPS]=4;
    progress.logs=28;assert(!woodRecipeNeedsBank());withdrawWoodRecipe();
    assert(!inventoryCount(ITEM_MAPLE_LOG) && bankStore.counts[ITEM_MAPLE_LOG]==12);
    progress.logs=0;assert(woodRecipeNeedsBank());autoDepositInventory();
    assert(inventoryCount(ITEM_MAPLE_LOG)==6 && inventoryCount(ITEM_LEATHER_SCRAPS)==2);
    assert(bankStore.counts[ITEM_MAPLE_LOG]==6 && bankStore.counts[ITEM_LEATHER_SCRAPS]==2);
    assert(needsCrafting());
    // Surplus sales preserve the useful recipe and pay the distinct log price.
    resetItems();packedEquipment[ITEM_MAPLE_LOG]=20;setInventoryCount(ITEM_LEATHER_SCRAPS,2);
    assert(carriedTradeValue()==14*16);assert(sellInventorySurplus(40000));
    assert(progress.gold==14*16 && packedEquipment[ITEM_MAPLE_LOG]==6);
    assert(inventoryCount(ITEM_LEATHER_SCRAPS)==2 && nextWoodRecipe(false));
    // Mixed timber fills a real 28-slot batch and banks without losing species.
    resetItems();preferredSkill=PREFER_WOODCUTTING;progress.axeTier=1;progress.style=STYLE_MELEE;
    packedEquipment[ITEM_OAK_LOG]=10;packedEquipment[ITEM_MAPLE_LOG]=9;packedEquipment[ITEM_YEW_LOG]=8;
    nextBankVisitAt=0;bankCouldNotUnload=false;
    assert(inventorySlotsUsed()==27 && !gatheringBatchReady());
    assert(pickupItem(ITEM_YEW_LOG)==1 && gatheringBatchReady());
    assert(wantsBankVisit(50000));autoDepositInventory();
    assert(bankStore.counts[ITEM_OAK_LOG]==10 && bankStore.counts[ITEM_MAPLE_LOG]==9 && bankStore.counts[ITEM_YEW_LOG]==9);
    assert(bankedWoodCount()==28 && inventorySlotsUsed()==0);
    // High-level woodcutters seek normal trees for fuel and never burn timber.
    resetItems();preferredSkill=PREFER_WOODCUTTING;progress.style=STYLE_MELEE;
    progress.axeTier=1;progress.woodcutXp=xpTable[60];
    selectWorldMap(0,0);navInit(nav);for(auto &tree:treeStates)tree={};
    px=WORLD_SPAWN_X;py=WORLD_SPAWN_Y;seekingCampfireFuel=true;
    float gx=0,gy=0;assert(chooseTree(gx,gy));
    assert(treeTier(worldProps[chopTarget].asset)==TREE_NORMAL);
    for(uint8_t item:{ITEM_OAK_LOG,ITEM_MAPLE_LOG,ITEM_YEW_LOG})packedEquipment[item]=1;
    px=CAMP_SEAT_X;py=CAMP_SEAT_Y;resting=true;
    updateVitals(50000);assert(!campfireBurnUntil);
    progress.logs=1;updateVitals(50001);assert(progress.logs==0 && campfireBurnUntil>50001);
    for(uint8_t item:{ITEM_OAK_LOG,ITEM_MAPLE_LOG,ITEM_YEW_LOG})assert(packedEquipment[item]==1);

    // Old save layouts are rejected under the rapid-development policy.
    packedEquipment[ITEM_OAK_LOG] = 2;
    packedEquipment[ITEM_MAPLE_LOG] = 3;
    packedEquipment[ITEM_YEW_LOG] = 4;
    bankStore.counts[ITEM_YEW_LOG] = 50;
    assert(saveHeroRoster() && saveHeroBanks());
    memset(packedEquipment, 0, sizeof(packedEquipment));
    bankStore = {};
    assert(loadHeroRoster() && loadHeroBanks());
    restoreHeroBank(activeHero);
    assert(packedEquipment[ITEM_OAK_LOG] == 2 && packedEquipment[ITEM_MAPLE_LOG] == 3);
    assert(packedEquipment[ITEM_YEW_LOG] == 4 && bankStore.counts[ITEM_YEW_LOG] == 50);
    captureHero(heroes[activeHero]);
    auto *site = createDeathLootSite(heroes[activeHero]);
    assert(site && site->counts[ITEM_YEW_LOG] == 4);
    unsigned index = site - deathLootSites;
    loadDeathLootSites();
    assert(deathLootSites[index].counts[ITEM_YEW_LOG] == 4);
    static_assert(sizeof(HeroRecord) < 1984, "hero record exceeds Preferences capacity");
    puts("PASS: tiered logs, capacity, six wood recipes, persistence");
}
