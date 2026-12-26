#ifdef CARDPUTER_HOLLOWROAD
#include "cardputer_test_sd.h"
#endif
#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>

int main(int argc,char **argv) {
    assert(argc==2);
    sim::runtime.output=argv[1]; sim::runtime.nvs=sim::runtime.output/"save.nvs";
    std::filesystem::create_directories(sim::runtime.output);
#ifdef CARDPUTER_HOLLOWROAD
    SD.root=(sim::runtime.output/"sd").string();
#endif
    setup();
    BowVisual wrap; wrap.active=true; wrap.started=UINT32_MAX-100;
    assert(bowDrawing(wrap,20)); assert(!bowVisualActive(wrap,2000));
    progress.style=STYLE_RANGED; progress.bowTier=2; progress.arrows=100;
    insideShop=insideTownBank=insideCave=false;
    spellCast={}; px=60; py=80; direction=1; runtimeHero=activeHero=0;
    memset(packedEquipment,0,sizeof(packedEquipment)); progress.nightFlags=0;
    Rat &target=rats[0]; target.alive=true; target.x=150; target.y=80; target.hp=255;
    playerAttackAt=0;
    sim::runtime.now = 1000;
    playerAttack(1000,0);
    assert(progress.arrows==99 && bowVisuals[0].active);
    assert(bowVisuals[0].started==1000 && bowVisuals[0].target==0);
    uint32_t cooldown=playerAttackAt;
    playerAttack(1001,0); assert(progress.arrows==99 && playerAttackAt==cooldown);
    auto rng=sim::runtime.rng;
    for(int facing=0;facing<4;facing++) {
        static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
        direction=facing; px=120-dx[facing]*35; py=78-dy[facing]*22;
        target.x=120+dx[facing]*35; target.y=78+dy[facing]*22; target.alive=true;
        bowVisuals[0]={true,true,false,3000,px,py-12,target.x,target.y-8,progress.chunkX,progress.chunkY,0};
        playerAttackStartedAt=3000; progress.arrows=99;
        for(int step=0;step<24;step++) {
            uint32_t now=3000+step*40; gameClock=sim::runtime.now=now;
            frame.fillScreen(0x1925);
            blitWorld(ASSET_RAT_SOUTH_IDLE,target.x,target.y,0,0);
            drawPlayer(heroPose(now),px,py,0,0,now);
            drawArrowEffects(now,0,0);
            char name[80]; snprintf(name,sizeof(name),"bow_%d_%02d.rgb565",facing,step);
            std::ofstream output(sim::runtime.output/name,std::ios::binary);
            output.write((char*)frame.getBuffer(),frame.bufferLength());
        }
    }
    assert(rng==sim::runtime.rng && progress.arrows==99);
    // A projectile is a small object, never a line spanning the target distance.
    bowVisuals[0]={true,true,false,5000,20,60,210,60,progress.chunkX,progress.chunkY,0};
    target.alive=false; // Killing shots must still have a visible flight and impact.
    for(uint32_t age:{BOW_DRAW_MS+40,ARROW_IMPACT_MS,ARROW_IMPACT_MS+300}) {
        frame.fillScreen(0); drawArrowEffects(5000+age,0,0);
        size_t count=0; auto *p=(uint16_t*)frame.getBuffer();
        for(size_t i=0;i<frame.bufferLength()/2;i++) count+=p[i]!=0;
        assert(count>0 && count<80);
    }
    frame.fillScreen(0); drawArrowEffects(5000+ARROW_END_MS,0,0);
    auto *p=(uint16_t*)frame.getBuffer();
    for(size_t i=0;i<frame.bufferLength()/2;i++) assert(p[i]==0);
    // Wrong-map shots cannot leak into another chunk or interior.
    bowVisuals[0].chunkX++;
    frame.fillScreen(0); drawArrowEffects(5400,0,0);
    for(size_t i=0;i<frame.bufferLength()/2;i++) assert(p[i]==0);
    bowVisuals[0].chunkX--;
    bowVisuals[0].hit=false;
    frame.fillScreen(0); drawArrowEffects(5400,0,0);
    size_t missPixels=0;
    for(size_t i=0;i<frame.bufferLength()/2;i++) missPixels+=p[i]!=0;
    assert(missPixels>0 && missPixels<80);
    // Full render must invalidate its cache for flight and for effect expiry.
    hasRendered=false; sim::runtime.now=5320; render(20000); uint32_t first=lastSignature;
    sim::runtime.now=5360; render(20160); assert(first!=lastSignature);
    first=lastSignature; sim::runtime.now=5000+ARROW_END_MS; render(25000); assert(first!=lastSignature);
    bowVisuals[1]=bowVisuals[0]; bowVisuals[1].started=7000;
    assert(bowVisualActive(bowVisuals[1],7100) && !bowVisualActive(bowVisuals[0],7100));
    // A second accelerated attack must not restart a still-visible arrow.
    bowVisuals[0]={true,true,false,millis(),px,py-12,target.x,target.y-8,progress.chunkX,progress.chunkY,0};
    auto started=bowVisuals[0].started;
    playerAttackAt=0; target.alive=true; target.hp=255;
    auto arrowsBefore=progress.arrows;
    playerAttack(30000,0);
    assert(progress.arrows==arrowsBefore-1 && bowVisuals[0].started==started);
    assert(runestoneImpactActive(1000,1200));
    assert(!runestoneImpactActive(1200,1200));
    assert(!runestoneImpactActive(1201,1200));
    assert(!runestoneImpactActive(1000,40000000)); // previous boot's saved deadline
    assert(!runestoneImpactActive(1000,0));
    assert(runestoneImpactActive(UINT32_MAX-50,100));
    resetChunkRuntime(6200);
    for(auto &shot:bowVisuals) assert(!shot.active);
}
