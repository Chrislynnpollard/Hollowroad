#include <assert.h>
#include "../src/challenge.h"

int main() {
    assert(challengeJourneyForLoadedChunk(0, 0) == CHALLENGE_IDLE);
    assert(challengeJourneyForLoadedChunk(0, -1) == CHALLENGE_EXPLORE_OLDWOOD);
    assert(challengeJourneyForLoadedChunk(1, -1) == CHALLENGE_EXPLORE_GROVE);
    ChallengeDrive drive;
    assert(!challengeSevereHit(6, 20));
    assert(challengeSevereHit(7, 20));
    challengeRecordSuccess(drive, 7);
    challengeRecordSuccess(drive, 5);
    assert(drive.confidence == 12);
    assert(challengeCanStart(drive, 1000, true, true, 0, 0));
    assert(!challengeCanStart(drive, 1000, false, true, 0, 0));
    assert(!challengeCanStart(drive, 1000, true, true, 0, -1));
    drive.journey = CHALLENGE_EXPLORE_GROVE;
    challengeLearnCaution(drive, 2000, true);
    assert(drive.journey == CHALLENGE_RETURN_HOME);
    assert(drive.confidence == 0);
    assert(drive.nextDecisionAt == 302000);
    drive.journey = CHALLENGE_SEEK_OLDWOOD;
    challengeLearnCaution(drive, 4000, false);
    assert(drive.journey == CHALLENGE_IDLE);

    drive.confidence = 255;
    challengeComplete(drive, 6000, 9);
    assert(drive.journey == CHALLENGE_IDLE && drive.confidence == 0);
    assert(drive.threshold == 9 && drive.nextDecisionAt == 606000);
    assert(!challengeCanStart(drive, 606000, true, true, 0, 0));
    challengeRecordSuccess(drive, 9);
    assert(challengeCanStart(drive, 606000, true, true, 0, 0));
}
