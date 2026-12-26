#ifdef CARDPUTER_HOLLOWROAD
#include "cardputer_test_sd.h"
#endif
#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>

static void emptyInventory() {
    progress.apples = progress.healthPotions = progress.strengthPotions = 0;
    progress.logs = progress.arrows = progress.runes = 0;
    progress.mushrooms = progress.herbs = progress.flint = progress.runestones = 0;
    progress.chickenFeathers = 0;
    memset(progress.frontierMaterials, 0, sizeof(progress.frontierMaterials));
    memset(packedEquipment, 0, sizeof(packedEquipment));
    memset(bankStore.counts, 0, sizeof(bankStore.counts));
    bankSaleCredit = progress.saleCredit = 0;
}

static void leatherArmor() {
    progress.clothChestTier = 4;
    progress.clothPantsTier = 3;
    progress.chickenHat = progress.chickenPants = 2;
}

static void assertQuarryEquipped() {
    assert(progress.clothChestTier == 5);
    assert(progress.chickenHat == 3 && progress.chickenPants == 3);
}

int main(int argc, char **argv) {
    assert(argc == 2);
    sim::runtime.output = argv[1];
    sim::runtime.nvs = sim::runtime.output / "save.nvs";
    std::filesystem::create_directories(sim::runtime.output);
#ifdef CARDPUTER_HOLLOWROAD
    SD.root = (sim::runtime.output / "sd").string();
#endif
    setup();
    preferredSkill=PREFER_DEFENCE;
    static_assert(ITEM_QUARRY_HELM == 66 && ITEM_QUARRY_GREAVES == 68 && ITEM_TYPE_COUNT == 142);
    static_assert(MAX_GROUND_ITEMS >= sizeof(quarryDrops) / sizeof(quarryDrops[0]));
    emptyInventory();
    leatherArmor();
    const uint8_t leatherRating = clothArmorRating();
    progress.chunkX = -3; progress.chunkY = 2;
    insideShop = insideTownBank = insideCave = false;
    selectWorldMap(-3, 2); navInit(nav); resetChunkRuntime(1000);
    Rat &slatehook = rats[7];
    assert(slatehook.isQuarryBoss && slatehook.isBoss);
    // A full pool at this exact tick must keep all eight new rewards. Existing
    // non-expiring death loot must survive every replacement.
    for (auto &item : groundItems)
        item = {true, ITEM_APPLE, 0, 0, 2000 + ITEM_LIFETIME_MS, 1, 0, false};
    groundItems[0].persistent = true;
    groundItems[0].expiresAt = 0xffffffffu;
    slatehook.hp = 0;
    resolveEnemyDamage(2000, 7, 1, false);
    uint16_t found[ITEM_TYPE_COUNT]{};
    for (const auto &item : groundItems) {
        assert(item.active);
        found[item.type]++;
        if (item.type == ITEM_GOLD) assert(item.amount >= 95 && item.amount <= 135);
        else assert(item.amount == 1);
    }
    for (uint8_t type : {ITEM_GOLD, ITEM_GREATER_HEALTH_POTION, ITEM_FOCUS_TONIC,
                        ITEM_STEEL_SHIELD, ITEM_STEEL_SWORD,
                        ITEM_QUARRY_HELM, ITEM_QUARRY_MAIL, ITEM_QUARRY_GREAVES}) assert(found[type] == 1);
    assert(found[ITEM_APPLE] == MAX_GROUND_ITEMS - 8);
    assert(groundItems[0].active && groundItems[0].persistent && groundItems[0].type == ITEM_APPLE);
    assert(found[ITEM_HEALTH_POTION] == 0 && found[ITEM_STRENGTH_POTION] == 0);
    for (auto &item : groundItems) {
        if (!item.active || item.type == ITEM_APPLE) continue;
        assert(pickupItem(item.type, item.amount) == item.amount);
        item.active = false;
    }
    assertQuarryEquipped();
    assert(clothArmorRating() == leatherRating + 8);
    emptyInventory();
    for (uint8_t type = ITEM_QUARRY_HELM; type <= ITEM_QUARRY_GREAVES; ++type) {
        assert(pickupItem(type) == 1 && inventoryCount(type) == 1);
        assert(shopItemAlreadyOwned(type));
    }
    assert(inventorySlotsUsed() == 3 && bankableSurplusCount() == 3);
    uint8_t slots[INVENTORY_SLOT_COUNT]; buildInventorySlots(slots);
    assert(slots[0] == ITEM_QUARRY_HELM && slots[1] == ITEM_QUARRY_MAIL && slots[2] == ITEM_QUARRY_GREAVES);
    assert(carriedTradeValue() == 70);
    autoDepositInventory();
    assert(inventorySlotsUsed() == 0 && bankTradeValue() == 70);
    for (uint8_t type = ITEM_QUARRY_HELM; type <= ITEM_QUARRY_GREAVES; ++type) assert(bankStore.counts[type] == 1);
    // A bank with all tiers equips the strongest pieces and preserves older ones.
    leatherArmor();
    bankStore.counts[ITEM_CLOTH_CHEST_3] = bankStore.counts[ITEM_LEATHER_JACKET] = 1;
    bankStore.counts[ITEM_CLOTH_PANTS_3] = bankStore.counts[ITEM_LEATHER_PANTS] = 1;
    bankStore.counts[ITEM_LEATHER_CAP] = 1;
    assert(needsBankSupplies());
    autoDepositInventory();
    assertQuarryEquipped();
    for (uint8_t type : {ITEM_CLOTH_CHEST_3, ITEM_LEATHER_JACKET, ITEM_CLOTH_PANTS_3,
                        ITEM_LEATHER_PANTS, ITEM_LEATHER_CAP}) {
        bool returned=type==ITEM_LEATHER_JACKET || type==ITEM_LEATHER_PANTS || type==ITEM_LEATHER_CAP;
        assert(bankStore.counts[type] == (returned?2:1));
    }
    assert(!needsBankSupplies());
    assert(shopItemAlreadyOwned(ITEM_CLOTH_PANTS_3));
    assert(pickupItem(ITEM_LEATHER_JACKET) == 1);
    assert(pickupItem(ITEM_LEATHER_CAP) == 1);
    assert(pickupItem(ITEM_LEATHER_PANTS) == 1);
    assertQuarryEquipped();
    // Manual withdrawal produces a bag item; Enter equips it once, keeps duplicates.
    emptyInventory(); leatherArmor();
    for (uint8_t type = ITEM_QUARRY_HELM; type <= ITEM_QUARRY_GREAVES; ++type) {
        bankStore.counts[type] = 2;
        assert(withdrawFromBank(type, 2) == 2);
        buildInventorySlots(slots);
        for (inventorySelection = 0; slots[inventorySelection] != type; ++inventorySelection) {}
        useSelectedInventoryItem(3000);
        assert(inventoryCount(type) == 1);
    }
    assertQuarryEquipped();
    assert(inventorySlotsUsed() == 6);
    for (uint8_t type : {ITEM_LEATHER_CAP, ITEM_LEATHER_JACKET, ITEM_LEATHER_PANTS})
        assert(inventoryCount(type) == 1);
    // Manual switching returns the Quarry piece and re-equipping returns leather.
    assert(equipInventoryItem(ITEM_LEATHER_CAP));
    assert(progress.chickenHat == 2 && inventoryCount(ITEM_QUARRY_HELM) == 2);
    assert(equipInventoryItem(ITEM_QUARRY_HELM));
    assertQuarryEquipped();
    progress.gold = 0;
    for (uint8_t sale = 0; sale < 3; ++sale) assert(sellInventorySurplus(4000 + sale));
    assert(!sellInventorySurplus(4010));
    assert(inventorySlotsUsed() == 3 && progress.gold == 70); // retain unique leather alternatives
    // Current save preserves equipped values.
    progress.swordTier = 4; progress.gold = 321; px = 264; py = 296;
    saveProgress(5000);
    progress.clothChestTier = progress.chickenHat = progress.chickenPants = 0;
    assert(loadProgress()); assertQuarryEquipped(); assert(progress.swordTier == 4 && progress.gold == 321);
    for (uint8_t type = ITEM_QUARRY_HELM; type <= ITEM_QUARRY_GREAVES; ++type) equipQuarryArmor(type);
    packedEquipment[ITEM_QUARRY_GREAVES] = 1;
    assert(saveHeroRoster()); progress = {}; memset(packedEquipment, 0, sizeof(packedEquipment));
    assert(loadHeroRoster()); assertQuarryEquipped(); assert(packedEquipment[ITEM_QUARRY_GREAVES] == 1);
#ifdef CARDPUTER_HOLLOWROAD
    bankStore.counts[ITEM_QUARRY_MAIL] = 8;
    saveBank();
    for (auto &item : groundItems) item = {};
    for (auto &site : deathLootSites) site = {};
#endif
    handlePlayerDeath(20000);
    assert(progress.clothChestTier == 0 && progress.chickenHat == 0 && progress.chickenPants == 0);
    for (uint8_t type = ITEM_QUARRY_HELM; type <= ITEM_QUARRY_GREAVES; ++type) assert(packedEquipment[type] == 0);
#ifdef CARDPUTER_HOLLOWROAD
    assert(bankStore.counts[ITEM_QUARRY_MAIL] == 0 && heroBanks[runtimeHero].counts[ITEM_QUARRY_MAIL] == 0);
    bool deathLootFound = false;
    for (const auto &site : deathLootSites) {
        if (!site.active) continue;
        assert(site.counts[ITEM_QUARRY_HELM] == 1 && site.counts[ITEM_QUARRY_MAIL] == 1);
        assert(site.counts[ITEM_QUARRY_GREAVES] == 2);
        deathLootFound = true;
    }
    assert(deathLootFound);
#endif
    puts("PASS: Quarry rewards, armor, inventory, bank, sales, current saves and death.");
}
