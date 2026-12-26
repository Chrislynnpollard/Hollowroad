#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
int main(){
    char dir[]="/tmp/hr-roadside-inns-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.nvs";SD.root=dir;setup();
    for(const auto &inn:roadsideInns){
        progress.chunkX=inn.chunkX;progress.chunkY=inn.chunkY;selectWorldMap(inn.chunkX,inn.chunkY);navInit(nav);
        insideShop=insideCave=insideTownBank=false;
        progress.discoveryFlags=0;progress.worldTimeMs=1000;progress.gold=inn.price;progress.hp=1;
        px=WORLD_SPAWN_X;py=WORLD_SPAWN_Y;
        assert(atInnChunk() && localInnPrice()==inn.price && !innWelcomeAvailable());
        assert(canWalk(SHOP_DOOR_X,SHOP_DOOR_Y));
        float gx,gy;assert(chooseMossgateRecovery(gx,gy));
        assert(gx==SHOP_DOOR_X && gy==SHOP_DOOR_Y);
        float nx,ny;assert(navNextPoint(nav,px,py,gx,gy,nx,ny));
        enterShop(10000);assert(insideShop);
        assert(updateMossgateInn(10000,false));
        assert(!updateMossgateInn(11000,true) && progress.gold==inn.price && progress.hp==1);
        assert(updateMossgateInn(12000,false));assert(updateMossgateInn(12000+MOSSGATE_INN_REST_MS,false));
        assert(progress.gold==0 && progress.hp==maxPlayerHp() && progress.discoveryFlags==0);
        assert(progress.worldTimeMs==1000 && !mossgateInnSleeping[runtimeHero]);
        progress.hp=1;assert(!updateMossgateInn(20000,false));
        // Manual menu exposes the local price without granting Mossgate's welcome.
        interactionPanel=InteractionPanel::SHOP;assert(interactionRowCount()==5);
        char label[64];interactionRowLabel(2,label,sizeof(label));assert(strstr(label,"FREE")==nullptr);
        progress.gold=inn.price;progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000;
        assert(updateMossgateInn(30000,false));assert(updateMossgateInn(30000+MOSSGATE_INN_REST_MS,false));
        assert(mossgateInnSleeping[runtimeHero] && progress.gold==0);
        assert(updateMossgateInn(40000,false));assert(progress.gold==0);
        progress.worldTimeMs=1000;wakeMossgateInnSleepers();assert(!mossgateInnSleeping[runtimeHero]);
        // Cabin cave access is still offered from the existing ladder.
        progress.ladderDiscovered=1;px=CABIN_LADDER_X;py=CABIN_LADDER_Y;
        assert(strstr(manualInteractionPrompt(),"ladder") || strstr(manualInteractionPrompt(),"descend"));
        // The public shop-update path services a manual stay before the hut AI.
        mossgateInnSleeping[runtimeHero]=false;progress.hp=1;progress.gold=inn.price;
        px=64;py=88;gameClock=sim::runtime.now=50000;
        openInteractionMenu(InteractionPanel::SHOP);interactionSelection=2;activateInteraction();
        assert(manualInnRest && mossgateInnStartedAt[runtimeHero]);
        updateShop(50000+MOSSGATE_INN_REST_MS,.033f,0,0);
        assert(progress.hp==maxPlayerHp() && progress.gold==0);
        hasRendered=false;render(50000+MOSSGATE_INN_REST_MS);
        for(const auto &text:sim::runtime.lastText)
            assert(text.x>=0 && text.x+text.text.size()*6<=SCREEN_W);
        leaveShop(55000);assert(!insideShop && !manualInnRest);
    }
    progress.chunkX=progress.chunkY=0;selectWorldMap(0,0);progress.gold=100;progress.hp=1;
    assert(!atInnChunk() && !mossgateInnAffordable());
    progress.chunkX=townBank.chunkX;progress.chunkY=townBank.chunkY;selectWorldMap(progress.chunkX,progress.chunkY);
    progress.discoveryFlags=MOSSGATE_REACHED;assert(innWelcomeAvailable() && localInnPrice()==0);
    puts("PASS: two roadside inns, local routing, prices, cancellation, night sleep, cave access and Mossgate welcome");
}
