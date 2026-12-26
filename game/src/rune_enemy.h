#pragma once
#include <stdint.h>

constexpr uint8_t RUNE_KEEPER_APPEAR_PERCENT = 20;

inline bool runeKeeperAppears(uint8_t percentileRoll) {
    return percentileRoll < RUNE_KEEPER_APPEAR_PERCENT;
}
