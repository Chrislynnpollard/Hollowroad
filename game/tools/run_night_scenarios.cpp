// Run the actual setup()/loop() without screen-file I/O; no duplicate game rules.
#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <cstdio>

int main(int argc,char **argv) {
    assert(argc==4);
    std::filesystem::path directory=argv[1];std::filesystem::create_directories(directory);
    const std::string scenario=argv[2];unsigned seed=std::stoul(argv[3]);
    sim::runtime.nvs=directory/(scenario+"_"+std::to_string(seed)+".nvs");
    if(std::filesystem::exists(sim::runtime.nvs)) {
        fprintf(stderr,"Use a fresh output directory; scenario saves are never overwritten.\n");return 2;
    }
    sim::runtime.rng.seed(seed);setup();telemetryEnabled=false;
    uint32_t duration=48*60000;
    if(scenario!="fresh") {
        duration=10*60000;
        progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS/2;
        progress.hp=maxPlayerHp();progress.logs=scenario=="low_fuel"?1:12;
        progress.gold=scenario=="torch"?90:0;
        progress.clothChestTier=1;progress.shieldTier=2;progress.swordTier=2;
        progress.bowTier=1;progress.arrows=100;
        preferredSkill=scenario=="torch"?PREFER_RANGED:PREFER_ATTACK;
        progress.style=preferredCombatStyle(preferredSkill);
        px=WORLD_SPAWN_X;py=WORLD_SPAWN_Y;
    }
    unsigned deaths=0,purchases=0,logsBurned=0,torchTransitions=0;
    uint32_t seated=0,shop=0,held=0,night=0;
    uint32_t previousXp=0;
    bool oldOwned=torchOwned(),oldHeld=torchInHand();uint16_t oldLogs=progress.logs;
    std::ofstream trace(directory/(scenario+"_"+std::to_string(seed)+".jsonl"));
    for(uint32_t now=33;now<=duration;now+=33) {
        sim::runtime.now=now;loop();
        uint32_t xp=progress.woodcutXp+progress.foragingXp;
        for(auto amount:progress.skillXp)xp+=amount;
        if(xp<previousXp)deaths++;
        previousXp=xp;
        if(torchOwned() && !oldOwned)purchases++;
        if(torchInHand()!=oldHeld)torchTransitions++;
        if(oldLogs>progress.logs && usingCampfire())logsBurned+=oldLogs-progress.logs;
        if(usingCampfire())seated+=33;
        if(insideShop)shop+=33;
        if(torchInHand())held+=33;
        if(dayNightNeedsShelter(dayNightState(progress.worldTimeMs)))night+=33;
        if(now%60000<33 || torchOwned()!=oldOwned || torchInHand()!=oldHeld) {
            trace << "{\"ms\":" << now << ",\"clock\":" << progress.worldTimeMs
                << ",\"phase\":\"" << dayPhaseName(dayNightState(progress.worldTimeMs).phase)
                << "\",\"goal\":\"" << telemetryGoal << "\",\"reason\":\"" << telemetryReason
                << "\",\"hp\":" << (int)progress.hp << ",\"gold\":" << progress.gold
                << ",\"logs\":" << progress.logs << ",\"torch\":" << torchOwned()
                << ",\"held\":" << torchInHand() << ",\"at_fire\":" << usingCampfire()
                << ",\"shop\":" << insideShop << ",\"x\":" << px << ",\"y\":" << py << "}\n";
        }
        oldOwned=torchOwned();oldHeld=torchInHand();oldLogs=progress.logs;
    }
    std::string summary="{\"scenario\":\""+scenario+"\",\"seed\":"+std::to_string(seed)
        +",\"minutes\":"+std::to_string(duration/60000)
        +",\"deaths\":"+std::to_string(deaths)+",\"torch_purchases\":"+std::to_string(purchases)
        +",\"torch_transitions\":"+std::to_string(torchTransitions)
        +",\"campfire_seconds\":"+std::to_string(seated/1000)+",\"shop_seconds\":"+std::to_string(shop/1000)
        +",\"torch_seconds\":"+std::to_string(held/1000)+",\"dark_seconds\":"+std::to_string(night/1000)
        +",\"logs_burned\":"+std::to_string(logsBurned)+"}";
    std::ofstream(directory/(scenario+"_"+std::to_string(seed)+"_summary.json"))<<summary<<"\n";
    puts(summary.c_str());
}
