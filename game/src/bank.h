#pragma once
#include <stdint.h>
#include <algorithm>
#include <stddef.h>

constexpr uint8_t INVENTORY_SLOT_COUNT = 28;
constexpr uint8_t BANK_SURPLUS_BATCH = 6;
constexpr uint32_t BANK_STACK_LIMIT = 1000000;

inline uint8_t bankStackCount(const uint32_t *counts, size_t length) {
    uint8_t occupied = 0;
    for (size_t index = 0; index < length; index++) occupied += counts[index] != 0;
    return occupied;
}

inline bool bankBatchReady(uint16_t surplus, uint8_t slots, uint16_t logs, uint16_t logTarget) {
    return surplus > 0 && (surplus >= BANK_SURPLUS_BATCH || slots >= 26 || logs >= logTarget);
}

inline uint8_t bankDestination(bool travelling, uint8_t selected, uint8_t nearest) {
    return travelling ? selected : nearest;
}

inline uint8_t inventorySlotCount(uint16_t apples, uint16_t healthPotions,
                                  uint16_t strengthPotions, uint16_t logs,
                                  uint16_t arrows, uint16_t runes,
                                  uint16_t equipment = 0) {
    uint16_t used = apples + healthPotions + strengthPotions + logs + equipment;
    if (arrows) used++;
    if (runes) used++;
    return (uint8_t)std::min<uint16_t>(INVENTORY_SLOT_COUNT, used);
}

inline uint16_t moveToBank(uint16_t &carried, uint16_t &stored, uint16_t keep = 0) {
    if (carried <= keep) return 0;
    uint16_t moved = std::min<uint16_t>(carried - keep, 65535 - stored);
    carried -= moved;
    stored += moved;
    return moved;
}

inline uint16_t moveFromBank(uint16_t &carried, uint16_t &stored,
                             uint16_t target, uint16_t room) {
    if (carried >= target) return 0;
    uint16_t moved = std::min<uint16_t>(stored, std::min<uint16_t>(target - carried, room));
    carried += moved;
    stored -= moved;
    return moved;
}

inline uint16_t moveToBank(uint16_t &carried, uint32_t &stored, uint16_t keep = 0) {
    if (carried <= keep || stored >= BANK_STACK_LIMIT) return 0;
    uint16_t moved = std::min<uint32_t>(carried - keep, BANK_STACK_LIMIT - stored);
    carried -= moved;
    stored += moved;
    return moved;
}

inline uint16_t moveFromBank(uint16_t &carried, uint32_t &stored, uint16_t target, uint16_t room) {
    if (carried >= target) return 0;
    uint16_t moved = std::min<uint32_t>(stored, std::min<uint16_t>(target - carried, room));
    carried += moved;
    stored -= moved;
    return moved;
}
