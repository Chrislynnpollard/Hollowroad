#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>

static void placeToad(uint32_t now,float distance=44) {
    for(auto &rat:rats)rat={};
    Rat &toad=rats[1];toad.alive=toad.engaged=true;toad.enemyDefinition=2;
    toad.level=2;toad.hp=enemyMaxHp(toad);toad.x=280;toad.y=456;toad.attackAt=now;
    px=280;py=456+distance;progress.hp=maxPlayerHp();invulnerableUntil=0;
    insideShop=insideCave=false;progress.chunkX=progress.chunkY=0;
    selectWorldMap(0,0);
}

int main(int argc,char **argv) {
    auto output=std::filesystem::path(argc>1?argv[1]:"/tmp/idleatom-tongue");
    sim::runtime.output=output;sim::runtime.nvs=output/"save.nvs";
    std::filesystem::create_directories(output);setup();
    constexpr uint32_t now=10000;
    placeToad(now);
    assert(tongueLineClear(280,456,280,500));
    assert(updateToadTongue(now,1));
    assert(rats[1].tongueTargetX==px && rats[1].tongueTargetY==py);
    uint8_t hp=progress.hp;
    assert(updateToadTongue(now+449,1) && progress.hp==hp);
    assert(updateToadTongue(now+589,1) && progress.hp==hp);
    updateToadTongue(now+590,1);assert(rats[1].tongueResolved);
    hp=progress.hp;updateToadTongue(now+650,1);assert(progress.hp==hp); // once per lash
    updateToadTongue(now+890,1);assert(!rats[1].tongueAt);
    assert(!updateToadTongue(now+1500,1)); // own cooldown
    rats[1].attackAt=now+4800;assert(updateToadTongue(now+4800,1));

    placeToad(now);updateToadTongue(now,1);py+=15;hp=progress.hp;
    updateToadTongue(now+590,1);assert(progress.hp==hp && rats[1].tongueResolved); // dodge
    placeToad(now,70);assert(!updateToadTongue(now,1)); // range cap
    placeToad(now,16);assert(!updateToadTongue(now,1)); // melee zone
    bool meleeHit=false,rangedHit=false;
    for(int attempt=0;attempt<32;attempt++) {
        placeToad(now,16);hp=progress.hp;ratAttack(now,1);meleeHit|=progress.hp<hp;
        placeToad(now);hp=progress.hp;updateToadTongue(now,1);updateToadTongue(now+590,1);
        rangedHit|=progress.hp<hp;
    }
    assert(meleeHit && rangedHit);
    placeToad(now);updateToadTongue(now,1);rats[1].alive=false;
    hp=progress.hp;updateToadTongue(now+590,1);assert(progress.hp==hp && !rats[1].tongueAt);
    placeToad(now);updateToadTongue(now,1);rats[1].engaged=false;
    updateToadTongue(now+590,1);assert(!rats[1].tongueAt);
    placeToad(now);invulnerableUntil=now+2000;assert(!updateToadTongue(now,1));

    // Find an actual scenery obstruction with walkable endpoints.
    bool obstacle=false;
    for(int y=100;y<650&&!obstacle;y+=8)for(int x=100;x<600&&!obstacle;x+=8) {
        if(!canWalk(x,y)||!canWalk(x+48,y)||tongueLineClear(x,y,x+48,y))continue;
        placeToad(now);rats[1].x=x;rats[1].y=y;px=x+48;py=y;
        assert(!updateToadTongue(now,1));obstacle=true;
    }
    assert(obstacle);
    placeToad(now);rats[1].enemyDefinition=3;assert(!updateToadTongue(now,1));

    placeToad(now);updateToadTongue(now,1);
    progress.clothChestTier=4;progress.worldTimeMs=0;
    playerEffectUntil=ratEffectUntil=0;
    for(uint32_t age: {0U,180U,360U,450U,500U,550U,590U,660U,720U,810U,900U}) {
        sim::runtime.output=output/std::to_string(age);
        std::filesystem::create_directories(sim::runtime.output);render(now+age);
    }
    puts("PASS: toad windup, delayed single impact, dodge, range, cooldown, cover, death cancellation and melee.");
}
