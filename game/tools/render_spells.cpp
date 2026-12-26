#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <set>

int main(int argc,char **argv) {
    assert(argc==3);
    sim::runtime.output=argv[1];sim::runtime.nvs=argv[2];
    std::filesystem::create_directories(sim::runtime.output);setup();
    static const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
    for(int scene=0;scene<4;++scene) for(int face=0;face<4;++face) {
        for(auto &enemy:rats)enemy={};
        for(auto &item:groundItems)item.active=false;
        spellRuntime={};clearGatherVisuals();
        px=WORLD_SPAWN_X;py=WORLD_SPAWN_Y+44;
        direction=face;walking=false;resting=false;
        seekingShop=seekingBank=seekingCraft=false;chopTarget=runestoneTarget=-1;
        challengeDrive={};preferredSkill=PREFER_ATTACK;
        progress.style=face%STYLE_COUNT;progress.swordTier=progress.bowTier=progress.staffTier=2;
        progress.clothChestTier=2;progress.clothPantsTier=2;progress.shieldTier=1;
        progress.arrows=progress.runes=100;
        progress.learnedSpells=scene==2?SPELL_MEND:scene==3?SPELL_FIREBLAST:0;
        progress.woodlandBalm=progress.emberDust=10;
        progress.hp=scene==2?4:maxPlayerHp();
        playerAttackStartedAt=0;playerEffectUntil=ratEffectUntil=0;
        messageUntil=0;
        Rat &enemy=rats[0];enemy.alive=scene==1||scene==3;enemy.level=10;enemy.hp=enemyMaxHp(enemy);
        enemy.x=px+dx[face]*(scene==1?16:38);enemy.y=py+dy[face]*(scene==1?16:38);
        uint32_t base=10000+(scene*4+face)*10000;
        for(int i=0;i<110;++i) {
            uint32_t now=base+i*40;gameClock=sim::runtime.now=now;
            if(scene==0){walking=true;px+=dx[face]*.30f;py+=dy[face]*.30f;}
            if(scene==1 && i%22==0)playerAttack(now,0);
            if(scene>=2)updateSpells(now);
            auto rng=sim::runtime.rng;
            render(now);assert(rng==sim::runtime.rng);
            char name[90];snprintf(name,sizeof(name),"%s_%d_%03d.rgb565",scene==0?"walk":scene==1?"attack":scene==2?"mend":"fire",face,i);
            std::ofstream out(sim::runtime.output/name,std::ios::binary);
            out.write((char*)frame.getBuffer(),frame.bufferLength());
        }
    }
}
