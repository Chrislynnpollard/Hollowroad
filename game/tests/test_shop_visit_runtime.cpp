#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>
#include <set>

int main() {
    char temporary[]="/tmp/shop-visit-test-XXXXXX";assert(mkdtemp(temporary));
    sim::runtime.nvs=std::filesystem::path(temporary)/"save.nvs";SD.root=temporary;
    setup();progress.chunkX=progress.chunkY=0;
    manualControl=false;insideTownBank=insideCave=false;resting=false;
    seekingCampfireFuel=false;clearingJunk=false;
    preferredSkill=PREFER_WOODCUTTING;progress.axeTier=0;
    progress.nightFlags|=NIGHT_TORCH_OWNED;progress.gold=100;progress.saleCredit=0;
    enterShop(1000);
    std::set<int> phases;uint32_t boughtAt=0;
    for(uint32_t now=1000;now<30000 && insideShop;now+=100) {
        gameClock=sim::runtime.now=now;
        auto before=shopVisits[0].phase;
        uint32_t gold=progress.gold;
        updateShop(now,.1f,0,0);phases.insert(shopVisits[0].phase);
        if(progress.gold<gold) {
            assert(before==VISIT_PAY && px==64 && py==88);
            assert(gold-progress.gold==AXE_PRICE && progress.axeTier==1);
            assert(!boughtAt);boughtAt=now;
        }
        if(!boughtAt) assert(progress.axeTier==0 && progress.gold==100);
    }
    assert(boughtAt>8000 && boughtAt<25000 && !insideShop);
    for(int phase:{VISIT_SHELF,VISIT_SELECT,VISIT_RETURN,VISIT_PAY,VISIT_EXIT}) assert(phases.count(phase));
    // Sales happen at the imp before selection, funding the planned purchase.
    progress.gold=0;progress.saleCredit=AXE_PRICE;progress.axeTier=0;enterShop(30000);
    bool sold=false;
    for(uint32_t now=30000;now<37000;now+=100) {
        gameClock=now;uint32_t gold=progress.gold;updateShop(now,.1f,0,0);
        if(progress.gold>gold) {assert(px==64 && py==88 && !progress.axeTier);sold=true;}
        if(shopVisits[0].phase==VISIT_SELECT) break;
    }
    assert(sold && progress.saleCredit==0 && progress.gold==AXE_PRICE && !progress.axeTier);
    // Cancel the unpurchased item by leaving, without charging or saving a basket.
    leaveShop(37000);assert(shopVisits[0].selection.kind==PURCHASE_NONE && progress.gold==AXE_PRICE);
    // A need changed while browsing must not silently buy something else.
    enterShop(40000);px=64;py=88;
    auto selection=plannedShopSelection();assert(selection.kind==PURCHASE_AXE);
    shopVisits[0]={VISIT_PAY,selection,40000,true};progress.axeTier=1;
    updateShop(41000,.1f,0,0);assert(progress.gold==AXE_PRICE && shopVisits[0].phase==VISIT_RECEIPT);
    // Manual control cancels automatic selection and performs no purchase.
    progress.axeTier=0;shopVisits[0]={VISIT_PAY,selection,41000,true};
    manualControl=true;updateShop(42000,.1f,0,0);
    assert(!progress.axeTier && progress.gold==AXE_PRICE && shopVisits[0].selection.kind==PURCHASE_NONE);
    // Separate heroes cannot share baskets or checkout deadlines.
    shopVisits[1]={VISIT_SELECT,selection,45000,true};
    leaveShop(43000);assert(shopVisits[1].phase==VISIT_SELECT && shopVisits[1].deadline==45000);
    std::filesystem::remove_all(temporary);
}
