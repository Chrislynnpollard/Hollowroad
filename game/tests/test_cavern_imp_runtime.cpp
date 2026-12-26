#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <fstream>
#include <set>
#include <vector>

int main(int argc, char **argv) {
    assert(argc == 2);
    sim::runtime.output = argv[1];
    sim::runtime.nvs = sim::runtime.output / "save.nvs";
    std::filesystem::create_directories(sim::runtime.output);
    setup();
    for (auto &enemy : rats) enemy.alive = false;
    for (auto &item : groundItems) item.active = false;
    insideCave = true;
    insideShop = insideTownBank = false;
    progress.nightFlags = NIGHT_TORCH_OWNED;
    updateTorchHands();
    messageUntil = 0;
    walking = false;
    spawnCaveImp(0, 1);
    Rat &imp = rats[CAVE_IMP_START];
    px = imp.x - 32; py = imp.y + 10;
    const uint32_t now = 900; // Walking half of the 180ms cycle.
    std::set<std::vector<uint16_t>> views;
    for (int dir = 0; dir < 4; ++dir) {
        imp.direction = dir;
        imp.walking = false; imp.biteAt = 0;
        assert(ratPose(imp, now) == cavernImpAssetIds[dir][0]);
        imp.walking = true;
        assert(ratPose(imp, 720) == cavernImpAssetIds[dir][0]);
        assert(ratPose(imp, now) == cavernImpAssetIds[dir][1]);
        imp.biteAt = 800;
        assert(ratPose(imp, 899) == cavernImpAssetIds[dir][0]);
        assert(ratPose(imp, 900) == cavernImpAssetIds[dir][2]);
        assert(ratPose(imp, 1039) == cavernImpAssetIds[dir][2]);
        assert(ratPose(imp, 1040) == cavernImpAssetIds[dir][1]);
        imp.biteAt = UINT32_MAX - 49;
        assert(ratPose(imp, 50) == cavernImpAssetIds[dir][2]);
        for (int pose = 0; pose < 3; ++pose) {
            imp.walking = pose == 1;
            imp.biteAt = pose == 2 ? 800 : 0;
            assert(ratPose(imp, now) != ASSET_IMP_MERCHANT);
            auto rng = sim::runtime.rng;
            render(now);
            assert(sim::runtime.rng == rng);
            // The complete cave rendering must actually consume each authored frame.
            views.emplace(pixels, pixels + pixelStride * SCREEN_H);
            std::ofstream out(sim::runtime.output / ("imp_" + std::to_string(dir) + "_" + std::to_string(pose) + ".ppm"), std::ios::binary);
            out << "P6\n" << SCREEN_W << ' ' << SCREEN_H << "\n255\n";
            for (int y = 0; y < SCREEN_H; ++y) for (int x = 0; x < SCREEN_W; ++x) {
                uint16_t c = sim::swapColor(pixels[y * pixelStride + x]);
                char rgb[] = {char((c >> 11) * 255 / 31), char(((c >> 5) & 63) * 255 / 63), char((c & 31) * 255 / 31)};
                out.write(rgb, 3);
            }
        }
    }
    assert(views.size() == 12);
    for (auto &enemy : rats) enemy.alive = false;
    for (auto &item : groundItems) item.active = false;
    manualControl = false;
    resting = false;
    progress.hp = 1;
    caveMushrooms[11].active = true;
    px = caveMushroomSpawns[11].x;
    py = caveMushroomSpawns[11].y;
    imp = {}; imp.alive = imp.engaged = imp.isCaveImp = true;
    imp.x = px + 10; imp.y = py; imp.hp = 10; imp.attackAt = 100000;
    updateCaveHero(2000, 0, 0, 0);
    assert(imp.engaged && resting && caveMushrooms[11].active);
    assert(!strcmp(telemetryGoal, "cave_ladder"));
    assert(!strcmp(telemetryReason, "low_hp_retreat"));
    progress.hp = maxPlayerHp();
    updateCaveHero(2033, 0, 0, 0);
    assert(caveMushrooms[11].active && !strcmp(telemetryReason, "low_hp_retreat"));
    puts("PASS: cavern imp timings, rollover, 12 distinct cave renders, RNG unchanged");
}
