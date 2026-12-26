#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>

int main() {
    char dir[]="/tmp/hr-weapons-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.bin";
    SD.root=std::filesystem::path(dir)/"sd";setup();
    static_assert(ITEM_TYPE_COUNT==142 && sizeof(HeroRecord)<=1984 && sizeof(HeroBankRecord)<=1984);
    auto reset=[](){progress={};progress.hp=10;preferredSkill=PREFER_ATTACK;
        memset(packedEquipment,0,sizeof(packedEquipment));bankStore={};
        insideShop=insideTownBank=insideCave=false;spellCast={};
        strengthUntil=focusUntil=0;playerAttackAt=0;runtimeHero=activeHero=0;};
    for(uint8_t item=ITEM_RUSTGUARD_SABRE;item<=ITEM_ASTRAL_CROOK;++item) {
        const auto *g=gearDefinition(item);assert(g && itemAssets[item]!=NO_ASSET);
        uint8_t style=g->slot==GEAR_SWORD?STYLE_MELEE:g->slot==GEAR_BOW?STYLE_RANGED:STYLE_MAGIC;
        for(const auto &other:gearDefinitions)if(other.item!=item)assert(other.slot!=g->slot || other.code!=g->code);
        reset();progress.skillXp[SKILL_ATTACK]=xpTable[g->shopLevel]-1;
        assert(!shopItemUnlocked(item) && shopItemOffer(item).item==SHOP_ITEM_NONE);
        for(int row=3;row<manualShopOfferCount();++row)assert(manualShopOffer(row).item!=item);
        progress.skillXp[SKILL_ATTACK]++;assert(shopItemUnlocked(item));
        progress.style=style;progress.gold=10000;insideShop=true;
        uint8_t row=3;while(row<manualShopOfferCount() && manualShopOffer(row).item!=item)++row;
        assert(row<manualShopOfferCount());buyManualShopOffer(manualShopOffer(row),1000);
        assert(progress.gold==10000-itemDefinitions[item].buy && equippedItem(progress,g->slot)==item);
        assert(gearHeldAsset(progress,g->slot)==itemAssets[item]);
        // New weapons obey normal ammo/rune consumption and exact cooldowns.
        reset();progress.style=style;setEquippedItem(progress,item);progress.arrows=progress.runes=10;
        assert(playerAttackDelay()==g->delay);
        assert(playerMaxHit(10000)==(style==STYLE_MELEE?1:style==STYLE_RANGED?2:3)+g->power);
        Rat &target=rats[0];target={};target.alive=true;target.hp=255;target.level=1;
        px=200;py=200;target.x=210;target.y=200;sim::runtime.now=10000;
        playerAttack(10000,0);assert(playerAttackAt==10000+g->delay);
        assert(progress.arrows==(style==STYLE_RANGED?9:10));assert(progress.runes==(style==STYLE_MAGIC?9:10));
        playerAttack(10001,0);assert(playerAttackAt==10000+g->delay);
        assert(progress.arrows==(style==STYLE_RANGED?9:10));assert(progress.runes==(style==STYLE_MAGIC?9:10));
        // Full-bag swaps across all weapons in this slot retain physical items.
        for(const auto &other:gearDefinitions)if(other.slot==g->slot && other.item!=item) {
            reset();progress.style=style;setEquippedItem(progress,other.item);packedEquipment[item]=1;progress.logs=27;
            assert(equipInventoryItem(item) && inventorySlotsUsed()==28);
            assert(equippedItem(progress,g->slot)==item && packedEquipment[other.item]==1 && !packedEquipment[item]);
        }
        reset();progress.style=style;setEquippedItem(progress,item);packedEquipment[item]=2;
        assert(depositToBank(item)==2);progress.logs=28;assert(withdrawFromBank(item)==0);
        progress.logs=27;assert(withdrawFromBank(item)==1);progress.logs=0;
        saveProgress(12000);progress={};assert(loadProgress() && equippedItem(progress,g->slot)==item);
        assert(saveHeroRoster() && saveHeroBanks());reset();assert(loadHeroRoster() && loadHeroBanks());restoreHeroBank(activeHero);
        assert(equippedItem(progress,g->slot)==item && packedEquipment[item]==1 && bankStore.counts[item]==1);
        for(auto &site:deathLootSites)site={};captureHero(heroes[activeHero]);auto *site=createDeathLootSite(heroes[activeHero]);assert(site);
        unsigned index=site-deathLootSites;loadDeathLootSites();assert(deathLootSites[index].counts[item]==2);
    }
    reset();for(uint8_t i=ITEM_RUSTGUARD_SABRE;i<=ITEM_ASTRAL_CROOK;++i)packedEquipment[i]=1;
    for(auto role:{PREFER_ATTACK,PREFER_RANGED,PREFER_MAGIC}) {
        suggestSkill(role);
        uint8_t slot=role==PREFER_ATTACK?GEAR_SWORD:role==PREFER_RANGED?GEAR_BOW:GEAR_STAFF;
        assert(equippedItem(progress,slot)==(role==PREFER_ATTACK?ITEM_DAWNSTEEL_LONGSWORD:role==PREFER_RANGED?ITEM_MOONSTRING_LONGBOW:ITEM_ASTRAL_CROOK));
        for(uint8_t i=ITEM_RUSTGUARD_SABRE;i<=ITEM_ASTRAL_CROOK;++i)assert(packedEquipment[i]+(equippedItem(progress,gearDefinition(i)->slot)==i)==1);
    }
    printf("PASS: equipment gameplay and current saves\n");
}
