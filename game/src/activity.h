#pragma once
#include <stdint.h>
#include "game_rules.h"

enum PreferredSkill : uint8_t {
    PREFER_ATTACK, PREFER_STRENGTH, PREFER_DEFENCE,
    PREFER_RANGED, PREFER_MAGIC, PREFER_WOODCUTTING, PREFER_FORAGING, PREFERRED_SKILL_COUNT
};

constexpr uint32_t SUGGESTION_DURATION_MS = 30 * 60 * 1000;
constexpr uint32_t ACTIVITY_REVIEW_MS = 3 * 60 * 1000;
constexpr uint16_t BANK_LOG_TARGET = 200;
constexpr uint8_t STARTING_HP = gameRules::STARTING_HP;

inline uint8_t maximumHitpoints(uint8_t level) {
    return STARTING_HP + (level - 1) * gameRules::HP_PER_LEVEL;
}

inline bool activityReviewDue(uint32_t now, uint32_t deadline) {
    return (int32_t)(now - deadline) >= 0;
}

inline bool woodcuttingUseful(uint32_t bankLogs) {
    return bankLogs < BANK_LOG_TARGET;
}

inline bool navigationProgressed(float travelled) {
    return travelled >= 1.0f;
}

template<class Progress> void initializeLevelOne(Progress &progress, uint16_t spawnX, uint16_t spawnY) {
    progress = {};
    progress.hp = STARTING_HP;
    progress.x = spawnX;
    progress.y = spawnY;
}

inline PreferredSkill nextPreferredSkill(PreferredSkill current) {
    return (PreferredSkill)((current + 1) % PREFERRED_SKILL_COUNT);
}

inline uint8_t preferredCombatStyle(PreferredSkill preference) {
    return preference == PREFER_RANGED ? 1 : preference == PREFER_MAGIC ? 2 : 0;
}

inline uint8_t preferredCombatSkill(PreferredSkill preference) {
    return preference == PREFER_WOODCUTTING || preference == PREFER_FORAGING
        ? (uint8_t)PREFER_ATTACK : (uint8_t)preference;
}

inline PreferredSkill chooseAutonomousSkill(const uint8_t *levels,
                                             PreferredSkill current, bool allowWoodcutting) {
    PreferredSkill best = PREFER_ATTACK;
    uint8_t bestLevel = 255;
    for (uint8_t offset = 1; offset < PREFERRED_SKILL_COUNT; offset++) {
        PreferredSkill candidate = (PreferredSkill)((current + offset) % PREFERRED_SKILL_COUNT);
        if (candidate == PREFER_WOODCUTTING && !allowWoodcutting) continue;
        if (levels[candidate] < bestLevel) {
            best = candidate;
            bestLevel = levels[candidate];
        }
    }
    return best;
}