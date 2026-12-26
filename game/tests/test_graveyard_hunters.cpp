#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <cstdio>

int main() {
    char temporary[]="/tmp/hr-grave-hunters-XXXXXX";assert(mkdtemp(temporary));
    sim::runtime.nvs=std::filesystem::path(temporary)/"save.nvs";SD.root=temporary;
    setup();progress.chunkX=0;progress.chunkY=-4;
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+10000;
    insideShop=insideTownBank=insideCave=false;
    selectSurfaceWorldMap(0,-4);resetChunkRuntime(1000);updateGraveyard(1000,true);
    invulnerableUntil=0;
    assert(GRAVEYARD_REVENANT_SPEED<HERO_SPEED && GRAVEYARD_STALKER_SPEED>HERO_SPEED);
    assert(GRAVEYARD_STALKER_SPEED<HERO_SPEED*ROAD_SPEED_MULTIPLIER);
    const float safeSpots[][2]={{247,380},{88,504},{680,680}};
    uint32_t now=2000;
    for(const auto &point:safeSpots) {
        for(auto &enemy:rats)enemy.alive=false;
        for(auto &search:graveyardSearch)search={};
        px=point[0];py=point[1];assert(canWalk(px,py));
        spawnRat(1,now,true);Rat &hunter=rats[1];
        assert(hunter.enemyDefinition==ENEMY_BONE_STALKER && !isShadow(hunter));
        bool found=false;
        for(int tick=0;tick<3600;++tick) {
            now+=50;float oldX=hunter.x,oldY=hunter.y;
            updateRats(now,.05f);
            assert(canWalk(hunter.x,hunter.y) && graveyardGroundPoint(hunter.x,hunter.y));
            assert(hypotf(hunter.x-oldX,hunter.y-oldY)<=GRAVEYARD_STALKER_SPEED*.05f+.01f);
            if(hunter.engaged && hypotf(hunter.x-px,hunter.y-py)<18){found=true;break;}
        }
        assert(found); // A stationary hero cannot indefinitely hide at these old refuges.
    }
    // Memory records the last sighting, not the hero's unseen new position.
    float seenX=graveyardSearch[1].lastX,seenY=graveyardSearch[1].lastY;
    px=88;py=376;now+=50;updateRats(now,.05f);
    assert(graveyardSearch[1].tracking);
    assert(graveyardSearch[1].lastX==seenX && graveyardSearch[1].lastY==seenY);
    now+=GRAVEYARD_MEMORY_MS+1;updateRats(now,0);
    assert(!graveyardSearch[1].tracking && !rats[1].engaged);
    // No pursuit through a closed gate or onto the exterior bypass.
    px=288;py=316;
    for(int tick=0;tick<2000;++tick) {
        now+=50;updateRats(now,.05f);
        assert(!rats[1].engaged && graveyardGroundPoint(rats[1].x,rats[1].y));
    }
    // The original slow enemy still obeys its grave leash.
    rats[1].alive=false;spawnRat(0,now,true);px=680;py=680;
    float x=rats[0].x,y=rats[0].y;updateRats(now,.1f);
    assert(!rats[0].engaged && rats[0].x==x && rats[0].y==y);
    // Cached transient hunting intent must not survive a load or dawn.
    graveyardSearch[1].tracking=true;updateGraveyard(now,true);
    assert(!graveyardSearch[1].initialized);
    spawnRat(1,now,true);
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+DAY_PHASE_NIGHT_MS;
    updateGraveyard(now+1);
    assert(!rats[0].alive && !rats[1].alive && !graveyardSearch[1].initialized);
    assert(memcmp(stalkerEnemyPalette,swappedPalette,sizeof(swappedPalette))!=0);
    puts("PASS: distinct slow/fast types, wide search, obstacle routes, remembered sighting, fence, reset and palette");
}
