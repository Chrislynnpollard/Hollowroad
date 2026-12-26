#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <assert.h>
#include <set>

static uint64_t capture(const char *stage, int index, uint32_t now) {
    gameClock=sim::runtime.now=now;
    auto rng=sim::runtime.rng;
    render(now);
    assert(rng==sim::runtime.rng); // Presentation must not change loot/combat rolls.
    char name[80]; snprintf(name,sizeof(name),"%s_%03d.rgb565",stage,index);
    std::ofstream output(sim::runtime.output/name,std::ios::binary);
    output.write((char*)frame.getBuffer(),frame.bufferLength());
    uint64_t hash=1469598103934665603ULL;
    for (size_t i=0;i<frame.bufferLength();i++) hash=(hash^((uint8_t*)frame.getBuffer())[i])*1099511628211ULL;
    return hash;
}

int main(int argc,char **argv) {
    assert(argc==3);
    sim::runtime.output=argv[1]; sim::runtime.nvs=argv[2];
    std::filesystem::create_directories(sim::runtime.output); setup();
    assert(woodcutSwingDelay(1,false)==850 && woodcutSwingDelay(2,false)==720);
    assert(woodcutSwingDelay(2,true)==650);
    GatherVisual wrap{GATHER_CHOP,UINT32_MAX-50,-1,0,0,0,0};
    assert(gatherActive(wrap,20) && !gatherActive(wrap,500));
    for (auto &enemy:rats) enemy.alive=false;
    progress.axeTier=2; progress.clothChestTier=progress.clothPantsTier=1;
    progress.woodcutXp=xpTable[15]; progress.hp=maxPlayerHp();
    int tree=-1, crowd=10000;
    for (int i=0;i<WORLD_PROP_COUNT;i++) {
        auto &p=worldProps[i];
        if (treeTier(p.asset)==TREE_OAK && p.x>180 && p.x<600 && p.y>320 && p.y<650
            && canWalk(p.x-20,p.y)) {
            int nearby=0;
            for (int j=0;j<WORLD_PROP_COUNT;j++) {
                const auto &other=worldProps[j];
                if (isChoppableTree(other.asset) && abs(other.x-(p.x-20))<38
                    && other.y>p.y && other.y<p.y+65) nearby++;
            }
            if (nearby<crowd) {tree=i;crowd=nearby;}
        }
    }
    assert(tree>=0); chopTarget=tree; px=worldProps[tree].x-20; py=worldProps[tree].y;
    nextChopAt=1000; uint32_t xp=progress.woodcutXp;
    std::set<uint64_t> frames;
    for (int i=0;i<105;i++) {
        uint32_t now=1000+i*40; gameClock=sim::runtime.now=now;
        updateWoodcutting(now);
        if (i==0) assert(nextChopAt==1720 && treeStates[tree].hits==1);
        frames.insert(capture("woodcut",i,now));
    }
    assert(treeStates[tree].chopped && progress.woodcutXp>xp && chopTarget==-1);
    assert(!treeFallActive(treeFallVisual,5160) && frames.size()>25);
    int logDrops=0; for (auto &item:groundItems) if (item.active && item.type==ITEM_OAK_LOG) logDrops+=item.amount;
    assert(logDrops>0);
    xp=progress.woodcutXp; updateWoodcutting(5400); assert(progress.woodcutXp==xp);

    clearGatherVisuals(); playerAttackStartedAt=0;
    int herb=-1;
    for (int i=0;i<WORLD_PROP_COUNT;i++) if (isForageProp(worldProps[i].asset)
        && worldProps[i].asset!=ASSET_APPLE_TREE && canWalk(worldProps[i].x,forageApproachY(i))) {herb=i;break;}
    assert(herb>=0); px=worldProps[herb].x; py=forageApproachY(herb);
    gameClock=sim::runtime.now=6000; updateOutdoorForaging(6000);
    assert(!forageStates[herb].active && gatherVisual.kind==GATHER_FORAGE);
    float oldX=px,oldY=py; updateHero(.033f,0,0);
    assert(px==oldX && py==oldY); // A short, interruptible gathering pause.
    frames.clear();
    for (int i=0;i<14;i++) frames.insert(capture("forage",i,6000+i*40));
    assert(frames.size()>3);

    clearGatherVisuals(); progress.style=STYLE_MAGIC; progress.staffTier=1;
    int rune=-1;
    for (int i=0;i<WORLD_PROP_COUNT;i++) if (isRunestoneProp(worldProps[i].asset)
        && worldProps[i].x>200 && worldProps[i].y>200
        && canWalk(worldProps[i].x,worldProps[i].y+30)) {rune=i;break;}
    assert(rune>=0); px=worldProps[rune].x; py=worldProps[rune].y+30; runestoneTarget=rune;
    playerAttackAt=7000; gameClock=sim::runtime.now=7000; updateRunestoneMining(7000);
    assert(runestoneHits[rune]==1 && gatherVisual.kind==GATHER_MINE);
    frames.clear();
    for (int i=0;i<14;i++) frames.insert(capture("mining",i,7000+i*40));
    assert(frames.size()>3);
    clearGatherVisuals(); beginGatherVisual(GATHER_FORAGE,-1,px,py,8000);
    resetChunkRuntime(8001); assert(gatherVisual.kind==GATHER_NONE && treeFallVisual.prop==-1);
    px=WORLD_SPAWN_X; py=WORLD_SPAWN_Y; gameClock=9000;
    beginGatherVisual(GATHER_FORAGE,-1,px,py,9000);
    oldY=py; updateHero(.033f,0,1); assert(py>oldY); // Manual movement interrupts the pause.
    puts("PASS: real harvesting/cadence, fall/forage/mining frames, RNG isolation, and interruptible transient effects.");
}
