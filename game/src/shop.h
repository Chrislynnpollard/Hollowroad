#pragma once
#include <stdint.h>
#include <algorithm>
#include "game_rules.h"

constexpr uint16_t SHOP_DOOR_X = 264;
constexpr uint16_t SHOP_DOOR_Y = 256;
constexpr uint32_t GOLD_CAP = 999999;
constexpr uint32_t SHOP_COOLDOWN_MS = gameRules::SHOP_COOLDOWN_MS;
constexpr uint8_t MAX_EQUIPMENT_TIER = 6;

constexpr uint8_t SHOP_ITEM_NONE = 255;
struct ShopItemOffer { uint8_t item; uint16_t price; const char *name; };

template<class P, class AddItem>
bool buyShopItem(P &p, const ShopItemOffer &offer, AddItem addItem) {
    if (offer.item == SHOP_ITEM_NONE || offer.price == 0 || p.gold < offer.price) return false;
    if (!addItem(offer.item)) return false;
    p.gold -= offer.price;
    return true;
}

template<class P> void addGold(P &p, uint32_t amount) {
    p.gold += std::min(amount, GOLD_CAP - std::min(p.gold, GOLD_CAP));
}

template<class P> uint16_t sellExcessLogs(P &p, uint16_t reserve, uint16_t price) {
    if (p.logs <= reserve) return 0;
    uint16_t sold = p.logs - reserve;
    p.logs = reserve;
    addGold(p, (uint32_t)sold * price);
    return sold;
}

inline uint16_t logsNeededForPurchase(uint32_t gold, uint32_t price,
                                     uint32_t logs, uint16_t reserve, uint16_t logPrice) {
    if (price == 0 || gold >= price || logs <= reserve || logPrice == 0) return 0;
    uint32_t needed = (price - gold + logPrice - 1) / logPrice;
    return (uint16_t)std::min<uint32_t>(65535, std::min<uint32_t>(logs - reserve, needed));
}

inline bool inventorySaleNeeded(uint8_t slots, uint16_t surplus, bool bankCouldNotUnload) {
    return surplus > 0 && (slots >= 24 || bankCouldNotUnload);
}
