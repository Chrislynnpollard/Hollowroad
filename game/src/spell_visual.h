#pragma once
#include <stdint.h>

enum SpellCastKind : uint8_t { CAST_NONE, CAST_MEND, CAST_FIRE };
constexpr uint16_t MEND_RELEASE_MS = 280;
constexpr uint16_t FIRE_RELEASE_MS = 440;
constexpr uint16_t FIRE_FLIGHT_MS = 200;
constexpr uint16_t FIRE_IMPACT_MS = FIRE_RELEASE_MS + FIRE_FLIGHT_MS;
struct SpellCastVisual {
    SpellCastKind kind = CAST_NONE;
    uint32_t started = 0;
    float x = 0, y = 0, targetX = 0, targetY = 0;
    uint8_t facing = 2;
    bool released = false;
    SpellCastVisual(SpellCastKind kind=CAST_NONE,uint32_t started=0,float x=0,float y=0,
                    float targetX=0,float targetY=0,uint8_t facing=2,bool released=false)
        : kind(kind),started(started),x(x),y(y),targetX(targetX),targetY(targetY),facing(facing),released(released) {}
};
inline uint16_t spellCastDuration(SpellCastKind kind) {
    return kind == CAST_MEND ? 1150 : kind == CAST_FIRE ? 1080 : 0;
}
inline bool spellCastActive(const SpellCastVisual &cast, uint32_t now) {
    return cast.kind != CAST_NONE && now-cast.started < spellCastDuration(cast.kind);
}
inline bool spellCastCommitted(const SpellCastVisual &cast, uint32_t now) {
    return cast.kind != CAST_NONE && now-cast.started < (cast.kind == CAST_MEND ? 650u : 820u);
}
