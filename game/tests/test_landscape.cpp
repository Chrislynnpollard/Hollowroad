#define IDLEATOM_SIMULATOR
#include "../src/world.h"
#include <cassert>
#include <cstdio>

int main() {
    // Cross-language fixtures from the offline preview selector.
    assert(sceneryVariant(0,0,100)==3);
    assert(sceneryVariant(17,10,100)==3);
    assert(sceneryVariant(47,47,436)==3);
    assert(sceneryVariant(7,31,170)==2);
    assert(sceneryVariant(31,7,338)==1);
    assert(sceneryVariant(0,47,338)==2);
    assert(sceneryVariant(47,0,338)==1);
    NavGrid grid{};
    int wetMaps=0, bridges=0;
    for(int cy=-3;cy<=3;++cy)for(int cx=-3;cx<=3;++cx) {
        selectWorldMap(cx,cy);
        assert(worldSceneryTiles && worldSceneryAssets);
        navInit(grid);
        for(int i=0;i<NAV_CELLS;++i)
            assert(bool(grid.flags[i]&NAV_OPEN)==canWalk(navCellX(i),navCellY(i)));
        int wet=0;
        for(int y=0;y<48;++y)for(int x=0;x<48;++x) {
            auto tile=worldSceneryTiles[y*48+x];
            assert(tile<64);
            auto asset=worldSceneryAssets[64*sceneryVariant(x,y,worldScenerySeed)+tile];
            assert(spriteInfo[asset].width==16 && spriteInfo[asset].height==16);
            if(tile>=32 && tile<48) {
                ++wet;float px=x*16+8,py=y*16+8;
                assert(!canWalk(px,py));
                assert(recoverSurfacePosition(px,py) && canWalk(px,py));
                float ox=px,oy=py;
                assert(!recoverSurfacePosition(px,py) && px==ox && py==oy);
            }
            if(tile>=48) {
                ++bridges;assert(isRoadTile(worldTileAt(x*16+8,y*16+8)));
                assert(canWalk(x*16+8,y*16+8));
            }
        }
        wetMaps+=wet>0;
    }
    assert(wetMaps==10 && bridges>0);
    selectWorldMap(4,0);assert(!worldSceneryTiles);
    printf("PASS: 49 scenic maps, %d wet regions, %d crossing tiles; navigation and save recovery agree.\n",wetMaps,bridges);
}
