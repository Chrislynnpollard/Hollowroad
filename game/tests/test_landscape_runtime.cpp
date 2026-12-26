#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>

int main(int argc,char **argv) {
    char dir[]="/tmp/hr-landscape-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.nvs";SD.root=dir;setup();
    progress.chunkX=1;progress.chunkY=0;selectWorldMap(1,0);navInit(nav);
    float wx=0,wy=0;
    for(int i=0;i<48*48;++i)if(worldSceneryTiles[i]>=32 && worldSceneryTiles[i]<48) {
        wx=(i%48)*16+8;wy=(i/48)*16+8;break;
    }
    assert(wx && !canWalk(wx,wy));
    for(auto &item:groundItems)item.active=false;
    addGroundItem(ITEM_LOG,wx,wy,1000,7,true,0);
    assert(groundItems[0].active && groundItems[0].amount==7 && groundItems[0].persistent);
    assert(canWalk(groundItems[0].x,groundItems[0].y));
    uint8_t next=(runtimeHero+1)%HERO_COUNT;
    captureHero(heroes[next]);heroes[next].x=wx;heroes[next].y=wy;
    assert(activateHeroRuntime(next,1000));assert(canWalk(px,py));
    assert(heroes[next].progress.woodcutXp==progress.woodcutXp);
    const int chunks[][2]={{0,0},{1,0},{0,-1},{-1,0},{2,-1},{3,3},{-3,-3},{2,2}};
    int n=0;
    for(const auto &chunk:chunks) {
        selectWorldMap(chunk[0],chunk[1]);progress.chunkX=chunk[0];progress.chunkY=chunk[1];
        px=chunk[0]==1 && chunk[1]==0?510:300;py=chunk[0]==1 && chunk[1]==0?380:300;
        recoverSurfacePosition(px,py);progress.worldTimeMs=0;
        for(auto &enemy:rats)enemy.alive=false;
        for(auto &item:groundItems)item.active=false;
        auto rng=sim::runtime.rng;hasRendered=false;render(5000);
        assert(sim::runtime.rng==rng);
        if(argc>1) {
            std::filesystem::create_directories(argv[1]);
            std::ofstream out(std::filesystem::path(argv[1])/(std::to_string(n)+".rgb565"),std::ios::binary);
            out.write((char*)frame.getBuffer(),frame.bufferLength());
        }
        ++n;
    }
    puts("PASS: wet saved hero and persistent loot recovery; eight regional renders leave gameplay RNG untouched.");
}
