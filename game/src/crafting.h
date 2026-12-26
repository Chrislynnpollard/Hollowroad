#pragma once

#include <stdint.h>
#include <algorithm>
#include "game_rules.h"

constexpr uint8_t CRAFTED_RUNE_TARGET = gameRules::CRAFTED_RUNE_TARGET;
constexpr uint16_t CHICKEN_HAT_FEATHERS = gameRules::CHICKEN_HAT_FEATHERS;
constexpr uint16_t CHICKEN_PANTS_FEATHERS = gameRules::CHICKEN_PANTS_FEATHERS;

inline bool canCraftBasicRunes(uint16_t runestones, uint16_t runes,
                                uint8_t target = CRAFTED_RUNE_TARGET) {
    return runes < target && runestones >= gameRules::RUNE_RUNESTONE_COST;
}

inline uint8_t craftBasicRunes(uint16_t &runestones, uint16_t &runes,
                               uint8_t target = CRAFTED_RUNE_TARGET) {
    if (!canCraftBasicRunes(runestones, runes, target)) return 0;
    uint16_t count = std::min<uint16_t>(runestones / gameRules::RUNE_RUNESTONE_COST, target - runes);
    runestones -= count * gameRules::RUNE_RUNESTONE_COST;
    runes += count;
    return (uint8_t)count;
}

inline bool craftChickenHat(uint32_t &feathers, uint32_t &equipped) {
    if (equipped || feathers < CHICKEN_HAT_FEATHERS) return false;
    feathers -= CHICKEN_HAT_FEATHERS; equipped = 1; return true;
}

inline bool craftChickenPants(uint32_t &feathers, uint32_t &equipped) {
    if (equipped || feathers < CHICKEN_PANTS_FEATHERS) return false;
    feathers -= CHICKEN_PANTS_FEATHERS; equipped = 1; return true;
}
