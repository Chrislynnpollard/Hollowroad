#pragma once

// Item identities and independent properties. `code` is only the historical
// save/render selector for a slot, never a quality rank or a combat statistic.
enum GearSlot : uint8_t { GEAR_SWORD, GEAR_BOW, GEAR_STAFF, GEAR_SHIELD,
    GEAR_HEAD, GEAR_CHEST, GEAR_LEGS, GEAR_AXE, GEAR_SLOT_COUNT, GEAR_NONE };
enum WeaponKind : uint8_t { WEAPON_STANDARD, WEAPON_SPEAR };
struct GearDefinition {
    uint8_t item, slot, code, power, armor, rangedAccuracy, magicAccuracy;
    uint16_t delay;
    WeaponKind kind = WEAPON_STANDARD;
    uint8_t shopLevel = 1; // Highest combat skill needed for shop stock, not an equip requirement.
};
static constexpr GearDefinition gearDefinitions[] = {
    {ITEM_NEEDLEBARK_KNIFE,GEAR_SWORD,15,2,0,0,0,950,WEAPON_STANDARD,1},
    {ITEM_PEBBLEHEAD_HAMMER,GEAR_SWORD,16,4,0,0,0,1550,WEAPON_STANDARD,1},
    {ITEM_RAINSTEEL_CUTLASS,GEAR_SWORD,17,3,0,0,0,1150,WEAPON_STANDARD,1},
    {ITEM_WILLOWISP_BOW,GEAR_BOW,14,1,0,7,0,900,WEAPON_STANDARD,1},
    {ITEM_STAGHORN_BOW,GEAR_BOW,15,2,0,9,0,1350,WEAPON_STANDARD,1},
    {ITEM_SEDGE_RECURVE,GEAR_BOW,16,2,0,8,0,1150,WEAPON_STANDARD,1},
    {ITEM_ACORN_WAND,GEAR_STAFF,14,1,0,0,7,1100,WEAPON_STANDARD,1},
    {ITEM_FLINTROOT_STAFF,GEAR_STAFF,15,2,0,0,8,1550,WEAPON_STANDARD,1},
    {ITEM_MISTGLASS_CROOK,GEAR_STAFF,16,2,0,0,8,1300,WEAPON_STANDARD,1},
    {ITEM_FERNWEAVE_HOOD,GEAR_HEAD,16,0,1,3,0,0,WEAPON_STANDARD,1},
    {ITEM_FERNWEAVE_JACKET,GEAR_CHEST,17,0,3,4,0,0,WEAPON_STANDARD,1},
    {ITEM_FERNWEAVE_LEGGINGS,GEAR_LEGS,17,0,2,3,0,0,WEAPON_STANDARD,1},
    {ITEM_STONEPATCH_COIF,GEAR_HEAD,17,0,3,0,0,0,WEAPON_STANDARD,1},
    {ITEM_STONEPATCH_JACKET,GEAR_CHEST,18,0,5,0,0,0,WEAPON_STANDARD,1},
    {ITEM_STONEPATCH_LEGGINGS,GEAR_LEGS,18,0,3,0,0,0,WEAPON_STANDARD,1},
    {ITEM_RAINTHREAD_HOOD,GEAR_HEAD,18,0,1,0,5,0,WEAPON_STANDARD,1},
    {ITEM_RAINTHREAD_ROBES,GEAR_CHEST,19,0,2,0,6,0,WEAPON_STANDARD,1},
    {ITEM_RAINTHREAD_LEGGINGS,GEAR_LEGS,19,0,1,0,4,0,WEAPON_STANDARD,1},

    {ITEM_TINLEAF_DIRK,GEAR_SWORD,12,2,0,0,0,800,WEAPON_STANDARD,1},
    {ITEM_RIVET_MACE,GEAR_SWORD,13,3,0,0,0,1400,WEAPON_STANDARD,1},
    {ITEM_COPPERTHORN_SABRE,GEAR_SWORD,14,3,0,0,0,1050,WEAPON_STANDARD,1},
    {ITEM_REEDWHISTLE_BOW,GEAR_BOW,11,1,0,5,0,800,WEAPON_STANDARD,1},
    {ITEM_BRIARHOOK_BOW,GEAR_BOW,12,2,0,7,0,1250,WEAPON_STANDARD,1},
    {ITEM_FOXTRAIL_RECURVE,GEAR_BOW,13,2,0,5,0,1000,WEAPON_STANDARD,1},
    {ITEM_DEWDROP_WAND,GEAR_STAFF,11,1,0,0,5,1000,WEAPON_STANDARD,1},
    {ITEM_CINDERBUD_STAFF,GEAR_STAFF,12,2,0,0,6,1450,WEAPON_STANDARD,1},
    {ITEM_GLOWCAP_CROOK,GEAR_STAFF,13,2,0,0,5,1200,WEAPON_STANDARD,1},
    {ITEM_AMBERGUARD_COIF,GEAR_HEAD,13,0,2,0,0,0,WEAPON_STANDARD,1},
    {ITEM_AMBERGUARD_JACKET,GEAR_CHEST,14,0,4,0,0,0,WEAPON_STANDARD,1},
    {ITEM_AMBERGUARD_LEGGINGS,GEAR_LEGS,14,0,2,0,0,0,WEAPON_STANDARD,1},
    {ITEM_BRIARHIDE_HOOD,GEAR_HEAD,14,0,1,3,0,0,WEAPON_STANDARD,1},
    {ITEM_BRIARHIDE_JACKET,GEAR_CHEST,15,0,3,3,0,0,WEAPON_STANDARD,1},
    {ITEM_BRIARHIDE_LEGGINGS,GEAR_LEGS,15,0,2,2,0,0,WEAPON_STANDARD,1},
    {ITEM_CANDLEGLOW_HOOD,GEAR_HEAD,15,0,1,0,4,0,WEAPON_STANDARD,1},
    {ITEM_CANDLEGLOW_ROBES,GEAR_CHEST,16,0,2,0,5,0,WEAPON_STANDARD,1},
    {ITEM_CANDLEGLOW_LEGGINGS,GEAR_LEGS,16,0,1,0,3,0,WEAPON_STANDARD,1},

    {ITEM_RUSTGUARD_SABRE,GEAR_SWORD,9,3,0,0,0,800,WEAPON_STANDARD,10},
    {ITEM_QUARRY_CLEAVER,GEAR_SWORD,10,5,0,0,0,1450,WEAPON_STANDARD,35},
    {ITEM_DAWNSTEEL_LONGSWORD,GEAR_SWORD,11,6,0,0,0,1150,WEAPON_STANDARD,70},
    {ITEM_ASH_SHORTBOW,GEAR_BOW,8,2,0,6,0,850,WEAPON_STANDARD,10},
    {ITEM_HORN_RECURVE,GEAR_BOW,9,4,0,8,0,1150,WEAPON_STANDARD,35},
    {ITEM_MOONSTRING_LONGBOW,GEAR_BOW,10,5,0,10,0,1350,WEAPON_STANDARD,70},
    {ITEM_EMBERWOOD_WAND,GEAR_STAFF,8,2,0,0,4,1000,WEAPON_STANDARD,10},
    {ITEM_AMBERFOCUS_STAFF,GEAR_STAFF,9,4,0,0,7,1400,WEAPON_STANDARD,35},
    {ITEM_ASTRAL_CROOK,GEAR_STAFF,10,5,0,0,10,1350,WEAPON_STANDARD,70},

    {ITEM_PADDED_COIF,GEAR_HEAD,7,0,1,0,0,0,WEAPON_STANDARD,1},
    {ITEM_PADDED_VEST,GEAR_CHEST,8,0,3,0,0,0,WEAPON_STANDARD,1},
    {ITEM_PADDED_LEGGINGS,GEAR_LEGS,8,0,2,0,0,0,WEAPON_STANDARD,1},
    {ITEM_MARSH_HOOD,GEAR_HEAD,8,0,2,5,0,0,WEAPON_STANDARD,10},
    {ITEM_MARSH_JACKET,GEAR_CHEST,9,0,5,5,0,0,WEAPON_STANDARD,10},
    {ITEM_MARSH_LEGGINGS,GEAR_LEGS,9,0,3,4,0,0,WEAPON_STANDARD,10},
    {ITEM_ACOLYTE_HOOD,GEAR_HEAD,9,0,2,0,10,0,WEAPON_STANDARD,20},
    {ITEM_ACOLYTE_ROBES,GEAR_CHEST,10,0,5,0,12,0,WEAPON_STANDARD,20},
    {ITEM_ACOLYTE_LEGGINGS,GEAR_LEGS,10,0,3,0,8,0,WEAPON_STANDARD,20},
    {ITEM_IRONWATCH_HELM,GEAR_HEAD,10,0,6,0,0,0,WEAPON_STANDARD,35},
    {ITEM_IRONWATCH_MAIL,GEAR_CHEST,11,0,11,0,0,0,WEAPON_STANDARD,35},
    {ITEM_IRONWATCH_GREAVES,GEAR_LEGS,11,0,6,0,0,0,WEAPON_STANDARD,35},
    {ITEM_DUSKTRACKER_HOOD,GEAR_HEAD,11,0,4,12,0,0,WEAPON_STANDARD,50},
    {ITEM_DUSKTRACKER_JACKET,GEAR_CHEST,12,0,8,10,0,0,WEAPON_STANDARD,50},
    {ITEM_DUSKTRACKER_LEGGINGS,GEAR_LEGS,12,0,6,10,0,0,WEAPON_STANDARD,50},
    {ITEM_STARWOVEN_HOOD,GEAR_HEAD,12,0,4,0,14,0,WEAPON_STANDARD,70},
    {ITEM_STARWOVEN_ROBES,GEAR_CHEST,13,0,8,0,16,0,WEAPON_STANDARD,70},
    {ITEM_STARWOVEN_LEGGINGS,GEAR_LEGS,13,0,6,0,10,0,WEAPON_STANDARD,70},

    {ITEM_SCAVENGER_VEST,GEAR_CHEST,6,0,4,1,0,0},
    {ITEM_TRAILWARDEN_LEGGINGS,GEAR_LEGS,7,0,4,10,0,0},
    {ITEM_RUNEKEEPER_VESTMENTS,GEAR_CHEST,7,0,4,0,16,0},
    {ITEM_BRAMBLE_SPEAR,GEAR_SWORD,8,3,0,0,0,1300,WEAPON_SPEAR},
    {ITEM_WOOD_CLUB,GEAR_SWORD,1,2,0,0,0,1300},
    {ITEM_CHIPPED_SWORD,GEAR_SWORD,2,2,0,0,0,1000},
    {ITEM_SHORT_SWORD,GEAR_SWORD,3,3,0,0,0,850},
    {ITEM_STEEL_SWORD,GEAR_SWORD,4,4,0,0,0,1100},
    {ITEM_KNIGHT_SWORD,GEAR_SWORD,5,4,0,0,0,950},
    {ITEM_RUNED_SWORD,GEAR_SWORD,6,5,0,0,0,1400},
    {ITEM_MOSSWATCH_FANGBLADE,GEAR_SWORD,7,3,0,0,0,750},
    {ITEM_SLING,GEAR_BOW,1,1,0,3,0,900},
    {ITEM_BOW,GEAR_BOW,2,2,0,4,0,1100},
    {ITEM_REINFORCED_BOW,GEAR_BOW,4,4,0,2,0,1400},
    {ITEM_YEW_BOW,GEAR_BOW,5,3,0,8,0,1100},
    {ITEM_WAR_BOW,GEAR_BOW,6,5,0,0,0,1800},
    {ITEM_WAYSTONE_LONGBOW,GEAR_BOW,7,3,0,6,0,1050},
    {ITEM_CARVED_STAFF,GEAR_STAFF,1,1,0,0,3,1200},
    {ITEM_ELDER_STAFF,GEAR_STAFF,4,3,0,0,5,1600},
    {ITEM_TEAL_STAFF,GEAR_STAFF,5,2,0,0,9,1250},
    {ITEM_ARCHMAGE_STAFF,GEAR_STAFF,6,5,0,0,4,1900},
    {ITEM_BRAMBLETHORN_STAFF,GEAR_STAFF,7,3,0,0,6,1250},
    {ITEM_BARK_BUCKLER,GEAR_SHIELD,1,0,1,0,0,0},
    {ITEM_WOOD_SHIELD,GEAR_SHIELD,2,0,2,0,0,0},
    {ITEM_IRON_SHIELD,GEAR_SHIELD,3,0,3,0,0,0},
    {ITEM_STEEL_SHIELD,GEAR_SHIELD,4,0,4,0,0,0},
    {ITEM_TOWER_SHIELD,GEAR_SHIELD,5,0,6,0,0,0},
    {ITEM_RUNED_SHIELD,GEAR_SHIELD,6,0,4,0,5,0},
    {ITEM_CHICKEN_HAT,GEAR_HEAD,1,0,1,0,0,0},
    {ITEM_LEATHER_CAP,GEAR_HEAD,2,0,2,2,0,0},
    {ITEM_QUARRY_HELM,GEAR_HEAD,3,0,5,0,0,0},
    {ITEM_RANGER_HOOD,GEAR_HEAD,4,0,2,12,0,0},
    {ITEM_RUNESTITCHED_HOOD,GEAR_HEAD,5,0,1,0,14,0},
    {ITEM_IRON_KETTLE_HELM,GEAR_HEAD,6,0,4,0,0,0},
    {ITEM_CLOTH_CHEST_1,GEAR_CHEST,1,0,2,0,2,0},
    {ITEM_CLOTH_CHEST_2,GEAR_CHEST,2,0,3,3,2,0},
    {ITEM_CLOTH_CHEST_3,GEAR_CHEST,3,0,4,0,10,0},
    {ITEM_LEATHER_JACKET,GEAR_CHEST,4,0,6,7,0,0},
    {ITEM_QUARRY_MAIL,GEAR_CHEST,5,0,10,0,0,0},
    {ITEM_CLOTH_PANTS_1,GEAR_LEGS,1,0,1,0,2,0},
    {ITEM_CLOTH_PANTS_2,GEAR_LEGS,2,0,2,2,2,0},
    {ITEM_CLOTH_PANTS_3,GEAR_LEGS,3,0,3,0,6,0},
    {ITEM_CHICKEN_PANTS,GEAR_LEGS,4,0,1,0,0,0},
    {ITEM_LEATHER_PANTS,GEAR_LEGS,5,0,4,4,0,0},
    {ITEM_QUARRY_GREAVES,GEAR_LEGS,6,0,5,0,0,0},
    {ITEM_STONEBLOOM_AXE,GEAR_AXE,3,0,0,0,0,0},
};
const GearDefinition *gearDefinition(uint8_t item) {
    for (const auto &gear : gearDefinitions) if (gear.item == item) return &gear;
    return nullptr;
}
uint32_t equippedCode(const Progress &p, uint8_t slot) {
    switch (slot) {
        case GEAR_SWORD:return p.swordTier;
        case GEAR_BOW:return p.bowTier;
        case GEAR_STAFF:return p.staffTier;
        case GEAR_SHIELD:return p.shieldTier;
        case GEAR_HEAD:return p.chickenHat;
        case GEAR_CHEST:return p.clothChestTier;
        case GEAR_LEGS:return p.chickenPants ? p.chickenPants+3 : p.clothPantsTier;
        case GEAR_AXE:return p.axeTier;
        default:return 0;
    }
}
uint8_t equippedItem(const Progress &p, uint8_t slot) {
    uint32_t code=equippedCode(p,slot);
    for (const auto &gear:gearDefinitions) if (gear.slot==slot && gear.code==code) return gear.item;
    return 0xff;
}
bool spearSelected(const Progress &p) {
    const auto *g=gearDefinition(equippedItem(p,GEAR_SWORD));
    return g && g->kind==WEAPON_SPEAR;
}
bool wieldingSpear(const Progress &p) { return p.style==STYLE_MELEE && spearSelected(p); }
void setEquippedItem(Progress &p, uint8_t item) {
    const auto *g=gearDefinition(item); if (!g) return;
    switch (g->slot) {
        case GEAR_SWORD:p.swordTier=g->code;break;
        case GEAR_BOW:p.bowTier=g->code;break;
        case GEAR_STAFF:p.staffTier=g->code;break;
        case GEAR_SHIELD:p.shieldTier=g->code;break;
        case GEAR_HEAD:p.chickenHat=g->code;break;
        case GEAR_CHEST:p.clothChestTier=g->code;break;
        case GEAR_LEGS:p.clothPantsTier=g->code<=3?g->code:0;p.chickenPants=g->code>3?g->code-3:0;break;
        case GEAR_AXE:p.axeTier=g->code;break;
    }
}
uint8_t gearPower(const Progress &p,uint8_t slot) {
    const auto *g=gearDefinition(equippedItem(p,slot));return g?g->power:0;
}
uint8_t gearArmor(const Progress &p,uint8_t slot) {
    const auto *g=gearDefinition(equippedItem(p,slot));return g?g->armor:0;
}
uint8_t gearAccuracy(const Progress &p, bool magic) {
    unsigned total=0;
    for (uint8_t slot=0;slot<GEAR_SLOT_COUNT;++slot) {
        // Only the weapon actually in hand contributes; shields are melee-only.
        if (slot<=GEAR_SHIELD && slot!=(magic?GEAR_STAFF:GEAR_BOW)) continue;
        const auto *g=gearDefinition(equippedItem(p,slot));
        if(g)total+=magic?g->magicAccuracy:g->rangedAccuracy;
    }
    return std::min<unsigned>(total,40);
}
int gearScore(uint8_t item, PreferredSkill activity) {
    const auto *g=gearDefinition(item);if(!g)return 0;
    int score=g->armor*3;
    if(activity==PREFER_RANGED)score+=g->rangedAccuracy*3;
    if(activity==PREFER_MAGIC)score+=g->magicAccuracy*3;
    if(g->delay) {
        // Expected damage rate versus heavier individual hits: different jobs
        // can choose different weapons without comparing IDs or selector codes.
        score+=g->power*6000/g->delay;
        if(activity==PREFER_STRENGTH)score+=g->power*6;
    }
    // Reach favors attack training; defence still favors a sword and shield.
    if(g->kind==WEAPON_SPEAR)score+=activity==PREFER_ATTACK ? 10 : activity==PREFER_DEFENCE ? -10 : 0;
    if(g->slot==GEAR_AXE)score+=20;
    return score;
}
