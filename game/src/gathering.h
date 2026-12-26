#pragma once
#include <stdint.h>
#include "game_rules.h"

// Tool progression changes cadence, not yields or tree-level requirements.
inline uint16_t woodcutSwingDelay(uint8_t axeTier, bool stonebloom) {
    return stonebloom ? gameRules::STONEBLOOM_SWING_MS
        : axeTier >= 2 ? gameRules::IRON_AXE_SWING_MS : gameRules::WOOD_AXE_SWING_MS;
}

enum GatherKind : uint8_t { GATHER_NONE, GATHER_CHOP, GATHER_FORAGE, GATHER_MINE };
struct GatherVisual {
    GatherKind kind;
    uint32_t started;
    int16_t prop;
    float x, y, actorX, actorY;
    GatherVisual(GatherKind kind=GATHER_NONE, uint32_t started=0, int16_t prop=-1,
                 float x=0, float y=0, float actorX=0, float actorY=0)
        : kind(kind), started(started), prop(prop), x(x), y(y), actorX(actorX), actorY(actorY) {}
};
inline uint16_t gatherDuration(GatherKind kind) {
    return kind == GATHER_CHOP ? gameRules::CHOP_VISUAL_MS
        : kind == GATHER_FORAGE ? gameRules::FORAGE_VISUAL_MS : kind == GATHER_MINE ? gameRules::MINE_VISUAL_MS : 0;
}
inline bool gatherActive(const GatherVisual &visual, uint32_t now) {
    return visual.kind != GATHER_NONE && now-visual.started < gatherDuration(visual.kind);
}
struct TreeFallVisual {
    int16_t prop;
    uint32_t started;
    int8_t side;
    TreeFallVisual(int16_t prop=-1, uint32_t started=0, int8_t side=1)
        : prop(prop), started(started), side(side) {}
};
constexpr uint16_t TREE_FALL_VISUAL_MS = gameRules::TREE_FALL_VISUAL_MS;
inline bool treeFallActive(const TreeFallVisual &visual, uint32_t now) {
    return visual.prop >= 0 && now-visual.started < TREE_FALL_VISUAL_MS;
}
