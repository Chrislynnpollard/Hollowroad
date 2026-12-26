#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <string>
int main(){
    char dir[]="/tmp/hr-woodland-rares-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.bin";
    SD.root=std::filesystem::path(dir)/"sd";setup();
    static_assert(ITEM_TYPE_COUNT==142);
    for(uint8_t item=ITEM_NEEDLEBARK_KNIFE;item<=ITEM_RAINTHREAD_LEGGINGS;++item){
        progress={};progress.hp=10;progress.gold=1000;preferredSkill=PREFER_ATTACK;
        memset(packedEquipment,0,sizeof(packedEquipment));bankStore={};
        insideShop=insideCave=insideTownBank=false;strengthUntil=focusUntil=0;
        const auto *g=gearDefinition(item);assert(g && !itemDefinitions[item].buy);
        assert(itemDefinitions[item].sell>0 && !itemDefinitions[item].bonusWeight);
        assert(shopItemOffer(item).item==SHOP_ITEM_NONE);
        for(int row=3;row<manualShopOfferCount();++row)assert(manualShopOffer(row).item!=item);
        insideShop=true;buyManualShopOffer({PURCHASE_ITEM,item,0,itemAssets[item],SHELF_GEAR},1000);
        assert(equippedItem(progress,g->slot)!=item && !packedEquipment[item]);insideShop=false;
        for(const auto &other:gearDefinitions)if(other.item!=item)assert(other.slot!=g->slot || other.code!=g->code);
        packedEquipment[item]=1;assert(equipInventoryItem(item));assert(equippedItem(progress,g->slot)==item);
        if(g->slot<=GEAR_STAFF){
            progress.style=g->slot==GEAR_SWORD?STYLE_MELEE:g->slot==GEAR_BOW?STYLE_RANGED:STYLE_MAGIC;
            assert(playerAttackDelay()==g->delay && gearHeldAsset(progress,g->slot)==itemAssets[item]);
            progress.arrows=progress.runes=3;spellCast={};playerAttackAt=0;
            rats[0]={};rats[0].alive=true;rats[0].hp=255;rats[0].level=1;px=200;py=200;rats[0].x=210;rats[0].y=200;
            playerAttack(10000,0);assert(playerAttackAt==10000+g->delay);
            assert(progress.arrows==(g->slot==GEAR_BOW?2:3) && progress.runes==(g->slot==GEAR_STAFF?2:3));
        }else for(int d=0;d<4;++d)for(int p=0;p<2;++p)assert(gearOverlayAsset(progress,g->slot,d,p)!=NO_ASSET);
        for(const auto &other:gearDefinitions)if(other.slot==g->slot && other.item!=item){
            memset(packedEquipment,0,sizeof(packedEquipment));setEquippedItem(progress,other.item);
            progress.arrows=progress.runes=0;progress.logs=27;packedEquipment[item]=1;
            assert(equipInventoryItem(item) && inventorySlotsUsed()==28 && packedEquipment[other.item]==1);
        }
        memset(packedEquipment,0,sizeof(packedEquipment));progress.logs=0;packedEquipment[item]=2;
        assert(depositToBank(item)==2 && withdrawFromBank(item,1)==1);
        saveProgress(20000);progress={};assert(loadProgress() && equippedItem(progress,g->slot)==item);
        assert(saveHeroRoster() && saveHeroBanks());progress={};assert(loadHeroRoster() && loadHeroBanks());restoreHeroBank(activeHero);
        assert(equippedItem(progress,g->slot)==item && packedEquipment[item]==1 && bankStore.counts[item]==1);
        for(auto &site:deathLootSites)site={};captureHero(heroes[activeHero]);auto *site=createDeathLootSite(heroes[activeHero]);assert(site);
        unsigned index=site-deathLootSites;loadDeathLootSites();assert(deathLootSites[index].counts[item]==2);
    }
    // Each rare can actually be emitted by its configured early-enemy table.
    bool found[ITEM_TYPE_COUNT]{};randomSeed(917);
    for(int trial=0;trial<3000;++trial){
        for(auto &item:groundItems)item={};
        dropConfiguredLoot(beetleDrops,200,200,1000);dropConfiguredLoot(crabDrops,200,200,1000);dropConfiguredLoot(sproutDrops,200,200,1000);
        for(auto &item:groundItems)if(item.active)found[item.type]=true;
    }
    for(int i=ITEM_NEEDLEBARK_KNIFE;i<=ITEM_RAINTHREAD_LEGGINGS;++i)assert(found[i]);
    telemetryQueue.clear();
    telemetryEnabled=true;
    progress={};progress.hp=10;preferredSkill=PREFER_ATTACK;
    memset(packedEquipment,0,sizeof(packedEquipment));
    assert(pickupItem(ITEM_NEEDLEBARK_KNIFE)==1);
    assert(equippedItem(progress,GEAR_SWORD)==ITEM_NEEDLEBARK_KNIFE);
    std::string telemetry(telemetryQueue.data,telemetryQueue.size);
    assert(telemetry.find("\"type\":\"equipment_change\"")!=std::string::npos);
    assert(telemetry.find("\"new_item\":124")!=std::string::npos);
    assert(telemetry.find("\"source\":\"loot_pickup\"")!=std::string::npos);
    puts("PASS: 18 rare items, loot tables, shops, swaps, combat and save round trips");
}
