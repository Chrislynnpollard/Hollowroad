#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <fstream>

static bool route(float ax,float ay,float bx,float by) {
    int a=navCellNear(nav,ax,ay),b=navCellNear(nav,bx,by);
    assert(a>=0 && b>=0);navBuild(nav,b);
    return nav.distance[a]!=NAV_UNREACHABLE;
}

int main(int argc,char **argv) {
    assert(argc==2);
    sim::runtime.output=argv[1];sim::runtime.nvs=std::filesystem::path(argv[1])/"save.bin";
    std::filesystem::create_directories(argv[1]);
    SD.root=(std::filesystem::path(__FILE__).parent_path().parent_path()/"sdcard").string();
    setup();randomSeed(49);
    progress.chunkX=0;progress.chunkY=-4;progress.worldTimeMs=0;
    insideShop=insideCave=insideTownBank=false;px=288;py=360;
    selectSurfaceWorldMap(0,-4);resetChunkRuntime(1000);updateGraveyard(1000,true);
    assert(atGraveyardMap() && !graveyardGateClosed && canWalk(288,336));
    Rat shadowCandidate{};shadowCandidate.enemyDefinition=ENEMY_WOOD_RAT;
    assert(!shadowEncounter(shadowCandidate,2));
    for(int x=176;x<=288;++x)assert(canWalk(x,316)); // Patrol and retreat clear props.
    // His home is scenery with permanent collision, never a player interior.
    for(uint32_t clock:{0u,DAY_PHASE_DAY_MS,DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+10000,
                       DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+DAY_PHASE_NIGHT_MS}) {
        progress.worldTimeMs=clock;px=176;py=304;
        assert(canWalk(px,py) && !canWalk(176,300));
        assert(interactWithGraveyardStory());
        assert(!insideShop && !insideCave && !insideTownBank);
    }
    progress.worldTimeMs=0;px=288;py=360;
    for (int i=0;i<SURFACE_ENEMY_COUNT;++i) assert(!rats[i].alive);
    assert(route(288,312,288,680));
    for (int i=0;i<ENCOUNTER_COUNT;++i) {
        assert(encounters[i].enemyDefinition==((i==1 || i==4 || i==7)?ENEMY_BONE_STALKER:ENEMY_GRAVE_REVENANT));
        assert(!shadowEncounter(rats[i],i) && !isShadow(rats[i]));
        assert(canWalk(encounters[i].x,encounters[i].y));
        assert(route(288,312,encounters[i].x,encounters[i].y));
        assert(rats[i].level==16+i);
    }
    // Continuous movement can enter and exit the open gate.
    float x=288,y=312;movePlayer(x,y,0,48);assert(y==360);
    progress.worldTimeMs=DAY_PHASE_DAY_MS;
    updateGraveyard(2000);float gx,gy;
    assert(graveyardEscapeGoal(gx,gy) && gx==288 && gy==312);
    assert(graveyardKeeperX()==224);
    rosterVisitor.visible=true;visitorUntil=999999;
    updateRosterVisitor(2000);assert(!rosterVisitor.visible);
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS-1;
    assert(graveyardKeeperX()>=287);
    // Closure never embeds a visitor in the collision strip.
    py=339;progress.worldTimeMs++;
    updateGraveyard(3000);
    assert(graveyardGateClosed && py==342 && canWalk(px,py));
    assert(graveyardKeeperVisible() && graveyardKeeperX()==288);
    assert(!canWalk(288,336));
    assert(!route(288,360,288,312));
    assert(route(280,756,280,12)); // Exterior road bypass survives closure.
    assert(route(12,168,756,168) && route(280,756,756,168));
    assert(route(88,376,680,680));
    for (int i=0;i<ENCOUNTER_COUNT;++i) assert(route(288,360,encounters[i].x,encounters[i].y));
    x=288;y=360;movePlayer(x,y,0,-60);assert(y>=342);
    x=288;y=312;movePlayer(x,y,0,60);assert(y<=328);
    // Check every lattice point: optimized nav and collision agree, including gate.
    for (int cell=0;cell<NAV_CELLS;++cell)
        assert(bool(nav.flags[cell]&NAV_OPEN)==canWalk(navCellX(cell),navCellY(cell)));
    int risen=0,disturbed=0;px=280;py=504;
    for (uint32_t now=3100;now<180000;now+=100) {
        progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+now-3000;
        uint32_t priorRising[ENCOUNTER_COUNT];memcpy(priorRising,graveyardRisingAt,sizeof(priorRising));
        bool before[ENCOUNTER_COUNT];for(int i=0;i<ENCOUNTER_COUNT;++i)before[i]=rats[i].alive;
        updateGraveyard(now);
        int count=0,fast=0,slow=0;
        for(int i=0;i<ENCOUNTER_COUNT;++i) {
            count+=rats[i].alive || graveyardRisingAt[i];
            if(rats[i].alive || graveyardRisingAt[i]) {
                if(rats[i].enemyDefinition==ENEMY_BONE_STALKER)++fast;else ++slow;
            }
            if(graveyardRisingAt[i]) {++disturbed;assert(!rats[i].alive);}
            if(rats[i].alive && !before[i]) {
                ++risen;assert(rats[i].attackAt>now);
                assert(priorRising[i] && now-priorRising[i]>=GRAVEYARD_RISE_MS);
            }
        }
        assert(count<=GRAVEYARD_MAX_ACTIVE && fast<=1 && slow<=2);
        if(graveyardKeeperVisible()) {
            assert(count==0 && canWalk(graveyardKeeperX(),graveyardKeeperY()));
        } else assert(graveyardKeeperX()==176 && graveyardKeeperY()==304);
        if (now==100000) for(int i=0;i<ENCOUNTER_COUNT;++i) {
            rats[i].alive=false;rats[i].respawnAt=now+30000;
        }
    }
    assert(risen>=3 && disturbed>0);
    assert(!graveyardKeeperVisible());
    rosterVisitor.visible=true;visitorUntil=999999;
    updateRosterVisitor(180000);assert(!rosterVisitor.visible);
    px=288;py=316;
    assert(!interactWithGraveyardStory()); // No invisible keeper at the gate.
    NightArtLight lights[MAX_NIGHT_ART_LIGHTS];
    assert(nightArtLights(lights,168,280,180000)==0); // Lantern went inside too.
    px=280;py=504;
    // Autonomous heroes stay inside reachable grounds rather than seeking a
    // disconnected bank or walking through a locked gate.
    spawnRat(0,180000,true);rats[0].x=px+30;rats[0].y=py;
    assert(chooseGoal(gx,gy) && gy>342 && gy<700 && route(px,py,gx,gy));
    float beforeX=rats[0].x;invulnerableUntil=0;updateRats(180001,.1f);
    assert(fabsf(rats[0].x-beforeX)<=GRAVEYARD_REVENANT_SPEED*.1f+.01f && HERO_SPEED>GRAVEYARD_REVENANT_SPEED);
    // Cached enemies disappear immediately when revisiting in daylight.
    assert(cacheCurrentChunkRuntime());
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+DAY_PHASE_NIGHT_MS;selectSurfaceWorldMap(0,-4);
    assert(loadChunkRuntime(190000));
    assert(!graveyardGateClosed && route(288,360,288,312));
    for(int i=0;i<ENCOUNTER_COUNT;++i)assert(!rats[i].alive && !graveyardRisingAt[i]);
    updateRats(999999,0);for(int i=0;i<ENCOUNTER_COUNT;++i)assert(!rats[i].alive);
    // Restoring a cached nav map must honor the current gate phase.
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS;
    selectSurfaceWorldMap(0,-4);initNavForCurrentChunk();assert(!route(288,360,288,312));
    progress.worldTimeMs=0;selectSurfaceWorldMap(0,-4);initNavForCurrentChunk();assert(route(288,360,288,312));
    Rat r{};r.enemyDefinition=ENEMY_GRAVE_REVENANT;r.direction=2;
    assert(ratPose(r,0)==ASSET_GRAVE_REVENANT_SOUTH_IDLE);
    r.biteAt=100;assert(ratPose(r,720)==ASSET_GRAVE_REVENANT_SOUTH_IDLE);
#ifdef HOLLOWROAD_SD_ART
    equipmentPack.close();equipmentCache.clear();SD.root=std::string(argv[1])+"/missing";
    equipmentRetryAt=0;sim::runtime.now+=4000;r.direction=0;
    assert(ratPose(r,0)==ASSET_GRAVE_REVENANT_SOUTH_IDLE);
    assert(spritePixels(ASSET_GRAVEYARD_GATE_CLOSED) && spritePixels(ASSET_GRAVEYARD_FENCE_H));
#endif
    // Actual firmware-rendered review frames (the Python runner saves PNGs).
    auto frameOut=[&](const char *name,uint32_t clock,float heroX,float heroY,bool rising=false){
        progress.worldTimeMs=clock;selectSurfaceWorldMap(0,-4);px=heroX;py=heroY;
        updateGraveyard(200000,true);messageUntil=0;hasRendered=false;textOnlyMode=false;
        if(rising){rats[1].alive=false;graveyardRisingAt[1]=197500;}
        render(200000);
        std::ofstream out(std::string(argv[1])+"/"+name+".ppm",std::ios::binary);
        out<<"P6\n"<<SCREEN_W<<" "<<SCREEN_H<<"\n255\n";
        for(int y=0;y<SCREEN_H;++y)for(int x=0;x<SCREEN_W;++x){
            uint16_t c=sim::swapColor(pixels[y*pixelStride+x]);
            char rgb[]={char((c>>11)*255/31),char(((c>>5)&63)*255/63),char((c&31)*255/31)};out.write(rgb,3);
        }
    };
    frameOut("gate_day",0,288,358);
    frameOut("keeper_retreat",DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+3000,224,336);
    frameOut("shack_day",0,176,324);
    frameOut("gate_night",DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+10000,288,358);
    frameOut("shack_locked",DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+10000,176,324);
    progress.nightFlags|=NIGHT_TORCH_OWNED;
    spawnRat(0,199000,true);rats[0].x=320;rats[0].y=504;
    frameOut("grounds_night",DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+10000,280,504);
    frameOut("rising",DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+10000,320,440,true);
    puts("PASS: graveyard day/night, closure, nav, cooldowns, emergence, limits, AI, cache and art");
}
