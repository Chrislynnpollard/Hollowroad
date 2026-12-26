#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <cstdio>

int main() {
    char temporary[]="/tmp/hr-multi-XXXXXX"; assert(mkdtemp(temporary));
    SD.root=temporary; sim::runtime.nvs=std::filesystem::path(temporary)/"save.nvs";
    setup(); sim::runtime.now=gameClock=50000;
    progress.chunkX=progress.chunkY=0; selectSurfaceWorldMap(0,0); navInit(nav);
    insideShop=insideTownBank=insideCave=false; manualControl=false;
    progress.style=STYLE_MELEE; preferredSkill=PREFER_ATTACK;
    progress.learnedSpells=0; progress.hp=maxPlayerHp();
    px=403;py=260; resting=false;
    seekingShop=seekingBank=seekingCave=seekingCraft=false;
    chopTarget=-1; challengeDrive.journey=CHALLENGE_IDLE;
    for(auto &enemy:rats) enemy={};
    for(int i=0;i<3;++i) {
        Rat &enemy=rats[i];enemy.alive=enemy.engaged=true;enemy.hp=50;enemy.level=1;
        enemy.x=px+10+i*2;enemy.y=py;enemy.attackAt=60000;
    }
    rats[2].engaged=false;rats[2].x=px+2;
    assert(nearestRatInRange()==0); // Ignore the closer uninvolved enemy.
    playerAttackAt=0;playerAttack(gameClock,0);
    rats[1].x=px+5;
    assert(nearestRatInRange()==0); // Keep focus despite distance changes.
    rats[0].x=px+100;
    assert(nearestRatInRange()==1); // Never chase a focus out of range.
    rats[0].x=px+10;rats[0].alive=false;
    assert(nearestRatInRange()==1);
    rats[0].alive=true;
    resting=false;progress.hp=maxPlayerHp();assert(!groupCombatRetreat());
    progress.hp=maxPlayerHp()*7/10;assert(groupCombatRetreat());
    resting=true;progress.hp=maxPlayerHp()*8/10;assert(groupCombatRetreat());
    progress.hp=maxPlayerHp();assert(!groupCombatRetreat());
    rats[2].engaged=true;assert(groupCombatRetreat());
    resting=false;
    float oldX=px,oldY=py;
    updateHero(.1f,0,0);
    assert(resting && hypotf(px-oldX,py-oldY)>0.1f);
    playerAttackAt=0; updateCombat(gameClock); assert(playerAttackAt>gameClock);
    // Manual movement remains controlled by the player at healthy HP.
    resting=false;updateHero(.1f,1,0);assert(!resting);
    // Fireblast must also ignore uninvolved enemies while under attack.
    progress.learnedSpells=SPELL_FIREBLAST;progress.emberDust=1;
    spellCast={};spellRuntime={};resting=false;
    rats[2].engaged=false;rats[2].x=px+1;rats[2].y=py;
    updateSpells(gameClock);
    assert(spellCast.kind==CAST_FIRE && !rats[2].engaged);
    // Focus is isolated by hero, map and interior; stale/dead targets are discarded.
    combatFocus[runtimeHero]={0,false}; insideCave=true;
    assert(nearestRatInRange()<0 && nearbyCombatThreats()==0);
    insideCave=false;combatFocus[runtimeHero]={0,false};
    selectSurfaceWorldMap(0,0);assert(combatFocus[runtimeHero].target==-1);
    insideShop=true;assert(nearestRatInRange()<0 && !groupCombatRetreat());
    insideShop=false;insideTownBank=true;assert(nearestRatInRange()<0 && !groupCombatRetreat());
    insideTownBank=false;insideCave=true;resting=false;
    spellCast={};spellRuntime={};progress.learnedSpells=0;progress.hp=maxPlayerHp();
    px=caveMushroomSpawns[11].x;py=caveMushroomSpawns[11].y;
    for(auto &enemy:rats) enemy={};
    for(int i=0;i<3;++i) {
        Rat &enemy=rats[CAVE_IMP_START+i];enemy.alive=enemy.engaged=enemy.isCaveImp=true;
        enemy.hp=50;enemy.level=1;enemy.x=px+10+i;enemy.y=py;enemy.attackAt=100000;
    }
    assert(groupCombatRetreat());
    updateCaveHero(gameClock,0,0,0);
    assert(resting && !strcmp(telemetryGoal,"cave_ladder"));
    assert(!strcmp(telemetryReason,"outnumbered_retreat"));
    // Cave AI may disengage enemies placed away from their authored dens above.
    for(int i=0;i<3;++i) {
        Rat &enemy=rats[CAVE_IMP_START+i];enemy.engaged=true;
        enemy.x=px+10+i;enemy.y=py;
    }
    uint8_t originalHero=runtimeHero;
    combatFocus[originalHero]={CAVE_IMP_START,true};
    runtimeHero=(originalHero+1)%HERO_COUNT;combatFocus[runtimeHero]={};
    rats[CAVE_IMP_START+1].x=px+2;
    assert(nearestRatInRange()==CAVE_IMP_START+1);
    runtimeHero=originalHero;assert(nearestRatInRange()==CAVE_IMP_START);
    puts("PASS: stable focus, no extra pulls, group retreat, movement/self-defense, manual control and spell targeting");
}
