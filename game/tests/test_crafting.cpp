#include <assert.h>
#include <stdio.h>
#include "../src/crafting.h"

int main() {
    uint16_t stones = 14, runes = 0;
    assert(craftBasicRunes(stones, runes) == 10);
    assert(stones == 4 && runes == 10);
    assert(craftBasicRunes(stones, runes) == 0);
    runes = 8;
    assert(craftBasicRunes(stones, runes) == 2);
    assert(stones == 2 && runes == 10);
    uint32_t feathers = 16, hat = 0, pants = 0;
    assert(craftChickenHat(feathers, hat) && hat == 1 && feathers == 10);
    assert(!craftChickenHat(feathers, hat));
    assert(craftChickenPants(feathers, pants) && pants == 1 && feathers == 0);
    assert(!craftChickenPants(feathers, pants));
    puts("PASS: rune and chicken armor recipes consume exact materials without duplicates.");
}
