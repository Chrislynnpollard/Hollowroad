#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
int main(){
    char root[]="/tmp/hr-cave-loot-XXXXXX";assert(mkdtemp(root));
    SD.root=root;sim::runtime.nvs=std::filesystem::path(root)/"save.nvs";
    setup();insideCave=true;insideShop=insideTownBank=false;
    manualControl=false;resting=false;textOnlyMode=true;testSpeed=20;
    px=680;py=136;progress.hp=maxPlayerHp();progress.gold=7;
    progress.mushrooms=CAVE_MUSHROOM_TARGET;progress.flint=CAVE_FLINT_TARGET;
    for(auto &enemy:rats){enemy={};enemy.respawnAt=gameMillis()+10000000;}
    for(auto &item:groundItems)item={};
    // A drop at the logged stall position must actually be collected by loop().
    groundItems[0]={true,ITEM_GOLD,680,136,gameMillis()+60000,3,0,true,false,-1};
    for(int i=0;i<5;++i){sim::runtime.now+=33;loop();}
    assert(!groundItems[0].active && progress.gold==10);
    // Reach the exact point, not only its tile center (over nine pixels away).
    px=680;py=136;groundItems[0]={true,ITEM_GOLD,687,143,gameMillis()+60000,3,0,true,false,-1};
    assert(caveCanWalk(687,143));
    for(int i=0;i<40 && groundItems[0].active;++i){sim::runtime.now+=33;loop();}
    assert(!groundItems[0].active && progress.gold==13);
    // Expired distant loot must not keep the hero in the cave indefinitely.
    groundItems[0]={true,ITEM_GOLD,680,136,gameMillis()-1,3,0,true,false,-1};
    // Even persistent loot in solid rock must not trap target selection.
    groundItems[1]={true,ITEM_GOLD,0,0,0,3,0,true,true,-1};
    for(int i=0;i<2000 && insideCave;++i){sim::runtime.now+=33;loop();}
    assert(!insideCave && insideShop);
    puts("PASS: real 20x cave loop collects drops, reaches off-center loot, expires loot and exits");
}
