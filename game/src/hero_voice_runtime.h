#pragma once

enum HeroThought : uint8_t {
    THOUGHT_NONE, THOUGHT_RECOVERY, THOUGHT_TREES, THOUGHT_GATHERING,
    THOUGHT_MINING, THOUGHT_SHOPPING, THOUGHT_BANKING, THOUGHT_CRAFTING,
    THOUGHT_TRAVEL, THOUGHT_NIGHT, THOUGHT_COUNT
};

struct HeroVoiceRuntime {
    uint32_t nextAt = 0, greetingAt = 0, sequence = 0, life = 0;
    uint16_t nearby = 0;
    uint8_t lastTopic = THOUGHT_NONE, lastLine = 255;
    bool initialized = false;
};
HeroVoiceRuntime heroVoices[HERO_COUNT]{};
static const char *const mossgateResidentNames[] = {"Rowan", "Bess", "Alden"};
static_assert(sizeof(mossgateResidentNames)/sizeof(mossgateResidentNames[0]) == MOSSGATE_RESIDENT_COUNT,
              "Every Mossgate resident needs a dialogue name");
static_assert(MOSSGATE_RESIDENT_COUNT + 1 <= 16, "Voice proximity mask capacity");

static const char *const heroThoughtLines[THOUGHT_COUNT][3] = {
    {"", "", ""},
    {"I need a quiet moment.", "I'll catch my breath first.", "One step at a time."},
    {"I wish we had more trees.", "These logs will come in handy.", "Just one more good tree."},
    {"Let's see what grows here.", "A little food for the road.", "I'll keep an eye out for herbs."},
    {"There might be a rune in this.", "A few more stones should do.", "I'll put these stones to use."},
    {"I should mind my purse.", "Just the supplies I need.", "I hope the price is fair."},
    {"Better leave some things safe.", "My pack feels heavy.", "I'll sort my supplies first."},
    {"Time to put these to use.", "A few runes for the road.", "Better be prepared."},
    {"I wonder what's up ahead.", "Still a little farther to go.", "I could use a familiar face."},
    {"A little light feels good.", "I'll wait for a brighter road.", "It's quiet out here tonight."}
};

HeroThought currentHeroThought() {
    if (resting) return THOUGHT_RECOVERY;
    if (chopTarget >= 0) return THOUGHT_TREES;
    if (runestoneTarget >= 0) return THOUGHT_MINING;
    if (heroManual()) return THOUGHT_NONE;
    if (!strcmp(telemetryGoal, "night")) return THOUGHT_NIGHT;
    if (!strcmp(telemetryGoal, "shop") || !strcmp(telemetryGoal, "wizard")) return THOUGHT_SHOPPING;
    if (!strcmp(telemetryGoal, "bank")) return THOUGHT_BANKING;
    if (!strcmp(telemetryGoal, "crafting")) return THOUGHT_CRAFTING;
    if (!strcmp(telemetryGoal, "foraging") || !strcmp(telemetryGoal, "apple_tree")) return THOUGHT_GATHERING;
    if (!strcmp(telemetryGoal, "tree")) return THOUGHT_TREES;
    if (!strcmp(telemetryGoal, "runestone")) return THOUGHT_MINING;
    if (!strcmp(telemetryGoal, "challenge") || !strcmp(telemetryGoal, "journey")) return THOUGHT_TRAVEL;
    return THOUGHT_NONE;
}

void speakHeroVoice(const char *line) {
    char text[80];
    size_t used = snprintf(text, sizeof(text), "%s:\n", heroes[activeHero].name);
    const size_t width = SCREEN_W / 6 - 4;
    size_t column = 0;
    while (*line && used + 1 < sizeof(text)) {
        if (*line == ' ') {
            const char *next = line + 1;
            size_t word = 0;
            while (next[word] && next[word] != ' ') ++word;
            if (column + 1 + word > width) {
                text[used++] = '\n'; column = 0; ++line; continue;
            }
        }
        text[used++] = *line++; ++column;
    }
    text[used] = 0;
    tellf("%s", text);
    telemetryText("hero_voice", message);
}

void updateHeroVoice(uint32_t wallNow) {
    if (runtimeHero != activeHero || !heroes[activeHero].alive || !progress.hp) return;
    auto &voice = heroVoices[activeHero];
    if (!voice.initialized || voice.life != heroes[activeHero].lives) {
        voice = {};
        voice.initialized = true; voice.life = heroes[activeHero].lives;
        voice.sequence = 17 + activeHero * 101;
        voice.nextAt = wallNow + 25000;
    }
    uint16_t nearby = 0;
    const char *greetingName = nullptr;
    if (!insideShop && !insideTownBank && !insideCave) {
        if (atTownBankChunk()) for (uint8_t index = 0; index < MOSSGATE_RESIDENT_COUNT; ++index) {
            const auto &resident = mossgateResidentRuntime[index];
            float x = resident.initialized ? resident.x : mossgateResidents[index].x;
            float y = resident.initialized ? resident.y : mossgateResidents[index].y;
            uint16_t bit = 1u << index;
            if (hypotf(px-x, py-y) > 28) continue;
            nearby |= bit;
            if (!(voice.nearby & bit)) greetingName = mossgateResidentNames[index];
        }
        if (rosterVisitor.visible && hypotf(px-rosterVisitor.x, py-rosterVisitor.y) <= 28) {
            uint16_t bit = 1u << MOSSGATE_RESIDENT_COUNT;
            nearby |= bit;
            if (!(voice.nearby & bit)) greetingName = rosterVisitor.name;
        }
    }
    voice.nearby = nearby;
    if (menu || inventoryOpen || skillsOpen || bankOpen || insideShop || insideTownBank
        || !timeReached(gameMillis(), messageUntil) || !timeReached(wallNow, voice.nextAt)) return;
    uint8_t first = insideCave ? CAVE_IMP_START : 0;
    uint8_t last = insideCave ? ENEMY_COUNT : SURFACE_ENEMY_COUNT;
    for (uint8_t index = first; index < last; ++index)
        if (rats[index].alive && rats[index].engaged) return;
    if (greetingName && walking && timeReached(wallNow, voice.greetingAt)) {
        char line[40];
        snprintf(line, sizeof(line), "Good to see you, %s.", greetingName);
        speakHeroVoice(line);
        voice.greetingAt = wallNow + 120000;
    } else {
        HeroThought topic = currentHeroThought();
        if (topic == THOUGHT_NONE) return;
        voice.sequence = voice.sequence * 1664525u + 1013904223u;
        uint8_t choice = (voice.sequence >> 16) % 3;
        if (voice.lastTopic == topic && voice.lastLine == choice) choice = (choice + 1) % 3;
        voice.lastTopic = topic; voice.lastLine = choice;
        speakHeroVoice(heroThoughtLines[topic][choice]);
    }
    voice.nextAt = wallNow + 25000 + voice.sequence % 20001;
}