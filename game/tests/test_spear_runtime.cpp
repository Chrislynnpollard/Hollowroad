#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <cstdio>

void clearGear() {
    progress={}; progress.hp=10; progress.style=STYLE_MELEE;
    preferredSkill=PREFER_ATTACK;
    memset(packedEquipment,0,sizeof(packedEquipment));
    memset(bankStore.counts,0,sizeof(bankStore.counts));
    insideShop=insideTownBank=insideCave=false;
}
int main(int argc,char **argv) {
    char temporary[]="/tmp/hr-spear-XXXXXX";assert(mkdtemp(temporary));
    SD.root=temporary; sim::runtime.nvs=std::filesystem::path(temporary)/"save.nvs";
    setup(); sim::runtime.now=gameClock=50000;
    clearGear();
    setEquippedItem(progress,ITEM_SHORT_SWORD);setEquippedItem(progress,ITEM_IRON_SHIELD);
    assert(pickupItem(ITEM_BRAMBLE_SPEAR)==1);
    assert(spearSelected(progress) && playerAttackRange()==30 && playerAttackDelay()==1300);
    assert(progress.shieldTier==0 && combatShieldTier()==0);
    assert(packedEquipment[ITEM_SHORT_SWORD]==1 && packedEquipment[ITEM_IRON_SHIELD]==1);
    assert(!equipInventoryItem(ITEM_IRON_SHIELD));
    assert(equipInventoryItem(ITEM_SHORT_SWORD));
    assert(playerAttackRange()==18 && combatShieldTier()==3);
    assert(packedEquipment[ITEM_IRON_SHIELD]==0 && packedEquipment[ITEM_BRAMBLE_SPEAR]==1);
    assert(equipInventoryItem(ITEM_BRAMBLE_SPEAR));
    // Defensive training switches back to the owned sword and restores its shield.
    preferredSkill=PREFER_DEFENCE;selectCarriedGear();
    assert(!spearSelected(progress) && combatShieldTier()==3);
    preferredSkill=PREFER_ATTACK;selectCarriedGear();assert(spearSelected(progress));
    // Stowing the shield must not block buying the torch for night travel.
    progress.clothChestTier=1;progress.gold=100;
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS-1;
    assert(nightTorchPurchaseReady());
    progress.worldTimeMs=0;
    // Torch wins the off-hand conflict and preserves the spear.
    insideCave=true;progress.nightFlags=NIGHT_TORCH_OWNED;updateTorchHands();
    assert(!spearSelected(progress) && packedEquipment[ITEM_BRAMBLE_SPEAR]==1 && combatShieldTier()==0);
    assert(!equipInventoryItem(ITEM_BRAMBLE_SPEAR));
    insideCave=false;progress.nightFlags=0;updateTorchHands();assert(spearSelected(progress));
    clearGear();setEquippedItem(progress,ITEM_BRAMBLE_SPEAR);
    insideCave=true;progress.nightFlags=NIGHT_TORCH_OWNED;updateTorchHands();
    assert(progress.swordTier==0 && packedEquipment[ITEM_BRAMBLE_SPEAR]==1);
    // A full bag refuses the extra stowed shield, with no ownership changes.
    clearGear();setEquippedItem(progress,ITEM_SHORT_SWORD);setEquippedItem(progress,ITEM_IRON_SHIELD);
    packedEquipment[ITEM_BRAMBLE_SPEAR]=1;progress.apples=INVENTORY_SLOT_COUNT-1;
    assert(!equipInventoryItem(ITEM_BRAMBLE_SPEAR));
    assert(progress.shieldTier && packedEquipment[ITEM_BRAMBLE_SPEAR]==1);
    // Shop availability, banking and repeated swaps conserve physical pieces.
    clearGear();progress.gold=100;setEquippedItem(progress,ITEM_SHORT_SWORD);
    assert(shopItemOffer(ITEM_BRAMBLE_SPEAR).price==55 && shouldEquipItem(ITEM_BRAMBLE_SPEAR));
    bankStore.counts[ITEM_BRAMBLE_SPEAR]=1;setEquippedItem(progress,ITEM_IRON_SHIELD);
    autoDepositInventory();assert(spearSelected(progress) && progress.shieldTier==0);
    assert(bankStore.counts[ITEM_SHORT_SWORD]==1 && bankStore.counts[ITEM_IRON_SHIELD]==1);
    preferredSkill=PREFER_DEFENCE;autoDepositInventory();
    assert(!spearSelected(progress) && combatShieldTier()==3 && bankStore.counts[ITEM_BRAMBLE_SPEAR]==1);
    // Melee targeting and automatic movement use spear reach without kiting.
    clearGear();setEquippedItem(progress,ITEM_BRAMBLE_SPEAR);
    selectWorldMap(0,0);navInit(nav);bool found=false;
    for(int y=40;y<600 && !found;y+=8)for(int x=40;x<600 && !found;x+=8)
        if(canWalk(x,y) && !inMossgateSanctuary(x,y) && tongueLineClear(x,y,x+32,y)) {px=x;py=y;found=true;}
    assert(found); for(auto &rat:rats)rat={};
    resting=seekingBank=seekingShop=seekingCave=seekingCraft=false;
    chopTarget=forageTarget=runestoneTarget=-1;challengeDrive={};
    Rat &rat=rats[0];rat.alive=true;rat.engaged=true;rat.hp=200;rat.level=1;rat.x=px+28;rat.y=py;
    assert(nearestRatInRange()==0);
    setEquippedItem(progress,ITEM_SHORT_SWORD);assert(nearestRatInRange()==-1);
    setEquippedItem(progress,ITEM_BRAMBLE_SPEAR);playerAttackAt=0;spellCast={};
    playerAttack(gameClock,0);assert(playerAttackAt==gameClock+1300);
    rat.x=px+31;playerAttackAt=0;playerAttack(gameClock,0);assert(playerAttackAt==0);
    assert(nearestRatInRange()==-1);
    // A healthy cave hero holds reach instead of walking into the target.
    insideCave=true;progress.hp=maxPlayerHp();resting=false;manualControl=false;
    for(auto &enemy:rats)enemy={}; found=false;
    for(int y=30;y<CAVE_HEIGHT-40 && !found;y+=8)for(int x=30;x<CAVE_WIDTH-40 && !found;x+=8)
        if(caveCanWalk(x,y) && tongueLineClear(x,y,x+28,y)) {px=x;py=y;found=true;}
    assert(found);
    auto &imp=rats[CAVE_IMP_START];imp.alive=true;imp.engaged=true;imp.isCaveImp=true;
    imp.x=px+28;imp.y=py;imp.hp=200;imp.attackAt=gameClock+9999;
    float beforeX=px,beforeY=py;updateCaveHero(gameClock,0,0,0);
    assert(px==beforeX && py==beforeY && !walking);
    insideCave=false;

    // A wall blocks a spear even when the enemy is within nominal range.
    insideCave=true;found=false;
    for(int y=10;y<CAVE_HEIGHT-30 && !found;y+=2)for(int x=10;x<CAVE_WIDTH-30 && !found;x+=2)
        if(caveCanWalk(x,y) && !caveCanWalk(x+20,y)) {px=x;py=y;found=true;}
    assert(found);for(auto &enemy:rats)enemy={};
    auto &blocked=rats[CAVE_IMP_START];blocked.alive=blocked.engaged=true;
    blocked.x=px+20;blocked.y=py;blocked.hp=200;
    playerAttackAt=0;assert(nearestRatInRange()==-1);playerAttack(gameClock,CAVE_IMP_START);
    assert(playerAttackAt==0);insideCave=false;
    // New spear inventory, bank, worn selector and death loot survive saves.
    clearGear();setEquippedItem(progress,ITEM_BRAMBLE_SPEAR);packedEquipment[ITEM_BRAMBLE_SPEAR]=2;
    packedEquipment[ITEM_IRON_SHIELD]=1;bankStore.counts[ITEM_BRAMBLE_SPEAR]=3;
    assert(saveHeroRoster());assert(saveHeroBanks());
    clearGear();assert(loadHeroRoster());assert(loadHeroBanks());restoreHeroBank(activeHero);
    assert(spearSelected(progress) && packedEquipment[ITEM_BRAMBLE_SPEAR]==2 && bankStore.counts[ITEM_BRAMBLE_SPEAR]==3);
    captureHero(heroes[activeHero]);auto *site=createDeathLootSite(heroes[activeHero]);
    assert(site && site->counts[ITEM_BRAMBLE_SPEAR]==3 && site->counts[ITEM_IRON_SHIELD]==1);
    unsigned siteIndex=site-deathLootSites;loadDeathLootSites();assert(deathLootSites[siteIndex].counts[ITEM_BRAMBLE_SPEAR]==3);
    static_assert(sizeof(HeroRecord)<1984,"hero record must fit Preferences");
    if(argc>1) {
        std::filesystem::create_directories(argv[1]);
        progress={};setEquippedItem(progress,ITEM_BRAMBLE_SPEAR);progress.style=STYLE_MELEE;
        for(int pose=0;pose<2;++pose) {
            frame.fillScreen(0x2945);spearThrustAt[activeHero]=pose?millis()-120:0;
            for(direction=0;direction<4;++direction)drawPlayer(heroBaseAssetIds[direction][0],30+direction*55,75,0,0,0);
            std::ofstream out(std::string(argv[1])+"/spear_"+std::to_string(pose)+".ppm",std::ios::binary);
            out<<"P6\n"<<SCREEN_W<<" "<<SCREEN_H<<"\n255\n";
            for(int y=0;y<SCREEN_H;++y)for(int x=0;x<SCREEN_W;++x){uint16_t c=sim::swapColor(pixels[y*pixelStride+x]);char rgb[]={char((c>>11)*255/31),char(((c>>5)&63)*255/63),char((c&31)*255/31)};out.write(rgb,3);}
        }
    }
    puts("PASS: spear reach, timing, hands, torch fallback, shops, bank, saves and death loot");
    std::filesystem::remove_all(temporary);
}
