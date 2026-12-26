#pragma once

#include <stdint.h>
#include <stdlib.h>

constexpr uint16_t CHUNK_WORLD_WIDTH = 768;
constexpr uint16_t CHUNK_WORLD_HEIGHT = 768;
constexpr uint16_t CHUNK_WORLD_EDGE = 4;
constexpr uint16_t CHUNK_WORLD_ARRIVAL = 12;

struct WorldChunkCoord {
    int16_t x;
    int16_t y;
};

template <uint8_t Capacity>
class ChunkCacheIndex {
public:
    int find(WorldChunkCoord chunk) const {
        for (uint8_t index = 0; index < Capacity; ++index)
            if (slots_[index].used && slots_[index].chunk.x == chunk.x && slots_[index].chunk.y == chunk.y)
                return index;
        return -1;
    }

    int choose(WorldChunkCoord chunk) const {
        int slot = find(chunk);
        if (slot >= 0) return slot;
        for (uint8_t index = 0; index < Capacity; ++index)
            if (!slots_[index].used) slot = index;
        if (slot >= 0) return slot;
        slot = 0;
        for (uint8_t index = 1; index < Capacity; ++index)
            if (slots_[index].lastVisited < slots_[slot].lastVisited) slot = index;
        return slot;
    }

    void commit(uint8_t slot, WorldChunkCoord chunk, uint8_t version) {
        slots_[slot] = {true, chunk, ++clock_, version};
    }
    void touch(uint8_t slot) { slots_[slot].lastVisited = ++clock_; }
    uint8_t version(uint8_t slot) const { return slots_[slot].version; }
    void clear() { *this = {}; }

private:
    struct Slot {
        bool used = false;
        WorldChunkCoord chunk{};
        uint32_t lastVisited = 0;
        uint8_t version = 0;
    };
    Slot slots_[Capacity]{};
    uint32_t clock_ = 0;
};

enum ChunkEdge : uint8_t { CHUNK_NORTH, CHUNK_EAST, CHUNK_SOUTH, CHUNK_WEST };

struct ChunkTransition {
    int16_t chunkDx;
    int16_t chunkDy;
    float arrivalX;
    float arrivalY;
    ChunkEdge edge;
};

inline uint8_t chunkBiomeTier(WorldChunkCoord chunk) {
    int32_t x = abs((int32_t)chunk.x);
    int32_t y = abs((int32_t)chunk.y);
    int32_t tier = x > y ? x : y;
    return tier > 255 ? 255 : (uint8_t)tier;
}

inline bool chunkHasBossRareSite(WorldChunkCoord chunk) {
    int32_t x = abs((int32_t)chunk.x);
    int32_t y = abs((int32_t)chunk.y);
    return x > 0 && x == y;
}

inline uint8_t chunkResourceBonus(WorldChunkCoord chunk) {
    uint8_t tier = chunkBiomeTier(chunk);
    uint8_t bonus = tier > 2 ? 2 : tier;
    if (chunkHasBossRareSite(chunk)) bonus++;
    return bonus;
}

inline uint8_t chunkForageYield(WorldChunkCoord chunk) {
    return 1 + chunkResourceBonus(chunk);
}

inline uint8_t chunkEnemyLevel(uint8_t baseLevel, WorldChunkCoord chunk, uint8_t levelsPerTier = 5) {
    uint16_t level = baseLevel + (uint16_t)chunkBiomeTier(chunk) * levelsPerTier;
    return level > 30 ? 30 : (uint8_t)level;
}

inline uint8_t fixedEncounterLevel(uint8_t encounterIndex, bool boss, WorldChunkCoord chunk) {
    uint8_t baseLevel = boss ? 10 : (uint8_t)(encounterIndex + 1);
    return chunkEnemyLevel(baseLevel, chunk);
}

inline bool chunkExitTransition(WorldChunkCoord current, float x, float y, float dx, float dy,
                                ChunkTransition &transition) {
    if (dy < -0.025f && y <= CHUNK_WORLD_EDGE + 0.5f && abs((int)(x - 280.0f)) <= 12) {
        transition = {0, -1, 280.0f, CHUNK_WORLD_HEIGHT - CHUNK_WORLD_ARRIVAL, CHUNK_NORTH};
    } else if (dx > 0.025f && x >= CHUNK_WORLD_WIDTH - CHUNK_WORLD_EDGE - 0.5f
               && abs((int)(y - 168.0f)) <= 12) {
        transition = {1, 0, CHUNK_WORLD_ARRIVAL, 168.0f, CHUNK_EAST};
    } else if (dy > 0.025f && y >= CHUNK_WORLD_HEIGHT - CHUNK_WORLD_EDGE - 0.5f
               && abs((int)(x - 280.0f)) <= 12) {
        transition = {0, 1, 280.0f, CHUNK_WORLD_ARRIVAL, CHUNK_SOUTH};
    } else if (dx < -0.025f && x <= CHUNK_WORLD_EDGE + 0.5f && abs((int)(y - 168.0f)) <= 12) {
        transition = {-1, 0, CHUNK_WORLD_WIDTH - CHUNK_WORLD_ARRIVAL, 168.0f, CHUNK_WEST};
    } else {
        return false;
    }
    if ((transition.chunkDx < 0 && current.x == INT16_MIN)
        || (transition.chunkDx > 0 && current.x == INT16_MAX)
        || (transition.chunkDy < 0 && current.y == INT16_MIN)
        || (transition.chunkDy > 0 && current.y == INT16_MAX)) return false;
    return true;
}
