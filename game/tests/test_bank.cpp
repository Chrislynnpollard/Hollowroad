#include <assert.h>
#include <stdio.h>
#include "../src/bank.h"

int main() {
    assert(inventorySlotCount(5, 2, 1, 12, 100, 50) == 22);
    assert(inventorySlotCount(20, 10, 5, 99, 0, 0) == INVENTORY_SLOT_COUNT);
    assert(inventorySlotCount(0, 0, 0, 0, 1, 1) == 2);
    assert(inventorySlotCount(5, 2, 1, 12, 100, 50, 3) == 25);

    uint16_t carried = 12, stored = 30;
    assert(moveToBank(carried, stored, 3) == 9);
    assert(carried == 3 && stored == 39);
    assert(moveToBank(carried, stored, 3) == 0);

    carried = 10; stored = 65530;
    assert(moveToBank(carried, stored) == 5);
    assert(carried == 5 && stored == 65535);
    uint32_t stack = 65530;
    carried = 12;
    assert(moveToBank(carried, stack, 3) == 9);
    assert(carried == 3 && stack == 65539);
    assert(moveFromBank(carried, stack, 5, 2) == 2);
    assert(carried == 5 && stack == 65537);
    uint32_t counts[] = {200, 600000, 0, 2};
    assert(bankStackCount(counts, 4) == 3);
    counts[1] = BANK_STACK_LIMIT;
    assert(bankStackCount(counts, 4) == 3);
    carried = 20; stack = BANK_STACK_LIMIT - 1;
    assert(moveToBank(carried, stack) == 1 && stack == BANK_STACK_LIMIT && carried == 19);
    puts("PASS: 28-slot counting, stack behavior, reserves, and bank capacity.");
}
