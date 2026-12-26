#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>

int main() {
    char dir[]="/tmp/hr-loot-armor-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.bin";
    SD.root=std::filesystem::path(dir)/"sd";setup();
    static_assert(ITEM_TYPE_COUNT==142 && sizeof(HeroRecord)<1984);
    auto reset=[&](){progress={};progress.hp=10;preferredSkill=PREFER_DEFENCE;
        memset(packedEquipment,0,sizeof(packedEquipment));bankStore={};
        insideShop=insideTownBank=insideCave=false;};
    reset();pickupItem(ITEM_CLOTH_CHEST_1);pickupItem(ITEM_SCAVENGER_VEST);
    assert(equippedItem(progress,GEAR_CHEST)==ITEM_SCAVENGER_VEST);
    assert(packedEquipment[ITEM_CLOTH_CHEST_1]==1);
    pickupItem(ITEM_LEATHER_JACKET);assert(equippedItem(progress,GEAR_CHEST)==ITEM_LEATHER_JACKET);
    preferredSkill=PREFER_MAGIC;pickupItem(ITEM_CLOTH_CHEST_3);pickupItem(ITEM_RUNEKEEPER_VESTMENTS);
    assert(equippedItem(progress,GEAR_CHEST)==ITEM_RUNEKEEPER_VESTMENTS);
    assert(gearArmor(progress,GEAR_CHEST)==4 && gearAccuracy(progress,true)==16);
    preferredSkill=PREFER_RANGED;pickupItem(ITEM_LEATHER_PANTS);pickupItem(ITEM_TRAILWARDEN_LEGGINGS);
    assert(equippedItem(progress,GEAR_LEGS)==ITEM_TRAILWARDEN_LEGGINGS);
    assert(gearAccuracy(progress,false)==10 && packedEquipment[ITEM_LEATHER_PANTS]==1);
    for(uint8_t item:{ITEM_SCAVENGER_VEST,ITEM_TRAILWARDEN_LEGGINGS,ITEM_RUNEKEEPER_VESTMENTS}) {
        assert(!itemDefinitions[item].buy && !itemDefinitions[item].bonusWeight);
        assert(itemAssets[item]!=NO_ASSET && itemNames[item]);
        Progress p{};setEquippedItem(p,item);
        for(int d=0;d<4;++d)for(int pose=0;pose<2;++pose)
            assert(gearOverlayAsset(p,gearDefinition(item)->slot,d,pose)!=NO_ASSET);
    }
    // Full inventory refuses drops without losing or duplicating equipment.
    reset();progress.logs=28;assert(pickupItem(ITEM_SCAVENGER_VEST)==0);
    assert(equippedItem(progress,GEAR_CHEST)==0xff && !packedEquipment[ITEM_SCAVENGER_VEST]);
    // Pairwise manual swaps with every existing item in the matching slot.
    for(uint8_t item:{ITEM_SCAVENGER_VEST,ITEM_TRAILWARDEN_LEGGINGS,ITEM_RUNEKEEPER_VESTMENTS}) {
        const auto *g=gearDefinition(item);
        for(const auto &other:gearDefinitions)if(other.slot==g->slot && other.item!=item) {
            reset();setEquippedItem(progress,ITEM_RUNED_SWORD);setEquippedItem(progress,ITEM_STEEL_SHIELD);
            setEquippedItem(progress,ITEM_RANGER_HOOD);setEquippedItem(progress,other.item);
            progress.logs=27;packedEquipment[item]=1;
            assert(inventorySlotsUsed()==28 && equipInventoryItem(item));
            assert(equippedItem(progress,g->slot)==item && packedEquipment[other.item]==1);
            assert(!packedEquipment[item] && inventorySlotsUsed()==28);
            assert(equippedItem(progress,GEAR_SWORD)==ITEM_RUNED_SWORD);
            assert(equippedItem(progress,GEAR_SHIELD)==ITEM_STEEL_SHIELD);
            assert(equippedItem(progress,GEAR_HEAD)==ITEM_RANGER_HOOD);
            assert(equipInventoryItem(other.item));
            assert(equippedItem(progress,g->slot)==other.item && packedEquipment[item]==1);
            assert(!packedEquipment[other.item] && inventorySlotsUsed()==28);
        }
        // Banking and selling spare copies preserve the worn piece and one alternative.
        reset();setEquippedItem(progress,item);packedEquipment[item]=2;
        assert(depositToBank(item)==2 && equippedItem(progress,g->slot)==item);
        progress.logs=28;assert(withdrawFromBank(item)==0 && bankStore.counts[item]==2);
        progress.logs=27;assert(withdrawFromBank(item)==1 && bankStore.counts[item]==1);
        progress.logs=0;assert(carriedTradeValue()==itemDefinitions[item].sell);
        assert(sellInventorySurplus(1000));
        assert(progress.gold==itemDefinitions[item].sell && !packedEquipment[item]);
        assert(equippedItem(progress,g->slot)==item && bankStore.counts[item]==1);
        reset();packedEquipment[item]=2;
        assert(carriedTradeValue()==itemDefinitions[item].sell);
        assert(sellInventorySurplus(1000) && packedEquipment[item]==1);
        assert(!sellInventorySurplus(2000));
    }
    // All three roles choose their useful armor from a mixed bag, without losing pieces.
    reset();
    const uint8_t wardrobe[]={ITEM_QUARRY_MAIL,ITEM_LEATHER_JACKET,ITEM_SCAVENGER_VEST,
        ITEM_RUNEKEEPER_VESTMENTS,ITEM_QUARRY_GREAVES,ITEM_TRAILWARDEN_LEGGINGS,
        ITEM_CLOTH_PANTS_3,ITEM_QUARRY_HELM,ITEM_RANGER_HOOD,ITEM_RUNESTITCHED_HOOD};
    for(auto item:wardrobe)packedEquipment[item]=1;
    for(auto role:{PREFER_MAGIC,PREFER_RANGED,PREFER_DEFENCE,PREFER_MAGIC}) {
        suggestSkill(role);
        assert(equippedItem(progress,GEAR_CHEST)==(role==PREFER_MAGIC?ITEM_RUNEKEEPER_VESTMENTS:
            role==PREFER_RANGED?ITEM_LEATHER_JACKET:ITEM_QUARRY_MAIL));
        assert(equippedItem(progress,GEAR_LEGS)==(role==PREFER_MAGIC?ITEM_CLOTH_PANTS_3:
            role==PREFER_RANGED?ITEM_TRAILWARDEN_LEGGINGS:ITEM_QUARRY_GREAVES));
        for(auto item:wardrobe)assert(packedEquipment[item]+bankStore.counts[item]
            +(equippedItem(progress,gearDefinition(item)->slot)==item)==1);
    }
    // Specialist bonuses combine with existing hoods/weapons and respect the 40 cap.
    reset();progress.style=STYLE_MAGIC;
    setEquippedItem(progress,ITEM_RUNESTITCHED_HOOD);setEquippedItem(progress,ITEM_RUNEKEEPER_VESTMENTS);
    setEquippedItem(progress,ITEM_CLOTH_PANTS_3);setEquippedItem(progress,ITEM_TEAL_STAFF);
    assert(gearAccuracy(progress,true)==40 && clothArmorRating()==8);
    setEquippedItem(progress,ITEM_RANGER_HOOD);setEquippedItem(progress,ITEM_LEATHER_JACKET);
    setEquippedItem(progress,ITEM_TRAILWARDEN_LEGGINGS);setEquippedItem(progress,ITEM_YEW_BOW);
    progress.style=STYLE_RANGED;assert(gearAccuracy(progress,false)==37 && clothArmorRating()==12);
    // Bank upgrades work with a full bag and preserve displaced equipment.
    reset();preferredSkill=PREFER_MAGIC;progress.style=STYLE_MAGIC;
    setEquippedItem(progress,ITEM_QUARRY_MAIL);bankStore.counts[ITEM_RUNEKEEPER_VESTMENTS]=1;
    progress.logs=28;bankStore.counts[ITEM_LOG]=BANK_STACK_LIMIT;
    bankStore.counts[ITEM_QUARRY_MAIL]=BANK_STACK_LIMIT;
    autoDepositInventory();assert(equippedItem(progress,GEAR_CHEST)==ITEM_QUARRY_MAIL);
    assert(bankStore.counts[ITEM_RUNEKEEPER_VESTMENTS]==1);
    bankStore.counts[ITEM_QUARRY_MAIL]--;
    autoDepositInventory();assert(equippedItem(progress,GEAR_CHEST)==ITEM_RUNEKEEPER_VESTMENTS);
    assert(bankStore.counts[ITEM_QUARRY_MAIL]==BANK_STACK_LIMIT);
    assert(!bankStore.counts[ITEM_RUNEKEEPER_VESTMENTS] && inventorySlotsUsed()==28);
    // Armor leaves the spear's two-handed shield rules intact.
    reset();setEquippedItem(progress,ITEM_BRAMBLE_SPEAR);
    for(auto item:{ITEM_RUNEKEEPER_VESTMENTS,ITEM_TRAILWARDEN_LEGGINGS}) {
        packedEquipment[item]=1;assert(equipInventoryItem(item));
        assert(wieldingSpear(progress) && !progress.shieldTier);
    }
    // Exercise real lethal damage and species dispatch, not just table contents.
    for(int kind=0;kind<5;++kind) {
        int found=0;
        for(int roll=0;roll<400;++roll) {
            reset();for(auto &drop:groundItems)drop={};
            Rat &rat=rats[0];rat={};rat.alive=true;rat.hp=0;rat.x=px;rat.y=py;
            rat.enemyDefinition=kind==0?3:kind==1?2:0;
            rat.isRuneKeeper=kind==2;rat.isChicken=kind==3;
            resolveEnemyDamage(10000,0,1,false);
            assert(!rat.alive);
            for(const auto &drop:groundItems)if(drop.active && drop.type>=ITEM_SCAVENGER_VEST) {
                assert(kind<3);
                uint8_t original=kind==0?ITEM_SCAVENGER_VEST:kind==1?ITEM_TRAILWARDEN_LEGGINGS:ITEM_RUNEKEEPER_VESTMENTS;
                bool expected=drop.type==original;
                if(drop.type>=ITEM_TINLEAF_DIRK) {
                    auto matches=[&](const auto &table){for(const auto &entry:table)if(entry.item==drop.type)return true;return false;};
                    expected=kind==0?matches(scavengerDrops):kind==1?matches(trailwardenDrops):matches(runekeeperDrops);
                }
                assert(expected);
                if(drop.type==original)++found;
            }
        }
        assert(kind<3 ? found>0 && found<200 : found==0);
    }
    // Current equipped, carried, banked and death loot round trips.
    reset();setEquippedItem(progress,ITEM_RUNEKEEPER_VESTMENTS);setEquippedItem(progress,ITEM_TRAILWARDEN_LEGGINGS);
    packedEquipment[ITEM_SCAVENGER_VEST]=2;bankStore.counts[ITEM_RUNEKEEPER_VESTMENTS]=3;
    saveProgress(10000);progress.clothChestTier=progress.chickenPants=0;assert(loadProgress());
    assert(equippedItem(progress,GEAR_CHEST)==ITEM_RUNEKEEPER_VESTMENTS);
    assert(equippedItem(progress,GEAR_LEGS)==ITEM_TRAILWARDEN_LEGGINGS);
    assert(saveHeroRoster() && saveHeroBanks());reset();
    assert(loadHeroRoster() && loadHeroBanks());restoreHeroBank(activeHero);
    assert(equippedItem(progress,GEAR_CHEST)==ITEM_RUNEKEEPER_VESTMENTS);
    assert(equippedItem(progress,GEAR_LEGS)==ITEM_TRAILWARDEN_LEGGINGS);
    assert(packedEquipment[ITEM_SCAVENGER_VEST]==2 && bankStore.counts[ITEM_RUNEKEEPER_VESTMENTS]==3);
    captureHero(heroes[activeHero]);auto *site=createDeathLootSite(heroes[activeHero]);assert(site);
    unsigned index=site-deathLootSites;loadDeathLootSites();
    assert(deathLootSites[index].counts[ITEM_SCAVENGER_VEST]==2);
    assert(deathLootSites[index].counts[ITEM_RUNEKEEPER_VESTMENTS]==1);
    assert(deathLootSites[index].counts[ITEM_TRAILWARDEN_LEGGINGS]==1);
    puts("PASS: enemy armor drops, equipment, capacity, save/death-loot persistence");
}
