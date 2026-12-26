#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>

int main(int argc, char **argv) {
    assert(argc == 2);
    sim::runtime.output = argv[1];
    sim::runtime.nvs = sim::runtime.output / "save.nvs";
    std::filesystem::create_directories(sim::runtime.output);
    setup();
    for (auto &enemy : rats) enemy.alive = enemy.engaged = false;
    menu = inventoryOpen = skillsOpen = bankOpen = false;
    insideShop = insideTownBank = insideCave = resting = false;
    manualControl = false; chopTarget = runestoneTarget = -1;
    gameClock = 10000; messageUntil = 0;
    telemetryGoal = "foraging";
    auto rng = sim::runtime.rng;
    uint32_t version = messageVersion;
    updateHeroVoice(1000);
    assert(messageVersion == version);
    updateHeroVoice(26000);
    assert(messageVersion == version + 1 && strstr(message, heroes[activeHero].name));
    assert(heroVoices[activeHero].lastTopic == THOUGHT_GATHERING);
    auto line = heroVoices[activeHero].lastLine;
    auto &voice = heroVoices[activeHero];
    tell("Important event.");
    updateHeroVoice(voice.nextAt);
    assert(!strcmp(message, "Important event."));
    messageUntil = 0;
    rats[0].alive = rats[0].engaged = true;
    version = messageVersion;
    updateHeroVoice(voice.nextAt);
    assert(messageVersion == version);
    rats[0].alive = rats[0].engaged = false;
    menu = true;
    updateHeroVoice(voice.nextAt);
    assert(messageVersion == version);
    menu = false;
    updateHeroVoice(voice.nextAt);
    assert(voice.lastLine != line);
    assert(sim::runtime.rng == rng);
    resting = true;
    assert(currentHeroThought() == THOUGHT_RECOVERY);
    resting = false; chopTarget = 0;
    assert(currentHeroThought() == THOUGHT_TREES);
    chopTarget = -1;
    progress.chunkX = townBank.chunkX; progress.chunkY = townBank.chunkY;
    selectWorldMap(progress.chunkX, progress.chunkY);
    px = mossgateResidents[0].x; py = mossgateResidents[0].y;
    walking = true; voice.nearby = 0; messageUntil = 0;
    updateHeroVoice(voice.nextAt);
    assert(strstr(message, "Rowan"));
    version = messageVersion;
    messageUntil = 0; telemetryGoal = "none";
    updateHeroVoice(voice.nextAt);
    assert(messageVersion == version);
    px += 100;
    updateHeroVoice(voice.nextAt);
    px -= 100;
    updateHeroVoice(voice.nextAt);
    assert(messageVersion == version);
    voice.nearby = 0;
    updateHeroVoice(voice.greetingAt);
    assert(messageVersion == version + 1);
    progress.chunkX = progress.chunkY = 0;
    selectWorldMap(0, 0);
    rosterVisitor.visible = true; rosterVisitor.x = px; rosterVisitor.y = py;
    snprintf(rosterVisitor.name, sizeof(rosterVisitor.name), "Cora II");
    messageUntil = 0; voice.nearby = 0;
    updateHeroVoice(voice.greetingAt);
    assert(strstr(message, "Cora II"));
    size_t column = 0;
    for (const char *character = message; *character; ++character) {
        if (*character == '\n') column = 0;
        else assert(++column <= SCREEN_W / 6 - 4);
    }
    assert(sim::runtime.rng == rng);
    assert(!heroVoices[(activeHero+1)%HERO_COUNT].initialized);
    ++heroes[activeHero].lives;
    updateHeroVoice(voice.nextAt);
    assert(voice.life == heroes[activeHero].lives && voice.lastTopic == THOUGHT_NONE);
    puts("PASS: contextual voice, message priority, danger/UI silence, greetings, cooldowns, life reset and unchanged game RNG");
}