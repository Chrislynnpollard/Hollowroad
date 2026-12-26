#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <cstdio>

int main(int argc,char **argv) {
    char temporary[]="/tmp/hollowroad-visitors-XXXXXX";assert(mkdtemp(temporary));
    SD.root=temporary;sim::runtime.nvs=std::filesystem::path(temporary)/"save.nvs";
    setup();manualControl=true;
    insideShop=insideTownBank=insideCave=false;
    heroes[1].preferred=PREFER_WOODCUTTING;
    heroes[1].progress.hp=1;
    setEquippedItem(heroes[1].progress,ITEM_RANGER_HOOD);
    setEquippedItem(heroes[1].progress,ITEM_YEW_BOW);
    heroes[1].progress.style=STYLE_RANGED;
    snprintf(heroes[1].name,sizeof(heroes[1].name),"Briar");
    HeroRuntime before=heroes[1];
    auto bankBefore=heroBanks[1];
    visitorVisit=0;updateRosterVisitor(100);
    assert(!rosterVisitor.visible);
    updateRosterVisitor(15100);
    assert(rosterVisitor.visible && rosterVisitor.source==1);
    assert(!strcmp(rosterVisitor.name,"Briar"));
    assert(rosterVisitor.equipped[GEAR_HEAD]==ITEM_RANGER_HOOD);
    assert(rosterVisitor.equipped[GEAR_BOW]==ITEM_YEW_BOW);
    assert(canWalk(rosterVisitor.x,rosterVisitor.y));
    assert(memcmp(&before,&heroes[1],sizeof(before))==0);
    frame.fillScreen(0);drawRosterVisitor(rosterVisitor.x-SCREEN_W/2,rosterVisitor.y-80);
    frame.pushSprite(0,0);
    bool named=false;
    for(const auto &text:sim::runtime.lastText) if(text.text=="Briar") named=true;
    assert(named);
    if(argc>1) {
        sim::runtime.output=argv[1];std::filesystem::create_directories(sim::runtime.output);
        frame.fillScreen(0);drawRosterVisitor(rosterVisitor.x-SCREEN_W/2,rosterVisitor.y-80);
        std::ofstream out(sim::runtime.output/"visitor.rgb565",std::ios::binary);
        out.write((char*)frame.getBuffer(),frame.bufferLength());
    }
    // Combat can target only the focused runtime; a 1-HP visitor is never an actor.
    px=rosterVisitor.x;py=rosterVisitor.y;invulnerableUntil=UINT32_MAX/2;
    for(int n=0;n<100;++n) {updateRats(gameMillis(),.08f);updateCombat(gameMillis());}
    assert(memcmp(&before,&heroes[1],sizeof(before))==0);
    assert(memcmp(&bankBefore,&heroBanks[1],sizeof(bankBefore))==0);
    updateRosterVisitor(60100);assert(!rosterVisitor.visible);
    updateRosterVisitor(180100);assert(rosterVisitor.visible);
    insideCave=true;updateRosterVisitor(180101);assert(!rosterVisitor.visible);
    insideCave=false;
    // Skilled-only distant regions; novices won't appear in late-game districts.
    progress.chunkX=3;selectWorldMap(3,0);updateRosterVisitor(200000);
    visitorVisit=3;
    updateRosterVisitor(215000);assert(!rosterVisitor.visible);
    // Focus is the saved character's actual location/bank, not the clone's location.
    progress.chunkX=0;selectWorldMap(0,0);
    heroes[1].x=WORLD_SPAWN_X;
    assert(switchControlledHeroTo(1,gameMillis()));
    updateRosterVisitor(220000);assert(!rosterVisitor.visible);
    assert(equippedItem(progress,GEAR_HEAD)==ITEM_RANGER_HOOD);
    assert(progress.hp==1);
    assert(saveHeroRoster());assert(loadHeroRoster());
    assert(equippedItem(progress,GEAR_BOW)==ITEM_YEW_BOW);
    puts("PASS: cosmetic snapshots, equipment, timed visits, location checks, frozen saves/banks, switching and persistence");
}
