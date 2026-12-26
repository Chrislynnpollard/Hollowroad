#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>

static void tap(char key) {
    hollowRoadSetKeys(false,false,false,false,false,false,false);
    hollowRoadSetKeys(key==';',key=='.',key==',',key=='/',key=='\n',key=='\b',key==' ');
    hollowRoadSetKeys(false,false,false,false,false,false,false);
}

static void snapshot(const char *name) {
    hasRendered=false;render(gameMillis());
    for(const auto &text:sim::runtime.lastText) {
        assert(text.x>=0 && text.y>=0);
        assert(text.x+text.text.size()*6<=SCREEN_W && text.y+8<=SCREEN_H);
    }
    std::filesystem::copy_file(sim::runtime.output/"screen.rgb565",
        sim::runtime.output/(std::string(name)+".rgb565"),std::filesystem::copy_options::overwrite_existing);
    std::filesystem::copy_file(sim::runtime.output/"screen-text.json",
        sim::runtime.output/(std::string(name)+".json"),std::filesystem::copy_options::overwrite_existing);
}

int main(int argc,char **argv) {
    assert(argc==2);
    sim::runtime.output=argv[1];
    sim::runtime.nvs=sim::runtime.output/"preferences.bin";
    SD.root=sim::runtime.output/"sd";
    std::filesystem::create_directories(sim::runtime.output);
    setup();hollowRoadSetActive(true);
    manualControl=true;
    insideShop=insideTownBank=insideCave=false;
    progress.chunkX=progress.chunkY=0;selectWorldMap(0,0);navInit(nav);
    px=SHOP_DOOR_X;py=SHOP_DOOR_Y;
    menu=true;selection=0;
    hollowRoadKey('e');
    assert(!menu && !insideShop);
    inventoryOpen=true;
    for(char key:{'h','m','g','f','1','l'})hollowRoadKey(key);
    assert(inventoryOpen && !insideShop && manualControl && px==SHOP_DOOR_X && py==SHOP_DOOR_Y);
    inventoryOpen=false;
    tap(' ');selection=0;tap(';');
    assert(menu && selection==4);tap('\b');

    gameClock=sim::runtime.now=10000;
    enterShop(gameClock);px=20;py=84;
    hollowRoadKey('e');
    assert(insideShop && interactionPanel==InteractionPanel::NONE);
    px=64;py=88;hollowRoadKey('e');
    assert(interactionPanel==InteractionPanel::SHOP);
    progress.gold=100;progress.hp=maxPlayerHp();progress.worldTimeMs=0;
    progress.logs=0;progress.axeTier=0;progress.nightFlags=0;
    for(auto &enemy:rats)enemy.alive=false;
    lastTick=sim::runtime.now;sim::runtime.now+=33;testSpeed=1;
    uint32_t clockBefore=progress.worldTimeMs;
    loop();
    assert(progress.worldTimeMs==clockBefore+33 && progress.gold==100);
    float dx=0,dy=0;
    hollowRoadSetKeys(true,false,false,true,false,false,false);
    readManualInput(.1f,dx,dy);assert(dx==0 && dy==0);
    hollowRoadSetKeys(false,false,false,false,false,false,false);
    interactionSelection=0;snapshot("shop-actions");
    hollowRoadKey('e');assert(interactionPanel==InteractionPanel::BUY);
    tap('.');assert(interactionSelection==1);hollowRoadKey('e');
    assert(progress.axeTier==1 && progress.gold==100-AXE_PRICE);
    uint32_t gold=progress.gold;tap('\n');assert(progress.gold==gold);
    assert(strstr(interactionStatus,"already"));
    tap('.');tap('\n');
    assert(torchOwned() && progress.gold==gold-TORCH_PRICE);
    progress.gold=0;interactionSelection=0;tap('\n');
    assert(!progress.logs && strstr(interactionStatus,"Need"));
    progress.gold=100;progress.logs=INVENTORY_SLOT_COUNT;
    tap('\n');assert(progress.gold==100 && progress.logs==INVENTORY_SLOT_COUNT);
    assert(strstr(interactionStatus,"space"));
    progress.logs--;tap('\n');
    assert(progress.logs==INVENTORY_SLOT_COUNT && progress.gold==100-LOG_PRICE);
    tap('/');assert(interactionSelection==5);
    tap(',');assert(interactionSelection==0);
    interactionSelection=manualShopOfferCount()-1;snapshot("shop-catalog");
    tap('\b');assert(interactionPanel==InteractionPanel::SHOP);
    interactionSelection=1;gold=progress.gold;tap('\n');
    assert(progress.logs==SHOP_LOG_TARGET && progress.gold==gold+(INVENTORY_SLOT_COUNT-SHOP_LOG_TARGET)*LOG_PRICE);
    tap('\b');assert(interactionPanel==InteractionPanel::NONE && insideShop);
    px=20;py=115;updateShop(gameClock,.1f,0,.5f);assert(insideShop);
    px=64;py=113;updateShop(gameClock,.1f,0,.5f);assert(!insideShop);
    enterShop(gameClock);px=64;py=114;hollowRoadKey('e');assert(!insideShop);

    progress.ladderDiscovered=1;enterShop(gameClock);
    px=CABIN_LADDER_X;py=CABIN_LADDER_Y;hollowRoadKey('e');
    assert(insideCave && !insideShop);
    px=CAVE_ENTRY_X;py=CAVE_ENTRY_Y;hollowRoadKey('e');assert(!insideCave);

    progress.logs=1;bankStore.counts[ITEM_LOG]=3;openBank(0,false);
    for(uint8_t row=0;row<BANK_ITEM_TYPE_COUNT;row++)
        if(bankItemTypes[row]==ITEM_LOG)bankSelection=row;
    tap('\n');assert(interactionPanel==InteractionPanel::BANK);
    tap('.');tap('\n');
    assert(progress.logs==4 && bankStore.counts[ITEM_LOG]==0);
    tap(';');tap('\n');
    assert(!progress.logs && bankStore.counts[ITEM_LOG]==4);
    tap('\n');assert(strstr(interactionStatus,"None carried"));
    snapshot("bank-transfer");
    tap('\b');assert(bankOpen && interactionPanel==InteractionPanel::NONE);
    tap('\b');assert(!bankOpen);

    progress.chunkX=townBank.chunkX;progress.chunkY=townBank.chunkY;
    selectWorldMap(progress.chunkX,progress.chunkY);navInit(nav);
    progress.discoveryFlags=MOSSGATE_REACHED|MOSSGATE_INN_WELCOME;
    progress.worldTimeMs=0;progress.gold=100;progress.hp=1;
    enterShop(gameClock);px=64;py=88;hollowRoadKey('e');
    interactionSelection=2;snapshot("inn-actions");tap('\n');
    assert(manualInnRest && progress.gold==100);
    uint32_t started=mossgateInnStartedAt[runtimeHero];
    updateShop(started+MOSSGATE_INN_REST_MS-1,0,0,0);assert(progress.gold==100);
    updateShop(started+MOSSGATE_INN_REST_MS,0,0,0);
    assert(progress.gold==100-MOSSGATE_INN_PRICE && progress.hp==maxPlayerHp());
    updateShop(started+MOSSGATE_INN_REST_MS+1,0,0,0);assert(!manualInnRest);
    progress.hp=1;hollowRoadKey('e');interactionSelection=2;tap('\n');
    assert(manualInnRest);gold=progress.gold;tap('\b');
    updateShop(started+MOSSGATE_INN_REST_MS+2,0,0,0);
    assert(!manualInnRest && progress.gold==gold && !mossgateInnStartedAt[runtimeHero]);
    hollowRoadKey('e');interactionSelection=2;progress.gold=0;tap('\n');
    assert(!manualInnRest && strstr(interactionStatus,"Need"));
    tap('\b');
    progress.gold=100;progress.hp=maxPlayerHp();
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000;
    hollowRoadKey('e');interactionSelection=2;tap('\n');
    started=mossgateInnStartedAt[runtimeHero];clockBefore=progress.worldTimeMs;
    updateShop(started+MOSSGATE_INN_REST_MS,0,0,0);
    updateShop(started+MOSSGATE_INN_REST_MS+1,0,0,0);
    assert(mossgateInnSleeping[runtimeHero] && progress.gold==100-MOSSGATE_INN_PRICE);
    assert(progress.worldTimeMs==clockBefore);
    progress.worldTimeMs=0;wakeMossgateInnSleepers();
    updateShop(started+MOSSGATE_INN_REST_MS+2,0,0,0);
    assert(!manualInnRest);innHandoffHero=HERO_COUNT;
    leaveShop(gameClock);

    menu=true;selection=9;activateMenuItem();
    uint32_t lives=heroes[activeHero].lives;
    assert(confirmRetire && !retireConfirmSelected);
    snapshot("retire-default");
    tap('\n');assert(!confirmRetire && menu && heroes[activeHero].lives==lives);
    selection=9;activateMenuItem();tap(' ');
    assert(!confirmRetire && menu);
    selection=9;activateMenuItem();tap('/');assert(retireConfirmSelected);
    tap('\b');assert(!confirmRetire && menu && heroes[activeHero].lives==lives);
    selection=9;activateMenuItem();tap('/');tap('\n');
    assert(!confirmRetire && heroes[activeHero].lives==lives+1);
    progress.apples=1;progress.healthPotions=1;progress.hp=1;
    inventoryOpen=true;inventorySelection=1;hollowRoadKey('e');
    assert(inventoryOpen && !progress.healthPotions && inventorySelection==0);
    snapshot("inventory");
    inventoryOpen=false;skillsOpen=true;snapshot("skills");skillsOpen=false;
    openBank(0,false);tap('\n');assert(interactionPanel==InteractionPanel::BANK);
    handlePlayerDeath(gameMillis());
    assert(!bankOpen && interactionPanel==InteractionPanel::NONE && !insideShop);
    puts("PASS: modal keys, nearby doors/ladders, manual shop/inn services, explicit bank transfers, safe retirement and live world");
}
