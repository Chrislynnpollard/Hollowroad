#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <set>

int main(int argc, char **argv) {
    assert(argc == 3);
    sim::runtime.output=argv[1]; sim::runtime.nvs=argv[2];
    std::filesystem::create_directories(sim::runtime.output);
    setup();
    for (auto &enemy: rats) enemy.alive=false;
    int tree=wizardTreeIndex(); assert(tree>=0);
    float x=worldProps[tree].x,y=worldProps[tree].y+22;
    assert(canWalk(x,y));
    navInit(nav);
    int start=navCellNear(nav,WORLD_SPAWN_X,WORLD_SPAWN_Y),goal=navCellNear(nav,x,y);
    assert(start>=0 && goal>=0);navBuild(nav,goal);
    assert(nav.distance[start]!=NAV_UNREACHABLE);
    float tx=WORLD_SPAWN_X,ty=WORLD_SPAWN_Y;
    for(int step=0;step<20000 && hypotf(tx-x,ty-y)>7;step++) {
        float nx,ny;if(!navNextPoint(nav,tx,ty,x,y,nx,ny)) break;
        float dx=nx-tx,dy=ny-ty,d=hypotf(dx,dy);if(!d)break;
        float amount=fminf(d,.594f);movePlayer(tx,ty,dx/d*amount,dy/d*amount);
    }
    assert(hypotf(tx-x,ty-y)<=7);
    printf("Wizard tree: %u,%u; doorstep %.0f,%.0f\n",worldProps[tree].x,worldProps[tree].y,x,y);
    // Walkable wizard doorstep is also reachable from home through real navigation.
    px=WORLD_SPAWN_X; py=WORLD_SPAWN_Y;
    progress.clothChestTier=1; progress.shieldTier=1;
    progress.gold=144;
    float gx,gy;
    assert(!chooseWizardGoal(1000,gx,gy));
    progress.gold=500;
    assert(chooseWizardGoal(1000,gx,gy) && gx==x && gy==y);
    px=x;py=y;
    assert(chooseWizardGoal(1000,gx,gy));
    assert(progress.learnedSpells==SPELL_MEND && progress.gold==400 && progress.woodlandBalm==0);
    assert(!chooseWizardGoal(1100,gx,gy));
    assert(chooseWizardGoal(2500,gx,gy));
    assert(progress.woodlandBalm==10 && progress.gold==350);
    assert(chooseWizardGoal(4000,gx,gy));
    assert(progress.learnedSpells==3 && progress.gold==150);
    assert(chooseWizardGoal(5500,gx,gy));
    assert(progress.emberDust==10 && progress.gold==70);
    assert(!chooseWizardGoal(7000,gx,gy));
    progress.emberDust=0; progress.gold=SPELL_GOLD_RESERVE+4*EMBER_PRICE;
    assert(!chooseWizardGoal(7000,gx,gy));
    progress.gold+=EMBER_PRICE;
    assert(chooseWizardGoal(7000,gx,gy));
    assert(progress.emberDust==5 && progress.gold==SPELL_GOLD_RESERVE);
    progress.woodlandBalm=0; progress.gold=SPELL_GOLD_RESERVE+4*BALM_PRICE;
    assert(!chooseWizardGoal(8500,gx,gy));
    progress.gold+=BALM_PRICE;
    assert(chooseWizardGoal(8500,gx,gy));
    assert(progress.woodlandBalm==5 && progress.gold==SPELL_GOLD_RESERVE);
    chopTarget=tree; progress.axeTier=1;
    updateWoodcutting(7000); assert(chopTarget==-1);

    for (int style=0;style<STYLE_COUNT;++style) {
        spellRuntime={}; spellCast={}; progress.style=style;
        progress.hp=4; progress.woodlandBalm=2;
        updateSpells(10000);
        assert(progress.hp==4 && progress.woodlandBalm==1);
        updateSpells(10279);assert(progress.hp==4);
        updateSpells(10280);assert(progress.hp==8 && progress.woodlandBalm==1);
        progress.hp=4;updateSpells(11000);
        assert(progress.hp==4 && progress.woodlandBalm==1);
        updateSpells(35000);assert(progress.hp==4 && progress.woodlandBalm==0);
        updateSpells(35280);assert(progress.hp==8 && progress.woodlandBalm==0);
    }
    progress.hp=maxPlayerHp();
    spellRuntime={}; spellCast={}; progress.emberDust=4;
    auto &target=rats[0]; target={}; target.alive=true; target.engaged=true;
    target.hp=10;target.level=1;target.x=px+10;target.y=py;
    auto &splash=rats[1];splash=target;splash.x=px+15;
    auto &neutral=rats[2];neutral=target;neutral.x=px+18;neutral.engaged=false;
    auto &outside=rats[3];outside=target;outside.x=px+80;
    updateSpells(40000);
    assert(target.hp==10 && splash.hp==10 && progress.emberDust==3 && !spellRuntime.burning);
    assert(spellCastCommitted(spellCast,40000));
    float actorX=px,actorY=py;
    gameClock=40040;updateHero(.033f,0,0);assert(px==actorX && py==actorY && !walking);
    playerAttack(40040,0);assert(target.hp==10);
    updateSpells(40639);assert(target.hp==10);
    updateSpells(40640);
    assert(target.hp==8 && splash.hp==8 && neutral.hp==10 && outside.hp==10);
    assert(progress.emberDust==3 && spellRuntime.burning);
    updateSpells(41639); assert(target.hp==8);
    updateSpells(41640); assert(target.hp==7 && splash.hp==7);
    splash.x=px+100;
    updateSpells(42640); assert(target.hp==6 && splash.hp==7);
    splash.x=px+15;
    updateSpells(43640); assert(target.hp==5 && splash.hp==6 && !spellRuntime.burning);
    updateSpells(44640);assert(target.hp==5 && progress.emberDust==3);
    // A lethal spell shares loot/respawn logic and cannot award it twice.
    target.hp=1;
    spellDamage(45000,0,1);assert(!target.alive && target.respawnAt>45000);
    auto rng=sim::runtime.rng;
    spellDamage(45001,0,1);assert(sim::runtime.rng==rng);
    clearGatherVisuals(); assert(!spellRuntime.burning && spellRuntime.fireReady==52000);
    assert(spellCast.kind==CAST_NONE);
    SpellCastVisual wrap(CAST_FIRE,UINT32_MAX-200);
    assert(spellCastCommitted(wrap,100) && spellCastActive(wrap,100));
    assert(!spellCastActive(wrap,1000));
    // Learned materials can also be found, and pouch stacks stop at 99.
    int herb=-1;
    for(int i=0;i<WORLD_PROP_COUNT;++i)
        if(isForageProp(worldProps[i].asset) && forageItemForProp(worldProps[i].asset)==ITEM_FORAGED_HERBS) {herb=i;break;}
    assert(herb>=0);
    px=worldProps[herb].x;py=forageApproachY(herb);
    progress.woodlandBalm=0;progress.herbs=0;
    for(int n=0;n<60;++n) {forageStates[herb].active=true;updateOutdoorForaging(46000+n);}
    assert(progress.woodlandBalm>0);
    progress.woodlandBalm=99;forageStates[herb].active=true;updateOutdoorForaging(46100);
    assert(progress.woodlandBalm==99);
    progress.emberDust=0;
    for(int n=0;n<60;++n) {
        auto &imp=rats[CAVE_IMP_START];imp={};imp.isCaveImp=true;imp.alive=true;imp.hp=1;imp.level=4;
        spellDamage(46200+n,CAVE_IMP_START,1);
    }
    assert(progress.emberDust>0);
    progress.emberDust=99;
    auto &imp=rats[CAVE_IMP_START];imp={};imp.isCaveImp=true;imp.alive=true;imp.hp=1;imp.level=4;
    spellDamage(46300,CAVE_IMP_START,1);assert(progress.emberDust==99);

    // Exercise the real renderer in every facing, with equipped armor and weapons.
    // Animation must advance while stationary and leave gameplay RNG untouched.
    for(int face=0;face<4;++face) for(auto kind:{CAST_MEND,CAST_FIRE}) {
        spellRuntime={};spellCast={};
        for(auto &enemy:rats)enemy.alive=false;
        direction=face;walking=false;px=WORLD_SPAWN_X;py=WORLD_SPAWN_Y+44;
        progress.hp=maxPlayerHp();progress.clothChestTier=2;progress.clothPantsTier=2;
        progress.style=face%STYLE_COUNT;progress.swordTier=progress.bowTier=progress.staffTier=2;
        uint32_t start=60000+face*10000;
        static const int8_t dx[]={0,1,0,-1},dy[]={-1,0,1,0};
        beginSpellCast(kind,start,px+dx[face]*28,py+dy[face]*28);
        std::set<uint64_t> frames;
        auto rng=sim::runtime.rng;
        for(int age=0;age<1200;age+=40) {
            gameClock=sim::runtime.now=start+age;
            // Visual inspection alone must never apply or repeat gameplay effects.
            render(start+age);
            uint64_t hash=1469598103934665603ULL;
            for(size_t i=0;i<frame.bufferLength();++i)
                hash=(hash^((uint8_t*)frame.getBuffer())[i])*1099511628211ULL;
            frames.insert(hash);
        }
        assert(frames.size()>16 && rng==sim::runtime.rng);
        assert(!spellCastCommitted(spellCast,start+1200));
        clearGatherVisuals();assert(spellCast.kind==CAST_NONE);
    }
    for (auto &enemy:rats) enemy.alive=false;
    progress.learnedSpells=3; progress.woodlandBalm=7; progress.emberDust=8;
    saveProgress(46000); progress.learnedSpells=0;progress.woodlandBalm=progress.emberDust=0;
    assert(loadProgress());
    assert(progress.learnedSpells==3 && progress.woodlandBalm==7 && progress.emberDust==8);
    render(46000);
    handlePlayerDeath(47000);
    assert(!progress.learnedSpells && !progress.woodlandBalm && !progress.emberDust);
    assert(!spellRuntime.burning && !spellRuntime.mendReady && !spellRuntime.fireReady);
    puts("PASS: wizard purchases, all-style spells, ground burn, kill rewards, save and death reset");
}
