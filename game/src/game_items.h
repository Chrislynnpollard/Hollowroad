#pragma once

struct ItemDefinition { uint8_t heal; uint16_t buy, sell; uint8_t bonusWeight; };
static const ItemDefinition itemDefinitions[ITEM_TYPE_COUNT] = {
    {4,0,2,0},
    {10,0,8,4},
    {0,0,12,2},
    {0,15,3,5},
    {0,40,8,2},
    {0,20,3,5},
    {0,45,8,2},
    {0,25,3,4},
    {0,0,1,12},
    {0,0,1,5},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,5,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,180,1,0},
    {0,180,1,0},
    {0,180,1,0},
    {0,180,1,0},
    {0,0,1,0},
    {0,18,1,0},
    {0,45,1,0},
    {0,72,1,0},
    {0,12,1,0},
    {0,30,1,0},
    {0,48,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,120,1,0},
    {0,0,4,0},
    {0,0,6,0},
    {0,0,3,0},
    {0,0,8,0},
    {0,0,4,0},
    {0,0,5,0},
    {0,0,8,0},
    {0,0,10,0},
    {0,0,2,0},
    {0,0,2,0},
    {0,0,7,0},
    {0,0,5,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,0,1,0},
    {0,6,1,0},
    {0,6,1,0},
    {0,6,1,0},
    {0,5,1,0},
    {6,5,2,0},
    {12,14,6,0},
    {20,30,15,0},
    {0,20,10,0},
    {0,0,18,0},
    {0,0,30,0},
    {0,0,22,0},
    {0,48,12,0},
    {0,52,13,0},
    {0,42,10,0},
    {0,55,14,0},
    {0,0,9,0},
    {0,0,16,0},
    {0,0,25,0},
    {0,0,12,0},
    {0,0,35,0},
    {0,0,45,0},
    {0,8,2,0},
    {0,18,4,0},
    {0,12,3,0},
    {0,35,8,0},
    {0,70,17,0},
    {0,45,11,0},
    {0,65,16,0},
    {0,130,32,0},
    {0,85,21,0},
    {0,160,40,0},
    {0,320,80,0},
    {0,210,52,0},
    {0,260,65,0},
    {0,520,130,0},
    {0,340,85,0},
    {0,400,100,0},
    {0,800,200,0},
    {0,520,130,0},
    {0,45,11,0},
    {0,220,55,0},
    {0,700,175,0},
    {0,50,12,0},
    {0,240,60,0},
    {0,740,185,0},
    {0,50,12,0},
    {0,240,60,0},
    {0,740,185,0},
    {0,0,8,0},
    {0,0,12,0},
    {0,0,16,0},
    {0,0,8,0},
    {0,0,12,0},
    {0,0,16,0},
    {0,0,8,0},
    {0,0,12,0},
    {0,0,16,0},
    {0,0,8,0},
    {0,0,14,0},
    {0,0,10,0},
    {0,0,8,0},
    {0,0,14,0},
    {0,0,10,0},
    {0,0,8,0},
    {0,0,14,0},
    {0,0,10,0},
    {0,0,8,0},
    {0,0,12,0},
    {0,0,16,0},
    {0,0,8,0},
    {0,0,12,0},
    {0,0,16,0},
    {0,0,8,0},
    {0,0,12,0},
    {0,0,16,0},
    {0,0,8,0},
    {0,0,14,0},
    {0,0,10,0},
    {0,0,8,0},
    {0,0,14,0},
    {0,0,10,0},
    {0,0,8,0},
    {0,0,14,0},
    {0,0,10,0},
};
static_assert(ITEM_APPLE == 0, "item save ID changed");
static_assert(ITEM_HEALTH_POTION == 1, "item save ID changed");
static_assert(ITEM_STRENGTH_POTION == 2, "item save ID changed");
static_assert(ITEM_WOOD_SHIELD == 3, "item save ID changed");
static_assert(ITEM_IRON_SHIELD == 4, "item save ID changed");
static_assert(ITEM_CHIPPED_SWORD == 5, "item save ID changed");
static_assert(ITEM_SHORT_SWORD == 6, "item save ID changed");
static_assert(ITEM_BOW == 7, "item save ID changed");
static_assert(ITEM_ARROW == 8, "item save ID changed");
static_assert(ITEM_ARROW_BUNDLE == 9, "item save ID changed");
static_assert(ITEM_TEAL_RUNE == 10, "item save ID changed");
static_assert(ITEM_AMBER_RUNE == 11, "item save ID changed");
static_assert(ITEM_GOLD == 12, "item save ID changed");
static_assert(ITEM_LOG == 13, "item save ID changed");
static_assert(ITEM_CAVE_MUSHROOM == 14, "item save ID changed");
static_assert(ITEM_FORAGED_HERBS == 15, "item save ID changed");
static_assert(ITEM_FLINT == 16, "item save ID changed");
static_assert(ITEM_MOSSWATCH_FANGBLADE == 17, "item save ID changed");
static_assert(ITEM_WAYSTONE_LONGBOW == 18, "item save ID changed");
static_assert(ITEM_BRAMBLETHORN_STAFF == 19, "item save ID changed");
static_assert(ITEM_STONEBLOOM_AXE == 20, "item save ID changed");
static_assert(ITEM_RUNESTONE == 21, "item save ID changed");
static_assert(ITEM_CLOTH_CHEST_1 == 22, "item save ID changed");
static_assert(ITEM_CLOTH_CHEST_2 == 23, "item save ID changed");
static_assert(ITEM_CLOTH_CHEST_3 == 24, "item save ID changed");
static_assert(ITEM_CLOTH_PANTS_1 == 25, "item save ID changed");
static_assert(ITEM_CLOTH_PANTS_2 == 26, "item save ID changed");
static_assert(ITEM_CLOTH_PANTS_3 == 27, "item save ID changed");
static_assert(ITEM_CHICKEN_FEATHER == 28, "item save ID changed");
static_assert(ITEM_CHICKEN_HAT == 29, "item save ID changed");
static_assert(ITEM_CHICKEN_PANTS == 30, "item save ID changed");
static_assert(ITEM_LEATHER_JACKET == 31, "item save ID changed");
static_assert(ITEM_TOAD_SKIN == 32, "item save ID changed");
static_assert(ITEM_VENOM_BLADDER == 33, "item save ID changed");
static_assert(ITEM_TAWNY_CAPS == 34, "item save ID changed");
static_assert(ITEM_FROG_BONE_CHARM == 35, "item save ID changed");
static_assert(ITEM_RAGGED_SCARF == 36, "item save ID changed");
static_assert(ITEM_LEATHER_SCRAPS == 37, "item save ID changed");
static_assert(ITEM_COPPER_RING == 38, "item save ID changed");
static_assert(ITEM_STOLEN_PURSE == 39, "item save ID changed");
static_assert(ITEM_RAT_CLAWS == 40, "item save ID changed");
static_assert(ITEM_COARSE_WHISKERS == 41, "item save ID changed");
static_assert(ITEM_RUNE_SPLINTER == 42, "item save ID changed");
static_assert(ITEM_DARK_RESIN == 43, "item save ID changed");
static_assert(ITEM_LEATHER_CAP == 44, "item save ID changed");
static_assert(ITEM_LEATHER_PANTS == 45, "item save ID changed");
static_assert(ITEM_STEEL_SWORD == 46, "item save ID changed");
static_assert(ITEM_REINFORCED_BOW == 47, "item save ID changed");
static_assert(ITEM_ELDER_STAFF == 48, "item save ID changed");
static_assert(ITEM_STEEL_SHIELD == 49, "item save ID changed");
static_assert(ITEM_KNIGHT_SWORD == 50, "item save ID changed");
static_assert(ITEM_YEW_BOW == 51, "item save ID changed");
static_assert(ITEM_TEAL_STAFF == 52, "item save ID changed");
static_assert(ITEM_TOWER_SHIELD == 53, "item save ID changed");
static_assert(ITEM_RUNED_SWORD == 54, "item save ID changed");
static_assert(ITEM_WAR_BOW == 55, "item save ID changed");
static_assert(ITEM_ARCHMAGE_STAFF == 56, "item save ID changed");
static_assert(ITEM_RUNED_SHIELD == 57, "item save ID changed");
static_assert(ITEM_WOOD_CLUB == 58, "item save ID changed");
static_assert(ITEM_SLING == 59, "item save ID changed");
static_assert(ITEM_CARVED_STAFF == 60, "item save ID changed");
static_assert(ITEM_BARK_BUCKLER == 61, "item save ID changed");
static_assert(ITEM_TRAIL_BREAD == 62, "item save ID changed");
static_assert(ITEM_HEARTY_STEW == 63, "item save ID changed");
static_assert(ITEM_GREATER_HEALTH_POTION == 64, "item save ID changed");
static_assert(ITEM_FOCUS_TONIC == 65, "item save ID changed");
static_assert(ITEM_QUARRY_HELM == 66, "item save ID changed");
static_assert(ITEM_QUARRY_MAIL == 67, "item save ID changed");
static_assert(ITEM_QUARRY_GREAVES == 68, "item save ID changed");
static_assert(ITEM_RANGER_HOOD == 69, "item save ID changed");
static_assert(ITEM_RUNESTITCHED_HOOD == 70, "item save ID changed");
static_assert(ITEM_IRON_KETTLE_HELM == 71, "item save ID changed");
static_assert(ITEM_BRAMBLE_SPEAR == 72, "item save ID changed");
static_assert(ITEM_OAK_LOG == 73, "item save ID changed");
static_assert(ITEM_MAPLE_LOG == 74, "item save ID changed");
static_assert(ITEM_YEW_LOG == 75, "item save ID changed");
static_assert(ITEM_SCAVENGER_VEST == 76, "item save ID changed");
static_assert(ITEM_TRAILWARDEN_LEGGINGS == 77, "item save ID changed");
static_assert(ITEM_RUNEKEEPER_VESTMENTS == 78, "item save ID changed");
static_assert(ITEM_PADDED_COIF == 79, "item save ID changed");
static_assert(ITEM_PADDED_VEST == 80, "item save ID changed");
static_assert(ITEM_PADDED_LEGGINGS == 81, "item save ID changed");
static_assert(ITEM_MARSH_HOOD == 82, "item save ID changed");
static_assert(ITEM_MARSH_JACKET == 83, "item save ID changed");
static_assert(ITEM_MARSH_LEGGINGS == 84, "item save ID changed");
static_assert(ITEM_ACOLYTE_HOOD == 85, "item save ID changed");
static_assert(ITEM_ACOLYTE_ROBES == 86, "item save ID changed");
static_assert(ITEM_ACOLYTE_LEGGINGS == 87, "item save ID changed");
static_assert(ITEM_IRONWATCH_HELM == 88, "item save ID changed");
static_assert(ITEM_IRONWATCH_MAIL == 89, "item save ID changed");
static_assert(ITEM_IRONWATCH_GREAVES == 90, "item save ID changed");
static_assert(ITEM_DUSKTRACKER_HOOD == 91, "item save ID changed");
static_assert(ITEM_DUSKTRACKER_JACKET == 92, "item save ID changed");
static_assert(ITEM_DUSKTRACKER_LEGGINGS == 93, "item save ID changed");
static_assert(ITEM_STARWOVEN_HOOD == 94, "item save ID changed");
static_assert(ITEM_STARWOVEN_ROBES == 95, "item save ID changed");
static_assert(ITEM_STARWOVEN_LEGGINGS == 96, "item save ID changed");
static_assert(ITEM_RUSTGUARD_SABRE == 97, "item save ID changed");
static_assert(ITEM_QUARRY_CLEAVER == 98, "item save ID changed");
static_assert(ITEM_DAWNSTEEL_LONGSWORD == 99, "item save ID changed");
static_assert(ITEM_ASH_SHORTBOW == 100, "item save ID changed");
static_assert(ITEM_HORN_RECURVE == 101, "item save ID changed");
static_assert(ITEM_MOONSTRING_LONGBOW == 102, "item save ID changed");
static_assert(ITEM_EMBERWOOD_WAND == 103, "item save ID changed");
static_assert(ITEM_AMBERFOCUS_STAFF == 104, "item save ID changed");
static_assert(ITEM_ASTRAL_CROOK == 105, "item save ID changed");
static_assert(ITEM_TINLEAF_DIRK == 106, "item save ID changed");
static_assert(ITEM_RIVET_MACE == 107, "item save ID changed");
static_assert(ITEM_COPPERTHORN_SABRE == 108, "item save ID changed");
static_assert(ITEM_REEDWHISTLE_BOW == 109, "item save ID changed");
static_assert(ITEM_BRIARHOOK_BOW == 110, "item save ID changed");
static_assert(ITEM_FOXTRAIL_RECURVE == 111, "item save ID changed");
static_assert(ITEM_DEWDROP_WAND == 112, "item save ID changed");
static_assert(ITEM_CINDERBUD_STAFF == 113, "item save ID changed");
static_assert(ITEM_GLOWCAP_CROOK == 114, "item save ID changed");
static_assert(ITEM_AMBERGUARD_COIF == 115, "item save ID changed");
static_assert(ITEM_AMBERGUARD_JACKET == 116, "item save ID changed");
static_assert(ITEM_AMBERGUARD_LEGGINGS == 117, "item save ID changed");
static_assert(ITEM_BRIARHIDE_HOOD == 118, "item save ID changed");
static_assert(ITEM_BRIARHIDE_JACKET == 119, "item save ID changed");
static_assert(ITEM_BRIARHIDE_LEGGINGS == 120, "item save ID changed");
static_assert(ITEM_CANDLEGLOW_HOOD == 121, "item save ID changed");
static_assert(ITEM_CANDLEGLOW_ROBES == 122, "item save ID changed");
static_assert(ITEM_CANDLEGLOW_LEGGINGS == 123, "item save ID changed");
static_assert(ITEM_NEEDLEBARK_KNIFE == 124, "item save ID changed");
static_assert(ITEM_PEBBLEHEAD_HAMMER == 125, "item save ID changed");
static_assert(ITEM_RAINSTEEL_CUTLASS == 126, "item save ID changed");
static_assert(ITEM_WILLOWISP_BOW == 127, "item save ID changed");
static_assert(ITEM_STAGHORN_BOW == 128, "item save ID changed");
static_assert(ITEM_SEDGE_RECURVE == 129, "item save ID changed");
static_assert(ITEM_ACORN_WAND == 130, "item save ID changed");
static_assert(ITEM_FLINTROOT_STAFF == 131, "item save ID changed");
static_assert(ITEM_MISTGLASS_CROOK == 132, "item save ID changed");
static_assert(ITEM_FERNWEAVE_HOOD == 133, "item save ID changed");
static_assert(ITEM_FERNWEAVE_JACKET == 134, "item save ID changed");
static_assert(ITEM_FERNWEAVE_LEGGINGS == 135, "item save ID changed");
static_assert(ITEM_STONEPATCH_COIF == 136, "item save ID changed");
static_assert(ITEM_STONEPATCH_JACKET == 137, "item save ID changed");
static_assert(ITEM_STONEPATCH_LEGGINGS == 138, "item save ID changed");
static_assert(ITEM_RAINTHREAD_HOOD == 139, "item save ID changed");
static_assert(ITEM_RAINTHREAD_ROBES == 140, "item save ID changed");
static_assert(ITEM_RAINTHREAD_LEGGINGS == 141, "item save ID changed");
static_assert(ITEM_TYPE_COUNT == 142, "item catalog incomplete");
struct ConfiguredDrop { uint8_t item, chance, minimum, maximum; };
static const ConfiguredDrop ordinaryDrops[] = {
    {ITEM_GOLD,100,4,9},
    {ITEM_APPLE,100,1,1},
};
static const ConfiguredDrop bossDrops[] = {
    {ITEM_GOLD,100,70,110},
    {ITEM_HEALTH_POTION,100,1,1},
    {ITEM_STRENGTH_POTION,100,1,1},
    {ITEM_GREATER_HEALTH_POTION,100,1,1},
    {ITEM_FOCUS_TONIC,100,1,1},
};
static const ConfiguredDrop impDrops[] = {
    {ITEM_GOLD,100,3,8},
};
static const ConfiguredDrop chickenDrops[] = {
    {ITEM_GOLD,35,1,1},
};
static const ConfiguredDrop quarryDrops[] = {
    {ITEM_GOLD,100,95,135},
    {ITEM_GREATER_HEALTH_POTION,100,1,1},
    {ITEM_FOCUS_TONIC,100,1,1},
    {ITEM_STEEL_SHIELD,100,1,1},
    {ITEM_STEEL_SWORD,100,1,1},
    {ITEM_QUARRY_HELM,100,1,1},
    {ITEM_QUARRY_MAIL,100,1,1},
    {ITEM_QUARRY_GREAVES,100,1,1},
};
static const ConfiguredDrop scavengerDrops[] = {
    {ITEM_SCAVENGER_VEST,12,1,1},
    {ITEM_TINLEAF_DIRK,1,1,1},
    {ITEM_REEDWHISTLE_BOW,1,1,1},
    {ITEM_DEWDROP_WAND,1,1,1},
    {ITEM_AMBERGUARD_COIF,1,1,1},
    {ITEM_AMBERGUARD_JACKET,1,1,1},
    {ITEM_AMBERGUARD_LEGGINGS,1,1,1},
};
static const ConfiguredDrop trailwardenDrops[] = {
    {ITEM_TRAILWARDEN_LEGGINGS,4,1,1},
    {ITEM_RIVET_MACE,1,1,1},
    {ITEM_BRIARHOOK_BOW,1,1,1},
    {ITEM_CINDERBUD_STAFF,1,1,1},
    {ITEM_BRIARHIDE_HOOD,1,1,1},
    {ITEM_BRIARHIDE_JACKET,1,1,1},
    {ITEM_BRIARHIDE_LEGGINGS,1,1,1},
};
static const ConfiguredDrop runekeeperDrops[] = {
    {ITEM_RUNEKEEPER_VESTMENTS,15,1,1},
    {ITEM_COPPERTHORN_SABRE,1,1,1},
    {ITEM_FOXTRAIL_RECURVE,1,1,1},
    {ITEM_GLOWCAP_CROOK,1,1,1},
    {ITEM_CANDLEGLOW_HOOD,1,1,1},
    {ITEM_CANDLEGLOW_ROBES,1,1,1},
    {ITEM_CANDLEGLOW_LEGGINGS,1,1,1},
};
static const ConfiguredDrop beetleDrops[] = {
    {ITEM_NEEDLEBARK_KNIFE,1,1,1},
    {ITEM_WILLOWISP_BOW,1,1,1},
    {ITEM_ACORN_WAND,1,1,1},
    {ITEM_FERNWEAVE_HOOD,1,1,1},
    {ITEM_FERNWEAVE_JACKET,1,1,1},
    {ITEM_FERNWEAVE_LEGGINGS,1,1,1},
};
static const ConfiguredDrop crabDrops[] = {
    {ITEM_PEBBLEHEAD_HAMMER,1,1,1},
    {ITEM_STAGHORN_BOW,1,1,1},
    {ITEM_FLINTROOT_STAFF,1,1,1},
    {ITEM_STONEPATCH_COIF,1,1,1},
    {ITEM_STONEPATCH_JACKET,1,1,1},
    {ITEM_STONEPATCH_LEGGINGS,1,1,1},
};
static const ConfiguredDrop sproutDrops[] = {
    {ITEM_RAINSTEEL_CUTLASS,1,1,1},
    {ITEM_SEDGE_RECURVE,1,1,1},
    {ITEM_MISTGLASS_CROOK,1,1,1},
    {ITEM_RAINTHREAD_HOOD,1,1,1},
    {ITEM_RAINTHREAD_ROBES,1,1,1},
    {ITEM_RAINTHREAD_LEGGINGS,1,1,1},
};
struct AuthoredItemPlacement { int16_t chunkX, chunkY; uint16_t x, y; uint8_t item, amount; uint32_t respawnMs; bool inCave; };
constexpr uint16_t AUTHORED_ITEM_COUNT = 0;
static const AuthoredItemPlacement authoredItemPlacements[] = {
    {0,0,0,0,0,0,0,false},
};
