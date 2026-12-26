#define IDLEATOM_SIMULATOR
#include "../../src/main.cpp"

#include <chrono>
#include <cmath>
#include <fcntl.h>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <unistd.h>

namespace {

std::string inputBuffer;
int headlessFrames = -1;
int renderedFrames = 0;
double simulationBudgetMs = 0.0;
bool stopOnDeath = false;
uint32_t initialLives[HERO_COUNT]{};

bool heroDied() {
    for (uint8_t index = 0; index < HERO_COUNT; ++index)
        if (heroes[index].lives > initialLives[index]) return true;
    return false;
}

void handleCommand(const std::string &command) {
    if (command == "A_DOWN") M5.BtnA.setPressed(true);
    else if (command == "A_UP") M5.BtnA.setPressed(false);
    else if (command == "B_TAP") M5.BtnB.tap();
    else if (command == "MOVE_UP") sim::runtime.heldMove = 'w';
    else if (command == "MOVE_DOWN") sim::runtime.heldMove = 's';
    else if (command == "MOVE_LEFT") sim::runtime.heldMove = 'a';
    else if (command == "MOVE_RIGHT") sim::runtime.heldMove = 'd';
    else if (command == "MOVE_STOP") sim::runtime.heldMove = 0;
    else if (command.rfind("ACCEL ", 0) == 0) {
        std::istringstream values(command.substr(6));
        values >> sim::runtime.accelX >> sim::runtime.accelY;
    }
    else if (command.rfind("SERIAL ", 0) == 0)
        for (char value : command.substr(7)) Serial.inject(value);
    else if (command == "PAUSE") sim::runtime.paused = true;
    else if (command == "RESUME") sim::runtime.paused = false;
    else if (command == "FOCUS_COMBAT") {
        preferredSkill = PREFER_ATTACK;
        progress.style = STYLE_MELEE;
        suggestionUntil = sim::runtime.now + 60 * 60 * 1000;
        nextActivityReviewAt = suggestionUntil;
        chopTarget = -1;
        seekingShop = seekingBank = false;
        playerAttackAt = 0;
        telemetryRecord("skill_change", "\"source\":\"simulator_focus\","
                        "\"skill\":\"Attack\",\"focus_ms\":3600000");
        tell("Combat focus set.\nOne training hour.");
    }
    else if (command == "QUIT") sim::runtime.running = false;
    else if (command.rfind("SPEED ", 0) == 0) {
        try {
            sim::runtime.speed = std::clamp(std::stof(command.substr(6)), 0.25f, 128.0f);
        } catch (...) {}
    }
}

void pollCommands() {
    char buffer[256];
    while (true) {
        ssize_t count = ::read(STDIN_FILENO, buffer, sizeof(buffer));
        if (count <= 0) break;
        inputBuffer.append(buffer, static_cast<size_t>(count));
    }
    size_t newline;
    while ((newline = inputBuffer.find('\n')) != std::string::npos) {
        std::string command = inputBuffer.substr(0, newline);
        inputBuffer.erase(0, newline + 1);
        handleCommand(command);
    }
}

}

int main(int argc, char **argv) {
    if (argc < 3) {
        std::cerr << "Usage: sim_device OUTPUT_DIR NVS_FILE [--headless-frames COUNT] [--seed VALUE] [--sd-dir PATH] [--stop-on-death]\n";
        return 2;
    }
    sim::runtime.output = argv[1];
    sim::runtime.nvs = argv[2];
    uint32_t simulatorSeed = 1;
    std::filesystem::create_directories(sim::runtime.output);
    for (int index = 3; index < argc; index++) {
        std::string option = argv[index];
        if (option == "--stop-on-death") stopOnDeath = true;
        else if (index + 1 < argc && option == "--headless-frames") headlessFrames = std::stoi(argv[++index]);
        else if (index + 1 < argc && option == "--seed") simulatorSeed = static_cast<uint32_t>(std::stoul(argv[++index]));
        else if (index + 1 < argc && option == "--sd-dir") SD.root = argv[++index];
        else { std::cerr << "Unknown or incomplete option: " << option << "\n"; return 2; }
    }
    if (headlessFrames == 0 || headlessFrames < -1) {
        std::cerr << "Frame limit must be positive.\n";
        return 2;
    }
    sim::runtime.rng.seed(simulatorSeed);
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    if (flags >= 0) fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);

    setup();
    for (uint8_t index = 0; index < HERO_COUNT; ++index) initialLives[index] = heroes[index].lives;
    std::cout << "SIM_READY 240x135\n" << std::flush;
    bool seedRecorded = false;
    bool stoppedForDeath = false;
    while (sim::runtime.running) {
        pollCommands();
        if (!sim::runtime.running) break;
        if (sim::runtime.paused) {
            M5.update();
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }
        simulationBudgetMs += 33.0 * sim::runtime.speed;
        while (simulationBudgetMs >= 33.0) {
            if (sim::runtime.heldMove) Serial.inject(sim::runtime.heldMove);
            sim::runtime.now += 33;
            loop();
            if (!seedRecorded) {
                telemetryRecord("simulator_seed", "\"seed\":%u", simulatorSeed);
                seedRecorded = true;
            }
            simulationBudgetMs -= 33.0;
            if (stopOnDeath && heroDied()) { stoppedForDeath = true; break; }
        }
        renderedFrames++;
        if (stoppedForDeath || (headlessFrames >= 0 && renderedFrames >= headlessFrames)) break;
        if (headlessFrames < 0) std::this_thread::sleep_for(std::chrono::milliseconds(33));
    }
    saveProgress(sim::runtime.now);
    saveBank();
    while (telemetryQueue.size) telemetryFlush();
    std::cout << "SIM_DONE frames=" << renderedFrames << " reason="
              << (stoppedForDeath ? "death" : headlessFrames >= 0 && renderedFrames >= headlessFrames
                  ? "frame_limit" : "quit") << " game_ms=" << gameClock << "\n" << std::flush;
    return 0;
}
