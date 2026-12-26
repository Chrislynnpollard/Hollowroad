#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>
#include <set>

int main(int argc,char **argv) {
    assert(argc==2);
    sim::runtime.output=argv[1];sim::runtime.nvs=sim::runtime.output/"save.nvs";
    std::filesystem::create_directories(sim::runtime.output);
#ifdef CARDPUTER_HOLLOWROAD
    SD.root=(sim::runtime.output/"sd").string();
#endif
    setup(); progress.chunkX=progress.chunkY=0;
    insideCave=insideTownBank=false;enterShop(1000);
    assert(insideShop && px==64 && py==110);
    assert(hutScreenX(16)==24 && hutScreenX(112)==216);
    assert(hutScreenY(80)>=HUD_H+30 && hutScreenY(116)<SCREEN_H-BAR_H);
    progress.gold=321; direction=0;walking=false; menu=inventoryOpen=bankOpen=skillsOpen=false;
    px=64;py=88;
    snprintf(shopStatus,sizeof(shopStatus),"SELLING SURPLUS  24/28");
    tradeVisualAsset=ASSET_GOLD_COINS;tradeVisualToHero=true;tradeVisualUntil=3100;
    progress.ladderDiscovered=true;
    auto rng=sim::runtime.rng;
    uint32_t gold=progress.gold; uint16_t arrows=progress.arrows;
    std::set<uint32_t> signatures;
    for(int i=0;i<20;i++) {
        uint32_t now=2000+i*100;gameClock=sim::runtime.now=now;
        render(now);signatures.insert(lastSignature);
        char name[64];snprintf(name,sizeof(name),"hut_%02d.rgb565",i);
        std::ofstream out(sim::runtime.output/name,std::ios::binary);
        out.write((char*)frame.getBuffer(),frame.bufferLength());
        std::filesystem::copy_file(sim::runtime.output/"screen-text.json",
            sim::runtime.output/(std::string(name)+".json"),std::filesystem::copy_options::overwrite_existing);
    }
    assert(signatures.size()>10);
    assert(rng==sim::runtime.rng && gold==progress.gold && arrows==progress.arrows);
    bool title=false,exit=false,status=false;
#ifdef CARDPUTER_HOLLOWROAD
    const char *interactionHint="Enter/E: trade";
#else
    const char *interactionHint="Enter: exit";
#endif
    for(auto &text:sim::runtime.lastText) {
        if(text.text=="GOBLIN HUT" || text.text==interactionHint || text.text=="SELLING SURPLUS  24/28") {
            assert(text.x>=0 && text.y>=0 && text.x+text.text.size()*6<=SCREEN_W && text.y+8<=SCREEN_H);
            title|=text.text=="GOBLIN HUT";exit|=text.text==interactionHint;status|=text.text=="SELLING SURPLUS  24/28";
        }
    }
    assert(title&&exit&&status);
    // All legal shop movement positions, including the cellar corner, stay visible.
    for(float x:{16.f,64.f,104.f,112.f})for(float y:{80.f,88.f,105.f,116.f}) {
        px=x;py=y;hasRendered=false;render(4000);
        assert(hutScreenX(px)>=16 && hutScreenX(px)<=SCREEN_W-16);
        assert(hutScreenY(py)-32>=HUD_H && hutScreenY(py)<SCREEN_H-BAR_H);
    }
    manualControl=true;updateShop(4500,.05f,1000,1000);
    assert(px==112 && py==116); // Existing movement bounds are unchanged.
    leaveShop(5000);assert(!insideShop && px==SHOP_DOOR_X && py==SHOP_DOOR_Y+8);
}
