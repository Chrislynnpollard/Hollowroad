#define main simulatorDeviceMain
#include "../tools/simulator/device.cpp"
#undef main

#include <cassert>

int main(int argc, char **argv) {
    assert(argc == 2);
    sim::runtime.output = argv[1];
    sim::runtime.nvs = sim::runtime.output / "preferences.bin";
    SD.root = (sim::runtime.output / "sd").string();
    std::filesystem::create_directories(sim::runtime.output);
    setup();
    telemetryFlush();
    for (uint8_t index = 0; index < HERO_COUNT; ++index) initialLives[index] = heroes[index].lives;
    assert(!heroDied());
    uint8_t deadHero = runtimeHero;
    handlePlayerDeath(gameMillis());
    assert(heroes[deadHero].lives == initialLives[deadHero] + 1);
    assert(heroDied());
    while (telemetryQueue.size) telemetryFlush();
    puts("PASS: simulator detects an actual hero death");
}