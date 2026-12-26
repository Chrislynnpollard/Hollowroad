#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>

int main(int argc,char **argv) {
    auto output=std::filesystem::path(argc>1?argv[1]:"/tmp/idleatom-mossgate");
    SD.root=output/"sd";
    sim::runtime.output=output;sim::runtime.nvs=output/"save.nvs";std::filesystem::create_directories(output);setup();
    gameClock=sim::runtime.now=10000;
    progress.chunkX=0;progress.chunkY=-2;selectWorldMap(0,-2);navInit(nav);
    px=WORLD_SPAWN_X;py=WORLD_SPAWN_Y;
    progress.worldTimeMs=0;progress.gold=0;progress.discoveryFlags=0;
    progress.skillXp[SKILL_ATTACK]=progress.skillXp[SKILL_DEFENCE]=0;progress.style=STYLE_MELEE;
    challengeDrive.journey=CHALLENGE_EXPLORE_TIER2;challengeDrive.exploreUntil=gameClock;
    float gx=0,gy=0;assert(!mossgateJourneyReady());chooseChallengeTravel(gx,gy);
    assert(challengeDrive.journey==CHALLENGE_RETURN_HOME);
    progress.skillXp[SKILL_ATTACK]=xpTable[24];progress.skillXp[SKILL_DEFENCE]=xpTable[16];
    progress.skillXp[SKILL_HITPOINTS]=xpTable[24];progress.hp=maxPlayerHp();
    progress.style=STYLE_MELEE;preferredSkill=PREFER_ATTACK;progress.swordTier=2;progress.clothChestTier=1;
    progress.nightFlags=NIGHT_TORCH_OWNED;progress.apples=5;progress.learnedSpells=3;progress.woodlandBalm=progress.emberDust=10;
    assert(mossgateJourneyReady());challengeDrive.journey=CHALLENGE_EXPLORE_TIER2;
    chooseChallengeTravel(gx,gy);assert(challengeDrive.journey==CHALLENGE_SEEK_MOSSGATE && gx==280 && gy==0);
    nextBankVisitAt=nextShopVisitAt=nextCaveVisitAt=gameClock+10000000;
    insideShop=insideTownBank=insideCave=resting=seekingShop=seekingBank=seekingCraft=seekingCave=false;
    for(int step=0;step<10000 && !(progress.discoveryFlags&MOSSGATE_REACHED);step++) {
        for(auto &rat:rats){rat.alive=false;rat.respawnAt=gameClock+10000000;}
        sim::runtime.now+=80;gameClock=sim::runtime.now;
        updateHero(.08f,0,0);
    }
    if(!(progress.discoveryFlags&MOSSGATE_REACHED))fprintf(stderr,"route stalled chunk %d,%d at %.1f,%.1f journey %u goal %s/%s\n",progress.chunkX,progress.chunkY,px,py,challengeDrive.journey,telemetryGoal,telemetryReason);
    assert(atTownBankChunk() && (progress.discoveryFlags&MOSSGATE_REACHED));
    auto flags=progress.discoveryFlags;uint32_t gold=progress.gold;
    updateMossgateArrival(gameClock+1000);assert(flags==progress.discoveryFlags && gold==progress.gold);
    px=mossgate.arrivalX;py=mossgate.arrivalY;
    for(auto &rat:rats)rat={};rats[0].alive=rats[0].engaged=true;rats[0].hp=10;rats[0].x=px+5;rats[0].y=py;
    updateRats(gameClock,.08f);assert(!rats[0].engaged && nearestRatInRange()<0);
    progress.hp=2;assert(chooseMossgateRecovery(gx,gy) && gx==SHOP_DOOR_X && gy==SHOP_DOOR_Y);
    enterShop(gameClock);assert(updateMossgateInn(gameClock,false));
    updateVitals(gameClock+3000);assert(progress.hp==2); // no food or incidental healing during supper
    assert(updateMossgateInn(gameClock+5000,false));
    assert(progress.hp==maxPlayerHp() && progress.gold==gold && (progress.discoveryFlags&MOSSGATE_INN_WELCOME));
    progress.hp=2;assert(!mossgateInnAffordable());assert(!updateMossgateInn(gameClock+6000,false));
    progress.gold=100;assert(updateMossgateInn(gameClock+6000,false));
    assert(!updateMossgateInn(gameClock+6500,true) && progress.gold==100); // cancellation is free
    assert(updateMossgateInn(gameClock+7000,false));updateMossgateInn(gameClock+12000,false);
    assert(progress.hp==maxPlayerHp() && progress.gold==75);
    // Dusk, night and dawn stays allow a fully healthy hero to sleep until day.
    uint32_t eveningTimes[]={DAY_PHASE_DAY_MS+1000,DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000,
        DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+DAY_PHASE_NIGHT_MS+1000};
    for(uint32_t evening:eveningTimes) {
        progress.worldTimeMs=evening;progress.hp=maxPlayerHp();progress.gold=100;mossgateInnStartedAt[runtimeHero]=0;
        mossgateInnSleeping[runtimeHero]=false;
        insideShop=false;assert(chooseMossgateRecovery(gx,gy));insideShop=true;
        uint32_t start=gameClock+20000;
        assert(updateMossgateInn(start,false));updateMossgateInn(start+4999,false);
        assert(progress.worldTimeMs==evening && progress.gold==100);
        assert(!updateMossgateInn(start+4999,true)); // unfinished sleep never skips time
        assert(progress.worldTimeMs==evening && progress.gold==100);
        assert(updateMossgateInn(start+6000,false));updateMossgateInn(start+11000,false);
        assert(progress.worldTimeMs==evening && progress.hp==maxPlayerHp() && progress.gold==75);
    }
    progress.worldTimeMs=0;wakeMossgateInnSleepers();innHandoffHero=HERO_COUNT;
    assert(!updateMossgateInn(gameClock+40000,false)); // full health in daytime needs no stay
    progress.hp=2;progress.worldTimeMs=123456;progress.gold=100;
    assert(updateMossgateInn(gameClock+40000,false));updateMossgateInn(gameClock+45000,false);
    assert(progress.worldTimeMs==123456 && progress.hp==maxPlayerHp() && progress.gold==75);
    saveProgress(gameClock+12000);progress.discoveryFlags=0;assert(loadProgress());
    assert((progress.discoveryFlags&(MOSSGATE_REACHED|MOSSGATE_INN_WELCOME))==(MOSSGATE_REACHED|MOSSGATE_INN_WELCOME));
    insideShop=false;px=mossgate.monumentX;py=mossgate.monumentY;
    for(auto &rat:rats)rat={};
    mossgateArrivalUntil=0;
    struct Scene {const char *name;float x,y;};
    Scene scenes[]={{"gate",144,208},{"square",304,300},{"monument",390,490}};
    for(int night=0;night<2;night++)for(const auto &scene:scenes) {
        px=scene.x;py=scene.y;
        progress.worldTimeMs=night?DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000:0;
        sim::runtime.output=output/(std::string(scene.name)+(night?"_night":"_day"));
        std::filesystem::create_directories(sim::runtime.output);render(gameClock+12000+night*150);
    }
    assert(challengeJourneyForLoadedChunk(0,-3)==CHALLENGE_SEEK_MOSSGATE);
    assert(challengeJourneyForLoadedChunk(2,-3)==CHALLENGE_EXPLORE_MOSSGATE);
    challengeDrive.journey=CHALLENGE_RETURN_HOME;assert(chooseChallengeTravel(gx,gy) && gx==0 && gy==168);
    puts("PASS: earned autonomous Mossgate journey, arrival once, sanctuary, welcome/paid inn, cancellation and saved milestones.");
}
