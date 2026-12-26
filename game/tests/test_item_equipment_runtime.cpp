#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <cstdio>

int main(int argc,char **argv) {
    char temporary[]="/tmp/hollowroad-items-XXXXXX";assert(mkdtemp(temporary));
    SD.root=temporary;
    sim::runtime.nvs=std::filesystem::path(temporary)/"save.nvs";
    if(argc>1){sim::runtime.output=argv[1];std::filesystem::create_directories(sim::runtime.output);}
    storage.begin("idleatom",false);
    storage.putUInt("generation",1);
    SaveBlob old={SAVE_MAGIC,17,{}};old.progress.gold=12345;
    storage.putBytes("save",&old,sizeof(old));
    setup();
    assert(storage.getUInt("generation",0)==CHARACTER_GENERATION);
    assert(progress.gold!=12345); // User-authorized fresh-run boundary.
    memset(packedEquipment,0,sizeof(packedEquipment));
    memset(bankStore.counts,0,sizeof(bankStore.counts));
    progress.chickenHat=progress.clothChestTier=progress.clothPantsTier=progress.chickenPants=0;
    preferredSkill=PREFER_DEFENCE;
    assert(pickupItem(ITEM_QUARRY_HELM)==1);
    assert(equippedItem(progress,GEAR_HEAD)==ITEM_QUARRY_HELM);
    assert(pickupItem(ITEM_RANGER_HOOD)==1);
    assert(equippedItem(progress,GEAR_HEAD)==ITEM_QUARRY_HELM);
    assert(packedEquipment[ITEM_RANGER_HOOD]==1);
    suggestSkill(PREFER_RANGED);
    assert(equippedItem(progress,GEAR_HEAD)==ITEM_RANGER_HOOD);
    assert(packedEquipment[ITEM_QUARRY_HELM]==1);
    assert(gearArmor(progress,GEAR_HEAD)==2 && gearAccuracy(progress,false)>=12);
    pickupItem(ITEM_RUNESTITCHED_HOOD);
    suggestSkill(PREFER_MAGIC);
    assert(equippedItem(progress,GEAR_HEAD)==ITEM_RUNESTITCHED_HOOD);
    assert(gearAccuracy(progress,true)>=14);
    pickupItem(ITEM_IRON_KETTLE_HELM);
    // Manual weaker armour selection is allowed and conserves both pieces.
    assert(equipInventoryItem(ITEM_IRON_KETTLE_HELM));
    assert(packedEquipment[ITEM_RUNESTITCHED_HOOD]==1);
    assert(gearArmor(progress,GEAR_HEAD)==4);
    // A larger selector does NOT mean better equipment for the activity.
    assert(gearScore(ITEM_RANGER_HOOD,PREFER_RANGED)>gearScore(ITEM_IRON_KETTLE_HELM,PREFER_RANGED));
    assert(gearScore(ITEM_QUARRY_HELM,PREFER_DEFENCE)>gearScore(ITEM_IRON_KETTLE_HELM,PREFER_DEFENCE));
    // Worn and packed item ownership is consistent for weapons too.
    preferredSkill=PREFER_ATTACK;
    pickupItem(ITEM_RUNED_SWORD);
    pickupItem(ITEM_CHIPPED_SWORD);
    assert(equipInventoryItem(ITEM_CHIPPED_SWORD));
    assert(equippedItem(progress,GEAR_SWORD)==ITEM_CHIPPED_SWORD);
    assert(packedEquipment[ITEM_RUNED_SWORD]==1);
    assert(!progressionEquipmentActive(ITEM_RUNED_SWORD));
    auto power=playerMaxHit(gameMillis());
    packedEquipment[ITEM_MOSSWATCH_FANGBLADE]=1;
    assert(!carryingRareWeapon(ITEM_MOSSWATCH_FANGBLADE));
    assert(playerMaxHit(gameMillis())==power);
    // Bank swap preserves alternatives instead of destroying the old helmet.
    preferredSkill=PREFER_RANGED;
    autoDepositInventory();
    assert(equippedItem(progress,GEAR_HEAD)==ITEM_RANGER_HOOD);
    assert(bankStore.counts[ITEM_IRON_KETTLE_HELM]==1);
    assert(bankStore.counts[ITEM_RUNESTITCHED_HOOD]==1);
    assert(bankStore.counts[ITEM_QUARRY_HELM]==1);
    // Shop is willing to offer named equipment and doesn't equate all high codes.
    progress.gold=1000;
    assert(shopItemAlreadyOwned(ITEM_RANGER_HOOD));
    auto offer=nextShopItemOffer();
    if(offer.item!=SHOP_ITEM_NONE && gearDefinition(offer.item))assert(shouldEquipItem(offer.item));
    saveBank();saveProgress(gameMillis());
    auto savedHead=equippedItem(progress,GEAR_HEAD);
    progress.chickenHat=0;
    assert(loadHeroRoster());
    assert(equippedItem(progress,GEAR_HEAD)==savedHead);
    assert(loadHeroBanks());restoreHeroBank(activeHero);
    assert(bankStore.counts[ITEM_RUNESTITCHED_HOOD]==1);
    // Every wearable has a real render layer; new helmet silhouettes are distinct.
    uint16_t headAssets[3]{};int n=0;
    for(uint8_t item:{ITEM_RANGER_HOOD,ITEM_RUNESTITCHED_HOOD,ITEM_IRON_KETTLE_HELM}) {
        setEquippedItem(progress,item);
        for(uint8_t d=0;d<4;++d)for(uint8_t pose=0;pose<2;++pose)
            assert(gearOverlayAsset(progress,GEAR_HEAD,d,pose)!=NO_ASSET);
        headAssets[n++]=gearOverlayAsset(progress,GEAR_HEAD,2,0);
    }
    assert(headAssets[0]!=headAssets[1] && headAssets[1]!=headAssets[2]);
    // Death drops exactly one worn item plus each real spare, never a phantom tier.
    captureHero(heroes[activeHero]);
    auto *site=createDeathLootSite(heroes[activeHero]);
    assert(site && site->counts[ITEM_IRON_KETTLE_HELM]==packedEquipment[ITEM_IRON_KETTLE_HELM]+1);
    uint8_t wornSword=equippedItem(progress,GEAR_SWORD);
    assert(site->counts[wornSword]==packedEquipment[wornSword]+1);
    // Render each item on all four facings for inspection.
    if(argc>1) {
        for(uint8_t item:{ITEM_RANGER_HOOD,ITEM_RUNESTITCHED_HOOD,ITEM_IRON_KETTLE_HELM}) {
            frame.fillScreen(0x1925);setEquippedItem(progress,item);
            for(direction=0;direction<4;++direction)drawPlayer(heroBaseAssetIds[direction][0],35+direction*55,70,0,0,0);
            char name[40];snprintf(name,sizeof(name),"headgear_%u.rgb565",item);
            std::ofstream out(sim::runtime.output/name,std::ios::binary);out.write((char*)frame.getBuffer(),frame.bufferLength());
        }
    }
    progress={};
    bankStore={};
    memset(packedEquipment,0,sizeof(packedEquipment));
    preferredSkill=PREFER_WOODCUTTING;
    progress.axeTier=1;
    progress.hp=maxPlayerHp();
    progress.apples=5;
    bankStore.counts[ITEM_APPLE]=20;
    resting=seekingCampfireFuel=bankCouldNotUnload=false;
    nextBankVisitAt=nextShopVisitAt=0;
    gameClock=1000;
    autoDepositInventory();
    assert(progress.apples==0 && bankStore.counts[ITEM_APPLE]==25);
    assert(!needsBankSupplies());
    progress.logs=12;
    assert(!wantsBankVisit(gameClock) && !wantsShopVisit(gameClock));
    progress.nightFlags=NIGHT_TORCH_OWNED;
    seekingBank=seekingShop=seekingCave=seekingCraft=false;
    challengeDrive={};
    nextCaveVisitAt=0;
    progress.swordTier=2;
    preferredSkill=PREFER_ATTACK;
    assert(wantsCaveVisit(gameClock));
    preferredSkill=PREFER_WOODCUTTING;
    assert(!wantsCaveVisit(gameClock));
    for(auto &item:groundItems)item.active=false;
    float goalX=0,goalY=0;
    assert(chooseGoal(goalX,goalY));
    assert(strcmp(telemetryGoal,"tree")==0 && chopTarget>=0);
    int appleTree=-1;
    for(int i=0;i<WORLD_PROP_COUNT;i++)
        if(worldProps[i].asset==ASSET_APPLE_TREE){appleTree=i;break;}
    assert(appleTree>=0);
    forageStates[appleTree].active=true;
    px=worldProps[appleTree].x;py=forageApproachY(appleTree);
    updateOutdoorForaging(gameClock);
    assert(progress.apples==0 && forageStates[appleTree].active);
    progress.logs=27;
    assert(!wantsBankVisit(gameClock) && !wantsShopVisit(gameClock));
    assert(chooseGoal(goalX,goalY) && strcmp(telemetryGoal,"tree")==0);
    progress.logs=28;
    assert(wantsBankVisit(gameClock));
    assert(chooseGoal(goalX,goalY) && strcmp(telemetryGoal,"bank")==0);
    preferredSkill=PREFER_FORAGING;
    progress.logs=0;
    progress.herbs=FORAGE_BANK_BATCH-1;
    assert(!wantsBankVisit(gameClock) && !wantsShopVisit(gameClock));
    progress.herbs=FORAGE_BANK_BATCH;
    assert(wantsBankVisit(gameClock));
    bankStore.counts[ITEM_FORAGED_HERBS]=BANK_STACK_LIMIT;
    openBank(0,true);
    assert(bankCouldNotUnload && progress.herbs==FORAGE_BANK_BATCH);
    assert(wantsShopVisit(gameClock));
    progress.herbs=0;
    progress.apples=0;
    progress.chickenFeathers=16;
    nextBankVisitAt=0;
    assert(bankableSurplusCount()==0);
    resting=true;
    assert(needsBankSupplies() && wantsBankVisit(gameClock));
    printf("PASS: item identity, equipment, persistence, and gathering bank policy\n");
}
