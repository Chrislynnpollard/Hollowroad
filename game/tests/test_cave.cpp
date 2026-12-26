#include <assert.h>
#include <stdio.h>
#include "../src/woodland_assets.h"
#include "../src/cave.h"

static bool walkTo(float &x,float &y,float gx,float gy) {
    for(int step=0;step<6000 && hypotf(x-gx,y-gy)>7;step++) {
        float px,py;if(!caveNextPoint(x,y,gx,gy,px,py))return false;
        float dx=px-x,dy=py-y,d=hypotf(dx,dy);if(d==0)return false;
        moveCavePlayer(x,y,dx/d*.6f,dy/d*.6f);
    }
    return hypotf(x-gx,y-gy)<=7;
}

int main() {
    assert(CAVE_ENTRY_X==376 && CAVE_ENTRY_Y==744);
    assert(CAVE_LADDER_X==104 && CAVE_LADDER_Y==88);
    assert(CAVE_MUSHROOM_COUNT==12 && CAVE_FLINT_COUNT==10);
    bool damp=false, mineral=false, plain=false;
    for (int row=0; row<CAVE_ROWS; row++) {
        for (int column=0; column<CAVE_COLUMNS; column++) {
            int cell=row*CAVE_COLUMNS+column;
            assert(caveFloorVariants[cell]<4);
            if (!caveTiles[cell]) continue;
            damp |= caveFloorVariants[cell]==3;
            mineral |= caveFloorVariants[cell]==2;
            plain |= caveFloorVariants[cell]==0;
            // No isolated floor pockets from clipped chamber corners.
            float nextX,nextY;
            assert(caveNextPoint(column*16+8,row*16+8,CAVE_ENTRY_X,CAVE_ENTRY_Y,nextX,nextY));
        }
    }
    assert(damp && mineral && plain);
    assert(caveCanWalk(CAVE_ENTRY_X,CAVE_ENTRY_Y));
    for(const auto &spawn:caveMushroomSpawns) {
        assert(caveCanWalk(spawn.x,spawn.y));
        float x=CAVE_ENTRY_X,y=CAVE_ENTRY_Y;
        assert(walkTo(x,y,spawn.x,spawn.y));
        assert(walkTo(x,y,CAVE_LADDER_X,CAVE_LADDER_Y));
        assert(walkTo(x,y,CAVE_ENTRY_X,CAVE_ENTRY_Y));
    }
    for(const auto &spawn:caveFlintSpawns) {
        assert(caveCanWalk(spawn.x,spawn.y));
        float fx=CAVE_ENTRY_X,fy=CAVE_ENTRY_Y;
        assert(walkTo(fx,fy,spawn.x,spawn.y));
        assert(walkTo(fx,fy,CAVE_LADDER_X,CAVE_LADDER_Y));
    }
    float x=CAVE_ENTRY_X,y=CAVE_ENTRY_Y;
    assert(caveCanWalk(CAVE_LADDER_X,CAVE_LADDER_Y));
    assert(walkTo(x,y,CAVE_LADDER_X,CAVE_LADDER_Y));
    assert(caveCanWalk(CAVE_BEAR_X,CAVE_BEAR_Y));
    x=CAVE_ENTRY_X;y=CAVE_ENTRY_Y;
    assert(walkTo(x,y,CAVE_BEAR_X,CAVE_BEAR_Y));
    assert(caveBearAppears(0) && caveBearAppears(34) && !caveBearAppears(35));
    assert(caveBearLevel()==18);
    assert(caveBearMaxHp(18)>45+18*3);
    assert(caveBearMaxHit(18)>4+18/3);
    assert(CAVE_IMP_COUNT==6);
    for (const auto &imp : caveImpSpawns) {
        assert(caveCanWalk(imp.x,imp.y));
        float ix=CAVE_ENTRY_X, iy=CAVE_ENTRY_Y;
        // Cave navigation targets tile centers; combat starts within 58 px.
        assert(walkTo(ix,iy,(imp.x / 16) * 16 + 8,(imp.y / 16) * 16 + 8));
    }
    for (const auto &prop : caveProps) assert(caveCanWalk(prop.x,prop.y));
    assert(caveImpDropsArmor(34) && !caveImpDropsArmor(35));
    puts("PASS: cave resources, ladder, and fixed-level rare dark-grizzly chamber are reachable.");
}
