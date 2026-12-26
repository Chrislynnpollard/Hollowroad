#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <set>
int main(){
    char dir[]="/tmp/hr-woodland-enemies-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.bin";
    SD.root=(std::filesystem::path(__FILE__).parent_path().parent_path()/"sdcard").string();setup();
    struct Site {int x,y;uint8_t definition;};
    const Site sites[]={{-1,0,ENEMY_THORN_BEETLE},{0,1,ENEMY_THORN_BEETLE},
        {1,1,ENEMY_BURROW_CRAB},{1,0,ENEMY_BURROW_CRAB},
        {-1,-1,ENEMY_MISTCAP_SPROUT},{1,-1,ENEMY_MISTCAP_SPROUT}};
    const char *names[]={"thorn_beetle","burrow_crab","mistcap_sprout"};
    std::set<uint16_t> frames;
    for(auto site:sites){
        progress={};progress.hp=10;progress.chunkX=site.x;progress.chunkY=site.y;
        insideShop=insideTownBank=insideCave=false;selectWorldMap(site.x,site.y);
        for(auto &rat:rats)rat.alive=false;
        assert(encounters[3].enemyDefinition==site.definition);
        spawnRat(3,1000);Rat &enemy=rats[3];
        assert(enemy.alive && enemy.enemyDefinition==site.definition);
        assert(!enemy.isBoss && !enemy.isCampWarden && !enemy.isRuneKeeper && !enemy.isHumanoid);
        const auto &def=enemyDefinitions[site.definition];
        assert(enemy.hp==def.hpBase+enemy.level*def.hpPerLevel);
        assert(enemyBaseDamage(enemy)==def.damageBase+enemy.level/def.damageStepLevels*def.damagePerStep);
        assert(enemy.attackAt==1000+def.attackIntervalMs);
        assert(!strcmp(enemyKind(enemy),names[site.definition-ENEMY_THORN_BEETLE]));
        assert(!updateToadTongue(10000,3));
        challengeDrive.journey=CHALLENGE_IDLE;
        preferredSkill=PREFER_ATTACK;
        resting=seekingShop=seekingBank=seekingCraft=false;
        chopTarget=-1;
        px=site.x>0?12:site.x<0?756:280;
        py=site.x!=0?168:site.y>0?12:756;
        navInit(nav);
        int32_t startCell=navCellNear(nav,px,py),goalCell=navCellNear(nav,enemy.x,enemy.y);
        assert(startCell>=0 && goalCell>=0);
        navBuild(nav,goalCell);
        assert(nav.distance[startCell]!=NAV_UNREACHABLE);
        float routeX=px,routeY=py;
        for(int step=0;step<20000 && hypotf(enemy.x-routeX,enemy.y-routeY)>playerAttackRange();++step){
            float nextX,nextY;
            assert(navNextPoint(nav,routeX,routeY,enemy.x,enemy.y,nextX,nextY));
            float dx=nextX-routeX,dy=nextY-routeY,distance=hypotf(dx,dy);
            assert(distance>0);
            float amount=fminf(distance,.594f);
            movePlayer(routeX,routeY,dx/distance*amount,dy/distance*amount);
        }
        assert(hypotf(enemy.x-routeX,enemy.y-routeY)<=playerAttackRange());
        px=routeX;py=routeY;
        assert(nearestRatInRange()==3);
        int keeper=runeKeeperEncounterIndex();assert(keeper>=0 && encounters[keeper].enemyDefinition==ENEMY_WOOD_RAT);
        for(int d=0;d<4;++d)for(int pose=0;pose<3;++pose){
            enemy.direction=d;enemy.biteAt=pose==2?100:0;enemy.walking=pose==1;
            uint16_t asset=ratPose(enemy,pose==1?220:200);frames.insert(asset);
            assert(spriteInfo[asset].width==32 && spriteInfo[asset].height==32);
            const auto *data=spritePixels(asset);assert(data);
            uint32_t hash=2166136261u;for(int p=0;p<1024;++p)hash=(hash^data[p])*16777619u;
            printf("frame %u %u\n",asset,hash);
        }
    }
    assert(frames.size()==36);
    // Real kills must only emit this species' pool, and must leave many kills empty.
    randomSeed(821);unsigned found[ITEM_TYPE_COUNT]{};
    for(int species=0;species<3;++species){
        unsigned empty=0;
        for(int trial=0;trial<2500;++trial){
            progress={};progress.hp=10;for(auto &drop:groundItems)drop={};
            rats[0]={};auto &enemy=rats[0];enemy.alive=true;enemy.enemyDefinition=ENEMY_THORN_BEETLE+species;
            enemy.level=1;enemy.x=px;enemy.y=py;enemy.hp=0;
            resolveEnemyDamage(10000,0,1,false);assert(!enemy.alive);bool rare=false;
            for(const auto &drop:groundItems)if(drop.active && drop.type>=ITEM_NEEDLEBARK_KNIFE){
                bool allowed=false;
                auto check=[&](const auto &table){for(const auto &row:table)if(row.item==drop.type)allowed=true;};
                if(species==0)check(beetleDrops);else if(species==1)check(crabDrops);else check(sproutDrops);
                assert(allowed && drop.amount==1);++found[drop.type];rare=true;
            }
            if(!rare)++empty;
        }
        assert(empty>2200); // Six independent 1% rolls: about 94% of kills have no new rare.
    }
    for(int item=ITEM_NEEDLEBARK_KNIFE;item<ITEM_TYPE_COUNT;++item)assert(found[item]>5 && found[item]<60);
#ifdef HOLLOWROAD_SD_ART
    equipmentPack.close();equipmentCache.clear();SD.root=std::string(dir)+"/missing";
    equipmentRetryAt=0;sim::runtime.now+=4000;
    Rat fallback{};fallback.enemyDefinition=ENEMY_THORN_BEETLE;fallback.direction=2;
    assert(ratPose(fallback,200)==ratAssetIds[2][0] && equipmentArtFault);
    SD.root=(std::filesystem::path(__FILE__).parent_path().parent_path()/"sdcard").string();
    sim::runtime.now+=4000;assert(ratPose(fallback,200)==thornBeetleAssetIds[2][0] && !equipmentArtFault);
#endif
    puts("PASS: six encounters, enemy stats/poses, species drops and scarcity");
}
