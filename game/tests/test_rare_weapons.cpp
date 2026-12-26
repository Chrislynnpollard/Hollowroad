#include <assert.h>
#include <stdio.h>
#include "../src/rare_weapons.h"

int main() {
    unsigned drops = 0;
    for (uint8_t roll = 0; roll < 100; roll++) drops += rareWeaponDrops(roll);
    assert(drops == 10);
    assert(rareWeaponCornerIndex(-1, -1) == 0);
    assert(rareWeaponCornerIndex(1, -1) == 1);
    assert(rareWeaponCornerIndex(-1, 1) == 2);
    assert(rareWeaponCornerIndex(1, 1) == 3);
    assert(rareWeaponCornerIndex(0, 0) == 0xff);
    puts("PASS: boss weapons use a 10% roll and map uniquely to the four corner rooms.");
}
