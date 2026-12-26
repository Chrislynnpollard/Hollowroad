#ifdef IDLEATOM_SIMULATOR
#include "../tools/simulator/platform.h"
#else
#include <M5Unified.h>
#include <Preferences.h>
#include <hal/usb_serial_jtag_ll.h>
#ifdef CARDPUTER_HOLLOWROAD
#include <SD.h>
#include <cerrno>
#endif
#endif
#include <algorithm>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
#define NAV_PERF_NOW() micros()
#endif
#include "woodland_assets.h"
#include "equipment_storage.h"
#include "cave_map.h"
#include "cave.h"
#include "world.h"
#include "chunk_world.h"
#include "shop.h"
#include "shop_visit.h"
#include "activity.h"
#include "challenge.h"
#include "bank.h"
#include "rare_weapons.h"
#include "rune_enemy.h"
#include "crafting.h"
#include "telemetry.h"
#include "gathering.h"
#include "bow_visual.h"
#include "action_visual.h"
#include "spell_visual.h"
#include "account_progress.h"
#include "day_night.h"
#include "game_rules.h"
#include "progression.h"

#if defined(CARDPUTER_HOLLOWROAD) || defined(IDLEATOM_SIMULATOR)
constexpr int SCREEN_W = 240;
constexpr int SCREEN_H = 135;
#else
#error "Hollow Road firmware target must be Cardputer"
#endif
constexpr int HUD_H = 22;
constexpr int BAR_H = 22;
constexpr uint16_t NO_ASSET = 0xffff;
constexpr int VIEW_CENTER_Y = HUD_H + (SCREEN_H - HUD_H) / 2;
constexpr float HERO_SPEED = gameRules::HERO_SPEED;
constexpr float RAT_CHASE_SPEED = gameRules::RAT_CHASE_SPEED;
constexpr float RAT_RETURN_SPEED = gameRules::RAT_RETURN_SPEED;
constexpr float BEAR_CHASE_SPEED = gameRules::BEAR_CHASE_SPEED;
constexpr float BEAR_RETURN_SPEED = gameRules::BEAR_RETURN_SPEED;
constexpr float CAVE_BEAR_CHASE_SPEED = gameRules::CAVE_BEAR_CHASE_SPEED;
constexpr float CAVE_BEAR_RETURN_SPEED = gameRules::CAVE_BEAR_RETURN_SPEED;
constexpr uint32_t RAT_RESPAWN_MS = gameRules::RAT_RESPAWN_MS;
constexpr uint32_t CHICKEN_RESPAWN_MS = gameRules::CHICKEN_RESPAWN_MS;
constexpr uint32_t BOSS_RESPAWN_MS = gameRules::BOSS_RESPAWN_MS;
constexpr uint32_t ITEM_LIFETIME_MS = gameRules::ITEM_LIFETIME_MS;
constexpr uint32_t SAVE_INTERVAL_MS = 60000; // Real-time checkpoint cadence.
constexpr uint16_t MAP_EXPANSION_OFFSET = 128;
constexpr float CAMPFIRE_X = 216.0f;
constexpr float CAMPFIRE_Y = 302.0f;
constexpr float CAMP_SEAT_X = 231.0f;
constexpr float CAMP_SEAT_Y = 306.0f;
constexpr uint8_t REST_START_PERCENT = gameRules::REST_START_PERCENT;
constexpr uint8_t REST_END_PERCENT = gameRules::REST_END_PERCENT;
constexpr uint16_t AXE_PRICE = gameRules::AXE_PRICE;
constexpr uint16_t LOG_PRICE = gameRules::LOG_PRICE;
constexpr uint8_t APPLE_RESERVE = gameRules::APPLE_RESERVE;
constexpr uint16_t APPLE_SELL_PRICE = gameRules::APPLE_SELL_PRICE;
constexpr uint8_t SHOP_LOG_TARGET = gameRules::SHOP_LOG_TARGET;
constexpr uint8_t WOODCUT_LOG_TARGET = gameRules::WOODCUT_LOG_TARGET;
constexpr uint32_t CAMPFIRE_BURN_MS = gameRules::CAMPFIRE_BURN_MS;
constexpr uint32_t TREE_RESPAWN_MS = gameRules::TREE_RESPAWN_MS;
constexpr uint16_t TORCH_PRICE = gameRules::TORCH_PRICE;
constexpr uint16_t TORCH_GOLD_RESERVE = gameRules::TORCH_GOLD_RESERVE;
constexpr uint32_t BANK_MAGIC = 0x42414e4b;
constexpr uint16_t BANK_VERSION = 23;
constexpr uint32_t CAVE_MUSHROOM_RESPAWN_MS = gameRules::CAVE_MUSHROOM_RESPAWN_MS;
constexpr uint32_t FORAGE_RESPAWN_MS = gameRules::FORAGE_RESPAWN_MS;
constexpr uint8_t CAVE_MUSHROOM_TARGET = gameRules::CAVE_MUSHROOM_TARGET;
constexpr uint8_t CAVE_FLINT_TARGET = gameRules::CAVE_FLINT_TARGET;
constexpr float CAVE_DOOR_X = 704.0f, CAVE_DOOR_Y = 42.0f;
constexpr float CAVE_APPROACH_X = 704.0f, CAVE_APPROACH_Y = 66.0f;
constexpr float QUARRY_MINE_APPROACH_X = 584.0f, QUARRY_MINE_APPROACH_Y = 168.0f;
constexpr float CABIN_LADDER_X = 104.0f, CABIN_LADDER_Y = 105.0f;

PreferredSkill preferredSkill = PREFER_ATTACK;
static const char *const preferredSkillNames[] = {
    "Attack", "Strength", "Defence", "Ranged", "Magic", "Woodcutting", "Foraging"
};

#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
M5Canvas frame;
#else
M5Canvas frame(&M5.Display);
#endif
Preferences storage;
NavGrid nav;

#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
struct PerfStat {
    uint32_t count, totalUs, maxUs;
    void add(uint32_t us) { count++; totalUs += us; if (us > maxUs) maxUs = us; }
};
struct PerfWindow {
    PerfStat tick, update, background, render, push, save, roster, bank, chunkWrite, chunkRead, death;
};
PerfWindow perf{};
struct PerfScope {
    PerfStat &stat;
    uint32_t started;
    explicit PerfScope(PerfStat &target) : stat(target), started(micros()) {}
    ~PerfScope() { stat.add(micros() - started); }
};
#define PERF_NOW() micros()
#define PERF_SCOPE(name) PerfScope perfScope_##name(perf.name)
#define PERF_LOG(...) Serial.printf(__VA_ARGS__)
#else
#define PERF_NOW() 0u
#define PERF_SCOPE(name)
#define PERF_LOG(...) do {} while (0)
#endif

enum Skill : uint8_t {
    SKILL_ATTACK,
    SKILL_STRENGTH,
    SKILL_DEFENCE,
    SKILL_RANGED,
    SKILL_MAGIC,
    SKILL_HITPOINTS,
    SKILL_COUNT
};

enum CombatStyle : uint8_t {
    STYLE_MELEE,
    STYLE_RANGED,
    STYLE_MAGIC,
    STYLE_COUNT
};

enum ItemType : uint8_t {
    ITEM_APPLE,
    ITEM_HEALTH_POTION,
    ITEM_STRENGTH_POTION,
    ITEM_WOOD_SHIELD,
    ITEM_IRON_SHIELD,
    ITEM_CHIPPED_SWORD,
    ITEM_SHORT_SWORD,
    ITEM_BOW,
    ITEM_ARROW,
    ITEM_ARROW_BUNDLE,
    ITEM_TEAL_RUNE,
    ITEM_AMBER_RUNE,
    ITEM_GOLD,
    ITEM_LOG,
    ITEM_CAVE_MUSHROOM,
    ITEM_FORAGED_HERBS,
    ITEM_FLINT,
    ITEM_MOSSWATCH_FANGBLADE,
    ITEM_WAYSTONE_LONGBOW,
    ITEM_BRAMBLETHORN_STAFF,
    ITEM_STONEBLOOM_AXE,
    ITEM_RUNESTONE,
    ITEM_CLOTH_CHEST_1,
    ITEM_CLOTH_CHEST_2,
    ITEM_CLOTH_CHEST_3,
    ITEM_CLOTH_PANTS_1,
    ITEM_CLOTH_PANTS_2,
    ITEM_CLOTH_PANTS_3,
    ITEM_CHICKEN_FEATHER,
    ITEM_CHICKEN_HAT,
    ITEM_CHICKEN_PANTS,
    ITEM_LEATHER_JACKET,
    ITEM_TOAD_SKIN, ITEM_VENOM_BLADDER, ITEM_TAWNY_CAPS, ITEM_FROG_BONE_CHARM, ITEM_RAGGED_SCARF, ITEM_LEATHER_SCRAPS, ITEM_COPPER_RING, ITEM_STOLEN_PURSE, ITEM_RAT_CLAWS, ITEM_COARSE_WHISKERS, ITEM_RUNE_SPLINTER, ITEM_DARK_RESIN,
    ITEM_LEATHER_CAP, ITEM_LEATHER_PANTS,
    ITEM_STEEL_SWORD, ITEM_REINFORCED_BOW, ITEM_ELDER_STAFF, ITEM_STEEL_SHIELD,
    ITEM_KNIGHT_SWORD, ITEM_YEW_BOW, ITEM_TEAL_STAFF, ITEM_TOWER_SHIELD,
    ITEM_RUNED_SWORD, ITEM_WAR_BOW, ITEM_ARCHMAGE_STAFF, ITEM_RUNED_SHIELD,
    ITEM_WOOD_CLUB, ITEM_SLING, ITEM_CARVED_STAFF, ITEM_BARK_BUCKLER,
    ITEM_TRAIL_BREAD, ITEM_HEARTY_STEW, ITEM_GREATER_HEALTH_POTION, ITEM_FOCUS_TONIC,
    ITEM_QUARRY_HELM, ITEM_QUARRY_MAIL, ITEM_QUARRY_GREAVES,
    ITEM_RANGER_HOOD, ITEM_RUNESTITCHED_HOOD, ITEM_IRON_KETTLE_HELM,
    ITEM_BRAMBLE_SPEAR,
    ITEM_OAK_LOG, ITEM_MAPLE_LOG, ITEM_YEW_LOG,
    ITEM_SCAVENGER_VEST, ITEM_TRAILWARDEN_LEGGINGS, ITEM_RUNEKEEPER_VESTMENTS,
    ITEM_PADDED_COIF, ITEM_PADDED_VEST, ITEM_PADDED_LEGGINGS, ITEM_MARSH_HOOD, ITEM_MARSH_JACKET, ITEM_MARSH_LEGGINGS, ITEM_ACOLYTE_HOOD, ITEM_ACOLYTE_ROBES, ITEM_ACOLYTE_LEGGINGS, ITEM_IRONWATCH_HELM, ITEM_IRONWATCH_MAIL, ITEM_IRONWATCH_GREAVES, ITEM_DUSKTRACKER_HOOD, ITEM_DUSKTRACKER_JACKET, ITEM_DUSKTRACKER_LEGGINGS, ITEM_STARWOVEN_HOOD, ITEM_STARWOVEN_ROBES, ITEM_STARWOVEN_LEGGINGS,
    ITEM_RUSTGUARD_SABRE, ITEM_QUARRY_CLEAVER, ITEM_DAWNSTEEL_LONGSWORD, ITEM_ASH_SHORTBOW, ITEM_HORN_RECURVE, ITEM_MOONSTRING_LONGBOW, ITEM_EMBERWOOD_WAND, ITEM_AMBERFOCUS_STAFF, ITEM_ASTRAL_CROOK,
    ITEM_TINLEAF_DIRK, ITEM_RIVET_MACE, ITEM_COPPERTHORN_SABRE, ITEM_REEDWHISTLE_BOW, ITEM_BRIARHOOK_BOW, ITEM_FOXTRAIL_RECURVE, ITEM_DEWDROP_WAND, ITEM_CINDERBUD_STAFF, ITEM_GLOWCAP_CROOK, ITEM_AMBERGUARD_COIF, ITEM_AMBERGUARD_JACKET, ITEM_AMBERGUARD_LEGGINGS, ITEM_BRIARHIDE_HOOD, ITEM_BRIARHIDE_JACKET, ITEM_BRIARHIDE_LEGGINGS, ITEM_CANDLEGLOW_HOOD, ITEM_CANDLEGLOW_ROBES, ITEM_CANDLEGLOW_LEGGINGS,
    ITEM_NEEDLEBARK_KNIFE, ITEM_PEBBLEHEAD_HAMMER, ITEM_RAINSTEEL_CUTLASS, ITEM_WILLOWISP_BOW, ITEM_STAGHORN_BOW, ITEM_SEDGE_RECURVE, ITEM_ACORN_WAND, ITEM_FLINTROOT_STAFF, ITEM_MISTGLASS_CROOK, ITEM_FERNWEAVE_HOOD, ITEM_FERNWEAVE_JACKET, ITEM_FERNWEAVE_LEGGINGS, ITEM_STONEPATCH_COIF, ITEM_STONEPATCH_JACKET, ITEM_STONEPATCH_LEGGINGS, ITEM_RAINTHREAD_HOOD, ITEM_RAINTHREAD_ROBES, ITEM_RAINTHREAD_LEGGINGS,
    ITEM_TYPE_COUNT
};

#include "game_items.h"

static const uint16_t itemAssets[ITEM_TYPE_COUNT] = {
    ASSET_APPLE, ASSET_POTION_HEALTH, ASSET_POTION_STRENGTH, ASSET_SHIELD_WOOD,
    ASSET_SHIELD_IRON, ASSET_SWORD_CHIPPED, ASSET_SWORD_SHORT, ASSET_BOW,
    ASSET_ARROW, ASSET_ARROWS_BUNDLE, ASSET_RUNE_TEAL, ASSET_RUNE_AMBER, ASSET_GOLD_COINS,
    ASSET_FIREWOOD_LOGS, ASSET_CAVE_MUSHROOMS, ASSET_FORAGED_HERBS, ASSET_FLINT_SHARDS,
    ASSET_EQUIP_RARE_MOSSWATCH_FANGBLADE, ASSET_EQUIP_RARE_WAYSTONE_LONGBOW,
    ASSET_EQUIP_RARE_BRAMBLETHORN_STAFF, ASSET_EQUIP_RARE_STONEBLOOM_AXE,
    ASSET_RUNESTONE,
    ASSET_CLOTH_CHEST_1, ASSET_CLOTH_CHEST_2, ASSET_CLOTH_CHEST_3,
    ASSET_CLOTH_PANTS_1, ASSET_CLOTH_PANTS_2, ASSET_CLOTH_PANTS_3,
    ASSET_CHICKEN_FEATHER, ASSET_CHICKEN_HAT, ASSET_CHICKEN_PANTS,
        ASSET_LEATHER_JACKET,
    ASSET_FRONTIER_LOOT_TOAD_SKIN, ASSET_FRONTIER_LOOT_VENOM_BLADDER, ASSET_FRONTIER_LOOT_TAWNY_CAPS, ASSET_FRONTIER_LOOT_FROG_BONE_CHARM, ASSET_FRONTIER_LOOT_RAGGED_SCARF, ASSET_FRONTIER_LOOT_LEATHER_SCRAPS, ASSET_FRONTIER_LOOT_COPPER_RING, ASSET_FRONTIER_LOOT_STOLEN_PURSE, ASSET_FRONTIER_LOOT_RAT_CLAWS, ASSET_FRONTIER_LOOT_COARSE_WHISKERS, ASSET_FRONTIER_LOOT_RUNE_SPLINTER, ASSET_FRONTIER_LOOT_DARK_RESIN,
    ASSET_LEATHER_CAP, ASSET_LEATHER_PANTS,
    ASSET_ITEM_STEEL_SWORD, ASSET_ITEM_REINFORCED_BOW,
    ASSET_ITEM_ELDER_STAFF, ASSET_ITEM_STEEL_SHIELD,
    ASSET_ITEM_KNIGHT_SWORD, ASSET_ITEM_YEW_BOW,
    ASSET_ITEM_TEAL_STAFF, ASSET_ITEM_TOWER_SHIELD,
    ASSET_ITEM_RUNED_SWORD, ASSET_ITEM_WAR_BOW,
    ASSET_ITEM_ARCHMAGE_STAFF, ASSET_ITEM_RUNED_SHIELD,
    ASSET_ITEM_CLUB, ASSET_ITEM_SLING, ASSET_ITEM_CARVED_STAFF, ASSET_ITEM_BARK_BUCKLER,
    ASSET_ITEM_TRAIL_BREAD, ASSET_ITEM_HEARTY_STEW,
    ASSET_ITEM_GREATER_HEALTH_POTION, ASSET_ITEM_FOCUS_TONIC
    ,ASSET_ITEM_QUARRY_HELM, ASSET_ITEM_QUARRY_MAIL, ASSET_ITEM_QUARRY_GREAVES
    ,ASSET_ITEM_RANGER_HOOD, ASSET_ITEM_RUNESTITCHED_HOOD, ASSET_ITEM_IRON_KETTLE_HELM
    ,ASSET_ITEM_BRAMBLE_SPEAR
    ,ASSET_ITEM_OAK_LOG, ASSET_ITEM_MAPLE_LOG, ASSET_ITEM_YEW_LOG
    ,ASSET_ITEM_SCAVENGER_VEST, ASSET_ITEM_TRAILWARDEN_LEGGINGS, ASSET_ITEM_RUNEKEEPER_VESTMENTS
    ,ASSET_LEATHER_CAP, ASSET_CLOTH_CHEST_1, ASSET_CLOTH_PANTS_1, ASSET_ITEM_RANGER_HOOD, ASSET_ITEM_SCAVENGER_VEST, ASSET_ITEM_TRAILWARDEN_LEGGINGS, ASSET_ITEM_RUNESTITCHED_HOOD, ASSET_CLOTH_CHEST_3, ASSET_CLOTH_PANTS_3, ASSET_ITEM_IRON_KETTLE_HELM, ASSET_ITEM_QUARRY_MAIL, ASSET_ITEM_QUARRY_GREAVES, ASSET_ITEM_RANGER_HOOD, ASSET_LEATHER_JACKET, ASSET_ITEM_TRAILWARDEN_LEGGINGS, ASSET_ITEM_STARWOVEN_HOOD, ASSET_ITEM_STARWOVEN_ROBES, ASSET_ITEM_STARWOVEN_LEGGINGS
    ,ASSET_EQUIP_RUSTGUARD_SABRE, ASSET_EQUIP_QUARRY_CLEAVER, ASSET_EQUIP_DAWNSTEEL_LONGSWORD, ASSET_EQUIP_ASH_SHORTBOW, ASSET_EQUIP_HORN_RECURVE, ASSET_EQUIP_MOONSTRING_LONGBOW, ASSET_EQUIP_EMBERWOOD_WAND, ASSET_EQUIP_AMBERFOCUS_STAFF, ASSET_EQUIP_ASTRAL_CROOK
    ,ASSET_EQUIP_TINLEAF_DIRK, ASSET_EQUIP_RIVET_MACE, ASSET_EQUIP_COPPERTHORN_SABRE, ASSET_EQUIP_REEDWHISTLE_BOW, ASSET_EQUIP_BRIARHOOK_BOW, ASSET_EQUIP_FOXTRAIL_RECURVE, ASSET_EQUIP_DEWDROP_WAND, ASSET_EQUIP_CINDERBUD_STAFF, ASSET_EQUIP_GLOWCAP_CROOK, ASSET_ITEM_AMBERGUARD_COIF, ASSET_ITEM_AMBERGUARD_JACKET, ASSET_ITEM_AMBERGUARD_LEGGINGS, ASSET_ITEM_BRIARHIDE_HOOD, ASSET_ITEM_BRIARHIDE_JACKET, ASSET_ITEM_BRIARHIDE_LEGGINGS, ASSET_ITEM_CANDLEGLOW_HOOD, ASSET_ITEM_CANDLEGLOW_ROBES, ASSET_ITEM_CANDLEGLOW_LEGGINGS
    ,ASSET_EQUIP_NEEDLEBARK_KNIFE, ASSET_EQUIP_PEBBLEHEAD_HAMMER, ASSET_EQUIP_RAINSTEEL_CUTLASS, ASSET_EQUIP_WILLOWISP_BOW, ASSET_EQUIP_STAGHORN_BOW, ASSET_EQUIP_SEDGE_RECURVE, ASSET_EQUIP_ACORN_WAND, ASSET_EQUIP_FLINTROOT_STAFF, ASSET_EQUIP_MISTGLASS_CROOK, ASSET_ITEM_FERNWEAVE_HOOD, ASSET_ITEM_FERNWEAVE_JACKET, ASSET_ITEM_FERNWEAVE_LEGGINGS, ASSET_ITEM_STONEPATCH_COIF, ASSET_ITEM_STONEPATCH_JACKET, ASSET_ITEM_STONEPATCH_LEGGINGS, ASSET_ITEM_RAINTHREAD_HOOD, ASSET_ITEM_RAINTHREAD_ROBES, ASSET_ITEM_RAINTHREAD_LEGGINGS
};

static const char *const itemNames[ITEM_TYPE_COUNT] = {
    "an apple", "a health potion", "a strength potion", "a wooden shield",
    "an iron shield", "a chipped sword", "a short sword", "a bow",
    "arrows", "an arrow bundle", "teal runes", "amber runes", "gold coins", "firewood logs", "mushrooms", "woodland herbs", "flint",
    "the Mosswatch Fangblade", "the Waystone Longbow", "the Bramblethorn Staff", "the Stonebloom Axe",
    "runestones",
    "a homespun cloth tunic", "a woven cloth tunic", "an enchanted cloth tunic",
    "homespun cloth pants", "woven cloth pants", "enchanted cloth pants",
    "chicken feathers", "a chicken-feather hat", "chicken-feather pants",
    "a leather jacket",
    "toad skin", "venom bladder", "tawny caps", "frog bone charm", "ragged scarf", "leather scraps", "copper ring", "stolen purse", "rat claws", "coarse whiskers", "rune splinter", "dark resin",
    "a leather cap", "leather pants",
    "a steel sword", "a reinforced bow", "an elder staff", "a steel shield",
    "a knight sword", "a yew bow", "a teal staff", "a tower shield",
    "a runed sword", "a war bow", "an archmage staff", "a runed shield",
    "a wooden club", "a sling", "a carved wooden staff", "a bark buckler",
    "trail bread", "hearty stew", "a greater health potion", "a focus tonic"
    ,"a Quarry Iron helm", "Quarry Iron mail", "Quarry Iron greaves"
    ,"a ranger hood", "a runestitched hood", "an iron kettle helm"
    ,"a bramble spear"
    ,"oak logs", "maple logs", "yew logs"
    ,"a scavenger vest", "trailwarden leggings", "runekeeper vestments"
    ,"Padded Coif", "Padded Vest", "Padded Leggings", "Marsh Hood", "Marsh Jacket", "Marsh Leggings", "Acolyte Hood", "Acolyte Robes", "Acolyte Leggings", "Ironwatch Helm", "Ironwatch Mail", "Ironwatch Greaves", "Dusktracker Hood", "Dusktracker Jacket", "Dusktracker Leggings", "Starwoven Hood", "Starwoven Robes", "Starwoven Leggings"
    ,"Rustguard Sabre", "Quarry Cleaver", "Dawnsteel Longsword", "Ash Shortbow", "Horn Recurve", "Moonstring Longbow", "Emberwood Wand", "Amberfocus Staff", "Astral Crook"
    ,"Tinleaf Dirk", "Rivet Mace", "Copperthorn Sabre", "Reedwhistle Bow", "Briarhook Bow", "Foxtrail Recurve", "Dewdrop Wand", "Cinderbud Staff", "Glowcap Crook", "Amberguard Coif", "Amberguard Jacket", "Amberguard Leggings", "Briarhide Hood", "Briarhide Jacket", "Briarhide Leggings", "Candleglow Hood", "Candleglow Robes", "Candleglow Leggings"
    ,"Needlebark Knife", "Pebblehead Hammer", "Rainsteel Cutlass", "Willowisp Bow", "Staghorn Bow", "Sedge Recurve", "Acorn Wand", "Flintroot Staff", "Mistglass Crook", "Fernweave Hood", "Fernweave Jacket", "Fernweave Leggings", "Stonepatch Coif", "Stonepatch Jacket", "Stonepatch Leggings", "Rainthread Hood", "Rainthread Robes", "Rainthread Leggings"
};

constexpr uint8_t FRONTIER_LOOT_COUNT = 12;
static const uint16_t frontierLootPrices[FRONTIER_LOOT_COUNT] = {
    itemDefinitions[ITEM_TOAD_SKIN].sell, itemDefinitions[ITEM_VENOM_BLADDER].sell,
    itemDefinitions[ITEM_TAWNY_CAPS].sell, itemDefinitions[ITEM_FROG_BONE_CHARM].sell,
    itemDefinitions[ITEM_RAGGED_SCARF].sell, itemDefinitions[ITEM_LEATHER_SCRAPS].sell,
    itemDefinitions[ITEM_COPPER_RING].sell, itemDefinitions[ITEM_STOLEN_PURSE].sell,
    itemDefinitions[ITEM_RAT_CLAWS].sell, itemDefinitions[ITEM_COARSE_WHISKERS].sell,
    itemDefinitions[ITEM_RUNE_SPLINTER].sell, itemDefinitions[ITEM_DARK_RESIN].sell
};
bool isFrontierMaterial(uint8_t type) { return type>=ITEM_TOAD_SKIN && type<=ITEM_DARK_RESIN; }

// Every kill drops an apple; these weight the optional second drop.
// Potions are uncommon; the campfire is the normal recovery loop.

static const char *const skillNames[SKILL_COUNT] = {
    "Attack", "Strength", "Defence", "Ranged", "Magic", "Hitpoints"
};

static const char *const menuItems[] = {
    "Resume", "Skill", "Inventory", "Tilt", "Switch hero", "Test speed", "Brightness", "Inspect", "Return to camp", "Retire hero"
};
constexpr uint8_t menuItemCount = sizeof(menuItems) / sizeof(menuItems[0]);

struct LegacyProgress {
    uint32_t skillXp[SKILL_COUNT];
    uint8_t hp;
    uint8_t style;
    uint8_t apples;
    uint8_t healthPotions;
    uint8_t strengthPotions;
    uint8_t shieldTier;
    uint8_t swordTier;
    uint8_t bowTier;
    uint16_t arrows;
    uint16_t runes;
    uint16_t x;
    uint16_t y;
};

struct V3Progress : LegacyProgress {
    uint32_t gold;
    uint8_t staffTier;
    uint16_t saleCredit;
};

struct V4Progress : V3Progress {
    uint32_t woodcutXp;
    uint16_t logs;
    uint8_t axeTier;
};

struct V5Progress : V4Progress { uint16_t mushrooms; };
// A full word keeps the v6 blob size distinct from v5 for unambiguous migration.
struct V6Progress : V5Progress { uint32_t ladderDiscovered; };
struct V7Progress : V6Progress { uint32_t foragingXp; uint16_t herbs; uint16_t flint; };
struct V8Progress : V7Progress { int16_t chunkX; int16_t chunkY; };
struct V9Progress : V8Progress { uint16_t runestones; };
// Full words keep the v10 blob size distinct from v9 for unambiguous migration.
struct V10Progress : V9Progress { uint32_t clothChestTier; uint32_t clothPantsTier; };
struct V11Progress : V10Progress { uint32_t chickenFeathers; uint32_t chickenHat; uint32_t chickenPants; };
struct V12Progress : V11Progress { uint32_t discoveryFlags; };
struct V13Progress : V12Progress { uint32_t learnedSpells; uint16_t woodlandBalm; uint16_t emberDust; };
struct V14Progress : V13Progress { uint32_t worldTimeMs; uint32_t nightFlags; };
struct V15Progress : V14Progress { uint16_t frontierMaterials[12]; };
struct V16Progress : V15Progress { uint32_t equipmentTierMigration; };
// v17 adds armor tier values without changing the v16 field layout.
using Progress = V16Progress;
// Legacy field names below now hold opaque item selectors; see the catalog.
#include "equipment_catalog.h"
constexpr uint32_t SPELL_MEND = 1, SPELL_FIREBLAST = 2;
constexpr uint32_t DEADFALL_FOUND = 1, DEADFALL_CLEARED = 2, DEADFALL_CLAIMED = 4;
constexpr uint32_t MOSSGATE_REACHED=8, MOSSGATE_INN_WELCOME=16;
constexpr uint32_t NIGHT_TORCH_OWNED = 1;

struct LegacySaveBlob { uint32_t magic; uint16_t version; LegacyProgress progress; };

constexpr uint32_t SAVE_MAGIC = 0x48524f31;
constexpr uint16_t SAVE_VERSION = 20;
constexpr uint32_t CHARACTER_GENERATION = 2;

struct V3SaveBlob { uint32_t magic; uint16_t version; V3Progress progress; };
struct V4SaveBlob { uint32_t magic; uint16_t version; V4Progress progress; };
struct V5SaveBlob { uint32_t magic; uint16_t version; V5Progress progress; };
struct V6SaveBlob { uint32_t magic; uint16_t version; V6Progress progress; };
struct V7SaveBlob { uint32_t magic; uint16_t version; V7Progress progress; };
struct V8SaveBlob { uint32_t magic; uint16_t version; V8Progress progress; };
struct V9SaveBlob { uint32_t magic; uint16_t version; V9Progress progress; };
struct V10SaveBlob { uint32_t magic; uint16_t version; V10Progress progress; };
struct V11SaveBlob { uint32_t magic; uint16_t version; V11Progress progress; };
struct V12SaveBlob { uint32_t magic; uint16_t version; V12Progress progress; };
struct V13SaveBlob { uint32_t magic; uint16_t version; V13Progress progress; };
struct V14SaveBlob { uint32_t magic; uint16_t version; V14Progress progress; };
struct V15SaveBlob { uint32_t magic; uint16_t version; V15Progress progress; };
struct V16SaveBlob { uint32_t magic; uint16_t version; V16Progress progress; };

struct SaveBlob {
    uint32_t magic;
    uint16_t version;
    Progress progress;
};

struct Rat {
    bool alive;
    bool engaged;
    bool walking;
    bool isHumanoid;
    bool isBoss;
    bool isCaveBear;
    bool isRuneKeeper;
    bool isCaveImp;
    bool isChicken;
    bool isRooster; // Transient flock role; never serialized.
    bool isCampWarden;
    bool warned;
    uint8_t hp;
    uint8_t level;
    uint8_t enemyDefinition;
    uint8_t direction;
    float x;
    float y;
    uint32_t respawnAt;
    uint32_t attackAt;
    uint32_t biteAt;
    uint32_t tongueAt, nextTongueAt;
    float tongueTargetX, tongueTargetY;
    bool tongueResolved;
    bool isQuarryBoss; // Transient Old Quarry role; never serialized.
};

struct GroundItem {
    bool active;
    uint8_t type;
    float x;
    float y;
    uint32_t expiresAt;
    uint16_t amount;
    uint32_t retryAfter;
    bool inCave;
    bool persistent;
    int8_t deathSite;
};

constexpr uint8_t DEATH_LOOT_SITE_COUNT = 12;
template<size_t ItemCount>
struct DeathLootSiteState {
    bool active = false;
    int16_t chunkX = 0, chunkY = 0;
    bool inCave = false;
    float x = 0, y = 0;
    uint32_t counts[ItemCount]{};
};
using DeathLootSite = DeathLootSiteState<ITEM_TYPE_COUNT>;
template<size_t ItemCount>
struct DeathLootDisk {
    uint32_t magic = 0x444c4f54;
    uint16_t version = ItemCount==72 ? 3 : ItemCount==73 ? 4 : ItemCount==76 ? 5 : ItemCount==79 ? 6 : ItemCount==97 ? 7 : ItemCount==106 ? 8 : ItemCount==124 ? 9 : 10;
    uint8_t count = DEATH_LOOT_SITE_COUNT;
    uint8_t reserved = 0;
    uint32_t sequence = 0;
    uint32_t checksum = 0;
    DeathLootSiteState<ItemCount> sites[DEATH_LOOT_SITE_COUNT]{};
};
using DeathLootDiskState = DeathLootDisk<ITEM_TYPE_COUNT>;
using V3DeathLootDiskState = DeathLootDisk<72>;
using V4DeathLootDiskState = DeathLootDisk<73>;
using V5DeathLootDiskState = DeathLootDisk<76>;
using V6DeathLootDiskState = DeathLootDisk<79>;
using V7DeathLootDiskState = DeathLootDisk<97>;
DeathLootSite deathLootSites[DEATH_LOOT_SITE_COUNT]{};
uint32_t deathLootSequence = 0;
bool deathLootFault = false;

struct TreeState {
    bool chopped;
    uint8_t hits;
    uint32_t respawnAt;
};

struct MushroomState { bool active; uint32_t respawnAt; };
using ForageState = MushroomState;

struct LegacyBankStore {
    uint32_t magic;
    uint16_t version;
    uint16_t counts[14];
};

struct V2BankStore { uint32_t magic; uint16_t version; uint32_t counts[14]; };
struct V3BankStore { uint32_t magic; uint16_t version; uint32_t counts[15]; };
struct V4BankStore { uint32_t magic; uint16_t version; uint32_t counts[17]; };
struct V5BankStore { uint32_t magic; uint16_t version; uint32_t counts[21]; };
struct V6BankStore { uint32_t magic; uint16_t version; uint32_t counts[22]; };
struct V7BankStore { uint32_t magic; uint16_t version; uint32_t counts[28]; };
struct V8BankStore { uint32_t magic; uint16_t version; uint32_t counts[31]; };
struct V9BankStore { uint32_t magic; uint16_t version; uint32_t counts[32]; };
struct V10BankStore { uint32_t magic; uint16_t version; uint32_t counts[44]; };
struct V11BankStore { uint32_t magic; uint16_t version; uint32_t counts[46]; };
struct V12BankStore { uint32_t magic; uint16_t version; uint32_t counts[50]; };
struct V13BankStore { uint32_t magic; uint16_t version; uint32_t counts[58]; };
struct V14BankStore { uint32_t magic; uint16_t version; uint32_t counts[66]; };

struct V16BankStore { uint32_t magic; uint16_t version; uint32_t counts[72]; };
struct V17BankStore { uint32_t magic; uint16_t version; uint32_t counts[73]; };
struct V18BankStore { uint32_t magic; uint16_t version; uint32_t counts[76]; };
struct V19BankStore { uint32_t magic; uint16_t version; uint32_t counts[79]; };
struct V20BankStore { uint32_t magic; uint16_t version; uint32_t counts[97]; };

struct BankStore {
    uint32_t magic;
    uint16_t version;
    uint32_t counts[ITEM_TYPE_COUNT];
};
constexpr uint8_t HERO_BANK_COUNT = 4;
template<size_t ItemCount>
struct HeroBankStorage {
    uint32_t counts[ItemCount]{};
    uint16_t saleCredit = 0;
};
using HeroBankState = HeroBankStorage<ITEM_TYPE_COUNT>;
template<size_t ItemCount>
struct HeroBankDisk {
    uint32_t magic = 0x48424e4b;
    uint16_t version = ItemCount==72 ? 2 : ItemCount==73 ? 3 : ItemCount==76 ? 4 : ItemCount==79 ? 5 : ItemCount==97 ? 6 : ItemCount==106 ? 7 : ItemCount==124 ? 8 : 9;
    uint8_t count = HERO_BANK_COUNT;
    uint8_t reserved = 0;
    HeroBankStorage<ItemCount> heroes[HERO_BANK_COUNT]{};
};
using HeroBankDiskState = HeroBankDisk<ITEM_TYPE_COUNT>;
using V2HeroBankDiskState = HeroBankDisk<72>;
using V3HeroBankDiskState = HeroBankDisk<73>;
using V4HeroBankDiskState = HeroBankDisk<76>;
using V5HeroBankDiskState = HeroBankDisk<79>;
using V6HeroBankDiskState = HeroBankDisk<97>;
HeroBankState heroBanks[HERO_BANK_COUNT]{};

static const uint8_t bankItemTypes[] = {
    ITEM_APPLE, ITEM_HEALTH_POTION, ITEM_STRENGTH_POTION,
    ITEM_ARROW, ITEM_TEAL_RUNE, ITEM_LOG,
    ITEM_CAVE_MUSHROOM,
    ITEM_FORAGED_HERBS, ITEM_FLINT,
    ITEM_WOOD_SHIELD, ITEM_IRON_SHIELD, ITEM_CHIPPED_SWORD, ITEM_SHORT_SWORD, ITEM_BOW,
    ITEM_MOSSWATCH_FANGBLADE, ITEM_WAYSTONE_LONGBOW,
    ITEM_BRAMBLETHORN_STAFF, ITEM_STONEBLOOM_AXE, ITEM_RUNESTONE,
    ITEM_CLOTH_CHEST_1, ITEM_CLOTH_CHEST_2, ITEM_CLOTH_CHEST_3,
    ITEM_CLOTH_PANTS_1, ITEM_CLOTH_PANTS_2, ITEM_CLOTH_PANTS_3,
    ITEM_CHICKEN_FEATHER, ITEM_CHICKEN_HAT, ITEM_CHICKEN_PANTS,
    ITEM_LEATHER_JACKET,
    ITEM_TOAD_SKIN, ITEM_VENOM_BLADDER, ITEM_TAWNY_CAPS, ITEM_FROG_BONE_CHARM, ITEM_RAGGED_SCARF, ITEM_LEATHER_SCRAPS, ITEM_COPPER_RING, ITEM_STOLEN_PURSE, ITEM_RAT_CLAWS, ITEM_COARSE_WHISKERS, ITEM_RUNE_SPLINTER, ITEM_DARK_RESIN,
    ITEM_LEATHER_CAP, ITEM_LEATHER_PANTS
    ,ITEM_STEEL_SWORD, ITEM_REINFORCED_BOW, ITEM_ELDER_STAFF, ITEM_STEEL_SHIELD,
    ITEM_KNIGHT_SWORD, ITEM_YEW_BOW, ITEM_TEAL_STAFF, ITEM_TOWER_SHIELD,
    ITEM_RUNED_SWORD, ITEM_WAR_BOW, ITEM_ARCHMAGE_STAFF, ITEM_RUNED_SHIELD
    ,ITEM_WOOD_CLUB, ITEM_SLING, ITEM_CARVED_STAFF, ITEM_BARK_BUCKLER
    ,ITEM_TRAIL_BREAD, ITEM_HEARTY_STEW, ITEM_GREATER_HEALTH_POTION, ITEM_FOCUS_TONIC
    ,ITEM_QUARRY_HELM, ITEM_QUARRY_MAIL, ITEM_QUARRY_GREAVES
    ,ITEM_RANGER_HOOD, ITEM_RUNESTITCHED_HOOD, ITEM_IRON_KETTLE_HELM, ITEM_BRAMBLE_SPEAR
    ,ITEM_OAK_LOG, ITEM_MAPLE_LOG, ITEM_YEW_LOG
    ,ITEM_SCAVENGER_VEST, ITEM_TRAILWARDEN_LEGGINGS, ITEM_RUNEKEEPER_VESTMENTS
    ,ITEM_PADDED_COIF, ITEM_PADDED_VEST, ITEM_PADDED_LEGGINGS, ITEM_MARSH_HOOD, ITEM_MARSH_JACKET, ITEM_MARSH_LEGGINGS, ITEM_ACOLYTE_HOOD, ITEM_ACOLYTE_ROBES, ITEM_ACOLYTE_LEGGINGS, ITEM_IRONWATCH_HELM, ITEM_IRONWATCH_MAIL, ITEM_IRONWATCH_GREAVES, ITEM_DUSKTRACKER_HOOD, ITEM_DUSKTRACKER_JACKET, ITEM_DUSKTRACKER_LEGGINGS, ITEM_STARWOVEN_HOOD, ITEM_STARWOVEN_ROBES, ITEM_STARWOVEN_LEGGINGS
    ,ITEM_RUSTGUARD_SABRE, ITEM_QUARRY_CLEAVER, ITEM_DAWNSTEEL_LONGSWORD, ITEM_ASH_SHORTBOW, ITEM_HORN_RECURVE, ITEM_MOONSTRING_LONGBOW, ITEM_EMBERWOOD_WAND, ITEM_AMBERFOCUS_STAFF, ITEM_ASTRAL_CROOK
    ,ITEM_TINLEAF_DIRK, ITEM_RIVET_MACE, ITEM_COPPERTHORN_SABRE, ITEM_REEDWHISTLE_BOW, ITEM_BRIARHOOK_BOW, ITEM_FOXTRAIL_RECURVE, ITEM_DEWDROP_WAND, ITEM_CINDERBUD_STAFF, ITEM_GLOWCAP_CROOK, ITEM_AMBERGUARD_COIF, ITEM_AMBERGUARD_JACKET, ITEM_AMBERGUARD_LEGGINGS, ITEM_BRIARHIDE_HOOD, ITEM_BRIARHIDE_JACKET, ITEM_BRIARHIDE_LEGGINGS, ITEM_CANDLEGLOW_HOOD, ITEM_CANDLEGLOW_ROBES, ITEM_CANDLEGLOW_LEGGINGS
    ,ITEM_NEEDLEBARK_KNIFE, ITEM_PEBBLEHEAD_HAMMER, ITEM_RAINSTEEL_CUTLASS, ITEM_WILLOWISP_BOW, ITEM_STAGHORN_BOW, ITEM_SEDGE_RECURVE, ITEM_ACORN_WAND, ITEM_FLINTROOT_STAFF, ITEM_MISTGLASS_CROOK, ITEM_FERNWEAVE_HOOD, ITEM_FERNWEAVE_JACKET, ITEM_FERNWEAVE_LEGGINGS, ITEM_STONEPATCH_COIF, ITEM_STONEPATCH_JACKET, ITEM_STONEPATCH_LEGGINGS, ITEM_RAINTHREAD_HOOD, ITEM_RAINTHREAD_ROBES, ITEM_RAINTHREAD_LEGGINGS
};
constexpr uint8_t BANK_ITEM_TYPE_COUNT = sizeof(bankItemTypes) / sizeof(bankItemTypes[0]);

enum TreeTier : uint8_t { TREE_NONE, TREE_NORMAL, TREE_OAK, TREE_MAPLE, TREE_YEW };

struct TreeTierInfo {
    const char *name;
    uint8_t requiredLevel;
    uint8_t baseHits;
    uint8_t logs;
    uint16_t xpPerLog;
    uint16_t stumpAsset;
};

static const TreeTierInfo treeTierInfo[] = {
    {"", 99, 0, 0, 0, ASSET_STUMP},
    {"normal tree", 1, 3, 2, 25, ASSET_STUMP_NORMAL},
    {"oak", 15, 5, 3, 38, ASSET_STUMP_OAK},
    {"maple", 45, 7, 4, 100, ASSET_STUMP_MAPLE},
    {"yew", 60, 10, 5, 175, ASSET_STUMP_YEW}
};

constexpr uint16_t MAX_GROUND_ITEMS = 320;

enum DrawKind : uint8_t { DRAW_PROP, DRAW_BANK, DRAW_CRAFTING, DRAW_CAVE_ENTRY, DRAW_ITEM, DRAW_RAT, DRAW_DISCOVERY, DRAW_WIZARD, DRAW_RESIDENT, DRAW_SETTLEMENT_NPC, DRAW_KEEPER, DRAW_HERO };

struct DrawItem {
    int16_t footY;
    uint8_t kind;
    uint16_t index;
};

Progress progress;
AccountProgress accountProgress;
GatherVisual gatherVisual;
ActionEffect actionEffects[4]{};
TreeFallVisual treeFallVisual;

struct SpellRuntime {
    uint32_t mendReady = 0, fireReady = 0, healUntil = 0;
    bool burning = false;
    float x = 0, y = 0;
    uint32_t started = 0;
    uint8_t ticks = 0;
};
SpellRuntime spellRuntime;
SpellCastVisual spellCast;
uint32_t wizardTradeAt = 0;
int wizardTreeIndex();
constexpr uint8_t MOSSGATE_RESIDENT_COUNT = sizeof(mossgateResidents) / sizeof(mossgateResidents[0]);
struct MossgateResidentRuntime {
    float x=0, y=0;
    uint32_t pauseUntil=0, blockedSince=0;
    uint8_t waypoint=0, direction=2;
    bool initialized=false, walking=false;
};
MossgateResidentRuntime mossgateResidentRuntime[MOSSGATE_RESIDENT_COUNT] = {};
constexpr float MOSSGATE_RESIDENT_SPEED = gameRules::MOSSGATE_RESIDENT_SPEED;
void clearGatherVisuals() { for (auto &effect : actionEffects) effect = {}; gatherVisual = {}; treeFallVisual = {}; spellRuntime.burning = false; spellRuntime.healUntil = 0; spellCast = {}; }

bool hasForemanAxe() { return accountProgress.unlocks & ACCOUNT_FOREMAN_AXE; }

bool saveAccountProgress() {
    return storage.putBytes("account", &accountProgress, sizeof(accountProgress)) == sizeof(accountProgress);
}

bool loadAccountProgress() {
    AccountProgress saved;
    accountProgress = {};
    if (!storage.isKey("account")) return true;
    if (storage.getBytesLength("account") == sizeof(saved)
        && storage.getBytes("account", &saved, sizeof(saved)) == sizeof(saved)
        && saved.magic == ACCOUNT_MAGIC && saved.version == ACCOUNT_VERSION) {
        accountProgress = saved;
        accountProgress.unlocks &= ACCOUNT_FOREMAN_AXE;
        return true;
    }
    return false;
}

void materializeDeathLootSites();
void saveDeathLootSites();
template<size_t N>
uint32_t checksumDeathLoot(const DeathLootDisk<N> &state) {
    uint32_t checksum = 2166136261u;
    const uint8_t *bytes = reinterpret_cast<const uint8_t*>(&state.sites);
    for (size_t index = 0; index < sizeof(state.sites); ++index)
        checksum = (checksum ^ bytes[index]) * 16777619u;
    return checksum;
}
bool loadDeathLootFile(const char *path, DeathLootDiskState &state) {
#ifdef CARDPUTER_HOLLOWROAD
    File file = SD.open(path, FILE_READ);
    size_t read=file && file.size()==sizeof(state) ? file.read(reinterpret_cast<uint8_t*>(&state),sizeof(state)) : 0;
    file.close();
    bool ok=read==sizeof(state);
    return ok && state.magic == 0x444c4f54 && state.version == 10
        && state.count == DEATH_LOOT_SITE_COUNT && state.checksum == checksumDeathLoot(state);
#else
    (void)path; (void)state;
    return false;
#endif
}
bool clearCharacterPreferences() {
    // Never erase the account key: a reset interrupted by power loss must
    // still leave the soulbound unlock intact.
    bool success=true;
    for (const char *key : {"save","bank","banks","packed","bankcredit","activity","generation",
                            "heroes","roster","hero0","hero1","hero2","hero3","deathloot",
                            "h0a","h0b","h1a","h1b","h2a","h2b","h3a","h3b",
                            "bankcommit","b0a","b0b","b1a","b1b","b2a","b2b","b3a","b3b"})
        if (storage.isKey(key) && !storage.remove(key)) success=false;
    return success;
}
constexpr uint8_t CHICKEN_START = ENCOUNTER_COUNT;
constexpr uint8_t SURFACE_ENEMY_COUNT = CHICKEN_START + CHICKEN_COUNT;
constexpr uint8_t CAVE_IMP_START = SURFACE_ENEMY_COUNT;
constexpr uint8_t CAVE_BEAR_INDEX = CAVE_IMP_START + CAVE_IMP_COUNT;
constexpr uint8_t ENEMY_COUNT = CAVE_BEAR_INDEX + 1;
constexpr uint8_t CHUNK_RUNTIME_CACHE_SIZE = 8;
struct ChunkRuntimeSnapshot {
    bool used;
    int16_t chunkX;
    int16_t chunkY;
    uint32_t lastVisited;
    TreeState trees[WORLD_PROP_COUNT];
    ForageState forage[WORLD_PROP_COUNT];
    uint8_t runestoneHits[WORLD_PROP_COUNT];
    Rat enemies[ENEMY_COUNT];
    GroundItem groundItems[MAX_GROUND_ITEMS];
    uint32_t campfireBurnUntil;
};
Rat rats[ENEMY_COUNT];
GroundItem groundItems[MAX_GROUND_ITEMS];
TreeState treeStates[WORLD_PROP_COUNT];
#ifdef CARDPUTER_HOLLOWROAD
ChunkRuntimeSnapshot chunkRuntimeCache[1] = {};
ChunkCacheIndex<CHUNK_RUNTIME_CACHE_SIZE> chunkCacheIndex;
bool chunkCacheFault = false;
#else
ChunkRuntimeSnapshot chunkRuntimeCache[CHUNK_RUNTIME_CACHE_SIZE] = {};
#endif
uint32_t chunkRuntimeClock = 0;
DrawItem drawList[WORLD_PROP_COUNT + MAX_BANK_CHEST_COUNT + MAX_GROUND_ITEMS + SURFACE_ENEMY_COUNT + 16];
MushroomState caveMushrooms[CAVE_MUSHROOM_COUNT];
ForageState caveFlint[CAVE_FLINT_COUNT];
ForageState forageStates[WORLD_PROP_COUNT];
uint8_t runestoneHits[WORLD_PROP_COUNT] = {};
BankStore bankStore = {};
uint16_t packedEquipment[ITEM_TYPE_COUNT] = {};
uint16_t bankSaleCredit = 0;
uint32_t nextActivityReviewAt = 0;
uint32_t suggestionUntil = 0;
uint32_t nextBankVisitAt = 0;
ChallengeDrive challengeDrive;
uint32_t xpTable[100];
uint16_t swappedPalette[64];
uint16_t darkEnemyPalette[64];
uint16_t runeEnemyPalette[64];
uint16_t stalkerEnemyPalette[64];
uint16_t *pixels = nullptr;
int pixelStride = SCREEN_W;
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
bool cardputerFullColor = false;
#endif
uint8_t gameColor332(uint16_t swapped) {
    return (((swapped >> 5) & 7) << 5) | ((swapped & 7) << 2) | ((swapped >> 11) & 3);
}

void writeGamePixel(size_t index, uint16_t swapped) {
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
    if (cardputerFullColor) pixels[index] = swapped;
    else reinterpret_cast<uint8_t*>(pixels)[index] = gameColor332(swapped);
#else
    pixels[index] = swapped;
#endif
}

uint16_t readGamePixel(size_t index) {
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
    if (cardputerFullColor) return pixels[index];
    lgfx::rgb565_t color;
    color = lgfx::rgb332_t(reinterpret_cast<uint8_t*>(pixels)[index]);
    return (color.raw << 8) | (color.raw >> 8);
#else
    return pixels[index];
#endif
}
#ifdef CARDPUTER_HOLLOWROAD
bool cardputerGameVisible = false;
struct CardputerGameKeys {
    bool up = false, down = false, left = false, right = false;
    bool enter = false, back = false, space = false;
};
CardputerGameKeys cardputerGameKeys;
enum class InteractionPanel : uint8_t { NONE, SHOP, BUY, BANK };
InteractionPanel interactionPanel=InteractionPanel::NONE;
uint8_t interactionSelection=0;
char interactionStatus[39]="";
bool manualInnRest=false,retireConfirmSelected=false;
#endif
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
bool cardputerGameReady = false;

bool hollowRoadAttachFrame() {
    frame.setPsram(false);
    cardputerFullColor = true;
    frame.setColorDepth(16);
    if (!frame.createSprite(SCREEN_W, SCREEN_H)) {
        cardputerFullColor = false;
        frame.setColorDepth(8);
        if (!frame.createSprite(SCREEN_W, SCREEN_H)) return false;
    }
    frame.setTextSize(1);
    frame.setTextWrap(false);
    pixels = static_cast<uint16_t *>(frame.getBuffer());
    pixelStride = cardputerFullColor ? frame.bufferLength() / (SCREEN_H * sizeof(uint16_t))
                                    : frame.bufferLength() / SCREEN_H;
    return pixels != nullptr;
}

void hollowRoadDetachFrame() {
    frame.deleteSprite();
    pixels = nullptr;
}

bool hollowRoadReady() { return cardputerGameReady; }
#endif

float px = WORLD_SPAWN_X;
float py = WORLD_SPAWN_Y;
float zeroX = 0;
float zeroY = 0;
float filteredX = 0;
float filteredY = 0;
bool insideShop = false;
bool insideTownBank=false, townBankAutomatic=false, townBankVisitComplete=false;
float bankExteriorX=0,bankExteriorY=0;
bool insideCave = false;
bool caveEnteredFromQuarry = false;
bool seekingCave = false;
bool seekingShop = false;
bool seekingBank = false;
bool seekingCampfireFuel = false;
bool clearingJunk = false;
bool bankCouldNotUnload = false;
bool bankOpen = false;
bool inventoryOpen = false;
bool automaticBanking = false;
bool seekingCraft = false;
uint8_t activeBankChest = 0;
uint8_t inventorySelection = 0;
uint8_t bankSelection = 0;
uint32_t bankOpenedAt = 0;
uint32_t bankChestOpenUntil = 0;
uint32_t craftingUntil = 0;
uint32_t shopEnteredAt = 0;
uint32_t nextShopVisitAt = 0;
uint32_t caveBearRollAt = 0;
uint32_t nextCaveVisitAt = 0;
uint32_t nextTradeAt = 0;
uint32_t tradeVisualUntil = 0;
uint16_t tradeVisualAsset = ASSET_GOLD_COINS;
bool tradeVisualToHero = false;
char shopStatus[48] = "Walk to the counter";
bool menu = false;
bool manualControl = false;
bool skillsOpen = false;
uint8_t skillsSelection = 0;
bool confirmRetire = false;
bool tiltEnabled = false;
constexpr bool TILT_AXES_SWAPPED = true;
constexpr bool TILT_REVERSE_X = false;
constexpr bool TILT_REVERSE_Y = false;
bool walking = false;
bool resting = false;
bool saveDirty = false;
bool saveSoon = false;
bool hasRendered = false;
uint8_t selection = 0;
uint8_t direction = 2;
uint8_t brightness = 140;
#ifndef HOLLOWROAD_BOOT_SPEED
#define HOLLOWROAD_BOOT_SPEED 1
#endif
static_assert(HOLLOWROAD_BOOT_SPEED==1 || HOLLOWROAD_BOOT_SPEED==10 || HOLLOWROAD_BOOT_SPEED==20,"Unsupported boot speed");
uint8_t testSpeed = HOLLOWROAD_BOOT_SPEED;
uint32_t gameClock = 0;
uint8_t effectStyle = STYLE_MELEE;
uint8_t effectRat = 0;
uint32_t lastTick = 0;
uint32_t messageUntil = 0;
uint32_t messageVersion = 0;
uint32_t playerAttackAt = 0;
uint32_t playerAttackStartedAt = 0;
uint32_t nextChopAt = 0;
uint32_t chopSwingUntil = 0;
uint32_t campfireBurnUntil = 0;
int16_t chopTarget = -1;
int16_t forageTarget = -1;
int16_t runestoneTarget = -1;
int16_t rejectedForageTarget = -1;
uint32_t forageTargetRetryAt = 0;
uint32_t runestoneBlastUntil = 0;
float runestoneBlastX = 0, runestoneBlastY = 0;
uint32_t lastRegenAt = 0;
uint32_t nextEatAt = 0;
uint32_t invulnerableUntil = 0;
uint32_t playerEffectUntil = 0;
uint32_t ratEffectUntil = 0;
uint32_t strengthUntil = 0, focusUntil = 0;
uint32_t lastSaveAt = 0;
uint32_t lastCheckpointWallAt = 0;
uint32_t lastSignature = 0;
float lastAutoGoalX = -1;
float lastAutoGoalY = -1;
float lastAutoDistance = 1e9f;
float autoGoalTravelled = 0;
uint32_t autoGoalCheckedAt = 0;
const char *message = "";
char messageBuffer[80] = "";

constexpr uint8_t HERO_COUNT = 4;
static_assert(HERO_BANK_COUNT == HERO_COUNT, "bank count must match roster");
template<size_t ItemCount>
struct HeroRuntimeState {
    char name[16] = "Wanderer";
    bool alive = true;
    Progress progress{};
    uint16_t packed[ItemCount]{};
    PreferredSkill preferred = PREFER_ATTACK;
    ChallengeDrive challenge{};
    float x = WORLD_SPAWN_X, y = WORLD_SPAWN_Y;
    uint8_t direction = 2;
    bool walking = false, resting = false, insideShop = false;
    bool insideTownBank = false, insideCave = false, caveEnteredFromQuarry = false;
    bool seekingCave = false, seekingShop = false, seekingBank = false;
    bool seekingCampfireFuel = false, seekingCraft = false;
    int16_t chopTarget = -1, forageTarget = -1, runestoneTarget = -1;
    int16_t rejectedForageTarget = -1;
    uint32_t nextActivityReviewAt = 0, suggestionUntil = 0, nextBankVisitAt = 0;
    uint32_t playerAttackAt = 0, playerAttackStartedAt = 0, nextChopAt = 0;
    uint32_t chopSwingUntil = 0, forageTargetRetryAt = 0;
    uint32_t lastRegenAt = 0, nextEatAt = 0, invulnerableUntil = 0;
    uint32_t strengthUntil = 0, focusUntil = 0, runestoneBlastUntil = 0;
    float runestoneBlastX = 0, runestoneBlastY = 0;
    float lastAutoGoalX = -1, lastAutoGoalY = -1, lastAutoDistance = 1e9f;
    float autoGoalTravelled = 0;
    uint32_t autoGoalCheckedAt = 0;
    SpellRuntime spellRuntime{};
    SpellCastVisual spellCast{};
    bool saveDirty = false, saveSoon = false;
    uint32_t lives = 1;
};
using HeroRuntime = HeroRuntimeState<ITEM_TYPE_COUNT>;
using V2HeroRuntime = HeroRuntimeState<66>;
HeroRuntime heroes[HERO_COUNT]{};
// Transient focus, cleared when selecting a surface map; never saved.
struct CombatFocus { int8_t target = -1; bool cave = false; };
CombatFocus combatFocus[HERO_COUNT]{};
BowVisual bowVisuals[HERO_COUNT]{};
uint32_t spearThrustAt[HERO_COUNT]{};
ShopVisit shopVisits[HERO_COUNT]{};
uint8_t activeHero = 0, runtimeHero = 0;
uint32_t mossgateInnStartedAt[HERO_COUNT]{};
bool mossgateInnSleeping[HERO_COUNT]{};
// Saved uptime deadlines are valid only for choices made during this boot.
bool skillSuggestionActive[HERO_COUNT]{};
uint8_t innHandoffHero = HERO_COUNT;
// Manual mode only ever applies to the player-controlled hero, never background heroes.
bool heroManual() {
#ifdef CARDPUTER_HOLLOWROAD
    return (manualControl || interactionPanel!=InteractionPanel::NONE) && runtimeHero==activeHero;
#else
    return manualControl && runtimeHero==activeHero;
#endif
}
uint32_t sharedWorldTimeMs = 0;
uint32_t sharedDiscoveryFlags = 0;
static const char* heroNames[] = {
    "Ash", "Briar", "Cora", "Dane", "Elin", "Fenn", "Garrick", "Hollis",
    "Iris", "Jory", "Kestrel", "Lark", "Mara", "Nell", "Orin", "Pell",
    "Rowan", "Sable", "Tamsin", "Vera", "Wren", "Yara"
};

void randomizeHeroName(HeroRuntime& hero) {
    snprintf(hero.name, sizeof(hero.name), "%s", heroNames[random(sizeof(heroNames) / sizeof(heroNames[0]))]);
    for (uint8_t i = 0; i < HERO_COUNT; ++i) {
        if (&heroes[i] != &hero && !strcmp(heroes[i].name, hero.name)) {
            snprintf(hero.name, sizeof(hero.name), "%s II", heroNames[random(sizeof(heroNames) / sizeof(heroNames[0]))]);
            break;
        }
    }
}

void restoreHero(const HeroRuntime& hero);
void captureHeroBank(uint8_t index);
void restoreHeroBank(uint8_t index);

void captureHero(HeroRuntime& hero) {
    hero.progress = progress;
    memcpy(hero.packed, packedEquipment, sizeof(hero.packed));
    hero.preferred = preferredSkill;
    hero.challenge = challengeDrive;
    hero.x = px; hero.y = py; hero.direction = direction;
    hero.walking = walking; hero.resting = resting;
    hero.insideShop = insideShop; hero.insideTownBank = insideTownBank;
    hero.insideCave = insideCave; hero.caveEnteredFromQuarry = caveEnteredFromQuarry;
    hero.seekingCave = seekingCave; hero.seekingShop = seekingShop; hero.seekingBank = seekingBank;
    hero.seekingCampfireFuel = seekingCampfireFuel; hero.seekingCraft = seekingCraft;
    hero.chopTarget = chopTarget; hero.forageTarget = forageTarget;
    hero.runestoneTarget = runestoneTarget; hero.rejectedForageTarget = rejectedForageTarget;
    hero.nextActivityReviewAt = nextActivityReviewAt; hero.suggestionUntil = suggestionUntil;
    hero.nextBankVisitAt = nextBankVisitAt; hero.playerAttackAt = playerAttackAt;
    hero.playerAttackStartedAt = playerAttackStartedAt; hero.nextChopAt = nextChopAt;
    hero.chopSwingUntil = chopSwingUntil; hero.forageTargetRetryAt = forageTargetRetryAt;
    hero.lastRegenAt = lastRegenAt; hero.nextEatAt = nextEatAt;
    hero.invulnerableUntil = invulnerableUntil; hero.strengthUntil = strengthUntil;
    hero.focusUntil = focusUntil; hero.runestoneBlastUntil = runestoneBlastUntil;
    hero.runestoneBlastX = runestoneBlastX; hero.runestoneBlastY = runestoneBlastY;
    hero.lastAutoGoalX = lastAutoGoalX; hero.lastAutoGoalY = lastAutoGoalY;
    hero.lastAutoDistance = lastAutoDistance; hero.autoGoalTravelled = autoGoalTravelled;
    hero.autoGoalCheckedAt = autoGoalCheckedAt; hero.spellRuntime = spellRuntime;
    hero.spellCast = spellCast; hero.saveDirty = saveDirty; hero.saveSoon = saveSoon;
    sharedWorldTimeMs = progress.worldTimeMs;
    sharedDiscoveryFlags |= progress.discoveryFlags;
}

// Roster v2 used the original 66-item packed inventory in every hero record.
struct V2HeroDiskState {
    uint32_t magic = 0x4832504c;
    uint16_t version = 2;
    uint8_t active = 0;
    uint8_t count = HERO_COUNT;
    V2HeroRuntime heroes[HERO_COUNT]{};
};

template<size_t N>
HeroRuntime migrateV2Hero(const HeroRuntimeState<N> &old) {
    HeroRuntime hero;
    memcpy(hero.name, old.name, sizeof(hero.name));
    memcpy(hero.packed, old.packed, sizeof(old.packed));
    hero.alive = old.alive;
    hero.progress = old.progress;
    hero.preferred = old.preferred;
    hero.challenge = old.challenge;
    hero.x = old.x;
    hero.y = old.y;
    hero.direction = old.direction;
    hero.walking = old.walking;
    hero.resting = old.resting;
    hero.insideShop = old.insideShop;
    hero.insideTownBank = old.insideTownBank;
    hero.insideCave = old.insideCave;
    hero.caveEnteredFromQuarry = old.caveEnteredFromQuarry;
    hero.seekingCave = old.seekingCave;
    hero.seekingShop = old.seekingShop;
    hero.seekingBank = old.seekingBank;
    hero.seekingCampfireFuel = old.seekingCampfireFuel;
    hero.seekingCraft = old.seekingCraft;
    hero.chopTarget = old.chopTarget;
    hero.forageTarget = old.forageTarget;
    hero.runestoneTarget = old.runestoneTarget;
    hero.rejectedForageTarget = old.rejectedForageTarget;
    hero.nextActivityReviewAt = old.nextActivityReviewAt;
    hero.suggestionUntil = old.suggestionUntil;
    hero.nextBankVisitAt = old.nextBankVisitAt;
    hero.playerAttackAt = old.playerAttackAt;
    hero.playerAttackStartedAt = old.playerAttackStartedAt;
    hero.nextChopAt = old.nextChopAt;
    hero.chopSwingUntil = old.chopSwingUntil;
    hero.forageTargetRetryAt = old.forageTargetRetryAt;
    hero.lastRegenAt = old.lastRegenAt;
    hero.nextEatAt = old.nextEatAt;
    hero.invulnerableUntil = old.invulnerableUntil;
    hero.strengthUntil = old.strengthUntil;
    hero.focusUntil = old.focusUntil;
    hero.runestoneBlastUntil = old.runestoneBlastUntil;
    hero.runestoneBlastX = old.runestoneBlastX;
    hero.runestoneBlastY = old.runestoneBlastY;
    hero.lastAutoGoalX = old.lastAutoGoalX;
    hero.lastAutoGoalY = old.lastAutoGoalY;
    hero.lastAutoDistance = old.lastAutoDistance;
    hero.autoGoalTravelled = old.autoGoalTravelled;
    hero.autoGoalCheckedAt = old.autoGoalCheckedAt;
    hero.spellRuntime = old.spellRuntime;
    hero.spellCast = old.spellCast;
    hero.saveDirty = old.saveDirty;
    hero.saveSoon = old.saveSoon;
    hero.lives = old.lives;
    return hero;
}

template<size_t ItemCount>
struct HeroDiskStorage {
    uint32_t magic = 0x4832504c;
    uint16_t version = ItemCount==72 ? 4 : ItemCount==73 ? 5 : ItemCount==76 ? 6 : ItemCount==79 ? 7 : ItemCount==97 ? 8 : 9;
    uint8_t active = 0;
    uint8_t count = HERO_COUNT;
    HeroRuntimeState<ItemCount> heroes[HERO_COUNT]{};
};
using HeroDiskState = HeroDiskStorage<ITEM_TYPE_COUNT>;
using V4HeroDiskState = HeroDiskStorage<72>;
using V5HeroDiskState = HeroDiskStorage<73>;
using V6HeroDiskState = HeroDiskStorage<76>;
using V7HeroDiskState = HeroDiskStorage<79>;
using V8HeroDiskState = HeroDiskStorage<97>;

struct HeroRosterHeader {
    uint32_t magic = 0x48325248;
    uint16_t version = 10;
    uint8_t active = 0;
    uint8_t count = HERO_COUNT;
    uint32_t generation = 0;
    uint32_t checksum = 0;
};
struct V1HeroRosterHeader {
    uint32_t magic = 0x48325248;
    uint16_t version = 1;
    uint8_t active = 0;
    uint8_t count = HERO_COUNT;
};
template<size_t ItemCount>
struct HeroDiskRecord {
    uint32_t magic = 0x4845524f;
    uint16_t version = ItemCount==72 ? 2 : ItemCount==73 ? 3 : ItemCount==76 ? 4 : ItemCount==79 ? 5 : ItemCount==97 ? 6 : ItemCount==106 ? 7 : ItemCount==124 ? 8 : 9;
    uint8_t index = 0;
    uint8_t reserved = 0;
    uint32_t generation = 0;
    uint32_t checksum = 0;
    HeroRuntimeState<ItemCount> hero{};
};
using HeroRecord = HeroDiskRecord<ITEM_TYPE_COUNT>;
using V2HeroRecord = HeroDiskRecord<72>;
using V3HeroRecord = HeroDiskRecord<73>;
using V4HeroRecord = HeroDiskRecord<76>;
using V5HeroRecord = HeroDiskRecord<79>;
using V6HeroRecord = HeroDiskRecord<97>;

const char *heroStorageKey(uint8_t index) {
    static const char *keys[HERO_COUNT] = {"hero0", "hero1", "hero2", "hero3"};
    return index < HERO_COUNT ? keys[index] : nullptr;
}
const char *heroSlotKey(uint8_t index, uint8_t slot) {
    static const char *keys[HERO_COUNT][2] = {{"h0a","h0b"},{"h1a","h1b"},{"h2a","h2b"},{"h3a","h3b"}};
    return index < HERO_COUNT && slot < 2 ? keys[index][slot] : nullptr;
}
template<size_t N>
uint32_t checksumHero(const HeroRuntimeState<N> &hero) {
    uint32_t checksum = 2166136261u;
    const uint8_t *bytes = reinterpret_cast<const uint8_t*>(&hero);
    for (size_t index = 0; index < sizeof(hero); ++index)
        checksum = (checksum ^ bytes[index]) * 16777619u;
    return checksum;
}
uint32_t checksumRosterHeader(const HeroRosterHeader &header) {
    return header.magic ^ header.version ^ header.active ^ header.count ^ header.generation ^ 0x9e3779b9u;
}
bool validHeroRecord(const HeroRecord &record, uint8_t index, uint32_t generation) {
    return record.magic == 0x4845524f && record.version == 9 && record.index == index
        && record.generation == generation && record.checksum == checksumHero(record.hero);
}
bool loadCurrentHeroRecord(uint8_t index, uint32_t generation, HeroRuntime &hero) {
    HeroRecord record;
    const char *key = heroSlotKey(index, generation & 1);
    if (!key || storage.getBytesLength(key) != sizeof(record)
        || storage.getBytes(key, &record, sizeof(record)) != sizeof(record)
        || !validHeroRecord(record, index, generation)) return false;
    hero = record.hero;
    return true;
}
bool validCurrentRoster(HeroRosterHeader &header) {
    if (storage.getBytesLength("roster") != sizeof(header)
        || storage.getBytes("roster", &header, sizeof(header)) != sizeof(header)
        || header.magic != 0x48325248 || header.version != 10
        || header.count != HERO_COUNT || header.active >= HERO_COUNT || !header.generation
        || header.checksum != checksumRosterHeader(header)) return false;
    HeroRuntime ignored;
    for (uint8_t index = 0; index < HERO_COUNT; ++index)
        if (!loadCurrentHeroRecord(index, header.generation, ignored)) return false;
    return true;
}

bool validHeroRosterExists() { HeroRosterHeader header; return validCurrentRoster(header); }

bool saveHeroRoster() {
    PERF_SCOPE(roster);
    captureHero(heroes[runtimeHero]);
    HeroRuntime &persisted = heroes[runtimeHero];
    if (persisted.insideTownBank) {
        persisted.insideTownBank = false;
        persisted.x = bankExteriorX;
        persisted.y = bankExteriorY;
        persisted.progress.x = (uint16_t)bankExteriorX;
        persisted.progress.y = (uint16_t)bankExteriorY;
    } else if (persisted.insideShop) {
        persisted.insideShop = false;
        persisted.x = SHOP_DOOR_X;
        persisted.y = SHOP_DOOR_Y;
        persisted.progress.x = SHOP_DOOR_X;
        persisted.progress.y = SHOP_DOOR_Y;
    } else if (persisted.insideCave) {
        persisted.insideCave = false;
        persisted.x = CAVE_APPROACH_X;
        persisted.y = CAVE_APPROACH_Y;
        persisted.progress.x = (uint16_t)CAVE_APPROACH_X;
        persisted.progress.y = (uint16_t)CAVE_APPROACH_Y;
    }
    HeroRosterHeader oldHeader;
    uint32_t generation = validCurrentRoster(oldHeader) ? oldHeader.generation + 1 : 1;
    if (!generation) generation = 1;
    for (uint8_t index = 0; index < HERO_COUNT; ++index) {
        HeroRecord record;
        record.index = index;
        record.generation = generation;
        record.hero = heroes[index];
        record.checksum = checksumHero(record.hero);
        const char *key = heroSlotKey(index, generation & 1);
        if (storage.putBytes(key, &record, sizeof(record)) != sizeof(record)) return false;
    }
    HeroRosterHeader header;
    header.active = activeHero;
    header.generation = generation;
    header.checksum = checksumRosterHeader(header);
    if (storage.putBytes("roster", &header, sizeof(header)) != sizeof(header)) return false;
    bool generationSaved = storage.putUInt("generation", CHARACTER_GENERATION) == sizeof(CHARACTER_GENERATION);
    if (storage.isKey("heroes")) storage.remove("heroes");
    for (uint8_t index = 0; index < HERO_COUNT; ++index)
        if (storage.isKey(heroStorageKey(index))) storage.remove(heroStorageKey(index));
    return generationSaved;
}

bool loadSplitHeroRoster(HeroRosterHeader &header) {
    if(!validCurrentRoster(header))return false;
    for(uint8_t i=0;i<HERO_COUNT;++i)
        if(!loadCurrentHeroRecord(i,header.generation,heroes[i]))return false;
    return true;
}

void resetLoadedHeroTimers(HeroRuntime &hero, uint32_t now) {
    // Persisted absolute timestamps belong to the previous boot's game clock.
    hero.nextActivityReviewAt = now + ACTIVITY_REVIEW_MS;
    hero.suggestionUntil = 0;
    hero.nextBankVisitAt = now;
    hero.playerAttackAt = hero.nextChopAt = now;
    hero.playerAttackStartedAt = hero.chopSwingUntil = 0;
    hero.forageTargetRetryAt = 0;
    hero.lastRegenAt = hero.nextEatAt = hero.invulnerableUntil = now;
    hero.strengthUntil = hero.focusUntil = hero.runestoneBlastUntil = 0;
    hero.lastAutoGoalX = hero.lastAutoGoalY = -1;
    hero.lastAutoDistance = 1e9f;
    hero.autoGoalTravelled = 0;
    hero.autoGoalCheckedAt = now;
    hero.spellRuntime = {};
    hero.spellCast = {};
    hero.challenge.nextDecisionAt = now + 2 * 60 * 1000;
    hero.challenge.journey = challengeJourneyForLoadedChunk(hero.progress.chunkX, hero.progress.chunkY);
    hero.challenge.exploreUntil = hero.challenge.journey == CHALLENGE_IDLE
        ? 0 : now + 2 * 60 * 1000;
}

bool loadHeroRoster() {
    HeroRosterHeader header;
    bool split = loadSplitHeroRoster(header);
    if (!split) return false;
    for (uint8_t index = 0; index < HERO_COUNT; ++index) {
        resetLoadedHeroTimers(heroes[index], gameClock);
        skillSuggestionActive[index] = false;
    }
    activeHero = runtimeHero = header.active;
    sharedWorldTimeMs = heroes[activeHero].progress.worldTimeMs;
    sharedDiscoveryFlags = heroes[activeHero].progress.discoveryFlags;
    restoreHero(heroes[activeHero]);
    restoreHeroBank(activeHero);
    return (split && header.generation != 0) || saveHeroRoster();
}

void initializeFreshHero(HeroRuntime& hero, uint32_t now) {
    for (uint8_t i = 0; i < HERO_COUNT; ++i)
        if (&hero == &heroes[i]) {
            mossgateInnStartedAt[i] = 0;
            mossgateInnSleeping[i] = false;
            skillSuggestionActive[i] = false;
        }
    hero = {};
    initializeLevelOne(hero.progress, WORLD_SPAWN_X, WORLD_SPAWN_Y);
    hero.preferred = (PreferredSkill)(random(PREFERRED_SKILL_COUNT));
    hero.progress.worldTimeMs = sharedWorldTimeMs;
    hero.progress.discoveryFlags = sharedDiscoveryFlags;
    hero.nextActivityReviewAt = now + ACTIVITY_REVIEW_MS;
    hero.lastRegenAt = now;
    hero.nextEatAt = now + 1000;
    hero.invulnerableUntil = now + 2500;
    hero.lives = 1;
    randomizeHeroName(hero);
}

bool initializeHeroRoster(bool newCharacter, uint32_t now) {
    if (!newCharacter && loadHeroRoster()) {
        storage.putUInt("generation", CHARACTER_GENERATION);
        return true;
    }
    sharedWorldTimeMs = progress.worldTimeMs;
    sharedDiscoveryFlags |= progress.discoveryFlags;
    if (newCharacter) initializeFreshHero(heroes[0], now);
    else {
        memset(&heroes[0], 0, sizeof(heroes[0]));
        captureHero(heroes[0]);
        heroes[0].alive = true;
        heroes[0].lives = 1;
        heroes[0].nextActivityReviewAt = nextActivityReviewAt;
        snprintf(heroes[0].name, sizeof(heroes[0].name), "Hercules");
    }
    snprintf(heroes[0].name, sizeof(heroes[0].name), "Hercules");
    for (uint8_t index = 1; index < HERO_COUNT; ++index) initializeFreshHero(heroes[index], now);
    snprintf(heroes[1].name, sizeof(heroes[1].name), "Zeus");
    snprintf(heroes[2].name, sizeof(heroes[2].name), "Achilles");
    snprintf(heroes[3].name, sizeof(heroes[3].name), "Odysseus");
    activeHero = runtimeHero = 0;
    restoreHero(heroes[0]);
    restoreHeroBank(0);
    return saveHeroRoster();
}


void restoreHero(const HeroRuntime& hero) {
    progress = hero.progress;
    progress.worldTimeMs = sharedWorldTimeMs;
    progress.discoveryFlags = sharedDiscoveryFlags;
    memcpy(packedEquipment, hero.packed, sizeof(packedEquipment));
    preferredSkill = hero.preferred;
    challengeDrive = hero.challenge;
    px = hero.x; py = hero.y; direction = hero.direction;
    walking = hero.walking; resting = hero.resting;
    insideShop = hero.insideShop; insideTownBank = hero.insideTownBank;
    insideCave = hero.insideCave; caveEnteredFromQuarry = hero.caveEnteredFromQuarry;
    seekingCave = hero.seekingCave; seekingShop = hero.seekingShop; seekingBank = hero.seekingBank;
    seekingCampfireFuel = hero.seekingCampfireFuel; seekingCraft = hero.seekingCraft;
    chopTarget = hero.chopTarget; forageTarget = hero.forageTarget;
    runestoneTarget = hero.runestoneTarget; rejectedForageTarget = hero.rejectedForageTarget;
    nextActivityReviewAt = hero.nextActivityReviewAt; suggestionUntil = hero.suggestionUntil;
    nextBankVisitAt = hero.nextBankVisitAt; playerAttackAt = hero.playerAttackAt;
    playerAttackStartedAt = hero.playerAttackStartedAt; nextChopAt = hero.nextChopAt;
    chopSwingUntil = hero.chopSwingUntil; forageTargetRetryAt = hero.forageTargetRetryAt;
    lastRegenAt = hero.lastRegenAt; nextEatAt = hero.nextEatAt;
    invulnerableUntil = hero.invulnerableUntil; strengthUntil = hero.strengthUntil;
    focusUntil = hero.focusUntil; runestoneBlastUntil = hero.runestoneBlastUntil;
    runestoneBlastX = hero.runestoneBlastX; runestoneBlastY = hero.runestoneBlastY;
    lastAutoGoalX = hero.lastAutoGoalX; lastAutoGoalY = hero.lastAutoGoalY;
    lastAutoDistance = hero.lastAutoDistance; autoGoalTravelled = hero.autoGoalTravelled;
    autoGoalCheckedAt = hero.autoGoalCheckedAt; spellRuntime = hero.spellRuntime;
    spellCast = hero.spellCast; saveDirty = hero.saveDirty; saveSoon = hero.saveSoon;
}

void beginBankTrip();
void saveBank();
uint16_t bankableSurplusCount();
void enterShop(uint32_t now);
uint8_t levelForXp(uint32_t xp);
uint8_t maxPlayerHp();
uint8_t inventorySlotsUsed();
#ifdef CARDPUTER_HOLLOWROAD
void openInteractionMenu(InteractionPanel panel);
void toggleManualControl();
void gatherNearby();
void trainSkillRow(uint8_t row);
#endif

TelemetryQueue telemetryQueue;
bool telemetryEnabled = true;
bool telemetryConnected = false;
uint32_t telemetrySequence = 0;
uint32_t telemetrySnapshotAt = 0;
uint32_t telemetryReviewWarningAt = 0;
uint32_t telemetryPathWarningAt = 0;
uint32_t telemetryTxWakeAt = 0;
uint32_t telemetryTxWakes = 0;
const char *telemetryGoal = "startup";
const char *telemetryReason = "initializing";
int telemetryTarget = -1;
float telemetryGoalX = 0;
float telemetryGoalY = 0;
int telemetryHero = -1;
int telemetryPreferredSkill = -1;
int telemetryJourney = -1;
uint32_t telemetryDecisionGeneration = 0;
uint32_t telemetryPathDecisionGeneration = UINT32_MAX;

uint32_t telemetrySnapshotIntervalMs() {
#ifdef IDLEATOM_SIMULATOR
    // Keep event telemetry lossless in turbo mode without producing dozens of
    // bulky state snapshots per wall-clock second.
    uint32_t multiplier = (uint32_t)ceilf(sim::runtime.speed / 8.0f);
    return 2000U * std::max<uint32_t>(1, multiplier);
#else
    return 2000;
#endif
}

uint32_t gameMillis() { return gameClock; }

void telemetryRecord(const char *type, const char *format, ...) __attribute__((format(printf, 2, 3)));

void telemetryRecord(const char *type, const char *format, ...) {
    static char payload[1600];
    static char line[1800];
    va_list args;
    va_start(args, format);
    int length = vsnprintf(payload, sizeof(payload), format, args);
    va_end(args);
    if (length < 0 || (size_t)length >= sizeof(payload)) {
        telemetryQueue.dropped++;
        return;
    }
    snprintf(line, sizeof(line), "{\"v\":1,\"seq\":%lu,\"ms\":%lu,\"type\":\"%s\",\"dropped\":%lu,%s}",
             (unsigned long)++telemetrySequence, (unsigned long)gameMillis(), type,
             (unsigned long)telemetryQueue.dropped, payload);
    telemetryQueue.push(line);
}

void telemetryText(const char *type, const char *text) {
    if (!telemetryEnabled) return;
    char escaped[600];
    if (!telemetryEscape(text, escaped, sizeof(escaped))) {
        telemetryQueue.dropped++;
        return;
    }
    telemetryRecord(type, "\"text\":\"%s\"", escaped);
}

bool preferenceHex(const char *key, char *output, size_t outputSize) {
    size_t size = storage.getBytesLength(key);
    if (size == 0 || size > 512 || outputSize < size * 2 + 1) return false;
    static uint8_t bytes[512];
    if (storage.getBytes(key, bytes, size) != size) return false;
    static const char digits[] = "0123456789abcdef";
    for (size_t index = 0; index < size; index++) {
        output[index * 2] = digits[bytes[index] >> 4];
        output[index * 2 + 1] = digits[bytes[index] & 15];
    }
    output[size * 2] = '\0';
    return true;
}

template<typename Value> void scalarHex(Value value, char *output) {
    static const char digits[] = "0123456789abcdef";
    const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&value);
    for (size_t index = 0; index < sizeof(value); index++) {
        output[index * 2] = digits[bytes[index] >> 4];
        output[index * 2 + 1] = digits[bytes[index] & 15];
    }
    output[sizeof(value) * 2] = '\0';
}

void exportSavedContent() {
    static char saveHex[1025], bankHex[1025], packedHex[1025], accountHex[65];
    memset(accountHex, 0, sizeof(accountHex));
    char bankCreditHex[5], activityHex[3], generationHex[9];
    uint16_t bankCredit = storage.getUShort("bankcredit", 0);
    uint8_t activity = storage.getUChar("activity", PREFER_ATTACK);
    uint32_t generation = storage.getUInt("generation", 0);
    if (!preferenceHex("save", saveHex, sizeof(saveHex))
        || !preferenceHex("bank", bankHex, sizeof(bankHex))
        || !preferenceHex("packed", packedHex, sizeof(packedHex))) {
        telemetryRecord("save_export_error", "\"reason\":\"missing_or_oversized_preference\"");
        return;
    }
    scalarHex(bankCredit, bankCreditHex);
    scalarHex(activity, activityHex);
    scalarHex(generation, generationHex);
    preferenceHex("account", accountHex, sizeof(accountHex));
    telemetryRecord("save_export", "\"format\":\"idleatom-save-v1\",\"save\":\"%s\","
                    "\"bank\":\"%s\",\"packed\":\"%s\",\"bankcredit\":\"%s\","
                    "\"activity\":\"%s\",\"generation\":\"%s\",\"account\":\"%s\"",
                    saveHex, bankHex, packedHex, bankCreditHex, activityHex, generationHex, accountHex);
}

// Select phase-dependent collision before any position recovery or nav build.
void selectSurfaceWorldMap(int16_t x, int16_t y) {
    combatFocus[runtimeHero] = {};
    selectWorldMap(x,y);
    graveyardGateClosed=dayNightState(progress.worldTimeMs).phase==DAY_PHASE_NIGHT;
}

const char *enemyKind(const Rat &enemy) {
    if (enemy.enemyDefinition==ENEMY_BONE_STALKER) return "bone_stalker";
    if (enemy.enemyDefinition==ENEMY_GRAVE_REVENANT) return "grave_revenant";
    if (enemy.isCampWarden) return "briar_jack";
    if (enemy.isRooster) return "mossgate_rooster";
    if (enemy.isChicken) return enemy.level > 1 ? "mossgate_hen" : "chicken";
    if (enemy.isCaveBear) return "dark_bear";
    if (enemy.isCaveImp) return "cave_imp";
    if (enemy.enemyDefinition==ENEMY_WHITE_TUSK && enemy.isBoss && !enemy.isCaveBear) return "white_tusk";
    if (enemy.isBoss) return "boss";
    if (enemy.isRuneKeeper) return "rune_keeper";
    if(enemy.enemyDefinition==2)return "mossback_toad";
    if(enemy.enemyDefinition==3)return "hedge_scavenger";
    if(enemy.enemyDefinition==ENEMY_BRISTLE_BOAR)return "bristle_boar";
    if(enemy.enemyDefinition==ENEMY_SLATEBACK_WOLF)return "slateback_wolf";
    if(enemy.enemyDefinition==ENEMY_CARRION_HAWK)return "carrion_hawk";

    if(enemy.enemyDefinition==ENEMY_THORN_BEETLE)return "thorn_beetle";
    if(enemy.enemyDefinition==ENEMY_BURROW_CRAB)return "burrow_crab";
    if(enemy.enemyDefinition==ENEMY_MISTCAP_SPROUT)return "mistcap_sprout";

    if (enemy.isHumanoid) return "humanoid";
    return "rat";
}

const char *worldAreaName() { return insideCave ? "cave" : "surface"; }

const char *challengeJourneyName(ChallengeJourney journey) {
    switch (journey) {
        case CHALLENGE_IDLE: return "idle";
        case CHALLENGE_SEEK_OLDWOOD: return "seek_oldwood";
        case CHALLENGE_EXPLORE_OLDWOOD: return "explore_oldwood";
        case CHALLENGE_SEEK_GROVE: return "seek_grove";
        case CHALLENGE_EXPLORE_GROVE: return "explore_grove";
        case CHALLENGE_SEEK_TIER2: return "seek_tier2";
        case CHALLENGE_EXPLORE_TIER2: return "explore_tier2";
        case CHALLENGE_RETURN_HOME: return "return_home";
        case CHALLENGE_SEEK_KEEPER: return "seek_keeper";
        case CHALLENGE_SEEK_MOSSGATE: return "seek_mossgate";
        case CHALLENGE_EXPLORE_MOSSGATE: return "explore_mossgate";
    }
    return "unknown";
}

void telemetryDecision(const char *goal, const char *reason, int target, float x, float y) {
    int hero = runtimeHero;
    int skill = preferredSkill;
    int journey = challengeDrive.journey;
    bool changed = strcmp(goal, telemetryGoal) != 0 || strcmp(reason, telemetryReason) != 0
        || target != telemetryTarget || hero != telemetryHero || skill != telemetryPreferredSkill
        || journey != telemetryJourney || fabsf(x - telemetryGoalX) >= 16.0f
        || fabsf(y - telemetryGoalY) >= 16.0f;
    telemetryGoal = goal;
    telemetryReason = reason;
    telemetryTarget = target;
    if (changed && telemetryEnabled) {
        bool enemyTarget = target >= 0 && target < ENEMY_COUNT
            && (!strcmp(goal, "enemy") || !strcmp(goal, "combat"));
        const char *selectionRule = "goal_priority";
        if (!strcmp(goal, "enemy")) {
            selectionRule = challengeDrive.journey == CHALLENGE_EXPLORE_OLDWOOD
                    || challengeDrive.journey == CHALLENGE_EXPLORE_GROVE
                ? "highest_level_then_nearest" : "nearest_alive";
        } else if (!strcmp(goal, "combat")) {
            selectionRule = "nearest_in_attack_range";
        }
        telemetryGoalX = x;
        telemetryGoalY = y;
        telemetryHero = hero;
        telemetryPreferredSkill = skill;
        telemetryJourney = journey;
        telemetryDecisionGeneration++;
        telemetryRecord("decision", "\"goal\":\"%s\",\"reason\":\"%s\",\"target\":%d,"
                        "\"goal_x\":%.1f,\"goal_y\":%.1f,\"x\":%.1f,\"y\":%.1f,\"distance\":%.1f,"
                        "\"hp\":%u,\"max_hp\":%u,\"style\":%u,\"inventory_slots\":%u,"
                        "\"chunk_x\":%d,\"chunk_y\":%d,\"biome_tier\":%u,\"area\":\"%s\","
                        "\"hero_index\":%d,\"preferred_skill\":\"%s\",\"journey\":\"%s\","
                        "\"selection_rule\":\"%s\","
                        "\"target_kind\":\"%s\",\"target_level\":%d,\"target_alive\":%u,"
                        "\"target_engaged\":%u",
                        goal, reason, target, x, y, px, py, hypotf(x-px, y-py), progress.hp, maxPlayerHp(),
                        progress.style, inventorySlotsUsed(), progress.chunkX, progress.chunkY,
                        chunkBiomeTier({progress.chunkX, progress.chunkY}), worldAreaName(),
                        hero, preferredSkillNames[preferredSkill], challengeJourneyName(challengeDrive.journey),
                        selectionRule,
                        enemyTarget ? enemyKind(rats[target]) : "none",
                        enemyTarget ? rats[target].level : -1,
                        enemyTarget && rats[target].alive ? 1u : 0u,
                        enemyTarget && rats[target].engaged ? 1u : 0u);
    }
}

void telemetryPathPlan(bool reachable, int32_t startCell, int32_t goalCell, int32_t weightedCost,
                       const char *failureReason, float x, float y, float goalX, float goalY,
                       float nextX, float nextY) {
    if (!telemetryEnabled || telemetryPathDecisionGeneration == telemetryDecisionGeneration) return;
    telemetryPathDecisionGeneration = telemetryDecisionGeneration;
    telemetryRecord("path_plan",
                    "\"decision_generation\":%lu,\"goal\":\"%s\",\"reason\":\"%s\",\"target\":%d,"
                    "\"chunk_x\":%d,\"chunk_y\":%d,\"start_cell\":%ld,\"goal_cell\":%ld,"
                    "\"reachable\":%s,\"weighted_cost\":%ld,\"failure_reason\":\"%s\","
                    "\"x\":%.1f,\"y\":%.1f,\"goal_x\":%.1f,\"goal_y\":%.1f,"
                    "\"next_x\":%.1f,\"next_y\":%.1f",
                    (unsigned long)telemetryDecisionGeneration, telemetryGoal, telemetryReason,
                    telemetryTarget, progress.chunkX, progress.chunkY, (long)startCell, (long)goalCell,
                    reachable ? "true" : "false", (long)weightedCost, failureReason,
                    x, y, goalX, goalY, nextX, nextY);
}

void telemetryFlush() {
    if (!Serial) {
        telemetryConnected = false;
    } else if (!telemetryConnected) {
        telemetryConnected = true;
        telemetryQueue.clear();
        telemetryRecord("session", "\"enabled\":%s,\"continuous\":true,\"reason\":\"usb_connected\","
                        "\"snapshot_interval_ms\":%lu,\"commands\":\"t=resume,x=pause,p=snapshot\"",
                        telemetryEnabled ? "true" : "false",
                        (unsigned long)telemetrySnapshotIntervalMs());
        telemetrySnapshotAt = 0;
    }
    drainTelemetry(telemetryQueue, Serial, [] {
        uint32_t now = millis();
        if ((int32_t)(now - telemetryTxWakeAt) < 0) return;
        usb_serial_jtag_ll_txfifo_flush();
        usb_serial_jtag_ll_ena_intr_mask(USB_SERIAL_JTAG_INTR_SERIAL_IN_EMPTY);
        telemetryTxWakeAt = now + 250;
        telemetryTxWakes++;
    });
}

bool timeReached(uint32_t now, uint32_t at) {
    return (int32_t)(now - at) >= 0;
}

#ifdef CARDPUTER_HOLLOWROAD
constexpr uint8_t GAME_LOG_LINES = 40;
constexpr uint8_t GAME_LOG_WIDTH = 41;
char gameLog[GAME_LOG_LINES][GAME_LOG_WIDTH];
uint8_t gameLogHead = 0, gameLogCount = 0;
uint32_t gameLogVersion = 0;
bool logViewOpen = false;
#ifndef HOLLOWROAD_BOOT_TEXT
#define HOLLOWROAD_BOOT_TEXT 0
#endif
bool textOnlyMode = HOLLOWROAD_BOOT_TEXT != 0;
uint8_t logViewScroll = 0;
void hollowRoadToggleLog();
void hollowRoadKey(char key);

// Screen log keeps one line per entry; newlines become separators.
void gameLogf(const char *format, ...) {
    char text[96];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    uint32_t seconds = millis() / 1000;
    char *line = gameLog[gameLogHead];
    int length = snprintf(line, GAME_LOG_WIDTH, "%02lu:%02lu ",
                          (unsigned long)(seconds / 60 % 100), (unsigned long)(seconds % 60));
    for (const char *c = text; *c && length < GAME_LOG_WIDTH - 1; ++c)
        line[length++] = *c == '\n' ? ' ' : *c;
    line[length] = 0;
    gameLogHead = (gameLogHead + 1) % GAME_LOG_LINES;
    if (gameLogCount < GAME_LOG_LINES) gameLogCount++;
    gameLogVersion++;
}
#endif

const char *dayPhaseName(DayPhase phase);

void logGameMessage(const char *text) {
#ifdef CARDPUTER_HOLLOWROAD
    gameLogf("%s: %s", heroes[runtimeHero].name, text);
#endif
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
    char line[96];
    size_t length = 0;
    for (const char *c = text; *c && length + 3 < sizeof(line); ++c) {
        if (*c == '\n') { line[length++] = ' '; line[length++] = '|'; line[length++] = ' '; }
        else line[length++] = *c;
    }
    line[length] = 0;
    PERF_LOG("M t=%lu hero=%s ctl=%u phase=%s clock=%lu msg=%s\n", (unsigned long)millis(),
             heroes[runtimeHero].name, runtimeHero == activeHero,
             dayPhaseName(dayNightState(progress.worldTimeMs).phase),
             (unsigned long)(progress.worldTimeMs % DAY_CYCLE_MS), line);
#else
    (void)text;
#endif
}

void tell(const char *text) {
    message = text;
    messageUntil = gameMillis() + 3200;
    messageVersion++;
    telemetryText("message", text);
    logGameMessage(text);
}

void tellf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(messageBuffer, sizeof(messageBuffer), format, args);
    va_end(args);
    message = messageBuffer;
    messageUntil = gameMillis() + 3200;
    messageVersion++;
    telemetryText("message", messageBuffer);
    logGameMessage(messageBuffer);
}

bool isTimber(uint8_t item) { return item>=ITEM_OAK_LOG && item<=ITEM_YEW_LOG; }
uint8_t treeLogItem(TreeTier tier) {
    return tier==TREE_OAK ? ITEM_OAK_LOG : tier==TREE_MAPLE ? ITEM_MAPLE_LOG
        : tier==TREE_YEW ? ITEM_YEW_LOG : ITEM_LOG;
}
uint32_t bankedWoodCount() {
    uint32_t total=bankStore.counts[ITEM_LOG];
    for(uint8_t item=ITEM_OAK_LOG;item<=ITEM_YEW_LOG;++item)total+=bankStore.counts[item];
    return total;
}

bool inventoryItemStackable(uint8_t type) {
    return isFrontierMaterial(type) || type == ITEM_ARROW || type == ITEM_ARROW_BUNDLE
        || type == ITEM_TEAL_RUNE || type == ITEM_AMBER_RUNE || type == ITEM_GOLD
        || type == ITEM_CAVE_MUSHROOM || type == ITEM_FORAGED_HERBS || type == ITEM_FLINT
        || type == ITEM_RUNESTONE || type == ITEM_CHICKEN_FEATHER;
}

bool torchInHand();
uint8_t inventorySlotsUsed();

bool shouldEquipItem(uint8_t item) {
    const auto *gear=gearDefinition(item);
    return gear && !(gear->kind==WEAPON_SPEAR && torchInHand())
        && !(gear->slot==GEAR_SHIELD && spearSelected(progress))
        && gearScore(item,preferredSkill)>gearScore(equippedItem(progress,gear->slot),preferredSkill);
}
const char *gearSlotName(uint8_t slot) {
    switch(slot) {
        case GEAR_SWORD:return "sword";
        case GEAR_BOW:return "bow";
        case GEAR_STAFF:return "staff";
        case GEAR_SHIELD:return "shield";
        case GEAR_HEAD:return "head";
        case GEAR_CHEST:return "chest";
        case GEAR_LEGS:return "legs";
        case GEAR_AXE:return "axe";
        default:return "unknown";
    }
}
void telemetryEquipmentChange(uint8_t slot,uint8_t oldItem,uint8_t newItem,const char *source) {
    if(!telemetryEnabled || oldItem==newItem)return;
    const char *oldName=oldItem<ITEM_TYPE_COUNT?itemNames[oldItem]:"none";
    const char *newName=newItem<ITEM_TYPE_COUNT?itemNames[newItem]:"none";
    telemetryRecord("equipment_change",
        "\"slot\":\"%s\",\"old_item\":%u,\"old_name\":\"%s\","
        "\"new_item\":%u,\"new_name\":\"%s\",\"source\":\"%s\"",
        gearSlotName(slot),oldItem,oldName,newItem,newName,source);
}
void reconcileSpearShield() {
    if(spearSelected(progress)) {
        uint8_t shield=equippedItem(progress,GEAR_SHIELD);
        if(shield!=0xff) {
            ++packedEquipment[shield]; progress.shieldTier=0;
            telemetryEquipmentChange(GEAR_SHIELD,shield,0xff,"spear_conflict");
        }
    } else if(!progress.shieldTier) {
        uint8_t best=0xff;
        for(const auto &g:gearDefinitions)
            if(g.slot==GEAR_SHIELD && packedEquipment[g.item]
                && (best==0xff || gearScore(g.item,preferredSkill)>gearScore(best,preferredSkill)))best=g.item;
        if(best!=0xff) {
            --packedEquipment[best]; setEquippedItem(progress,best);
            telemetryEquipmentChange(GEAR_SHIELD,0xff,best,"shield_restore");
        }
    }
}
bool equipCarriedGear(uint8_t item,const char *source="carried_upgrade") {
    const auto *gear=gearDefinition(item);
    if(!gear || !packedEquipment[item])return false;
    if(gear->kind==WEAPON_SPEAR && torchInHand())return false;
    if(gear->slot==GEAR_SHIELD && spearSelected(progress))return false;
    // Stowing both the old weapon and shield needs one extra bag slot.
    if(gear->kind==WEAPON_SPEAR && progress.shieldTier && progress.swordTier
        && inventorySlotsUsed()>=INVENTORY_SLOT_COUNT)return false;
    uint8_t old=equippedItem(progress,gear->slot);
    if(old==item)return false;
    --packedEquipment[item];
    if(old!=0xff)++packedEquipment[old];
    setEquippedItem(progress,item);
    telemetryEquipmentChange(gear->slot,old,item,source);
    reconcileSpearShield();
    hasRendered=false;
    saveDirty=saveSoon=true;
    return true;
}
void selectCarriedGear() {
    for(const auto &gear:gearDefinitions)
        if(packedEquipment[gear.item] && shouldEquipItem(gear.item))equipCarriedGear(gear.item);
}

bool isRareWeapon(uint8_t type) {
    return type >= ITEM_MOSSWATCH_FANGBLADE && type <= ITEM_STONEBLOOM_AXE;
}

bool isQuarryArmor(uint8_t type) {
    return type >= ITEM_QUARRY_HELM && type <= ITEM_QUARRY_GREAVES;
}

uint32_t &quarryArmorSlot(uint8_t type) {
    return type == ITEM_QUARRY_HELM ? progress.chickenHat
        : type == ITEM_QUARRY_MAIL ? progress.clothChestTier : progress.chickenPants;
}

bool equipQuarryArmor(uint8_t type) {
    if(!isQuarryArmor(type) || !shouldEquipItem(type))return false;
    const auto *g=gearDefinition(type);
    uint8_t old=equippedItem(progress,g->slot);
    if(old!=0xff)++packedEquipment[old];
    setEquippedItem(progress,type);
    telemetryEquipmentChange(g->slot,old,type,"quarry_armor");
    return true;
}

bool isClothArmor(uint8_t type) {
    return (type >= ITEM_CLOTH_CHEST_1 && type <= ITEM_CLOTH_PANTS_3)
        || type == ITEM_LEATHER_JACKET || type == ITEM_LEATHER_CAP
        || type == ITEM_LEATHER_PANTS || isQuarryArmor(type)
        || type == ITEM_RANGER_HOOD || type == ITEM_RUNESTITCHED_HOOD || type == ITEM_IRON_KETTLE_HELM;
}

bool isChickenArmor(uint8_t type) {
    return type == ITEM_CHICKEN_HAT || type == ITEM_CHICKEN_PANTS;
}

bool carryingRareWeapon(uint8_t type) {
    const auto *g=gearDefinition(type);
    return isRareWeapon(type) && g && equippedItem(progress,g->slot)==type;
}

bool carryingTier3Equipment(uint8_t type) {
    const auto *g=gearDefinition(type);
    return g && equippedItem(progress,g->slot)==type;
}

bool isProgressionEquipment(uint8_t type) {
    return type>=ITEM_STEEL_SWORD && type<=ITEM_RUNED_SHIELD;
}

bool isStarterEquipment(uint8_t type) {
    return type>=ITEM_WOOD_CLUB && type<=ITEM_BARK_BUCKLER;
}

bool carryingProgressionEquipment(uint8_t type) {
    return isProgressionEquipment(type) && packedEquipment[type]>0;
}

uint8_t progressionEquipmentTier(uint8_t type) {
    return isProgressionEquipment(type)?(uint8_t)(4+(type-ITEM_STEEL_SWORD)/4):0;
}

bool progressionEquipmentActive(uint8_t type) {
    const auto *g=gearDefinition(type);
    return isProgressionEquipment(type) && g && equippedItem(progress,g->slot)==type;
}

uint8_t rareWeaponPower(uint8_t type) {
    return carryingRareWeapon(type) ? RARE_WEAPON_POWER : 0;
}

uint16_t inventoryCount(uint8_t type) {
    if(isFrontierMaterial(type))return progress.frontierMaterials[type-ITEM_TOAD_SKIN];
    switch (type) {
        case ITEM_APPLE: return progress.apples;
        case ITEM_HEALTH_POTION: return progress.healthPotions;
        case ITEM_STRENGTH_POTION: return progress.strengthPotions;
        case ITEM_ARROW: case ITEM_ARROW_BUNDLE: return progress.arrows;
        case ITEM_TEAL_RUNE: case ITEM_AMBER_RUNE: return progress.runes;
        case ITEM_GOLD: return (uint16_t)std::min<uint32_t>(65535, progress.gold);
        case ITEM_LOG: return progress.logs;
        case ITEM_CAVE_MUSHROOM: return progress.mushrooms;
        case ITEM_FORAGED_HERBS: return progress.herbs;
        case ITEM_FLINT: return progress.flint;
        case ITEM_RUNESTONE: return progress.runestones;
        case ITEM_CHICKEN_FEATHER: return progress.chickenFeathers;
        default: return type < ITEM_TYPE_COUNT ? packedEquipment[type] : 0;
    }
}

void setInventoryCount(uint8_t type, uint16_t count) {
    if(isFrontierMaterial(type)){progress.frontierMaterials[type-ITEM_TOAD_SKIN]=std::min<uint16_t>(999,count);return;}
    switch (type) {
        case ITEM_APPLE: progress.apples = std::min<uint16_t>(20, count); break;
        case ITEM_HEALTH_POTION: progress.healthPotions = std::min<uint16_t>(10, count); break;
        case ITEM_STRENGTH_POTION: progress.strengthPotions = std::min<uint16_t>(5, count); break;
        case ITEM_ARROW: case ITEM_ARROW_BUNDLE: progress.arrows = std::min<uint16_t>(999, count); break;
        case ITEM_TEAL_RUNE: case ITEM_AMBER_RUNE: progress.runes = std::min<uint16_t>(999, count); break;
        case ITEM_LOG: progress.logs = std::min<uint16_t>(99, count); break;
        case ITEM_CAVE_MUSHROOM: progress.mushrooms = std::min<uint16_t>(999, count); break;
        case ITEM_FORAGED_HERBS: progress.herbs = std::min<uint16_t>(999, count); break;
        case ITEM_FLINT: progress.flint = std::min<uint16_t>(999, count); break;
        case ITEM_RUNESTONE: progress.runestones = std::min<uint16_t>(999, count); break;
        case ITEM_CHICKEN_FEATHER: progress.chickenFeathers = std::min<uint16_t>(999, count); break;
        default: if (type < ITEM_TYPE_COUNT) packedEquipment[type] = count; break;
    }
}

uint8_t inventorySlotsUsed() {
    uint16_t equipment = 0;
    for(auto count:progress.frontierMaterials)equipment+=count?1:0;
    for(const auto &gear:gearDefinitions)equipment+=packedEquipment[gear.item];
    for(uint8_t item=ITEM_OAK_LOG;item<=ITEM_YEW_LOG;++item)equipment+=packedEquipment[item];
    for(uint8_t type=ITEM_TRAIL_BREAD;type<=ITEM_FOCUS_TONIC;type++)equipment+=packedEquipment[type];
    uint8_t used = inventorySlotCount(progress.apples, progress.healthPotions,
                              progress.strengthPotions, progress.logs,
                              progress.arrows, progress.runes, equipment);
    return std::min<uint8_t>(INVENTORY_SLOT_COUNT, used + (progress.mushrooms ? 1 : 0)
        + (progress.herbs ? 1 : 0) + (progress.flint ? 1 : 0) + (progress.runestones ? 1 : 0)
        + (progress.chickenFeathers ? 1 : 0));
}

uint8_t inventoryRoomFor(uint8_t type) {
    uint8_t freeSlots = INVENTORY_SLOT_COUNT - inventorySlotsUsed();
    if (inventoryItemStackable(type) && inventoryCount(type) > 0) return 255;
    return inventoryItemStackable(type) ? (freeSlots ? 255 : 0) : freeSlots;
}

#include "wood_crafting.h"

struct BankCommit {
    uint32_t magic=0x42434d54;
    uint16_t version=1, itemCount=ITEM_TYPE_COUNT;
    uint32_t generation=0, checksum=0;
};
struct HeroBankRecord {
    uint32_t magic=0x48425243;
    uint16_t version=1, itemCount=ITEM_TYPE_COUNT;
    uint32_t generation=0, index=0, checksum=0;
    HeroBankState bank{};
};
static_assert(sizeof(HeroBankRecord)<=1984, "bank record exceeds NVS budget");
uint32_t bankChecksum(const void *data,size_t size) {
    auto bytes=static_cast<const uint8_t*>(data); uint32_t sum=2166136261u;
    for(size_t i=0;i<size;++i)sum=(sum^bytes[i])*16777619u;
    return sum;
}
const char *bankSlotKey(uint8_t index,uint8_t slot) {
    static const char *keys[4][2]={{"b0a","b0b"},{"b1a","b1b"},{"b2a","b2b"},{"b3a","b3b"}};
    return keys[index][slot];
}
bool readBankCommit(BankCommit &commit) {
    return storage.getBytesLength("bankcommit")==sizeof(commit)
        && storage.getBytes("bankcommit",&commit,sizeof(commit))==sizeof(commit)
        && commit.magic==0x42434d54 && commit.version==1 && commit.itemCount==ITEM_TYPE_COUNT
        && commit.generation && commit.checksum==(commit.magic^commit.version^commit.itemCount^commit.generation);
}
bool saveHeroBanks() {
    if(runtimeHero<HERO_COUNT) {
        memcpy(heroBanks[runtimeHero].counts,bankStore.counts,sizeof(bankStore.counts));
        heroBanks[runtimeHero].saleCredit=bankSaleCredit;
    }
    BankCommit commit;
    uint32_t generation=readBankCommit(commit)?commit.generation+1:1;
    if(!generation)generation=1;
    for(uint8_t i=0;i<HERO_COUNT;++i) {
        HeroBankRecord record; record.index=i;record.generation=generation;record.bank=heroBanks[i];
        record.checksum=bankChecksum(&record.bank,sizeof(record.bank));
        if(storage.putBytes(bankSlotKey(i,generation&1),&record,sizeof(record))!=sizeof(record))return false;
    }
    commit=BankCommit{};commit.generation=generation;
    commit.checksum=commit.magic^commit.version^commit.itemCount^commit.generation;
    return storage.putBytes("bankcommit",&commit,sizeof(commit))==sizeof(commit);
}
bool loadHeroBanks() {
    for(auto &bank:heroBanks)bank={};
    BankCommit commit;if(!readBankCommit(commit))return false;
    for(uint8_t i=0;i<HERO_COUNT;++i) {
        HeroBankRecord record;const char *key=bankSlotKey(i,commit.generation&1);
        if(storage.getBytesLength(key)!=sizeof(record)
            || storage.getBytes(key,&record,sizeof(record))!=sizeof(record)
            || record.magic!=0x48425243 || record.version!=1 || record.itemCount!=ITEM_TYPE_COUNT
            || record.index!=i || record.generation!=commit.generation
            || record.checksum!=bankChecksum(&record.bank,sizeof(record.bank))) {
            for(auto &bank:heroBanks)bank={};return false;
        }
        heroBanks[i]=record.bank;
    }
    return true;
}

void captureHeroBank(uint8_t index) {
    if (index >= HERO_COUNT) return;
    memcpy(heroBanks[index].counts, bankStore.counts, sizeof(bankStore.counts));
    heroBanks[index].saleCredit = bankSaleCredit;
}

void restoreHeroBank(uint8_t index) {
    memset(&bankStore, 0, sizeof(bankStore));
    bankStore.magic = BANK_MAGIC;
    bankStore.version = BANK_VERSION;
    bankSaleCredit = 0;
    if (index >= HERO_COUNT) return;
    memcpy(bankStore.counts, heroBanks[index].counts, sizeof(bankStore.counts));
    bankSaleCredit = heroBanks[index].saleCredit;
}

bool loadBank() {
#ifdef CARDPUTER_HOLLOWROAD
    bool loaded=loadHeroBanks();
    // Discard obsolete shared-bank keys; the per-hero commit is authoritative.
    if(storage.isKey("bank"))storage.remove("bank");
    if(storage.isKey("bankcredit"))storage.remove("bankcredit");
    restoreHeroBank(activeHero);return loaded;
#else
    BankStore stored{};bankStore={};bankStore.magic=BANK_MAGIC;bankStore.version=BANK_VERSION;
    memset(packedEquipment,0,sizeof(packedEquipment));
    bool loaded=storage.getBytesLength("bank")==sizeof(stored)
        && storage.getBytes("bank",&stored,sizeof(stored))==sizeof(stored)
        && stored.magic==BANK_MAGIC && stored.version==BANK_VERSION;
    if(loaded)bankStore=stored;
    for(auto &count:bankStore.counts)count=std::min<uint32_t>(count,BANK_STACK_LIMIT);
    if(storage.getBytesLength("packed")==sizeof(packedEquipment))
        storage.getBytes("packed",packedEquipment,sizeof(packedEquipment));
    bankSaleCredit=storage.getUShort("bankcredit",0);
    return loaded;
#endif
}


void saveBank() {
#ifdef CARDPUTER_HOLLOWROAD
    saveHeroBanks();
    return;
#else
    PERF_SCOPE(bank);
    size_t bankWritten = storage.putBytes("bank", &bankStore, sizeof(bankStore));
    size_t packedWritten = runtimeHero == activeHero
        ? storage.putBytes("packed", packedEquipment, sizeof(packedEquipment)) : sizeof(packedEquipment);
    size_t creditWritten = storage.putUShort("bankcredit", bankSaleCredit);
    if (telemetryEnabled) telemetryRecord("save_bank", "\"success\":%s",
        bankWritten == sizeof(bankStore) && packedWritten == sizeof(packedEquipment)
        && creditWritten == sizeof(bankSaleCredit) ? "true" : "false");
#endif
}

uint16_t depositToBank(uint8_t type, uint16_t keep = 0) {
    uint16_t carried = inventoryCount(type);
    if (carried <= keep || type >= ITEM_TYPE_COUNT) return 0;
    uint32_t stored = bankStore.counts[type];
    uint16_t moved = moveToBank(carried, stored, keep);
    bankStore.counts[type] = stored;
    setInventoryCount(type, carried);
    if (moved && telemetryEnabled) telemetryRecord("bank_deposit",
        "\"item\":%u,\"count\":%u,\"carried\":%u,\"stored\":%u,\"keep\":%u",
        type, moved, carried, stored, keep);
    return moved;
}

uint16_t withdrawFromBank(uint8_t type, uint16_t target = 65535) {
    if (type >= ITEM_TYPE_COUNT || bankStore.counts[type] == 0) return 0;
    uint16_t room = inventoryRoomFor(type);
    if (!room) return 0;
    uint16_t before = inventoryCount(type);
    uint16_t carried = before;
    uint32_t stored = bankStore.counts[type];
    moveFromBank(carried, stored, target, room);
    setInventoryCount(type, carried);
    uint16_t moved = inventoryCount(type) - before;
    bankStore.counts[type] -= moved;
    if (moved && telemetryEnabled) telemetryRecord("bank_withdraw",
        "\"item\":%u,\"count\":%u,\"carried\":%u,\"stored\":%u,\"target\":%u",
        type, moved, inventoryCount(type), bankStore.counts[type], target);
    return moved;
}

void withdrawWoodRecipe() {
    if(!woodRecipeNeedsBank())return;
    const auto *recipe=nextWoodRecipe(true);
    withdrawFromBank(recipe->timber,recipe->logs);
    withdrawFromBank(recipe->material,recipe->amount);
}

void autoDepositInventory() {
    uint8_t appleReserve = preferredSkill == PREFER_WOODCUTTING ? 0 : APPLE_RESERVE;
    for(uint8_t type=ITEM_TOAD_SKIN;type<=ITEM_DARK_RESIN;++type)depositToBank(type);
    depositToBank(ITEM_APPLE, appleReserve);
    depositToBank(ITEM_HEALTH_POTION, 2);
    depositToBank(ITEM_STRENGTH_POTION, 1);
    depositToBank(ITEM_TRAIL_BREAD, 2);
    depositToBank(ITEM_HEARTY_STEW, 1);
    depositToBank(ITEM_GREATER_HEALTH_POTION, 1);
    depositToBank(ITEM_FOCUS_TONIC, progress.style==STYLE_MELEE?0:1);
    depositToBank(ITEM_LOG, SHOP_LOG_TARGET);
    for(uint8_t item=ITEM_OAK_LOG;item<=ITEM_YEW_LOG;++item)depositToBank(item);
    depositToBank(ITEM_CAVE_MUSHROOM);
    depositToBank(ITEM_FORAGED_HERBS);
    depositToBank(ITEM_FLINT);
    depositToBank(ITEM_RUNESTONE, progress.style == STYLE_MAGIC ? 20 : 0);
    depositToBank(ITEM_CHICKEN_FEATHER, 16);
    depositToBank(ITEM_ARROW, progress.style == STYLE_RANGED ? 50 : 0);
    depositToBank(ITEM_TEAL_RUNE, progress.style == STYLE_MAGIC ? 50 : 0);
    for(const auto &g:gearDefinitions)depositToBank(g.item);
    withdrawFromBank(ITEM_APPLE, appleReserve);
    withdrawFromBank(ITEM_HEALTH_POTION, 2);
    withdrawFromBank(ITEM_STRENGTH_POTION, progress.style == STYLE_MELEE ? 1 : 0);
    withdrawFromBank(ITEM_TRAIL_BREAD, 2);
    withdrawFromBank(ITEM_HEARTY_STEW, 1);
    withdrawFromBank(ITEM_GREATER_HEALTH_POTION, 1);
    withdrawFromBank(ITEM_FOCUS_TONIC, progress.style==STYLE_MELEE?0:1);
    withdrawFromBank(ITEM_LOG, SHOP_LOG_TARGET);
    withdrawFromBank(ITEM_ARROW, progress.style == STYLE_RANGED ? 50 : 0);
    withdrawFromBank(ITEM_TEAL_RUNE, progress.style == STYLE_MAGIC ? 50 : 0);
    withdrawFromBank(ITEM_RUNESTONE, progress.style == STYLE_MAGIC ? 20 : 0);
    withdrawFromBank(ITEM_CHICKEN_FEATHER, 16);
    for(const auto &gear:gearDefinitions) {
        if(bankStore.counts[gear.item] && shouldEquipItem(gear.item)) {
            // Swap directly at the bank even when the bag is full.
            uint8_t old=equippedItem(progress,gear.slot);
            if(old!=0xff && bankStore.counts[old]>=BANK_STACK_LIMIT)continue;
            if(gear.kind==WEAPON_SPEAR && progress.shieldTier
                && bankStore.counts[equippedItem(progress,GEAR_SHIELD)]>=BANK_STACK_LIMIT)continue;
            --bankStore.counts[gear.item];
            if(old!=0xff)++bankStore.counts[old];
            setEquippedItem(progress,gear.item);
            telemetryEquipmentChange(gear.slot,old,gear.item,"bank_upgrade");
            // At the bank, the displaced shield goes directly into storage.
            if(spearSelected(progress) && progress.shieldTier) {
                ++bankStore.counts[equippedItem(progress,GEAR_SHIELD)]; progress.shieldTier=0;
            }
            reconcileSpearShield();
        }
    }
    selectCarriedGear();
    withdrawWoodRecipe();
    saveBank();
    saveDirty = true;
    saveSoon = true;
}

uint8_t foragingLevel() { return levelForXp(progress.foragingXp); }

void gainForagingXp(uint16_t amount) {
    uint8_t oldLevel=foragingLevel();
    progress.foragingXp=std::min<uint32_t>(200000000,progress.foragingXp+amount);
    if (telemetryEnabled) telemetryRecord("xp", "\"skill\":\"Foraging\",\"gain\":%u,\"xp\":%lu",
        amount, (unsigned long)progress.foragingXp);
    if(foragingLevel()>oldLevel) tellf("Foraging level %u!\nNew plants feel familiar.",foragingLevel());
    saveDirty=true;
}

bool isForageProp(uint16_t asset) {
    return asset==ASSET_MUSHROOM_PATCH || asset==ASSET_FERN_PATCH
    || asset==ASSET_GLOAM_MUSHROOMS || asset==ASSET_THORN_BUSH || asset==ASSET_TWISTED_ROOTS
        || asset==ASSET_UPLAND_HERBS || asset==ASSET_APPLE_TREE
        || asset==ASSET_QUARRY_COPPER_OUTCROP;
}

bool isRunestoneProp(uint16_t asset) {
    return asset == ASSET_RUNE_STONE_MOSS || asset == ASSET_TIER2_RUNESTONE;
}

uint8_t forageItemForProp(uint16_t asset) {
    if (asset == ASSET_APPLE_TREE) return ITEM_APPLE;
    if (asset == ASSET_QUARRY_COPPER_OUTCROP) return ITEM_FLINT;
    return asset == ASSET_FERN_PATCH || asset == ASSET_THORN_BUSH
        || asset == ASSET_TWISTED_ROOTS || asset == ASSET_UPLAND_HERBS
        ? ITEM_FORAGED_HERBS : ITEM_CAVE_MUSHROOM;
}

// Approach small plants from their open southern side, outside the solid base.
float forageApproachY(uint16_t index) {
    return worldProps[index].y + (worldProps[index].asset == ASSET_APPLE_TREE ? 12.0f : 8.0f);
}

bool visibleActionEffect(const ActionEffect &effect, uint32_t now) {
    return actionEffectActive(effect,now) && effect.hero==runtimeHero
        && effect.chunkX==progress.chunkX && effect.chunkY==progress.chunkY
        && effect.cave==insideCave && !insideShop && !insideTownBank;
}
void beginActionEffect(ActionEffectKind kind, float x, float y) {
    ActionEffect effect;
    effect.kind=kind;effect.started=millis();effect.x=x;effect.y=y;
    effect.hero=runtimeHero;effect.chunkX=progress.chunkX;effect.chunkY=progress.chunkY;
    effect.cave=insideCave;queueActionEffect(actionEffects,effect);
}

void beginGatherVisual(GatherKind kind, int16_t prop, float x, float y, uint32_t now) {
    gatherVisual = {kind, now, prop, x, y, px, py};
    beginActionEffect(kind==GATHER_CHOP ? ACTION_CHIPS : kind==GATHER_MINE ? ACTION_RUNES : ACTION_LEAVES,x,y);
}

void updateOutdoorForaging(uint32_t now) {
    for(uint16_t i=0;i<WORLD_PROP_COUNT;i++) {
        if(!isForageProp(worldProps[i].asset)) continue;
        ForageState &state=forageStates[i];
        if(!state.active && timeReached(now,state.respawnAt)) state.active=true;
        if(!state.active || hypotf(px-worldProps[i].x,py-forageApproachY(i))>11) continue;
        uint8_t item=forageItemForProp(worldProps[i].asset);
        if(item==ITEM_APPLE && preferredSkill==PREFER_WOODCUTTING && !heroManual()
            && !seekingCampfireFuel) continue;
        if(!inventoryRoomFor(item)) continue;
        WorldChunkCoord chunk = {progress.chunkX, progress.chunkY};
        uint8_t yield = item == ITEM_APPLE ? 2 : worldProps[i].asset == ASSET_QUARRY_COPPER_OUTCROP ? 3 : chunkForageYield(chunk);
        uint16_t gathered = std::min<uint16_t>(yield, 999 - inventoryCount(item));
        if (gathered == 0) continue;
        setInventoryCount(item,inventoryCount(item)+gathered); state.active=false; state.respawnAt=now+FORAGE_RESPAWN_MS;
        beginGatherVisual(GATHER_FORAGE, i, worldProps[i].x, forageApproachY(i), now);
        if (forageTarget == (int16_t)i) forageTarget = -1;
        uint16_t xp = item == ITEM_APPLE ? 0 : (item==ITEM_FORAGED_HERBS?8:12) * gathered;
        if (xp) gainForagingXp(xp);
        if (item == ITEM_FORAGED_HERBS && (progress.learnedSpells & SPELL_MEND)
            && progress.woodlandBalm < 99 && random(100) < 30) {
            progress.woodlandBalm++;
            tell("Found woodland balm.\nMend material +1");
            if (telemetryEnabled) telemetryText("spell_material_found", "woodland_balm");
        }
        challengeRecordSuccess(challengeDrive, 1 + chunkResourceBonus(chunk));
        if (telemetryEnabled) telemetryRecord("forage_harvest",
            "\"node\":%u,\"item\":%u,\"name\":\"%s\",\"resource_tier\":%u,"
            "\"yield\":%u,\"carried\":%u,\"xp_award\":%u,\"x\":%.1f,\"y\":%.1f,"
            "\"chunk_x\":%d,\"chunk_y\":%d",
            i, item, itemNames[item], chunkBiomeTier(chunk), gathered, inventoryCount(item), xp,
            (double)worldProps[i].x, forageApproachY(i), chunk.x, chunk.y);
    }
}

bool chooseForagingTarget(float &goalX, float &goalY) {
    if (rejectedForageTarget >= 0 && timeReached(gameMillis(), forageTargetRetryAt)) {
        rejectedForageTarget = -1;
    }
    if (forageTarget >= 0 && forageTarget < WORLD_PROP_COUNT
        && forageTarget != rejectedForageTarget
        && isForageProp(worldProps[forageTarget].asset)) {
        ForageState &state = forageStates[forageTarget];
        if (!state.active && timeReached(gameMillis(), state.respawnAt)) state.active = true;
        uint8_t item = forageItemForProp(worldProps[forageTarget].asset);
        if (inventoryRoomFor(item)) {
            goalX = worldProps[forageTarget].x;
            goalY = forageApproachY(forageTarget);
            return true;
        }
    }
    forageTarget = -1;
    float best = 1e9f;
    for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) {
        if ((int16_t)i == rejectedForageTarget) continue;
        if (!isForageProp(worldProps[i].asset)) continue;
        ForageState &state = forageStates[i];
        if (!state.active && timeReached(gameMillis(), state.respawnAt)) state.active = true;
        uint8_t item = forageItemForProp(worldProps[i].asset);
        if (!state.active || !inventoryRoomFor(item)) continue;
        float distance = hypotf(px - worldProps[i].x, py - worldProps[i].y);
        if (distance < best) {
            best = distance;
            forageTarget = i;
            goalX = worldProps[i].x;
            goalY = forageApproachY(i);
        }
    }
    if (forageTarget >= 0) return true;

    best = 1e9f;
    for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) {
        if ((int16_t)i == rejectedForageTarget) continue;
        if (!isForageProp(worldProps[i].asset)) continue;
        uint8_t item = forageItemForProp(worldProps[i].asset);
        if (!inventoryRoomFor(item)) continue;
        float distance = hypotf(px - worldProps[i].x, py - worldProps[i].y);
        if (distance < best) {
            best = distance;
            forageTarget = i;
            goalX = worldProps[i].x;
            goalY = forageApproachY(i);
        }
    }
    return forageTarget >= 0;
}

bool chooseAppleTreeTarget(float &goalX, float &goalY) {
    float best = 1e9f;
    int16_t bestIndex = -1;
    for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) {
        if (worldProps[i].asset != ASSET_APPLE_TREE) continue;
        ForageState &state = forageStates[i];
        if (!state.active && timeReached(gameMillis(), state.respawnAt)) state.active = true;
        if (!state.active || !inventoryRoomFor(ITEM_APPLE)) continue;
        float distance = hypotf(px - worldProps[i].x, py - forageApproachY(i));
        if (distance < best) { best = distance; bestIndex = i; }
    }
    if (bestIndex < 0) return false;
    forageTarget = bestIndex;
    goalX = worldProps[bestIndex].x;
    goalY = forageApproachY(bestIndex);
    return true;
}

bool chooseRunestoneTarget(float &goalX, float &goalY) {
    if (runestoneTarget >= 0 && runestoneTarget < WORLD_PROP_COUNT
        && isRunestoneProp(worldProps[runestoneTarget].asset)) {
        ForageState &state = forageStates[runestoneTarget];
        if (!state.active && timeReached(gameMillis(), state.respawnAt)) {
            state.active = true;
            runestoneHits[runestoneTarget] = 0;
        }
        if (state.active && inventoryRoomFor(ITEM_RUNESTONE)) {
            goalX = worldProps[runestoneTarget].x;
            goalY = worldProps[runestoneTarget].y + 30;
            return true;
        }
    }
    runestoneTarget = -1;
    float best = 1e9f;
    for (uint16_t index = 0; index < WORLD_PROP_COUNT; index++) {
        if (!isRunestoneProp(worldProps[index].asset)) continue;
        ForageState &state = forageStates[index];
        if (!state.active && timeReached(gameMillis(), state.respawnAt)) {
            state.active = true;
            runestoneHits[index] = 0;
        }
        if (!state.active || !inventoryRoomFor(ITEM_RUNESTONE)) continue;
        float x = worldProps[index].x, y = worldProps[index].y + 30;
        float distance = hypotf(px - x, py - y);
        if (distance < best) {
            best = distance;
            runestoneTarget = index;
            goalX = x;
            goalY = y;
        }
    }
    return runestoneTarget >= 0;
}

void buildXpTable() {
    buildSkillXpTable(xpTable);
}

uint8_t levelForXp(uint32_t xp) {
    return skillLevelForXp(xp, xpTable);
}

uint8_t skillLevel(Skill skill) {
    return levelForXp(progress.skillXp[skill]);
}

uint8_t maxPlayerHp() {
    return maximumHitpoints(skillLevel(SKILL_HITPOINTS));
}

uint8_t clothArmorRating() {
    return gearArmor(progress,GEAR_HEAD)+gearArmor(progress,GEAR_CHEST)+gearArmor(progress,GEAR_LEGS);
}

Skill styleSkill() {
    if (progress.style == STYLE_MELEE) return SKILL_ATTACK;
    if (progress.style == STYLE_RANGED) return SKILL_RANGED;
    return SKILL_MAGIC;
}

const char *styleName() {
    if (progress.style == STYLE_MELEE) return "Melee";
    if (progress.style == STYLE_RANGED) return "Ranged";
    return "Magic";
}

float playerAttackRange() {
    if (progress.style == STYLE_MELEE) return wieldingSpear(progress) ? 30.0f : gameRules::MELEE_RANGE;
    if (progress.style == STYLE_RANGED)
        return progressionEquipmentActive(ITEM_YEW_BOW) ? gameRules::YEW_BOW_RANGE : gameRules::RANGED_RANGE;
    return gameRules::MAGIC_RANGE;
}

uint16_t playerAttackDelay() {
    uint8_t slot=progress.style==STYLE_MELEE?GEAR_SWORD:progress.style==STYLE_RANGED?GEAR_BOW:GEAR_STAFF;
    const auto *g=gearDefinition(equippedItem(progress,slot));
    return g && g->delay ? g->delay : 1200;
}

bool strengthActive(uint32_t now) {
    return strengthUntil != 0 && !timeReached(now, strengthUntil);
}

bool focusActive(uint32_t now) {
    return focusUntil != 0 && !timeReached(now, focusUntil);
}

uint8_t playerMaxHit(uint32_t now) {
    int hit;
    if (progress.style == STYLE_MELEE) {
        hit = 1 + skillLevel(SKILL_STRENGTH) / 4
            + gearPower(progress,GEAR_SWORD);
        if(progressionEquipmentActive(ITEM_STEEL_SWORD))hit+=gameRules::STEEL_SWORD_DAMAGE;
        if(progressionEquipmentActive(ITEM_RUNED_SWORD))hit+=gameRules::RUNED_SWORD_DAMAGE;
        if (strengthActive(now)) hit += gameRules::STRENGTH_BONUS;
    } else if (progress.style == STYLE_RANGED) {
        hit = 1 + skillLevel(SKILL_RANGED) / 4
            + gearPower(progress,GEAR_BOW)
            + (progress.arrows > 0 ? 1 : 0);
        if(progressionEquipmentActive(ITEM_WAR_BOW))hit+=gameRules::WAR_BOW_DAMAGE;
        if(focusActive(now))hit+=gameRules::FOCUS_BONUS;
    } else {
        hit = 2 + skillLevel(SKILL_MAGIC) / 6
            + gearPower(progress,GEAR_STAFF)
            + (progress.runes > 0 ? 1 : 0);
        if(progressionEquipmentActive(ITEM_ELDER_STAFF))hit+=gameRules::ELDER_STAFF_DAMAGE;
        if(progressionEquipmentActive(ITEM_ARCHMAGE_STAFF))hit+=gameRules::ARCHMAGE_STAFF_DAMAGE;
        if(focusActive(now))hit+=gameRules::FOCUS_BONUS;
    }
    return (uint8_t)std::min(hit, 60);
}

uint8_t ratMaxHp(uint8_t level, bool boss = false) {
    return boss ? 45 + level * 3 : 6 + level * 2;
}

uint8_t enemyMaxHp(const Rat &enemy) {
    if (enemy.isChicken) return enemy.level > 1 ? 12 : 3;
    if (enemy.isCaveBear) return caveBearMaxHp(enemy.level);
    const EnemyDefinition &definition = enemyDefinitions[enemy.enemyDefinition];
    uint16_t hp = definition.hpBase + enemy.level * definition.hpPerLevel;
    return (uint8_t)std::min<uint16_t>(hp, 255);
}

uint8_t enemyBaseDamage(const Rat &enemy) {
    const EnemyDefinition &definition = enemyDefinitions[enemy.enemyDefinition];
    uint16_t damage = definition.damageBase
        + enemy.level / definition.damageStepLevels * definition.damagePerStep;
    return (uint8_t)std::min<uint16_t>(damage, 255);
}

uint32_t enemyRespawnDelay(const Rat &enemy, uint32_t worldTimeMs) {
    uint32_t base = enemy.isBoss ? BOSS_RESPAWN_MS
        : enemy.isCaveImp ? CAVE_IMP_RESPAWN_MS
        : enemy.isChicken ? CHICKEN_RESPAWN_MS : RAT_RESPAWN_MS;
    if (enemy.isBoss || enemy.isCaveImp || enemy.isChicken || enemy.isCaveBear
        || enemy.isCampWarden) return base;
    return enemyRespawnForDarkness(base, dayNightState(worldTimeMs).illumination);
}

bool atTownBankChunk() {
    return progress.chunkX==townBank.chunkX && progress.chunkY==townBank.chunkY;
}

bool inCamp() {
    return insideShop || hypotf(px - quietZones[0].x, py - quietZones[0].y) < quietZones[0].radius;
}

bool atCampSeat() {
    return resting && !insideShop && !insideTownBank && !insideCave && hypotf(px - CAMP_SEAT_X, py - CAMP_SEAT_Y) < 5.0f;
}

bool campfireBurning(uint32_t now) {
    return campfireBurnUntil != 0 && !timeReached(now, campfireBurnUntil);
}

constexpr float TOWN_LAMP_REST_RADIUS = 32.0f;

bool townLampsLit() {
    return !insideShop && !insideTownBank && !insideCave
        && dayNightNeedsShelter(dayNightState(progress.worldTimeMs));
}

int nearestTownLamp(float x,float y,float radius) {
    if(!townLampsLit())return -1;
    int best=-1;float distance=radius;
    for(int i=0;i<WORLD_PROP_COUNT;i++) {
        const auto &prop=worldProps[i];
        if(prop.asset!=ASSET_FRONTIER_LANTERN_POST)continue;
        float d=hypotf(x-prop.x,y-prop.y);
        if(d<=distance){distance=d;best=i;}
    }
    return best;
}

bool atTownLamp() {return nearestTownLamp(px,py,TOWN_LAMP_REST_RADIUS)>=0;}

bool chooseTownLampGoal(float &goalX,float &goalY) {
    if(insideTownBank || insideCave || !dayNightNeedsShelter(dayNightState(progress.worldTimeMs)))return false;
    int nearest=nearestTownLamp(px,py,TOWN_LAMP_REST_RADIUS);
    if(nearest>=0){goalX=px;goalY=py;return true;}
    float fromX=insideShop?SHOP_DOOR_X:px,fromY=insideShop?SHOP_DOOR_Y:py;
    float best=1e9f;bool found=false;
    static const int8_t offsets[][2]={{18,8},{-18,8},{0,18},{0,-18}};
    for(int i=0;i<WORLD_PROP_COUNT;i++) {
        const auto &prop=worldProps[i];
        if(prop.asset!=ASSET_FRONTIER_LANTERN_POST)continue;
        for(const auto &offset:offsets) {
            float x=prop.x+offset[0],y=prop.y+offset[1];
            if(!canWalk(x,y))continue;
            float d=hypotf(fromX-x,fromY-y);
            if(d<best){best=d;goalX=x;goalY=y;found=true;}
        }
    }
    return found;
}

bool usingCampfire() {
    return atTownLamp() || (atCampSeat() && campfireBurning(gameMillis()));
}

bool torchOwned() {
    return (progress.nightFlags & NIGHT_TORCH_OWNED) != 0;
}

bool torchInHand() {
    return torchOwned() && !insideShop && !insideTownBank
        && (insideCave || dayNightState(progress.worldTimeMs).illumination < 224);
}

#include "mossgate_runtime.h"

uint8_t combatShieldTier() {
    return torchInHand() || wieldingSpear(progress) ? 0 : gearArmor(progress,GEAR_SHIELD);
}

bool nightShelterRequired() {
    return !insideCave && !insideTownBank && !torchOwned()
        && dayNightNeedsShelter(dayNightState(progress.worldTimeMs));
}

bool nightCampfireAvailable(uint32_t now) {
    return progress.chunkX==0 && progress.chunkY==0
        && (campfireBurning(now) || progress.logs>0 || bankStore.counts[ITEM_LOG]>0);
}

bool shouldShelterWithImp(uint32_t now) {
    if(!nightShelterRequired() || nightCampfireAvailable(now))return false;
    float goalX=0,goalY=0;
    return !chooseTownLampGoal(goalX,goalY);
}

bool nightTorchPurchaseWindow() {
    DayNightState state = dayNightState(progress.worldTimeMs);
    bool approachingDusk = state.phase == DAY_PHASE_DUSK
        || (state.phase == DAY_PHASE_DAY && state.phaseRemainingMs <= 8UL * 60UL * 1000UL);
    return !torchOwned() && approachingDusk
        && progress.gold >= TORCH_PRICE + TORCH_GOLD_RESERVE;
}

bool nightTorchPurchaseReady() {
    return nightTorchPurchaseWindow() && progress.clothChestTier > 0
        && (progress.shieldTier > 0 || spearSelected(progress));
}

const char *dayPhaseName(DayPhase phase) {
    switch (phase) {
        case DAY_PHASE_DUSK: return "dusk";
        case DAY_PHASE_NIGHT: return "night";
        case DAY_PHASE_DAWN: return "dawn";
        default: return "day";
    }
}

uint8_t ambientLightLevel() {
    uint8_t light = insideCave ? NIGHT_LIGHT_LEVEL : dayNightState(progress.worldTimeMs).illumination;
    if (insideShop || insideTownBank) return DAYLIGHT_LEVEL;
    if(atTownLamp())light=std::max<uint8_t>(light,150);
    if (torchOwned()) light = std::max<uint8_t>(light, 160);
    if (usingCampfire() && hypotf(px-CAMPFIRE_X, py-CAMPFIRE_Y) < 80)
        light = std::max<uint8_t>(light, 150);
    return light;
}

uint8_t facing(float dx, float dy) {
    if (fabsf(dx) > fabsf(dy)) return dx > 0 ? 1 : 3;
    return dy > 0 ? 2 : 0;
}

TreeTier treeTier(uint16_t asset) {
    if (asset == ASSET_TREE_DEAD || asset == ASSET_TREE_DEAD_A || asset == ASSET_TREE_DEAD_B) return TREE_NORMAL;
    if (asset == ASSET_FIR_SPARSE || asset == ASSET_FIR_SPARSE_A || asset == ASSET_FIR_SPARSE_B) return TREE_OAK;
    if (asset == ASSET_BIRCH_SAPLING || asset == ASSET_BIRCH_SAPLING_A || asset == ASSET_BIRCH_SAPLING_B) return TREE_MAPLE;
    if (asset == ASSET_FIR_DENSE || asset == ASSET_FIR_DENSE_A || asset == ASSET_FIR_DENSE_B) return TREE_YEW;
    if (asset == ASSET_GLOAM_BLACKWOOD) return TREE_NORMAL;
    if (asset == ASSET_GLOAM_PINE_A || asset == ASSET_GLOAM_PINE_B || asset == ASSET_GLOAM_PINE_C) return TREE_YEW;
    if (asset == ASSET_SLATE_OAK) return TREE_OAK;
    if (asset == ASSET_WINDPINE) return TREE_YEW;
    return TREE_NONE;
}

bool isChoppableTree(uint16_t asset) {
    return treeTier(asset) != TREE_NONE;
}

uint8_t woodcutLevel() {
    return levelForXp(progress.woodcutXp);
}

uint32_t carriedAppleSaleValue() {
    return progress.apples > APPLE_RESERVE
        ? (progress.apples - APPLE_RESERVE) * APPLE_SELL_PRICE : 0;
}

bool needsShopSupplies() {
    if (seekingCampfireFuel && progress.logs == 0
        && progress.gold + progress.saleCredit + carriedAppleSaleValue() >= LOG_PRICE) return true;
    return progress.axeTier == 0 && progress.gold + progress.saleCredit >= AXE_PRICE;
}

bool treeApproach(uint16_t index, float &goalX, float &goalY) {
    const WorldProp &tree = worldProps[index];
    static const int8_t offsets[][2] = {{0, 20}, {20, 0}, {-20, 0}, {0, -20}};
    float best = 1e9f;
    bool found = false;
    for (const auto &offset : offsets) {
        float x = tree.x + offset[0], y = tree.y + offset[1];
        if (!canWalk(x, y)) continue;
        float distance = hypotf(x - px, y - py);
        if (distance < best) {
            best = distance;
            goalX = x;
            goalY = y;
            found = true;
        }
    }
    return found;
}

// Each wizard occupies a deterministic authored tree, never chopped.
int wizardTreeIndex() {
    if ((progress.chunkX || progress.chunkY)
        && chunkBiomeTier({progress.chunkX, progress.chunkY}) != 3) return -1;
    static const WorldProp *wizardProps = nullptr;
    static int wizardTree = -1;
    if (wizardProps == worldProps) return wizardTree;
    int best = -1;
    float distance = 1e9f;
    for (int i = 0; i < WORLD_PROP_COUNT; ++i) {
        const auto &tree = worldProps[i];
        if (!isChoppableTree(tree.asset) || !canWalk(tree.x, tree.y + 22)) continue;
        float d = hypotf(tree.x - WORLD_SPAWN_X, tree.y - WORLD_SPAWN_Y);
        if (d < distance) { distance = d; best = i; }
    }
    wizardProps = worldProps;
    wizardTree = best;
    return best;
}

bool chooseTree(float &goalX, float &goalY) {
    float best = 1e9f;
    int16_t bestTree = -1;
    TreeTier bestTier = TREE_NONE;
    float bestX = 0, bestY = 0;
    for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) {
        if (!isChoppableTree(worldProps[i].asset) || treeStates[i].chopped || i == wizardTreeIndex()) continue;
        TreeTier tier = treeTier(worldProps[i].asset);
        if (woodcutLevel() < treeTierInfo[tier].requiredLevel) continue;
        // Fuel errands need ordinary logs; valuable timber is never firewood.
        if(seekingCampfireFuel && tier!=TREE_NORMAL)continue;
        if(!inventoryRoomFor(treeLogItem(tier)))continue;
        float x, y;
        if (!treeApproach(i, x, y)) continue;
        float distance = hypotf(x - px, y - py);
        if (tier > bestTier || (tier == bestTier && distance < best)) {
            best = distance;
            bestTree = i;
            bestTier = tier;
            bestX = x;
            bestY = y;
        }
    }
    if (bestTree < 0) return false;
    chopTarget = bestTree;
    goalX = bestX;
    goalY = bestY;
    return true;
}

void resetProgress() {
    uint32_t worldTimeMs = progress.worldTimeMs % DAY_CYCLE_MS;
    initializeLevelOne(progress, WORLD_SPAWN_X, WORLD_SPAWN_Y);
    progress.worldTimeMs = worldTimeMs;
    progress.style = STYLE_MELEE;
    if (hasForemanAxe() && progress.axeTier != 3) progress.axeTier = 2;
}

bool loadProgress() {
    SaveBlob blob;
    if(storage.getBytesLength("save")!=sizeof(blob)
        || storage.getBytes("save",&blob,sizeof(blob))!=sizeof(blob)
        || blob.magic!=SAVE_MAGIC || blob.version!=SAVE_VERSION)return false;
    progress=blob.progress;
    progress.learnedSpells &= SPELL_MEND | SPELL_FIREBLAST;
    progress.woodlandBalm = std::min<uint16_t>(99, progress.woodlandBalm);
    progress.emberDust = std::min<uint16_t>(99, progress.emberDust);
    for(auto &count:progress.frontierMaterials)count=std::min<uint16_t>(999,count);
    progress.gold = std::min(progress.gold, GOLD_CAP);
    progress.saleCredit = std::min<uint16_t>(progress.saleCredit, 9999);
    progress.swordTier = std::min<uint8_t>(progress.swordTier, 17);
    progress.shieldTier = std::min<uint8_t>(progress.shieldTier, MAX_EQUIPMENT_TIER);
    progress.bowTier = std::min<uint8_t>(progress.bowTier, 16);
    progress.staffTier = std::min<uint8_t>(progress.staffTier, 16);
    progress.logs = std::min<uint16_t>(progress.logs, 99);
    progress.mushrooms = std::min<uint16_t>(progress.mushrooms, 999);
    progress.ladderDiscovered = progress.ladderDiscovered ? 1 : 0;
    progress.foragingXp = std::min<uint32_t>(progress.foragingXp, 200000000);
    progress.herbs = std::min<uint16_t>(progress.herbs, 999);
    progress.flint = std::min<uint16_t>(progress.flint, 999);
    progress.runestones = std::min<uint16_t>(progress.runestones, 999);
    progress.clothChestTier = std::min<uint32_t>(progress.clothChestTier, 19);
    progress.clothPantsTier = std::min<uint32_t>(progress.clothPantsTier, 3);
    progress.chickenFeathers = std::min<uint32_t>(progress.chickenFeathers, 999);
    progress.chickenHat = std::min<uint32_t>(progress.chickenHat, 18);
    progress.chickenPants = std::min<uint32_t>(progress.chickenPants, 16);
    progress.discoveryFlags &= DEADFALL_FOUND | DEADFALL_CLEARED | DEADFALL_CLAIMED | MOSSGATE_REACHED | MOSSGATE_INN_WELCOME;
    if(progress.discoveryFlags&MOSSGATE_INN_WELCOME)progress.discoveryFlags|=MOSSGATE_REACHED;
    if (progress.discoveryFlags & DEADFALL_CLAIMED) progress.discoveryFlags |= DEADFALL_CLEARED;
    if (progress.discoveryFlags & DEADFALL_CLEARED) progress.discoveryFlags |= DEADFALL_FOUND;
    progress.axeTier = std::min<uint8_t>(progress.axeTier, 3);
    if (progress.style >= STYLE_COUNT) progress.style = STYLE_MELEE;
    uint8_t maximum = maxPlayerHp();
    if (progress.hp == 0) progress.hp = std::max<uint8_t>(1, maximum / 2);
    if (progress.hp > maximum) progress.hp = maximum;
    selectSurfaceWorldMap(progress.chunkX,progress.chunkY);
    if (!canWalk(progress.x, progress.y)) {
        progress.x = WORLD_SPAWN_X;
        progress.y = WORLD_SPAWN_Y;
    }
    uint8_t savedPreference = storage.getUChar("activity", progress.style == STYLE_RANGED
        ? PREFER_RANGED : progress.style == STYLE_MAGIC ? PREFER_MAGIC : PREFER_ATTACK);
    preferredSkill = savedPreference < PREFERRED_SKILL_COUNT
        ? (PreferredSkill)savedPreference : PREFER_ATTACK;
    return true;
}

void saveProgress(uint32_t now) {
    PERF_SCOPE(save);
    progress.x = insideTownBank ? (uint16_t)bankExteriorX : insideShop ? SHOP_DOOR_X : insideCave ? (uint16_t)CAVE_APPROACH_X : (uint16_t)px;
    progress.y = insideTownBank ? (uint16_t)bankExteriorY : insideShop ? SHOP_DOOR_Y : insideCave ? (uint16_t)CAVE_APPROACH_Y : (uint16_t)py;
    SaveBlob blob = {SAVE_MAGIC, SAVE_VERSION, progress};
    size_t written = storage.putBytes("save", &blob, sizeof(blob));
    size_t preferenceWritten = storage.putUChar("activity", preferredSkill);
    if (telemetryEnabled) telemetryRecord("save_progress", "\"success\":%s,\"version\":%u",
        written == sizeof(blob) && preferenceWritten == sizeof(uint8_t) ? "true" : "false", SAVE_VERSION);
    saveHeroRoster();
    lastCheckpointWallAt = millis();
    saveDirty = false;
    saveSoon = false;
    lastSaveAt = now;
}

bool grantSkillXp(Skill skill, uint32_t amount) {
    uint8_t oldLevel = skillLevel(skill);
    uint32_t beforeXp = progress.skillXp[skill];
    progress.skillXp[skill] = std::min<uint32_t>(200000000, progress.skillXp[skill] + amount);
    if (telemetryEnabled) telemetryRecord("xp", "\"skill\":\"%s\",\"gain\":%lu,\"xp\":%lu",
        skillNames[skill], (unsigned long)(progress.skillXp[skill] - beforeXp),
        (unsigned long)progress.skillXp[skill]);
    saveDirty = true;
    uint8_t newLevel = skillLevel(skill);
    if (newLevel <= oldLevel) return false;
#ifdef CARDPUTER_HOLLOWROAD
    static uint32_t lastLevelRosterSaveAt = 0;
    uint32_t wallNow = millis();
    if (wallNow - lastLevelRosterSaveAt >= 5000 || !storage.isKey("heroes")) {
        saveHeroRoster();
        lastLevelRosterSaveAt = wallNow;
    }
#endif

    if (skill == SKILL_HITPOINTS) {
        progress.hp = (uint8_t)std::min<int>(maxPlayerHp(), progress.hp + newLevel - oldLevel);
    }
    tellf("%s level %u!", skillNames[skill], newLevel);
    PERF_LOG("E t=%lu level hero=%s skill=%s level=%u\n", (unsigned long)millis(),
             heroes[runtimeHero].name, skillNames[skill], newLevel);
    saveSoon = true;
    return true;
}

Skill actualTrainingSkill() {
    if (progress.style == STYLE_MELEE
        && (preferredSkill == PREFER_RANGED || preferredSkill == PREFER_MAGIC)) return SKILL_ATTACK;
    if (progress.style == STYLE_RANGED && preferredSkill == PREFER_MAGIC) return SKILL_RANGED;
    return (Skill)preferredCombatSkill(preferredSkill);
}

bool awardDamageXp(uint8_t damage) {
    bool leveled = false;
    if (progress.style == STYLE_MELEE) {
        leveled |= grantSkillXp(actualTrainingSkill(), damage * 4);
    } else {
        leveled |= grantSkillXp(styleSkill(), damage * 4);
    }
    leveled |= grantSkillXp(SKILL_HITPOINTS, damage * 4 / 3);
    return leveled;
}

int8_t runeKeeperEncounterIndex() {
    float best = 1e9f;
    int8_t bestIndex = -1;
    for (uint8_t index = 0; index < ENCOUNTER_COUNT; index++) {
        if (encounters[index].enemyDefinition != ENEMY_WOOD_RAT) continue;
        for (uint16_t prop = 0; prop < WORLD_PROP_COUNT; prop++) {
            if (!isRunestoneProp(worldProps[prop].asset)) continue;
            float distance = hypotf(encounters[index].x - worldProps[prop].x,
                                    encounters[index].y - worldProps[prop].y);
            if (distance < best) { best = distance; bestIndex = index; }
        }
    }
    return bestIndex;
}

bool atLoggingCampChunk() {
    return !insideShop && !insideTownBank && !insideCave && progress.chunkX == loggingCamp.chunkX && progress.chunkY == loggingCamp.chunkY;
}

bool atOldQuarryChunk() {
    return !insideShop && !insideTownBank && !insideCave
        && progress.chunkX == -3 && progress.chunkY == 2;
}

bool shadowEncounter(const Rat &rat, uint8_t index) {
    return !atGraveyardMap() && index == 2 && rat.enemyDefinition == 0 && !rat.isBoss
        && !rat.isRuneKeeper && !rat.isCampWarden && !rat.isQuarryBoss;
}

bool isShadow(const Rat &rat) {
    return rat.isHumanoid && rat.enemyDefinition == 0 && !rat.isBoss
        && !rat.isRuneKeeper && !rat.isCampWarden && !rat.isQuarryBoss
        && !rat.isCaveImp && !rat.isCaveBear && !rat.isChicken;
}

bool shadowLightAt(float x, float y, uint32_t now, float &lightX, float &lightY) {
    bool found = false;
    float nearest = 1e9f;
    auto consider = [&](float sourceX, float sourceY, float radius) {
        float distance = hypotf(x - sourceX, y - sourceY);
        if (distance < radius && distance < nearest) {
            nearest = distance;
            lightX = sourceX;
            lightY = sourceY;
            found = true;
        }
    };
    if (torchInHand()) consider(px, py, 36.0f);
    if (campfireBurning(now)) consider(CAMPFIRE_X, CAMPFIRE_Y, 44.0f);
    consider(SHOP_DOOR_X - 19, SHOP_DOOR_Y - 14, 25.0f);
    if (atTownBankChunk()) consider(townBank.doorX - 20, townBank.doorY - 14, 32.0f);
    if (townLampsLit()) {
        for (uint16_t index = 0; index < WORLD_PROP_COUNT; index++) {
            const auto &prop = worldProps[index];
            if (prop.asset == ASSET_FRONTIER_LANTERN_POST) consider(prop.x, prop.y, 40.0f);
        }
    }
    return found;
}

void spawnRat(uint8_t index, uint32_t now, bool graveRisen=false) {
    Rat &rat = rats[index];
    WorldChunkCoord currentChunk = {progress.chunkX, progress.chunkY};
    uint8_t tier = chunkBiomeTier(currentChunk);
    uint8_t requestedDefinition = encounters[index].enemyDefinition;
    const EnemyDefinition &definition = enemyDefinitions[requestedDefinition];
    rat.isBoss = definition.boss
        && (!definition.rareSiteOnly || tier == 0 || chunkHasBossRareSite(currentChunk));
    rat.enemyDefinition = definition.boss && !rat.isBoss ? 0 : requestedDefinition;
    rat.isCaveBear = false;
    rat.isCaveImp = false;
    rat.isChicken = false;
    rat.isRooster = false;
    rat.isCampWarden = atLoggingCampChunk() && index == loggingCamp.encounter;
    rat.isQuarryBoss = atOldQuarryChunk() && index == 7;
    if (rat.isQuarryBoss) {
        rat.isBoss = true;
        rat.enemyDefinition = requestedDefinition;
    }
    rat.isRuneKeeper = rat.enemyDefinition==0 && !rat.isBoss && index == runeKeeperEncounterIndex()
        && runeKeeperAppears((uint8_t)random(100));
    if (rat.isCampWarden) rat.isRuneKeeper = false;
    if (rat.isQuarryBoss) rat.isRuneKeeper = false;
    uint8_t baseLevel = rat.isBoss ? 10 : (uint8_t)(index + 1);
    rat.level = worldEncounterBonuses
        ? (uint8_t)std::min(30, baseLevel + worldEncounterBonuses[index])
        : fixedEncounterLevel(index, rat.isBoss, currentChunk);
    if (rat.isRuneKeeper) rat.level = std::min<uint8_t>(30, rat.level + 2);
    rat.hp = enemyMaxHp(rat);
    if (rat.isCampWarden) { rat.level = 6; rat.hp = enemyMaxHp(rat); }
    rat.x = encounters[index].x;
    rat.y = encounters[index].y;
    rat.alive = true;
    if (rat.isCampWarden && (progress.discoveryFlags & DEADFALL_CLEARED)) rat.alive = false;
    rat.engaged = false;
    rat.walking = false;
    rat.direction = 2;
    rat.isHumanoid = rat.isQuarryBoss || rat.enemyDefinition==3 || rat.isRuneKeeper
        || (shadowEncounter(rat, index) && dayNightState(progress.worldTimeMs).phase == DAY_PHASE_NIGHT);
    if (rat.isCampWarden) rat.isHumanoid = true;
    rat.warned = false;
    rat.attackAt = now + (rat.isBoss || rat.enemyDefinition != 0
        ? enemyDefinitions[rat.enemyDefinition].attackIntervalMs : 1200);
    rat.biteAt = 0;
    rat.tongueAt = 0; rat.nextTongueAt = now + 1500; rat.tongueResolved = false;
    if ((rat.enemyDefinition==ENEMY_GRAVE_REVENANT || rat.enemyDefinition==ENEMY_BONE_STALKER) && !graveRisen) {
        rat.alive=false;
        rat.respawnAt=now+8000+index*4000;
    }
}

#include "graveyard_runtime.h"

void spawnChicken(uint8_t slot, uint32_t now) {
    Rat &chicken = rats[CHICKEN_START + slot];
    chicken = {};
    uint8_t tier = chunkBiomeTier({progress.chunkX, progress.chunkY});
    chicken.alive = tier == 0 || tier == 3;
    chicken.isChicken = true;
    chicken.isRooster = tier == 3 && slot == CHICKEN_COUNT - 1;
    chicken.level = tier == 3 ? 6 : 1;
    chicken.hp = enemyMaxHp(chicken);
    chicken.x = chickenSpawns[slot].x;
    chicken.y = chickenSpawns[slot].y;
    chicken.direction = slot & 1 ? 1 : 3;
    chicken.attackAt = now + 2500;
}

void resetChunkRuntime(uint32_t now) {
    for (auto &shot : bowVisuals) shot = {};
    clearGatherVisuals();
    for (auto &tree : treeStates) tree = {};
    for (uint16_t index = 0; index < WORLD_PROP_COUNT; index++)
        forageStates[index] = {isForageProp(worldProps[index].asset) || isRunestoneProp(worldProps[index].asset), 0};
    memset(runestoneHits, 0, sizeof(runestoneHits));
    for (auto &item : groundItems) item = {};
    for (uint8_t index = 0; index < ENCOUNTER_COUNT; index++) spawnRat(index, now);
    for (uint8_t slot = 0; slot < CHICKEN_COUNT; slot++) spawnChicken(slot, now);
    for (uint8_t index = CAVE_IMP_START; index < ENEMY_COUNT; index++) rats[index] = {};
    campfireBurnUntil = 0;
    chopTarget = -1;
}

bool cacheCurrentChunkRuntime() {
    PERF_SCOPE(chunkWrite);
#ifdef CARDPUTER_HOLLOWROAD
    if (chunkCacheFault) return false;
    WorldChunkCoord chunk{progress.chunkX, progress.chunkY};
    int slot = chunkCacheIndex.choose(chunk);
    uint8_t version = chunkCacheIndex.version(slot) ^ 1;
    ChunkRuntimeSnapshot &snapshot = chunkRuntimeCache[0];
#else
    int slot = -1;
    for (uint8_t index = 0; index < CHUNK_RUNTIME_CACHE_SIZE; index++) {
        if (chunkRuntimeCache[index].used
            && chunkRuntimeCache[index].chunkX == progress.chunkX
            && chunkRuntimeCache[index].chunkY == progress.chunkY) {
            slot = index;
            break;
        }
        if (!chunkRuntimeCache[index].used) slot = index;
    }
    if (slot < 0) {
        slot = 0;
        for (uint8_t index = 1; index < CHUNK_RUNTIME_CACHE_SIZE; index++)
            if (chunkRuntimeCache[index].lastVisited < chunkRuntimeCache[slot].lastVisited) slot = index;
    }
    ChunkRuntimeSnapshot &snapshot = chunkRuntimeCache[slot];
#endif
    snapshot.used = true;
    snapshot.chunkX = progress.chunkX;
    snapshot.chunkY = progress.chunkY;
    snapshot.lastVisited = ++chunkRuntimeClock;
    for (auto &enemy : rats) {
        enemy.engaged = false;
        enemy.walking = false;
    }
    memcpy(snapshot.trees, treeStates, sizeof(treeStates));
    memcpy(snapshot.forage, forageStates, sizeof(forageStates));
    memcpy(snapshot.runestoneHits, runestoneHits, sizeof(runestoneHits));
    memcpy(snapshot.enemies, rats, sizeof(rats));
    memcpy(snapshot.groundItems, groundItems, sizeof(groundItems));
    snapshot.campfireBurnUntil = campfireBurnUntil;
#ifdef CARDPUTER_HOLLOWROAD
    if (!SD.exists("/hollowroad") && !SD.mkdir("/hollowroad")) {
        chunkCacheFault = true;
        tell("Game cache SD error");
        return false;
    }
    char path[40];
    snprintf(path, sizeof(path), "/hollowroad/chunk_%d_%u.bin", slot, version);
    errno = 0;
    File file = SD.open(path, FILE_WRITE);
    if (!file || file.write(reinterpret_cast<const uint8_t*>(&snapshot), sizeof(snapshot)) != sizeof(snapshot)) {
        file.close();
        chunkCacheFault = true;
        tell("Game cache SD error");
        return false;
    }
    file.flush();
    bool ok = !file.getWriteError() && errno == 0;
    file.close();
    if (!ok) {
        chunkCacheFault = true;
        tell("Game cache SD error");
        return false;
    }
    chunkCacheIndex.commit(slot, chunk, version);
#endif
    return true;
}

bool loadChunkRuntime(uint32_t now);

#ifdef CARDPUTER_HOLLOWROAD
struct NavFlagCache {
    bool used;
    int16_t chunkX, chunkY;
    uint32_t lastUsed;
    uint8_t flags[NAV_CELLS];
};
// Navigation reuse is bounded independently of future roster growth.
constexpr uint8_t NAV_FLAG_CACHE_SIZE = 4;
NavFlagCache navFlagCache[NAV_FLAG_CACHE_SIZE];
uint32_t navFlagClock = 0;
#endif

// Full navInit scans every collision shape per cell, which stalls the ESP32 for about a second.
void initNavForCurrentChunk() {
    // Dynamic gates cannot reuse flags captured under another sky phase.
    if (atGraveyardMap()) { navInit(nav); return; }
#ifdef CARDPUTER_HOLLOWROAD
    NavFlagCache *slot = &navFlagCache[0];
    for (auto &entry : navFlagCache) {
        if (entry.used && entry.chunkX == progress.chunkX && entry.chunkY == progress.chunkY) {
            memcpy(nav.flags, entry.flags, sizeof(nav.flags));
            nav.goalCell = -1;
            entry.lastUsed = ++navFlagClock;
            return;
        }
        if (!entry.used || (slot->used && entry.lastUsed < slot->lastUsed)) slot = &entry;
    }
    navInit(nav);
    slot->used = true;
    slot->chunkX = progress.chunkX;
    slot->chunkY = progress.chunkY;
    slot->lastUsed = ++navFlagClock;
    memcpy(slot->flags, nav.flags, sizeof(slot->flags));
#else
    navInit(nav);
#endif
}

bool activateHeroRuntime(uint8_t index, uint32_t now) {
    if (index >= HERO_COUNT) return false;
    if (runtimeHero == index) return true;
    bool returningToControlled = index == activeHero;
    WorldChunkCoord previousChunk{progress.chunkX, progress.chunkY};
    captureHero(heroes[runtimeHero]);
    captureHeroBank(runtimeHero);
    sharedDiscoveryFlags |= heroes[runtimeHero].progress.discoveryFlags;
    bool changesChunk = heroes[index].progress.chunkX != previousChunk.x
        || heroes[index].progress.chunkY != previousChunk.y;
    if (changesChunk && !cacheCurrentChunkRuntime()) return false;
    restoreHero(heroes[index]);
    restoreHeroBank(index);
    runtimeHero = index;
    if (changesChunk) {
        selectSurfaceWorldMap(progress.chunkX, progress.chunkY);
        initNavForCurrentChunk();
        if (!loadChunkRuntime(now)) {
            captureHero(heroes[runtimeHero]);
            captureHeroBank(runtimeHero);
            runtimeHero = activeHero;
            restoreHero(heroes[runtimeHero]);
            restoreHeroBank(runtimeHero);
            selectSurfaceWorldMap(progress.chunkX, progress.chunkY);
            initNavForCurrentChunk();
            loadChunkRuntime(now);
            return false;
        }
    }
    px = heroes[index].x;
    py = heroes[index].y;
    if (!insideShop && !insideCave && !insideTownBank) recoverSurfacePosition(px, py);
    if (returningToControlled) {
        bankOpen = false;
        automaticBanking = false;
        inventoryOpen = false;
    }
    hasRendered = false;
    return true;
}

bool switchControlledHeroTo(uint8_t next, uint32_t now) {
    if (next >= HERO_COUNT || next == activeHero) return false;
    if (!heroes[next].alive) initializeFreshHero(heroes[next], now);
    captureHero(heroes[activeHero]);
    saveProgress(now);
    saveBank();
    if (!activateHeroRuntime(next, now)) return false;
    activeHero = next;
#ifdef CARDPUTER_HOLLOWROAD
    interactionPanel=InteractionPanel::NONE;
    manualInnRest=false;
#endif
    for (auto &shot:bowVisuals) shot={};
    saveHeroRoster();
    PERF_LOG("E t=%lu switch hero=%s\n", (unsigned long)millis(), heroes[activeHero].name);
    tellf("Now controlling %s.", heroes[activeHero].name);
    return true;
}

bool switchControlledHero(uint32_t now) {
    return switchControlledHeroTo((activeHero + 1) % HERO_COUNT, now);
}

void handoffInnHero(uint32_t now) {
    uint8_t sleeper = innHandoffHero;
    innHandoffHero = HERO_COUNT;
    if (sleeper != activeHero || runtimeHero != activeHero || !mossgateInnSleeping[sleeper]) return;
    int bestScore = -1;
    uint8_t best = HERO_COUNT;
    for (uint8_t offset = 1; offset < HERO_COUNT; ++offset) {
        uint8_t candidate = (activeHero + offset) % HERO_COUNT;
        const HeroRuntime &hero = heroes[candidate];
        if (!hero.alive || !hero.progress.hp || mossgateInnSleeping[candidate]) continue;
        int score = hero.insideShop || hero.insideTownBank ? 0 : 1;
        if (hero.progress.chunkX == progress.chunkX && hero.progress.chunkY == progress.chunkY
            && !hero.insideShop && !hero.insideTownBank && !hero.insideCave) {
            for (const auto &enemy : rats)
                if (enemy.alive && enemy.engaged && hypotf(enemy.x - hero.x, enemy.y - hero.y) < 60) {
                    score = 2;
                    break;
                }
        }
        if (score > bestScore) { bestScore = score; best = candidate; }
    }
    if (best < HERO_COUNT) switchControlledHeroTo(best, now);
}

bool loadChunkRuntime(uint32_t now) {
    PERF_SCOPE(chunkRead);
#ifdef CARDPUTER_HOLLOWROAD
    int slot = chunkCacheIndex.find({progress.chunkX, progress.chunkY});
    if (slot >= 0) {
        char path[40];
        snprintf(path, sizeof(path), "/hollowroad/chunk_%d_%u.bin", slot, chunkCacheIndex.version(slot));
        File file = SD.open(path, FILE_READ);
        ChunkRuntimeSnapshot &snapshot = chunkRuntimeCache[0];
        bool ok = file && file.read(reinterpret_cast<uint8_t*>(&snapshot), sizeof(snapshot)) == sizeof(snapshot);
        file.close();
        if (!ok || !snapshot.used || snapshot.chunkX != progress.chunkX || snapshot.chunkY != progress.chunkY) {
            chunkCacheFault = true;
            tell("Game cache SD error");
            return false;
        }
#else
    for (uint8_t index = 0; index < CHUNK_RUNTIME_CACHE_SIZE; index++) {
        ChunkRuntimeSnapshot &snapshot = chunkRuntimeCache[index];
        if (!snapshot.used || snapshot.chunkX != progress.chunkX || snapshot.chunkY != progress.chunkY) continue;
#endif
        clearGatherVisuals();
        memcpy(treeStates, snapshot.trees, sizeof(treeStates));
        memcpy(forageStates, snapshot.forage, sizeof(forageStates));
        memcpy(runestoneHits, snapshot.runestoneHits, sizeof(runestoneHits));
        memcpy(rats, snapshot.enemies, sizeof(rats));
        memcpy(groundItems, snapshot.groundItems, sizeof(groundItems));
        campfireBurnUntil = snapshot.campfireBurnUntil;
    #ifdef CARDPUTER_HOLLOWROAD
        chunkCacheIndex.touch(slot);
    #else
        snapshot.lastVisited = ++chunkRuntimeClock;
    #endif
        chopTarget = -1;
        materializeDeathLootSites();
        updateGraveyard(now,true);
        return true;
    }
    resetChunkRuntime(now);
    materializeDeathLootSites();
    updateGraveyard(now,true);
        return true;
}

bool transitionWorldChunk(float moveX, float moveY, uint32_t now) {
    if (insideShop || insideTownBank || insideCave) return false;
    ChunkTransition transition{};
    WorldChunkCoord currentChunk = {progress.chunkX, progress.chunkY};
    if (!chunkExitTransition(currentChunk, px, py, moveX, moveY, transition)) return false;

    if (!cacheCurrentChunkRuntime()) return false;
    const float previousX = px, previousY = py;
    const uint8_t previousBankChest = activeBankChest;
    progress.chunkX += transition.chunkDx;
    progress.chunkY += transition.chunkDy;
    px = transition.arrivalX;
    py = transition.arrivalY;
    selectSurfaceWorldMap(progress.chunkX, progress.chunkY);
    if (!insideShop && !insideCave && !insideTownBank) recoverSurfacePosition(px, py);
    activeBankChest = 0;
    navInit(nav);
    if (!loadChunkRuntime(now)) {
        progress.chunkX = currentChunk.x;
        progress.chunkY = currentChunk.y;
        px = previousX;
        py = previousY;
        activeBankChest = previousBankChest;
        selectSurfaceWorldMap(currentChunk.x, currentChunk.y);
        navInit(nav);
        return false;
    }
    forageTarget = rejectedForageTarget = runestoneTarget = -1;
    seekingCave = seekingShop = seekingBank = false;
    clearingJunk = bankCouldNotUnload = false;
    walking = false;
    resting = false;
    lastAutoGoalX = lastAutoGoalY = -1;
    lastAutoDistance = 1e9f;
    autoGoalTravelled = 0;
    invulnerableUntil = now + 1200;
    saveDirty = saveSoon = true;
    uint8_t tier = chunkBiomeTier({progress.chunkX, progress.chunkY});
    if (challengeDrive.journey == CHALLENGE_SEEK_OLDWOOD
        && progress.chunkX == 0 && progress.chunkY == -1) {
        challengeDrive.journey = CHALLENGE_EXPLORE_OLDWOOD;
        challengeDrive.exploreUntil = now + 2 * 60 * 1000;
        telemetryText("challenge", "Oldwood challenge begun");
    } else if (challengeDrive.journey == CHALLENGE_SEEK_GROVE
               && progress.chunkX == 1 && progress.chunkY == -1) {
        challengeDrive.journey = CHALLENGE_EXPLORE_GROVE;
        challengeDrive.exploreUntil = now + 2 * 60 * 1000;
        telemetryText("challenge", "Waystone Grove challenge begun");
    } else if (challengeDrive.journey == CHALLENGE_SEEK_TIER2
               && progress.chunkX == 0 && progress.chunkY == -2) {
        challengeDrive.journey = CHALLENGE_EXPLORE_TIER2;
        challengeDrive.exploreUntil = now + 2 * 60 * 1000;
        telemetryText("challenge", "Slateback Reach challenge begun");
    } else if (challengeDrive.journey == CHALLENGE_RETURN_HOME
               && progress.chunkX == 0 && progress.chunkY == 0) {
        uint8_t nextThreshold = (uint8_t)random(8, 13);
        challengeComplete(challengeDrive, now, nextThreshold);
        if (telemetryEnabled) telemetryRecord("challenge_home_rest",
            "\"duration_ms\":%lu,\"next_threshold\":%u",
            (unsigned long)CHALLENGE_HOME_REST_MS, nextThreshold);
        telemetryText("challenge", "Returned home after challenge");
    }
    if(challengeDrive.journey==CHALLENGE_SEEK_MOSSGATE && atTownBankChunk()) {
        challengeDrive.journey=CHALLENGE_EXPLORE_MOSSGATE;challengeDrive.exploreUntil=now+5*60*1000;
    }
    telemetryDecision("chunk", "edge_transition", tier, px, py);
    if (telemetryEnabled) telemetryRecord("chunk_transition",
        "\"edge\":%u,\"chunk_x\":%d,\"chunk_y\":%d,\"biome_tier\":%u,\"boss_rare_site\":%u",
        transition.edge, progress.chunkX, progress.chunkY, tier,
        chunkHasBossRareSite({progress.chunkX, progress.chunkY}));
    if (atGraveyardMap()) tell(graveyardGateClosed
        ? "Hollowrest Graveyard\nGate locked until dawn."
        : "Hollowrest Graveyard\nLeave before nightfall.");
    else if (worldTileAssetIds == tier2TileAssetIds || chunkBiomeTier({progress.chunkX,progress.chunkY})==3) tellf("%s\nBiome tier %u", worldZoneName, tier);
    else tellf("Biome tier %u\nChunk %d, %d", tier, progress.chunkX, progress.chunkY);
    return true;
}

void spawnCaveBear(uint32_t now) {
    Rat &bear = rats[CAVE_BEAR_INDEX];
    bear.isBoss = true;
    bear.isCaveBear = true;
    bear.isRuneKeeper = false;
    bear.isCaveImp = false;
    bear.isChicken = false;
    bear.isRooster = false;
    bear.isHumanoid = false;
    bear.level = caveBearLevel();
    bear.hp = enemyMaxHp(bear);
    bear.x = CAVE_BEAR_X;
    bear.y = CAVE_BEAR_Y;
    bear.alive = true;
    bear.engaged = false;
    bear.walking = false;
    bear.warned = false;
    bear.direction = 2;
    bear.attackAt = now + 1600;
    bear.biteAt = 0;
    if (telemetryEnabled) telemetryRecord("cave_bear", "\"present\":true,\"level\":%u", bear.level);
}

void spawnCaveImp(uint8_t slot, uint32_t now) {
    Rat &imp = rats[CAVE_IMP_START + slot];
    const CaveImpSpawn &spawn = caveImpSpawns[slot];
    imp = {};
    imp.alive = true;
    imp.isHumanoid = true;
    imp.isCaveImp = true;
    imp.isChicken = false;
    imp.isRooster = false;
    imp.level = spawn.level;
    imp.hp = ratMaxHp(imp.level);
    imp.x = spawn.x;
    imp.y = spawn.y;
    imp.direction = 2;
    imp.attackAt = now + 1200 + slot * 80;
}

void ensureCaveImps(uint32_t now) {
    for (uint8_t slot = 0; slot < CAVE_IMP_COUNT; slot++) {
        Rat &imp = rats[CAVE_IMP_START + slot];
        if (!imp.alive && imp.respawnAt == 0) spawnCaveImp(slot, now);
    }
}

void rollCaveBear(uint32_t now) {
    Rat &bear = rats[CAVE_BEAR_INDEX];
    if (bear.alive || !timeReached(now, caveBearRollAt)) return;
    if (caveBearAppears((uint8_t)random(100))) spawnCaveBear(now);
    else {
        caveBearRollAt = now + CAVE_BEAR_REROLL_MS;
        if (telemetryEnabled) telemetryRecord("cave_bear", "\"present\":false,\"reroll_ms\":%lu",
            (unsigned long)CAVE_BEAR_REROLL_MS);
    }
}

void addGroundItem(uint8_t type, float x, float y, uint32_t now, uint8_t amount = 1,
                   bool persistent = false, int8_t deathSite = -1) {
    static const int8_t offsets[][2] = {{0, 0}, {10, 0}, {-10, 0}, {0, 10}, {0, -10}, {10, 10}, {-10, 10}};
    uint16_t slot = 0;
    bool found = false;
    for (uint16_t i = 0; i < MAX_GROUND_ITEMS; i++) {
        if (!groundItems[i].active) { slot = i; found = true; break; }
    }
    if (!found) {
        // A configured reward can contain several drops at the same timestamp.
        // Rotate replacements so a full pool keeps each new drop, while death
        // loot remains protected from ordinary enemy rewards.
        static uint16_t nextReplacement = 0;
        for (uint16_t offset = 0; offset < MAX_GROUND_ITEMS; offset++) {
            uint16_t i = (nextReplacement + offset) % MAX_GROUND_ITEMS;
            if (groundItems[i].persistent) continue;
            slot = i;
            found = true;
            nextReplacement = (i + 1) % MAX_GROUND_ITEMS;
            break;
        }
    }
    if (!found) return;

    float itemX = x;
    float itemY = y;
    for (const auto &offset : offsets) {
        bool occupied = false;
        for (const auto &item : groundItems) {
            if (item.active && hypotf(item.x - (x + offset[0]), item.y - (y + offset[1])) < 6) occupied = true;
        }
        if (!occupied && canWalk(x + offset[0], y + offset[1])) {
            itemX = x + offset[0];
            itemY = y + offset[1];
            break;
        }
    }
    if (!insideCave && !insideShop && !insideTownBank) recoverSurfacePosition(itemX, itemY);
    groundItems[slot] = {true, type, itemX, itemY,
                        persistent ? 0xffffffffu : now + ITEM_LIFETIME_MS,
                        amount, 0, insideCave, persistent, deathSite};
    if (telemetryEnabled) telemetryRecord("drop", "\"slot\":%u,\"item\":%u,\"name\":\"%s\","
        "\"amount\":%u,\"x\":%.1f,\"y\":%.1f,\"area\":\"%s\",\"lifetime_ms\":%lu",
        slot, type, itemNames[type], amount, itemX, itemY, worldAreaName(), (unsigned long)ITEM_LIFETIME_MS);
}

void saveDeathLootSites() {
    static DeathLootDiskState state;
    state.magic = 0x444c4f54;
    state.version = 10;
    state.count = DEATH_LOOT_SITE_COUNT;
#ifdef CARDPUTER_HOLLOWROAD
    state.sequence = ++deathLootSequence;
    memcpy(state.sites, deathLootSites, sizeof(deathLootSites));
    state.checksum = checksumDeathLoot(state);
    if (!SD.exists("/hollowroad") && !SD.mkdir("/hollowroad")) { deathLootFault = true; return; }
    char path[40];
    snprintf(path, sizeof(path), "/hollowroad/deathloot_%lu.bin", (unsigned long)(state.sequence & 1));
    errno = 0;
    File file = SD.open(path, FILE_WRITE);
    bool ok = file && file.write(reinterpret_cast<const uint8_t*>(&state), sizeof(state)) == sizeof(state);
    file.flush();
    ok = ok && !file.getWriteError() && errno == 0;
    file.close();
    if (!ok) { deathLootFault = true; tell("Death loot SD error"); }
#else
    memcpy(state.sites, deathLootSites, sizeof(deathLootSites));
    state.checksum = checksumDeathLoot(state);
    storage.putBytes("deathloot", &state, sizeof(state));
#endif
}

void loadDeathLootSites() {
#ifdef CARDPUTER_HOLLOWROAD
    // Two disk records exceed the loopTask stack once SD/VFS calls are nested.
    // Loading is synchronous; reuse static scratch without changing the disk format.
    static DeathLootDiskState first, second;
    // A record is selected only after a complete read and checksum validation.
    bool firstOk = loadDeathLootFile("/hollowroad/deathloot_0.bin", first);
    bool secondOk = loadDeathLootFile("/hollowroad/deathloot_1.bin", second);
    const DeathLootDiskState *latest = firstOk && (!secondOk || first.sequence >= second.sequence)
        ? &first : secondOk ? &second : nullptr;
    if (!latest) {
        for (auto &site : deathLootSites) site = {};
        deathLootSequence = 0;
        deathLootFault = firstOk || secondOk;
        return;
    }
    memcpy(deathLootSites, latest->sites, sizeof(deathLootSites));
    deathLootSequence = latest->sequence;
    deathLootFault = false;
#else
    static DeathLootDiskState state;
    if (storage.getBytesLength("deathloot") != sizeof(state)
        || storage.getBytes("deathloot", &state, sizeof(state)) != sizeof(state)
        || state.magic != 0x444c4f54 || state.version != 10 || state.count != DEATH_LOOT_SITE_COUNT
        || state.checksum != checksumDeathLoot(state)) {
        for (auto &site : deathLootSites) site = {};
        return;
    }
    memcpy(deathLootSites, state.sites, sizeof(deathLootSites));
#endif
}

uint32_t carriedItemCount(const HeroRuntime &hero, uint8_t type) {
    const Progress &p = hero.progress;
    if (type >= ITEM_TYPE_COUNT) return 0;
    if (type == ITEM_ARROW_BUNDLE || type == ITEM_AMBER_RUNE) return 0;
    if (type == ITEM_GOLD) return p.gold;
    if (isFrontierMaterial(type)) return p.frontierMaterials[type - ITEM_TOAD_SKIN];
    switch (type) {
        case ITEM_APPLE: return p.apples;
        case ITEM_HEALTH_POTION: return p.healthPotions;
        case ITEM_STRENGTH_POTION: return p.strengthPotions;
        case ITEM_ARROW: case ITEM_ARROW_BUNDLE: return p.arrows;
        case ITEM_TEAL_RUNE: case ITEM_AMBER_RUNE: return p.runes;
        case ITEM_LOG: return p.logs;
        case ITEM_CAVE_MUSHROOM: return p.mushrooms;
        case ITEM_FORAGED_HERBS: return p.herbs;
        case ITEM_FLINT: return p.flint;
        case ITEM_RUNESTONE: return p.runestones;
        case ITEM_CHICKEN_FEATHER: return p.chickenFeathers;
        default: return hero.packed[type];
    }
}

void addWornItemToDeath(DeathLootSite &site, const HeroRuntime &hero, uint8_t type) {
    if (type == 0xff) return;
    site.counts[type]++;
}

DeathLootSite *createDeathLootSite(const HeroRuntime &hero) {
    DeathLootSite *site = nullptr;
    for (auto &candidate : deathLootSites) if (!candidate.active) { site = &candidate; break; }
    if (!site) site = &deathLootSites[0];
    *site = {};
    site->active = true;
    site->chunkX = hero.progress.chunkX;
    site->chunkY = hero.progress.chunkY;
    site->inCave = hero.insideCave;
    site->x = hero.x;
    site->y = hero.y;
    for (uint8_t type = 0; type < ITEM_TYPE_COUNT; ++type)
        site->counts[type] = carriedItemCount(hero, type);
    for(uint8_t slot=0;slot<GEAR_SLOT_COUNT;++slot)
        addWornItemToDeath(*site,hero,equippedItem(hero.progress,slot));
    saveDeathLootSites();
    return site;
}

void materializeDeathLootSites() {
    for (auto &item : groundItems)
        if (item.active && item.deathSite >= 0) item.active = false;
    for (uint8_t siteIndex = 0; siteIndex < DEATH_LOOT_SITE_COUNT; ++siteIndex) {
        DeathLootSite &site = deathLootSites[siteIndex];
        if (!site.active || site.chunkX != progress.chunkX || site.chunkY != progress.chunkY
            || site.inCave != insideCave) continue;
        bool hasLoot = false;
        for (uint8_t type = 0; type < ITEM_TYPE_COUNT; ++type) {
            uint32_t count = site.counts[type];
            if (!count) continue;
            hasLoot = true;
            while (count) {
                uint8_t amount = (uint8_t)std::min<uint32_t>(255, count);
                addGroundItem(type, site.x, site.y, gameMillis(), amount, true, siteIndex);
                count -= amount;
            }
        }
        site.active = hasLoot;
    }
}

void updateWoodcutting(uint32_t now) {
    for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) {
        if (treeStates[i].chopped && timeReached(now, treeStates[i].respawnAt)) treeStates[i] = {};
    }
    if (chopTarget < 0 || chopTarget >= WORLD_PROP_COUNT || progress.axeTier == 0
        || chopTarget == wizardTreeIndex() || treeStates[chopTarget].chopped || !isChoppableTree(worldProps[chopTarget].asset)) {
        chopTarget = -1;
        return;
    }
    const WorldProp &tree = worldProps[chopTarget];
    if (hypotf(tree.x - px, tree.y - py) > 27.0f || !timeReached(now, nextChopAt)) return;
    walking = false;
    direction = facing(tree.x - px, tree.y - py);
    playerAttackStartedAt = now;
    chopSwingUntil = now + 300;
    beginGatherVisual(GATHER_CHOP, chopTarget, tree.x, tree.y-8, now);
    nextChopAt = now + woodcutSwingDelay(progress.axeTier, carryingRareWeapon(ITEM_STONEBLOOM_AXE));
    TreeState &state = treeStates[chopTarget];
    TreeTier tier = treeTier(tree.asset);
    const TreeTierInfo &info = treeTierInfo[tier];
    state.hits++;
    uint8_t skillReduction = (woodcutLevel() - info.requiredLevel) / 15;
    uint8_t hitsNeeded = std::max<uint8_t>((info.baseHits + 1) / 2, info.baseHits - skillReduction);
    if (carryingRareWeapon(ITEM_STONEBLOOM_AXE)) hitsNeeded = std::max<uint8_t>(1, hitsNeeded - 1);
    if (telemetryEnabled) telemetryRecord("chop", "\"tree\":%d,\"tier\":%u,\"swings\":%u,\"required\":%u",
        chopTarget, tier, state.hits, hitsNeeded);
    if (state.hits < hitsNeeded) {
        tellf("Chopping %s...\n%u/%u swings", info.name, state.hits, hitsNeeded);
        return;
    }
    uint8_t oldLevel = woodcutLevel();
    WorldChunkCoord chunk = {progress.chunkX, progress.chunkY};
    uint8_t resourceBonus = chunkResourceBonus(chunk);
    uint8_t logCount = (uint8_t)std::max<int>(1, info.logs + random(-1, 2) + resourceBonus);
    uint32_t xpAward = info.xpPerLog * logCount;
    progress.woodcutXp = std::min<uint32_t>(200000000, progress.woodcutXp + xpAward);
    if (telemetryEnabled) telemetryRecord("tree_felled",
        "\"tree\":%d,\"tree_tier\":%u,\"resource_tier\":%u,\"logs\":%u,\"xp_award\":%lu,\"xp\":%lu",
        chopTarget, tier, chunkBiomeTier(chunk), logCount,
        (unsigned long)xpAward, (unsigned long)progress.woodcutXp);
    state.chopped = true;
    treeFallVisual = {chopTarget, now, (int8_t)(px <= tree.x ? 1 : -1)};
    state.hits = 0;
    state.respawnAt = now + TREE_RESPAWN_MS;
    challengeRecordSuccess(challengeDrive, (uint8_t)tier + resourceBonus);
    addGroundItem(treeLogItem(tier), tree.x, tree.y + 18, now, logCount);
    chopTarget = -1;
    saveDirty = true;
    saveSoon = true;
    uint8_t newLevel = woodcutLevel();
    if (newLevel > oldLevel) tellf("Woodcutting level %u!\n%u %s logs dropped.", newLevel, logCount, info.name);
    else tellf("Timber! %u %s\nlogs dropped. +%lu XP", logCount, info.name, (unsigned long)xpAward);
}

uint8_t rollBonusItem() {
    uint16_t total = 0;
    for (const auto &item : itemDefinitions) total += item.bonusWeight;
    long roll = random(total);
    for (uint8_t type = 0; type < ITEM_TYPE_COUNT; type++) {
        if (roll < itemDefinitions[type].bonusWeight) return type;
        roll -= itemDefinitions[type].bonusWeight;
    }
    return ITEM_APPLE;
}

template<size_t Count>
void dropConfiguredLoot(const ConfiguredDrop (&table)[Count], float x, float y, uint32_t now) {
    for (const auto &entry : table) {
        if (entry.chance == 100 || (entry.chance && random(100) < entry.chance)) {
            uint8_t amount = entry.minimum == entry.maximum ? entry.minimum
                : (uint8_t)random(entry.minimum, entry.maximum + 1);
            addGroundItem(entry.item, x, y, now, amount);
        }
    }
}

void dropLoot(float x, float y, uint32_t now, bool boss = false) {
    if (boss) {
        dropConfiguredLoot(bossDrops, x, y, now);
        WorldChunkCoord chunk = {progress.chunkX, progress.chunkY};
        uint8_t corner = rareWeaponCornerIndex(chunk.x, chunk.y);
        uint8_t roll = (uint8_t)random(100);
        if (corner != 0xff && rareWeaponDrops(roll)) {
            uint8_t rare = ITEM_MOSSWATCH_FANGBLADE + corner;
            addGroundItem(rare, x, y, now);
            if (telemetryEnabled) telemetryRecord("rare_weapon_roll", "\"roll\":%u,\"dropped\":true,\"item\":%u,\"chunk_x\":%d,\"chunk_y\":%d",
                roll, rare, chunk.x, chunk.y);
        } else if (corner != 0xff && telemetryEnabled) {
            telemetryRecord("rare_weapon_roll", "\"roll\":%u,\"dropped\":false,\"chunk_x\":%d,\"chunk_y\":%d",
                roll, chunk.x, chunk.y);
        }
        return;
    }
    dropConfiguredLoot(ordinaryDrops, x, y, now);
    if (random(100) < gameRules::BONUS_DROP_PERCENT) addGroundItem(rollBonusItem(), x, y, now);
    WorldChunkCoord chunk={progress.chunkX,progress.chunkY};
    uint8_t tier=chunkBiomeTier(chunk);
    if(random(100)<gameRules::FOOD_DROP_PERCENT)addGroundItem(tier>=2?ITEM_HEARTY_STEW:ITEM_TRAIL_BREAD,x-6,y,now);
    if(tier>=3 && random(100)<gameRules::REGIONAL_GEAR_DROP_PERCENT) {
        uint8_t equipmentTier=std::min<uint8_t>(5,tier);
        addGroundItem((uint8_t)(ITEM_STEEL_SWORD+(equipmentTier-3)*4+random(3)),x+6,y,now);
    }
}

// Imp loot is a varied item pool, independent of the hero's current outfit.
uint8_t nextCaveImpArmorDrop() {
    static const uint8_t drops[]={ITEM_CLOTH_CHEST_1,ITEM_LEATHER_JACKET,ITEM_LEATHER_CAP,
        ITEM_LEATHER_PANTS,ITEM_RANGER_HOOD,ITEM_RUNESTITCHED_HOOD,ITEM_IRON_KETTLE_HELM};
    return drops[random(sizeof(drops))];
}

uint16_t pickupItem(uint8_t type, uint16_t amount = 1) {
    if(isTimber(type)) {
        uint16_t taken=std::min<uint16_t>(amount,inventoryRoomFor(type));
        if(!taken) { beginBankTrip();return 0; }
        packedEquipment[type]+=taken;
        saveDirty=saveSoon=true;tellf("Found %u %s.",taken,itemNames[type]);return taken;
    }
    if(isFrontierMaterial(type)) {
        if(!inventoryRoomFor(type)){beginBankTrip();return 0;}
        uint8_t taken=std::min<uint16_t>(amount,999-inventoryCount(type));
        setInventoryCount(type,inventoryCount(type)+taken);
        if(taken){saveDirty=saveSoon=true;tellf("Found %u %s.",taken,itemNames[type]);}
        return taken;
    }
    bool occupiesInventory = type == ITEM_APPLE || type == ITEM_HEALTH_POTION
        || type == ITEM_STRENGTH_POTION || type == ITEM_ARROW || type == ITEM_ARROW_BUNDLE
        || type == ITEM_TEAL_RUNE || type == ITEM_AMBER_RUNE || type == ITEM_LOG
        || type == ITEM_CHICKEN_FEATHER
        || type == ITEM_CAVE_MUSHROOM || type == ITEM_FORAGED_HERBS || type == ITEM_FLINT || type == ITEM_RUNESTONE
        || (type>=ITEM_TRAIL_BREAD && type<=ITEM_FOCUS_TONIC);
    bool equipment = gearDefinition(type) || (type >= ITEM_WOOD_SHIELD && type <= ITEM_BOW) || isRareWeapon(type)
        || isProgressionEquipment(type) || isStarterEquipment(type)
        || isClothArmor(type) || isChickenArmor(type);
    uint8_t room = inventoryRoomFor(type);
    if ((occupiesInventory || equipment) && room == 0) {
        tell("Inventory full.\nHeading to a bank chest.");
        beginBankTrip();
        return 0;
    }
    if(gearDefinition(type)) {
        uint8_t taken=std::min<uint8_t>(amount,room);
        packedEquipment[type]+=taken;
        if(shouldEquipItem(type))equipCarriedGear(type,"loot_pickup");
        tellf("Found %s.",itemNames[type]);
        saveDirty=saveSoon=true;
        return taken;
    }
    bool kept = true;
    uint8_t consumed = amount;
    switch (type) {
        case ITEM_GOLD: addGold(progress, amount); break;
        case ITEM_APPLE: case ITEM_HEALTH_POTION: case ITEM_STRENGTH_POTION:
        case ITEM_CAVE_MUSHROOM: case ITEM_FORAGED_HERBS: case ITEM_FLINT: case ITEM_RUNESTONE: {
            uint16_t before = inventoryCount(type);
            setInventoryCount(type, before + std::min<uint16_t>(amount, room));
            consumed = inventoryCount(type) - before;
            kept = consumed > 0;
            break;
        }
        case ITEM_TRAIL_BREAD: case ITEM_HEARTY_STEW:
        case ITEM_GREATER_HEALTH_POTION: case ITEM_FOCUS_TONIC:
            consumed = std::min<uint16_t>(std::min<uint16_t>(amount, room), 99-packedEquipment[type]);
            packedEquipment[type] += consumed;
            break;
        case ITEM_CHICKEN_FEATHER:
            consumed = std::min<uint32_t>(amount, 999 - progress.chickenFeathers);
            progress.chickenFeathers += consumed;
            kept = consumed > 0;
            break;
        case ITEM_ARROW: case ITEM_ARROW_BUNDLE: {
            uint16_t pack = type == ITEM_ARROW ? 5 : 15;
            consumed = std::min<uint16_t>(amount, (999-progress.arrows+pack-1)/pack);
            progress.arrows = std::min<uint16_t>(999, progress.arrows + consumed*pack);
            break;
        }
        case ITEM_TEAL_RUNE: case ITEM_AMBER_RUNE:
            consumed = std::min<uint8_t>(amount, 999 - progress.runes);
            progress.runes += consumed;
            break;
        case ITEM_LOG:
            consumed = std::min<uint16_t>(std::min<uint16_t>(amount, room), 99-progress.logs);
            progress.logs = std::min<unsigned>(99, progress.logs + consumed);
            break;
    }
    if (type == ITEM_GOLD) tellf("Collected %u gold.\nPurse: %lu", amount, (unsigned long)progress.gold);
    else if (kept) tellf("Picked up\n%s.", itemNames[type]);
    else {
        if (equipment) {
            packedEquipment[type]++;
            saveBank();
            tell("Spare equipment packed.\nKeep or trade later.");
        }
    }
    saveDirty = true;
    saveSoon = true;
    return consumed;
}

uint32_t authoredItemAvailableAt[AUTHORED_ITEM_COUNT ? AUTHORED_ITEM_COUNT : 1] = {};

void updateAuthoredGroundItems(uint32_t now,
        const AuthoredItemPlacement *placements = authoredItemPlacements,
        uint16_t count = AUTHORED_ITEM_COUNT, uint32_t *availableAt = authoredItemAvailableAt) {
    if (insideShop || insideTownBank) return;
    for (uint16_t index = 0; index < count; index++) {
        const auto &entry = placements[index];
        if (entry.inCave != insideCave || entry.chunkX != progress.chunkX || entry.chunkY != progress.chunkY) continue;
        bool present = false;
        GroundItem *freeSlot = nullptr;
        for (auto &item : groundItems) {
            if (!item.active && !freeSlot) freeSlot = &item;
            if (item.active && item.inCave == insideCave && item.type == entry.item
                && fabsf(item.x-entry.x) < 0.1f && fabsf(item.y-entry.y) < 0.1f) present = true;
        }
        if (present) { availableAt[index] = now + entry.respawnMs; continue; }
        if (!freeSlot || (availableAt[index] && !timeReached(now, availableAt[index]))) continue;
        if (!(insideCave ? caveCanWalk(entry.x, entry.y) : canWalk(entry.x, entry.y))) continue;
        *freeSlot = {true, entry.item, (float)entry.x, (float)entry.y,
                     now + ITEM_LIFETIME_MS, entry.amount, 0, insideCave, false, -1};
        availableAt[index] = now + entry.respawnMs;
    }
}

void collectItems(uint32_t now) {
    bool deathLootChanged = false;
    for (auto &item : groundItems) {
        if (!item.active || item.inCave != insideCave) continue;
        if (!item.persistent && timeReached(now, item.expiresAt)) {
            if (telemetryEnabled) telemetryRecord("drop_expired", "\"slot\":%u,\"item\":%u,\"amount\":%u",
                (unsigned)(&item - groundItems), item.type, item.amount);
            item.active = false;
        } else if (hypotf(item.x - px, item.y - py) < 9) {
            uint16_t consumed = pickupItem(item.type, item.amount);
            if (consumed && item.persistent && item.deathSite >= 0) {
                DeathLootSite &site = deathLootSites[item.deathSite];
                site.counts[item.type] -= std::min<uint32_t>(site.counts[item.type], consumed);
                site.active = false;
                for (uint32_t count : site.counts) if (count) { site.active = true; break; }
                deathLootChanged = true;
            }
            if (telemetryEnabled) telemetryRecord("pickup", "\"slot\":%u,\"item\":%u,\"name\":\"%s\","
                "\"taken\":%u,\"remaining\":%u,\"carried\":%u,\"inventory_slots\":%u,"
                "\"x\":%.1f,\"y\":%.1f,\"area\":\"%s\"",
                (unsigned)(&item - groundItems), item.type, itemNames[item.type], consumed,
                item.amount - consumed, inventoryCount(item.type), inventorySlotsUsed(),
                item.x, item.y, worldAreaName());
            if (consumed >= item.amount) item.active = false;
            else {
                item.amount -= consumed;
                item.retryAfter = now + 2500;
            }
        }
    }
    if (deathLootChanged) saveDeathLootSites();
}

bool claimLoggingCamp(uint32_t now) {
    if (!atLoggingCampChunk() || !(progress.discoveryFlags & DEADFALL_CLEARED)
        || (progress.discoveryFlags & DEADFALL_CLAIMED)
        || hypotf(px-loggingCamp.approachX, py-loggingCamp.approachY) > 18) return false;
    uint32_t previousUnlocks=accountProgress.unlocks;
    accountProgress.unlocks |= ACCOUNT_FOREMAN_AXE;
    if (!saveAccountProgress()) {
        accountProgress.unlocks=previousUnlocks;
        tell("Paybox remains sealed.\nCould not bind the axe.");
        return false;
    }
    progress.discoveryFlags |= DEADFALL_FOUND | DEADFALL_CLAIMED;
    addGold(progress, 60);
    if(progress.axeTier!=3)progress.axeTier = 2;
    bankStore.counts[ITEM_LOG] = std::min<uint32_t>(BANK_STACK_LIMIT, bankStore.counts[ITEM_LOG] + 6);
    bankStore.counts[ITEM_HEALTH_POTION] = std::min<uint32_t>(BANK_STACK_LIMIT, bankStore.counts[ITEM_HEALTH_POTION] + 2);
    bankStore.counts[ITEM_CLOTH_CHEST_1] = std::min<uint32_t>(BANK_STACK_LIMIT, bankStore.counts[ITEM_CLOTH_CHEST_1] + 1);
    saveBank();
    saveSoon = true;
    saveProgress(now);
    tell("Foreman's Axe bound.\n60g. Supplies banked.\nThe axe outlives you.");
    if (telemetryEnabled) telemetryRecord("discovery", "\"site\":\"deadfall_yard\",\"stage\":\"claimed\",\"gold\":60");
    return true;
}

void updateLoggingCamp(uint32_t now) {
    if (!atLoggingCampChunk()) return;
    if (!(progress.discoveryFlags & DEADFALL_FOUND)
        && (hypotf(px-loggingCamp.signX,py-loggingCamp.signY) < 64
            || hypotf(px-loggingCamp.cacheX,py-loggingCamp.cacheY) < 64)) {
        progress.discoveryFlags |= DEADFALL_FOUND;
        saveSoon = true;
        tell("DEADFALL YARD\nNo bell. No voices.\nFresh axe marks.");
        if (telemetryEnabled) telemetryRecord("discovery", "\"site\":\"deadfall_yard\",\"stage\":\"found\"");
    }
    claimLoggingCamp(now);
}

bool chooseLoggingCampGoal(float &x, float &y) {
    if (!atLoggingCampChunk() || (progress.discoveryFlags & DEADFALL_CLAIMED)
        || challengeDrive.journey == CHALLENGE_RETURN_HOME
        || progress.hp * 100 < maxPlayerHp() * 80) return false;
    if (progress.discoveryFlags & DEADFALL_CLEARED) {
        x = loggingCamp.approachX; y = loggingCamp.approachY;
        telemetryDecision("discovery", "recover_foreman_paybox", -1, x, y);
        return true;
    }
    // An optional excursion for a supplied combatant; recovery/trading wins first.
    if (skillLevel((Skill)preferredCombatSkill(preferredSkill)) < 5
        || preferredSkill == PREFER_WOODCUTTING || preferredSkill == PREFER_FORAGING
        || (progress.style == STYLE_MELEE && gearPower(progress,GEAR_SWORD) < 2)
        || (progress.style == STYLE_RANGED && (!progress.bowTier || !progress.arrows))
        || (progress.style == STYLE_MAGIC && (!progress.staffTier || !progress.runes))) return false;
    if (!(progress.discoveryFlags & DEADFALL_FOUND)) {
        x = loggingCamp.signX; y = loggingCamp.signY + 16;
        telemetryDecision("discovery", "follow_abandoned_logging_spur", -1, x, y);
    } else {
        x = encounters[loggingCamp.encounter].x; y = encounters[loggingCamp.encounter].y;
        telemetryDecision("discovery", "briar_jack_guards_paybox", loggingCamp.encounter, x, y);
    }
    return true;
}

void handlePlayerDeath(uint32_t now) {
    skillSuggestionActive[runtimeHero] = false;
    if (telemetryEnabled) telemetryRecord("death", "\"x\":%.1f,\"y\":%.1f,\"hp\":%u,\"max_hp\":%u,"
        "\"style\":%u,\"armor_rating\":%u,\"sword\":%u,\"shield\":%u,\"bow\":%u,"
        "\"staff\":%u,\"chunk_x\":%d,\"chunk_y\":%d,\"biome_tier\":%u,\"area\":\"%s\"",
        px, py, progress.hp, maxPlayerHp(), progress.style, clothArmorRating(), progress.swordTier,
        progress.shieldTier, progress.bowTier, progress.staffTier, progress.chunkX, progress.chunkY,
        chunkBiomeTier({progress.chunkX, progress.chunkY}), worldAreaName());
#ifdef CARDPUTER_HOLLOWROAD
    PERF_SCOPE(death);
    interactionPanel=InteractionPanel::NONE;
    manualInnRest=false;
    menu=inventoryOpen=skillsOpen=confirmRetire=bankOpen=automaticBanking=false;
    PERF_LOG("E t=%lu death hero=%s ctl=%u life=%lu chunk=%d,%d x=%d y=%d gold=%lu\n",
             (unsigned long)millis(), heroes[runtimeHero].name, runtimeHero == activeHero,
             (unsigned long)heroes[runtimeHero].lives, progress.chunkX, progress.chunkY,
             (int)px, (int)py, (unsigned long)progress.gold);
    HeroRuntime replacement;
    captureHero(heroes[runtimeHero]);
    createDeathLootSite(heroes[runtimeHero]);
    materializeDeathLootSites();
    heroBanks[runtimeHero] = {};
    restoreHeroBank(runtimeHero);
    saveHeroBanks();
    initializeFreshHero(replacement, now);
    replacement.lives = heroes[runtimeHero].lives + 1;
    heroes[runtimeHero] = replacement;
    cacheCurrentChunkRuntime();
    restoreHero(heroes[runtimeHero]);
    selectSurfaceWorldMap(progress.chunkX, progress.chunkY);
    initNavForCurrentChunk();
    loadChunkRuntime(now);
    px = WORLD_SPAWN_X;
    py = WORLD_SPAWN_Y;
    invulnerableUntil = now + 2500;
    saveHeroRoster();
    tellf("%s begins at camp.\nLife %lu.", heroes[runtimeHero].name,
          (unsigned long)heroes[runtimeHero].lives);
    return;
#endif
    clearCharacterPreferences();
    resetProgress();
    spellRuntime = {};
    spellCast = {};
    wizardTradeAt = 0;
    memset(&bankStore, 0, sizeof(bankStore));
    bankStore.magic = BANK_MAGIC;
    bankStore.version = BANK_VERSION;
    memset(packedEquipment, 0, sizeof(packedEquipment));
    bankSaleCredit = 0;
    preferredSkill = PREFER_ATTACK;
    menu = confirmRetire = false;
    seekingCampfireFuel = false;
    insideTownBank=false;
    insideShop = false;
    insideCave = false;
    seekingShop = false;
    seekingBank = false;
    seekingCave = false;
    seekingCraft = false;
    bankOpen = inventoryOpen = false;
    automaticBanking = false;
    px = WORLD_SPAWN_X;
    py = WORLD_SPAWN_Y;
    selectSurfaceWorldMap(0, 0);
    navInit(nav);
    memset(chunkRuntimeCache, 0, sizeof(chunkRuntimeCache));
#ifdef CARDPUTER_HOLLOWROAD
    chunkCacheIndex.clear();
    chunkCacheFault = false;
#endif
    chunkRuntimeClock = 0;
    resetChunkRuntime(now);
    for (auto &mushroom : caveMushrooms) mushroom.active = true;
    for (auto &node : caveFlint) node.active = true;
    challengeDrive = {};
    challengeDrive.threshold = (uint8_t)random(8, 13);
    challengeDrive.nextDecisionAt = now + 2 * 60 * 1000;
    invulnerableUntil = now + 2500;
    resting = walking = clearingJunk = bankCouldNotUnload = false;
    chopTarget = forageTarget = rejectedForageTarget = runestoneTarget = -1;
    strengthUntil = focusUntil = campfireBurnUntil = 0;
    nextActivityReviewAt = now + ACTIVITY_REVIEW_MS;
    saveProgress(now);
    saveBank();
    storage.putUInt("generation", CHARACTER_GENERATION);
    tell(hasForemanAxe() ? "A new life begins.\nYour bound axe remains." : "A new life begins.\nAll skills level 1.");
}

void updateRunestoneMining(uint32_t now) {
    if (runestoneTarget < 0 || runestoneTarget >= WORLD_PROP_COUNT
        || !isRunestoneProp(worldProps[runestoneTarget].asset)) return;
    ForageState &state = forageStates[runestoneTarget];
    if (!state.active || !inventoryRoomFor(ITEM_RUNESTONE)) {
        runestoneTarget = -1;
        return;
    }
    const WorldProp &stone = worldProps[runestoneTarget];
    if (hypotf(stone.x - px, stone.y - py) > playerAttackRange()
        || !timeReached(now, playerAttackAt)) return;
    walking = false;
    direction = facing(stone.x - px, stone.y - py);
    playerAttackAt = now + 900;
    playerAttackStartedAt = now;
    runestoneBlastUntil = now + 200;
    runestoneBlastX = stone.x;
    runestoneBlastY = stone.y - 10;
    beginGatherVisual(GATHER_MINE, runestoneTarget, stone.x, stone.y-10, now);
    runestoneHits[runestoneTarget]++;
    grantSkillXp(SKILL_MAGIC, 8);
    if (telemetryEnabled) telemetryRecord("runestone_strike", "\"node\":%d,\"strike\":%u,\"required\":3",
        runestoneTarget, runestoneHits[runestoneTarget]);
    if (runestoneHits[runestoneTarget] < 3) {
        tellf("Magic chips the runestone.\n%u/3 strikes", runestoneHits[runestoneTarget]);
        return;
    }
    uint8_t gathered = chunkForageYield({progress.chunkX, progress.chunkY});
    progress.runestones = std::min<uint16_t>(999, progress.runestones + gathered);
    if ((progress.learnedSpells & SPELL_FIREBLAST) && progress.emberDust < 99 && random(100) < 30) {
        progress.emberDust++;
        if (telemetryEnabled) telemetryText("spell_material_found", "ember_dust");
    }
    state.active = false;
    state.respawnAt = now + FORAGE_RESPAWN_MS;
    runestoneHits[runestoneTarget] = 0;
    if (telemetryEnabled) telemetryRecord("runestone_harvest", "\"node\":%d,\"yield\":%u,\"runestones\":%u",
        runestoneTarget, gathered, progress.runestones);
    runestoneTarget = -1;
    saveDirty = saveSoon = true;
    tellf("Runestone breaks loose.\nCollected %u.", gathered);
}

void resolveEnemyDamage(uint32_t now, uint8_t index, uint8_t damage, bool spell) {
    Rat &rat = rats[index];
    bool leveled = spell ? grantSkillXp(SKILL_MAGIC, damage * 4) : awardDamageXp(damage);

    if (rat.hp == 0) {
        challengeRecordSuccess(challengeDrive, rat.isBoss ? 8 : 2);
        leveled |= grantSkillXp(actualTrainingSkill(), 20);
        leveled |= grantSkillXp(SKILL_HITPOINTS, 10);
        if (rat.isBoss) {
            leveled |= grantSkillXp(actualTrainingSkill(), 100);
            leveled |= grantSkillXp(SKILL_HITPOINTS, 50);
        }
        if (rat.isCaveBear) {
            leveled |= grantSkillXp(actualTrainingSkill(), 100);
            leveled |= grantSkillXp(SKILL_HITPOINTS, 50);
        }
        if ((rat.isCaveImp || rat.isRuneKeeper) && (progress.learnedSpells & SPELL_FIREBLAST)
            && progress.emberDust < 99 && random(100) < 30) {
            progress.emberDust++;
            if (telemetryEnabled) telemetryText("spell_material_found", "ember_dust");
        }
        beginActionEffect(ACTION_DEFEAT,rat.x,rat.y-6);
        rat.alive = false;
        rat.engaged = false;
        if (rat.isCampWarden) {
            progress.discoveryFlags |= DEADFALL_FOUND | DEADFALL_CLEARED;
            saveSoon = true;
            if (telemetryEnabled) telemetryRecord("discovery", "\"site\":\"deadfall_yard\",\"stage\":\"cleared\"");
        }
        rat.respawnAt = now + enemyRespawnDelay(rat, progress.worldTimeMs);
        if (rat.isCaveBear) {
            uint8_t gold = (uint8_t)random(120, 181);
            addGold(progress, gold);
            progress.healthPotions = std::min<uint8_t>(10, progress.healthPotions + 2);
            progress.strengthPotions = std::min<uint8_t>(5, progress.strengthPotions + 1);
            caveBearRollAt = now + CAVE_BEAR_REROLL_MS;
            if (telemetryEnabled) telemetryRecord("cave_bear_defeated", "\"gold\":%u,\"reroll_ms\":%lu",
                gold, (unsigned long)CAVE_BEAR_REROLL_MS);
        } else if (rat.isCaveImp) {
            dropConfiguredLoot(impDrops, rat.x, rat.y, now);
            if (caveImpDropsArmor((uint8_t)random(100))) {
                uint8_t item = nextCaveImpArmorDrop();
                if (item == SHOP_ITEM_NONE) item = ITEM_HEALTH_POTION;
                addGroundItem(item, rat.x, rat.y, now);
                if (telemetryEnabled) telemetryRecord("imp_drop", "\"enemy\":%u,\"item\":%u",
                    index, item);
            }
        } else if (rat.isChicken) {
            uint8_t feathers = rat.level > 1 ? (uint8_t)random(rat.isRooster ? 20 : 12, rat.isRooster ? 29 : 21) : (uint8_t)random(2, 5);
            addGroundItem(ITEM_CHICKEN_FEATHER, rat.x, rat.y, now, feathers);
            dropConfiguredLoot(chickenDrops, rat.x, rat.y, now);
            if (telemetryEnabled) telemetryRecord("chicken_defeated", "\"enemy\":%u,\"feathers\":%u,"
                "\"x\":%.1f,\"y\":%.1f,\"respawn_ms\":%lu,\"chunk_x\":%d,\"chunk_y\":%d",
                index, feathers, rat.x, rat.y, (unsigned long)CHICKEN_RESPAWN_MS,
                progress.chunkX, progress.chunkY);
        } else {
            if (rat.isQuarryBoss) {
                // Slatehook has a complete eight-item reward instead of generic boss loot.
                dropConfiguredLoot(quarryDrops, rat.x, rat.y, now);
                if (telemetryEnabled) telemetryText("quarry_boss_drop", "slatehook_quarry_iron_set");
            } else dropLoot(rat.x, rat.y, now, rat.isBoss);
            if (rat.isRuneKeeper) {
                uint8_t runes = (uint8_t)random(2, 5);
                addGroundItem(ITEM_TEAL_RUNE, rat.x, rat.y, now, runes);
                if (telemetryEnabled) telemetryRecord("rune_keeper_drop", "\"runes\":%u", runes);
            }
        }
        if (rat.isRuneKeeper) dropConfiguredLoot(runekeeperDrops, rat.x, rat.y, now);
        else if (!rat.isBoss && !rat.isChicken && !rat.isCaveImp && !rat.isCaveBear
            && !rat.isCampWarden && !isShadow(rat)) {
            if (rat.enemyDefinition == 3) dropConfiguredLoot(scavengerDrops, rat.x, rat.y, now);
            else if (rat.enemyDefinition == 2) dropConfiguredLoot(trailwardenDrops, rat.x, rat.y, now);
            else if (rat.enemyDefinition == ENEMY_THORN_BEETLE) dropConfiguredLoot(beetleDrops, rat.x, rat.y, now);
            else if (rat.enemyDefinition == ENEMY_BURROW_CRAB) dropConfiguredLoot(crabDrops, rat.x, rat.y, now);
            else if (rat.enemyDefinition == ENEMY_MISTCAP_SPROUT) dropConfiguredLoot(sproutDrops, rat.x, rat.y, now);

        }
        if (!leveled) {
            if (rat.isCampWarden) tell("Briar Jack drops a key.\nThe foreman's paybox\nis yours to search.");
            else if (rat.isCaveBear) tell("The dark grizzly falls!\nIts hoard is recovered.");
            else if (rat.isQuarryBoss) tell("Slatehook falls!\nQuarry Iron armor drops.");
            else if (rat.isBoss) tellf("%s falls!\nBoss loot dropped.",
                                       enemyDefinitions[rat.enemyDefinition].name);
            else if (rat.isRuneKeeper) tell("The rune keeper falls!\nIts runes scatter.");
            else if (rat.isCaveImp) tell("The cavern imp falls.\nSearch its scraps.");
            else if (rat.isChicken) tell(rat.level > 1
                ? "The Mossgate hen scatters.\nA clutch of feathers remains."
                : "The chicken scatters.\nFeathers are left behind.");
            else if (isShadow(rat)) tell("The shadow falls.\nIt drops loot.");
            else tellf("%s falls.\nIt drops loot.", enemyDefinitions[rat.enemyDefinition].name);
        }
        if(!rat.isBoss && !rat.isChicken && !rat.isCaveImp && !rat.isCaveBear && !rat.isCampWarden) {
            uint8_t material=SHOP_ITEM_NONE;
            if(rat.enemyDefinition==2)material=ITEM_TOAD_SKIN+random(4);
            else if(rat.enemyDefinition==3)material=ITEM_RAGGED_SCARF+random(4);
            else if(rat.isRuneKeeper)material=ITEM_RUNE_SPLINTER+random(2);
            else if(rat.enemyDefinition==ENEMY_BRISTLE_BOAR || rat.enemyDefinition==ENEMY_SLATEBACK_WOLF){if(random(100)<30)material=ITEM_LEATHER_SCRAPS;}
            else if(rat.enemyDefinition==ENEMY_CARRION_HAWK){if(random(100)<30)material=ITEM_CHICKEN_FEATHER;}
            else if(rat.enemyDefinition==ENEMY_THORN_BEETLE){if(random(100)<30)material=ITEM_FORAGED_HERBS;}
            else if(rat.enemyDefinition==ENEMY_BURROW_CRAB){if(random(100)<30)material=ITEM_FLINT;}
            else if(rat.enemyDefinition==ENEMY_MISTCAP_SPROUT){if(random(100)<30)material=ITEM_CAVE_MUSHROOM;}
            else if((rat.enemyDefinition==ENEMY_GRAVE_REVENANT || rat.enemyDefinition==ENEMY_BONE_STALKER)){if(random(100)<30)material=ITEM_RAGGED_SCARF;}
            else if(random(100)<gameRules::RAT_MATERIAL_DROP_PERCENT)material=ITEM_RAT_CLAWS+random(2);
            if(material!=SHOP_ITEM_NONE)addGroundItem(material,rat.x,rat.y,now);
        }
        saveSoon = true;
    } else if (!leveled && !spell) {
        tellf("You hit %u.", damage);
    }
}

bool tongueLineClear(float x,float y,float tx,float ty);

void playerAttack(uint32_t now, uint8_t index) {
    if (spellCastCommitted(spellCast, now)) return;
    Rat &rat = rats[index];
    if (!rat.alive || !timeReached(now, playerAttackAt)) return;
    if(wieldingSpear(progress) && (hypotf(rat.x-px,rat.y-py)>playerAttackRange()
        || !tongueLineClear(px,py,rat.x,rat.y)))return;

    if (progress.style == STYLE_MAGIC && progress.runes == 0) return;
    if (torchInHand() && (progress.style == STYLE_RANGED || wieldingSpear(progress))) return;

    if (progress.style == STYLE_MELEE && progress.strengthPotions > 0 && !strengthActive(now)) {
        progress.strengthPotions--;
        strengthUntil = now + gameRules::POTION_DURATION_MS;
        saveDirty = true;
        tell("You drink a\nstrength potion.");
    }
    if (progress.style != STYLE_MELEE && packedEquipment[ITEM_FOCUS_TONIC] > 0 && !focusActive(now)) {
        packedEquipment[ITEM_FOCUS_TONIC]--;
        focusUntil = now + gameRules::POTION_DURATION_MS;
        saveDirty = true;
        tell("You drink a\nfocus tonic.");
    }

    uint8_t maxHit = playerMaxHit(now);
    if (progress.style == STYLE_RANGED && progress.arrows > 0) progress.arrows--;
    if (progress.style == STYLE_MAGIC && progress.runes > 0) {
        uint8_t preserve=progressionEquipmentActive(ITEM_TEAL_STAFF)?gameRules::TEAL_STAFF_RUNE_PRESERVE_PERCENT:0;
        if(random(100)>=preserve)progress.runes--;
    }

    playerAttackAt = now + playerAttackDelay();
    if(wieldingSpear(progress) && (!spearThrustAt[activeHero] || millis()-spearThrustAt[activeHero]>=320))
        spearThrustAt[activeHero]=millis();
    playerAttackStartedAt = now;
    effectStyle = progress.style;
    effectRat = index;
    playerEffectUntil = now + 200;
    rat.engaged = true;
    combatFocus[runtimeHero] = {(int8_t)index, insideCave};
    bool newBowVisual = progress.style == STYLE_RANGED
        && !bowVisualActive(bowVisuals[runtimeHero], millis());
    if (newBowVisual) {
        bowVisuals[runtimeHero] = {true, false, insideCave, millis(),
            px, py - 12, rat.x, rat.y - 8, progress.chunkX, progress.chunkY, index};
    }

    int bonus = progress.style == STYLE_MELEE
        ? gearPower(progress,GEAR_SWORD) * 3
        : progress.style == STYLE_RANGED
            ? gearPower(progress,GEAR_BOW) * 3 : 0;
    if(progress.style==STYLE_RANGED)bonus+=gearAccuracy(progress,false);
    if(progress.style==STYLE_MAGIC)bonus+=gearAccuracy(progress,true);
    int accuracy = constrain(74 + ((int)skillLevel(styleSkill()) - rat.level) * 4 + bonus, 35, 95);
    if(progress.style==STYLE_RANGED && progressionEquipmentActive(ITEM_REINFORCED_BOW))
        accuracy=std::min(95,accuracy+gameRules::REINFORCED_BOW_ACCURACY);
    if(progress.style==STYLE_MELEE && progressionEquipmentActive(ITEM_KNIGHT_SWORD))
        accuracy=std::min(95,accuracy+gameRules::KNIGHT_SWORD_ACCURACY);
    if (random(100) >= accuracy) {
        if (telemetryEnabled) telemetryRecord("player_attack", "\"enemy\":%u,\"enemy_kind\":\"%s\","
            "\"enemy_level\":%u,\"hit\":false,\"accuracy\":%d,\"style\":%u,\"distance\":%.1f,"
            "\"player_hp\":%u,\"max_hp\":%u,\"arrows_left\":%u,\"runes_left\":%u",
            index, enemyKind(rat), rat.level, accuracy, progress.style, hypotf(rat.x-px, rat.y-py),
            progress.hp, maxPlayerHp(), progress.arrows, progress.runes);
        tell("Your attack misses.");
        return;
    }

    uint8_t damage = (uint8_t)std::min<long>(rat.hp, random(1, maxHit + 1));
    rat.hp -= damage;
    if (damage && progress.style==STYLE_MELEE) beginActionEffect(ACTION_HIT,rat.x,rat.y-8);
    if (newBowVisual) bowVisuals[runtimeHero].hit = true;
    if (telemetryEnabled) telemetryRecord("player_attack", "\"enemy\":%u,\"enemy_kind\":\"%s\","
        "\"enemy_level\":%u,\"hit\":true,\"damage\":%u,\"hp_left\":%u,\"killed\":%u,"
        "\"accuracy\":%d,\"style\":%u,\"distance\":%.1f,\"player_hp\":%u,\"max_hp\":%u,"
        "\"arrows_left\":%u,\"runes_left\":%u", index, enemyKind(rat), rat.level, damage, rat.hp,
        rat.hp == 0, accuracy, progress.style, hypotf(rat.x-px, rat.y-py), progress.hp, maxPlayerHp(),
        progress.arrows, progress.runes);
    resolveEnemyDamage(now, index, damage, false);
}

void ratAttack(uint32_t now, uint8_t index, bool tongue = false) {
    Rat &rat = rats[index];
    if (!rat.alive || (!tongue && (!timeReached(now, rat.attackAt) || rat.tongueAt))
        || !timeReached(now, invulnerableUntil)) return;
    float lightX, lightY;
    if (isShadow(rat) && (shadowLightAt(rat.x, rat.y, now, lightX, lightY)
        || shadowLightAt(px, py, now, lightX, lightY))) return;
    if (!tongue && hypotf(rat.x - px, rat.y - py) > (rat.isCaveBear ? 26 : rat.isBoss ? 24 : 18)) return;

    rat.attackAt = now + (rat.isChicken ? 2500 : rat.isCaveBear ? 1800
        : enemyDefinitions[rat.enemyDefinition].attackIntervalMs);
    rat.biteAt = now;
    int accuracy = rat.isRooster ? 65 : rat.isChicken ? 10 : rat.isCaveBear
        ? constrain(78 + ((int)rat.level - skillLevel(SKILL_DEFENCE)) * 4 - combatShieldTier() * 2, 50, 95)
        : rat.isBoss
        ? constrain(72 + ((int)rat.level - skillLevel(SKILL_DEFENCE)) * 4 - combatShieldTier() * 3, 40, 92)
        : constrain(62 + ((int)rat.level - skillLevel(SKILL_DEFENCE)) * 4
                    - combatShieldTier() * 5 - clothArmorRating() * 2, 20, 85);
    if (random(100) >= accuracy) {
        if (telemetryEnabled) telemetryRecord("enemy_attack", "\"enemy\":%u,\"enemy_kind\":\"%s\","
            "\"enemy_level\":%u,\"hit\":false,\"accuracy\":%d,\"player_hp\":%u,\"max_hp\":%u,"
            "\"armor_rating\":%u,\"shield\":%u,\"distance\":%.1f", index, enemyKind(rat), rat.level,
            accuracy, progress.hp, maxPlayerHp(), clothArmorRating(), combatShieldTier(),
            hypotf(rat.x-px, rat.y-py));
        if (tongue) tell("The toad's tongue misses.");
        else if (rat.isChicken) tell("The chicken pecks wide.");
        else if (rat.isCaveBear) tell("The dark grizzly misses.");
        else if (rat.isBoss) tell("The grizzly's paw misses.");
        else if (rat.isRuneKeeper) tell("The rune keeper misses.");
        else if (rat.isCaveImp) tell("The cavern imp misses.");
        else if (isShadow(rat)) tell("The shadow misses.");
        else tellf("%s misses.", enemyDefinitions[rat.enemyDefinition].name);
        return;
    }

    uint8_t rawDamage = rat.isRooster ? 2 : rat.isChicken ? 1 : rat.isCaveBear ? caveBearMaxHit(rat.level)
        : enemyBaseDamage(rat);
    uint8_t damage = (uint8_t)std::min<int>(progress.hp,
        std::max<int>(1, rawDamage - clothArmorRating() / 3));
    progress.hp -= damage;
    if (telemetryEnabled) telemetryRecord("enemy_attack", "\"enemy\":%u,\"enemy_kind\":\"%s\","
        "\"enemy_level\":%u,\"hit\":true,\"raw_damage\":%u,\"damage\":%u,\"hp_left\":%u,"
        "\"max_hp\":%u,\"fatal\":%u,\"accuracy\":%d,\"armor_rating\":%u,\"shield\":%u,"
        "\"distance\":%.1f", index, enemyKind(rat), rat.level, rawDamage, damage, progress.hp,
        maxPlayerHp(), progress.hp == 0, accuracy, clothArmorRating(), combatShieldTier(),
        hypotf(rat.x-px, rat.y-py));
    saveDirty = true;
    if (challengeSevereHit(damage, maxPlayerHp())) {
        bool awayFromHome = progress.chunkX != 0 || progress.chunkY != 0;
        challengeLearnCaution(challengeDrive, now, awayFromHome);
        if (telemetryEnabled) telemetryRecord("challenge_lesson",
            "\"damage\":%u,\"max_hp\":%u,\"returning_home\":%u,\"cooldown_ms\":%lu",
            damage, maxPlayerHp(), awayFromHome, (unsigned long)(challengeDrive.nextDecisionAt - now));
    }
    effectRat = index;
    ratEffectUntil = now + 200;
    if (!grantSkillXp(SKILL_DEFENCE, damage * 4)) {
        if (tongue) tellf("A sticky tongue lashes\nfor %u!", damage);
        else if (rat.isRooster) tellf("The rooster pecks for %u!", damage);
        else if (rat.isChicken) tell("The chicken pecks for 1.");
        else if (rat.isCaveBear) tellf("Dark grizzly mauls for %u!", damage);
        else if (rat.isBoss) tellf("Grizzly mauls you for %u!", damage);
        else if (rat.isRuneKeeper) tellf("Rune magic strikes for %u.", damage);
        else if (rat.isCaveImp) tellf("The cavern imp claws for %u.", damage);
        else if (isShadow(rat)) tellf("The shadow strikes for %u.", damage);
        else tellf("%s hits for %u.", enemyDefinitions[rat.enemyDefinition].name, damage);
    }
    if (progress.hp == 0) handlePlayerDeath(now);
}

// The lash commits to a ground position; movement during the tell can dodge it.
constexpr uint32_t TOAD_TONGUE_WINDUP_MS = 450;
constexpr uint32_t TOAD_TONGUE_IMPACT_MS = 590;
constexpr uint32_t TOAD_TONGUE_END_MS = 890;
constexpr uint32_t TOAD_TONGUE_COOLDOWN_MS = 4800;
constexpr float TOAD_TONGUE_RANGE = 64.0f;

bool tongueLineClear(float x,float y,float tx,float ty) {
    int steps=(int)ceilf(hypotf(tx-x,ty-y)/4.0f);
    for(int i=1;i<=steps;i++) {
        float t=i/(float)steps;
        if(!(insideCave ? caveCanWalk(x+(tx-x)*t,y+(ty-y)*t) : canWalk(x+(tx-x)*t,y+(ty-y)*t)))return false;
    }
    return true;
}

bool updateToadTongue(uint32_t now,uint8_t index) {
    Rat &rat=rats[index];
    if(rat.enemyDefinition!=2 || rat.isBoss || rat.isCaveImp || rat.isChicken)return false;
    if(!rat.alive || !rat.engaged || insideShop || insideTownBank || insideCave) {rat.tongueAt=0;return false;}
    if(rat.tongueAt) {
        uint32_t age=now-rat.tongueAt;
        if(age>=TOAD_TONGUE_END_MS) {rat.tongueAt=0;return false;}
        if(age>=TOAD_TONGUE_IMPACT_MS && !rat.tongueResolved) {
            rat.tongueResolved=true;
            bool onTarget=hypotf(px-rat.tongueTargetX,py-rat.tongueTargetY)<=9.0f;
            bool hit=onTarget && tongueLineClear(rat.x,rat.y,px,py);
            if(telemetryEnabled)telemetryRecord("toad_tongue_impact","\"enemy\":%u,\"on_target\":%s",index,hit?"true":"false");
            if(hit)ratAttack(now,index,true);
        }
        return true;
    }
    float distance=hypotf(px-rat.x,py-rat.y);
    if(distance<=20 || distance>TOAD_TONGUE_RANGE || !timeReached(now,rat.nextTongueAt)
        || !timeReached(now,rat.attackAt) || !timeReached(now,invulnerableUntil)
        || !tongueLineClear(rat.x,rat.y,px,py))return false;
    rat.tongueAt=now?now:1;rat.nextTongueAt=now+TOAD_TONGUE_COOLDOWN_MS;
    rat.tongueTargetX=px;rat.tongueTargetY=py;rat.tongueResolved=false;
    rat.direction=facing(px-rat.x,py-rat.y);rat.walking=false;
    rat.attackAt=now+TOAD_TONGUE_END_MS+400;
    if(telemetryEnabled)telemetryRecord("toad_tongue_windup","\"enemy\":%u,\"x\":%.1f,\"y\":%.1f",index,px,py);
    return true;
}

// Only nearby, already-engaged enemies contribute to group pressure.
uint8_t nearbyCombatThreats() {
    if (insideShop || insideTownBank) return 0;
    uint8_t count=0;
    uint8_t first=insideCave ? CAVE_IMP_START : 0;
    uint8_t last=insideCave ? ENEMY_COUNT : SURFACE_ENEMY_COUNT;
    for(uint8_t i=first;i<last;++i)
        if(rats[i].alive && rats[i].engaged && hypotf(rats[i].x-px,rats[i].y-py)<=80) ++count;
    return count;
}

bool groupCombatRetreat() {
    uint8_t threats=nearbyCombatThreats();
    // Hysteresis prevents oscillation when food restores a few HP.
    return threats>=3 || (threats>=2 && progress.hp*100<=maxPlayerHp()*(resting?90:75));
}

// Bosses are deliberate challenges, not routine training for a new hero.
bool preparedForBoss(const Rat &enemy) {
    return !enemy.isBoss || (skillLevel(styleSkill())>=enemy.level
        && skillLevel(SKILL_DEFENCE)>=enemy.level);
}
bool unpreparedBossThreat() {
    if(insideShop || insideTownBank)return false;
    uint8_t first=insideCave?CAVE_IMP_START:0,last=insideCave?ENEMY_COUNT:SURFACE_ENEMY_COUNT;
    for(uint8_t i=first;i<last;++i)
        if(rats[i].alive && rats[i].engaged && !preparedForBoss(rats[i])
            && hypotf(px-rats[i].x,py-rats[i].y)<=80)return true;
    return false;
}
bool combatRetreatNeeded() { return groupCombatRetreat() || unpreparedBossThreat(); }

int8_t nearestRatInRange() {
    if (insideShop || insideTownBank) return -1;
    if (progress.style == STYLE_MAGIC && progress.runes == 0) return -1;
    bool occupied = resting || seekingShop || seekingBank || seekingCraft || chopTarget >= 0
        || challengeDrive.journey == CHALLENGE_SEEK_KEEPER
        || challengeDrive.journey == CHALLENGE_SEEK_MOSSGATE
        || (challengeDrive.journey==CHALLENGE_EXPLORE_MOSSGATE && !(progress.discoveryFlags&MOSSGATE_REACHED))
        || challengeDrive.journey == CHALLENGE_SEEK_OLDWOOD
        || challengeDrive.journey == CHALLENGE_SEEK_GROVE
        || challengeDrive.journey == CHALLENGE_RETURN_HOME;
    bool underAttack = nearbyCombatThreats()>0;
    CombatFocus &focus=combatFocus[runtimeHero];
    int8_t best = -1;
    float bestDistance = playerAttackRange();
    uint8_t first = insideCave ? CAVE_IMP_START : 0;
    uint8_t last = insideCave ? ENEMY_COUNT : SURFACE_ENEMY_COUNT;
    for (uint8_t i = first; i < last; i++) {
        if (!rats[i].alive) continue;
        if(!heroManual() && !rats[i].engaged && !preparedForBoss(rats[i]))continue;
        if ((occupied || underAttack) && !rats[i].engaged) continue;
        if (inMossgateSanctuary(px,py) && !(rats[i].isRooster && rats[i].engaged)) continue;
        if (preferredSkill == PREFER_WOODCUTTING && progress.axeTier > 0 && !rats[i].engaged) continue;
        float distance = hypotf(rats[i].x - px, rats[i].y - py);
        if (distance <= bestDistance && (!wieldingSpear(progress) || tongueLineClear(px,py,rats[i].x,rats[i].y))) {
            bestDistance = distance;
            best = i;
        }
    }
    if(focus.cave==insideCave && focus.target>=first && focus.target<last) {
        const Rat &enemy=rats[focus.target];
        if(enemy.alive && enemy.engaged && hypotf(enemy.x-px,enemy.y-py)<=playerAttackRange()
            && (!inMossgateSanctuary(px,py) || enemy.isRooster)
            && (!wieldingSpear(progress) || tongueLineClear(px,py,enemy.x,enemy.y)))
            return focus.target;
    }
    focus.target=-1;
    return best;
}

void updateTorchHands() {
    if(torchInHand() && spearSelected(progress)) {
        uint8_t best=0xff;
        for(const auto &g:gearDefinitions)
            if(g.slot==GEAR_SWORD && g.kind!=WEAPON_SPEAR && packedEquipment[g.item]
                && (best==0xff || gearScore(g.item,preferredSkill)>gearScore(best,preferredSkill)))best=g.item;
        if(best!=0xff)equipCarriedGear(best,"torch_constraint");
        else {
            // With no spare one-handed weapon, keep the torch and use bare hands.
            uint8_t old=equippedItem(progress,GEAR_SWORD);
            ++packedEquipment[ITEM_BRAMBLE_SPEAR]; progress.swordTier=0;
            telemetryEquipmentChange(GEAR_SWORD,old,0xff,"torch_constraint");
            reconcileSpearShield();
        }
        saveDirty=saveSoon=true;
    } else if(!torchInHand() && packedEquipment[ITEM_BRAMBLE_SPEAR]
        && shouldEquipItem(ITEM_BRAMBLE_SPEAR))equipCarriedGear(ITEM_BRAMBLE_SPEAR,"torch_constraint");
    if(torchInHand() && progress.style==STYLE_RANGED) {
        progress.style=STYLE_MELEE;
        saveDirty=true;
        tell("Torch in the off hand.\nSwitching to one-handed melee.");
        if(telemetryEnabled)telemetryText("torch_hands","bow_blocked_switch_melee");
    } else if(!torchInHand() && preferredSkill==PREFER_RANGED && progress.style==STYLE_MELEE) {
        progress.style=STYLE_RANGED;
        saveDirty=true;
        if(telemetryEnabled)telemetryText("torch_hands","torch_stowed_restore_bow");
    }
}

uint32_t skillSuggestionRemainingMs();

void respondToEmptyMagic(uint32_t now) {
    bool playerChoice = skillSuggestionRemainingMs() > 0;
    bool restoreMagic = playerChoice && preferredSkill == PREFER_MAGIC
        && progress.style != STYLE_MAGIC;
    if (progress.style != STYLE_MAGIC && !restoreMagic) return;
    bool threatened = false;
    for (const auto &enemy : rats) {
        if (enemy.alive && enemy.engaged) { threatened = true; break; }
    }
    if (restoreMagic) {
        if (threatened && progress.runes == 0) return;
        progress.style = STYLE_MAGIC;
        saveDirty = true;
    }
    if (progress.runes > 0 || !threatened) return;
    if (progress.hp * 100 < maxPlayerHp() * 55) {
        resting = true;
        bool awayFromHome = progress.chunkX != 0 || progress.chunkY != 0;
        challengeLearnCaution(challengeDrive, now, awayFromHome);
        if (telemetryEnabled) telemetryRecord("magic_depleted", "\"decision\":\"escape\",\"hp\":%u", progress.hp);
        tell("Out of runes.\nBreaking away to recover.");
        return;
    }
    if (!torchInHand() && progress.bowTier > 0 && progress.arrows > 0) {
        progress.style = STYLE_RANGED;
        if (!playerChoice) preferredSkill = PREFER_RANGED;
        if (telemetryEnabled) telemetryText("magic_depleted", "switch_ranged");
        tell("Out of runes.\nSwitching to the bow.");
    } else {
        progress.style = STYLE_MELEE;
        if (!playerChoice) preferredSkill = PREFER_ATTACK;
        if (telemetryEnabled) telemetryText("magic_depleted", "switch_melee");
        tell("Out of runes.\nSwitching to melee.");
    }
    nextActivityReviewAt = now + ACTIVITY_REVIEW_MS;
    saveDirty = saveSoon = true;
}

uint8_t nearestBankChest() {
    uint8_t bestIndex = 0;
    float best = 1e9f;
    for (uint8_t i = 0; i < bankChests.count; i++) {
        float distance = hypotf(bankChests[i].x - px, bankChests[i].y - py);
        if (distance < best) { best = distance; bestIndex = i; }
    }
    return bestIndex;
}

void beginBankTrip() {
    activeBankChest = bankDestination(seekingBank, activeBankChest, nearestBankChest());
    seekingBank = true;
}

bool shopItemAlreadyOwned(uint8_t item) {
    if(inventoryCount(item) || bankStore.counts[item])return true;
    const auto *g=gearDefinition(item);
    return g && equippedItem(progress,g->slot)==item;
}

bool shopItemUnlocked(uint8_t item) {
    const auto *gear=gearDefinition(item);
    if(!gear || gear->shopLevel<=1)return true;
    uint8_t level=1;
    for(auto skill:{SKILL_ATTACK,SKILL_STRENGTH,SKILL_DEFENCE,SKILL_RANGED,SKILL_MAGIC})
        level=std::max(level,skillLevel(skill));
    return level>=gear->shopLevel;
}

ShopItemOffer shopItemOffer(uint8_t item) {
    if (!itemDefinitions[item].buy || !shopItemUnlocked(item) || shopItemAlreadyOwned(item) || !inventoryRoomFor(item))
        return {SHOP_ITEM_NONE, 0, ""};
    return {item, itemDefinitions[item].buy, itemNames[item]};
}

ShopItemOffer nextShopItemOffer() {
    ShopItemOffer offer{SHOP_ITEM_NONE, 0, ""};
    // Pick a useful affordable sidegrade; save toward the cheapest useful item
    // if none is affordable. The shop does not force a numbered upgrade chain.
    uint8_t candidate=SHOP_ITEM_NONE;
    int bestGain=0;
    for(const auto &g:gearDefinitions) {
        uint16_t price=itemDefinitions[g.item].buy;
        if(!price || !shopItemUnlocked(g.item) || shopItemAlreadyOwned(g.item) || !shouldEquipItem(g.item))continue;
        if(g.slot==GEAR_SWORD && progress.style!=STYLE_MELEE)continue;
        if(g.slot==GEAR_BOW && progress.style!=STYLE_RANGED)continue;
        if(g.slot==GEAR_STAFF && progress.style!=STYLE_MAGIC)continue;
        if(g.slot==GEAR_SHIELD && progress.style!=STYLE_MELEE)continue;
        if(g.slot==GEAR_AXE && preferredSkill!=PREFER_WOODCUTTING)continue;
        int gain=gearScore(g.item,preferredSkill)-gearScore(equippedItem(progress,g.slot),preferredSkill);
        bool affordable=price<=progress.gold;
        bool previousAffordable=candidate!=SHOP_ITEM_NONE && itemDefinitions[candidate].buy<=progress.gold;
        if(candidate==SHOP_ITEM_NONE || (affordable && !previousAffordable)
            || (affordable && previousAffordable && gain>bestGain)
            || (!affordable && !previousAffordable && price<itemDefinitions[candidate].buy)) {
            candidate=g.item;bestGain=gain;
        }
    }
    if(candidate!=SHOP_ITEM_NONE)return shopItemOffer(candidate);

    static const uint8_t supplies[]={ITEM_TRAIL_BREAD,ITEM_HEARTY_STEW,
        ITEM_GREATER_HEALTH_POTION,ITEM_FOCUS_TONIC};
    for(uint8_t i=0;i<4;i++) {
        if(supplies[i]==ITEM_FOCUS_TONIC && progress.style==STYLE_MELEE)continue;
        offer=shopItemOffer(supplies[i]);
        if(offer.item!=SHOP_ITEM_NONE)return offer;
    }
    return offer;
}

uint32_t desiredPurchasePrice() {
    if (seekingCampfireFuel) {
        return progress.logs == 0 && bankStore.counts[ITEM_LOG] == 0
            && !campfireBurning(gameMillis()) ? LOG_PRICE : 0;
    }
    if (preferredSkill == PREFER_WOODCUTTING && progress.axeTier == 0) return AXE_PRICE;
    if (nightTorchPurchaseReady()) return TORCH_PRICE;
    ShopItemOffer offer = nextShopItemOffer();
    return offer.item == SHOP_ITEM_NONE ? 0 : offer.price;
}

uint32_t carriedTradeValue() {
    uint32_t value = progress.saleCredit;
    for(uint8_t type=ITEM_TOAD_SKIN;type<=ITEM_DARK_RESIN;++type)
        value+=std::max<int>(0,(int)inventoryCount(type)-carriedWoodReserve(type))*itemDefinitions[type].sell;
    for(uint8_t type=ITEM_OAK_LOG;type<=ITEM_YEW_LOG;++type)
        value+=std::max<int>(0,(int)inventoryCount(type)-carriedWoodReserve(type))*itemDefinitions[type].sell;
    value += carriedAppleSaleValue();
    if (progress.logs > SHOP_LOG_TARGET) value += (progress.logs - SHOP_LOG_TARGET) * LOG_PRICE;
    for(const auto &g:gearDefinitions) {
        uint16_t keep=(equippedItem(progress,g.slot)==g.item || bankStore.counts[g.item])?0:1;
        if(packedEquipment[g.item]>keep)value+=(packedEquipment[g.item]-keep)*itemDefinitions[g.item].sell;
    }
    return value;
}

uint32_t bankTradeValue() {
    uint32_t value = bankSaleCredit;
    for(uint8_t type=ITEM_TOAD_SKIN;type<=ITEM_DARK_RESIN;++type)
        value+=(bankStore.counts[type]>woodMaterialReserve(type)?bankStore.counts[type]-woodMaterialReserve(type):0)*itemDefinitions[type].sell;
    for(uint8_t type=ITEM_OAK_LOG;type<=ITEM_YEW_LOG;++type)
        value+=(bankStore.counts[type]>woodMaterialReserve(type)?bankStore.counts[type]-woodMaterialReserve(type):0)*itemDefinitions[type].sell;
    if (bankStore.counts[ITEM_LOG] > SHOP_LOG_TARGET) {
        value += (bankStore.counts[ITEM_LOG] - SHOP_LOG_TARGET) * LOG_PRICE;
    }
    for(const auto &g:gearDefinitions) {
        uint16_t keep=(equippedItem(progress,g.slot)==g.item || packedEquipment[g.item])?0:1;
        if(bankStore.counts[g.item]>keep)value+=(bankStore.counts[g.item]-keep)*itemDefinitions[g.item].sell;
    }
    return value;
}

bool gatheringBatchInProgress() {
    return !resting && ((preferredSkill == PREFER_WOODCUTTING && progress.axeTier > 0)
        || preferredSkill == PREFER_FORAGING);
}

uint32_t carriedForageBatch() {
    return (uint32_t)progress.mushrooms + progress.herbs + progress.flint;
}

constexpr uint16_t FORAGE_BANK_BATCH = 50;

bool gatheringBatchReady() {
    return inventorySlotsUsed() >= INVENTORY_SLOT_COUNT
        || (preferredSkill == PREFER_FORAGING && carriedForageBatch() >= FORAGE_BANK_BATCH);
}

bool wantsShopVisit(uint32_t now) {
    if (gatheringBatchInProgress() && !bankCouldNotUnload) return false;
    if (inventorySaleNeeded(inventorySlotsUsed(), bankableSurplusCount(), bankCouldNotUnload)) return true;
    uint32_t price = desiredPurchasePrice();
    return price > 0 && timeReached(now, nextShopVisitAt)
        && progress.gold + carriedTradeValue() >= price;
}

bool needsBankSupplies() {
    if(woodRecipeNeedsBank())return true;
    for(const auto &g:gearDefinitions)
        if(bankStore.counts[g.item] && shouldEquipItem(g.item))return true;
    uint32_t price = desiredPurchasePrice();
    uint32_t funds = progress.gold + carriedTradeValue();
    bool bankCanFundPurchase = price > funds && bankTradeValue() > 0
        && funds + bankTradeValue() >= price;
    return (preferredSkill != PREFER_WOODCUTTING && progress.apples < 2 && bankStore.counts[ITEM_APPLE] > 0)
        || (progress.healthPotions == 0 && bankStore.counts[ITEM_HEALTH_POTION] > 0)
        || (packedEquipment[ITEM_TRAIL_BREAD] == 0 && bankStore.counts[ITEM_TRAIL_BREAD] > 0)
        || (packedEquipment[ITEM_GREATER_HEALTH_POTION] == 0 && bankStore.counts[ITEM_GREATER_HEALTH_POTION] > 0)
        || (progress.style != STYLE_MELEE && packedEquipment[ITEM_FOCUS_TONIC] == 0
            && bankStore.counts[ITEM_FOCUS_TONIC] > 0)
        || (progress.logs == 0 && bankStore.counts[ITEM_LOG] > 0)
        || (progress.style == STYLE_RANGED && progress.arrows < 10 && bankStore.counts[ITEM_ARROW] > 0)
        || (progress.style == STYLE_MAGIC && progress.runes < 10 && bankStore.counts[ITEM_TEAL_RUNE] > 0)
        || (progress.style == STYLE_MAGIC && progress.runes == 0 && progress.runestones == 0
            && bankStore.counts[ITEM_RUNESTONE] > 0)
        || bankCanFundPurchase;
}

uint16_t bankableSurplusCount() {
    uint16_t surplus = 0;
    for (uint8_t type : bankItemTypes) {
        uint16_t keep = type == ITEM_APPLE ? (preferredSkill == PREFER_WOODCUTTING ? 0 : APPLE_RESERVE)
            : type == ITEM_HEALTH_POTION ? 2
            : type == ITEM_STRENGTH_POTION ? 1 : type == ITEM_LOG ? SHOP_LOG_TARGET
            : type == ITEM_TRAIL_BREAD ? 2
            : type == ITEM_HEARTY_STEW || type == ITEM_GREATER_HEALTH_POTION ? 1
            : type == ITEM_FOCUS_TONIC ? (progress.style==STYLE_MELEE?0:1)
            : type == ITEM_ARROW ? (progress.style == STYLE_RANGED ? 50 : 0)
            : type == ITEM_TEAL_RUNE ? (progress.style == STYLE_MAGIC ? 50 : 0)
            : type == ITEM_RUNESTONE ? (progress.style == STYLE_MAGIC ? 20 : 0)
            : type == ITEM_CHICKEN_FEATHER ? 16
            : isRareWeapon(type) ? 1 : 0;
        if (inventoryCount(type) > keep) {
            surplus += inventoryItemStackable(type) ? 1 : inventoryCount(type) - keep;
        }
    }
    if (progress.saleCredit > 0 && bankSaleCredit < 65535) surplus++;
    return surplus;
}

bool wantsBankVisit(uint32_t now) {
    if (!timeReached(now, nextBankVisitAt)) return false;
    if (gatheringBatchInProgress())
        return !bankCouldNotUnload && bankableSurplusCount() > 0 && gatheringBatchReady();
    if (inventorySaleNeeded(inventorySlotsUsed(), bankableSurplusCount(), bankCouldNotUnload)) return false;
    return needsBankSupplies() || bankBatchReady(bankableSurplusCount(), inventorySlotsUsed(),
                                               progress.logs, WOODCUT_LOG_TARGET);
}

void enterTownBank(bool automatic);

void openBank(uint8_t chest, bool automatic) {
    if (chest >= bankChests.count) return;
    if(atTownBankChunk() && !insideTownBank){enterTownBank(automatic);return;}
    telemetryDecision("bank", automatic ? "automatic_transfer" : "player_opened", chest,
                      bankChests[chest].x, bankChests[chest].y + 18);
    activeBankChest = chest;
    if(insideTownBank)townBankVisitComplete=true;
    bankOpen = true;
    inventoryOpen = false;
    menu = false;
    automaticBanking = automatic;
    seekingBank = false;
    bankOpenedAt = gameMillis();
    bankChestOpenUntil = automatic ? bankOpenedAt + 2800 : 0xffffffffu;
    bankSelection = 0;
    walking = false;
    chopTarget = -1;
    for (auto &rat : rats) rat.engaged = false;
    if (automatic) {
        uint8_t before = inventorySlotsUsed();
        uint32_t forageBefore = carriedForageBatch();
        autoDepositInventory();
        bankCouldNotUnload = inventorySlotsUsed() >= 24 && inventorySlotsUsed() >= before;
        if (preferredSkill == PREFER_FORAGING && forageBefore >= FORAGE_BANK_BATCH
            && carriedForageBatch() >= forageBefore) bankCouldNotUnload = true;
        if (desiredPurchasePrice() == 0) {
            moveToBank(progress.saleCredit, bankSaleCredit);
        } else if (progress.saleCredit == 0 && bankSaleCredit > 0) {
            moveFromBank(progress.saleCredit, bankSaleCredit, 9999, 9999);
        }
        uint32_t price = desiredPurchasePrice();
        if (price > progress.gold + carriedTradeValue()
            && progress.gold + carriedTradeValue() + bankTradeValue() >= price) {
            uint16_t logBatch = logsNeededForPurchase(progress.gold + carriedTradeValue(), price,
                bankStore.counts[ITEM_LOG], SHOP_LOG_TARGET, LOG_PRICE);
            withdrawFromBank(ITEM_LOG, progress.logs + logBatch);
            for(const auto &g:gearDefinitions) {
                if(progress.gold+carriedTradeValue()>=price)break;
                uint32_t keep=equippedItem(progress,g.slot)==g.item?0:1;
                if(bankStore.counts[g.item]<=keep)continue;
                uint32_t available=bankStore.counts[g.item]-keep;
                withdrawFromBank(g.item,std::min<uint32_t>(65535,inventoryCount(g.item)+available));
            }
        }
        for(uint8_t type:bankItemTypes) {
            if(!(isTimber(type) || isFrontierMaterial(type)) || progress.gold+carriedTradeValue()>=price)continue;
            uint32_t keep=woodMaterialReserve(type),stored=bankStore.counts[type];
            if(stored<=keep)continue;
            uint32_t missing=price-progress.gold-carriedTradeValue();
            uint16_t value=itemDefinitions[type].sell;
            if(!value)continue;
            uint32_t amount=std::min<uint32_t>(stored-keep,(missing+value-1)/value);
            withdrawFromBank(type,std::min<uint32_t>(65535,inventoryCount(type)+amount));
        }
        saveBank();
        nextBankVisitAt = gameMillis() + 30000;
        tellf("Bank supplies sorted.\nInventory %u/%u -> %u/%u", before, INVENTORY_SLOT_COUNT,
              inventorySlotsUsed(), INVENTORY_SLOT_COUNT);
    }
}

void closeBank() {
    telemetryText("bank_close", automaticBanking ? "automatic_visit_complete" : "player_closed");
    bankOpen = false;
    automaticBanking = false;
    bankChestOpenUntil = gameMillis() + 500;
    invulnerableUntil = gameMillis() + 1200;
    hasRendered = false;
}

#include "town_bank_runtime.h"

bool needsCrafting() {
    bool armorReady = (!progress.chickenHat && progress.chickenFeathers >= CHICKEN_HAT_FEATHERS)
        || (!equippedCode(progress,GEAR_LEGS) && progress.chickenFeathers >= CHICKEN_PANTS_FEATHERS);
    return nextWoodRecipe(false) || armorReady || (progress.style == STYLE_MAGIC && progress.runes == 0
        && canCraftBasicRunes(progress.runestones, progress.runes));
}

void useCraftingStation(uint32_t now) {
    seekingCraft = false;
    walking = false;
    direction = facing(craftingStation.x - px, craftingStation.y - py);
    if(const auto *recipe=nextWoodRecipe(false)) {
        if(!timeReached(now,craftingUntil))return;
        // Timber is nonstackable: consuming at least four logs leaves room for
        // the output and any weapon/shield displaced by equipping it.
        setInventoryCount(recipe->timber,inventoryCount(recipe->timber)-recipe->logs);
        setInventoryCount(recipe->material,inventoryCount(recipe->material)-recipe->amount);
        ++packedEquipment[recipe->output];
        equipCarriedGear(recipe->output,"craft");
        craftingUntil=now+gameRules::CRAFT_DURATION_MS;
        saveDirty=saveSoon=true;
        tellf("Crafted %s.\nUsed %u %s.",itemNames[recipe->output],recipe->logs,itemNames[recipe->timber]);
        if(telemetryEnabled)telemetryRecord("craft","\"recipe\":\"wood_equipment\",\"item\":%u,\"timber\":%u,\"logs\":%u,\"material\":%u,\"amount\":%u",
            recipe->output,recipe->timber,recipe->logs,recipe->material,recipe->amount);
        return;
    }
    uint16_t feathersBefore = progress.chickenFeathers;
    uint32_t defenceXpBefore = progress.skillXp[SKILL_DEFENCE];
    if (craftChickenHat(progress.chickenFeathers, progress.chickenHat)) {
        craftingUntil = now + gameRules::CRAFT_DURATION_MS;
        grantSkillXp(SKILL_DEFENCE, gameRules::CHICKEN_HAT_XP);
        saveDirty = saveSoon = true;
        if (telemetryEnabled) telemetryRecord("craft", "\"recipe\":\"chicken_hat\",\"item\":%u,"
            "\"name\":\"%s\",\"cost_feathers\":%u,\"feathers_before\":%u,\"feathers_after\":%u,"
            "\"equipped\":%u,\"armor_rating\":%u,\"xp_gain\":%lu,\"xp_after\":%lu,"
            "\"chunk_x\":%d,\"chunk_y\":%d", ITEM_CHICKEN_HAT, itemNames[ITEM_CHICKEN_HAT],
            CHICKEN_HAT_FEATHERS, feathersBefore, progress.chickenFeathers, progress.chickenHat,
            clothArmorRating(), (unsigned long)(progress.skillXp[SKILL_DEFENCE] - defenceXpBefore),
            (unsigned long)progress.skillXp[SKILL_DEFENCE], progress.chunkX, progress.chunkY);
        tellf("Crafted a feather hat.\nDefence XP +%u", gameRules::CHICKEN_HAT_XP);
        return;
    }
    feathersBefore = progress.chickenFeathers;
    defenceXpBefore = progress.skillXp[SKILL_DEFENCE];
    if (!progress.clothPantsTier && craftChickenPants(progress.chickenFeathers, progress.chickenPants)) {
        craftingUntil = now + gameRules::CRAFT_DURATION_MS;
        grantSkillXp(SKILL_DEFENCE, gameRules::CHICKEN_PANTS_XP);
        saveDirty = saveSoon = true;
        if (telemetryEnabled) telemetryRecord("craft", "\"recipe\":\"chicken_pants\",\"item\":%u,"
            "\"name\":\"%s\",\"cost_feathers\":%u,\"feathers_before\":%u,\"feathers_after\":%u,"
            "\"equipped\":%u,\"armor_rating\":%u,\"xp_gain\":%lu,\"xp_after\":%lu,"
            "\"chunk_x\":%d,\"chunk_y\":%d", ITEM_CHICKEN_PANTS, itemNames[ITEM_CHICKEN_PANTS],
            CHICKEN_PANTS_FEATHERS, feathersBefore, progress.chickenFeathers, progress.chickenPants,
            clothArmorRating(), (unsigned long)(progress.skillXp[SKILL_DEFENCE] - defenceXpBefore),
            (unsigned long)progress.skillXp[SKILL_DEFENCE], progress.chunkX, progress.chunkY);
        tellf("Crafted feather pants.\nDefence XP +%u", gameRules::CHICKEN_PANTS_XP);
        return;
    }
    uint8_t made = craftBasicRunes(progress.runestones, progress.runes);
    if (!made) return;
    craftingUntil = now + gameRules::CRAFT_DURATION_MS;
    grantSkillXp(SKILL_MAGIC, made * gameRules::RUNE_CRAFT_XP);
    saveDirty = saveSoon = true;
    if (telemetryEnabled) telemetryRecord("craft", "\"recipe\":\"basic_rune\",\"count\":%u,"
        "\"runestones\":%u,\"runes\":%u,\"chunk_x\":%d,\"chunk_y\":%d",
        made, progress.runestones, progress.runes, progress.chunkX, progress.chunkY);
    tellf("Crafted %u basic runes.\nMagic XP +%u", made, made * gameRules::RUNE_CRAFT_XP);
}

bool wantsCaveVisit(uint32_t now) {
    bool needsCaveResources = progress.mushrooms + bankStore.counts[ITEM_CAVE_MUSHROOM] < CAVE_MUSHROOM_TARGET
        || progress.flint + bankStore.counts[ITEM_FLINT] < CAVE_FLINT_TARGET;
    return preferredSkill != PREFER_WOODCUTTING && timeReached(now, nextCaveVisitAt) && needsCaveResources
        && (gearPower(progress,GEAR_SWORD) >= 2 || preferredSkill == PREFER_FORAGING);
}

bool chooseChallengeTravel(float &goalX, float &goalY) {
    uint32_t now = gameMillis();
    bool healthy = progress.hp * 100 >= maxPlayerHp() * 80;
    bool supplied = inventorySlotsUsed() < INVENTORY_SLOT_COUNT;
    if (challengeCanStart(challengeDrive, now, healthy, supplied,
                          progress.chunkX, progress.chunkY)) {
        challengeDrive.journey = (progress.discoveryFlags&MOSSGATE_REACHED) && mossgateJourneyReady() ? CHALLENGE_SEEK_MOSSGATE : CHALLENGE_SEEK_OLDWOOD;
        if(preferredSkill==PREFER_WOODCUTTING && progress.axeTier && woodcutLevel()>=10 && skillLevel(SKILL_DEFENCE)>=16
            && dayNightState(progress.worldTimeMs).phase==DAY_PHASE_DAY
            && dayNightState(progress.worldTimeMs).phaseRemainingMs>6*60*1000
            && keeperDemandAvailable() && random(4)==0)challengeDrive.journey=CHALLENGE_SEEK_KEEPER;
        if (telemetryEnabled) telemetryRecord("challenge_started",
            "\"confidence\":%u,\"threshold\":%u,\"skill\":\"%s\"",
            challengeDrive.confidence, challengeDrive.threshold,
            preferredSkillNames[preferredSkill]);
        if(challengeDrive.journey==CHALLENGE_SEEK_KEEPER)tell("The keeper needs firewood.\nHollowrest lies north.\nDeliver before dusk.");
        else if (preferredSkill == PREFER_FORAGING || preferredSkill == PREFER_WOODCUTTING)
            tell("Nearby growth feels picked over.\nOldwood lies north.");
        else tell("Routine feels too easy.\nOldwood lies north.");
    }

    if (challengeDrive.journey == CHALLENGE_EXPLORE_OLDWOOD
        && timeReached(now, challengeDrive.exploreUntil)) {
        challengeDrive.journey = CHALLENGE_SEEK_GROVE;
    } else if (challengeDrive.journey == CHALLENGE_EXPLORE_GROVE
               && timeReached(now, challengeDrive.exploreUntil)) {
        challengeDrive.journey = CHALLENGE_SEEK_TIER2;
    } else if (challengeDrive.journey == CHALLENGE_EXPLORE_TIER2
               && timeReached(now, challengeDrive.exploreUntil)) {
        challengeDrive.journey = mossgateJourneyReady() ? CHALLENGE_SEEK_MOSSGATE : CHALLENGE_RETURN_HOME;
        if(challengeDrive.journey==CHALLENGE_SEEK_MOSSGATE)tell("A town beyond the trees.\nMossgate lies north,\nthen east.");
    } else if(challengeDrive.journey==CHALLENGE_EXPLORE_MOSSGATE && timeReached(now,challengeDrive.exploreUntil)) {
        challengeDrive.journey=CHALLENGE_RETURN_HOME;
    }

    if(challengeDrive.journey==CHALLENGE_SEEK_KEEPER && !keeperWorkActive())
        challengeDrive.journey=CHALLENGE_RETURN_HOME;
    switch (challengeDrive.journey) {
        case CHALLENGE_SEEK_KEEPER:
            if(progress.chunkX!=0){goalX=progress.chunkX>0?0:768;goalY=168;}
            else if(progress.chunkY!=-4){goalX=280;goalY=progress.chunkY>-4?0:768;}
            else return chooseKeeperWorkGoal(goalX,goalY);
            return true;
        case CHALLENGE_SEEK_MOSSGATE:
            if(progress.chunkY>-3){goalX=280;goalY=0;}
            else if(progress.chunkY<-3){goalX=280;goalY=768;}
            else if(progress.chunkX<2){goalX=768;goalY=168;}
            else if(progress.chunkX>2){goalX=0;goalY=168;}
            else {goalX=mossgate.arrivalX;goalY=mossgate.arrivalY;}
            telemetryDecision("journey","mossgate_north_road",-1,goalX,goalY);return true;
        case CHALLENGE_EXPLORE_MOSSGATE:
            if(atTownBankChunk() && !(progress.discoveryFlags&MOSSGATE_REACHED)) {
                goalX=mossgate.arrivalX;goalY=mossgate.arrivalY;return true;
            }
            break;
        case CHALLENGE_SEEK_OLDWOOD:
            if (progress.chunkX == 0 && progress.chunkY == 0) {
                goalX = 280; goalY = 0;
                telemetryDecision("challenge", "seek_higher_tier", -1, goalX, goalY);
                return true;
            }
            break;
        case CHALLENGE_SEEK_GROVE:
            if (progress.chunkX == 0 && progress.chunkY == -1) {
                goalX = 768; goalY = 168;
                bool gathering = preferredSkill == PREFER_FORAGING || preferredSkill == PREFER_WOODCUTTING;
                telemetryDecision("challenge", gathering ? "seek_richer_growth" : "seek_stronger_enemies",
                                  -1, goalX, goalY);
                return true;
            }
            break;
        case CHALLENGE_SEEK_TIER2:
            if (progress.chunkX == 1 && progress.chunkY == -1) {
                goalX = 0; goalY = 168;
                telemetryDecision("challenge", "seek_slateback_via_oldwood", -1, goalX, goalY);
                return true;
            }
            if (progress.chunkX == 0 && progress.chunkY == -1) {
                goalX = 280; goalY = 0;
                telemetryDecision("challenge", "seek_slateback_north", -1, goalX, goalY);
                return true;
            }
            break;
        case CHALLENGE_RETURN_HOME:
            if (progress.chunkX == 1 && progress.chunkY == -1) {
                goalX = 0; goalY = 168;
            } else if (progress.chunkX == 0 && progress.chunkY == -2) {
                goalX = 280; goalY = 768;
            } else if (progress.chunkX == 0 && progress.chunkY == -1) {
                goalX = 280; goalY = 768;
            } else if (progress.chunkX == 0 && progress.chunkY == 0) {
                challengeDrive.journey = CHALLENGE_IDLE;
                return false;
            } else if(progress.chunkX!=0) {goalX=progress.chunkX>0?0:768;goalY=168;}
            else if(progress.chunkY!=0){goalX=280;goalY=progress.chunkY>0?0:768;}
            else return false;
            telemetryDecision("challenge", "lesson_learned_return_home", -1, goalX, goalY);
            return true;
        default: break;
    }
    return false;
}

void enterCave(uint32_t now, bool fromQuarry = false) {
    clearGatherVisuals();
    insideCave = true;
    caveEnteredFromQuarry = fromQuarry;
    seekingCave = false;
    seekingShop = seekingBank = false;
    chopTarget = -1;
    px = CAVE_ENTRY_X; py = CAVE_ENTRY_Y;
    walking = false;
    invulnerableUntil = now + 1200;
    for (auto &rat : rats) rat.engaged = false;
    ensureCaveImps(now);
    rollCaveBear(now);
    tell(fromQuarry ? "You enter Slatehook Mine.\nOld tunnels join the Gloam." : "You enter the Gloam Tunnels.\nMushrooms grow in the dark.");
    saveSoon = true;
}

void leaveCave(uint32_t now) {
    clearGatherVisuals();
    insideCave = false;
    seekingCave = false;
    px = caveEnteredFromQuarry ? QUARRY_MINE_APPROACH_X : CAVE_APPROACH_X;
    py = caveEnteredFromQuarry ? QUARRY_MINE_APPROACH_Y : CAVE_APPROACH_Y;
    bool leftQuarry = caveEnteredFromQuarry;
    caveEnteredFromQuarry = false;
    direction = 2;
    walking = false;
    nextCaveVisitAt = now + CAVE_MUSHROOM_RESPAWN_MS;
    invulnerableUntil = now + 1500;
    rats[CAVE_BEAR_INDEX].engaged = false;
    tell(leftQuarry ? "Back in Old Quarry Road.\nThe mine timbers creak." : "Back in the Gloamwood.\nThe cave air still clings.");
    saveSoon = true;
}

void climbCaveLadder(uint32_t now) {
    bool firstDiscovery = !progress.ladderDiscovered;
    progress.ladderDiscovered = 1;
    insideCave = false;
    rats[CAVE_BEAR_INDEX].engaged = false;
    nextCaveVisitAt = now + CAVE_MUSHROOM_RESPAWN_MS;
    enterShop(now);
    px = 100; py = 86;
    snprintf(shopStatus, sizeof(shopStatus), "CELLAR LADDER DISCOVERED");
    tell(firstDiscovery ? "A hidden ladder!\nIt opens inside the imp cabin." : "You climb into\nthe imp cabin cellar.");
    saveDirty = saveSoon = true;
}

void descendCabinLadder(uint32_t now) {
    clearGatherVisuals();
    insideShop = false;
    insideCave = true;
    px = CAVE_LADDER_X + 16; py = CAVE_LADDER_Y;
    direction = 1;
    walking = false;
    invulnerableUntil = now + 1200;
    rollCaveBear(now);
    tell("You descend from the cabin\ninto the Gloam Tunnels.");
    saveSoon = true;
}

void updateCaveMushrooms(uint32_t now) {
    for (uint8_t i=0;i<CAVE_MUSHROOM_COUNT;i++) {
        MushroomState &state=caveMushrooms[i];
        if (!state.active && timeReached(now,state.respawnAt)) state.active=true;
        if (!state.active || hypotf(px-caveMushroomSpawns[i].x,py-caveMushroomSpawns[i].y)>9) continue;
        if (inventoryRoomFor(ITEM_CAVE_MUSHROOM)==0) { tell("Inventory full.\nThe mushrooms remain."); continue; }
        state.active=false; state.respawnAt=now+CAVE_MUSHROOM_RESPAWN_MS;
        setInventoryCount(ITEM_CAVE_MUSHROOM,progress.mushrooms+1);
        beginGatherVisual(GATHER_FORAGE, -1, caveMushroomSpawns[i].x, caveMushroomSpawns[i].y, now);
        gainForagingXp(12);
        saveDirty=true;
        tellf("Picked a cave mushroom.\nCarrying %u.",progress.mushrooms);
    }
    for (uint8_t i=0;i<CAVE_FLINT_COUNT;i++) {
        ForageState &state=caveFlint[i];
        if(!state.active && timeReached(now,state.respawnAt)) state.active=true;
        if(!state.active || hypotf(px-caveFlintSpawns[i].x,py-caveFlintSpawns[i].y)>10) continue;
        if(!inventoryRoomFor(ITEM_FLINT)) continue;
        state.active=false; state.respawnAt=now+CAVE_MUSHROOM_RESPAWN_MS;
        setInventoryCount(ITEM_FLINT,progress.flint+1); gainForagingXp(10);
        beginGatherVisual(GATHER_FORAGE, -1, caveFlintSpawns[i].x, caveFlintSpawns[i].y, now);
        tellf("Found flint.\n%u pieces stored.",progress.flint);
    }
}

void updateCaveBear(uint32_t now, float deltaTime);
void updateCaveImps(uint32_t now, float deltaTime);
void updateCombat(uint32_t now);

void updateCaveHero(uint32_t now,float deltaTime,float manualX,float manualY) {
    float dx=manualX,dy=manualY; bool manual=hypotf(dx,dy)>0.025f || heroManual();
    if (!manual && (progress.hp*100<=maxPlayerHp()*REST_START_PERCENT || combatRetreatNeeded())) resting=true;
    bool retreating=!manual && resting;
    if (!manual && spellCastCommitted(spellCast, now)) {
        walking=false;updateCaveImps(now,deltaTime);updateCaveBear(now,deltaTime);updateCombat(now);return;
    }
    if (!manual && gatherActive(gatherVisual,now) && gatherVisual.kind==GATHER_FORAGE
        && !retreating && nearestRatInRange()<0 && progress.hp*100>maxPlayerHp()*REST_START_PERCENT) {
        walking=false;
        updateCaveImps(now,deltaTime);
        updateCaveBear(now,deltaTime);
        updateCombat(now);
        return;
    }
    if(!manual && !retreating && wieldingSpear(progress)) {
        int target=nearestRatInRange();
        if(target>=0) {
            walking=false;direction=facing(rats[target].x-px,rats[target].y-py);
            updateCaveImps(now,deltaTime);updateCaveBear(now,deltaTime);updateCombat(now);return;
        }
    }
    if (!manual) {
        int target=-1; float best=1e9f,gx=CAVE_LADDER_X,gy=CAVE_LADDER_Y;
        bool needMushrooms=progress.mushrooms+bankStore.counts[ITEM_CAVE_MUSHROOM]<CAVE_MUSHROOM_TARGET;
        bool needFlint=progress.flint+bankStore.counts[ITEM_FLINT]<CAVE_FLINT_TARGET;
        if(!retreating) {
            for(uint16_t i=0;i<MAX_GROUND_ITEMS;i++) {
                const auto &item=groundItems[i];
                if(!item.active || !item.inCave || !timeReached(now,item.retryAfter)
                    || (!item.persistent && timeReached(now,item.expiresAt))
                    || !caveCanWalk(item.x,item.y)
                    || (item.type!=ITEM_GOLD && !inventoryRoomFor(item.type)))continue;
                float distance=hypotf(px-item.x,py-item.y);
                if(distance<best){best=distance;target=100+i;gx=item.x;gy=item.y;}
            }
            for(uint8_t i=0;i<CAVE_MUSHROOM_COUNT;i++) if(needMushrooms && inventoryRoomFor(ITEM_CAVE_MUSHROOM) && caveMushrooms[i].active){float d=hypotf(px-caveMushroomSpawns[i].x,py-caveMushroomSpawns[i].y);if(d<best){best=d;target=i;gx=caveMushroomSpawns[i].x;gy=caveMushroomSpawns[i].y;}}
            for(uint8_t i=0;i<CAVE_FLINT_COUNT;i++) if(needFlint && inventoryRoomFor(ITEM_FLINT) && caveFlint[i].active){float d=hypotf(px-caveFlintSpawns[i].x,py-caveFlintSpawns[i].y);if(d<best){best=d;target=CAVE_MUSHROOM_COUNT+i;gx=caveFlintSpawns[i].x;gy=caveFlintSpawns[i].y;}}
        }
        if(target<0 && hypotf(px-CAVE_LADDER_X,py-CAVE_LADDER_Y)<7){climbCaveLadder(now);return;}
        float pointX,pointY; dx=dy=0;
        if(caveNextPoint(px,py,gx,gy,pointX,pointY)){float tx=pointX-px,ty=pointY-py,d=hypotf(tx,ty);if(d>0){float step=fminf(d,HERO_SPEED*deltaTime);dx=tx/d*step;dy=ty/d*step;}}
        telemetryDecision(target>=0?"foraging":"cave_ladder",retreating?(unpreparedBossThreat()?"unprepared_boss_retreat":groupCombatRetreat()?"outnumbered_retreat":"low_hp_retreat"):target>=0?"cave_harvest":"tunnel_loop_exit",target,gx,gy);
    }
    float oldX=px,oldY=py; moveCavePlayer(px,py,dx,dy); walking=hypotf(px-oldX,py-oldY)>.025f;
    if(walking) direction=facing(dx,dy);
    if(!retreating) updateCaveMushrooms(now);
    updateCaveImps(now,deltaTime);
    updateCaveBear(now,deltaTime);
    updateCombat(now);
}

bool chooseCampfireFuelGoal(uint32_t now, float &goalX, float &goalY) {
    if (!seekingCampfireFuel) return false;
    if (campfireBurning(now) || atTownLamp()) {
        seekingCampfireFuel = false;
        return false;
    }
    if (progress.logs > 0) {
        goalX = CAMP_SEAT_X;
        goalY = CAMP_SEAT_Y;
        telemetryDecision("camp", "light_cold_fire", -1, goalX, goalY);
        return true;
    }
    if (bankStore.counts[ITEM_LOG] > 0) {
        chopTarget = -1;
        beginBankTrip();
        goalX = bankChests[activeBankChest].x;
        goalY = bankChests[activeBankChest].y + 18;
        telemetryDecision("bank", "campfire_logs_needed", activeBankChest, goalX, goalY);
        return true;
    }
    if (progress.axeTier > 0 && chooseTree(goalX, goalY)) {
        telemetryDecision("tree", "campfire_fuel_needed", chopTarget, goalX, goalY);
        return true;
    }
    if (needsShopSupplies()) {
        chopTarget = -1;
        seekingShop = true;
        goalX = SHOP_DOOR_X;
        goalY = SHOP_DOOR_Y;
        telemetryDecision("shop", "emergency_supplies", -1, goalX, goalY);
        return true;
    }
    uint32_t liquidFunds = progress.gold + progress.saleCredit;
    uint8_t appleTarget = APPLE_RESERVE;
    if (liquidFunds < LOG_PRICE) {
        appleTarget += (LOG_PRICE - liquidFunds + APPLE_SELL_PRICE - 1) / APPLE_SELL_PRICE;
    }
    if (progress.apples < appleTarget && chooseAppleTreeTarget(goalX, goalY)) {
        telemetryDecision("apple_tree", "cold_camp_funding", forageTarget, goalX, goalY);
        return true;
    }
    return false;
}

bool chooseWizardGoal(uint32_t now, float &goalX, float &goalY);

bool chooseNightGoal(uint32_t now, float &goalX, float &goalY) {
    if (!nightShelterRequired() || insideShop || insideTownBank || insideCave) return false;
    if (nightCampfireAvailable(now)) {
        resting = true;
        seekingShop = seekingBank = false;
        chopTarget = -1;
        challengeDrive.journey = CHALLENGE_IDLE;
        seekingCampfireFuel = !campfireBurning(now);
        if (chooseCampfireFuelGoal(now, goalX, goalY)) return true;
        goalX = CAMP_SEAT_X;
        goalY = CAMP_SEAT_Y;
        telemetryDecision("night", "wait_by_campfire", -1, goalX, goalY);
        return true;
    }
    if(chooseTownLampGoal(goalX,goalY)) {
        resting=true;seekingCampfireFuel=false;seekingShop=seekingBank=false;chopTarget=-1;
        challengeDrive.journey=CHALLENGE_IDLE;
        telemetryDecision("night","rest_by_town_lamp",-1,goalX,goalY);
        return true;
    }
    if (progress.chunkX != 0 || progress.chunkY != 0) {
        challengeDrive.journey = CHALLENGE_RETURN_HOME;
        if (chooseChallengeTravel(goalX, goalY)) return true;
        bool returnVertically = progress.chunkY != 0
            && (progress.chunkX == 0 || abs(progress.chunkY) >= abs(progress.chunkX));
        if (returnVertically && progress.chunkY < 0) { goalX = 280; goalY = 768; }
        else if (returnVertically) { goalX = 280; goalY = 0; }
        else if (progress.chunkX > 0) { goalX = 0; goalY = 168; }
        else { goalX = 768; goalY = 168; }
        telemetryDecision("night", "return_home_unlit", -1, goalX, goalY);
        return true;
    }
    resting = false;
    seekingCampfireFuel = false;
    seekingShop = true;
    seekingBank = false;
    goalX = SHOP_DOOR_X;
    goalY = SHOP_DOOR_Y;
    telemetryDecision("night", nightTorchPurchaseReady() ? "buy_torch_from_imp" : "stay_with_imp",
        -1, goalX, goalY);
    return true;
}

bool chooseGoal(float &goalX, float &goalY) {
    if (graveyardEscapeGoal(goalX,goalY)) return true;
    uint32_t now = gameMillis();
    uint8_t maximum = maxPlayerHp();
    bool groupPressure=combatRetreatNeeded();
    if(groupPressure) {
        resting=true;seekingShop=true;seekingBank=seekingCraft=seekingCave=false;
        chopTarget=forageTarget=runestoneTarget=-1;
        goalX=SHOP_DOOR_X;goalY=SHOP_DOOR_Y;
        telemetryDecision("shelter",unpreparedBossThreat()?"unprepared_boss_retreat":"outnumbered_retreat",-1,goalX,goalY);
        return true;
    }
    if (chooseMossgateRecovery(goalX,goalY))return true;
    if (chooseNightGoal(now, goalX, goalY)) return true;
    if (progress.hp * 100 <= maximum * REST_START_PERCENT) {
        resting = true;
        seekingShop = false;
    }
    if(resting && progress.hp * 100 < maximum * REST_END_PERCENT && chooseTownLampGoal(goalX,goalY)) {
        seekingCampfireFuel=false;seekingShop=seekingBank=false;chopTarget=-1;
        telemetryDecision("camp","town_lamp_recovery",-1,goalX,goalY);
        return true;
    }
    if (resting && progress.hp * 100 < maximum * REST_END_PERCENT
        && !campfireBurning(now) && progress.logs == 0) {
        seekingCampfireFuel = true;
    }
    if (resting && progress.hp * 100 < maximum * REST_END_PERCENT) {
        if (wantsBankVisit(now) && needsBankSupplies()) {
            chopTarget = -1;
            beginBankTrip();
            goalX = bankChests[activeBankChest].x;
            goalY = bankChests[activeBankChest].y + 18;
            telemetryDecision("bank", "low_hp_resupply", activeBankChest, goalX, goalY);
            return true;
        }
        if (chooseCampfireFuelGoal(now, goalX, goalY)) return true;
        chopTarget = -1;
        goalX = CAMP_SEAT_X;
        goalY = CAMP_SEAT_Y;
        telemetryDecision("camp", "low_hp_recovery", -1, goalX, goalY);
        return true;
    }
    if (resting) resting = false;
    if(chooseKeeperWorkGoal(goalX,goalY))return true;
    if(challengeDrive.journey==CHALLENGE_SEEK_KEEPER && chooseChallengeTravel(goalX,goalY))return true;
    if (chooseCampfireFuelGoal(now, goalX, goalY)) return true;

    if (chooseWizardGoal(now, goalX, goalY)) return true;

    if (seekingCraft || needsCrafting()) {
        seekingCraft = true;
        seekingBank = seekingShop = false;
        goalX = craftingStation.approachX;
        goalY = craftingStation.approachY;
        telemetryDecision("crafting", "recipe_ready", -1, goalX, goalY);
        return true;
    }

    if (seekingBank || (wantsBankVisit(now) && (needsBankSupplies() || !wantsShopVisit(now)))) {
        beginBankTrip();
        goalX = bankChests[activeBankChest].x;
        goalY = bankChests[activeBankChest].y + 18;
        telemetryDecision("bank", needsBankSupplies() ? "resupply_or_stored_equipment" : "deposit_surplus",
                  activeBankChest, goalX, goalY);
        return true;
    }

    if (seekingShop || wantsShopVisit(now)) {
        clearingJunk = clearingJunk || inventorySaleNeeded(inventorySlotsUsed(), bankableSurplusCount(), bankCouldNotUnload);
        seekingShop = true;
        seekingBank = false;
        goalX = SHOP_DOOR_X;
        goalY = SHOP_DOOR_Y;
        telemetryDecision("shop", clearingJunk ? "sell_inventory_surplus" : "wanted_purchase_fundable", -1, goalX, goalY);
        return true;
    }
    float best = 1e9f;
    bool found = false;
    int lootTarget = -1;
    for (const auto &item : groundItems) {
        if (!item.active || item.inCave != insideCave || !timeReached(now, item.retryAfter)) continue;
        float distance = hypotf(item.x - px, item.y - py);
        if (distance < best) {
            best = distance;
            goalX = item.x;
            goalY = item.y;
            found = true;
            lootTarget = &item - groundItems;
        }
    }
    if (found) {
        telemetryDecision("loot", "nearby_drop", lootTarget, goalX, goalY);
        return true;
    }

    if (preferredSkill != PREFER_WOODCUTTING
        && progress.chunkX == 0 && progress.chunkY == 0 && progress.apples < 3
        && chooseAppleTreeTarget(goalX, goalY)) {
        telemetryDecision("apple_tree", "beginner_food_supply", forageTarget, goalX, goalY);
        return true;
    }

    if (chooseLoggingCampGoal(goalX, goalY)) return true;
    if (chooseChallengeTravel(goalX, goalY)) return true;

    if (wantsCaveVisit(now)) {
        seekingCave = true;
        goalX = CAVE_APPROACH_X; goalY = CAVE_APPROACH_Y;
        telemetryDecision("cave", "foraging_stock_low", -1, goalX, goalY);
        return true;
    }

    if (preferredSkill == PREFER_FORAGING) {
        if (chooseForagingTarget(goalX, goalY)) {
            telemetryDecision("foraging", "environment_harvest", forageTarget, goalX, goalY);
            return true;
        }
    }

    if (progress.style == STYLE_MAGIC && progress.runes == 0 && progress.runestones == 0) {
        if (chooseRunestoneTarget(goalX, goalY)) {
            telemetryDecision("runestone", "magic_training_and_material", runestoneTarget, goalX, goalY);
            return true;
        }
    }

    if (preferredSkill == PREFER_WOODCUTTING && progress.axeTier > 0) {
        if (inventoryRoomFor(ITEM_LOG) && chooseTree(goalX, goalY)) {
            telemetryDecision("tree", "woodcutting_training", chopTarget, goalX, goalY);
            return true;
        }
        chopTarget = -1;
        goalX = CAMP_SEAT_X;
        goalY = CAMP_SEAT_Y;
        telemetryDecision("camp", !inventoryRoomFor(ITEM_LOG)
                  ? "wood_batch_complete" : "no_eligible_tree", -1, goalX, goalY);
        return true;
    }

    if (!resting) {
        int enemyTarget = -1;
        uint8_t bestLevel = 0;
        bool seekingChallengeEnemy = challengeDrive.journey == CHALLENGE_EXPLORE_OLDWOOD
            || challengeDrive.journey == CHALLENGE_EXPLORE_GROVE;
        bool beginnerHunt = progress.chunkX == 0 && progress.chunkY == 0
            && skillLevel((Skill)preferredCombatSkill(preferredSkill)) <= 3;
        uint8_t firstEnemy = beginnerHunt ? CHICKEN_START : 0;
        uint8_t lastEnemy = SURFACE_ENEMY_COUNT;
        for (uint8_t i = firstEnemy; i < lastEnemy; i++) {
            const Rat &rat = rats[i];
            if (!rat.alive || !preparedForBoss(rat)) continue;
            float distance = hypotf(rat.x - px, rat.y - py);
            if ((seekingChallengeEnemy && (rat.level > bestLevel
                    || (rat.level == bestLevel && distance < best)))
                || (!seekingChallengeEnemy && distance < best)) {
                best = distance;
                bestLevel = rat.level;
                goalX = rat.x;
                goalY = rat.y;
                found = true;
                enemyTarget = i;
            }
        }
        if (found) telemetryDecision("enemy", preferredSkill == PREFER_WOODCUTTING
            ? "earn_axe_funds" : "combat_training", enemyTarget, goalX, goalY);
    }
    if (found) return true;

    goalX = WORLD_SPAWN_X;
    goalY = WORLD_SPAWN_Y;
    telemetryDecision("camp", "no_available_target", -1, goalX, goalY);
    return true;
}

void enterShop(uint32_t now) {
#ifdef CARDPUTER_HOLLOWROAD
    interactionPanel=InteractionPanel::NONE;
    manualInnRest=false;
#endif
    shopVisits[runtimeHero] = {};
    mossgateInnStartedAt[runtimeHero]=0;
    clearGatherVisuals();
    telemetryDecision("shop", "inside_trading", -1, SHOP_DOOR_X, SHOP_DOOR_Y);
    insideShop = true;
    seekingShop = false;
    chopTarget = -1;
    shopEnteredAt = now;
    nextTradeAt = now + 1500;
    snprintf(shopStatus, sizeof(shopStatus), "Walk to the counter");
    px = 64; py = 110;
    playerEffectUntil = ratEffectUntil = now;
    for (auto &rat : rats) rat.engaged = false;
    if(atInnChunk())tellf("Welcome to %s.\nSupper, shelter and supplies.",localInnName());
    else tell(chunkBiomeTier({progress.chunkX,progress.chunkY})==3
            ?"The road imp welcomes you.\nTrading is automatic."
            :"The imp welcomes you.\nTrading is automatic.");
    saveSoon = true;
}

void leaveShop(uint32_t now) {
#ifdef CARDPUTER_HOLLOWROAD
    interactionPanel=InteractionPanel::NONE;
    manualInnRest=false;
#endif
    shopVisits[runtimeHero] = {};
    telemetryText("shop_leave", "visit_complete");
    insideShop = false;
    mossgateInnStartedAt[runtimeHero]=0;
    mossgateInnSleeping[runtimeHero]=false;
    seekingShop = false;
    clearingJunk = false;
    bankCouldNotUnload = false;
    px = SHOP_DOOR_X; py = SHOP_DOOR_Y + 8;
    nextShopVisitAt = now + SHOP_COOLDOWN_MS;
    invulnerableUntil = now + 2000;
    walking = false;
    saveSoon = true;
    tell("Back on the road.");
}

bool sellInventorySurplus(uint32_t now) {
    for (uint8_t type : bankItemTypes) {
        uint16_t keep = type == ITEM_APPLE ? (preferredSkill == PREFER_WOODCUTTING ? 0 : APPLE_RESERVE)
            : type == ITEM_HEALTH_POTION ? 2
            : type == ITEM_STRENGTH_POTION ? 1 : type == ITEM_LOG ? SHOP_LOG_TARGET
            : type == ITEM_TRAIL_BREAD ? 2
            : type == ITEM_HEARTY_STEW || type == ITEM_GREATER_HEALTH_POTION ? 1
            : type == ITEM_FOCUS_TONIC ? (progress.style==STYLE_MELEE?0:1)
            : type == ITEM_ARROW || type == ITEM_TEAL_RUNE ? 50
            : type == ITEM_RUNESTONE ? inventoryCount(type)
            : isRareWeapon(type) ? inventoryCount(type) : 0;
        if(const auto *g=gearDefinition(type))
            keep=(equippedItem(progress,g->slot)==type || bankStore.counts[type])?0:1;
        keep=std::max<uint16_t>(keep,carriedWoodReserve(type));
        uint16_t count = inventoryCount(type);
        if (count <= keep) continue;
        uint16_t sold = count - keep;
        uint16_t price = type == ITEM_LOG ? LOG_PRICE : type == ITEM_APPLE ? APPLE_SELL_PRICE
            : itemDefinitions[type].sell;
        uint32_t before = progress.gold;
        setInventoryCount(type, keep);
        addGold(progress, (uint32_t)sold * price);
        tradeVisualAsset = itemAssets[type];
        tradeVisualToHero = false;
        tradeVisualUntil = now + 1100;
        if (telemetryEnabled) telemetryRecord("surplus_sale", "\"item\":%u,\"sold\":%u,\"kept\":%u,\"gold_earned\":%lu",
            type, sold, keep, (unsigned long)(progress.gold - before));
        tellf("Sold %u surplus items.\nInventory %u/28", sold, inventorySlotsUsed());
        saveBank();
        saveSoon = true;
        return true;
    }
    clearingJunk = false;
    bankCouldNotUnload = false;
    return false;
}

void performShopTrade(uint32_t now, bool allowPurchase) {
        nextTradeAt = now + 1300;
        uint32_t purchase = desiredPurchasePrice();
        if (clearingJunk && sellInventorySurplus(now)) {
            snprintf(shopStatus, sizeof(shopStatus), "SELLING SURPLUS  %u/28", inventorySlotsUsed());
        } else if (purchase == 0) {
            snprintf(shopStatus, sizeof(shopStatus), "NO PURCHASE PLANNED");
        } else if (progress.gold < purchase && progress.saleCredit) {
            uint16_t sold = std::min<uint32_t>(progress.saleCredit, purchase - progress.gold);
            addGold(progress, sold);
            progress.saleCredit -= sold;
            tradeVisualAsset = ASSET_GOLD_COINS;
            tradeVisualToHero = true;
            tradeVisualUntil = now + 1100;
            snprintf(shopStatus, sizeof(shopStatus), "SOLD LOOT  +%u GOLD", sold);
            tellf("Imp pays %u gold.\nPurse: %lu", sold, (unsigned long)progress.gold);
            saveSoon = true;
        } else if (progress.gold < purchase && carriedTradeValue() > 0) {
            if(sellInventorySurplus(now))return;
            tradeVisualToHero = false;
            tradeVisualUntil = now + 1100;
            snprintf(shopStatus, sizeof(shopStatus), "FUNDING PURCHASE  %luG", (unsigned long)progress.gold);
            saveBank();
            saveSoon = true;
        } else if (!allowPurchase) {
            return;
        } else if (seekingCampfireFuel && progress.logs == 0
               && bankStore.counts[ITEM_LOG] == 0 && progress.gold >= LOG_PRICE) {
            progress.gold -= LOG_PRICE;
            progress.logs++;
            tradeVisualAsset = ASSET_FIREWOOD_LOGS;
            tradeVisualToHero = true;
            tradeVisualUntil = now + 1100;
            snprintf(shopStatus, sizeof(shopStatus), "BOUGHT FIREWOOD  -%uG", LOG_PRICE);
            tell("Bought an emergency log.");
            saveSoon = true;
        } else if (nightTorchPurchaseReady()
                   && progress.gold >= TORCH_PRICE + TORCH_GOLD_RESERVE) {
            progress.gold -= TORCH_PRICE;
            progress.nightFlags |= NIGHT_TORCH_OWNED;
            tradeVisualAsset = ASSET_NIGHT_TORCH_0;
            tradeVisualToHero = true;
            tradeVisualUntil = now + 1100;
            snprintf(shopStatus, sizeof(shopStatus), "BOUGHT TORCH  -%uG", TORCH_PRICE);
            tell("The imp sells you a torch.\nNight roads are open.");
            if (telemetryEnabled) telemetryRecord("night_torch_purchase",
                "\"price\":%u,\"gold_remaining\":%lu", TORCH_PRICE,
                (unsigned long)progress.gold);
            saveDirty = saveSoon = true;
        } else if (preferredSkill == PREFER_WOODCUTTING && progress.axeTier == 0 && progress.gold >= AXE_PRICE) {
            progress.gold -= AXE_PRICE;
            progress.axeTier = 1;
            tradeVisualAsset = ASSET_WOOD_AXE;
            tradeVisualToHero = true;
            tradeVisualUntil = now + 1100;
            snprintf(shopStatus, sizeof(shopStatus), "BOUGHT WOOD AXE  -%uG", AXE_PRICE);
            tell("Bought a wood axe.\nTrees can now be chopped.");
            saveSoon = true;
        } else if (preferredSkill == PREFER_WOODCUTTING && progress.axeTier == 0) {
            snprintf(shopStatus, sizeof(shopStatus), "WOOD AXE %uG (NEED %u)", AXE_PRICE,
                     AXE_PRICE - std::min<uint32_t>(AXE_PRICE, progress.gold));
        } else if (resting && progress.logs < SHOP_LOG_TARGET && bankStore.counts[ITEM_LOG] == 0 && progress.gold >= LOG_PRICE) {
            progress.gold -= LOG_PRICE;
            progress.logs++;
            tradeVisualAsset = ASSET_FIREWOOD_LOGS;
            tradeVisualToHero = true;
            tradeVisualUntil = now + 1100;
            snprintf(shopStatus, sizeof(shopStatus), "BOUGHT FIREWOOD  -%uG", LOG_PRICE);
            tellf("Bought firewood.\nLogs: %u", progress.logs);
            saveSoon = true;
        } else {
            ShopItemOffer offer = nextShopItemOffer();
            if (buyShopItem(progress, offer, [](uint8_t item) {
                    return inventoryRoomFor(item) && pickupItem(item) > 0;
                })) {
                tradeVisualAsset = itemAssets[offer.item];
                tradeVisualToHero = true;
                tradeVisualUntil = now + 1100;
                snprintf(shopStatus, sizeof(shopStatus), "BOUGHT %s  -%uG", itemNames[offer.item], offer.price);
                tellf("Bought %s\nfor %u gold.", itemNames[offer.item], offer.price);
                if (telemetryEnabled) telemetryRecord("shop_item_purchase", "\"item\":%u,\"price\":%u,\"carried\":%u",
                    offer.item, offer.price, inventoryCount(offer.item));
                saveBank();
                saveSoon = true;
            } else if (offer.item == SHOP_ITEM_NONE) {
                snprintf(shopStatus, sizeof(shopStatus), "NO GEAR ITEMS NEEDED");
            } else {
                snprintf(shopStatus, sizeof(shopStatus), "%s  %uG (NEED %u)", offer.name,
                         offer.price, offer.price - std::min<uint32_t>(offer.price, progress.gold));
            }
        }
}

#include "shop_visit_runtime.h"

void updateShop(uint32_t now, float dt, float dx, float dy) {
#ifdef CARDPUTER_HOLLOWROAD
    if(manualInnRest) {
        if(hypotf(dx,dy)>.025f)manualInnRest=false;
        else if(updateMossgateInn(now,false))return;
        else manualInnRest=false;
    }
#endif
    if(updateMossgateInn(now,hypotf(dx,dy)>.025f || heroManual()))return;
    if (!atTownBankChunk()) { updateHutVisit(now, dt, dx, dy); return; }
    float oldX = px, oldY = py;
    if (hypotf(dx, dy) <= 0.025f && !heroManual()) {
        float goalY = now - shopEnteredAt < 12000 ? 88 : 114;
        dy = copysignf(fminf(fabsf(goalY-py), HERO_SPEED*dt), goalY-py);
        dx = copysignf(fminf(fabsf(64-px), HERO_SPEED*dt), 64-px);
    }
    px = constrain(px + dx, 16.0f, 112.0f);
    py = constrain(py + dy, 80.0f, 116.0f);
    walking = hypotf(px-oldX, py-oldY) > 0.025f;
    if (walking) direction = facing(px-oldX, py-oldY);
    bool waitWithImp = shouldShelterWithImp(now);
    bool automaticTrade=true;
#ifdef CARDPUTER_HOLLOWROAD
    automaticTrade=!heroManual();
#endif
    if (automaticTrade && py < 96 && timeReached(now, nextTradeAt)) performShopTrade(now, true);
    if (telemetryEnabled && now + 1300 == nextTradeAt) telemetryText("trade", shopStatus);
    if ((!waitWithImp || heroManual()) && now - shopEnteredAt > 1000 && py >= 113 && fabsf(px-64) < 12)
        leaveShop(now);
}

void updateMossgateResidents(uint32_t now, float deltaTime) {
    if (!atTownBankChunk() || insideTownBank || insideShop || insideCave) return;
    for (uint8_t index = 0; index < MOSSGATE_RESIDENT_COUNT; index++) {
        MossgateResidentRuntime &state = mossgateResidentRuntime[index];
        const MossgateResident &resident = mossgateResidents[index];
        if (!state.initialized) {
            state.x = resident.x;
            state.y = resident.y;
            state.direction = resident.direction;
            state.waypoint = resident.patrolCount > 1 ? 1 : 0;
            state.initialized = true;
        }
        if (timeReached(now, state.pauseUntil)) {
            const MossgateWaypoint &target = mossgateResidentPatrols[resident.patrolStart + state.waypoint];
            float dx = target.x - state.x;
            float dy = target.y - state.y;
            float distance = hypotf(dx, dy);
            if (distance <= 2.0f) {
                state.waypoint = (state.waypoint + 1) % resident.patrolCount;
                state.pauseUntil = now + 500;
                state.blockedSince = 0;
                state.walking = false;
            } else {
                float step = fminf(distance, MOSSGATE_RESIDENT_SPEED * deltaTime);
                float oldX = state.x;
                float oldY = state.y;
                movePlayer(state.x, state.y, dx / distance * step, dy / distance * step);
                state.walking = hypotf(state.x - oldX, state.y - oldY) > 0.01f;
                if (state.walking) {
                    state.direction = facing(state.x - oldX, state.y - oldY);
                    state.blockedSince = 0;
                } else if (!state.blockedSince) {
                    state.blockedSince = now;
                } else if (now - state.blockedSince > 2000) {
                    state.waypoint = (state.waypoint + 1) % resident.patrolCount;
                    state.pauseUntil = now + 500;
                    state.blockedSince = 0;
                }
            }
        } else {
            state.walking = false;
        }
    }
}

void updateHero(float deltaTime, float manualX, float manualY) {
    updateMossgateArrival(gameMillis());
    updateLoggingCamp(gameMillis());
    float dx = manualX;
    float dy = manualY;
    bool steering = hypotf(dx, dy) > 0.025f;
    bool manual = steering || heroManual();
    if (!manual && spellCastCommitted(spellCast, gameMillis())) { walking = false; return; }
    if (!manual && gatherActive(gatherVisual,gameMillis()) && gatherVisual.kind==GATHER_FORAGE
        && !combatRetreatNeeded() && nearestRatInRange()<0 && progress.hp*100>maxPlayerHp()*REST_START_PERCENT) {
        walking=false; return;
    }
    float travelSpeed = worldTravelSpeedMultiplier(px, py);
    if (manual) {
        dx *= travelSpeed;
        dy *= travelSpeed;
    }
    if (steering) chopTarget = runestoneTarget = -1;
    respondToEmptyMagic(gameMillis());
    int8_t target = nearestRatInRange();
    if (seekingCave || resting) target = -1;
    if (nightShelterRequired() && !manual) target = -1;
    if (!manual && insideGraveyardGrounds()
        && (graveyardGateClosed || dayNightState(progress.worldTimeMs).phase==DAY_PHASE_DUSK)) target=-1;
    uint8_t maximum = maxPlayerHp();
    if (progress.hp * 100 <= maximum * REST_START_PERCENT || (!manual && combatRetreatNeeded())) {
        resting = true;
        seekingShop = !manual && combatRetreatNeeded() && !insideGraveyardGrounds();
        target = -1;
    }
    if (!resting && !manual && !keeperWorkActive() && wantsBankVisit(gameMillis())
        && (needsBankSupplies() || !wantsShopVisit(gameMillis()))) {
        beginBankTrip();
        target = -1;
    }
    if (!resting && !manual && !keeperWorkActive() && !seekingBank && wantsShopVisit(gameMillis())) {
        seekingShop = true;
        seekingBank = false;
        target = -1;
    }

    bool hasAutoGoal = false;
    float autoGoalX = 0;
    float autoGoalY = 0;
    if (!manual) {
        if (seekingCave && hypotf(px-CAVE_APPROACH_X,py-CAVE_APPROACH_Y) < 7) { enterCave(gameMillis()); return; }
        if (seekingShop && hypotf(px-SHOP_DOOR_X, py-SHOP_DOOR_Y) < 7) { enterShop(gameMillis()); return; }
        if (seekingCraft && hypotf(px-craftingStation.approachX,
                                  py-craftingStation.approachY) < 6) {
            useCraftingStation(gameMillis());
            return;
        }
        if (seekingBank && hypotf(px-bankChests[activeBankChest].x,
                                 py-(bankChests[activeBankChest].y+18)) < 6) {
            openBank(activeBankChest, true);
            return;
        }
        dx = 0;
        dy = 0;
        float goalX, goalY;
        if (target < 0 && chooseGoal(goalX, goalY) && hypotf(goalX - px, goalY - py) > 3.0f) {
            hasAutoGoal = true;
            autoGoalX = goalX;
            autoGoalY = goalY;
            float pointX, pointY;
            if (navNextPoint(nav, px, py, goalX, goalY, pointX, pointY)) {
                int32_t startCell = navCellNear(nav, px, py);
                int32_t goalCell = navCellNear(nav, goalX, goalY);
                int32_t weightedCost = startCell >= 0 ? nav.distance[startCell] : NAV_UNREACHABLE;
                telemetryPathPlan(true, startCell, goalCell, weightedCost, "", px, py,
                                  goalX, goalY, pointX, pointY);
                float toX = pointX - px;
                float toY = pointY - py;
                float distance = hypotf(toX, toY);
                if (distance > 0.0f) {
                    float step = fminf(distance, HERO_SPEED * travelSpeed * deltaTime);
                    dx = toX / distance * step;
                    dy = toY / distance * step;
                }
            } else {
                int32_t startCell = navCellNear(nav, px, py);
                int32_t goalCell = navCellNear(nav, goalX, goalY);
                const char *failureReason = startCell < 0 ? "start_unmapped"
                    : goalCell < 0 ? "goal_unmapped"
                    : nav.goalCell != goalCell ? "path_build_failed" : "disconnected";
                telemetryPathPlan(false, startCell, goalCell, -1, failureReason, px, py,
                                  goalX, goalY, px, py);
                if (telemetryEnabled && timeReached(gameMillis(), telemetryPathWarningAt)) {
                    telemetryRecord("path_failure",
                                    "\"goal\":\"%s\",\"reason\":\"%s\",\"target\":%d,"
                                    "\"failure_reason\":\"%s\",\"start_cell\":%ld,\"goal_cell\":%ld,"
                                    "\"chunk_x\":%d,\"chunk_y\":%d,\"x\":%.1f,\"y\":%.1f,"
                                    "\"goal_x\":%.1f,\"goal_y\":%.1f",
                                    telemetryGoal, telemetryReason, telemetryTarget, failureReason,
                                    (long)startCell, (long)goalCell, progress.chunkX, progress.chunkY,
                                    px, py, goalX, goalY);
                    telemetryPathWarningAt = gameMillis() + 5000;
                }
            }
        }
    }
    if (manual) telemetryDecision("manual", "tilt_or_serial_input", -1, px + dx, py + dy);
    else if (target >= 0) telemetryDecision("combat", "enemy_in_attack_range", target, rats[target].x, rats[target].y);

    float oldX = px;
    float oldY = py;
    movePlayer(px, py, dx, dy);
    walking = hypotf(px - oldX, py - oldY) > 0.025f;
    if (walking) direction = facing(dx, dy);
    else if (target >= 0) direction = facing(rats[target].x - px, rats[target].y - py);
    else if (chopTarget >= 0) direction = facing(worldProps[chopTarget].x - px, worldProps[chopTarget].y - py);
    else if (atCampSeat()) direction = facing(CAMPFIRE_X - px, CAMPFIRE_Y - py);

    if (transitionWorldChunk(dx, dy, gameMillis())) return;

    if (hasAutoGoal) {
        uint32_t now = gameMillis();
        float remaining = hypotf(autoGoalX - px, autoGoalY - py);
        if (hypotf(autoGoalX-lastAutoGoalX, autoGoalY-lastAutoGoalY) > 2.0f) {
            lastAutoGoalX = autoGoalX;
            lastAutoGoalY = autoGoalY;
            lastAutoDistance = remaining;
            autoGoalTravelled = 0;
            autoGoalCheckedAt = now;
        } else {
            autoGoalTravelled += hypotf(px-oldX, py-oldY);
            if (now - autoGoalCheckedAt < 1800) return;
            if (!navigationProgressed(autoGoalTravelled)) {
                if (telemetryEnabled) telemetryRecord("stuck",
                    "\"goal\":\"%s\",\"target\":%d,\"distance\":%.1f,\"previous_distance\":%.1f,"
                    "\"travelled\":%.3f,\"x\":%.1f,\"y\":%.1f", telemetryGoal, telemetryTarget,
                    remaining, lastAutoDistance, autoGoalTravelled, px, py);
                for (auto &item : groundItems) {
                    if (item.active && hypotf(item.x-autoGoalX, item.y-autoGoalY) < 2.0f)
                        item.retryAfter = now + 10000;
                }
                if (strcmp(telemetryGoal, "foraging") == 0 && forageTarget >= 0) {
                    rejectedForageTarget = forageTarget;
                    forageTargetRetryAt = now + 10000;
                    forageTarget = -1;
                }
                int32_t recoveryCell = navCellNear(nav, px, py);
                if (recoveryCell >= 0) {
                    float recoveryX = navCellX((uint16_t)recoveryCell);
                    float recoveryY = navCellY((uint16_t)recoveryCell);
                    if (canWalk(recoveryX, recoveryY)) {
                        px = recoveryX;
                        py = recoveryY;
                        nav.goalCell = -1;
                        if (telemetryEnabled) telemetryRecord("path_recovery",
                            "\"x\":%.1f,\"y\":%.1f,\"cell\":%ld",
                            px, py, (long)recoveryCell);
                    }
                }
                lastAutoGoalX = lastAutoGoalY = -1;
            } else {
                lastAutoDistance = remaining;
                autoGoalCheckedAt = now;
                autoGoalTravelled = 0;
            }
        }
    }
}

void updateRats(uint32_t now, float deltaTime) {
    for (uint8_t i = 0; i < ENCOUNTER_COUNT; i++) {
        Rat &rat = rats[i];
        const EncounterInfo &spot = encounters[i];
        rat.walking = false;
        if (shadowEncounter(rat, i))
            rat.isHumanoid = dayNightState(progress.worldTimeMs).phase == DAY_PHASE_NIGHT;
        if (!rat.alive) {
            if ((rat.enemyDefinition==ENEMY_GRAVE_REVENANT || rat.enemyDefinition==ENEMY_BONE_STALKER)) continue;
            if (rat.isCampWarden && (progress.discoveryFlags & DEADFALL_CLEARED)) continue;
            if (timeReached(now, rat.respawnAt)) spawnRat(i, now);
            continue;
        }

        if(atGraveyardSurface() && rat.enemyDefinition==ENEMY_BONE_STALKER) {
            updateGraveyardHunter(i,now,deltaTime);
            continue;
        }

        float lightX, lightY;
        if (isShadow(rat) && shadowLightAt(rat.x, rat.y, now, lightX, lightY)) {
            rat.engaged = false;
            float awayX = rat.x - lightX, awayY = rat.y - lightY;
            float distance = hypotf(awayX, awayY);
            if (distance < 0.01f) { awayX = 1; awayY = 0; distance = 1; }
            float oldX = rat.x, oldY = rat.y;
            movePlayer(rat.x, rat.y, awayX / distance * RAT_CHASE_SPEED * deltaTime,
                       awayY / distance * RAT_CHASE_SPEED * deltaTime);
            rat.walking = hypotf(rat.x - oldX, rat.y - oldY) > 0.02f;
            if (rat.walking) rat.direction = facing(awayX, awayY);
            continue;
        }

        float heroFromSpot = hypotf(px - spot.x, py - spot.y);
        if (heroFromSpot < spot.activationRadius && timeReached(now, invulnerableUntil)) {
            if (rat.isCampWarden && !rat.warned) {
                rat.warned = true;
                tell("Briar Jack lifts\nhis axe. Stay back.");
            }
            if (rat.isBoss && !rat.engaged && !rat.warned) {
                rat.warned = true;
                tellf("%s roars!\nRetreat if unprepared.",
                      enemyDefinitions[rat.enemyDefinition].name);
            }
            rat.engaged = true;
        }
        if (heroFromSpot > spot.leashRadius + 32 || inMossgateSanctuary(px,py)) rat.engaged = false;

        if(!rat.engaged)rat.tongueAt=0;
        if(rat.tongueAt && now-rat.tongueAt<TOAD_TONGUE_END_MS)continue;
        float targetX = rat.engaged ? px : spot.x;
        float targetY = rat.engaged ? py : spot.y;
        float stopDistance = rat.engaged ? (rat.isBoss ? 20.0f : 15.0f) : 1.5f;
        float speed = rat.engaged ? (rat.isBoss ? BEAR_CHASE_SPEED : RAT_CHASE_SPEED)
                                  : (rat.isBoss ? BEAR_RETURN_SPEED : RAT_RETURN_SPEED);
        if (rat.enemyDefinition==ENEMY_GRAVE_REVENANT) speed=GRAVEYARD_REVENANT_SPEED;
        float toX = targetX - rat.x;
        float toY = targetY - rat.y;
        float distance = hypotf(toX, toY);

        if (!rat.engaged && distance <= stopDistance) rat.hp = enemyMaxHp(rat);
        if (distance > stopDistance) {
            float step = fminf(distance - stopDistance, speed * deltaTime);
            float moveX = toX / distance * step;
            float moveY = toY / distance * step;
            float oldX = rat.x;
            float oldY = rat.y;
            if (!isShadow(rat) || !shadowLightAt(rat.x + moveX, rat.y + moveY, now, lightX, lightY))
                movePlayer(rat.x, rat.y, moveX, moveY);
            rat.walking = hypotf(rat.x - oldX, rat.y - oldY) > 0.02f;
            if (rat.walking) rat.direction = facing(moveX, moveY);
        } else if (rat.engaged) {
            rat.direction = facing(px - rat.x, py - rat.y);
        }
    }
}

void updateChickens(uint32_t now, float deltaTime = 0.0f) {
    for (uint8_t slot = 0; slot < CHICKEN_COUNT; slot++) {
        Rat &chicken = rats[CHICKEN_START + slot];
        chicken.walking = false;
        if (!chicken.alive) {
            if (chicken.respawnAt && timeReached(now, chicken.respawnAt)) spawnChicken(slot, now);
            continue;
        }
        if (chicken.isRooster) {
            const auto &home = chickenSpawns[slot];
            float distance = hypotf(chicken.x-px, chicken.y-py);
            float heroFromHome = hypotf(px-home.x, py-home.y);
            if (distance < 48 && heroFromHome < 64) chicken.engaged = true;
            if (heroFromHome > 80) chicken.engaged = false;
            float targetX = chicken.engaged ? px : home.x;
            float targetY = chicken.engaged ? py : home.y;
            float dx = targetX-chicken.x, dy = targetY-chicken.y;
            float length = hypotf(dx,dy);
            if (length > (chicken.engaged ? 14.0f : 1.0f)) {
                float step = std::min(length, 26.0f * deltaTime);
                movePlayer(chicken.x,chicken.y,dx/length*step,dy/length*step);
                chicken.walking = step > 0;
                chicken.direction = facing(dx,dy);
            }
            continue;
        }
        // Hens only defend their small space after being attacked.
        if (chicken.engaged && hypotf(chicken.x - px, chicken.y - py) > 34.0f) chicken.engaged = false;
        if (chicken.engaged) chicken.direction = facing(px - chicken.x, py - chicken.y);
    }
}

void updateCaveImps(uint32_t now, float deltaTime) {
    for (uint8_t slot = 0; slot < CAVE_IMP_COUNT; slot++) {
        Rat &imp = rats[CAVE_IMP_START + slot];
        const CaveImpSpawn &spawn = caveImpSpawns[slot];
        imp.walking = false;
        if (!imp.alive) {
            if (imp.respawnAt && timeReached(now, imp.respawnAt)) spawnCaveImp(slot, now);
            continue;
        }
        float heroFromDen = hypotf(px - spawn.x, py - spawn.y);
        if (heroFromDen < CAVE_IMP_ACTIVATION_RADIUS && timeReached(now, invulnerableUntil)) imp.engaged = true;
        if (heroFromDen > CAVE_IMP_LEASH_RADIUS + 24) imp.engaged = false;
        float targetX = imp.engaged ? px : spawn.x;
        float targetY = imp.engaged ? py : spawn.y;
        float toX = targetX - imp.x, toY = targetY - imp.y;
        float distance = hypotf(toX, toY);
        float stop = imp.engaged ? 15.0f : 1.5f;
        if (!imp.engaged && distance <= stop) imp.hp = ratMaxHp(imp.level);
        if (distance > stop) {
            float step = fminf(distance - stop, RAT_CHASE_SPEED * .9f * deltaTime);
            float moveX = toX / distance * step, moveY = toY / distance * step;
            float oldX = imp.x, oldY = imp.y;
            moveCavePlayer(imp.x, imp.y, moveX, moveY);
            imp.walking = hypotf(imp.x-oldX, imp.y-oldY) > .02f;
            if (imp.walking) imp.direction = facing(moveX, moveY);
        } else if (imp.engaged) imp.direction = facing(px-imp.x, py-imp.y);
    }
}

void updateCaveBear(uint32_t now, float deltaTime) {
    Rat &bear = rats[CAVE_BEAR_INDEX];
    if (!bear.alive) return;
    bear.walking = false;
    float heroFromDen = hypotf(px - CAVE_BEAR_X, py - CAVE_BEAR_Y);
    if (heroFromDen < CAVE_BEAR_ACTIVATION_RADIUS && timeReached(now, invulnerableUntil)) {
        if (!bear.engaged && !bear.warned) {
            bear.warned = true;
            tell("A dark grizzly emerges!\nThis one is far stronger.");
        }
        bear.engaged = true;
    }
    if (heroFromDen > CAVE_BEAR_LEASH_RADIUS + 32) bear.engaged = false;
    float targetX = bear.engaged ? px : CAVE_BEAR_X;
    float targetY = bear.engaged ? py : CAVE_BEAR_Y;
    float stopDistance = bear.engaged ? 22.0f : 1.5f;
    float speed = bear.engaged ? CAVE_BEAR_CHASE_SPEED : CAVE_BEAR_RETURN_SPEED;
    float toX = targetX - bear.x, toY = targetY - bear.y;
    float distance = hypotf(toX, toY);
    if (!bear.engaged && distance <= stopDistance) bear.hp = enemyMaxHp(bear);
    if (distance > stopDistance) {
        float step = fminf(distance - stopDistance, speed * deltaTime);
        float moveX = toX / distance * step, moveY = toY / distance * step;
        float oldX = bear.x, oldY = bear.y;
        moveCavePlayer(bear.x, bear.y, moveX, moveY);
        bear.walking = hypotf(bear.x - oldX, bear.y - oldY) > 0.02f;
        if (bear.walking) bear.direction = facing(moveX, moveY);
    } else if (bear.engaged) bear.direction = facing(px - bear.x, py - bear.y);
}

#include "spells_runtime.h"

void updateCombat(uint32_t now) {
    updateTorchHands();
    updateSpells(now);
    int8_t target = nearestRatInRange();
    if (target >= 0) playerAttack(now, target);
    uint8_t first = insideCave ? CAVE_IMP_START : 0;
    uint8_t last = insideCave ? ENEMY_COUNT : SURFACE_ENEMY_COUNT;
    for (uint8_t i = first; i < last; i++) {
        if (rats[i].alive && rats[i].engaged && !updateToadTongue(now,i)) ratAttack(now, i);
    }
}

void updateVitals(uint32_t now) {
    if(insideShop && atInnChunk() && mossgateInnStartedAt[runtimeHero])return;
    uint8_t maximum = maxPlayerHp();
    bool atSeat = !insideShop && !insideTownBank && !insideCave && hypotf(px - CAMP_SEAT_X, py - CAMP_SEAT_Y) < 5.0f;
    if (atSeat && !atTownLamp() && (resting || seekingCampfireFuel) && !campfireBurning(now) && progress.logs > 0) {
        progress.logs--;
        campfireBurnUntil = now + CAMPFIRE_BURN_MS;
        seekingCampfireFuel = false;
        saveDirty = true;
        saveSoon = true;
        tellf("You feed the fire.\n%u logs remain.", progress.logs);
    }
    bool atFire = usingCampfire();
    uint32_t interval = atFire ? gameRules::CAMPFIRE_HEAL_INTERVAL_MS : gameRules::PASSIVE_HEAL_INTERVAL_MS;
    if (progress.hp >= maximum) {
        progress.hp = maximum;
        lastRegenAt = now;
    } else if (now - lastRegenAt >= interval) {
        lastRegenAt = now;
        progress.hp++;
        saveDirty = true;
    }

    // Food tops up a hurt hero; the fire handles full recovery.
    bool lowHpNeedsFood = progress.hp * 100 <= maximum * REST_START_PERCENT;
    bool emergencyNeedsFood = progress.hp * 100 <= maximum * 20;
    if (!timeReached(now, nextEatAt) || !lowHpNeedsFood || atFire) return;
    uint8_t missing = maximum - progress.hp;
    if (packedEquipment[ITEM_GREATER_HEALTH_POTION] > 0 && emergencyNeedsFood && missing >= 14) {
        packedEquipment[ITEM_GREATER_HEALTH_POTION]--;
        progress.hp = (uint8_t)std::min<int>(maximum, progress.hp + itemDefinitions[ITEM_GREATER_HEALTH_POTION].heal);
        tell("You drink a greater\nhealth potion.");
    } else if (progress.healthPotions > 0 && emergencyNeedsFood && (missing >= 10 || progress.apples == 0)) {
        progress.healthPotions--;
        progress.hp = (uint8_t)std::min<int>(maximum, progress.hp + itemDefinitions[ITEM_HEALTH_POTION].heal);
        tell("You drink a\nhealth potion.");
    } else if (packedEquipment[ITEM_HEARTY_STEW] > 0 && missing >= 8) {
        packedEquipment[ITEM_HEARTY_STEW]--;
        progress.hp = (uint8_t)std::min<int>(maximum, progress.hp + itemDefinitions[ITEM_HEARTY_STEW].heal);
        tell("You eat hearty stew.");
    } else if (packedEquipment[ITEM_TRAIL_BREAD] > 0) {
        packedEquipment[ITEM_TRAIL_BREAD]--;
        progress.hp = (uint8_t)std::min<int>(maximum, progress.hp + itemDefinitions[ITEM_TRAIL_BREAD].heal);
        tell("You eat trail bread.");
    } else if (progress.apples > 0) {
        progress.apples--;
        progress.hp = (uint8_t)std::min<int>(maximum, progress.hp + itemDefinitions[ITEM_APPLE].heal);
        tell("You eat an apple.");
    } else {
        return;
    }
    nextEatAt = now + gameRules::EAT_COOLDOWN_MS;
    saveDirty = true;
}

void recenter() {
    float sumX = 0;
    float sumY = 0;
    int samples = 0;
    for (int i = 0; i < 30; i++) {
        M5.update();
        if (M5.Imu.update()) {
            auto data = M5.Imu.getImuData();
            sumX += data.accel.x;
            sumY += data.accel.y;
            samples++;
        }
        delay(10);
    }
    if (samples > 0) {
        zeroX = sumX / samples;
        zeroY = sumY / samples;
    }
    filteredX = 0;
    filteredY = 0;
}

void showStats() {
    tellf("Atk %u Str %u Def %u\nWood %u Forage %u\nLogs %u Mush %u Herb %u Flint %u\nGold %lu Axe %u\n%s",
          skillLevel(SKILL_ATTACK), skillLevel(SKILL_STRENGTH), skillLevel(SKILL_DEFENCE),
          woodcutLevel(), foragingLevel(), progress.logs, progress.mushrooms, progress.herbs, progress.flint,
          (unsigned long)progress.gold, progress.axeTier,
          hasForemanAxe() ? "Foreman's Axe: bound" : progress.axeTier ? "Wood axe" : "No axe yet");
}

#include "settlement_npcs.h"

void inspect() {
    if(inMossgateSanctuary(px,py) && hypotf(px-mossgate.monumentX,py-mossgate.monumentY)<40) {
        tell("WAYFARER'S REST\nFor those who kept walking.\nMossgate welcomes you.");return;
    }
    if(!insideShop && !insideTownBank && !insideCave && progress.chunkY==-3 && !atTownBankChunk()) {
        for(int i=0;i<WORLD_PROP_COUNT;i++) {
            const auto &p=worldProps[i];
            if((p.asset==ASSET_FRONTIER_MILESTONE || p.asset==ASSET_FRONTIER_TRAIL_MARKER)
                && hypotf(px-p.x,py-p.y)<26) {
                tell("The north road reaches\nMossgate. Follow it east.\nInn, bank and lamplight.");return;
            }
        }
    }
    if(inMossgateSanctuary(px,py) && hypotf(px-318,py-220)<24) {
        tell("MOSSGATE\nInn: supper and rest.\nBank: southwest square.");return;
    }
    if(insideTownBank) {
#ifdef CARDPUTER_HOLLOWROAD
        if(hypotf(px-64,py-88)<18)openBank(0,false);
        else if(hypotf(px-64,py-148)<18)leaveTownBank(gameMillis());
#else
        if(py<100)openBank(0,false);
        else if(py>114)leaveTownBank(gameMillis());
#endif
        else if(!talkToSettlementNpc())tell("Counter to the north.\nDoor to the south.");
        return;
    }
    if (insideShop) {
#ifdef CARDPUTER_HOLLOWROAD
        if (!atTownBankChunk() && progress.ladderDiscovered
            && hypotf(px-CABIN_LADDER_X,py-CABIN_LADDER_Y)<18)descendCabinLadder(gameMillis());
        else if(hypotf(px-64,py-88)<18)openInteractionMenu(InteractionPanel::SHOP);
        else if(hypotf(px-64,py-114)<12)leaveShop(gameMillis());
        else if(!talkToSettlementNpc())tell("Counter: trade or rest.\nDoorway: leave.");
#else
        if (progress.ladderDiscovered && hypotf(px-CABIN_LADDER_X,py-CABIN_LADDER_Y)<26) descendCabinLadder(gameMillis());
        else leaveShop(gameMillis());
#endif
        return;
    }
    if (insideCave) {
        if (hypotf(px-CAVE_LADDER_X,py-CAVE_LADDER_Y)<22) climbCaveLadder(gameMillis());
        else if (hypotf(px-CAVE_ENTRY_X,py-CAVE_ENTRY_Y)<22) leaveCave(gameMillis());
        else tell(progress.ladderDiscovered ? "The cellar ladder is marked.\nMushrooms return in time." : "The tunnels wind onward.\nThere may be another way out.");
        return;
    }
    if (atLoggingCampChunk()
        && hypotf(px-loggingCamp.cacheX,py-loggingCamp.cacheY) < 36) {
        if (claimLoggingCamp(gameMillis())) return;
        if (progress.discoveryFlags & DEADFALL_CLAIMED)
            tell("An empty paybox.\nDeadfall Yard is quiet.");
        else if (progress.discoveryFlags & DEADFALL_CLEARED)
            tell("The lock is open.\nStep below the paybox.");
        else tell("A sealed paybox.\nBriar Jack has the key.");
        return;
    }
    if (atLoggingCampChunk() && hypotf(px-loggingCamp.signX,py-loggingCamp.signY) < 32) {
        updateLoggingCamp(gameMillis());
        tell("DEADFALL YARD\nLast shift: no return.\nThe paybox went unpaid.");
        return;
    }
    if (atOldQuarryChunk() && hypotf(px-QUARRY_MINE_APPROACH_X,py-QUARRY_MINE_APPROACH_Y)<30) {
        enterCave(gameMillis(), true);
        return;
    }
    if (hypotf(px-CAVE_APPROACH_X,py-CAVE_APPROACH_Y)<26) { enterCave(gameMillis()); return; }
    if (hypotf(px-SHOP_DOOR_X, py-SHOP_DOOR_Y) < 22) { enterShop(gameMillis()); return; }
    for (uint8_t i = 0; i < bankChests.count; i++) {
        if (hypotf(px-bankChests[i].x, py-bankChests[i].y) < 30) {
            openBank(i, false);
            return;
        }
    }
    if (hypotf(px-craftingStation.approachX, py-craftingStation.approachY) < 24) {
        if (needsCrafting()) useCraftingStation(gameMillis());
        else {
            const WoodRecipe *wanted=nullptr;
            for(const auto &recipe:woodRecipes)if(woodRecipeWanted(recipe)){wanted=&recipe;break;}
            if(wanted)tellf("Need %u %s\nand %u %s.",wanted->logs,itemNames[wanted->timber],wanted->amount,itemNames[wanted->material]);
            else tell("Crafting station ready.\nNo recipe is needed.");
        }
        return;
    }
#ifdef CARDPUTER_HOLLOWROAD
    if(progress.chunkX==0 && progress.chunkY==0 && hypotf(px-CAMP_SEAT_X,py-CAMP_SEAT_Y)<24) {
        if(progress.logs || campfireBurning(gameMillis())) {
            resting=true;updateVitals(gameMillis());
            tell("Resting beside the fire.\nMove to stand up.");
        } else tell("Need a normal log\nfor the campfire.");
        return;
    }
    if (interactWithGraveyardStory()) return;
    if(talkToSettlementNpc())return;
    if(heroManual()) {
        for(int i=0;i<WORLD_PROP_COUNT;i++)if(isChoppableTree(worldProps[i].asset)
            && !treeStates[i].chopped && hypotf(px-worldProps[i].x,py-worldProps[i].y)<30) {
            gatherNearby();return;
        }
    }
#endif
    for (uint8_t i = 0; i < LANDMARK_COUNT; i++) {
        if (hypotf(px - landmarks[i].x, py - landmarks[i].y) > 40) continue;
        const char *name = landmarks[i].name;
        if (strcmp(name, "old_shelter") == 0) {
#ifdef CARDPUTER_HOLLOWROAD
            tell("Imp merchant cabin.\nDoor: Enter or E.");
#else
            tell("Imp merchant cabin.\nApproach door; tap A.");
#endif
        }
        else if (strcmp(name, "cold_camp") == 0) tell(usingCampfire() ? "The fire is warm.\nYou rest beside it." : "A cold fire ring.\nOne log burns for a minute.");
        else if (strcmp(name, "keepers_shack") == 0) tell("The groundskeeper's home.\nPrivate. Always locked.");
        else if (strcmp(name, "hollowrest_gate") == 0) tell("THE DEAD RISE AFTER DARK\nLeave before the gates close.\nThe keeper offers no shelter.");
        else if (strcmp(name, "fork_sign") == 0) tell("The writing is gone.\nOnly road remains.");
        else if (strcmp(name, "mosswatch_hollow") == 0) tell("Mosswatch Hollow.\nOld stones watch the road.");
        else if (strcmp(name, "oldwood_approach") == 0) tell("Oldwood Approach.\nRoots gather by the old road.");
        else if (strcmp(name, "waystone_grove") == 0) tell("Waystone Grove.\nClaw marks score the stone.");
        else if (strcmp(name, "rootbound_trail") == 0) tell("Rootbound Trail.\nThe road buckles under old roots.");
        else if (strcmp(name, "fernwater_crossing") == 0) tell("Fernwater Crossing.\nWet fronds crowd the stones.");
        else if (strcmp(name, "bramble_den") == 0) tell("Bramble Den.\nSomething large nests beyond.");
        else if (strcmp(name, "sunward_path") == 0) tell("Sunward Path.\nThe canopy thins toward home.");
        else if (strcmp(name, "stonebloom_clearing") == 0) tell("Stonebloom Clearing.\nRunes flower across the rock.");
        else if (strcmp(name, "foreman_mara") == 0) tell("Foreman Mara:\nSlatehook seized the mine.\nBring back his iron shield.");
        else if (strcmp(name, "slatehook_mine") == 0) tell("Slatehook Mine.\nThe lower tunnels remain open.");
        else if (strcmp(name, "slateback_reach") == 0) tell("Slateback Reach.\nUpland trails climb north.");
        else if (worldTileAssetIds == tier2TileAssetIds && strcmp(name, worldZoneId) == 0)
            tellf("%s.\nWind and slate mark the trails.", worldZoneName);
        else if (strcmp(name, "gloamwood") == 0) tell("The Gloamwood.\nThe old road grows dark.");
        else tell("Someone camped here.\nNot long ago.");
        return;
    }
    showStats();
}

void suggestSkill(PreferredSkill skill);

void cycleStyle() {
    suggestSkill(nextPreferredSkill(preferredSkill));
}

uint32_t skillSuggestionRemainingMs() {
    if (!skillSuggestionActive[runtimeHero]) return 0;
    uint32_t wallNow = millis();
    if (timeReached(wallNow, suggestionUntil)) {
        skillSuggestionActive[runtimeHero] = false;
        return 0;
    }
    return suggestionUntil - wallNow;
}

void beginSkillSuggestion() {
    suggestionUntil = millis() + SUGGESTION_DURATION_MS;
    skillSuggestionActive[runtimeHero] = true;
    nextActivityReviewAt = gameMillis();
}

void suggestSkill(PreferredSkill skill) {
    preferredSkill = skill;
    selectCarriedGear();
    progress.style = preferredCombatStyle(preferredSkill);
    selectCarriedGear();
    updateTorchHands();
    chopTarget = -1;
    seekingShop = false;
    seekingBank = false;
    beginSkillSuggestion();
    if (telemetryEnabled) telemetryRecord("skill_change", "\"source\":\"player_suggestion\",\"skill\":\"%s\","
        "\"suggestion_ms\":%lu", preferredSkillNames[preferredSkill], (unsigned long)SUGGESTION_DURATION_MS);
    playerAttackAt = 0;
    saveDirty = true;
    saveSoon = true;
    if (preferredSkill == PREFER_WOODCUTTING && progress.axeTier == 0) {
        tellf("Woodcutting selected.\nEarn %uG for an axe.", AXE_PRICE);
    } else {
        tellf("%s selected.\nFor 30 real minutes.", preferredSkillNames[preferredSkill]);
    }
}

void updateActivityPreference(uint32_t now) {
    if (insideShop || bankOpen || inventoryOpen || menu || heroManual()) return;
    if (skillSuggestionRemainingMs()) return;
    bool woodAvailable = woodcuttingUseful(bankedWoodCount());
    bool bankFullOfLogs = preferredSkill == PREFER_WOODCUTTING && !woodAvailable;
    if (!bankFullOfLogs && !activityReviewDue(now, nextActivityReviewAt)) return;
    if (!bankFullOfLogs) {
        const char *deferred = chopTarget >= 0 ? "finish_current_tree" : nullptr;
        if (!deferred) {
            for (const auto &rat : rats) if (rat.alive && rat.engaged) { deferred = "finish_current_fight"; break; }
        }
        if (deferred) {
            if (telemetryEnabled && timeReached(now, telemetryReviewWarningAt)) {
                telemetryRecord("review_deferred", "\"reason\":\"%s\"", deferred);
                telemetryReviewWarningAt = now + 10000;
            }
            return;
        }
    }

    uint8_t levels[PREFERRED_SKILL_COUNT] = {
        skillLevel(SKILL_ATTACK), skillLevel(SKILL_STRENGTH), skillLevel(SKILL_DEFENCE),
        skillLevel(SKILL_RANGED), skillLevel(SKILL_MAGIC), woodcutLevel(), foragingLevel()
    };
    preferredSkill = chooseAutonomousSkill(levels, preferredSkill,
                                          woodAvailable && progress.axeTier > 0);
    progress.style = preferredCombatStyle(preferredSkill);
    selectCarriedGear();
    updateTorchHands();
    chopTarget = -1;
    seekingShop = seekingBank = false;
    playerAttackAt = 0;
    suggestionUntil = now;
    nextActivityReviewAt = now + ACTIVITY_REVIEW_MS + (uint32_t)random(60000);
    saveDirty = saveSoon = true;
    if (telemetryEnabled) telemetryRecord("skill_change", "\"source\":\"autonomous\",\"reason\":\"%s\","
        "\"skill\":\"%s\",\"next_review_ms\":%lu", bankFullOfLogs ? "enough_banked_logs" : "lower_level_training",
        preferredSkillNames[preferredSkill], (unsigned long)(nextActivityReviewAt - now));
    if (bankFullOfLogs) tell("Enough logs banked.\nTime for combat.");
    else tellf("I will train %s\nfor a while.", preferredSkillNames[preferredSkill]);
}

void activateMenuItem() {
    const bool keepOpen = menu && (selection == 1 || selection == 3 || selection == 4
                                  || selection == 5 || selection == 6);
    switch (selection) {
        case 1: cycleStyle(); break;
        case 2:
            inventoryOpen = true;
            inventorySelection = 0;
            break;
        case 3:
#ifdef CARDPUTER_HOLLOWROAD
            toggleManualControl();
#else
            tiltEnabled = !tiltEnabled;
            if (tiltEnabled) {
                recenter();
                tell("Tilt on. Centered.");
            } else {
                tell("Tilt off.");
            }
#endif
            break;
        case 4:
            switchControlledHero(gameMillis());
            break;
        case 5:
            testSpeed = testSpeed == 1 ? 10 : testSpeed == 10 ? 20 : 1;
            tellf("Test speed %ux.\nResets on restart.", testSpeed);
            break;
        case 6:
            brightness = brightness == 140 ? 70 : brightness == 70 ? 220 : 140;
            M5.Display.setBrightness(brightness);
            break;
        case 7:
#ifdef CARDPUTER_HOLLOWROAD
            skillsOpen = true;
#else
            inspect();
#endif
            break;
        case 8: {
            uint32_t now = gameMillis();
            if (progress.chunkX != 0 || progress.chunkY != 0) {
                if (!cacheCurrentChunkRuntime()) break;
                const WorldChunkCoord previousChunk{progress.chunkX, progress.chunkY};
                progress.chunkX = progress.chunkY = 0;
                selectSurfaceWorldMap(0, 0);
                navInit(nav);
                if (!loadChunkRuntime(now)) {
                    progress.chunkX = previousChunk.x;
                    progress.chunkY = previousChunk.y;
                    selectSurfaceWorldMap(previousChunk.x, previousChunk.y);
                    navInit(nav);
                    break;
                }
            }
            insideTownBank=false; insideShop = insideCave = false;
#ifdef CARDPUTER_HOLLOWROAD
            interactionPanel=InteractionPanel::NONE;manualInnRest=false;
#endif
            seekingShop = seekingBank = seekingCave = seekingCraft = false;
            for (auto &rat : rats) rat.engaged = false;
            challengeDrive.journey = CHALLENGE_IDLE;
            chopTarget = forageTarget = rejectedForageTarget = runestoneTarget = -1;
            lastAutoGoalX = lastAutoGoalY = -1;
            px = WORLD_SPAWN_X;
            py = WORLD_SPAWN_Y;
            invulnerableUntil = now + 1500;
            saveSoon = true;
            tell("Back at camp.");
            break;
        }
        case 9:
            confirmRetire = true;
#ifdef CARDPUTER_HOLLOWROAD
            retireConfirmSelected=false;
#endif
            break;
    }
    menu = keepOpen;
    hasRendered = false;
}

void buildInventorySlots(uint8_t slots[INVENTORY_SLOT_COUNT]);

// Compatibility lookup for old tooling: selector values identify an item, not its strength.
uint8_t armorItemForTier(const uint32_t &field, uint32_t tier) {
    Progress copy=progress;
    uint8_t slot=&field==&progress.clothChestTier?GEAR_CHEST:(&field==&progress.chickenHat?GEAR_HEAD:GEAR_LEGS);
    if(slot==GEAR_HEAD)copy.chickenHat=tier;
    else if(slot==GEAR_CHEST)copy.clothChestTier=tier;
    else if(&field==&progress.clothPantsTier){copy.clothPantsTier=tier;copy.chickenPants=0;}
    else {copy.chickenPants=tier;copy.clothPantsTier=0;}
    return equippedItem(copy,slot);
}

bool equipInventoryItem(uint8_t item) {
    const auto *g=gearDefinition(item);
    if(!g || !packedEquipment[item] || equippedItem(progress,g->slot)==item) {
        tell("Already worn or unavailable.");return false;
    }
    if(!equipCarriedGear(item,"manual_inventory")) {
        tell("Needs both hands\nand room to stow gear.");return false;
    }
    if(g->slot<=GEAR_STAFF) {
        preferredSkill=g->slot==GEAR_SWORD?PREFER_ATTACK:g->slot==GEAR_BOW?PREFER_RANGED:PREFER_MAGIC;
        progress.style=preferredCombatStyle(preferredSkill);
        beginSkillSuggestion();
    }
    saveBank();
    tellf("Equipped %s.",itemNames[item]);
    return true;
}

void advanceInventorySelection() {
    uint8_t itemCount = inventorySlotsUsed();
    inventorySelection = inventorySelection >= itemCount ? 0 : inventorySelection + 1;
}

void useSelectedInventoryItem(uint32_t now) {
    uint8_t itemCount = inventorySlotsUsed();
    if (inventorySelection >= itemCount) {
        inventoryOpen = false;
        return;
    }
    uint8_t slots[INVENTORY_SLOT_COUNT];
    buildInventorySlots(slots);
    uint8_t item = slots[inventorySelection];
    uint8_t maximum = maxPlayerHp();
    uint8_t previousHp = progress.hp;
    switch (item) {
        case ITEM_APPLE:
            if (progress.hp >= maximum) { tell("HP is already full."); return; }
            progress.apples--;
            progress.hp = (uint8_t)std::min<int>(maximum, progress.hp + itemDefinitions[item].heal);
            tell("You eat an apple.");
            break;
        case ITEM_HEALTH_POTION:
            if (progress.hp >= maximum) { tell("HP is already full."); return; }
            progress.healthPotions--;
            progress.hp = (uint8_t)std::min<int>(maximum, progress.hp + itemDefinitions[item].heal);
            tell("You drink a health potion.");
            break;
        case ITEM_STRENGTH_POTION:
            if (strengthActive(now)) { tell("Strength potion is still active."); return; }
            progress.strengthPotions--;
            strengthUntil = now + gameRules::POTION_DURATION_MS;
            tell("You drink a strength potion.");
            break;
        case ITEM_TRAIL_BREAD:
            if (progress.hp >= maximum) { tell("HP is already full."); return; }
            packedEquipment[item]--;
            progress.hp = (uint8_t)std::min<int>(maximum, progress.hp + itemDefinitions[item].heal);
            tell("You eat trail bread.");
            break;
        case ITEM_HEARTY_STEW:
            if (progress.hp >= maximum) { tell("HP is already full."); return; }
            packedEquipment[item]--;
            progress.hp = (uint8_t)std::min<int>(maximum, progress.hp + itemDefinitions[item].heal);
            tell("You eat hearty stew.");
            break;
        case ITEM_GREATER_HEALTH_POTION:
            if (progress.hp >= maximum) { tell("HP is already full."); return; }
            packedEquipment[item]--;
            progress.hp = (uint8_t)std::min<int>(maximum, progress.hp + itemDefinitions[item].heal);
            tell("You drink a greater health potion.");
            break;
        case ITEM_FOCUS_TONIC:
            if (focusActive(now)) { tell("Focus tonic is still active."); return; }
            packedEquipment[item]--;
            focusUntil = now + gameRules::POTION_DURATION_MS;
            tell("You drink a focus tonic.");
            break;
        default:
            if(!gearDefinition(item)) {tell("Crafting or trade material.");return;}
            if (!equipInventoryItem(item)) return;
            break;
    }
    saveDirty = saveSoon = true;
    if (telemetryEnabled) telemetryRecord("inventory_use", "\"item\":%u,\"count\":%u,\"hp_before\":%u,\"hp_after\":%u",
        item, inventoryCount(item), previousHp, progress.hp);
#ifdef CARDPUTER_HOLLOWROAD
    inventorySelection=std::min<int>(inventorySelection,std::max<int>(1,inventorySlotsUsed())-1);
#else
    inventorySelection = std::min<uint8_t>(inventorySelection, inventorySlotsUsed());
#endif
}

void transferSelectedBankItem(bool deposit) {
    uint8_t type = bankItemTypes[bankSelection];
    uint16_t moved = deposit ? depositToBank(type) : withdrawFromBank(type);
    if (!moved) {
        tell(deposit ? (inventoryCount(type) ? "The bank is full." : "None carried.")
            : (bankStore.counts[type] ? "No inventory space." : "None banked."));
        return;
    }
    saveBank();
    saveDirty = true;
    saveSoon = true;
    tellf("Moved %u %s.\nBag %u/%u", moved, itemNames[type], inventorySlotsUsed(), INVENTORY_SLOT_COUNT);
}

void transferSelectedBankItem() {
    transferSelectedBankItem(inventoryCount(bankItemTypes[bankSelection])>0);
}

#ifdef CARDPUTER_HOLLOWROAD
#include "manual_interaction_runtime.h"
#endif

void handleButtons(uint32_t now) {
    if (M5.BtnA.wasReleased()) {
        if (confirmRetire) {
            confirmRetire = false;
            menu = true;
            selection = menuItemCount - 1;
        } else if (bankOpen) bankSelection = (bankSelection + 1) % BANK_ITEM_TYPE_COUNT;
        else if (inventoryOpen) advanceInventorySelection();
        else if (menu) selection = (selection + 1) % menuItemCount;
        else { menu = true; selection = 0; }
    }
    if (M5.BtnB.wasPressed()) {
        if (confirmRetire) {
            confirmRetire = false;
            handlePlayerDeath(now);
        } else if (bankOpen) transferSelectedBankItem();
        else if (inventoryOpen) useSelectedInventoryItem(now);
        else if (menu) activateMenuItem();
        else cycleStyle();
    }
}

#ifdef CARDPUTER_HOLLOWROAD
bool cardputerServiceStop = false;

bool hollowRoadServiceFlushRequested() {
    bool active = insideShop || insideTownBank || bankOpen;
    bool requested = active && !cardputerServiceStop;
    cardputerServiceStop = active;
    return requested;
}

void hollowRoadSetActive(bool active) {
    cardputerGameVisible = active;
    cardputerGameKeys = {};
    hasRendered = false;
    if (!active) {
        interactionPanel=InteractionPanel::NONE;
        manualInnRest=false;
        if (bankOpen && !automaticBanking) closeBank();
        inventoryOpen = false;
        menu = false;
        confirmRetire = false;
    }
}

bool eatBestFood(uint32_t now) {
    if (progress.hp >= maxPlayerHp()) { tell("HP is already full."); return false; }
    uint8_t slots[INVENTORY_SLOT_COUNT];
    buildInventorySlots(slots);
    static const uint8_t foods[] = {ITEM_APPLE, ITEM_TRAIL_BREAD, ITEM_HEARTY_STEW,
                                    ITEM_HEALTH_POTION, ITEM_GREATER_HEALTH_POTION};
    for (uint8_t food : foods) {
        for (uint8_t slot = 0; slot < INVENTORY_SLOT_COUNT; slot++) {
            if (slots[slot] != food) continue;
            inventorySelection = slot;
            useSelectedInventoryItem(now);
            return true;
        }
    }
    tell("No food carried.");
    return false;
}

void gatherNearby() {
    if(insideShop || insideTownBank || insideCave){tell("Gather outside near a tree.");return;}
    if (progress.axeTier == 0) { tell("No axe yet."); return; }
    int16_t best = -1;
    float bestDistance = 30.0f;
    for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) {
        if (!isChoppableTree(worldProps[i].asset) || treeStates[i].chopped || i == wizardTreeIndex()) continue;
        float distance = hypotf(worldProps[i].x - px, worldProps[i].y - py);
        if (distance < bestDistance) { bestDistance = distance; best = i; }
    }
    if (best < 0) { tell("No tree within reach.\nForage by walking over plants."); return; }
    uint8_t required = treeTierInfo[treeTier(worldProps[best].asset)].requiredLevel;
    if (woodcutLevel() < required) { tellf("Need Woodcutting %u.", required); return; }
    chopTarget = best;
    tell("You start chopping.");
}

void trainSkillRow(uint8_t row) {
    if (row == SKILL_HITPOINTS) { tell("Hitpoints rise\nthrough combat."); return; }
    suggestSkill(row < SKILL_HITPOINTS ? (PreferredSkill)row
                 : row == 6 ? PREFER_WOODCUTTING : PREFER_FORAGING);
}

void hollowRoadKey(char key) {
    if (!cardputerGameVisible) return;
    if (key == 'l' || key == '`') {
        if(logViewOpen || (!menu && !inventoryOpen && !skillsOpen && !bankOpen
            && !confirmRetire && interactionPanel==InteractionPanel::NONE))hollowRoadToggleLog();
        return;
    }
    if (logViewOpen || confirmRetire) return;
    if (key == 'v') {
        textOnlyMode = !textOnlyMode;
        hasRendered = false;
        tell(textOnlyMode ? "Text dashboard.\nV returns to graphics." : "Graphics view.\nV opens text dashboard.");
        return;
    }
    if(key=='e'){activateCardputerSelection();return;}
    if(interactionPanel!=InteractionPanel::NONE)return;
    if((menu || inventoryOpen || skillsOpen || bankOpen) && key!='i' && key!='k')return;
    uint32_t now = gameMillis();
    switch (key) {
        case 'i':
            if (bankOpen || menu) return;
            skillsOpen = menu = false;
            inventoryOpen = !inventoryOpen;
            inventorySelection = 0;
            break;
        case 'k':
            if (bankOpen || menu) return;
            inventoryOpen = menu = false;
            skillsOpen = !skillsOpen;
            break;
        case 'm':
            toggleManualControl();
            break;
        case 't': cycleStyle(); break;
        case 'f': eatBestFood(now); break;
        case 'g': gatherNearby(); break;
        case 'h': selection = 8; activateMenuItem(); break;
        case '1': case '2': case '3': case '4':
            switchControlledHeroTo(key - '1', now);
            break;
        default: return;
    }
    hasRendered = false;
}

void hollowRoadSetKeys(bool up, bool down, bool left, bool right,
                       bool enter, bool back, bool space) {
    const CardputerGameKeys previous = cardputerGameKeys;
    cardputerGameKeys = {up, down, left, right, enter, back, space};
    if (!cardputerGameVisible) return;
    if(up!=previous.up || down!=previous.down || left!=previous.left || right!=previous.right
        || enter!=previous.enter || back!=previous.back || space!=previous.space)hasRendered=false;
    if (logViewOpen) {
        if ((back && !previous.back) || (space && !previous.space)) hollowRoadToggleLog();
        else if (up && !previous.up) logViewScroll++;
        else if (down && !previous.down && logViewScroll) logViewScroll--;
        return;
    }
    if(confirmRetire) {
        if((back && !previous.back) || (space && !previous.space)
            || (enter && !previous.enter && !retireConfirmSelected)) {
            confirmRetire=false;menu=true;
        } else if((left && !previous.left) || (right && !previous.right)
            || (up && !previous.up) || (down && !previous.down))retireConfirmSelected=!retireConfirmSelected;
        else if(enter && !previous.enter) {confirmRetire=false;handlePlayerDeath(gameMillis());}
        return;
    }
    if(interactionPanel!=InteractionPanel::NONE) {
        if((back && !previous.back) || (space && !previous.space))backFromInteraction();
        else if(interactionPanel==InteractionPanel::BUY && right && !previous.right)
            interactionSelection=std::min<int>(interactionRowCount()-1,interactionSelection+5);
        else if(interactionPanel==InteractionPanel::BUY && left && !previous.left)
            interactionSelection=std::max<int>(0,interactionSelection-5);
        else if(up && !previous.up)
            interactionSelection=(interactionSelection+interactionRowCount()-1)%interactionRowCount();
        else if(down && !previous.down)
            interactionSelection=(interactionSelection+1)%interactionRowCount();
        else if(enter && !previous.enter)activateCardputerSelection();
        return;
    }
    if (skillsOpen) {
        if ((back && !previous.back) || (space && !previous.space)) skillsOpen = false;
        else if (up && !previous.up) skillsSelection = (skillsSelection + 7) % 8;
        else if (down && !previous.down) skillsSelection = (skillsSelection + 1) % 8;
        else if (enter && !previous.enter) trainSkillRow(skillsSelection);
        return;
    }
    if (back && !previous.back) {
        if (bankOpen) closeBank();
        else if (inventoryOpen) inventoryOpen = false;
        else if(manualInnRest) {
            manualInnRest=false;mossgateInnStartedAt[runtimeHero]=0;
            mossgateInnSleeping[runtimeHero]=false;resting=false;tell("Rest cancelled.");
        }
        else menu = false;
        return;
    }
    if (space && !previous.space) {
        if (bankOpen) closeBank();
        else if (inventoryOpen) inventoryOpen = false;
        else { menu = !menu; if (menu) selection = 0; }
        return;
    }
    int vertical = (down && !previous.down ? 1 : 0) - (up && !previous.up ? 1 : 0);
    int horizontal = (right && !previous.right ? 1 : 0) - (left && !previous.left ? 1 : 0);
    if (vertical || horizontal) {
        if (bankOpen) {
            int step = vertical * 6 + horizontal;
            bankSelection = (bankSelection + step + BANK_ITEM_TYPE_COUNT) % BANK_ITEM_TYPE_COUNT;
        }
        else if (inventoryOpen) {
            int count = std::max<int>(1,inventorySlotsUsed());
            int step = vertical * 7 + horizontal;
            inventorySelection = ((inventorySelection + step) % count + count) % count;
        } else if (menu) {
            if (horizontal > 0 && selection < 5) selection = std::min<int>(selection + 5, menuItemCount - 1);
            else if (horizontal < 0 && selection >= 5) selection -= 5;
            if (vertical) selection = (selection/5)*5+(selection%5+vertical+5)%5;
        }
    }
    if (enter && !previous.enter) {
        activateCardputerSelection();
    }
}
#endif

void telemetrySnapshot(uint32_t now) {
    if (telemetryEnabled) telemetryRecord("spell_state", "\"learned\":%lu,\"balm\":%u,\"ember_dust\":%u",
        (unsigned long)progress.learnedSpells, progress.woodlandBalm, progress.emberDust);
    DayNightState sky = dayNightState(progress.worldTimeMs);
    if (telemetryEnabled) telemetryRecord("environment", "\"phase\":\"%s\",\"light\":%u,"
        "\"clock_ms\":%lu,\"torch\":%u,\"night_shelter\":%u,\"torch_in_hand\":%u,\"active_shield\":%u",
        dayPhaseName(sky.phase), sky.illumination,
        (unsigned long)(progress.worldTimeMs % DAY_CYCLE_MS), torchOwned(), nightShelterRequired(),torchInHand(),combatShieldTier());
    const char *mode = menu ? "menu" : inventoryOpen ? "inventory" : bankOpen ? "bank"
        : insideShop ? "shop" : insideCave ? "cave" : walking ? "walking" : "stationary";
    uint32_t suggestionRemaining = skillSuggestionRemainingMs();
    uint32_t reviewRemaining = timeReached(now, nextActivityReviewAt) ? 0 : nextActivityReviewAt - now;
    telemetryRecord("state", "\"mode\":\"%s\",\"goal\":\"%s\",\"reason\":\"%s\",\"target\":%d,"
        "\"x\":%.1f,\"y\":%.1f,\"goal_x\":%.1f,\"goal_y\":%.1f,\"distance\":%.1f,"
        "\"hp\":%u,\"max_hp\":%u,\"resting\":%u,\"walking\":%u,\"skill\":\"%s\",\"style\":%u,"
        "\"suggestion_remaining_ms\":%lu,\"review_remaining_ms\":%lu,\"inventory_slots\":%u,"
        "\"inventory_capacity\":%u,\"gold\":%lu,\"purchase_price\":%lu,\"carried_trade_value\":%lu,"
        "\"bank_trade_value\":%lu,\"bank_supply_needed\":%u,\"shop_visit_wanted\":%u,"
        "\"bank_visit_wanted\":%u,\"seeking_shop\":%u,\"seeking_bank\":%u,\"inside_cave\":%u,\"seeking_cave\":%u,\"mushrooms\":%u,"
        "\"chunk_x\":%d,\"chunk_y\":%d,\"biome_tier\":%u,\"boss_rare_site\":%u,\"chest\":%u,"
        "\"chop_target\":%d,\"campfire_burning\":%u,\"tilt\":%u,\"test_speed\":%u,"
        "\"save_dirty\":%u,\"queue_bytes\":%u",
        mode, telemetryGoal, telemetryReason, telemetryTarget, px, py, telemetryGoalX, telemetryGoalY,
        hypotf(telemetryGoalX-px, telemetryGoalY-py), progress.hp, maxPlayerHp(), resting, walking,
        preferredSkillNames[preferredSkill], progress.style, (unsigned long)suggestionRemaining,
        (unsigned long)reviewRemaining, inventorySlotsUsed(), INVENTORY_SLOT_COUNT,
        (unsigned long)progress.gold, (unsigned long)desiredPurchasePrice(),
        (unsigned long)carriedTradeValue(), (unsigned long)bankTradeValue(), needsBankSupplies(),
        wantsShopVisit(now), wantsBankVisit(now), seekingShop, seekingBank, insideCave, seekingCave,
        progress.mushrooms, progress.chunkX, progress.chunkY,
        chunkBiomeTier({progress.chunkX, progress.chunkY}),
        chunkHasBossRareSite({progress.chunkX, progress.chunkY}), activeBankChest, chopTarget,
        campfireBurning(now), tiltEnabled, testSpeed, saveDirty, (unsigned)telemetryQueue.size);
    telemetryRecord("inventory_policy", "\"bank_stacks\":%u,\"stack_limit\":%lu,\"clearing_junk\":%u,\"bank_could_not_unload\":%u",
        bankStackCount(bankStore.counts, ITEM_TYPE_COUNT), (unsigned long)BANK_STACK_LIMIT, clearingJunk, bankCouldNotUnload);
    telemetryRecord("equipment", "\"sword\":%u,\"shield\":%u,\"bow\":%u,\"staff\":%u,\"axe\":%u,"
        "\"cloth_chest\":%lu,\"cloth_pants\":%lu,\"chicken_hat\":%u,\"chicken_pants\":%u,"
        "\"armor_rating\":%u,\"soulbound_axe\":%u,"
        "\"sale_credit\":%u,\"bank_sale_credit\":%u", progress.swordTier, progress.shieldTier,
        progress.bowTier, progress.staffTier, progress.axeTier,
        (unsigned long)progress.clothChestTier, (unsigned long)progress.clothPantsTier,
        progress.chickenHat, progress.chickenPants, clothArmorRating(), hasForemanAxe(), progress.saleCredit, bankSaleCredit);
    telemetryRecord("resources", "\"apples\":%u,\"health_potions\":%u,\"strength_potions\":%u,"
        "\"logs\":%u,\"arrows\":%u,\"runes\":%u,\"runestones\":%u,\"mushrooms\":%u,"
        "\"herbs\":%u,\"flint\":%u,\"chicken_feathers\":%u",
        progress.apples, progress.healthPotions, progress.strengthPotions, progress.logs,
        progress.arrows, progress.runes, progress.runestones, progress.mushrooms,
        progress.herbs, progress.flint, progress.chickenFeathers);
    telemetryRecord("transport", "\"tx_room\":%d,\"queue_bytes\":%u,\"recovery_kicks\":%lu,\"cdc_connected\":%u",
        Serial.availableForWrite(), (unsigned)telemetryQueue.size, (unsigned long)telemetryTxWakes, telemetryConnected);
    auto remaining = [&](uint32_t deadline) -> unsigned long {
        return timeReached(now, deadline) ? 0 : deadline - now;
    };
    telemetryRecord("timers", "\"shop_wait_ms\":%lu,\"bank_wait_ms\":%lu,\"attack_wait_ms\":%lu,"
        "\"eat_wait_ms\":%lu,\"chop_wait_ms\":%lu,\"invulnerable_ms\":%lu,\"campfire_ms\":%lu,"
        "\"since_regen_ms\":%lu,\"since_save_ms\":%lu,\"woodcutting_useful\":%u,\"log_target\":%u",
        remaining(nextShopVisitAt), remaining(nextBankVisitAt), remaining(playerAttackAt),
        remaining(nextEatAt), remaining(nextChopAt), remaining(invulnerableUntil), remaining(campfireBurnUntil),
        (unsigned long)(now-lastRegenAt), (unsigned long)(now-lastSaveAt),
        woodcuttingUseful(bankedWoodCount()), BANK_LOG_TARGET);
    for (uint8_t skill = 0; skill < SKILL_COUNT; skill++) {
        telemetryRecord("skill", "\"name\":\"%s\",\"level\":%u,\"xp\":%lu",
                        skillNames[skill], skillLevel((Skill)skill), (unsigned long)progress.skillXp[skill]);
    }
    telemetryRecord("skill", "\"name\":\"Woodcutting\",\"level\":%u,\"xp\":%lu",
                    woodcutLevel(), (unsigned long)progress.woodcutXp);
    telemetryRecord("skill", "\"name\":\"Foraging\",\"level\":%u,\"xp\":%lu",
                    foragingLevel(), (unsigned long)progress.foragingXp);
    for (uint8_t type : bankItemTypes) {
        telemetryRecord("item", "\"item\":%u,\"name\":\"%s\",\"carried\":%u,\"banked\":%u",
                        type, itemNames[type], inventoryCount(type), bankStore.counts[type]);
    }
    for (uint8_t index = 0; index < SURFACE_ENEMY_COUNT; index++) {
        const Rat &rat = rats[index];
        telemetryRecord("enemy", "\"id\":%u,\"kind\":\"%s\",\"alive\":%u,\"engaged\":%u,"
            "\"x\":%.1f,\"y\":%.1f,\"hp\":%u,\"level\":%u,\"distance\":%.1f,"
            "\"respawn_remaining_ms\":%lu,\"area\":\"surface\"",
            index, enemyKind(rat), rat.alive, rat.engaged, rat.x, rat.y, rat.hp, rat.level,
            hypotf(rat.x-px, rat.y-py), remaining(rat.respawnAt));
    }
    for (uint8_t index=CAVE_IMP_START;index<CAVE_BEAR_INDEX;index++) {
        const Rat &imp=rats[index];
        telemetryRecord("enemy", "\"id\":%u,\"kind\":\"cave_imp\",\"alive\":%u,\"engaged\":%u,"
            "\"x\":%.1f,\"y\":%.1f,\"hp\":%u,\"level\":%u,\"distance\":%.1f,"
            "\"respawn_remaining_ms\":%lu,\"area\":\"cave\"",
            index,imp.alive,imp.engaged,imp.x,imp.y,imp.hp,imp.level,
            insideCave ? hypotf(imp.x-px,imp.y-py) : -1.0f, remaining(imp.respawnAt));
    }
    const Rat &caveBear = rats[CAVE_BEAR_INDEX];
    telemetryRecord("enemy", "\"id\":%u,\"kind\":\"dark_bear\",\"alive\":%u,\"engaged\":%u,"
        "\"x\":%.1f,\"y\":%.1f,\"hp\":%u,\"level\":%u,\"distance\":%.1f,"
        "\"respawn_remaining_ms\":%lu,\"area\":\"cave\"",
        CAVE_BEAR_INDEX, caveBear.alive, caveBear.engaged, caveBear.x, caveBear.y,
        caveBear.hp, caveBear.level, insideCave ? hypotf(caveBear.x-px, caveBear.y-py) : -1.0f,
        remaining(caveBear.respawnAt));
    for (uint16_t index = 0; index < MAX_GROUND_ITEMS; index++) {
        const GroundItem &item = groundItems[index];
        if (item.active) telemetryRecord("ground_item", "\"id\":%u,\"item\":%u,\"name\":\"%s\",\"amount\":%u,"
            "\"x\":%.1f,\"y\":%.1f,\"distance\":%.1f,\"area\":\"%s\","
            "\"retry_remaining_ms\":%lu,\"expires_remaining_ms\":%lu", index, item.type,
            itemNames[item.type], item.amount, item.x, item.y,
            item.inCave == insideCave ? hypotf(item.x-px, item.y-py) : -1.0f,
            item.inCave ? "cave" : "surface", remaining(item.retryAfter), remaining(item.expiresAt));
    }
    telemetryRecord("snapshot_end", "\"snapshot_ms\":%lu", (unsigned long)now);
}

void readManualInput(float deltaTime, float &dx, float &dy) {
    dx = 0;
    dy = 0;
#ifdef CARDPUTER_HOLLOWROAD
    if (cardputerGameVisible && !menu && !inventoryOpen && !bankOpen && !confirmRetire
        && !skillsOpen && !logViewOpen && interactionPanel==InteractionPanel::NONE) {
        dx = (static_cast<int>(cardputerGameKeys.right) - static_cast<int>(cardputerGameKeys.left)) * 28.0f * deltaTime;
        dy = (static_cast<int>(cardputerGameKeys.down) - static_cast<int>(cardputerGameKeys.up)) * 28.0f * deltaTime;
    }
#else
    if (tiltEnabled && M5.Imu.update()) {
        auto data = M5.Imu.getImuData();
        filteredX = 0.75f * filteredX + 0.25f * (data.accel.x - zeroX);
        filteredY = 0.75f * filteredY + 0.25f * (data.accel.y - zeroY);
        float axisX = TILT_AXES_SWAPPED ? filteredY : filteredX;
        float axisY = TILT_AXES_SWAPPED ? filteredX : filteredY;
        if (TILT_REVERSE_X) axisX = -axisX;
        if (TILT_REVERSE_Y) axisY = -axisY;
        auto speed = [](float value) {
            return fabsf(value) < 0.075f
                ? 0.0f
                : constrain((value - copysignf(0.075f, value)) * 85.0f, -28.0f, 28.0f);
        };
        dx = speed(axisX) * deltaTime;
        dy = -speed(axisY) * deltaTime;
    }

    while (Serial.available()) {
        char input = Serial.read();
        if (input == 'w') { dy = -2; dx = 0; }
        if (input == 's') { dy = 2; dx = 0; }
        if (input == 'a') { dx = -2; dy = 0; }
        if (input == 'd') { dx = 2; dy = 0; }
        if (input == 'e') inspect();
        if (input == 'q') cycleStyle();
        if (input == 'v') exportSavedContent();
        if (input == 't') {
            telemetryQueue.clear();
            telemetryEnabled = true;
            telemetryRecord("session", "\"enabled\":true,\"snapshot_interval_ms\":%lu,"
                "\"continuous\":true,\"commands\":\"t=resume,x=pause,p=snapshot\"",
                (unsigned long)telemetrySnapshotIntervalMs());
            telemetrySnapshot(gameMillis());
            telemetrySnapshotAt = gameMillis() + telemetrySnapshotIntervalMs();
        }
        if (input == 'x') {
            telemetryEnabled = false;
            telemetryQueue.clear();
            telemetryRecord("session", "\"enabled\":false");
        }
        if (input == 'p') {
            Serial.printf("STATE gold=%lu sword=%u shield=%u bow=%u staff=%u style=%u sale=%u axe=%u logs=%u woodcut=%u inv=%u/28 banklogs=%u\n",
                          (unsigned long)progress.gold, progress.swordTier, progress.shieldTier,
                          progress.bowTier, progress.staffTier, progress.style, progress.saleCredit,
                          progress.axeTier, progress.logs, woodcutLevel(), inventorySlotsUsed(),
                          bankStore.counts[ITEM_LOG]);
            telemetrySnapshot(gameMillis());
        }
    }
#endif
}

// Cosmetic tree silhouettes never change collision, log tier or saved prop IDs.
uint16_t landscapeTreeAsset(uint16_t asset,uint16_t x,uint16_t y) {
    if(!worldSceneryTiles)return asset;
    uint8_t choice=(x/16+(y/16)*3+worldScenerySeed)%5;
    if(choice<3)return asset;
    int family=-1;
    switch(asset) {
        case ASSET_TREE_DEAD:case ASSET_TREE_DEAD_A:case ASSET_TREE_DEAD_B:family=0;break;
        case ASSET_FIR_SPARSE:case ASSET_FIR_SPARSE_A:case ASSET_FIR_SPARSE_B:family=1;break;
        case ASSET_BIRCH_SAPLING:case ASSET_BIRCH_SAPLING_A:case ASSET_BIRCH_SAPLING_B:family=2;break;
        case ASSET_FIR_DENSE:case ASSET_FIR_DENSE_A:case ASSET_FIR_DENSE_B:family=3;break;
    }
    static const uint16_t trees[4][2]={
        {ASSET_LANDSCAPE_TREE_0_0,ASSET_LANDSCAPE_TREE_0_1},
        {ASSET_LANDSCAPE_TREE_1_0,ASSET_LANDSCAPE_TREE_1_1},
        {ASSET_LANDSCAPE_TREE_2_0,ASSET_LANDSCAPE_TREE_2_1},
        {ASSET_LANDSCAPE_TREE_3_0,ASSET_LANDSCAPE_TREE_3_1}};
    return family<0?asset:trees[family][choice-3];
}

void blit(uint16_t asset, int left, int top, const uint16_t *pal = swappedPalette) {
    const SpriteInfo &sprite = spriteInfo[asset];
    int x0 = left < 0 ? -left : 0;
    int y0 = top < 0 ? -top : 0;
    int x1 = std::min<int>(sprite.width, SCREEN_W - left);
    int y1 = std::min<int>(sprite.height, SCREEN_H - top);
    if(x0>=x1 || y0>=y1)return;
    const uint8_t *data=spritePixels(asset); if(!data)return;
    for (int y = y0; y < y1; y++) {
        const uint8_t *source = data + y * sprite.width;
        for (int x = x0; x < x1; x++) {
            if (source[x]) writeGamePixel((top + y) * pixelStride + left + x, pal[source[x]]);
        }
    }
}

bool spriteVisible(uint16_t asset, int worldX, int worldY, int cameraX, int cameraY) {
    const SpriteInfo &sprite = spriteInfo[asset];
    int left = worldX - sprite.pivotX - cameraX;
    int top = worldY - sprite.pivotY - cameraY;
    return left < SCREEN_W && left + sprite.width > 0 && top < SCREEN_H && top + sprite.height > 0;
}

void blitWorld(uint16_t asset, int worldX, int worldY, int cameraX, int cameraY, const uint16_t *pal = swappedPalette) {
    const SpriteInfo &sprite = spriteInfo[asset];
    blit(asset, worldX - sprite.pivotX - cameraX, worldY - sprite.pivotY - cameraY, pal);
}

void blitWorldMirrored(uint16_t asset, int worldX, int worldY, int cameraX, int cameraY,
                       const uint16_t *pal = swappedPalette) {
    const SpriteInfo &sprite = spriteInfo[asset];
    int left = worldX - sprite.pivotX - cameraX;
    int top = worldY - sprite.pivotY - cameraY;
    if(left>=SCREEN_W || left+sprite.width<=0 || top>=SCREEN_H || top+sprite.height<=0)return;
    const uint8_t *data=spritePixels(asset); if(!data)return;
    for (int y = 0; y < sprite.height; y++) {
        int screenY = top + y;
        if (screenY < 0 || screenY >= SCREEN_H) continue;
        for (int x = 0; x < sprite.width; x++) {
            int screenX = left + x;
            if (screenX < 0 || screenX >= SCREEN_W) continue;
            uint8_t color = data[y * sprite.width + (sprite.width - 1 - x)];
            if (color) writeGamePixel(screenY * pixelStride + screenX, pal[color]);
        }
    }
}

void buildInventorySlots(uint8_t slots[INVENTORY_SLOT_COUNT]) {
    memset(slots, 0xff, INVENTORY_SLOT_COUNT);
    uint8_t next = 0;
    for(uint8_t type:{ITEM_APPLE,ITEM_HEALTH_POTION,ITEM_STRENGTH_POTION,ITEM_LOG,ITEM_OAK_LOG,ITEM_MAPLE_LOG,ITEM_YEW_LOG})
        for(uint16_t n=inventoryCount(type);n && next<INVENTORY_SLOT_COUNT;--n)slots[next++]=type;
    for(const auto &g:gearDefinitions)
        for(uint16_t n=packedEquipment[g.item];n && next<INVENTORY_SLOT_COUNT;--n)slots[next++]=g.item;
    for(uint8_t type=ITEM_TRAIL_BREAD;type<=ITEM_FOCUS_TONIC;type++)
        for(uint16_t count=packedEquipment[type];count && next<INVENTORY_SLOT_COUNT;--count)slots[next++]=type;
    for(uint8_t type=ITEM_TOAD_SKIN;type<=ITEM_DARK_RESIN && next<INVENTORY_SLOT_COUNT;++type)
        if(inventoryCount(type))slots[next++]=type;
    if (progress.arrows && next < INVENTORY_SLOT_COUNT) slots[next++] = ITEM_ARROW;
    if (progress.runes && next < INVENTORY_SLOT_COUNT) slots[next++] = ITEM_TEAL_RUNE;
    if (progress.mushrooms && next < INVENTORY_SLOT_COUNT) slots[next++] = ITEM_CAVE_MUSHROOM;
    if (progress.herbs && next < INVENTORY_SLOT_COUNT) slots[next++] = ITEM_FORAGED_HERBS;
    if (progress.flint && next < INVENTORY_SLOT_COUNT) slots[next++] = ITEM_FLINT;
    if (progress.runestones && next < INVENTORY_SLOT_COUNT) slots[next++] = ITEM_RUNESTONE;
    if (progress.chickenFeathers && next < INVENTORY_SLOT_COUNT) slots[next++] = ITEM_CHICKEN_FEATHER;
}

void drawInventoryGrid(int top, bool selectable) {
    uint8_t slots[INVENTORY_SLOT_COUNT];
    buildInventorySlots(slots);
    for (uint8_t slot = 0; slot < INVENTORY_SLOT_COUNT; slot++) {
#ifdef CARDPUTER_HOLLOWROAD
        int x = 6 + (slot % 7) * 32;
        int y = top + (slot / 7) * 20;
#else
        int x = 5 + (slot % 4) * 32;
        int y = top + (slot / 4) * 20;
#endif
        uint16_t edge = selectable && slot == inventorySelection ? 0xfde9 : 0x4a47;
        frame.drawRect(x, y, 29, 18, edge);
        if (slots[slot] == 0xff) continue;
        uint8_t type = slots[slot];
        blit(itemAssets[type], x + 1, y + 1);
        if (inventoryItemStackable(type)) {
            frame.setTextColor(0xffff);
            frame.setCursor(x + 16, y + 8);
            frame.printf("%u", inventoryCount(type));
        }
    }
}

void drawInventoryScreen() {
#ifdef CARDPUTER_HOLLOWROAD
    inventorySelection=std::min<int>(inventorySelection,std::max<int>(1,inventorySlotsUsed())-1);
#endif
    frame.fillScreen(0x10c3);
    frame.setTextColor(0xfde9);
    frame.setCursor(6, 5);
    frame.printf("INVENTORY  %u/%u", inventorySlotsUsed(), INVENTORY_SLOT_COUNT);
    drawInventoryGrid(23, true);
    frame.setTextColor(0xfde9);
#ifdef CARDPUTER_HOLLOWROAD
    frame.setCursor(6, 106);
#else
    frame.setCursor(6, 169);
#endif
    uint8_t itemCount = inventorySlotsUsed();
    if (inventorySelection >= itemCount) {
#ifdef CARDPUTER_HOLLOWROAD
        frame.print("Bag empty.");
#else
        frame.print("> Back to menu");
#endif
    } else {
        uint8_t slots[INVENTORY_SLOT_COUNT];
        buildInventorySlots(slots);
        uint8_t item = slots[inventorySelection];
    #ifdef CARDPUTER_HOLLOWROAD
        frame.printf("%.28s x%u", itemNames[item], inventoryCount(item));
        if(const auto *g=gearDefinition(item)) {
            frame.setCursor(6,114);
            if(g->kind==WEAPON_SPEAR)frame.print("2 hands  Reach 30  Power 3  1.3s");
            else frame.printf("Armor %u  Power %u  Aim %u  Magic %u",g->armor,g->power,g->rangedAccuracy,g->magicAccuracy);
        }
    #else
        frame.printf("%.17s x%u", itemNames[item], inventoryCount(item));
    #endif
    }
    frame.setTextColor(0x8c71);
    #ifdef CARDPUTER_HOLLOWROAD
        if(!timeReached(gameMillis(),messageUntil)) {
            const char *end=strchr(message,'\n');
            int length=end?end-message:strlen(message);
            frame.fillRect(6,114,SCREEN_W-12,9,0x10c3);
            frame.setTextColor(0xcdd2);frame.setCursor(6,114);
            frame.printf("%.*s",std::min(length,38),message);
        }
        frame.setCursor(6, 125);
        frame.print("Arrows select  Enter/E use  Del back");
    #else
    frame.setCursor(6, 182);
    frame.print("A: next   B: use/back");
    frame.setCursor(6, 197);
    frame.printf("Mend:%s Balm:%u", progress.learnedSpells & SPELL_MEND ? "yes" : "no", progress.woodlandBalm);
    frame.setCursor(6, 209);
    frame.printf("Fire:%s Ember:%u", progress.learnedSpells & SPELL_FIREBLAST ? "yes" : "no", progress.emberDust);
#endif
}

void drawSkillsScreen() {
    static const char *const names[8] = {
        "Attack", "Strength", "Defence", "Ranged", "Magic", "Hitpoints", "Woodcut", "Forage"
    };
    frame.fillScreen(0x10c3);
    frame.setTextColor(0xfde9);
    frame.setCursor(4, 3);
    frame.printf("%.10s  life %lu  %s", heroes[activeHero].name, (unsigned long)heroes[activeHero].lives,
                 manualControl ? "MANUAL" : "AUTO");
    for (uint8_t row = 0; row < 8; row++) {
        uint32_t xp = row < SKILL_COUNT ? progress.skillXp[row] : row == 6 ? progress.woodcutXp : progress.foragingXp;
        uint8_t level = levelForXp(xp);
        uint32_t toNext = level >= 99 ? 0 : xpTable[level + 1] - xp;
        bool training = (row < SKILL_HITPOINTS && preferredSkill == (PreferredSkill)row)
            || (row == 6 && preferredSkill == PREFER_WOODCUTTING)
            || (row == 7 && preferredSkill == PREFER_FORAGING);
        frame.setTextColor(row == skillsSelection ? 0xfde9 : training ? 0x07e0 : 0xcdd2);
        frame.setCursor(4, 14 + row * 9);
        frame.printf("%c%-9s L%-2u %8lu +%lu%s", row == skillsSelection ? '>' : ' ', names[row],
                     level, (unsigned long)xp, (unsigned long)toNext, training ? " *" : "");
    }
    frame.setTextColor(0xbdd3);
    frame.setCursor(4, 88);
    uint8_t held=equippedItem(progress,progress.style==STYLE_MELEE?GEAR_SWORD:progress.style==STYLE_RANGED?GEAR_BOW:GEAR_STAFF);
    frame.printf("Held: %.29s",held==0xff?"bare hands":itemNames[held]);
    frame.setCursor(4, 97);
    uint8_t head=equippedItem(progress,GEAR_HEAD);
    frame.printf("Head: %.29s",head==0xff?"none":itemNames[head]);
    frame.setCursor(4, 106);
    frame.printf("HP %u/%u  G%lu  A%u  R%u", progress.hp, maxPlayerHp(),
                 (unsigned long)progress.gold, progress.arrows, progress.runes);
    frame.setTextColor(0x8c71);
    frame.setCursor(4, 124);
    frame.print("Up/Dn  Enter/E train  Del back");
}

void drawBankScreen() {
    frame.fillScreen(0x10c3);
    frame.setTextColor(0xfde9);
    frame.setCursor(6, 4);
    frame.printf("BANK %u STACKS", bankStackCount(bankStore.counts, ITEM_TYPE_COUNT));
    uint8_t pageStart=(bankSelection/12)*12;
    for (uint8_t visible = 0; visible < 12 && pageStart+visible < BANK_ITEM_TYPE_COUNT; visible++) {
        uint8_t slot=pageStart+visible;
#ifdef CARDPUTER_HOLLOWROAD
        int x = 4 + (visible % 6) * 39;
        int y = 18 + (visible / 6) * 24;
        frame.drawRect(x, y, 35, 22, slot == bankSelection ? 0xfde9 : 0x4a47);
#else
        int x = 4 + (visible % 4) * 32;
        int y = 16 + (visible / 4) * 24;
        frame.drawRect(x, y, 29, 22, slot == bankSelection ? 0xfde9 : 0x4a47);
#endif
        uint8_t type = bankItemTypes[slot];
        blit(itemAssets[type], x + 1, y + 3);
        frame.setTextColor(0xffff);
        frame.setCursor(x + 17, y + 3);
        uint32_t count = bankStore.counts[type];
        if (count >= 1000000) frame.print("1m");
        else if (count >= 1000) frame.printf("%luk", (unsigned long)(count / 1000));
        else frame.printf("%lu", (unsigned long)count);
        frame.setTextColor(0x8c71);
        frame.setCursor(x + 17, y + 12);
        frame.printf("i%u", inventoryCount(type));
    }
    frame.setTextColor(0xcdd2);
#ifdef CARDPUTER_HOLLOWROAD
    uint8_t selectedType = bankItemTypes[bankSelection];
    frame.setCursor(5, 72);
    frame.printf("%.20s  bank %u", itemNames[selectedType], bankStore.counts[selectedType]);
    frame.setCursor(5, 88);
    frame.printf("Carried %u   Bag %u/%u", inventoryCount(selectedType), inventorySlotsUsed(), INVENTORY_SLOT_COUNT);
    frame.setTextColor(0x8c71);
    frame.setCursor(5, 112);
    frame.print("Arrows select Enter/E actions Del back");
#else
    frame.setCursor(5, 89);
    frame.printf("INVENTORY %u/%u", inventorySlotsUsed(), INVENTORY_SLOT_COUNT);
    drawInventoryGrid(100, false);
#endif
}

#ifdef CARDPUTER_HOLLOWROAD
void drawInteractionScreen() {
    frame.fillScreen(0x10c3);frame.setTextColor(0xfde9);frame.setCursor(6,4);
    if(interactionPanel==InteractionPanel::BANK)frame.print("BANK TRANSFER");
    else if(interactionPanel==InteractionPanel::BUY)frame.print("BUY ITEMS");
    else frame.print(atInnChunk()?localInnName():"IMP MERCHANT");
    frame.setTextColor(0xcdd2);frame.setCursor(6,15);
    if(interactionPanel==InteractionPanel::BANK) {
        uint8_t type=bankItemTypes[bankSelection];
        frame.printf("%.37s",itemNames[type]);
        frame.setCursor(6,85);
        frame.printf("Carried %u   Bank %u",inventoryCount(type),bankStore.counts[type]);
    } else frame.printf("Gold %lu   Bag %u/%u   WORLD LIVE",(unsigned long)progress.gold,
        inventorySlotsUsed(),INVENTORY_SLOT_COUNT);
    uint8_t count=interactionRowCount(),page=(interactionSelection/5)*5;
    for(uint8_t row=page;row<std::min<int>(page+5,count);row++) {
        char label[39];interactionRowLabel(row,label,sizeof(label));
        frame.setTextColor(row==interactionSelection?0xfde9:0xbdd3);
        frame.setCursor(6,30+(row-page)*13);
        frame.printf("%c %.36s",row==interactionSelection?'>':' ',label);
    }
    frame.setTextColor(0xcdd2);frame.setCursor(6,100);
    if(interactionStatus[0])frame.printf("%.38s",interactionStatus);
    else if(interactionPanel==InteractionPanel::BANK)frame.print("Selected item only; as many as fit.");
    else if(interactionPanel==InteractionPanel::BUY)frame.print("One item per purchase. Prices in gold.");
    else frame.print("Choose a service. Del returns to room.");
    frame.setTextColor(0x8c71);frame.setCursor(6,113);
    frame.printf("HP %u/%u   %u/%u",progress.hp,maxPlayerHp(),interactionSelection+1,count);
    if(interactionPanel==InteractionPanel::BUY)frame.print("   L/R: page");
    frame.setCursor(6,125);frame.print("Up/Dn select  Enter/E OK  Del back");
}
#endif

#include "equipment_render.h"

bool visibleGatherAction(uint32_t now) {
    return gatherActive(gatherVisual, now) && !insideShop
        && hypotf(px-gatherVisual.actorX,py-gatherVisual.actorY) < 7
        && (playerAttackStartedAt == 0 || (int32_t)(playerAttackStartedAt-gatherVisual.started) <= 0);
}

bool heroActionPose(uint32_t now) {
    if (spellCastCommitted(spellCast, now)) {
        uint32_t age=now-spellCast.started;
        return age >= (spellCast.kind==CAST_MEND ? MEND_RELEASE_MS : FIRE_RELEASE_MS);
    }
    if (visibleGatherAction(now)) {
        uint32_t age=now-gatherVisual.started;
        return gatherVisual.kind == GATHER_FORAGE || (age>=70 && age<240);
    }
    if (bowDrawing(bowVisuals[runtimeHero], millis())) return true;
    uint32_t sinceAttack = now - playerAttackStartedAt;
    return playerAttackStartedAt != 0 && sinceAttack >= 80 && sinceAttack < 220;
}

void prepareEquipmentArt() {
#ifdef HOLLOWROAD_SD_ART
    if(!openEquipmentPack())return;
    static uint32_t previous[GEAR_SLOT_COUNT+4]{};
    uint32_t current[GEAR_SLOT_COUNT+4];
    for(uint8_t slot=0;slot<GEAR_SLOT_COUNT;++slot)current[slot]=equippedCode(progress,slot);
    current[GEAR_SLOT_COUNT]=uint16_t(progress.chunkX);
    current[GEAR_SLOT_COUNT+1]=uint16_t(progress.chunkY);
    current[GEAR_SLOT_COUNT+2]=insideCave | insideShop<<1 | insideTownBank<<2;
    current[GEAR_SLOT_COUNT+3]=equipmentPackEpoch;
    if(!memcmp(previous,current,sizeof(current)))return;
    memcpy(previous,current,sizeof(current));
    for(uint8_t slot:{GEAR_HEAD,GEAR_CHEST,GEAR_LEGS})
        for(uint8_t dir=0;dir<4;++dir)for(uint8_t pose=0;pose<2;++pose) {
            uint16_t asset=gearOverlayAsset(progress,slot,dir,pose);
            if(asset!=NO_ASSET)spritePixels(asset);
        }
    for(uint8_t slot:{GEAR_SWORD,GEAR_BOW,GEAR_STAFF,GEAR_SHIELD}) {
        uint16_t asset=gearHeldAsset(progress,slot);if(asset!=NO_ASSET)spritePixels(asset);
    }
#endif
}

uint16_t heroPose(uint32_t now) {
    return heroBaseAssetIds[direction][heroActionPose(now) ? 1 : 0];
}

uint16_t equippedWeaponAsset(uint32_t now) {
    bool holdingAxe = progress.axeTier > 0 && ((chopTarget >= 0 && chopTarget < WORLD_PROP_COUNT
        && hypotf(worldProps[chopTarget].x - px, worldProps[chopTarget].y - py) <= 27.0f)
        || (visibleGatherAction(now) && gatherVisual.kind == GATHER_CHOP));
    if (holdingAxe) return carryingRareWeapon(ITEM_STONEBLOOM_AXE)
        ? ASSET_EQUIP_RARE_STONEBLOOM_AXE : ASSET_EQUIP_AXE_WOOD;
    return gearHeldAsset(progress,progress.style==STYLE_MELEE?GEAR_SWORD:progress.style==STYLE_RANGED?GEAR_BOW:GEAR_STAFF);
}

// Inverse-map existing indexed art: one sin/cos pair per layer, integer pixel
// sampling inside the clipped bounds. No frame buffers or generated poses.
void blitWorldTransformed(uint16_t asset, int worldX, int worldY, int cameraX, int cameraY,
                          float angle, float scaleY, bool mirror=false, const uint16_t *pal=swappedPalette) {
    const auto &sprite=spriteInfo[asset];
    float cf=cosf(angle), sf=sinf(angle);
    int left=SCREEN_W, right=0, top=SCREEN_H, bottom=0;
    for (int x : {0,(int)sprite.width}) for (int y : {0,(int)sprite.height}) {
        float dx=x-sprite.pivotX, dy=(y-sprite.pivotY)*scaleY;
        int sx=(int)floorf(worldX-cameraX+cf*dx-sf*dy);
        int sy=(int)floorf(worldY-cameraY+sf*dx+cf*dy);
        left=std::min(left,sx-1); right=std::max(right,sx+2);
        top=std::min(top,sy-1); bottom=std::max(bottom,sy+2);
    }
    if(left>=SCREEN_W || right<=0 || top>=SCREEN_H || bottom<=0)return;
    const uint8_t *data=spritePixels(asset); if(!data)return;
    int c=(int)lroundf(cf*256), s=(int)lroundf(sf*256), inverseScale=(int)lroundf(256/scaleY);
    for (int y=std::max(0,top); y<std::min(SCREEN_H,bottom); ++y)
        for (int x=std::max(0,left); x<std::min(SCREEN_W,right); ++x) {
            int dx=x-(worldX-cameraX), dy=y-(worldY-cameraY);
            int sourceX=sprite.pivotX+(c*dx+s*dy)/256;
            int sourceY=sprite.pivotY+((-s*dx+c*dy)*inverseScale)/65536;
            if (sourceX<0 || sourceY<0 || sourceX>=sprite.width || sourceY>=sprite.height) continue;
            if (mirror) sourceX=sprite.width-1-sourceX;
            uint8_t color=data[sourceY*sprite.width+sourceX];
            if (color) writeGamePixel(y*pixelStride+x, pal[color]);
        }
}

void drawActionEffects(uint32_t wallNow, int cameraX, int cameraY) {
    for (const auto &effect : actionEffects) {
        if (!visibleActionEffect(effect,wallNow)) continue;
        uint32_t age=wallNow-effect.started;
        if (effect.kind==ACTION_CHIPS && age<90) continue;
        float t=age/(float)ACTION_EFFECT_MS;
        int cx=(int)effect.x-cameraX,cy=(int)effect.y-cameraY;
        if (cx < -28 || cx > SCREEN_W+28 || cy < -28 || cy > SCREEN_H+28) continue;
        for (int i=0;i<7;++i) {
            float dx=(i-3)*7*t;
            float dy=-(12+i%3*7)*t+25*t*t;
            uint16_t color=i&1 ? 0xc4c9 : 0x8b65;
            if (effect.kind==ACTION_RUNES) color=i&1 ? 0x67ff : 0xfde9;
            if (effect.kind==ACTION_LEAVES) color=i&1 ? 0x7c69 : 0xcdd2;
            if (effect.kind==ACTION_HIT) {
                color=i&1 ? 0xffff : 0xfde9;
                dy=(i%3-1)*15*t;
            }
            if (effect.kind==ACTION_DEFEAT) {
                color=t<.45f ? 0xbdf7 : 0x7bef;
                dy=-(8+i%3*5)*t;
            }
            int x=cx+(int)dx,y=cy+(int)dy;
            int size=effect.kind==ACTION_DEFEAT ? (t<.5f ? 3 : 2) : (i%2+1);
            if (t>.8f && i%2) continue;
            frame.fillRect(x,y,size,1+(effect.kind==ACTION_DEFEAT),color);
            if (effect.kind==ACTION_RUNES && age<300) {
                frame.drawPixel(x,y-1,color);frame.drawPixel(x,y+1,color);
            }
        }
        if (effect.kind==ACTION_HIT && age<180) {
            int reach=3+age/35;
            frame.drawLine(cx-reach,cy+reach,cx+reach,cy-reach,0xffff);
        }
    }
}

// Align the painted grip, rather than the inventory sprite pivot, with the hand.
void drawHeldEquipment(uint16_t asset, EquipmentAnchor hand, bool mirror,
                       int worldX, int worldY, int cameraX, int cameraY, const uint16_t *pal=swappedPalette) {
    const auto &sprite = spriteInfo[asset];
    for (const auto &grip : equipmentGrips) {
        if (grip.asset != asset) continue;
        int gripX = mirror ? sprite.width - 1 - grip.x : grip.x;
        int x = worldX + hand.x + sprite.pivotX - gripX;
        int y = worldY + hand.y + sprite.pivotY - grip.y;
        if (mirror) blitWorldMirrored(asset, x, y, cameraX, cameraY, pal);
        else blitWorld(asset, x, y, cameraX, cameraY, pal);
        return;
    }
}

#include "bow_render.h"
#include "night_art.h"

// Spear art is upright around its grip; rotate it into facing and slide it
// through a short thrust. Wall time keeps the gesture visible at fast game speeds.
void drawSpear(int x,int y,int cameraX,int cameraY,uint8_t facing,uint32_t age) {
    static const int8_t dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    float extension=age<120 ? age/120.0f*8 : age<320 ? (320-age)/200.0f*8 : 0;
    int hx=x+(facing==0?6:facing==2?-6:0)+(int)(dx[facing]*extension);
    int hy=y-12+(int)(dy[facing]*extension);
    blitWorldTransformed(ASSET_EQUIP_BRAMBLE_SPEAR,hx,hy,cameraX,cameraY,facing*1.57079633f,1);
    // Both hands grip the shaft, six pixels apart.
    for(int offset:{0,6})frame.fillRect(hx-dx[facing]*offset-cameraX-1,
        hy-dy[facing]*offset-cameraY-1,2,2,0xd5ac);
}

void drawPlayer(uint16_t heroAsset, int worldX, int worldY, int cameraX, int cameraY, uint32_t now) {
    bool calm=calmCampPose(now);
    bool casting=spellCastCommitted(spellCast,now);
    bool gathering=!casting && visibleGatherAction(now);
    uint32_t castAge=now-spellCast.started;
    bool charging=casting && castAge < (spellCast.kind==CAST_MEND ? MEND_RELEASE_MS : FIRE_RELEASE_MS);
    if (casting) {
        static const int8_t dx[]={0,1,0,-1},dy[]={-1,0,1,0};
        int recoil=charging ? -1 : (castAge < FIRE_IMPACT_MS+80 ? 2 : 0);
        worldX-=dx[spellCast.facing]*recoil;worldY-=dy[spellCast.facing]*recoil;
    }
    bool crouch=gathering && gatherVisual.kind==GATHER_FORAGE;
    if(calm)worldY+=(now%4800<2400 ? 0 : 1);
    auto layer=[&](uint16_t asset) {
        if(calm)blitWorldTransformed(asset,worldX,worldY,cameraX,cameraY,0,.78f);
        else if (casting) blitWorldTransformed(asset,worldX,worldY,cameraX,cameraY,
            charging ? (direction==3 ? -.055f : .055f) : 0, charging ? .88f : 1.04f);
        else if (crouch) blitWorldTransformed(asset,worldX,worldY,cameraX,cameraY,0,.80f);
        else blitWorld(asset,worldX,worldY,cameraX,cameraY);
    };
    uint16_t weapon = equippedWeaponAsset(now);
    uint16_t foremanPalette[64];
    const uint16_t *weaponPalette=swappedPalette;
    if (progress.axeTier>=2 && weapon==ASSET_EQUIP_AXE_WOOD) {
        memcpy(foremanPalette,swappedPalette,sizeof(foremanPalette));
        foremanPalette[43]=swappedPalette[50]; foremanPalette[44]=swappedPalette[51];
        foremanPalette[59]=swappedPalette[55]; foremanPalette[60]=swappedPalette[57];
        weaponPalette=foremanPalette;
    }
    uint16_t shield = progress.style == STYLE_MELEE && combatShieldTier()
        ? gearHeldAsset(progress,GEAR_SHIELD) : NO_ASSET;
    if (gathering || casting || calm) shield=NO_ASSET;
    if (crouch || casting || calm) weapon=NO_ASSET;
    uint8_t pose = heroActionPose(now) ? 1 : 0;

    // North-facing off-hand equipment belongs behind the torso; all other layers sit over the base.
    if (direction == 0 && shield != NO_ASSET) {
        drawHeldEquipment(shield, heroOffHand[pose][direction], heroShieldMirror[direction], worldX, worldY, cameraX, cameraY);
    }
    if(direction==0)drawCarriedTorch(worldX,worldY,cameraX,cameraY,now);
    layer(heroAsset);
    for(uint8_t slot:{GEAR_LEGS,GEAR_CHEST,GEAR_HEAD}) {
        uint16_t asset=gearOverlayAsset(progress,slot,direction,pose);
        if(asset!=NO_ASSET)layer(asset);
    }
    if (weapon != NO_ASSET) {
        if(weapon==ASSET_EQUIP_BRAMBLE_SPEAR) {
            drawSpear(worldX,worldY,cameraX,cameraY,direction,spearThrustAt[activeHero]?millis()-spearThrustAt[activeHero]:320);
        } else if (bowDrawing(bowVisuals[activeHero], millis()) && progress.style == STYLE_RANGED) {
            drawBowPull(bowVisuals[activeHero], worldX, worldY - 12, cameraX, cameraY, millis());
        } else if (gathering && gatherVisual.kind==GATHER_CHOP) {
            const auto &sprite=spriteInfo[weapon];
            for (const auto &grip:equipmentGrips) if (grip.asset==weapon) {
                bool mirror=heroWeaponMirror[direction];
                int gx=mirror ? sprite.width-1-grip.x : grip.x;
                int hx=worldX+heroMainHand[pose][direction].x, hy=worldY+heroMainHand[pose][direction].y;
                float contact=atan2f(gatherVisual.y-hy,gatherVisual.x-hx)-atan2f(-7.0f,mirror ? -6.0f : 6.0f);
                float age=now-gatherVisual.started;
                float sweep=age<100 ? -.9f*(1-age/100) : age>230 ? .4f*((age-230)/150) : 0;
                float angle=contact+sweep;
                float dx=sprite.pivotX-gx, dy=sprite.pivotY-grip.y;
                blitWorldTransformed(weapon,hx+(int)lroundf(cosf(angle)*dx-sinf(angle)*dy),
                    hy+(int)lroundf(sinf(angle)*dx+cosf(angle)*dy),cameraX,cameraY,angle,1,mirror,weaponPalette);
                break;
            }
        } else drawHeldEquipment(weapon, heroMainHand[pose][direction], heroWeaponMirror[direction], worldX, worldY, cameraX, cameraY, weaponPalette);
    }
    if (direction != 0 && shield != NO_ASSET) {
        drawHeldEquipment(shield, heroOffHand[pose][direction], heroShieldMirror[direction], worldX, worldY, cameraX, cameraY);
    }
    if(direction!=0)drawCarriedTorch(worldX,worldY,cameraX,cameraY,now);
}

#include "roster_visitors.h"

void drawRosterVisitor(int cameraX, int cameraY) {
    const auto &hero=rosterVisitor;
    uint8_t facing=hero.facing, pose=0;
    int x=hero.x, y=hero.y;
    Progress p{};
    for (auto item:hero.equipped) if(item!=0xff) setEquippedItem(p,item);
    p.style=hero.style;
    uint16_t weapon=gearHeldAsset(p,p.style==STYLE_MELEE?GEAR_SWORD:p.style==STYLE_RANGED?GEAR_BOW:GEAR_STAFF);
    uint16_t shield=p.style==STYLE_MELEE && !wieldingSpear(p)?gearHeldAsset(p,GEAR_SHIELD):NO_ASSET;
    if (facing==0 && shield!=NO_ASSET)
        drawHeldEquipment(shield,heroOffHand[pose][facing],heroShieldMirror[facing],x,y,cameraX,cameraY);
    blitWorld(heroBaseAssetIds[facing][pose],x,y,cameraX,cameraY);
    for(uint8_t slot:{GEAR_LEGS,GEAR_CHEST,GEAR_HEAD}) {
        uint16_t asset=gearOverlayAsset(p,slot,facing,pose);
        if(asset!=NO_ASSET)blitWorld(asset,x,y,cameraX,cameraY);
    }
    if(weapon==ASSET_EQUIP_BRAMBLE_SPEAR)drawSpear(x,y,cameraX,cameraY,facing,320);
    else if(weapon!=NO_ASSET)
        drawHeldEquipment(weapon,heroMainHand[pose][facing],heroWeaponMirror[facing],x,y,cameraX,cameraY);
    if(facing!=0 && shield!=NO_ASSET)
        drawHeldEquipment(shield,heroOffHand[pose][facing],heroShieldMirror[facing],x,y,cameraX,cameraY);
    int width=strlen(hero.name)*6;
    int labelX=std::max(0,std::min(SCREEN_W-width,x-cameraX-width/2));
    frame.setTextSize(1);
    int labelY=std::max(0,std::min(SCREEN_H-8,y-cameraY-39));
    frame.fillRect(labelX-1,labelY-1,width+2,10,0x0000);
    frame.setTextColor(0xffff);
    frame.setCursor(labelX,labelY);
    frame.print(hero.name);
}

#include "settlement_npc_render.h"
#include "hut_render.h"

uint16_t ratPose(const Rat &rat, uint32_t now) {
    if ((rat.enemyDefinition==ENEMY_GRAVE_REVENANT || rat.enemyDefinition==ENEMY_BONE_STALKER) && !rat.isChicken && !rat.isCaveImp && !rat.isCaveBear) {
        const uint16_t art[4][2]={
            {ASSET_GRAVE_REVENANT_NORTH_IDLE,ASSET_GRAVE_REVENANT_NORTH_WALK},
            {ASSET_GRAVE_REVENANT_EAST_IDLE,ASSET_GRAVE_REVENANT_EAST_WALK},
            {ASSET_GRAVE_REVENANT_SOUTH_IDLE,ASSET_GRAVE_REVENANT_SOUTH_WALK},
            {ASSET_GRAVE_REVENANT_WEST_IDLE,ASSET_GRAVE_REVENANT_WEST_WALK}
        };
        bool attacking=rat.biteAt && now-rat.biteAt<320;
        uint16_t asset=art[rat.direction][(rat.walking || attacking) && (now/(rat.enemyDefinition==ENEMY_BONE_STALKER?150:240))%2];
        return spritePixels(asset) ? asset : ASSET_GRAVE_REVENANT_SOUTH_IDLE;
    }
    if (rat.isCaveImp) {
        const uint32_t age = now - rat.biteAt;
        const uint8_t pose = rat.biteAt && age >= 100 && age < 240 ? 2
            : rat.walking && (now / 180) % 2 ? 1 : 0;
        return cavernImpAssetIds[rat.direction][pose];
    }
    if (rat.isCampWarden) {
        bool swing = rat.biteAt != 0 && now-rat.biteAt >= 100 && now-rat.biteAt < 240;
        return heroBaseAssetIds[rat.direction][swing ? 1 : 0];
    }
    if (rat.isQuarryBoss) {
        bool swing = rat.biteAt != 0 && now-rat.biteAt >= 100 && now-rat.biteAt < 300;
        return heroBaseAssetIds[rat.direction][swing ? 1 : 0];
    }
    // Keep enemies visible with resident fallback art if the SD pack is missing.
    if (!rat.isBoss && !rat.isChicken && !rat.isCaveBear) {
        const uint8_t pose = rat.biteAt && now-rat.biteAt>=100 && now-rat.biteAt<320 ? 2
            : rat.walking && (now/220)%2 ? 1 : 0;
        if(rat.enemyDefinition==ENEMY_BRISTLE_BOAR)return bristleBoarAssetIds[rat.direction][pose];
        if(rat.enemyDefinition==ENEMY_SLATEBACK_WOLF)return slatebackWolfAssetIds[rat.direction][pose];
        if(rat.enemyDefinition==ENEMY_CARRION_HAWK)return carrionHawkAssetIds[rat.direction][pose];
        if(rat.enemyDefinition==ENEMY_THORN_BEETLE) {
            uint16_t asset=thornBeetleAssetIds[rat.direction][pose];
            return spritePixels(asset) ? asset : ratAssetIds[rat.direction][pose];
        }
        if(rat.enemyDefinition==ENEMY_BURROW_CRAB) {
            uint16_t asset=burrowCrabAssetIds[rat.direction][pose];
            return spritePixels(asset) ? asset : ratAssetIds[rat.direction][pose];
        }
        if(rat.enemyDefinition==ENEMY_MISTCAP_SPROUT) {
            uint16_t asset=mistcapSproutAssetIds[rat.direction][pose];
            return spritePixels(asset) ? asset : ratAssetIds[rat.direction][pose];
        }
    }
    if(!rat.isBoss && !rat.isCampWarden && (rat.enemyDefinition==2 || rat.enemyDefinition==3)) {
        uint8_t pose=rat.tongueAt ? (now-rat.tongueAt>=TOAD_TONGUE_WINDUP_MS ? 2 : 0) : rat.biteAt && now-rat.biteAt>=100 && now-rat.biteAt<320 ? 2
            : rat.walking && (now/220)%2 ? 1 : 0;
        return rat.enemyDefinition==2 ? mossbackToadAssetIds[rat.direction][pose] : hedgeScavengerAssetIds[rat.direction][pose];
    }
    if (rat.isRooster) return ASSET_MOSSGATE_ROOSTER;
    if (rat.isChicken) return rat.level > 1 ? ASSET_MOSSGATE_HEN : ASSET_CHICKEN;
    if (rat.isBoss) {
        uint32_t sinceSwipe = now - rat.biteAt;
        const uint16_t (*assets)[3] = rat.isCaveBear ? darkGrizzlyAssetIds
            : rat.enemyDefinition==ENEMY_WHITE_TUSK ? whiteTuskAssetIds : grizzlyAssetIds;
        if (rat.biteAt != 0 && sinceSwipe >= 100 && sinceSwipe < 380) return assets[rat.direction][2];
        if (rat.walking && (now / 260) % 2) return assets[rat.direction][1];
        return assets[rat.direction][0];
    }
    if (rat.isHumanoid) {
        uint32_t sinceAttack = now - rat.biteAt;
        bool attacking = rat.biteAt != 0 && sinceAttack >= 100 && sinceAttack < 240;
        return heroAssetIds[STYLE_MELEE][rat.direction][attacking ? 1 : 0];
    }
    uint32_t sinceBite = now - rat.biteAt;
    if (rat.biteAt != 0 && sinceBite >= 100 && sinceBite < 240) return ratAssetIds[rat.direction][2];
    if (rat.walking && (now / 180) % 2) return ratAssetIds[rat.direction][1];
    return ratAssetIds[rat.direction][0];
}

void drawBar(int x, int y, int width, uint32_t value, uint32_t maximum, uint16_t fill) {
    frame.fillRect(x, y, width, 4, 0x2124);
    int filled = maximum ? (int)((uint64_t)value * (width - 2) / maximum) : 0;
    if (filled > 0) frame.fillRect(x + 1, y + 1, filled, 2, fill);
}

void drawLitFlame(int worldX,int worldY,int cameraX,int cameraY,uint32_t now) {
    if(campfireBurning(now)) {
        uint8_t glow=campfireVisualGlow(now);
        float scale=glow<200 ? .35f+.65f*glow/200 : 1.f;
        blitWorldTransformed(nightCampfireAssets[(now/NIGHT_CAMPFIRE_FRAME_MS)%4],worldX,worldY,cameraX,cameraY,0,scale);
    }
    drawCampfireAtmosphere(worldX,worldY,cameraX,cameraY,now);
}

void applyAmbientLightToFrame(int cameraX=INT16_MIN,int cameraY=INT16_MIN,uint32_t now=0) {
    if(insideShop || insideTownBank || !pixels)return;
    uint8_t light=insideCave ? NIGHT_LIGHT_LEVEL : dayNightState(progress.worldTimeMs).illumination;
    if(light==DAYLIGHT_LEVEL)return;
    if(cameraX==INT16_MIN) {
        cameraX=constrain((int)px-SCREEN_W/2,0,(insideCave?CAVE_WIDTH:WORLD_WIDTH)-SCREEN_W);
        cameraY=constrain((int)py-VIEW_CENTER_Y,0,(insideCave?CAVE_HEIGHT:WORLD_HEIGHT)-SCREEN_H);
        now=gameMillis();
    }
    NightArtLight lights[MAX_NIGHT_ART_LIGHTS];
    uint8_t count=nightArtLights(lights,cameraX,cameraY,now);
    int darkness=255-light;
    int baseR=light*(255-darkness/4)/255;
    int baseG=light*(255-darkness/12)/255;
    int baseB=light+darkness/10;
    DayNightState sky=dayNightState(progress.worldTimeMs);
    if(!insideCave && (sky.phase==DAY_PHASE_DUSK || sky.phase==DAY_PHASE_DAWN)) {
        int twilight=std::min<int>(255-light,light-NIGHT_LIGHT_LEVEL);
        baseR=std::min(255,baseR+twilight/5);
        baseB=std::max<int>(NIGHT_LIGHT_LEVEL,baseB-twilight/8);
    }
    for(int y=HUD_H;y<SCREEN_H;++y)for(int x=0;x<SCREEN_W;++x) {
        int red=baseR,green=baseG,blue=baseB;
        for(uint8_t i=0;i<count;++i) {
            const auto &lamp=lights[i];
            int dx=x-lamp.x,dy=y-lamp.y;
            int distance=dx*dx+dy*dy,radius=lamp.radius*lamp.radius;
            if(distance>=radius)continue;
            int strength=(radius-distance)*255/radius;
            // A small steady core, followed by a soft squared-distance falloff.
            strength=std::min(255,strength*5/4)*lamp.strength/255;
            red=std::max(red,baseR+(lamp.red-baseR)*strength/255);
            green=std::max(green,baseG+(lamp.green-baseG)*strength/255);
            blue=std::max(blue,baseB+(lamp.blue-baseB)*strength/255);
        }
        size_t index=(size_t)y*pixelStride+x;
        uint16_t swapped=readGamePixel(index);
        uint16_t color=(swapped<<8)|(swapped>>8);
        uint16_t shaded=((((color>>11)&31)*red/255)<<11)
            | ((((color>>5)&63)*green/255)<<5) | ((color&31)*blue/255);
        writeGamePixel(index, (shaded<<8)|(shaded>>8));
    }
}

void drawToadTongues(uint32_t now,int cameraX,int cameraY) {
    for(uint8_t i=0;i<ENCOUNTER_COUNT;i++) {
        const Rat &rat=rats[i];
        if(!rat.alive || !rat.tongueAt || rat.enemyDefinition!=2)continue;
        uint32_t age=now-rat.tongueAt;
        if(age>=TOAD_TONGUE_END_MS)continue;
        int x=rat.x-cameraX,y=rat.y-cameraY-9;
        int tx=rat.tongueTargetX-cameraX,ty=rat.tongueTargetY-cameraY-9;
        if(age<TOAD_TONGUE_WINDUP_MS) {
            // A pulsing cheek and target tell precede the sudden extension.
            if((age/90)%2) {
                const int8_t dx[]={-3,3,6,6,3,-3,-6,-6,-3};
                const int8_t dy[]={-6,-6,-3,3,6,6,3,-3,-6};
                for(int edge=0;edge<8;edge++)frame.drawLine(tx+dx[edge],ty+7+dy[edge],tx+dx[edge+1],ty+7+dy[edge+1],0xc4c9);
            }
            frame.fillCircle(x,y,age>300?3:2,0x8b65);
            frame.drawPixel(x-1,y-1,0xeed1);
            continue;
        }
        float reach=age<TOAD_TONGUE_IMPACT_MS
            ? (age-TOAD_TONGUE_WINDUP_MS)/(float)(TOAD_TONGUE_IMPACT_MS-TOAD_TONGUE_WINDUP_MS)
            : age<670 ? 1.0f : (TOAD_TONGUE_END_MS-age)/220.0f;
        int ex=x+(tx-x)*reach,ey=y+(ty-y)*reach;
        // Stroke across the tongue, so vertical lashes are as thick as horizontal ones.
        int ox=abs(ex-x)>abs(ey-y)?0:1,oy=ox?0:1;
        for(int width=-2;width<=2;width++)
            frame.drawLine(x+ox*width,y+oy*width,ex+ox*width,ey+oy*width,0x4925);
        for(int width=-1;width<=1;width++)
            frame.drawLine(x+ox*width,y+oy*width,ex+ox*width,ey+oy*width,0xc389);
        frame.drawLine(x-ox,y-oy,ex-ox,ey-oy,0xe58d);
        frame.fillCircle(ex,ey,3,0x4925);
        frame.fillCircle(ex,ey,2,0xc389);
        frame.drawPixel(ex-ox,ey-oy,0xf6b5);
    }
}

void pushGameFrame() {
    PERF_SCOPE(push);
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
#ifdef HOLLOWROAD_SD_ART
    if(equipmentArtFault) {
        frame.fillRect(0,SCREEN_H-10,SCREEN_W,10,0x0000);
        frame.setTextSize(1);frame.setTextColor(0xffff);frame.setCursor(2,SCREEN_H-9);
        frame.printf("SD art: %s",equipmentArtReason);
    }
#endif
    frame.pushSprite(&M5.Display, 0, 0);
#else
    frame.pushSprite(0, 0);
#endif
}

#ifdef CARDPUTER_HOLLOWROAD
void renderLogView() {
    static uint32_t drawnVersion = 0, drawnAt = 0;
    static uint8_t drawnScroll = 255;
    uint32_t wall = millis();
    if (hasRendered && drawnVersion == gameLogVersion && drawnScroll == logViewScroll
        && wall - drawnAt < 1000) return;
    drawnVersion = gameLogVersion;
    drawnScroll = logViewScroll;
    drawnAt = wall;
    hasRendered = true;
    captureHero(heroes[activeHero]);
    frame.fillScreen(0x0000);
    frame.setTextSize(1);
    frame.setTextColor(0xfde9);
    frame.setCursor(0, 0);
    frame.print("HEROES");
    for (uint8_t index = 0; index < HERO_COUNT; ++index) {
        const HeroRuntime &hero = heroes[index];
        const Progress &p = hero.progress;
        bool onMap = p.chunkX == progress.chunkX && p.chunkY == progress.chunkY;
        uint32_t xp = hero.preferred == PREFER_WOODCUTTING ? p.woodcutXp
            : hero.preferred == PREFER_FORAGING ? p.foragingXp
            : p.skillXp[preferredCombatSkill(hero.preferred)];
        uint8_t maxHp = maximumHitpoints(levelForXp(p.skillXp[SKILL_HITPOINTS]));
        frame.setTextColor(index == activeHero ? 0xffff : onMap ? 0xcdd2 : 0x8c71);
        frame.setCursor(0, 10 + index * 18);
        frame.printf("%c%s", index == activeHero ? '>' : ' ', hero.name);
        frame.setTextColor(index == activeHero ? 0xcdd2 : 0x8c71);
        frame.setCursor(0, 19 + index * 18);
        frame.printf(" L%-2u HP %2u/%-2u %4lug %s",
                     levelForXp(xp), p.hp, maxHp,
                     (unsigned long)std::min<uint32_t>(p.gold, 9999),
                     index == activeHero ? "active" : "saved");
    }
    frame.drawFastHLine(0, 82, SCREEN_W, 0x8c71);
    constexpr uint8_t ROWS = 5;
    uint8_t maxScroll = gameLogCount > ROWS ? gameLogCount - ROWS : 0;
    if (logViewScroll > maxScroll) logViewScroll = maxScroll;
    uint8_t shown = std::min<uint8_t>(ROWS, gameLogCount);
    for (uint8_t row = 0; row < shown; ++row) {
        uint8_t age = logViewScroll + shown - 1 - row;
        const char *line = gameLog[(gameLogHead + GAME_LOG_LINES - 1 - age) % GAME_LOG_LINES];
        frame.setTextColor(age == 0 && logViewScroll == 0 ? 0xffff : 0xcdd2);
        frame.setCursor(0, 84 + row * 8);
        frame.print(line);
    }
    frame.setTextColor(0x8c71);
    frame.setCursor(0, SCREEN_H - 8);
    frame.printf("; . scroll %u/%u   L or DEL close", logViewScroll, maxScroll);
    pushGameFrame();
}

void hollowRoadToggleLog() {
    logViewOpen = !logViewOpen;
    logViewScroll = 0;
    hasRendered = false;
}

void renderTextDashboard() {
    static uint32_t drawnAt = 0;
    uint32_t wall = millis();
    if (hasRendered && wall - drawnAt < 250) return;
    drawnAt = wall;
    hasRendered = true;
    uint32_t xp = preferredSkill == PREFER_WOODCUTTING ? progress.woodcutXp
        : preferredSkill == PREFER_FORAGING ? progress.foragingXp
        : progress.skillXp[preferredCombatSkill(preferredSkill)];
    frame.fillScreen(0x0000);
    frame.setTextSize(1);
    frame.setTextColor(0xfde9);
    frame.setCursor(0, 0);
    frame.printf("TEXT %.14s %ux %s", heroes[activeHero].name, testSpeed, manualControl ? "MANUAL" : "AUTO");
    frame.setTextColor(0xffff);
    frame.setCursor(0, 12);
    frame.printf("HP %u/%u G%lu Bag %u/28", progress.hp, maxPlayerHp(),
                 (unsigned long)progress.gold, inventorySlotsUsed());
    frame.setCursor(0, 23);
    frame.printf("%s L%u XP %lu", preferredSkillNames[preferredSkill], levelForXp(xp), (unsigned long)xp);
    frame.setTextColor(0xcdd2);
    frame.setCursor(0, 34);
    const char *area = insideCave ? "cave" : insideTownBank ? "bank" : insideShop ? "shop" : "outdoors";
    frame.printf("%s %d,%d %s", area, progress.chunkX, progress.chunkY,
                 dayPhaseName(dayNightState(progress.worldTimeMs).phase));
    frame.setCursor(0, 45);
    frame.printf("Goal: %.33s", telemetryGoal);
    frame.setCursor(0, 56);
    frame.printf("Why: %.34s", telemetryReason);
    frame.setCursor(0, 67);
    const char *prompt = manualInnRest ? "Resting at inn. Del: cancel" : manualInteractionPrompt();
    frame.printf("%.39s", prompt ? prompt : "I bag  K skills  M manual  T skill");
    uint8_t shown = std::min<uint8_t>(4, gameLogCount);
    for (uint8_t row = 0; row < shown; ++row) {
        uint8_t age = shown - 1 - row;
        frame.setCursor(0, 84 + row * 9);
        frame.print(gameLog[(gameLogHead + GAME_LOG_LINES - 1 - age) % GAME_LOG_LINES]);
    }
    frame.setTextColor(0x8c71);
    frame.setCursor(0, SCREEN_H - 8);
    frame.print("V graphics  Space menu  L log");
    pushGameFrame();
}
#endif

void render(uint32_t now) {
#ifdef CARDPUTER_HOLLOWROAD
    if (logViewOpen) { renderLogView(); return; }
    static bool dashboardWasVisible = false;
    bool dashboardVisible = textOnlyMode && !menu && !inventoryOpen && !skillsOpen
        && !bankOpen && !confirmRetire && interactionPanel == InteractionPanel::NONE;
    if (dashboardVisible != dashboardWasVisible) hasRendered = false;
    dashboardWasVisible = dashboardVisible;
    if (dashboardVisible) { renderTextDashboard(); return; }
#endif
    prepareEquipmentArt();
    int areaWidth = insideCave ? CAVE_WIDTH : WORLD_WIDTH;
    int areaHeight = insideCave ? CAVE_HEIGHT : WORLD_HEIGHT;
    int cameraX = constrain((int)px - SCREEN_W / 2, 0, areaWidth - SCREEN_W);
    int cameraY = constrain((int)py - VIEW_CENTER_Y, 0, areaHeight - SCREEN_H);
        if (insideShop || insideTownBank) {
    #ifdef CARDPUTER_HOLLOWROAD
        cameraX = (128 - SCREEN_W) / 2;
        int roomHeight = insideTownBank ? 160 : 128;
        cameraY = constrain((int)py - VIEW_CENTER_Y, -HUD_H, roomHeight - (SCREEN_H - BAR_H));
    #else
        cameraX = -3; cameraY = -48;
    #endif
        }
    else if (spellCast.kind==CAST_FIRE && now-spellCast.started>=FIRE_IMPACT_MS
             && now-spellCast.started<FIRE_IMPACT_MS+160) {
        int shake=((now-spellCast.started)/40)%2 ? 1 : -1;
        cameraX=constrain(cameraX+shake,0,areaWidth-SCREEN_W);
        cameraY=constrain(cameraY-shake,0,areaHeight-SCREEN_H);
    }
    uint16_t heroAsset = heroPose(now);
    uint8_t heroBob = walking && !spellCastCommitted(spellCast,now) ? (now / 170) % 2 : 0;
    uint16_t ratAssets[SURFACE_ENEMY_COUNT];
    uint16_t caveBearAsset = ratPose(rats[CAVE_BEAR_INDEX], now);
    bool messageVisible = (!insideShop || (settlementDialogueVersion && settlementDialogueVersion==messageVersion)) && !timeReached(now, messageUntil);
    bool playerEffect = !timeReached(now, playerEffectUntil);
    bool ratEffect = !timeReached(now, ratEffectUntil);
    Skill skill = styleSkill();

    uint32_t signature = 2166136261u;
    auto mix = [&](uint32_t value) { signature = (signature ^ value) * 16777619u; };
#ifdef HOLLOWROAD_SD_ART
    mix(equipmentPackEpoch);mix(equipmentArtFault);
#endif
    mix(!timeReached(now,mossgateArrivalUntil));
    mix(mossgateInnStartedAt[runtimeHero]);
    if (insideShop) mix(now / 100);
    mix(insideTownBank);mix(townBankVisitComplete);mix(insideShop); mix(insideCave); mix(bankOpen); mix(inventoryOpen); mix(progress.gold); mix(progress.saleCredit); mix(progress.staffTier);
    mix(bankSelection); mix(inventorySelection); mix(inventorySlotsUsed());
    mix(skillsOpen); mix(skillsSelection); mix(manualControl);
#ifdef CARDPUTER_HOLLOWROAD
    mix((uint8_t)interactionPanel);mix(interactionSelection);mix(retireConfirmSelected);mix(manualInnRest);
#endif
    mix(preferredSkill);
    for(uint8_t slot=0;slot<GEAR_SLOT_COUNT;++slot)mix(equippedItem(progress,slot));
    mix(progress.skillXp[preferredCombatSkill(preferredSkill)]);
    mix(progress.logs); mix(progress.axeTier); mix(progress.woodcutXp);
    bool gatherAnimating=gatherActive(gatherVisual,now), fallAnimating=treeFallActive(treeFallVisual,now);
    for (const auto &effect : actionEffects) {
        bool visible=visibleActionEffect(effect,millis());mix(visible);
        if (visible) mix((millis()-effect.started)/40);
    }
    mix(gatherAnimating); mix(fallAnimating);
    if (gatherAnimating || fallAnimating) mix(now/40);
    for (const auto &shot : bowVisuals) {
        bool visible = bowVisualActive(shot, millis()) && shot.chunkX == progress.chunkX
            && shot.chunkY == progress.chunkY && shot.cave == insideCave;
        mix(visible);
        if (visible) mix((millis() - shot.started) / 40);
    }
    mix(progress.mushrooms); mix(progress.herbs); mix(progress.flint); mix(progress.foragingXp);
    mix(progress.ladderDiscovered);
    for (const auto &mushroom : caveMushrooms) mix(mushroom.active);
    for (const auto &node : caveFlint) mix(node.active);
    if (insideShop || insideTownBank || usingCampfire() || !timeReached(now, tradeVisualUntil)
        || !timeReached(now, chopSwingUntil) || !timeReached(now, bankChestOpenUntil)) mix(now / 140);
    mix(cameraX); mix(cameraY); mix((int)px); mix((int)py); mix(heroAsset); mix(heroBob);
    for (uint8_t hero = 0; hero < HERO_COUNT; ++hero) {
        mix(heroes[hero].progress.chunkX); mix(heroes[hero].progress.chunkY);
        mix((int)heroes[hero].x); mix((int)heroes[hero].y);
        mix(heroes[hero].direction); mix(heroes[hero].walking);
        mix(heroes[hero].alive); mix(heroes[hero].progress.hp);
    }
    for (uint8_t i = 0; i < SURFACE_ENEMY_COUNT; i++) {
        ratAssets[i] = ratPose(rats[i], now);
        mix(rats[i].tongueAt);
        if(rats[i].alive && rats[i].tongueAt && now-rats[i].tongueAt<TOAD_TONGUE_END_MS)mix((now-rats[i].tongueAt)/33);
        mix(rats[i].alive); mix((int)rats[i].x); mix((int)rats[i].y); mix(ratAssets[i]); mix(rats[i].hp);
    }
    mix(rats[CAVE_BEAR_INDEX].alive); mix(rats[CAVE_BEAR_INDEX].engaged);
    mix((int)rats[CAVE_BEAR_INDEX].x); mix((int)rats[CAVE_BEAR_INDEX].y);
    mix(caveBearAsset); mix(rats[CAVE_BEAR_INDEX].hp);
    for (uint8_t i=CAVE_IMP_START;i<CAVE_BEAR_INDEX;i++) {
        mix(rats[i].alive); mix(rats[i].engaged); mix((int)rats[i].x); mix((int)rats[i].y); mix(rats[i].hp);
        mix(ratPose(rats[i],now));
    }
    for (const auto &item : groundItems) {
        mix(item.active); mix(item.type); mix((int)item.x); mix((int)item.y);
    }
    for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) mix(treeStates[i].chopped);
    mix(progress.hp); mix(progress.skillXp[skill]); mix(progress.apples); mix(progress.healthPotions);
    mix(progress.strengthPotions); mix(progress.arrows); mix(progress.runes); mix(progress.style);
    if(wieldingSpear(progress) && spearThrustAt[activeHero] && millis()-spearThrustAt[activeHero]<350)mix((millis()-spearThrustAt[activeHero])/25);
    mix(progress.swordTier); mix(progress.shieldTier); mix(progress.bowTier); mix(messageVersion); mix(messageVisible); mix(menu); mix(selection);
    mix(tiltEnabled); mix(playerEffect); mix(ratEffect); mix(strengthActive(now)); mix(focusActive(now)); mix(resting);
    mix(runestoneTarget); mix(runestoneImpactActive(now, runestoneBlastUntil));
    mix(progress.learnedSpells); mix(progress.woodlandBalm); mix(progress.emberDust);
    mix(ambientLightLevel());
    DayNightState skyArt=dayNightState(progress.worldTimeMs);
    mix(skyArt.phase);mix(skyArt.illumination);mix(torchOwned());
    if (atGraveyardSurface()) {
        mix(graveyardGateClosed);mix(graveyardKeeperX());mix(graveyardKeeperY());mix(graveyardKeeperVisible());
        for (uint8_t i=0;i<ENCOUNTER_COUNT;++i)
            if (graveyardRisingAt[i]) mix(now/120+i);
    }
    if(visibleCarriedTorch())mix(now/NIGHT_TORCH_FRAME_MS);
    mix(calmCampPose(now));
    if(campfireVisualGlow(now) || townLampsLit())mix(now/120);
    if(spriteVisible(nightLanternAssets[0],SHOP_DOOR_X-19,SHOP_DOOR_Y-5,cameraX,cameraY))mix(now/NIGHT_LANTERN_FRAME_MS);
    mix(spellRuntime.burning); mix(!timeReached(now, spellRuntime.healUntil));
    mix(spellCast.kind); mix(spellCastActive(spellCast,now));
    if (spellCastActive(spellCast,now)) mix((now-spellCast.started)/40);
    if (spellRuntime.burning || !timeReached(now, spellRuntime.healUntil)) mix(now / 80);
    if (hasRendered && signature == lastSignature) return;
    lastSignature = signature;
    hasRendered = true;

#ifdef CARDPUTER_HOLLOWROAD
    if(interactionPanel!=InteractionPanel::NONE){drawInteractionScreen();pushGameFrame();return;}
#endif
    if (bankOpen) { drawBankScreen(); pushGameFrame(); return; }
    if (inventoryOpen) { drawInventoryScreen(); pushGameFrame(); return; }
    if (skillsOpen) { drawSkillsScreen(); pushGameFrame(); return; }

    if (insideCave) {
        frame.fillScreen(0x0000);
        int firstColumn=cameraX/CAVE_TILE_SIZE, firstRow=cameraY/CAVE_TILE_SIZE;
        int lastColumn=(cameraX+SCREEN_W-1)/CAVE_TILE_SIZE, lastRow=(cameraY+SCREEN_H-1)/CAVE_TILE_SIZE;
        for(int row=firstRow;row<=lastRow;row++) for(int column=firstColumn;column<=lastColumn;column++) {
            if (!caveTiles[row*CAVE_COLUMNS+column]) continue;
            int screenX=column*CAVE_TILE_SIZE-cameraX, screenY=row*CAVE_TILE_SIZE-cameraY;
            uint8_t variation=caveFloorVariants[row*CAVE_COLUMNS+column];
            blit(caveFloorAssets[variation],screenX,screenY);
            if (row==0 || !caveTiles[(row-1)*CAVE_COLUMNS+column]) blit(caveEdgeAssets[0],screenX,screenY);
            if (column==CAVE_COLUMNS-1 || !caveTiles[row*CAVE_COLUMNS+column+1]) blit(caveEdgeAssets[1],screenX,screenY);
            if (row==CAVE_ROWS-1 || !caveTiles[(row+1)*CAVE_COLUMNS+column]) blit(caveEdgeAssets[2],screenX,screenY);
            if (column==0 || !caveTiles[row*CAVE_COLUMNS+column-1]) blit(caveEdgeAssets[3],screenX,screenY);
        }
        drawSpellGround(now,cameraX,cameraY);
        for(uint8_t i=0;i<CAVE_PROP_COUNT;i++) blitWorld(caveProps[i].asset,caveProps[i].x,caveProps[i].y,cameraX,cameraY);
        blitWorld(ASSET_CAVE_LADDER_UP,CAVE_LADDER_X,CAVE_LADDER_Y,cameraX,cameraY);
        for(uint8_t i=0;i<CAVE_MUSHROOM_COUNT;i++) if(caveMushrooms[i].active)
            blitWorld(ASSET_CAVE_MUSHROOMS,caveMushroomSpawns[i].x,caveMushroomSpawns[i].y,cameraX,cameraY);
        for(uint8_t i=0;i<CAVE_FLINT_COUNT;i++) if(caveFlint[i].active)
            blitWorld(ASSET_FLINT_SHARDS,caveFlintSpawns[i].x,caveFlintSpawns[i].y,cameraX,cameraY);
        for(uint16_t i=0;i<MAX_GROUND_ITEMS;i++) if(groundItems[i].active && groundItems[i].inCave)
            blitWorld(itemAssets[groundItems[i].type],groundItems[i].x,groundItems[i].y,cameraX,cameraY);
        const Rat &caveBear=rats[CAVE_BEAR_INDEX];
        auto drawImp=[&](const Rat &imp) {
            blitWorld(ratPose(imp,now),(int)imp.x,(int)imp.y,cameraX,cameraY);
            if(imp.engaged || imp.hp<enemyMaxHp(imp))
                drawBar((int)imp.x-cameraX-12,(int)imp.y-cameraY-31,24,
                        imp.hp,enemyMaxHp(imp),0xb9a4);
        };
        auto drawCaveBear=[&]() {
            blitWorld(caveBearAsset,(int)caveBear.x,(int)caveBear.y,cameraX,cameraY);
            if(caveBear.engaged || caveBear.hp<enemyMaxHp(caveBear))
                drawBar((int)caveBear.x-cameraX-20,(int)caveBear.y-cameraY-47,40,
                        caveBear.hp,enemyMaxHp(caveBear),0x780f);
        };
        for(uint8_t i=CAVE_IMP_START;i<CAVE_BEAR_INDEX;i++)
            if(rats[i].alive && rats[i].y<=py) drawImp(rats[i]);
        if(caveBear.alive && caveBear.y<=py) drawCaveBear();
        drawPlayer(heroAsset,(int)px,(int)py-heroBob,cameraX,cameraY,now);
        for(uint8_t i=CAVE_IMP_START;i<CAVE_BEAR_INDEX;i++)
            if(rats[i].alive && rats[i].y>py) drawImp(rats[i]);
        if(caveBear.alive && caveBear.y>py) drawCaveBear();
    } else if(insideTownBank) {
        frame.fillScreen(worldPalette[24]);
        for(int y=0;y<160;y+=16)for(int x=0;x<128;x+=16)blit(ASSET_SHOP_FLOOR,x-cameraX,y-cameraY);
    #ifdef CARDPUTER_HOLLOWROAD
        frame.fillRect(-cameraX,-cameraY,128,48,worldPalette[24]);
        for(int y=2;y<48;y+=8)frame.drawFastHLine(8-cameraX,y-cameraY,112,worldPalette[28]);
        frame.fillRect(-cameraX,-cameraY,8,160,worldPalette[24]);
        frame.fillRect(120-cameraX,-cameraY,8,160,worldPalette[24]);
    #else
        frame.fillRect(0,-cameraY,128,48,worldPalette[24]);
        for(int y=2;y<48;y+=8)frame.drawFastHLine(8,y-cameraY,112,worldPalette[28]);
        frame.fillRect(0,-cameraY,8,160,worldPalette[24]);
        frame.fillRect(120,-cameraY,8,160,worldPalette[24]);
    #endif
        // Iron vault door and a small brass plaque behind the teller.
        frame.fillRect(91,9-cameraY,22,34,0x2945);
        frame.drawRect(91,9-cameraY,22,34,0x8c51);
        frame.drawRect(94,12-cameraY,16,28,0x528a);
        frame.fillCircle(102,26-cameraY,4,0xc4c9);
        frame.fillCircle(102,26-cameraY,2,0x528a);
        frame.fillRect(40,15-cameraY,40,12,0x10c3);
        frame.drawRect(40,15-cameraY,40,12,0xc4c9);
        frame.setTextColor(0xfde9);frame.setCursor(48,18-cameraY);frame.print("BANK");
    #ifdef CARDPUTER_HOLLOWROAD
        frame.fillRect(8-cameraX,145-cameraY,112,8,worldPalette[24]);
        frame.fillRect(54-cameraX,145-cameraY,20,8,0x8b65);
    #else
        frame.fillRect(8,145-cameraY,112,8,worldPalette[24]);
        frame.fillRect(54,145-cameraY,20,8,0x8b65);
    #endif
        blitWorld(ASSET_BANK_CHEST_CLOSED,25,66,cameraX,cameraY);
        blitWorld(ASSET_BANK_CHEST_CLOSED,103,66,cameraX,cameraY);
        blitWorld(heroBaseAssetIds[2][0],64,68,cameraX,cameraY);
        blitWorld(clothChestOverlayAssetIds[2][2][0],64,68,cameraX,cameraY);
        blitWorld(ASSET_SHOP_COUNTER,36,77,cameraX,cameraY);
        blitWorld(ASSET_SHOP_COUNTER,64,77,cameraX,cameraY);
        blitWorld(ASSET_SHOP_COUNTER,92,77,cameraX,cameraY);
        blitWorld(ASSET_GOLD_COINS,56,73,cameraX,cameraY);
        blitWorld(ASSET_RUNE_TEAL,76,73,cameraX,cameraY);
        blitWorld(nightLanternAssets[(now/NIGHT_LANTERN_FRAME_MS)%4],15,67,cameraX,cameraY);
        blitWorld(nightLanternAssets[(now/NIGHT_LANTERN_FRAME_MS+2)%4],114,67,cameraX,cameraY);
        frame.fillRect(51,103-cameraY,26,23,0x4149);
        frame.drawRect(51,103-cameraY,26,23,0xc4c9);
        drawIndoorSettlementNpcs(cameraX,cameraY,false,false);
        drawPlayer(heroAsset,(int)px,(int)py-heroBob,cameraX,cameraY,now);
        drawIndoorSettlementNpcs(cameraX,cameraY,true,false);
    #ifdef CARDPUTER_HOLLOWROAD
        frame.fillRect(4,SCREEN_H-BAR_H-16,127,16,0x10c3);
        frame.setTextColor(0xfde9);frame.setCursor(8,SCREEN_H-BAR_H-14);frame.print("MOSSGATE BANK");
    #else
        frame.fillRect(4,199,127,16,0x10c3);
        frame.setTextColor(0xfde9);frame.setCursor(8,201);frame.print("MOSSGATE BANK");
    #endif
    } else if (!insideShop) {
    int firstColumn = cameraX / WORLD_TILE_SIZE;
    int firstRow = cameraY / WORLD_TILE_SIZE;
    int lastColumn = (cameraX + SCREEN_W - 1) / WORLD_TILE_SIZE;
    int lastRow = (cameraY + SCREEN_H - 1) / WORLD_TILE_SIZE;
    for (int row = firstRow; row <= lastRow; row++) {
        for (int column = firstColumn; column <= lastColumn; column++) {
            uint8_t tile = worldTiles[row * WORLD_TILE_COLUMNS + column];
            uint16_t art=worldSceneryTiles?worldSceneryAssets[64*sceneryVariant(column,row,worldScenerySeed)+worldSceneryTiles[row*WORLD_TILE_COLUMNS+column]]:worldTileAssetIds[tile];
            blit(art, column * WORLD_TILE_SIZE - cameraX, row * WORLD_TILE_SIZE - cameraY);
        }
    }

    drawSpellGround(now,cameraX,cameraY);
    if (atGraveyardSurface()) for (uint8_t i=0;i<ENCOUNTER_COUNT;++i) {
        if (graveyardRisingAt[i]) {
            blitWorld(ASSET_GRAVEYARD_MOUND,encounters[i].x+(now/120%2),encounters[i].y,cameraX,cameraY);
            // Reveal the head and torso above the soil before combat activates.
            uint32_t age=now-graveyardRisingAt[i];
            if (age>=GRAVEYARD_RISE_MS/2) {
                uint16_t asset=ratPose(rats[i],now);
                const SpriteInfo &sprite=spriteInfo[asset];
                const uint8_t *data=spritePixels(asset);
                int revealed=std::min<uint32_t>(sprite.pivotY,
                    sprite.pivotY*(age-GRAVEYARD_RISE_MS/2)/(GRAVEYARD_RISE_MS/2));
                int left=encounters[i].x-sprite.pivotX-cameraX;
                int top=encounters[i].y-revealed-cameraY;
                if (data) for(int y=0;y<revealed;++y)for(int x=0;x<sprite.width;++x) {
                    if (left+x<0 || left+x>=SCREEN_W || top+y<0 || top+y>=SCREEN_H) continue;
                    uint8_t color=data[y*sprite.width+x];
                    if(color)writeGamePixel((top+y)*pixelStride+left+x,
                        rats[i].enemyDefinition==ENEMY_BONE_STALKER?stalkerEnemyPalette[color]:swappedPalette[color]);
                }
            }
        }
    }
    uint16_t count = 0;
    if (atGraveyardSurface() && graveyardKeeperVisible())
        drawList[count++]={(int16_t)graveyardKeeperY(),DRAW_KEEPER,0};
    for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) {
        if (worldProps[i].asset != WORLD_PROP_DISABLED
            && (spriteVisible(landscapeTreeAsset(worldProps[i].asset,worldProps[i].x,worldProps[i].y), worldProps[i].x, worldProps[i].y, cameraX, cameraY)
                || (fallAnimating && treeFallVisual.prop==i))) {
            drawList[count++] = {(int16_t)worldProps[i].y, DRAW_PROP, i};
        }
    }
    for (uint8_t i = 0; i < bankChests.count; i++) {
        if (!atTownBankChunk() && spriteVisible(ASSET_BANK_CHEST_CLOSED, bankChests[i].x, bankChests[i].y, cameraX, cameraY))
            drawList[count++] = {(int16_t)bankChests[i].y, DRAW_BANK, i};
    }
    if (spriteVisible(ASSET_CRAFTING_STATION, craftingStation.x, craftingStation.y, cameraX, cameraY))
        drawList[count++] = {(int16_t)craftingStation.y, DRAW_CRAFTING, 0};
    if (spriteVisible(ASSET_CAVE_ENTRANCE,CAVE_DOOR_X,CAVE_DOOR_Y,cameraX,cameraY))
        drawList[count++]={(int16_t)CAVE_DOOR_Y,DRAW_CAVE_ENTRY,0};
    for (uint16_t i = 0; i < MAX_GROUND_ITEMS; i++) {
        if (groundItems[i].active && !groundItems[i].inCave)
            drawList[count++] = {(int16_t)groundItems[i].y, DRAW_ITEM, i};
    }
    for (uint8_t i = 0; i < SURFACE_ENEMY_COUNT; i++) {
        if (rats[i].alive) drawList[count++] = {(int16_t)rats[i].y, DRAW_RAT, i};
    }
    int wizard = wizardTreeIndex();
    if (wizard >= 0) drawList[count++] = {(int16_t)(worldProps[wizard].y + 1), DRAW_WIZARD, (uint16_t)wizard};
    if (atTownBankChunk() && !insideTownBank && !insideShop && !insideCave) {
        for (uint8_t resident = 0; resident < MOSSGATE_RESIDENT_COUNT; resident++) {
            const MossgateResidentRuntime &state = mossgateResidentRuntime[resident];
            const MossgateResident &actor = mossgateResidents[resident];
            int footY = state.initialized ? (int)state.y : actor.y;
            int footX = state.initialized ? (int)state.x : actor.x;
            uint8_t actorDirection = state.initialized ? state.direction : actor.direction;
            if (spriteVisible(heroBaseAssetIds[actorDirection][0], footX, footY, cameraX, cameraY))
                drawList[count++] = {(int16_t)footY, DRAW_RESIDENT, resident};
        }
    }
    for(size_t i=0;i<SETTLEMENT_NPC_COUNT;++i)if(settlementNpcVisible(i))
        drawList[count++]={(int16_t)settlementNpcs[i].y,DRAW_SETTLEMENT_NPC,(uint16_t)i};
    drawList[count++] = {(int16_t)py, DRAW_HERO, activeHero};
    if (rosterVisitor.visible && !insideShop && !insideTownBank && !insideCave
        && spriteVisible(heroBaseAssetIds[rosterVisitor.facing][0],rosterVisitor.x,
                         rosterVisitor.y,cameraX,cameraY))
        drawList[count++] = {rosterVisitor.y, DRAW_HERO, HERO_COUNT};
    if (atLoggingCampChunk()) drawList[count++] = {loggingCamp.cacheY, DRAW_DISCOVERY, 0};
    for (uint16_t i = 1; i < count; i++) {
        DrawItem item = drawList[i];
        uint16_t j = i;
        while (j > 0 && (drawList[j - 1].footY > item.footY
                         || (drawList[j - 1].footY == item.footY && drawList[j - 1].kind > item.kind))) {
            drawList[j] = drawList[j - 1];
            j--;
        }
        drawList[j] = item;
    }

    for (uint16_t i = 0; i < count; i++) {
        const DrawItem &item = drawList[i];
        if (item.kind == DRAW_PROP) {
            const WorldProp &prop = worldProps[item.index];
            if (isForageProp(prop.asset) && prop.asset != ASSET_RUNE_STONE_MOSS
                && prop.asset != ASSET_APPLE_TREE
                && !forageStates[item.index].active) continue;
            TreeTier tier = treeTier(prop.asset);
            uint16_t propAsset = prop.asset == ASSET_APPLE_TREE && !forageStates[item.index].active
                ? ASSET_APPLE_TREE_BARE
                : treeStates[item.index].chopped && tier != TREE_NONE
                    ? treeTierInfo[tier].stumpAsset : landscapeTreeAsset(prop.asset,prop.x,prop.y);
            if (treeStates[item.index].chopped && prop.asset == ASSET_WINDPINE)
                propAsset = ASSET_WINDPINE_STUMP;
            if (prop.asset==ASSET_GRAVEYARD_GATE_OPEN && graveyardGateClosed)
                propAsset=ASSET_GRAVEYARD_GATE_CLOSED;
            else if (treeStates[item.index].chopped && prop.asset == ASSET_SLATE_OAK)
                propAsset = ASSET_SLATE_OAK_STUMP;
            else if (!forageStates[item.index].active && prop.asset == ASSET_TIER2_RUNESTONE)
                propAsset = ASSET_TIER2_RUNESTONE_CHIPPED;
            int shake=0;
            if (gatherAnimating && gatherVisual.kind==GATHER_CHOP && gatherVisual.prop==item.index
                && !treeStates[item.index].chopped && now-gatherVisual.started>=100)
                shake=((now-gatherVisual.started)/35)%2 ? 2 : -2;
            blitWorld(propAsset, prop.x+shake, prop.y, cameraX, cameraY);
            if (fallAnimating && treeFallVisual.prop==item.index) {
                float t=(now-treeFallVisual.started)/(float)TREE_FALL_VISUAL_MS;
                blitWorldTransformed(landscapeTreeAsset(prop.asset,prop.x,prop.y),prop.x,prop.y,cameraX,cameraY,treeFallVisual.side*t*t*1.35f,1);
            }
            if (prop.asset == ASSET_CAMPFIRE_COLD && prop.x == (int)CAMPFIRE_X
                && prop.y == (int)CAMPFIRE_Y && campfireVisualGlow(now)) {
                drawLitFlame(prop.x, prop.y, cameraX, cameraY, now);
            }
        } else if (item.kind == DRAW_BANK) {
            bool open = item.index == activeBankChest && !timeReached(now, bankChestOpenUntil);
            blitWorld(open ? ASSET_BANK_CHEST_OPEN : ASSET_BANK_CHEST_CLOSED,
                      bankChests[item.index].x, bankChests[item.index].y, cameraX, cameraY);
        } else if (item.kind == DRAW_CRAFTING) {
            blitWorld(ASSET_CRAFTING_STATION, craftingStation.x, craftingStation.y, cameraX, cameraY);
            if (!timeReached(now, craftingUntil)) {
                int sx = craftingStation.x - cameraX;
                int sy = craftingStation.y - cameraY - 28;
                frame.fillCircle(sx, sy, 2, 0xfde9);
                frame.drawPixel(sx - 4, sy + 3, 0x67ff);
                frame.drawPixel(sx + 4, sy + 2, 0x67ff);
            }
        } else if (item.kind == DRAW_CAVE_ENTRY) {
            blitWorld(ASSET_CAVE_ENTRANCE,CAVE_DOOR_X,CAVE_DOOR_Y,cameraX,cameraY);
        } else if (item.kind == DRAW_ITEM) {
            const GroundItem &ground = groundItems[item.index];
            blitWorld(itemAssets[ground.type], (int)ground.x, (int)ground.y, cameraX, cameraY);
        } else if (item.kind == DRAW_WIZARD) {
            blitWorld(ASSET_WIZARD_STOREFRONT, worldProps[item.index].x, worldProps[item.index].y+8, cameraX, cameraY);
            drawTreeWizard(worldProps[item.index].x-cameraX, worldProps[item.index].y-cameraY, now);
        } else if (item.kind == DRAW_DISCOVERY) {
            blitWorld(ASSET_SHOP_CRATE, loggingCamp.cacheX, loggingCamp.cacheY, cameraX, cameraY);
            int x = loggingCamp.cacheX-cameraX, y = loggingCamp.cacheY-cameraY;
            bool claimed = progress.discoveryFlags & DEADFALL_CLAIMED;
            frame.drawFastHLine(x-5, y-8, 10, claimed ? 0x10c3 : 0xc4c9);
            if (!claimed) frame.fillRect(x-1,y-9,2,3,0xfde9);
            else frame.drawRect(x-5,y-14,10,4,0x8b65);
            if ((progress.discoveryFlags & DEADFALL_CLEARED) && !claimed && (now/500)%2)
                frame.drawPixel(x+7,y-18,0xfde9);
        } else if(item.kind==DRAW_KEEPER) {
            blitWorld(ASSET_GRAVEYARD_KEEPER,graveyardKeeperX(),graveyardKeeperY(),cameraX,cameraY);
        } else if(item.kind==DRAW_SETTLEMENT_NPC) {
            drawSettlementNpc(item.index,cameraX,cameraY,false);
        } else if(item.kind==DRAW_RESIDENT) {
            const MossgateResident &resident = mossgateResidents[item.index];
            const MossgateResidentRuntime &state = mossgateResidentRuntime[item.index];
            int x = state.initialized ? (int)state.x : resident.x;
            int y = state.initialized ? (int)state.y : resident.y;
            uint8_t actorDirection = state.initialized ? state.direction : resident.direction;
            const uint16_t art[3][4] = {
                {ASSET_TOWN_RESIDENT_0_NORTH, ASSET_TOWN_RESIDENT_0_EAST, ASSET_TOWN_RESIDENT_0_SOUTH, ASSET_TOWN_RESIDENT_0_WEST},
                {ASSET_TOWN_RESIDENT_1_NORTH, ASSET_TOWN_RESIDENT_1_EAST, ASSET_TOWN_RESIDENT_1_SOUTH, ASSET_TOWN_RESIDENT_1_WEST},
                {ASSET_TOWN_RESIDENT_2_NORTH, ASSET_TOWN_RESIDENT_2_EAST, ASSET_TOWN_RESIDENT_2_SOUTH, ASSET_TOWN_RESIDENT_2_WEST}
            };
            int bob = state.walking ? (now / 220) % 2 : 0;
            blitWorld(art[item.index][actorDirection], x, y-bob, cameraX, cameraY);
        } else if (item.kind == DRAW_RAT) {
            const Rat &rat = rats[item.index];
            if (rat.isChicken && rat.direction == 1)
                blitWorldMirrored(ratAssets[item.index], (int)rat.x, (int)rat.y, cameraX, cameraY);
            else blitWorld(ratAssets[item.index], (int)rat.x, (int)rat.y, cameraX, cameraY,
                           rat.enemyDefinition==ENEMY_BONE_STALKER ? stalkerEnemyPalette : rat.isRuneKeeper ? runeEnemyPalette : rat.isHumanoid ? darkEnemyPalette : swappedPalette);
            if (rat.isCampWarden) {
                uint8_t pose = rat.biteAt != 0 && now-rat.biteAt >= 100 && now-rat.biteAt < 240;
                blitWorld(clothChestOverlayAssetIds[0][rat.direction][pose], rat.x, rat.y, cameraX, cameraY);
                drawHeldEquipment(ASSET_EQUIP_AXE_WOOD, heroMainHand[pose][rat.direction],
                                  heroWeaponMirror[rat.direction], rat.x, rat.y, cameraX, cameraY);
            }
            int barWidth = rat.isBoss ? 36 : 24;
            int barX = (int)rat.x - cameraX - barWidth / 2;
            int barY = (int)rat.y - cameraY - (rat.isBoss ? 47 : 30);
            if (rat.engaged || rat.hp < enemyMaxHp(rat)) {
                drawBar(barX, barY, barWidth, rat.hp, enemyMaxHp(rat),
                        rat.isBoss ? 0xfbe0 : 0xf800);
            }
        } else {
            if (item.index == activeHero) {
                int restSink = calmCampPose(now) ? 3 : 0;
                drawPlayer(heroAsset, (int)px, (int)py - heroBob + restSink,
                           cameraX, cameraY, now);
            } else {
                drawRosterVisitor(cameraX, cameraY);
            }
        }
    }

    drawToadTongues(now,cameraX,cameraY);
    drawOutdoorLanterns(cameraX,cameraY,now);
    drawSpellEffects(now, cameraX, cameraY);
    int heroX = (int)px - cameraX;
    int heroY = (int)py - cameraY - 12;
    drawArrowEffects(millis(), cameraX, cameraY);
    if (playerEffect && effectStyle != STYLE_RANGED && !wieldingSpear(progress) && rats[effectRat].alive) {
        uint16_t effectColor = effectStyle == STYLE_MAGIC ? 0x07ff
            : effectStyle == STYLE_RANGED ? 0xffe0 : 0xffff;
        frame.drawLine(heroX, heroY, (int)rats[effectRat].x - cameraX, (int)rats[effectRat].y - cameraY - 8,
                       effectColor);
    }
    if (runestoneImpactActive(now, runestoneBlastUntil)) {
        int x = (int)runestoneBlastX-cameraX, y = (int)runestoneBlastY-cameraY;
        frame.drawFastHLine(x-3, y, 7, 0x07ff);
        frame.drawLine(x, y-3, x, y+3, 0xffff);
    }
    if (ratEffect) frame.fillCircle(heroX, heroY, 3, 0xf800);

    } else {
        drawGoblinHut(heroAsset, heroBob, now);
    }

    if (!insideShop && !insideTownBank) drawActionEffects(millis(),cameraX,cameraY);
    applyAmbientLightToFrame(cameraX,cameraY,now);
    if(inMossgateSanctuary(px,py) && !timeReached(now,mossgateArrivalUntil)) {
        frame.fillRect(7,27,121,28,0x10c3);frame.drawRect(7,27,121,28,0xc4c9);
        frame.setTextColor(0xfde9);frame.setCursor(42,31);frame.print("MOSSGATE");
        frame.setTextColor(0xddd5);frame.setCursor(10,43);frame.print("A light in the woods");
    }
    uint8_t maximumHp = maxPlayerHp();
    uint32_t displayedXp = preferredSkill == PREFER_WOODCUTTING ? progress.woodcutXp
        : preferredSkill == PREFER_FORAGING ? progress.foragingXp
        : progress.skillXp[preferredCombatSkill(preferredSkill)];
    uint8_t styleLevel = levelForXp(displayedXp);
    frame.fillRect(0, 0, SCREEN_W, HUD_H, 0x10c3);
    frame.setTextColor(0xffff);
    frame.setCursor(2, 3);
    frame.printf("HP %u/%u", progress.hp, maximumHp);
    frame.setTextColor(0xfde9);
#ifdef CARDPUTER_HOLLOWROAD
    frame.setCursor(80, 3);
#else
    frame.setCursor(56, 3);
#endif
    if (progress.gold >= 1000) frame.printf("%luk", (unsigned long)(progress.gold / 1000));
    else frame.printf("%luG", (unsigned long)progress.gold);
    frame.setTextColor(0xcdd2);
#ifdef CARDPUTER_HOLLOWROAD
    frame.setCursor(108, 3);
    frame.printf("%s%s %c%u", manualControl ? "*" : "", heroes[activeHero].name,
                 preferredSkillNames[preferredSkill][0], styleLevel);
    drawBar(2, 14, 64, progress.hp, maximumHp, 0x07e0);
#else
    frame.setCursor(84, 3);
    frame.printf("%.5s %u", preferredSkillNames[preferredSkill], styleLevel);
    drawBar(2, 14, 50, progress.hp, maximumHp, 0x07e0);
#endif
    uint32_t xpFloor = xpTable[styleLevel];
    uint32_t xpCeiling = styleLevel >= 99 ? xpFloor + 1 : xpTable[styleLevel + 1];
#ifdef CARDPUTER_HOLLOWROAD
    drawBar(146, 14, 92, std::min(displayedXp, xpCeiling) - xpFloor, xpCeiling - xpFloor,
#else
    drawBar(84, 14, 49, std::min(displayedXp, xpCeiling) - xpFloor, xpCeiling - xpFloor,
#endif
            progress.style == STYLE_MAGIC ? 0x07ff : 0xffe0);

    blitWorld(nightPhaseAssets[dayNightState(progress.worldTimeMs).phase],SCREEN_W/2,16,0,0);

    int barTop = SCREEN_H;
    if (insideShop) drawHutStatus();
#ifdef CARDPUTER_HOLLOWROAD
    if(!messageVisible && !menu && !confirmRetire && !insideShop) {
        const char *hint=manualInnRest?"Resting at inn. Del: cancel":manualInteractionPrompt();
        if(hint) {
            frame.fillRect(0,SCREEN_H-11,SCREEN_W,11,0x10c3);
            frame.setTextColor(0xddd5);frame.setCursor(3,SCREEN_H-9);frame.print(hint);
        }
    }
#endif

    if (messageVisible) {
        int lines = 1;
        for (const char *c = message; *c; c++) lines += *c == '\n';
        int boxHeight = lines * 9 + 6;
        int boxTop = barTop - boxHeight - 2;
        frame.fillRect(0, boxTop, SCREEN_W, boxHeight, 0x10c3);
        frame.drawFastHLine(0, boxTop, SCREEN_W, 0x6b69);
        frame.setTextColor(0xddd5);
        int lineY = boxTop + 4;
        const char *start = message;
        while (true) {
            const char *end = strchr(start, '\n');
            int length = end ? end - start : strlen(start);
            frame.setCursor(3, lineY);
            frame.printf("%.*s", length, start);
            if (!end) break;
            start = end + 1;
            lineY += 9;
        }
    }

    if (menu) {
#ifdef CARDPUTER_HOLLOWROAD
        int top = 23;
        int height = 87;
#else
        int top = 36;
        int height = menuItemCount * 12 + 34;
#endif
        frame.fillRect(5, top, SCREEN_W - 10, height, 0x10c3);
        frame.drawRect(5, top, SCREEN_W - 10, height, 0x6b69);
        frame.setTextColor(0xcdd2);
        frame.setCursor(11, top + 5);
#ifdef CARDPUTER_HOLLOWROAD
        frame.printf("FIELD CONTROLS  V: %s", textOnlyMode ? "Text" : "Graphics");
#else
        frame.print("FIELD CONTROLS");
#endif
        for (uint8_t i = 0; i < menuItemCount; i++) {
            frame.setTextColor(i == selection ? 0xfde9 : 0xbdd3);
#ifdef CARDPUTER_HOLLOWROAD
            frame.setCursor(i < 5 ? 11 : 124, top + 18 + (i % 5) * 11);
#else
            frame.setCursor(11, top + 18 + i * 12);
#endif
            char marker = i == selection ? '>' : ' ';
            if (i == 1) frame.printf("%c%s: %.11s", marker, menuItems[i], preferredSkillNames[preferredSkill]);
            else if (i == 3) {
#ifdef CARDPUTER_HOLLOWROAD
                frame.printf("%cControl: %s", marker, manualControl ? "Manual" : "Auto");
#else
                frame.printf("%c%s: %s", marker, menuItems[i], tiltEnabled ? "On" : "Off");
#endif
            }
#ifdef CARDPUTER_HOLLOWROAD
            else if (i == 7) frame.printf("%cSkills & gear", marker);
            else if (i == 4) frame.printf("%cHero: %.10s", marker, heroes[activeHero].name);
#endif
#ifndef CARDPUTER_HOLLOWROAD
            else if (i == 4) frame.printf("%cSwitch hero: %s", marker, heroes[activeHero].name);
#endif
            else if (i == 5) frame.printf("%cSpeed: %ux", marker, testSpeed);
            else if (i == 6) frame.printf("%cLight: %s", marker,
                brightness == 70 ? "Low" : brightness == 220 ? "High" : "Medium");
            else frame.printf("%c%s", marker, menuItems[i]);
        }
        frame.setTextColor(0x8c71);
        frame.setCursor(11, top + height - 11);
    #ifdef CARDPUTER_HOLLOWROAD
        frame.print("Arrows select Enter/E use Del back");
    #else
        frame.print("A next  B select");
    #endif
    }

    if (confirmRetire) {
    #ifdef CARDPUTER_HOLLOWROAD
        int confirmTop = (SCREEN_H - 90) / 2;
    #else
        int confirmTop = 82;
    #endif
#ifdef CARDPUTER_HOLLOWROAD
        constexpr int confirmHeight=90;
#else
        constexpr int confirmHeight=72;
#endif
        frame.fillRect(12, confirmTop, SCREEN_W - 24, confirmHeight, 0x10c3);
        frame.drawRect(12, confirmTop, SCREEN_W - 24, confirmHeight, 0xf800);
        frame.setTextColor(0xffdf);
        frame.setCursor(23, confirmTop + 9);
        frame.print("RETIRE HERO?");
        frame.setTextColor(0xddd5);
        frame.setCursor(20, confirmTop + 26);
        frame.print("Progress and bank reset.");
        frame.setCursor(20, confirmTop + 36);
        frame.print("Soulbound gear stays.");
        frame.setCursor(20, confirmTop + 50);
    #ifdef CARDPUTER_HOLLOWROAD
        frame.setTextColor(retireConfirmSelected?0xbdd3:0xfde9);
        frame.setCursor(23,confirmTop+56);frame.print(retireConfirmSelected?"  Cancel":"> Cancel");
        frame.setTextColor(retireConfirmSelected?0xf800:0xbdd3);
        frame.setCursor(135,confirmTop+56);frame.print(retireConfirmSelected?"> Retire":"  Retire");
        frame.setTextColor(0x8c71);frame.setCursor(20,confirmTop+77);
        frame.print("Arrows choose Enter OK Del back");
    #else
        frame.print("A cancel  B confirm");
    #endif
    }

    pushGameFrame();
}

#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
uint32_t perfWindowStarted = 0, perfHeroesAt = 0;

void perfStatLog(const char *name, const PerfStat &stat) {
    Serial.printf(" %s=%lu/%lu/%lu", name, (unsigned long)stat.count,
                  (unsigned long)(stat.count ? stat.totalUs / stat.count / 1000 : 0),
                  (unsigned long)(stat.maxUs / 1000));
}

// Line format: name=count/avg_ms/max_ms; nav uses the same shape.
void perfReport(uint32_t wallNow) {
    if (wallNow - perfWindowStarted < 5000) return;
    uint32_t window = wallNow - perfWindowStarted;
    Serial.printf("P t=%lu win=%lu spd=%u fps=%.1f view=%s", (unsigned long)wallNow, (unsigned long)window,
                  testSpeed, perf.tick.count * 1000.0f / window, textOnlyMode ? "text" : "graphics");
    perfStatLog("tick", perf.tick); perfStatLog("upd", perf.update);
    perfStatLog("bg", perf.background); perfStatLog("render", perf.render);
    perfStatLog("push", perf.push); perfStatLog("save", perf.save);
    perfStatLog("roster", perf.roster); perfStatLog("bank", perf.bank);
    perfStatLog("chunkW", perf.chunkWrite); perfStatLog("chunkR", perf.chunkRead);
    perfStatLog("death", perf.death);
    Serial.printf(" navInit=%lu/%lu/%lu navBuild=%lu/%lu/%lu heap=%lu min=%lu big=%lu\n",
        (unsigned long)navInitPerf.count,
        (unsigned long)(navInitPerf.count ? navInitPerf.totalUs / navInitPerf.count / 1000 : 0),
        (unsigned long)(navInitPerf.maxUs / 1000), (unsigned long)navBuildPerf.count,
        (unsigned long)(navBuildPerf.count ? navBuildPerf.totalUs / navBuildPerf.count / 1000 : 0),
        (unsigned long)(navBuildPerf.maxUs / 1000), (unsigned long)ESP.getFreeHeap(),
        (unsigned long)ESP.getMinFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());
    perf = {};
    navInitPerf = {};
    navBuildPerf = {};
    perfWindowStarted = wallNow;
    if (wallNow - perfHeroesAt < 30000) return;
    perfHeroesAt = wallNow;
    captureHero(heroes[activeHero]);
    for (uint8_t index = 0; index < HERO_COUNT; ++index) {
        const HeroRuntime &hero = heroes[index];
        uint32_t xp = hero.progress.woodcutXp + hero.progress.foragingXp;
        for (uint32_t skillXp : hero.progress.skillXp) xp += skillXp;
        Serial.printf("H t=%lu i=%u name=%s ctl=%u alive=%u life=%lu chunk=%d,%d x=%d y=%d "
                      "hp=%u gold=%lu xp=%lu pref=%s room=%s%s%s seek=%s%s%s%s\n",
            (unsigned long)wallNow, index, hero.name, index == activeHero, hero.alive,
            (unsigned long)hero.lives, hero.progress.chunkX, hero.progress.chunkY,
            (int)hero.x, (int)hero.y, hero.progress.hp, (unsigned long)hero.progress.gold,
            (unsigned long)xp, preferredSkillNames[hero.preferred],
            hero.insideShop ? "shop" : "", hero.insideTownBank ? "bank" : "",
            hero.insideCave ? "cave" : "", hero.seekingBank ? "B" : "",
            hero.seekingShop ? "S" : "", hero.seekingCave ? "C" : "",
            hero.seekingCraft ? "K" : "");
    }
}
#endif

void setup() {
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
    cardputerGameReady = false;
    randomSeed(esp_random());
    telemetryEnabled = false;
#else
    auto config = M5.config();
    config.fallback_board = m5::board_t::board_Cardputer;
    M5.begin(config);
    Serial.begin(115200);
    randomSeed(esp_random());
    M5.Display.setRotation(0);
    M5.Display.setBrightness(brightness);
    M5.Display.fillScreen(0x10c3);
    M5.Display.setTextColor(0xddd5);
    M5.Display.setCursor(10, 100);
    M5.Display.print("HOLLOW ROAD");
    M5.Display.setCursor(10, 116);
    M5.Display.print("Mapping the woods...");

    frame.setColorDepth(16);
    if (!frame.createSprite(SCREEN_W, SCREEN_H)) {
        M5.Display.setCursor(10, 140);
        M5.Display.print("Buffer allocation failed");
        while (true) delay(1000);
    }
    frame.setTextSize(1);
    frame.setTextWrap(false);
    pixels = static_cast<uint16_t *>(frame.getBuffer());
    pixelStride = frame.bufferLength() / (SCREEN_H * sizeof(uint16_t));
#endif
    for (uint8_t i = 0; i < 64; i++) {
        // The canvas stores RGB565 big-endian, matching the SPI transfer order.
        swappedPalette[i] = (uint16_t)((worldPalette[i] >> 8) | (worldPalette[i] << 8));
        darkEnemyPalette[i] = swappedPalette[i];
        runeEnemyPalette[i] = swappedPalette[i];
        // Pale, cold bones distinguish the faster skeleton using the shared art.
        uint16_t c=worldPalette[i];
        int red=c>>11,green=(c>>5)&63,blue=c&31;
        if(red>8 || green>16) {red=(red+20)/2;green=(green+50)/2;blue=(blue+31)/2;}
        c=(red<<11)|(green<<5)|blue;
        stalkerEnemyPalette[i]=(c>>8)|(c<<8);
    }
    // Dark humanoid shadow palette: dark hood, deep blood-crimson cloak, glowing eyes
    darkEnemyPalette[59] = swappedPalette[31]; // hood main -> dark charcoal
    darkEnemyPalette[60] = swappedPalette[31]; // hood light -> dark charcoal
    darkEnemyPalette[58] = swappedPalette[36]; // hood shadow -> deep shadow
    darkEnemyPalette[48] = swappedPalette[47]; // cloak highlight -> crimson
    darkEnemyPalette[47] = swappedPalette[46]; // cloak mid -> dark blood red
    darkEnemyPalette[46] = swappedPalette[49]; // cloak deep -> deep wine red
    darkEnemyPalette[49] = swappedPalette[30]; // cloak shadow -> dark shadow red
    darkEnemyPalette[13] = swappedPalette[30];
    darkEnemyPalette[14] = swappedPalette[31];
    darkEnemyPalette[15] = swappedPalette[36];
    darkEnemyPalette[16] = swappedPalette[31];
    darkEnemyPalette[21] = swappedPalette[30];
    darkEnemyPalette[22] = swappedPalette[30];
    darkEnemyPalette[23] = swappedPalette[31];
    darkEnemyPalette[24] = swappedPalette[36];
    darkEnemyPalette[28] = swappedPalette[36];
    darkEnemyPalette[43] = swappedPalette[30];
    darkEnemyPalette[44] = swappedPalette[31];
    darkEnemyPalette[45] = swappedPalette[31];
    darkEnemyPalette[1]  = swappedPalette[47]; // face opening -> glowing crimson eye
    darkEnemyPalette[53] = swappedPalette[30];
    darkEnemyPalette[54] = swappedPalette[49];
    darkEnemyPalette[55] = swappedPalette[46];
    darkEnemyPalette[56] = swappedPalette[47];
    darkEnemyPalette[57] = swappedPalette[48];
    darkEnemyPalette[62] = swappedPalette[30];
    darkEnemyPalette[63] = swappedPalette[46];
    // Rune keeper: the same readable humanoid silhouette with teal rune light.
    runeEnemyPalette[48] = swappedPalette[56];
    runeEnemyPalette[47] = swappedPalette[55];
    runeEnemyPalette[46] = swappedPalette[54];
    runeEnemyPalette[49] = swappedPalette[53];
    runeEnemyPalette[1] = swappedPalette[56];

    buildXpTable();
    if (!storage.begin("idleatom", false)) {
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
        hollowRoadDetachFrame();
        return;
#else
        while (true) delay(1000);
#endif
    }
#ifdef HOLLOWROAD_FRESH_START_ID
    bool requestedFreshStart = storage.getUInt("freshstart", 0) != HOLLOWROAD_FRESH_START_ID;
    if (requestedFreshStart) {
        for (const char *path : {"/hollowroad/deathloot_0.bin", "/hollowroad/deathloot_1.bin"}) {
            if (SD.exists(path) && !SD.remove(path)) {
                Serial.printf("[game] fresh start could not remove %s\n", path);
                return;
            }
        }
        if (!clearCharacterPreferences()) {
            Serial.printf("[game] fresh start character reset incomplete\n");
            return;
        }
    }
#endif
    bool accountLoaded = loadAccountProgress();
    bool rosterExists = storage.getUInt("generation", 0) == CHARACTER_GENERATION && validHeroRosterExists();
    loadDeathLootSites();
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
    if (!accountLoaded) Serial.printf("[game] resetting incompatible account data\n");
#else
    (void)accountLoaded;
#endif
    bool newCharacter = !rosterExists && storage.getUInt("generation", 0) != CHARACTER_GENERATION;
    if (newCharacter) {
        if (!clearCharacterPreferences()) {
            Serial.printf("[game] character reset incomplete\n");
        }
    }
    resetProgress();
    bool legacyProgressLoaded = !newCharacter && loadProgress();
    bool restored = rosterExists || legacyProgressLoaded;
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
    if (!newCharacter && !restored) {
        Serial.printf("[game] resetting incompatible character data\n");
        clearCharacterPreferences();
        resetProgress();
        newCharacter = true;
    }
#endif
    if (rosterExists && !legacyProgressLoaded) resetProgress();
    // Older Deadfall rewards become account unlocks without changing v12's layout.
    if ((progress.discoveryFlags & DEADFALL_CLAIMED) || progress.axeTier == 2)
        accountProgress.unlocks |= ACCOUNT_FOREMAN_AXE;
    if (hasForemanAxe() && progress.axeTier != 3) progress.axeTier = 2;
    bool bankLoaded = loadBank();
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
    if (!bankLoaded) Serial.printf("[game] using fresh bank data\n");
#else
    (void)bankLoaded;
#endif
    if (!initializeHeroRoster(newCharacter, gameClock)) {
        Serial.printf("[game] hero roster save failed\n");
        return;
    }
    saveAccountProgress();
    px = progress.x;
    py = progress.y;
    selectSurfaceWorldMap(progress.chunkX, progress.chunkY);
    if (!insideShop && !insideCave && !insideTownBank) recoverSurfacePosition(px, py);
    activeBankChest = 0;
    navInit(nav);

    gameClock = millis();
    uint32_t now = gameMillis();
    challengeDrive.threshold = (uint8_t)random(8, 13);
    challengeDrive.nextDecisionAt = now + 2 * 60 * 1000;
    challengeDrive.journey = challengeJourneyForLoadedChunk(progress.chunkX, progress.chunkY);
    if (challengeDrive.journey != CHALLENGE_IDLE) {
        challengeDrive.exploreUntil = now + 2 * 60 * 1000;
    }
    for (auto &mushroom : caveMushrooms) mushroom.active = true;
    for (auto &node : caveFlint) node.active = true;
    for (uint16_t i=0;i<WORLD_PROP_COUNT;i++)
        forageStates[i].active=isForageProp(worldProps[i].asset)||isRunestoneProp(worldProps[i].asset);
    for (uint8_t i = 0; i < ENCOUNTER_COUNT; i++) spawnRat(i, now);
    for (uint8_t slot = 0; slot < CHICKEN_COUNT; slot++) spawnChicken(slot, now);
    materializeDeathLootSites();
    lastRegenAt = now;
    lastSaveAt = now;
    lastTick = now;
    suggestionUntil = now;
    nextActivityReviewAt = now + ACTIVITY_REVIEW_MS;
    if (newCharacter) {
        saveProgress(now);
        saveBank();
        storage.putUInt("generation", CHARACTER_GENERATION);
        telemetryRecord("new_character", "\"generation\":%lu,\"all_skills_level\":1,\"hp\":%u,\"bank_empty\":true",
                (unsigned long)CHARACTER_GENERATION, progress.hp);
    }
#ifdef HOLLOWROAD_FRESH_START_ID
    if (requestedFreshStart) {
        snprintf(heroes[0].name, sizeof(heroes[0].name), "Richter");
        if (!saveHeroRoster() || !saveHeroBanks()
            || storage.putUInt("freshstart", HOLLOWROAD_FRESH_START_ID) != sizeof(uint32_t)) {
            Serial.printf("[game] fresh start save failed\n");
            return;
        }
        Serial.printf("[game] fresh start saved: active=Richter heroes=%u banks=empty deathloot=empty\n", HERO_COUNT);
    }
#endif
    tell(restored ? "Welcome back.\nProgress restored." : "A new life begins.\nAll skills level 1.");
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
#ifdef HOLLOWROAD_SD_ART
    // Diagnose deployment even when the text dashboard never requests sprites.
    if(openEquipmentPack())Serial.printf("SD_ART header_ok bytes=%lu signature=%lu\n",
        (unsigned long)EQUIPMENT_PACK_BYTES,(unsigned long)EQUIPMENT_PACK_SIGNATURE);
#endif
    cardputerGameReady = true;
    perfWindowStarted = millis();
    Serial.printf("B t=%lu hollowroad ready heroes=%u active=%s roster=%u legacy=%u restored=%u heap=%lu\n",
                  (unsigned long)millis(), HERO_COUNT, heroes[activeHero].name, rosterExists,
                  legacyProgressLoaded, restored, (unsigned long)ESP.getFreeHeap());
    for (uint8_t index = 0; index < HERO_COUNT; ++index) {
        const HeroRuntime &hero = heroes[index];
        Serial.printf("R t=%lu i=%u name=%s life=%lu attack=%u strength=%u defence=%u ranged=%u magic=%u hp=%u hp_level=%u wood=%u forage=%u\n",
                      (unsigned long)millis(), index, hero.name, (unsigned long)hero.lives,
                      levelForXp(hero.progress.skillXp[SKILL_ATTACK]),
                      levelForXp(hero.progress.skillXp[SKILL_STRENGTH]),
                      levelForXp(hero.progress.skillXp[SKILL_DEFENCE]),
                      levelForXp(hero.progress.skillXp[SKILL_RANGED]),
                      levelForXp(hero.progress.skillXp[SKILL_MAGIC]), hero.progress.hp,
                      levelForXp(hero.progress.skillXp[SKILL_HITPOINTS]),
                      levelForXp(hero.progress.woodcutXp), levelForXp(hero.progress.foragingXp));
    }
#endif
}

#include "hero_voice_runtime.h"

void loop() {
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
    if (!cardputerGameReady) return;
#else
    M5.update();
#endif
    telemetryFlush();
    uint32_t wallNow = millis();
#if !defined(CARDPUTER_HOLLOWROAD) || defined(IDLEATOM_SIMULATOR)
    handleButtons(gameMillis());
#endif

    if (wallNow - lastTick < 33) {
        delay(1);
        return;
    }
    uint32_t elapsed = wallNow - lastTick;
    float deltaTime = fminf(elapsed / 1000.0f, 0.08f);
    lastTick = wallNow;
    uint32_t tickStarted = PERF_NOW();
    uint32_t navBuildsBefore = navBuildPerf.count, navInitsBefore = navInitPerf.count;


    float manualX, manualY;
    readManualInput(deltaTime, manualX, manualY);
    for (uint8_t step = 0; step < testSpeed; step++) {
        gameClock += elapsed;
        if(progress.worldTimeMs+elapsed>=DAY_CYCLE_MS)resetKeeperDemand();
        progress.worldTimeMs = (progress.worldTimeMs + elapsed) % DAY_CYCLE_MS;
        wakeMossgateInnSleepers();
        saveDirty = true;
        uint32_t now = gameMillis();
        updateGraveyard(now);
        if (bankOpen) {
            if (automaticBanking && now - bankOpenedAt >= 2200) closeBank();
        } else {
            updateActivityPreference(now);
            updateTorchHands();
            if(insideTownBank)updateTownBank(now,deltaTime,manualX,manualY);
            else if (insideShop) updateShop(now, deltaTime, manualX, manualY);
            else if (insideCave) {
                updateCaveHero(now, deltaTime, manualX, manualY);
                // Cave combat drops need the same pickup/expiry lifecycle as surface loot.
                if(insideCave)collectItems(now);
            }
            else {
                updateHero(deltaTime, manualX, manualY);
                updateMossgateResidents(now, deltaTime);
                if (!insideShop && !insideTownBank) {
                    updateWoodcutting(now);
                    updateRunestoneMining(now);
                    updateRats(now, deltaTime);
                    updateChickens(now, deltaTime);
                    updateCombat(now);
                    collectItems(now);
                    updateOutdoorForaging(now);
                }
            }
        }
        // A bank customer stays at the counter, but the world keeps ticking.
        if (bankOpen && !insideCave && !insideShop && !insideTownBank) {
            updateRats(now, deltaTime);
            updateChickens(now, deltaTime);
            updateCombat(now);
        }
        updateAuthoredGroundItems(now);
        updateVitals(now);
    }
    handoffInnHero(gameMillis());
    uint32_t updateDone = PERF_NOW();

    updateRosterVisitor(wallNow);
    updateHeroVoice(wallNow);
    updateSettlementChatter(wallNow);
    uint32_t backgroundDone = PERF_NOW();
    uint32_t now = gameMillis();
    if ((saveDirty || saveSoon) && wallNow - lastCheckpointWallAt >= SAVE_INTERVAL_MS) saveProgress(now);
    uint32_t saveDone = PERF_NOW();
#if defined(CARDPUTER_HOLLOWROAD) && !defined(IDLEATOM_SIMULATOR)
    if (cardputerGameVisible && pixels) render(now);
    uint32_t tickDone = PERF_NOW();
    perf.update.add(updateDone - tickStarted);
    perf.render.add(tickDone - saveDone);
    perf.tick.add(tickDone - tickStarted);
    if (tickDone - tickStarted > 150000) {
        Serial.printf("S t=%lu tick=%lu upd=%lu bg=%lu save=%lu render=%lu navInit+%lu navBuild+%lu hero=%s\n",
            (unsigned long)wallNow, (unsigned long)((tickDone - tickStarted) / 1000),
            (unsigned long)((updateDone - tickStarted) / 1000),
            (unsigned long)((backgroundDone - updateDone) / 1000),
            (unsigned long)((saveDone - backgroundDone) / 1000),
            (unsigned long)((tickDone - saveDone) / 1000),
            (unsigned long)(navInitPerf.count - navInitsBefore),
            (unsigned long)(navBuildPerf.count - navBuildsBefore), heroes[activeHero].name);
    }
    perfReport(wallNow);
#else
    (void)tickStarted; (void)navBuildsBefore; (void)navInitsBefore;
    (void)updateDone; (void)backgroundDone; (void)saveDone;
    render(now);
#endif
    if (telemetryEnabled && timeReached(now, telemetrySnapshotAt)) {
        telemetrySnapshot(now);
        telemetrySnapshotAt = now + telemetrySnapshotIntervalMs();
    }
    telemetryFlush();
}
