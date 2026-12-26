#pragma once
#include <stdint.h>

enum ActionEffectKind : uint8_t { ACTION_NONE, ACTION_CHIPS, ACTION_RUNES, ACTION_LEAVES, ACTION_HIT, ACTION_DEFEAT };
struct ActionEffect {
    ActionEffectKind kind = ACTION_NONE;
    uint32_t started = 0;
    float x = 0, y = 0;
    int16_t chunkX = 0, chunkY = 0;
    uint8_t hero = 0;
    bool cave = false;
};
constexpr uint32_t ACTION_EFFECT_MS = 620;
inline bool actionEffectActive(const ActionEffect &effect, uint32_t now) {
    return effect.kind != ACTION_NONE && now-effect.started < ACTION_EFFECT_MS;
}
// Fixed capacity; preserve running animations rather than restarting them at 20x.
inline void queueActionEffect(ActionEffect (&effects)[4], const ActionEffect &next) {
    for (const auto &effect : effects)
        if (actionEffectActive(effect,next.started) && effect.kind==next.kind
            && effect.hero==next.hero && effect.chunkX==next.chunkX && effect.chunkY==next.chunkY
            && effect.cave==next.cave) return;
    for (auto &effect : effects)
        if (!actionEffectActive(effect,next.started)) { effect=next; return; }
}
