#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
int main() {
    char temp[]="/tmp/hr-keeper-XXXXXX";assert(mkdtemp(temp));
    sim::runtime.nvs=std::filesystem::path(temp)/"save.nvs";SD.root=temp;
    setup();progress.chunkX=0;progress.chunkY=-4;progress.worldTimeMs=0;
    insideShop=insideTownBank=insideCave=false;
    selectSurfaceWorldMap(0,-4);resetChunkRuntime(1000);updateGraveyard(1000,true);
    resetKeeperDemand();preferredSkill=PREFER_WOODCUTTING;progress.axeTier=1;
    progress.logs=0;px=288;py=360;
    float gx,gy;assert(chooseKeeperWorkGoal(gx,gy));
    assert(chopTarget>=0 && worldProps[chopTarget].y>341);
    // All six new trees have a reachable chopping position from the gate.
    int trees=0;
    for(int i=0;i<WORLD_PROP_COUNT;++i) {
        if(worldProps[i].asset!=ASSET_TREE_DEAD || worldProps[i].y<=341)continue;
        ++trees;float x,y;assert(treeApproach(i,x,y));
        int start=navCellNear(nav,288,312),end=navCellNear(nav,x,y);
        assert(start>=0 && end>=0);navBuild(nav,end);assert(nav.distance[start]!=NAV_UNREACHABLE);
    }
    assert(trees==6);
    px=graveyardKeeperX();py=graveyardKeeperY();progress.logs=7;progress.gold=100;
    assert(!deliverKeeperWood() && progress.logs==7 && progress.gold==100);
    progress.logs=10;challengeDrive.journey=CHALLENGE_SEEK_KEEPER;
    assert(deliverKeeperWood());assert(progress.logs==2 && progress.gold==200);
    assert(challengeDrive.journey==CHALLENGE_RETURN_HOME);
    keeperDemandLoaded=false;assert(!keeperDemandAvailable()); // Reload persisted shared quota.
    progress.logs=10;assert(!deliverKeeperWood() && progress.logs==10 && progress.gold==200);
    resetKeeperDemand();progress.worldTimeMs=DAY_PHASE_DAY_MS;
    px=graveyardKeeperX();py=graveyardKeeperY();assert(!deliverKeeperWood());
    px=288;py=360;chopTarget=100;assert(graveyardEscapeGoal(gx,gy) && chopTarget==-1);
    progress.worldTimeMs=0;px=graveyardKeeperX();py=graveyardKeeperY();assert(deliverKeeperWood());
    progress.logs=10;resetKeeperDemand();px=176;py=304;assert(!deliverKeeperWood());
    // An active errand routes north, then returns home when daylight ends.
    progress.chunkY=-2;challengeDrive.journey=CHALLENGE_SEEK_KEEPER;
    assert(chooseChallengeTravel(gx,gy) && gy==0);
    progress.worldTimeMs=DAY_PHASE_DAY_MS;assert(chooseChallengeTravel(gx,gy) && gy==768);
    assert(challengeDrive.journey==CHALLENGE_RETURN_HOME);
    // Real movement and woodcutting complete a fresh job from inside the gate.
    progress.chunkY=-4;progress.worldTimeMs=0;progress.logs=0;progress.gold=100;
    for(auto &xp:progress.skillXp)xp=xpTable[20];progress.hp=maxPlayerHp();
    selectSurfaceWorldMap(0,-4);resetChunkRuntime(gameMillis());updateGraveyard(gameMillis(),true);
    resetKeeperDemand();challengeDrive.journey=CHALLENGE_SEEK_KEEPER;
    px=288;py=360;manualControl=false;
    resting=seekingShop=seekingBank=seekingCraft=seekingCave=false;
    for(int tick=0;tick<7200 && keeperDemandAvailable();++tick) {
        gameClock+=50;sim::runtime.now+=50;
        updateHero(.05f,0,0);updateWoodcutting(gameMillis());collectItems(gameMillis());
    }
    assert(!keeperDemandAvailable() && progress.gold==200);
    puts("PASS: keeper payment, shared persistent quota, day-only delivery, reachable trees and travel");
}
