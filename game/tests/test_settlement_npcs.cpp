#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>

int main(int argc,char **argv) {
    char dir[]="/tmp/hr-npcs-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.nvs";SD.root=dir;setup();
    manualControl=true;
    for(auto &enemy:rats)enemy.alive=false;
    int failures=0;
    for(size_t i=0;i<SETTLEMENT_NPC_COUNT;++i) {
        const auto &n=settlementNpcs[i];
        progress.chunkX=n.room==NPC_OTHER_SHOP?1:n.chunkX;progress.chunkY=n.room==NPC_OTHER_SHOP?1:n.chunkY;
        selectWorldMap(progress.chunkX,progress.chunkY);
        insideShop=n.room==NPC_SHOP || n.room==NPC_OTHER_SHOP;
        insideTownBank=n.room==NPC_BANK;insideCave=false;
        assert(settlementNpcVisible(i));
        assert(strlen(n.name)+strlen(n.role)+3<=39);
        for(auto line:n.lines)assert(strlen(line)<=39);
        if(n.room==NPC_OUTDOORS && !canWalk(n.x,n.y)) {
            fprintf(stderr,"Blocked NPC %s at %d,%d in %d,%d\n",n.name,n.x,n.y,n.chunkX,n.chunkY);++failures;float x=n.x,y=n.y;recoverSurfacePosition(x,y);fprintf(stderr,"  dry: %.0f,%.0f\n",x,y);
        }
        if(n.room==NPC_OUTDOORS) {
            navInit(nav);int start=navCellNear(nav,WORLD_SPAWN_X,WORLD_SPAWN_Y);
            int goal=navCellNear(nav,n.x,n.y);assert(start>=0 && goal>=0);
            navBuild(nav,goal);assert(nav.distance[start]!=NAV_UNREACHABLE);
        }
        px=n.x;py=n.y;
        assert(nearestSettlementNpc()==(int)i);
        auto rng=sim::runtime.rng;uint32_t gold=progress.gold;uint16_t hp=progress.hp;
        inspect();assert(strstr(message,n.name));
        assert(strstr(message,n.lines[0]));
        assert(talkToSettlementNpc());assert(strstr(message,n.lines[1]));
        assert(sim::runtime.rng==rng && progress.gold==gold && progress.hp==hp);
        if(!strstr(manualInteractionPrompt(),"talk")) {fprintf(stderr,"Service overlap: %s: %s\n",n.name,manualInteractionPrompt());++failures;}
        insideCave=true;assert(!settlementNpcVisible(i));insideCave=false;
    }
    assert(failures==0);
    // Commerce and exits retain priority over chatting to anyone nearby.
    progress.chunkX=0;progress.chunkY=-1;selectWorldMap(0,-1);
    insideShop=true;insideTownBank=false;px=64;py=88;
    assert(strstr(manualInteractionPrompt(),"trade"));inspect();assert(interactionPanel==InteractionPanel::SHOP);
    interactionPanel=InteractionPanel::NONE;px=64;py=114;
    assert(strstr(manualInteractionPrompt(),"leave"));
    px=30;py=90;messageUntil=0;settlementChatterAt[activeHero]=0;
    sim::runtime.now=100000;gameClock=100000;
    auto before=messageVersion;updateSettlementChatter(100000);assert(messageVersion!=before);
    before=messageVersion;messageUntil=0;updateSettlementChatter(100001);assert(messageVersion==before);
    // Capture both room renderers, the bank, and the larger town population.
    const int scenes[][3]={{0,0,1},{0,-1,1},{1,0,1},{2,-3,1},{2,-3,2},{2,-3,0},{0,0,0}};
    int scene=0;
    for(auto &where:scenes) {
        progress.chunkX=where[0];progress.chunkY=where[1];selectWorldMap(where[0],where[1]);
        insideShop=where[2]==1;insideTownBank=where[2]==2;insideCave=false;
        px=where[2]?64:304;py=where[2]?106:336;messageUntil=0;progress.worldTimeMs=0;
        auto rng=sim::runtime.rng;hasRendered=false;render(gameMillis());assert(rng==sim::runtime.rng);
        if(argc>1) {
            std::filesystem::create_directories(argv[1]);
            std::ofstream out(std::filesystem::path(argv[1])/(std::to_string(scene)+".rgb565"),std::ios::binary);
            out.write((char*)frame.getBuffer(),frame.bufferLength());
        }
        ++scene;
    }
    progress.chunkX=0;progress.chunkY=-1;selectWorldMap(0,-1);
    insideShop=true;insideTownBank=false;px=30;py=90;
    testSpeed=20;inspect();assert(strstr(message,"Hett"));
    assert(messageUntil-gameMillis()==80000);
    hasRendered=false;render(gameMillis());
    bool spoken=false;for(const auto &text:sim::runtime.lastText)if(text.text.find("Hett (inn helper)")!=std::string::npos)spoken=true;
    assert(spoken);
    for(const auto &text:sim::runtime.lastText) {
        assert(text.x>=0 && text.y>=0);
        assert(text.x+text.text.size()*6<=SCREEN_W && text.y+8<=SCREEN_H);
    }
    if(argc>1) {
        std::ofstream out(std::filesystem::path(argv[1])/"7.rgb565",std::ios::binary);
        out.write((char*)frame.getBuffer(),frame.bufferLength());
    }
    puts("PASS: NPC visibility, positions, dialogue, service priority, chatter cooldown and seven scene renders.");
}
