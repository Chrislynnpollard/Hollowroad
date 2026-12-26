#pragma once

enum ShopVisitPhase : uint8_t { VISIT_COUNTER, VISIT_SHELF, VISIT_SELECT,
    VISIT_RETURN, VISIT_PAY, VISIT_RECEIPT, VISIT_EXIT };
enum ShopPurchaseKind : uint8_t { PURCHASE_NONE, PURCHASE_ITEM, PURCHASE_LOG,
    PURCHASE_TORCH, PURCHASE_AXE };
enum ShopShelf : uint8_t { SHELF_GEAR, SHELF_POTIONS, SHELF_SUPPLIES };
struct ShopSelection {
    ShopPurchaseKind kind = PURCHASE_NONE;
    uint8_t item = SHOP_ITEM_NONE;
    uint16_t price = 0, asset = 0;
    ShopShelf shelf = SHELF_GEAR;
};
// Transient per hero: browsing never changes the persisted hero record layout.
struct ShopVisit {
    ShopVisitPhase phase = VISIT_COUNTER;
    ShopSelection selection;
    uint32_t deadline = 0;
    bool waiting = false;
};
