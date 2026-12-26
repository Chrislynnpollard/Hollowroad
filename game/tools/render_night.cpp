#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>

int main(int argc,char **argv) {
    assert(argc==3);sim::runtime.output=argv[1];sim::runtime.nvs=argv[2];
    std::filesystem::create_directories(sim::runtime.output);setup();
    for(auto &enemy:rats)enemy.alive=false;
    for(auto &item:groundItems)item.active=false;
    progress.swordTier=2;progress.shieldTier=1;progress.clothChestTier=progress.clothPantsTier=2;
    progress.hp=maxPlayerHp();
    const char *names[]={"day","dusk","night","torch_north","torch_east","torch_south","torch_west","campfire","shop","cave","fireblast","cycle_timelapse","camp_evening","camp_coals","torch_walk"};
    for(int scene=0;scene<15;++scene) {
        clearGatherVisuals();spellRuntime={};
        px=WORLD_SPAWN_X;py=WORLD_SPAWN_Y;
        direction=scene>=3 && scene<=6 ? scene-3 : 2;
        preferredSkill=scene==4?PREFER_RANGED:PREFER_ATTACK;
        progress.style=scene>=3 && scene<=6 ? (scene-3)%STYLE_COUNT : STYLE_MELEE;
        progress.nightFlags=scene>=3 && scene<=6 || scene==9 || scene==10 || scene==14 ? NIGHT_TORCH_OWNED : 0;
        progress.worldTimeMs=scene==0?0:scene==1?DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS*2/3:DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000;
        insideShop=scene==8;insideCave=scene==9;
        if(insideShop){px=64;py=94;}
        if(insideCave){px=CAVE_LADDER_X;py=CAVE_LADDER_Y;}
        updateTorchHands();
        resting=scene==7 || scene==11 || scene==12 || scene==13;walking=false;messageUntil=0;playerAttackStartedAt=0;
        campfireBurnUntil=0;
        if(scene==7 || (scene>=11 && scene<=13)){px=CAMP_SEAT_X;py=CAMP_SEAT_Y;direction=facing(CAMPFIRE_X-px,CAMPFIRE_Y-py);progress.logs=3;}
        if(scene==14){px=280;py=340;walking=true;}
        uint32_t base=10000+scene*10000;
        if(scene==7 || scene==11 || scene==12)campfireBurnUntil=base+60000;
        if(scene==13){campfireBurnUntil=base+6000;progress.logs=0;}
        if(scene==10)beginSpellCast(CAST_FIRE,base,px+35,py);
        int frames=scene==11?220:scene>=12?150:28;
        for(int i=0;i<frames;++i) {
            uint32_t now=base+i*80;gameClock=sim::runtime.now=now;
            if(scene==11)progress.worldTimeMs=(DAY_PHASE_DAY_MS-60000
                +(DAY_PHASE_DUSK_MS+DAY_PHASE_NIGHT_MS+DAY_PHASE_DAWN_MS+120000)*i/(frames-1))%DAY_CYCLE_MS;
            if(scene==14){direction=(i/24)%2?0:2;movePlayer(px,py,0,direction==0?-1.44f:1.44f);}
            if(scene==10)releaseSpell(now);
            auto rng=sim::runtime.rng;render(now);assert(rng==sim::runtime.rng);
            char name[80];snprintf(name,sizeof(name),"%s_%03d.rgb565",names[scene],i);
            std::ofstream out(sim::runtime.output/name,std::ios::binary);
            out.write((char*)frame.getBuffer(),frame.bufferLength());
        }
    }
}
