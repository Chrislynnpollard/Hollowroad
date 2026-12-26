#include <assert.h>
#include <stdint.h>
#include "../src/chunk_world.h"

int main() {
    ChunkCacheIndex<2> cache;
    assert(cache.find({0, 0}) == -1);
    int first = cache.choose({0, 0});
    cache.commit(first, {0, 0}, 1);
    int second = cache.choose({1, 0});
    assert(first != second);
    cache.commit(second, {1, 0}, 0);
    assert(cache.find({0, 0}) == first && cache.version(first) == 1);
    assert(cache.choose({2, 0}) == first);
    cache.touch(first);
    assert(cache.choose({2, 0}) == second);
    cache.commit(second, {2, 0}, 1);
    assert(cache.find({1, 0}) == -1 && cache.find({2, 0}) == second);
    cache.clear();
    assert(cache.find({0, 0}) == -1 && cache.find({2, 0}) == -1);

    assert(chunkBiomeTier({0, 0}) == 0);
    assert(chunkBiomeTier({1, 0}) == 1);
    assert(chunkBiomeTier({-1, 1}) == 1);
    assert(chunkBiomeTier({2, -1}) == 2);
    assert(chunkBiomeTier({-3, 3}) == 3);
    assert(!chunkHasBossRareSite({0, 0}));
    for (int tier = 1; tier <= 8; tier++) {
        int sites = 0;
        int ringChunks = 0;
        for (int y = -tier; y <= tier; y++) {
            for (int x = -tier; x <= tier; x++) {
                WorldChunkCoord chunk = {(int16_t)x, (int16_t)y};
                if (chunkBiomeTier(chunk) != tier) continue;
                ringChunks++;
                if (chunkHasBossRareSite(chunk)) sites++;
            }
        }
        assert(ringChunks == tier * 8);
        assert(sites == 4);
    }
    assert(chunkHasBossRareSite({1, 1}));
    assert(chunkHasBossRareSite({-4, 4}));
    assert(!chunkHasBossRareSite({3, 2}));
    assert(chunkResourceBonus({0, 0}) == 0 && chunkForageYield({0, 0}) == 1);
    assert(chunkResourceBonus({0, -1}) == 1 && chunkForageYield({0, -1}) == 2);
    assert(chunkResourceBonus({1, -1}) == 2 && chunkForageYield({1, -1}) == 3);
    assert(chunkResourceBonus({2, 0}) == 2 && chunkForageYield({2, 0}) == 3);
    assert(chunkResourceBonus({2, 2}) == 3 && chunkForageYield({2, 2}) == 4);
    assert(chunkEnemyLevel(4, {0, 0}) == 4);
    assert(chunkEnemyLevel(4, {2, -1}) == 14);
    assert(chunkEnemyLevel(28, {4, 4}) == 30);
    assert(fixedEncounterLevel(0, false, {0, 0}) == 1);
    assert(fixedEncounterLevel(7, false, {0, 0}) == 8);
    assert(fixedEncounterLevel(7, true, {0, 0}) == 10);
    assert(fixedEncounterLevel(0, false, {2, 0}) == 11);
    assert(fixedEncounterLevel(7, true, {2, 2}) == 20);

    ChunkTransition transition{};
    assert(chunkExitTransition({0, 0}, 280, 4, 0, -2, transition));
    assert(transition.edge == CHUNK_NORTH && transition.chunkDx == 0 && transition.chunkDy == -1);
    assert(transition.arrivalX == 280 && transition.arrivalY == 756);
    assert(chunkExitTransition({1, 0}, 764, 168, 2, 0, transition));
    assert(transition.edge == CHUNK_EAST && transition.arrivalX == 12 && transition.arrivalY == 168);
    assert(chunkExitTransition({0, 0}, 280, 764, 0, 2, transition));
    assert(transition.edge == CHUNK_SOUTH && transition.arrivalX == 280 && transition.arrivalY == 12);
    assert(chunkExitTransition({0, 0}, 4, 168, -2, 0, transition));
    assert(transition.edge == CHUNK_WEST && transition.arrivalX == 756 && transition.arrivalY == 168);
    assert(!chunkExitTransition({INT16_MAX, 0}, 764, 168, 2, 0, transition));
    assert(!chunkExitTransition({0, 0}, 200, 4, 0, -2, transition));
}
