#pragma once

// Presentation only: never serialized into hero saves or used to roll damage.
constexpr uint32_t BOW_DRAW_MS = 260;
constexpr uint32_t ARROW_FLIGHT_MS = 300;
constexpr uint32_t ARROW_IMPACT_MS = BOW_DRAW_MS + ARROW_FLIGHT_MS;
constexpr uint32_t ARROW_END_MS = ARROW_IMPACT_MS + 650;
struct BowVisual {
    bool active = false, hit = false, cave = false;
    uint32_t started = 0;
    float x = 0, y = 0, targetX = 0, targetY = 0;
    int16_t chunkX = 0, chunkY = 0;
    uint8_t target = 0;
};

bool bowVisualActive(const BowVisual &shot, uint32_t now) {
    return shot.active && uint32_t(now - shot.started) < ARROW_END_MS;
}

bool bowDrawing(const BowVisual &shot, uint32_t now) {
    return bowVisualActive(shot, now) && uint32_t(now - shot.started) < BOW_DRAW_MS + 80;
}

// Saved game-clock deadlines from a previous boot must never become long effects.
bool runestoneImpactActive(uint32_t now, uint32_t until) {
    uint32_t remaining = until - now;
    return remaining > 0 && remaining <= 200;
}
