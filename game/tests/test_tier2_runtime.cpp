#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <assert.h>
#include <vector>

static void selected(int x, int y) {
    assert(progress.chunkX == x && progress.chunkY == y);
    bool matched = false;
    for (const auto &profile : tier2Maps) {
        if (profile.x != x || profile.y != y) continue;
        assert(worldProps == profile.props);
        assert(strcmp(worldZoneId,profile.name) == 0);
        matched = true;
    }
    assert(matched && worldTileAssetIds == tier2TileAssetIds);
    assert(bankChests.count == 4 && canWalk(px,py));
    assert(rats[7].isBoss == (abs(x) == 2 && abs(y) == 2));
}

int main(int argc, char **argv) {
    assert(argc >= 3);
    sim::runtime.output = argv[1];
    sim::runtime.nvs = argv[2];
    std::filesystem::create_directories(sim::runtime.output);
    setup();
    if (argc > 3) {
        selected(-2,-2);
        assert(nav.goalCell == -1);
        return 0;
    }
    progress.chunkX = -1; progress.chunkY = -2;
    selectWorldMap(-1,-2);
    navInit(nav);
    resetChunkRuntime(millis());
    px = 4; py = 168;
    assert(transitionWorldChunk(-2,0,millis()));
    selected(-2,-2);

    std::vector<WorldChunkCoord> tour;
    for (int x=-1;x<=2;x++) tour.push_back({(int16_t)x,-2});
    for (int y=-1;y<=2;y++) tour.push_back({2,(int16_t)y});
    for (int x=1;x>=-2;x--) tour.push_back({(int16_t)x,2});
    for (int y=1;y>=-2;y--) tour.push_back({-2,(int16_t)y});
    for (const auto &next : tour) {
        int dx = next.x-progress.chunkX, dy = next.y-progress.chunkY;
        if (dx) { px = dx>0 ? 764 : 4; py = 168; }
        else { px = 280; py = dy>0 ? 764 : 4; }
        assert(transitionWorldChunk(dx*2,dy*2,millis()));
        selected(next.x,next.y);
        assert(nav.goalCell == -1);
        px = bankChests[3].x; py = bankChests[3].y+18;
        assert(nearestBankChest() == 3);
    }
    assert(CHUNK_RUNTIME_CACHE_SIZE == 8); // Visiting the ring does not grow the RAM cache.
    saveProgress(millis());
}
