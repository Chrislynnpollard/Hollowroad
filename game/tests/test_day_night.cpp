#include "../src/day_night.h"

#include <cassert>

int main() {
    DayNightState state = dayNightState(0);
    assert(state.phase == DAY_PHASE_DAY && state.illumination == 255);
    assert(state.phaseRemainingMs == DAY_PHASE_DAY_MS);

    state = dayNightState(DAY_PHASE_DAY_MS);
    assert(state.phase == DAY_PHASE_DUSK && state.illumination == 255);
    DayNightState duskMiddle = dayNightState(DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS / 2);
    assert(duskMiddle.phase == DAY_PHASE_DUSK);
    assert(duskMiddle.illumination < 255 && duskMiddle.illumination > NIGHT_LIGHT_LEVEL);
    assert(!dayNightNeedsShelter(duskMiddle));
    state = dayNightState(DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS - 1);
    assert(state.illumination < NIGHT_SHELTER_LIGHT_LEVEL);
    assert(dayNightState(DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS).phase == DAY_PHASE_NIGHT);

    state = dayNightState(DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS + DAY_PHASE_NIGHT_MS);
    assert(state.phase == DAY_PHASE_DAWN && state.illumination == NIGHT_LIGHT_LEVEL);
    DayNightState dawnMiddle = dayNightState(DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS
        + DAY_PHASE_NIGHT_MS + DAY_PHASE_DAWN_MS / 2);
    assert(dawnMiddle.phase == DAY_PHASE_DAWN);
    assert(dawnMiddle.illumination > NIGHT_LIGHT_LEVEL && dawnMiddle.illumination < 255);
    state = dayNightState(DAY_CYCLE_MS);
    assert(state.phase == DAY_PHASE_DAY && state.illumination == 255);

    assert(enemyRespawnForDarkness(25000, 255) == 25000);
    assert(enemyRespawnForDarkness(25000, NIGHT_LIGHT_LEVEL) < 15000);
    assert(enemyRespawnForDarkness(1000, NIGHT_LIGHT_LEVEL) == 1000);

    uint8_t previous=dayNightState(0).illumination;
    for(uint32_t ms=1000;ms<=DAY_CYCLE_MS;ms+=1000) {
        uint8_t next=dayNightState(ms).illumination;
        assert(std::max((int)next-(int)previous,(int)previous-(int)next)<=2); // No brightness jump at any phase boundary.
        previous=next;
    }
}
