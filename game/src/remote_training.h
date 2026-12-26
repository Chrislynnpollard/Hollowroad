#pragma once

// Transient accounting only: committed XP uses the existing hero save format.
// No wall-clock/offline awards, loot, world mutations, navigation or SD access.
constexpr uint32_t REMOTE_TRAINING_BATCH_MS = 10 * 60 * 1000;
struct RemoteTraining {
    uint64_t creditUnits = 0;
    PreferredSkill skill = PREFER_ATTACK;
};
RemoteTraining remoteTraining[HERO_COUNT]{};

uint32_t remoteTrainingRate(const HeroRuntime &hero, PreferredSkill skill) {
    // Deliberately conservative initial tuning, in XP per game minute.
    if (skill == PREFER_WOODCUTTING)
        return hero.progress.axeTier ? (hero.progress.axeTier >= 2 ? 90 : 60) : 0;
    return 60; // Combat practice and foraging practice do not consume supplies.
}

void settleRemoteTraining(uint8_t index) {
    RemoteTraining &training = remoteTraining[index];
    HeroRuntime &hero = heroes[index];
    if (!hero.alive) { training.creditUnits = 0; return; }
    // Units are XP * 60000, keeping fractional awards exact across saves.
    uint64_t credit = training.creditUnits / 60000;
    if (!credit) return;
    uint32_t &xp = training.skill == PREFER_WOODCUTTING ? hero.progress.woodcutXp
        : training.skill == PREFER_FORAGING ? hero.progress.foragingXp
        : hero.progress.skillXp[preferredCombatSkill(training.skill)];
    xp = (uint32_t)std::min<uint64_t>(200000000, (uint64_t)xp + credit);
    training.creditUnits %= 60000;
    hero.saveDirty = true;
}

void updateRemoteTraining(uint64_t elapsedMs) {
    for (uint8_t index = 0; index < HERO_COUNT; ++index) {
        HeroRuntime &hero = heroes[index];
        RemoteTraining &training = remoteTraining[index];
        bool distant = index != runtimeHero
            && (hero.progress.chunkX != progress.chunkX || hero.progress.chunkY != progress.chunkY);
        if (!hero.alive || !distant || mossgateInnSleeping[index] || training.skill != hero.preferred) {
            settleRemoteTraining(index);
            training.creditUnits = 0;
            training.skill = hero.preferred;
        }
        if (!hero.alive || !distant || mossgateInnSleeping[index]) continue;
        // Full simulation must not replay time already handled as training.
        backgroundHeroUpdatedAt[index] = gameClock + (uint32_t)elapsedMs;
        if (!remoteTrainingRate(hero, training.skill)) continue;
        uint32_t rate = remoteTrainingRate(hero, training.skill);
        training.creditUnits += elapsedMs * rate;
        if (training.creditUnits >= (uint64_t)REMOTE_TRAINING_BATCH_MS * rate) settleRemoteTraining(index);
    }
}
