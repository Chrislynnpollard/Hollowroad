#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>

int main(int argc,char **argv) {
    char dir[]="/tmp/hr-buildings-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.nvs";SD.root=dir;setup();
    struct Site {int cx,cy,x,y;uint16_t asset;};
    const Site sites[]={
        {0,0,328,292,ASSET_FRONTIER_OPEN_SMITHY},
        {0,-1,264,239,ASSET_FRONTIER_WAYSIDE_INN},
        {1,0,264,239,ASSET_FRONTIER_WAYSIDE_INN},
        {-1,0,136,408,ASSET_FRONTIER_HUNTERS_LEANTO},
        {-1,-1,424,224,ASSET_FRONTIER_HUNTERS_LEANTO},
        {1,-1,328,432,ASSET_FRONTIER_HUNTERS_LEANTO},
        {0,1,240,584,ASSET_FRONTIER_THATCH_COTTAGE},
        {1,1,320,284,ASSET_FRONTIER_OPEN_SMITHY},
        {-3,2,320,284,ASSET_FRONTIER_OPEN_SMITHY},
    };
    int scene=0;
    for(const auto &site:sites) {
        selectWorldMap(site.cx,site.cy);progress.chunkX=site.cx;progress.chunkY=site.cy;navInit(nav);
        bool found=false;
        for(int i=0;i<WORLD_PROP_COUNT;++i) { const auto &p=worldProps[i]; if(p.asset==site.asset && p.x==site.x && p.y==site.y)found=true; }
        assert(found);
        px=site.x;py=site.y+24;assert(canWalk(px,py));
        int goal=navCellNear(nav,px,py),start=navCellNear(nav,WORLD_SPAWN_X,WORLD_SPAWN_Y);
        assert(goal>=0 && start>=0);navBuild(nav,goal);assert(nav.distance[start]!=NAV_UNREACHABLE);
        if(site.asset==ASSET_FRONTIER_OPEN_SMITHY) {
            assert(canWalk(craftingStation.approachX,craftingStation.approachY));
            assert(!canWalk(site.x,site.y-12));
        }
        for(auto &enemy:rats)enemy.alive=false;
        for(auto &item:groundItems)item.active=false;
        px=site.x+64;py=site.y-32;recoverSurfacePosition(px,py);
        progress.worldTimeMs=0;hasRendered=false;auto rng=sim::runtime.rng;render(5000);
        assert(sim::runtime.rng==rng);
        if(argc>1) {
            std::filesystem::create_directories(argv[1]);
            std::ofstream out(std::filesystem::path(argv[1])/(std::to_string(scene)+".rgb565"),std::ios::binary);
            out.write((char*)frame.getBuffer(),frame.bufferLength());
        }
        ++scene;
    }
    puts("PASS: seven new buildings and two inn facades exist, have reachable forecourts, and render without RNG changes.");
}
