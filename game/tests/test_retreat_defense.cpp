#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <cstdio>

int main() {
    char temporary[]="/tmp/hr-retreat-XXXXXX";assert(mkdtemp(temporary));
    SD.root=temporary;sim::runtime.nvs=std::filesystem::path(temporary)/"save.nvs";
    setup();
    sim::runtime.now=gameClock=50000;
    progress.chunkX=progress.chunkY=0; selectWorldMap(0,0); navInit(nav);
    insideShop=insideTownBank=insideCave=false;manualControl=false;
    progress.style=STYLE_MELEE;preferredSkill=PREFER_ATTACK;
    px=403;py=260;resting=true;seekingShop=seekingBank=seekingCave=false;
    progress.hp=std::max<int>(1,maxPlayerHp()/5);
    for(auto &rat:rats)rat.alive=false;
    Rat &rat=rats[0];rat={};rat.alive=true;rat.level=1;rat.hp=50;
    rat.x=px+10;rat.y=py;rat.attackAt=60000;
    playerAttackAt=0;
    assert(nearestRatInRange()<0); // Do not start fights while recovering.
    updateCombat(gameClock);assert(playerAttackAt==0 && !rat.engaged);
    rat.engaged=true;
    assert(nearestRatInRange()==0);
    updateCombat(gameClock);assert(playerAttackAt>gameClock);
    assert(resting);
    // The engaged rat does not pin movement while the hero seeks safety.
    float oldX=px,oldY=py;
    for(int i=0;i<60;++i) {sim::runtime.now+=33;gameClock+=33;updateHero(.033f,0,0);}
    assert(hypotf(px-oldX,py-oldY)>3);
    // Shelter remains noncombat, even with stale engagement.
    insideShop=true;assert(nearestRatInRange()<0);
    insideShop=false;insideTownBank=true;assert(nearestRatInRange()<0);
    puts("PASS: retreat preserves movement and returns fire only on engaged attackers");
}
