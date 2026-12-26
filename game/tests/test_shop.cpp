#include <assert.h>
#include <stdio.h>
#include "../src/shop.h"

struct Inventory { uint8_t swordTier=0, clothChestTier=0; uint32_t gold=0; };
int main() {
    Inventory p;
    uint8_t boughtItem=SHOP_ITEM_NONE;
    ShopItemOffer tunic{22,18,"Homespun cloth tunic"};
    auto carryItem=[&](uint8_t item) { boughtItem=item; return true; };
    assert(!buyShopItem(p,tunic,carryItem));
    p.gold=17;
    assert(!buyShopItem(p,tunic,carryItem) && boughtItem==SHOP_ITEM_NONE);
    p.gold=18;
    assert(buyShopItem(p,tunic,carryItem) && boughtItem==tunic.item && p.gold==0);
    assert(p.clothChestTier==0 && p.swordTier==0);
    ShopItemOffer invalid{SHOP_ITEM_NONE,10,""};
    p.gold=100;
    assert(!buyShopItem(p,invalid,carryItem) && p.gold==100);
    p.gold=GOLD_CAP-1;
    addGold(p,100);
    assert(p.gold==GOLD_CAP);
    addGold(p,0xffffffff);
    assert(p.gold==GOLD_CAP);
    puts("PASS: item purchases, unchanged equipment, gold cap.");
}
