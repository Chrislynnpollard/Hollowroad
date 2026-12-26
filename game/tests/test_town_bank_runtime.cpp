#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>

int main(int argc,char **argv) {
    auto output=std::filesystem::path(argc>1?argv[1]:"/tmp/idleatom-town-bank");
    std::filesystem::create_directories(output);sim::runtime.output=output;sim::runtime.nvs=output/"save.nvs";
    setup();
    if(argc>2) {
        assert(!insideTownBank && !bankOpen && atTownBankChunk());
        assert(px==townBank.doorX && py==townBank.doorY && canWalk(px,py));
        puts("PASS: indoor bank save restores outdoors in Mossgate.");return 0;
    }
    gameClock=sim::runtime.now=10000;
    progress.chunkX=townBank.chunkX;progress.chunkY=townBank.chunkY;
    selectWorldMap(progress.chunkX,progress.chunkY);navInit(nav);resetChunkRuntime(gameClock);
    assert(bankChests.count==1 && bankChests[0].x==townBank.doorX && bankChests[0].y+18==townBank.doorY);
    px=townBank.doorX;py=townBank.doorY;
    assert(canWalk(px,py));
    sim::runtime.output=output/"exterior";std::filesystem::create_directories(sim::runtime.output);render(gameClock);
    for(auto &rat:rats)rat.engaged=true;
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000;
    progress.nightFlags=NIGHT_TORCH_OWNED;
    progress.gold=100000; // Keep the normal purchase-funding withdrawal out of this deposit check.
    uint32_t before=bankStore.counts[ITEM_TOAD_SKIN];
    setInventoryCount(ITEM_TOAD_SKIN,7);
    openBank(0,true);assert(insideTownBank && !bankOpen && py==132);
    assert(!torchInHand() && ambientLightLevel()==DAYLIGHT_LEVEL && !nightShelterRequired());
    assert(!transitionWorldChunk(2,0,gameClock));
    for(const auto &rat:rats)assert(!rat.engaged);
    saveProgress(gameClock);assert(progress.x==townBank.doorX && progress.y==townBank.doorY);
    assert(px==64 && py==132);
    sim::runtime.output=output/"interior";std::filesystem::create_directories(sim::runtime.output);render(gameClock+150);
    for(int i=0;i<100 && !bankOpen;i++)updateTownBank(gameClock+i*80,.08f,0,0);
    assert(bankOpen && automaticBanking && py<=90 && insideTownBank);
    assert(inventoryCount(ITEM_TOAD_SKIN)==0 && bankStore.counts[ITEM_TOAD_SKIN]==before+7);
    closeBank();
    for(int i=0;i<100 && insideTownBank;i++)updateTownBank(gameClock+10000+i*80,.08f,0,0);
    assert(!insideTownBank && !bankOpen && canWalk(px,py));
    assert(px==townBank.doorX && py==townBank.doorY+8);
    openBank(0,false);assert(insideTownBank && !bankOpen);
    for(int i=0;i<100 && !bankOpen;i++)updateTownBank(gameClock+i*80,.08f,0,0);
    assert(bankOpen && !automaticBanking);
    uint16_t held=inventoryCount(ITEM_TOAD_SKIN);withdrawFromBank(ITEM_TOAD_SKIN,held+1);
    assert(inventoryCount(ITEM_TOAD_SKIN)==held+1);
    depositToBank(ITEM_TOAD_SKIN,held);assert(inventoryCount(ITEM_TOAD_SKIN)==held);
    closeBank();py=132;inspect();assert(!insideTownBank);
    insideTownBank=false;progress.chunkX=progress.chunkY=0;selectWorldMap(0,0);
    openBank(0,false);assert(bankOpen && !insideTownBank);closeBank();
    puts("PASS: bank exterior entry, walk to teller, shared automatic/manual banking, safe indoor saves, exit and legacy chests.");
}
