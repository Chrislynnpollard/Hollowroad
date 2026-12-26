#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>

int main(int argc,char **argv) {
    auto output=std::filesystem::path(argc>1?argv[1]:"/tmp/idleatom-town-lamps");
    std::filesystem::create_directories(output);sim::runtime.output=output;sim::runtime.nvs=output/"save.nvs";
    setup();gameClock=sim::runtime.now=10000;
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000;
    progress.nightFlags=0;insideShop=insideCave=false;
    for(const auto &profile:frontierMaps) {
        progress.chunkX=profile.x;progress.chunkY=profile.y;selectWorldMap(profile.x,profile.y);navInit(nav);
        bool hasLamp=false;
        for(int i=0;i<WORLD_PROP_COUNT;i++)hasLamp|=worldProps[i].asset==ASSET_FRONTIER_LANTERN_POST;
        if(!hasLamp){assert(!atTownLamp());continue;}
        for(auto &enemy:rats)enemy={};
        px=WORLD_SPAWN_X;py=WORLD_SPAWN_Y;float gx=0,gy=0;
        progress.hp=maxPlayerHp();resting=false;seekingCampfireFuel=true;
        assert(chooseGoal(gx,gy));assert(resting && !seekingCampfireFuel);
        assert(nearestTownLamp(gx,gy,TOWN_LAMP_REST_RADIUS)>=0 && canWalk(gx,gy));
        int start=navCellNear(nav,px,py),goal=navCellNear(nav,gx,gy);navBuild(nav,goal);
        assert(start>=0 && goal>=0 && nav.distance[start]!=NAV_UNREACHABLE);
        px=gx;py=gy;walking=false;spellCast={};
        assert(atTownLamp() && usingCampfire() && calmCampPose(gameMillis()));
        assert(ambientLightLevel()>=150);
        progress.hp=maxPlayerHp()-2;progress.logs=3;progress.apples=3;
        lastRegenAt=gameMillis()-2200;nextEatAt=0;updateVitals(gameMillis());
        assert(progress.hp==maxPlayerHp()-1 && progress.logs==3 && progress.apples==3);
        // Torch owners can also select a local lamp when hurt.
        progress.nightFlags=NIGHT_TORCH_OWNED;progress.hp=1;resting=false;
        assert(chooseGoal(gx,gy) && resting && !seekingCampfireFuel);
        progress.nightFlags=0;
        int lamp=nearestTownLamp(px,py,TOWN_LAMP_REST_RADIUS);assert(lamp>=0);
        const auto post=worldProps[lamp];
        int cameraX=post.x-SCREEN_W/2,cameraY=post.y-VIEW_CENTER_Y;
        NightArtLight lights[MAX_NIGHT_ART_LIGHTS];
        auto rng=sim::runtime.rng;
        uint8_t count=nightArtLights(lights,cameraX,cameraY,gameMillis());
        bool found=false;
        for(int i=0;i<count;i++)if(lights[i].x==post.x+4-cameraX && lights[i].y==post.y-28-cameraY)found=true;
        assert(found && rng==sim::runtime.rng);
        frame.fillScreen(0xffff);applyAmbientLightToFrame(cameraX,cameraY,gameMillis());
        int x=post.x+4-cameraX,y=post.y-28-cameraY;
        auto sample=[&](int sx,int sy){return sim::swapColor(pixels[sy*pixelStride+sx]);};
        int darkest=31;
        for(int sy=HUD_H;sy<SCREEN_H-BAR_H;sy++)for(int sx=0;sx<SCREEN_W;sx++)darkest=std::min(darkest,(int)(sample(sx,sy)>>11));
        assert((sample(x,y)>>11)>darkest+10);
        assert(sample(0,0)==0xffff);
        progress.hp=maxPlayerHp()-2;resting=true;
        sim::runtime.output=output/profile.name;std::filesystem::create_directories(sim::runtime.output);
        render(gameMillis());
        px=post.x+100;py=post.y+100;
        assert(!atTownLamp() && !usingCampfire());
        progress.worldTimeMs=0;px=post.x+18;py=post.y+8;
        assert(!townLampsLit() && !usingCampfire() && !chooseTownLampGoal(gx,gy));
        progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000;
        insideCave=true;assert(!atTownLamp());insideCave=false;
        insideShop=true;assert(!atTownLamp());insideShop=false;
    }
    progress.chunkX=progress.chunkY=0;selectWorldMap(0,0);
    assert(!atTownLamp());
    puts("PASS: town lamp light, local night shelter, reachable rest, campfire healing without fuel/food, daytime/indoor exclusions.");
}
