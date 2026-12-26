#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>

int main() {
    char dir[]="/tmp/hr-armor-progression-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.bin";
    SD.root=std::filesystem::path(dir)/"sd";setup();
    static_assert(ITEM_TYPE_COUNT==142);
    static_assert(sizeof(HeroRecord)<=1984 && sizeof(HeroBankRecord)<=1984);
    auto reset=[](){progress={};progress.hp=10;preferredSkill=PREFER_DEFENCE;
        memset(packedEquipment,0,sizeof(packedEquipment));bankStore={};
        insideShop=insideTownBank=insideCave=false;};
    auto listed=[](uint8_t item){for(uint8_t row=3;row<manualShopOfferCount();++row)
        if(manualShopOffer(row).item==item)return true;return false;};
    for(uint8_t item=ITEM_PADDED_COIF;item<=ITEM_STARWOVEN_LEGGINGS;++item) {
        const auto *gear=gearDefinition(item);assert(gear && itemAssets[item]!=NO_ASSET);
        for(const auto &other:gearDefinitions)if(other.item!=item)
            assert(other.slot!=gear->slot || other.code!=gear->code);
        // Every combat discipline unlocks stock exactly at its threshold.
        for(auto skill:{SKILL_ATTACK,SKILL_STRENGTH,SKILL_DEFENCE,SKILL_RANGED,SKILL_MAGIC}) {
            reset();
            if(gear->shopLevel>1) {
                progress.skillXp[skill]=xpTable[gear->shopLevel]-1;
                assert(!shopItemUnlocked(item) && !listed(item));
                assert(shopItemOffer(item).item==SHOP_ITEM_NONE);
                auto offer=nextShopItemOffer();
                assert(offer.item==SHOP_ITEM_NONE || shopItemUnlocked(offer.item));
                insideShop=true;progress.gold=10000;
                buyManualShopOffer({PURCHASE_ITEM,item,itemDefinitions[item].buy,itemAssets[item],SHELF_GEAR},1000);
                assert(progress.gold==10000 && !packedEquipment[item] && equippedItem(progress,gear->slot)!=item);
            }
            progress.skillXp[skill]=xpTable[gear->shopLevel];
            assert(shopItemUnlocked(item) && listed(item));
        }
        reset();progress.skillXp[SKILL_DEFENCE]=xpTable[99];progress.gold=10000;insideShop=true;
        uint8_t row=3;while(row<manualShopOfferCount() && manualShopOffer(row).item!=item)++row;
        assert(row<manualShopOfferCount());buyManualShopOffer(manualShopOffer(row),2000);
        assert(progress.gold==10000-itemDefinitions[item].buy);
        assert(equippedItem(progress,gear->slot)==item);
        for(int d=0;d<4;++d)for(int pose=0;pose<2;++pose)
            assert(gearOverlayAsset(progress,gear->slot,d,pose)!=NO_ASSET);
        // Manual swapping preserves a full inventory and all physical pieces.
        for(const auto &other:gearDefinitions)if(other.slot==gear->slot && other.item!=item) {
            reset();setEquippedItem(progress,other.item);packedEquipment[item]=1;progress.logs=27;
            assert(equipInventoryItem(item) && inventorySlotsUsed()==28);
            assert(equippedItem(progress,gear->slot)==item && packedEquipment[other.item]==1 && !packedEquipment[item]);
        }
        reset();setEquippedItem(progress,item);packedEquipment[item]=2;
        assert(depositToBank(item)==2);progress.logs=28;assert(withdrawFromBank(item)==0);
        progress.logs=27;assert(withdrawFromBank(item)==1);
        assert(bankStore.counts[item]==1 && packedEquipment[item]==1 && equippedItem(progress,gear->slot)==item);
        // Exercise load sanitization, actual roster/private-bank records, and death loot.
        progress.logs=0;saveProgress(10000);progress={};assert(loadProgress());
        assert(equippedItem(progress,gear->slot)==item);
        assert(saveHeroRoster() && saveHeroBanks());reset();
        assert(loadHeroRoster() && loadHeroBanks());restoreHeroBank(activeHero);
        assert(equippedItem(progress,gear->slot)==item && packedEquipment[item]==1 && bankStore.counts[item]==1);
        for(auto &site:deathLootSites)site={};
        captureHero(heroes[activeHero]);auto *site=createDeathLootSite(heroes[activeHero]);assert(site);
        unsigned index=site-deathLootSites;loadDeathLootSites();assert(deathLootSites[index].counts[item]==2);
    }
    reset();for(uint8_t item=ITEM_PADDED_COIF;item<=ITEM_STARWOVEN_LEGGINGS;++item)packedEquipment[item]=1;
    for(auto role:{PREFER_DEFENCE,PREFER_RANGED,PREFER_MAGIC}) {
        suggestSkill(role);
        assert(equippedItem(progress,GEAR_HEAD)==(role==PREFER_DEFENCE?ITEM_IRONWATCH_HELM:role==PREFER_RANGED?ITEM_DUSKTRACKER_HOOD:ITEM_STARWOVEN_HOOD));
        assert(equippedItem(progress,GEAR_CHEST)==(role==PREFER_DEFENCE?ITEM_IRONWATCH_MAIL:role==PREFER_RANGED?ITEM_DUSKTRACKER_JACKET:ITEM_STARWOVEN_ROBES));
        assert(gearAccuracy(progress,role==PREFER_MAGIC)<=40);
        for(uint8_t item=ITEM_PADDED_COIF;item<=ITEM_STARWOVEN_LEGGINGS;++item)
            assert(packedEquipment[item]+(equippedItem(progress,gearDefinition(item)->slot)==item)==1);
    }
    printf("PASS: equipment gameplay and current saves\n");
}
