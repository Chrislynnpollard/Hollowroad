#pragma once
#include <stdint.h>
#include <math.h>
#include "cave_map.h"
#include "game_rules.h"

constexpr uint32_t CAVE_BEAR_REROLL_MS = gameRules::CAVE_BEAR_REROLL_MS;
constexpr uint8_t CAVE_BEAR_CHANCE = gameRules::CAVE_BEAR_CHANCE;
constexpr float CAVE_BEAR_X = gameRules::CAVE_BEAR_X, CAVE_BEAR_Y = gameRules::CAVE_BEAR_Y;
constexpr uint8_t CAVE_BEAR_ACTIVATION_RADIUS = gameRules::CAVE_BEAR_ACTIVATION_RADIUS;
constexpr uint8_t CAVE_BEAR_LEASH_RADIUS = gameRules::CAVE_BEAR_LEASH_RADIUS;

using CaveImpSpawn = gameRules::CaveSpawn;
constexpr uint8_t CAVE_IMP_COUNT = 6;
static constexpr const CaveImpSpawn (&caveImpSpawns)[CAVE_IMP_COUNT] = gameRules::caveSpawns;
constexpr uint8_t CAVE_IMP_ACTIVATION_RADIUS = gameRules::CAVE_IMP_ACTIVATION_RADIUS;
constexpr uint8_t CAVE_IMP_LEASH_RADIUS = gameRules::CAVE_IMP_LEASH_RADIUS;
constexpr uint32_t CAVE_IMP_RESPAWN_MS = gameRules::CAVE_IMP_RESPAWN_MS;

inline bool caveImpDropsArmor(uint8_t roll) { return roll < gameRules::IMP_ARMOR_DROP_PERCENT; }

inline bool caveBearAppears(uint8_t roll) { return roll < CAVE_BEAR_CHANCE; }
constexpr uint8_t CAVE_BEAR_LEVEL = gameRules::CAVE_BEAR_LEVEL;
inline uint8_t caveBearLevel() { return CAVE_BEAR_LEVEL; }
inline uint8_t caveBearMaxHp(uint8_t level) { return gameRules::CAVE_BEAR_HP_BASE + level * gameRules::CAVE_BEAR_HP_PER_LEVEL; }
inline uint8_t caveBearMaxHit(uint8_t level) { return gameRules::CAVE_BEAR_DAMAGE_BASE + level / gameRules::CAVE_BEAR_DAMAGE_STEP_LEVELS; }

inline bool caveCanWalk(float x,float y) {
    if (x<4 || y<4 || x>=CAVE_WIDTH-4 || y>=CAVE_HEIGHT-4) return false;
    int left=(int)(x-4)/CAVE_TILE_SIZE, right=(int)(x+4)/CAVE_TILE_SIZE;
    int top=(int)(y-4)/CAVE_TILE_SIZE, bottom=(int)(y+4)/CAVE_TILE_SIZE;
    return caveTiles[top*CAVE_COLUMNS+left] && caveTiles[top*CAVE_COLUMNS+right]
        && caveTiles[bottom*CAVE_COLUMNS+left] && caveTiles[bottom*CAVE_COLUMNS+right];
}

inline void moveCavePlayer(float &x,float &y,float dx,float dy) {
    int steps=(int)ceilf(fmaxf(fabsf(dx),fabsf(dy))); if(steps<1) steps=1;
    for(int i=0;i<steps;i++) { if(caveCanWalk(x+dx/steps,y)) x+=dx/steps; if(caveCanWalk(x,y+dy/steps)) y+=dy/steps; }
}

inline bool caveNextPoint(float sx,float sy,float gx,float gy,float &px,float &py) {
    static uint16_t distance[CAVE_COLUMNS*CAVE_ROWS], queue[CAVE_COLUMNS*CAVE_ROWS];
    for(uint16_t&i:distance)i=0xffff;
    int goalX=(int)gx/CAVE_TILE_SIZE, goalY=(int)gy/CAVE_TILE_SIZE, startX=(int)sx/CAVE_TILE_SIZE, startY=(int)sy/CAVE_TILE_SIZE;
    if(goalX<0||goalY<0||goalX>=CAVE_COLUMNS||goalY>=CAVE_ROWS||startX<0||startY<0||startX>=CAVE_COLUMNS||startY>=CAVE_ROWS) return false;
    if(!caveCanWalk(sx,sy) || !caveCanWalk(gx,gy))return false;
    // A cell center can be farther than pickup range from an off-center drop.
    if(startX==goalX && startY==goalY){px=gx;py=gy;return true;}
    uint16_t head=0,tail=0,goal=goalY*CAVE_COLUMNS+goalX; distance[goal]=0; queue[tail++]=goal;
    static const int8_t dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
    while(head<tail){uint16_t c=queue[head++];int x=c%CAVE_COLUMNS,y=c/CAVE_COLUMNS;for(int d=0;d<4;d++){int nx=x+dx[d],ny=y+dy[d];if(nx<0||ny<0||nx>=CAVE_COLUMNS||ny>=CAVE_ROWS)continue;uint16_t n=ny*CAVE_COLUMNS+nx;if(!caveTiles[n]||distance[n]!=0xffff)continue;distance[n]=distance[c]+1;queue[tail++]=n;}}
    uint16_t start=startY*CAVE_COLUMNS+startX;if(distance[start]==0xffff)return false;uint16_t best=start;
    for(int d=0;d<4;d++){int nx=startX+dx[d],ny=startY+dy[d];if(nx<0||ny<0||nx>=CAVE_COLUMNS||ny>=CAVE_ROWS)continue;uint16_t n=ny*CAVE_COLUMNS+nx;if(distance[n]<distance[best])best=n;}
    px=(best%CAVE_COLUMNS)*CAVE_TILE_SIZE+CAVE_TILE_SIZE/2;py=(best/CAVE_COLUMNS)*CAVE_TILE_SIZE+CAVE_TILE_SIZE/2;return true;
}
