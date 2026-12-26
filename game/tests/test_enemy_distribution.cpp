#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <set>
int main(){
    buildXpTable();std::set<int> levels,definitions;
    auto check=[&](const auto &maps){for(const auto &map:maps){
        progress={};progress.chunkX=map.x;progress.chunkY=map.y;
        insideShop=insideCave=insideTownBank=false;selectWorldMap(map.x,map.y);
        for(int i=0;i<ENCOUNTER_COUNT;++i){
            spawnRat(i,1000);const auto &r=rats[i];const auto &e=encounters[i];
            assert(r.enemyDefinition==e.enemyDefinition && r.isBoss==bool(e.boss));
            int expected=std::min(30,(r.isBoss?10:i+1)+worldEncounterBonuses[i]+(r.isRuneKeeper?2:0));
            if(r.isCampWarden)expected=6;
            assert(r.level==expected && r.hp==enemyMaxHp(r));
            assert(r.level>=1 && r.level<=30);levels.insert(r.level);definitions.insert(r.enemyDefinition);
            if(atTownBankChunk())assert(!inMossgateSanctuary(r.x,r.y));
            if(r.isQuarryBoss)assert(r.level==25);
        }
    }};
    const WorldChunkCoord inner[]={{-1,-1},{0,-1},{1,-1},{-1,0},{1,0},{-1,1},{0,1},{1,1}};
    randomSeed(59);check(inner);check(tier2Maps);check(frontierMaps);
    const WorldChunkCoord graveyard[]={{0,-4}};check(graveyard);
    for(int id=0;id<ENEMY_DEFINITION_COUNT;++id)assert(definitions.count(id));
    for(int level=21;level<=30;++level)assert(levels.count(level));
    const uint8_t species[]={ENEMY_BRISTLE_BOAR,ENEMY_SLATEBACK_WOLF,ENEMY_CARRION_HAWK,ENEMY_WHITE_TUSK};
    const uint16_t (*tables[])[3]={bristleBoarAssetIds,slatebackWolfAssetIds,carrionHawkAssetIds,whiteTuskAssetIds};
    for(int i=0;i<4;++i){
        Rat r{};r.enemyDefinition=species[i];r.isBoss=i==3;r.level=20;
        assert(enemyMaxHp(r)>0 && enemyBaseDamage(r)>0);
        for(int d=0;d<4;++d)for(int pose=0;pose<3;++pose){
            r.direction=d;r.walking=pose==1;r.biteAt=pose==2?100:0;
            assert(ratPose(r,pose==1?300:200)==tables[i][d][pose]);
            assert(spritePixels(ratPose(r,pose==1?300:200)));
        }
    }
    // A regular new animal must not drop rat claws/whiskers or another species' rares.
    for(int kind=0;kind<3;++kind)for(int trial=0;trial<100;++trial){
        progress={};progress.hp=10;for(auto &item:groundItems)item={};
        rats[0]={};rats[0].alive=true;rats[0].level=1;rats[0].enemyDefinition=species[kind];
        resolveEnemyDamage(10000,0,1,false);
        for(const auto &item:groundItems)if(item.active){
            assert(item.type!=ITEM_RAT_CLAWS && item.type!=ITEM_COARSE_WHISKERS);
            assert(item.type<ITEM_TINLEAF_DIRK);
        }
    }
    puts("PASS: 48 ring maps plus graveyard, level coverage, species art, sanctuary and animal loot");
}
