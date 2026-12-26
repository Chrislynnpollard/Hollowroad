#pragma once

// Existing equipment, made from distinct tree products at the crafting station.
// Costs deliberately exceed resale proceeds; crafting is for useful equipment.
struct WoodRecipe { uint8_t output, timber, logs, material, amount; };
static constexpr WoodRecipe woodRecipes[] = {
    {ITEM_BRAMBLE_SPEAR,ITEM_OAK_LOG,4,ITEM_FLINT,2},
    {ITEM_WOOD_SHIELD,ITEM_OAK_LOG,6,ITEM_LEATHER_SCRAPS,1},
    {ITEM_REINFORCED_BOW,ITEM_MAPLE_LOG,6,ITEM_LEATHER_SCRAPS,2},
    {ITEM_ELDER_STAFF,ITEM_MAPLE_LOG,5,ITEM_RUNE_SPLINTER,2},
    {ITEM_YEW_BOW,ITEM_YEW_LOG,6,ITEM_LEATHER_SCRAPS,3},
    {ITEM_ARCHMAGE_STAFF,ITEM_YEW_LOG,8,ITEM_RUNE_SPLINTER,6},
};
bool woodRecipeWanted(const WoodRecipe &recipe) {
    const auto *gear=gearDefinition(recipe.output);
    if(!gear || inventoryCount(recipe.output) || bankStore.counts[recipe.output]
        || equippedItem(progress,gear->slot)==recipe.output)return false;
    uint8_t weaponSlot=progress.style==STYLE_MELEE?GEAR_SWORD
        :progress.style==STYLE_RANGED?GEAR_BOW:GEAR_STAFF;
    if(gear->slot!=weaponSlot && !(gear->slot==GEAR_SHIELD && progress.style==STYLE_MELEE))return false;
    return shouldEquipItem(recipe.output);
}
const WoodRecipe *nextWoodRecipe(bool includeBank) {
    for(const auto &recipe:woodRecipes) {
        if(!woodRecipeWanted(recipe))continue;
        uint32_t logs=inventoryCount(recipe.timber)+(includeBank?bankStore.counts[recipe.timber]:0);
        uint32_t material=inventoryCount(recipe.material)+(includeBank?bankStore.counts[recipe.material]:0);
        if(logs>=recipe.logs && material>=recipe.amount)return &recipe;
    }
    return nullptr;
}
// Reserve ingredients for a useful unowned item. Banked reserves take priority
// so excess carried timber can still be sold when a gathering bank is full.
uint16_t woodMaterialReserve(uint8_t item) {
    uint16_t keep=0;
    for(const auto &recipe:woodRecipes)if(woodRecipeWanted(recipe)) {
        if(recipe.timber==item)keep=std::max<uint16_t>(keep,recipe.logs);
        if(recipe.material==item)keep=std::max<uint16_t>(keep,recipe.amount);
    }
    return keep;
}
uint16_t carriedWoodReserve(uint8_t item) {
    uint16_t wanted=woodMaterialReserve(item);
    return bankStore.counts[item]>=wanted?0:wanted-bankStore.counts[item];
}
bool woodRecipeNeedsBank() {
    const auto *recipe=nextWoodRecipe(true);
    if(!recipe || nextWoodRecipe(false))return false;
    uint16_t logs=inventoryCount(recipe->timber);
    unsigned needed=logs>=recipe->logs?0:recipe->logs-logs;
    if(!inventoryCount(recipe->material))++needed;
    return needed<=INVENTORY_SLOT_COUNT-inventorySlotsUsed();
}
