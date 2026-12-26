#pragma once
#include <stdint.h>
#include "game_rules.h"

constexpr uint8_t RARE_WEAPON_DROP_PERCENT = gameRules::RARE_WEAPON_DROP_PERCENT;
constexpr uint8_t RARE_WEAPON_POWER = gameRules::RARE_WEAPON_POWER;

inline bool rareWeaponDrops(uint8_t percentileRoll) {
    return percentileRoll < RARE_WEAPON_DROP_PERCENT;
}

// Northwest, northeast, southwest, southeast.
inline uint8_t rareWeaponCornerIndex(int16_t chunkX, int16_t chunkY) {
    if ((chunkX != -1 && chunkX != 1) || (chunkY != -1 && chunkY != 1)) return 0xff;
    return (chunkY > 0 ? 2 : 0) + (chunkX > 0 ? 1 : 0);
}
