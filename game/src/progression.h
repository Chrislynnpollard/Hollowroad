#pragma once

#include <stdint.h>
#include <math.h>
#include "game_rules.h"

inline void buildSkillXpTable(uint32_t (&table)[100]) {
    uint32_t total = 0;
    table[0] = table[1] = 0;
    for (uint8_t level = 1; level < 99; level++) {
        total += (uint32_t)floorf((level * gameRules::XP_LINEAR_FACTOR
            + gameRules::XP_EXP_FACTOR * powf(gameRules::XP_EXP_BASE,
                level / gameRules::XP_EXP_LEVEL_DIVISOR)) / gameRules::XP_STEP_DIVISOR);
        table[level + 1] = total;
    }
}

inline uint8_t skillLevelForXp(uint32_t xp, const uint32_t (&table)[100]) {
    uint8_t level = 1;
    while (level < 99 && xp >= table[level + 1]) level++;
    return level;
}