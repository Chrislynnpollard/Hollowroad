#pragma once

#include <algorithm>
#include <cstdint>
#include "game_rules.h"

enum DayPhase : uint8_t {
    DAY_PHASE_DAY,
    DAY_PHASE_DUSK,
    DAY_PHASE_NIGHT,
    DAY_PHASE_DAWN,
};

struct DayNightState {
    DayPhase phase;
    uint8_t illumination;
    uint32_t phaseRemainingMs;
};

constexpr uint32_t DAY_PHASE_DAY_MS = gameRules::DAY_PHASE_DAY_MS;
constexpr uint32_t DAY_PHASE_DUSK_MS = gameRules::DAY_PHASE_DUSK_MS;
constexpr uint32_t DAY_PHASE_NIGHT_MS = gameRules::DAY_PHASE_NIGHT_MS;
constexpr uint32_t DAY_PHASE_DAWN_MS = gameRules::DAY_PHASE_DAWN_MS;
constexpr uint32_t DAY_CYCLE_MS = DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS
    + DAY_PHASE_NIGHT_MS + DAY_PHASE_DAWN_MS;
constexpr uint8_t DAYLIGHT_LEVEL = 255;
constexpr uint8_t NIGHT_LIGHT_LEVEL = gameRules::NIGHT_LIGHT_LEVEL;
constexpr uint8_t NIGHT_SHELTER_LIGHT_LEVEL = gameRules::NIGHT_SHELTER_LIGHT_LEVEL;

inline DayNightState dayNightState(uint32_t worldTimeMs) {
    uint32_t time = worldTimeMs % DAY_CYCLE_MS;
    if (time < DAY_PHASE_DAY_MS) {
        return {DAY_PHASE_DAY, DAYLIGHT_LEVEL, DAY_PHASE_DAY_MS - time};
    }
    time -= DAY_PHASE_DAY_MS;
    if (time < DAY_PHASE_DUSK_MS) {
        uint32_t fade = (DAYLIGHT_LEVEL - NIGHT_LIGHT_LEVEL) * time / DAY_PHASE_DUSK_MS;
        return {DAY_PHASE_DUSK, (uint8_t)(DAYLIGHT_LEVEL - fade), DAY_PHASE_DUSK_MS - time};
    }
    time -= DAY_PHASE_DUSK_MS;
    if (time < DAY_PHASE_NIGHT_MS) {
        return {DAY_PHASE_NIGHT, NIGHT_LIGHT_LEVEL, DAY_PHASE_NIGHT_MS - time};
    }
    time -= DAY_PHASE_NIGHT_MS;
    uint32_t fade = (DAYLIGHT_LEVEL - NIGHT_LIGHT_LEVEL) * time / DAY_PHASE_DAWN_MS;
    return {DAY_PHASE_DAWN, (uint8_t)(NIGHT_LIGHT_LEVEL + fade), DAY_PHASE_DAWN_MS - time};
}

inline bool dayNightNeedsShelter(const DayNightState &state) {
    return state.illumination < NIGHT_SHELTER_LIGHT_LEVEL;
}

inline uint32_t enemyRespawnForDarkness(uint32_t daylightDelay, uint8_t illumination) {
    uint32_t numerator = DAYLIGHT_LEVEL + illumination;
    return std::max<uint32_t>(1000, (uint64_t)daylightDelay * numerator
        / (2UL * DAYLIGHT_LEVEL));
}
