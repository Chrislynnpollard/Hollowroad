#include "progression.h"
#include "activity.h"
#include "crafting.h"
#include <stdio.h>

int main() {
    uint32_t table[100];
    buildSkillXpTable(table);
    printf("{\"levels\":[");
    for (uint8_t level = 1; level <= 99; level++) {
        if (level > 1 && table[level] <= table[level-1]) return 1;
        if (table[level] > 200000000) return 1;
        printf("%s{\"level\":%u,\"total_xp\":%lu,\"next_level_xp\":%lu,\"max_hp\":%u}",
               level > 1 ? "," : "", level, (unsigned long)table[level],
               (unsigned long)(level < 99 ? table[level+1]-table[level] : 0), maximumHitpoints(level));
    }
    uint32_t feathers = CHICKEN_HAT_FEATHERS, hat = 0;
    if (!craftChickenHat(feathers, hat) || feathers != 0 || hat != 1) return 1;
    feathers = CHICKEN_PANTS_FEATHERS;
    uint32_t pants = 0;
    if (!craftChickenPants(feathers, pants) || feathers != 0 || pants != 1) return 1;
    uint16_t stones = gameRules::RUNE_RUNESTONE_COST, runes = 0;
    if (craftBasicRunes(stones, runes, 1) != 1 || stones != 0 || runes != 1) return 1;
    printf("],\"recipes\":[");
    printf("{\"recipe\":\"Chicken Hat\",\"material\":\"Feathers\",\"cost\":%u,\"output\":%lu,\"xp\":%u,\"duration_ms\":%lu},",
           CHICKEN_HAT_FEATHERS, (unsigned long)hat, gameRules::CHICKEN_HAT_XP,
           (unsigned long)gameRules::CRAFT_DURATION_MS);
    printf("{\"recipe\":\"Chicken Pants\",\"material\":\"Feathers\",\"cost\":%u,\"output\":%lu,\"xp\":%u,\"duration_ms\":%lu},",
           CHICKEN_PANTS_FEATHERS, (unsigned long)pants, gameRules::CHICKEN_PANTS_XP,
           (unsigned long)gameRules::CRAFT_DURATION_MS);
    printf("{\"recipe\":\"Basic Rune\",\"material\":\"Runestones\",\"cost\":%u,\"output\":%u,\"xp\":%u,\"duration_ms\":%lu}]}",
           gameRules::RUNE_RUNESTONE_COST, runes, gameRules::RUNE_CRAFT_XP,
           (unsigned long)gameRules::CRAFT_DURATION_MS);
    return 0;
}