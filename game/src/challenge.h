#pragma once

#include <stdint.h>

constexpr uint32_t CHALLENGE_HOME_REST_MS = 10UL * 60UL * 1000UL;

enum ChallengeJourney : uint8_t {
    CHALLENGE_IDLE,
    CHALLENGE_SEEK_OLDWOOD,
    CHALLENGE_EXPLORE_OLDWOOD,
    CHALLENGE_SEEK_GROVE,
    CHALLENGE_EXPLORE_GROVE,
    CHALLENGE_SEEK_TIER2,
    CHALLENGE_EXPLORE_TIER2,
    CHALLENGE_RETURN_HOME,
    CHALLENGE_SEEK_MOSSGATE,
    CHALLENGE_EXPLORE_MOSSGATE,
    CHALLENGE_SEEK_KEEPER,
};

struct ChallengeDrive {
    ChallengeJourney journey = CHALLENGE_IDLE;
    uint8_t confidence = 0;
    uint8_t threshold = 10;
    uint32_t nextDecisionAt = 0;
    uint32_t exploreUntil = 0;
};

inline ChallengeJourney challengeJourneyForLoadedChunk(int16_t chunkX, int16_t chunkY) {
    if (chunkX == 0 && chunkY == -1) return CHALLENGE_EXPLORE_OLDWOOD;
    if (chunkX == 1 && chunkY == -1) return CHALLENGE_EXPLORE_GROVE;
    if (chunkX == 0 && chunkY == -2) return CHALLENGE_EXPLORE_TIER2;
    if(chunkY==-3 && (chunkX==0 || chunkX==1))return CHALLENGE_SEEK_MOSSGATE;
    if(chunkX==2 && chunkY==-3)return CHALLENGE_EXPLORE_MOSSGATE;
    return CHALLENGE_IDLE;
}

inline bool challengeSevereHit(uint8_t damage, uint8_t maximumHp) {
    return maximumHp > 0 && (uint16_t)damage * 3 >= maximumHp;
}

inline void challengeRecordSuccess(ChallengeDrive &drive, uint8_t amount) {
    uint16_t confidence = drive.confidence + amount;
    drive.confidence = confidence > 255 ? 255 : (uint8_t)confidence;
}

inline bool challengeCanStart(const ChallengeDrive &drive, uint32_t now, bool healthy,
                              bool supplied, int16_t chunkX, int16_t chunkY) {
    return drive.journey == CHALLENGE_IDLE && (int32_t)(now - drive.nextDecisionAt) >= 0
        && healthy && supplied && chunkX == 0 && chunkY == 0
        && drive.confidence >= drive.threshold;
}

inline void challengeLearnCaution(ChallengeDrive &drive, uint32_t now, bool awayFromHome) {
    drive.confidence = 0;
    drive.nextDecisionAt = now + 5 * 60 * 1000;
    drive.journey = awayFromHome ? CHALLENGE_RETURN_HOME : CHALLENGE_IDLE;
}

inline void challengeComplete(ChallengeDrive &drive, uint32_t now, uint8_t nextThreshold) {
    drive.journey = CHALLENGE_IDLE;
    drive.confidence = 0;
    drive.threshold = nextThreshold;
    drive.nextDecisionAt = now + CHALLENGE_HOME_REST_MS;
}

