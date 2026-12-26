#include <assert.h>
#include <stdio.h>
#include "../src/rune_enemy.h"

int main() {
    unsigned appearances = 0;
    for (uint8_t roll = 0; roll < 100; roll++) appearances += runeKeeperAppears(roll);
    assert(appearances == 20);
    puts("PASS: rune keepers use a 20% appearance roll.");
}
