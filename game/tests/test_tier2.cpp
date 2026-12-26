#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"

#include <assert.h>
#include <stdio.h>

int main() {
    assert(TIER2_MAP_COUNT == 16);
    buildXpTable();
    for (const auto &profile : tier2Maps) {
        selectWorldMap(profile.x, profile.y);
        progress.chunkX = profile.x; progress.chunkY = profile.y;
        assert(worldProps == profile.props);
        assert(strcmp(worldZoneId,profile.name) == 0);
        assert(bankChests.count == 4);
        int bosses = 0;
        for (int i = 0; i < ENCOUNTER_COUNT; i++) bosses += encounters[i].boss;
        bool corner = abs(profile.x) == 2 && abs(profile.y) == 2;
        assert(bosses == (corner ? 1 : 0));
        spawnRat(7,gameMillis());
        assert(rats[7].isBoss == corner);
        if (corner) assert(rats[7].level == 20);
        assert(worldProps != baseWorldProps);
        assert(worldEncounterBonuses != nullptr);
        assert(worldTileAssetIds == tier2TileAssetIds);
        assert(worldTiles[17] == 9);
        assert(worldTiles[(WORLD_TILE_ROWS - 1) * WORLD_TILE_COLUMNS + 17] == 9);

        uint8_t slateOaks = 0;
        uint8_t windpines = 0;
        uint8_t uplandHerbs = 0;
        uint8_t tier2Runestones = 0;
        for (uint16_t i = 0; i < WORLD_PROP_COUNT; i++) {
            uint16_t asset = worldProps[i].asset;
            slateOaks += asset == ASSET_SLATE_OAK;
            windpines += asset == ASSET_WINDPINE;
            uplandHerbs += asset == ASSET_UPLAND_HERBS;
            tier2Runestones += asset == ASSET_TIER2_RUNESTONE;
        }
        assert(slateOaks > 0 && windpines > 0 && uplandHerbs > 0 && tier2Runestones > 0);
        assert(treeTier(ASSET_SLATE_OAK) == TREE_OAK);
        assert(treeTier(ASSET_WINDPINE) == TREE_YEW);
        assert(isForageProp(ASSET_UPLAND_HERBS));
        assert(forageItemForProp(ASSET_UPLAND_HERBS) == ITEM_FORAGED_HERBS);
        assert(isForageProp(ASSET_TWISTED_ROOTS));
        assert(forageItemForProp(ASSET_TWISTED_ROOTS) == ITEM_FORAGED_HERBS);
        assert(isRunestoneProp(ASSET_TIER2_RUNESTONE));

        for (uint8_t i = 0; i < ENCOUNTER_COUNT; i++) assert(worldEncounterBonuses[i] >= 10 && worldEncounterBonuses[i] <= 12);
        assert(canWalk(280, 756));
        assert(canWalk(280, 4));
        navInit(nav);
        int32_t start = navCellNear(nav, 280, 756);
        for (const auto &exit : ((const float[][2]){{280, 4}, {280, 756}, {4,168}, {764,168}})) {
            int32_t goal = navCellNear(nav, exit[0], exit[1]);
            assert(start >= 0 && goal >= 0);
            navBuild(nav, goal);
            assert(nav.distance[start] != NAV_UNREACHABLE);
        }
        for (uint8_t row = 0; row < WORLD_TILE_ROWS; row++) {
            for (uint8_t column = 0; column < WORLD_TILE_COLUMNS; column++) {
                uint8_t tile = worldTiles[row * WORLD_TILE_COLUMNS + column];
                if (tile >= 4 && tile < 20)
                    assert(canWalk(column * WORLD_TILE_SIZE + 8, row * WORLD_TILE_SIZE + 8));
            }
        }

    }
    puts("PASS: T2 map selection, portal continuity, terrain, resources, and encounter tier.");
}