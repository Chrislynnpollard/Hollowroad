#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
#include <filesystem>

int main(int argc,char **argv) {
    sim::runtime.output=argc>1?argv[1]:"/tmp/idleatom-frontier";
    sim::runtime.nvs=sim::runtime.output/"save.nvs";
    std::filesystem::create_directories(sim::runtime.output);
    setup();
    assert(FRONTIER_MAP_COUNT==24);
    progress.apples=progress.healthPotions=progress.strengthPotions=progress.logs=0;
    for(uint8_t type=ITEM_TOAD_SKIN;type<=ITEM_DARK_RESIN;type++) {
        assert(pickupItem(type,3)==3);
        assert(inventoryCount(type)==3);
    }
    autoDepositInventory();
    for(uint8_t type=ITEM_TOAD_SKIN;type<=ITEM_DARK_RESIN;type++) {
        assert(inventoryCount(type)==0 && bankStore.counts[type]==3);
    }
    for(const auto &profile:frontierMaps) {
        progress.chunkX=profile.x;progress.chunkY=profile.y;
        selectWorldMap(profile.x,profile.y);navInit(nav);resetChunkRuntime(millis());
        assert(worldProps==profile.props && canWalk(WORLD_SPAWN_X,WORLD_SPAWN_Y));
        assert(rats[0].enemyDefinition==encounters[0].enemyDefinition
            && rats[1].enemyDefinition==encounters[1].enemyDefinition);
        assert(chunkBiomeTier({profile.x,profile.y})==3);
        bool corner=abs(profile.x)==3 && abs(profile.y)==3;
        bool quarry=profile.x==-3 && profile.y==2;
        assert(rats[7].isBoss==(corner||quarry));
        assert(rats[7].isQuarryBoss==quarry);
        int wizard=wizardTreeIndex();
        assert(wizard>=0);
        px=worldProps[wizard].x;py=worldProps[wizard].y+22;
        assert(canWalk(px,py));
        int wizardCell=navCellNear(nav,px,py);
        int arrivalCell=navCellNear(nav,WORLD_SPAWN_X,WORLD_SPAWN_Y);
        assert(wizardCell>=0 && arrivalCell>=0);
        navBuild(nav,wizardCell);
        assert(nav.distance[arrivalCell]!=NAV_UNREACHABLE);
        progress.gold=500;progress.clothChestTier=progress.shieldTier=1;
        progress.learnedSpells=0;wizardTradeAt=0;
        float goalX,goalY;
        assert(chooseWizardGoal(1000,goalX,goalY));
        assert(progress.learnedSpells==SPELL_MEND && progress.gold==400);
        chopTarget=wizard;progress.axeTier=1;
        updateWoodcutting(1000);
        assert(chopTarget==-1 && !treeStates[wizard].chopped);
        progress.worldTimeMs=0;progress.hp=maxPlayerHp();
        progress.axeTier=0;preferredSkill=PREFER_WOODCUTTING;
        resting=seekingCampfireFuel=clearingJunk=false;
        progress.nightFlags=NIGHT_TORCH_OWNED;
        assert(canWalk(SHOP_DOOR_X,SHOP_DOOR_Y));
        navBuild(nav,navCellNear(nav,SHOP_DOOR_X,SHOP_DOOR_Y));
        assert(nav.distance[arrivalCell]!=NAV_UNREACHABLE);
        enterShop(2000);px=64;py=88;
        // The shared shop now has browsing/payment phases; this district test
        // starts at checkout. The complete visit is covered by shop_visit_runtime.
        manualControl=false;
        shopVisits[runtimeHero]={VISIT_PAY,plannedShopSelection(),3000,true};
        updateShop(3500,0,0,0);
        assert(progress.axeTier==1 && progress.gold==400-AXE_PRICE);
        leaveShop(4000);
        assert(progress.chunkX==profile.x && progress.chunkY==profile.y);
        assert(px==SHOP_DOOR_X && py==SHOP_DOOR_Y+8);
        for(uint8_t slot=0;slot<CHICKEN_COUNT;slot++) {
            Rat &hen=rats[CHICKEN_START+slot];
            assert(hen.alive && hen.isChicken && hen.level==6 && hen.hp==12);
            assert(hen.isRooster == (slot == CHICKEN_COUNT-1));
            assert(ratPose(hen,4500)==(hen.isRooster ? ASSET_MOSSGATE_ROOSTER : ASSET_MOSSGATE_HEN));
            assert(strcmp(enemyKind(hen),hen.isRooster ? "mossgate_rooster" : "mossgate_hen")==0);
            px=hen.x+10;py=hen.y;hen.engaged=false;
            updateChickens(4500,0.08f);
            assert(hen.engaged == hen.isRooster);
            if(hen.isRooster) {
                float beforeX=hen.x,beforeY=hen.y;
                updateChickens(4550,0.08f);
                assert(canWalk(hen.x,hen.y));
                px=hen.x+24;py=hen.y;
                updateChickens(4575,0.08f);
                assert(hypotf(hen.x-beforeX,hen.y-beforeY)>0);
                px=hen.x+120;
                updateChickens(4600,0.08f);
                assert(!hen.engaged);
            }
            assert(canWalk(hen.x,hen.y));
            navBuild(nav,navCellNear(nav,hen.x,hen.y));
            assert(nav.distance[arrivalCell]!=NAV_UNREACHABLE);
            for(auto &item:groundItems)item.active=false;
            uint8_t damage=hen.hp;hen.hp=0;
            resolveEnemyDamage(5000,CHICKEN_START+slot,damage,false);
            assert(!hen.alive && hen.respawnAt==5000+CHICKEN_RESPAWN_MS);
            int feathers=0;
            for(const auto &item:groundItems)
                if(item.active && item.type==ITEM_CHICKEN_FEATHER)feathers+=item.amount;
            assert(hen.isRooster ? feathers>=20 && feathers<=28 : feathers>=12 && feathers<=20);
        }
        updateChickens(5000+CHICKEN_RESPAWN_MS);
        for(uint8_t slot=0;slot<CHICKEN_COUNT;slot++)
            assert(rats[CHICKEN_START+slot].alive && rats[CHICKEN_START+slot].hp==12);
        if(atTownBankChunk()) {
            assert(MOSSGATE_RESIDENT_COUNT==3);
            for(uint8_t resident=0;resident<MOSSGATE_RESIDENT_COUNT;resident++) {
                const MossgateResident &actor=mossgateResidents[resident];
                assert(actor.patrolCount>=2);
                for(uint8_t point=0;point<actor.patrolCount;point++) {
                    const MossgateWaypoint &waypoint=mossgateResidentPatrols[actor.patrolStart+point];
                    assert(waypoint.x>=mossgate.west && waypoint.x<=mossgate.east);
                    assert(waypoint.y>=mossgate.north && waypoint.y<=mossgate.south);
                    assert(canWalk(waypoint.x,waypoint.y));
                }
                mossgateResidentRuntime[resident]={};
            }
            insideShop=insideTownBank=insideCave=false;
            float startX[MOSSGATE_RESIDENT_COUNT],startY[MOSSGATE_RESIDENT_COUNT];
            for(uint8_t resident=0;resident<MOSSGATE_RESIDENT_COUNT;resident++) {
                startX[resident]=mossgateResidents[resident].x;
                startY[resident]=mossgateResidents[resident].y;
            }
            uint32_t now=1000;
            for(int tick=0;tick<500;tick++,now+=80) updateMossgateResidents(now,0.08f);
            bool moved=false;
            for(uint8_t resident=0;resident<MOSSGATE_RESIDENT_COUNT;resident++) {
                const MossgateResidentRuntime &actor=mossgateResidentRuntime[resident];
                assert(actor.initialized && canWalk(actor.x,actor.y));
                assert(actor.x>=mossgate.west && actor.x<=mossgate.east);
                assert(actor.y>=mossgate.north && actor.y<=mossgate.south);
                moved |= hypotf(actor.x-startX[resident],actor.y-startY[resident])>2.0f;
            }
            assert(moved);
        }
        for(int enemy=0;enemy<2;enemy++) {
            Rat &rat=rats[enemy];rat={};rat.hp=0;rat.alive=true;
            rat.enemyDefinition=enemy==0?ENEMY_HEDGE_SCAVENGER:ENEMY_MOSSBACK_TOAD;
            for(auto &item:groundItems)item.active=false;
            resolveEnemyDamage(millis(),enemy,1,false);
            bool found=false;
            for(const auto &item:groundItems) if(item.active && isFrontierMaterial(item.type)) {
                assert(enemy==0 ? item.type>=ITEM_RAGGED_SCARF && item.type<=ITEM_STOLEN_PURSE
                    : item.type>=ITEM_TOAD_SKIN && item.type<=ITEM_FROG_BONE_CHARM);
                found=true;
            }
            assert(found);
        }
        px=320;py=290;insideShop=insideCave=false;
        for(int night=0;night<2;night++) {
            progress.worldTimeMs=night?DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+10000:0;
            progress.nightFlags=NIGHT_TORCH_OWNED;
            auto folder=std::filesystem::path(argv[1])/(std::string(profile.name)+(night?"_night":"_day"));
            std::filesystem::create_directories(folder);sim::runtime.output=folder;
            render(millis());
        }
    }
    progress.chunkX=-3;progress.chunkY=2;
    selectWorldMap(-3,2);navInit(nav);resetChunkRuntime(18000);
    int oreCount=0,mineCount=0,foremanCount=0;
    for(uint16_t prop=0;prop<WORLD_PROP_COUNT;prop++) {
        oreCount+=worldProps[prop].asset==ASSET_QUARRY_COPPER_OUTCROP;
        mineCount+=worldProps[prop].asset==ASSET_QUARRY_MINE_ENTRANCE;
        foremanCount+=worldProps[prop].asset==ASSET_TOWN_RESIDENT_1_SOUTH;
    }
    assert(oreCount==4 && mineCount==1 && foremanCount==1);
    assert(rats[7].isBoss && rats[7].isQuarryBoss && rats[7].level==25);
    for(auto &item:groundItems)item.active=false;
    rats[7].hp=0;
    resolveEnemyDamage(18100,7,1,false);
    bool steelShield=false,steelSword=false;int bossGold=0;
    for(const auto &item:groundItems) if(item.active) {
        steelShield|=item.type==ITEM_STEEL_SHIELD;
        steelSword|=item.type==ITEM_STEEL_SWORD;
        if(item.type==ITEM_GOLD)bossGold+=item.amount;
    }
    assert(steelShield && steelSword && bossGold>=25);
    packedEquipment[ITEM_STEEL_SWORD]=packedEquipment[ITEM_REINFORCED_BOW]=0;
    packedEquipment[ITEM_ELDER_STAFF]=packedEquipment[ITEM_STEEL_SHIELD]=0;
    progress.swordTier=progress.bowTier=progress.staffTier=progress.shieldTier=0;
    assert(pickupItem(ITEM_WOOD_CLUB)==1 && progress.swordTier==1);
    assert(pickupItem(ITEM_SLING)==1 && progress.bowTier==1);
    assert(pickupItem(ITEM_CARVED_STAFF)==1 && progress.staffTier==1);
    assert(pickupItem(ITEM_BARK_BUCKLER)==1 && progress.shieldTier==1);
    progress.style=STYLE_MELEE;assert(equippedWeaponAsset(18050)==ASSET_EQUIP_SWORD_CLUB);
    progress.style=STYLE_RANGED;assert(equippedWeaponAsset(18050)==ASSET_EQUIP_BOW_SLING);
    progress.style=STYLE_MAGIC;assert(equippedWeaponAsset(18050)==ASSET_EQUIP_STAFF_CARVED_STAFF);
    assert(pickupItem(ITEM_STEEL_SWORD)==1 && progress.swordTier==4);
    assert(pickupItem(ITEM_REINFORCED_BOW)==1 && progress.bowTier==4);
    assert(pickupItem(ITEM_ELDER_STAFF)==1 && progress.staffTier==4);
    assert(pickupItem(ITEM_STEEL_SHIELD)==1 && progress.shieldTier==4);
    progress.style=STYLE_MELEE;progress.nightFlags=0;insideCave=false;
    assert(playerAttackDelay()==1100 && combatShieldTier()==4);
    packedEquipment[ITEM_KNIGHT_SWORD]=1;progress.swordTier=5;
    assert(progressionEquipmentActive(ITEM_KNIGHT_SWORD) && playerAttackDelay()==950);
    packedEquipment[ITEM_YEW_BOW]=1;progress.bowTier=5;progress.style=STYLE_RANGED;
    assert(playerAttackRange()==68);
    packedEquipment[ITEM_TEAL_STAFF]=1;progress.staffTier=5;
    packedEquipment[ITEM_TOWER_SHIELD]=1;progress.shieldTier=5;
    assert(progressionEquipmentTier(ITEM_TOWER_SHIELD)==5 && combatShieldTier()==6);
    packedEquipment[ITEM_RUNED_SWORD]=packedEquipment[ITEM_WAR_BOW]=1;
    packedEquipment[ITEM_ARCHMAGE_STAFF]=packedEquipment[ITEM_RUNED_SHIELD]=1;
    assert(progressionEquipmentTier(ITEM_RUNED_SWORD)==6);
    assert(progressionEquipmentTier(ITEM_RUNED_SHIELD)==6);
    progress.style=STYLE_MELEE;progress.swordTier=6;
    assert(equippedWeaponAsset(19000)==ASSET_EQUIP_SWORD_RUNED);
    progress.style=STYLE_RANGED;progress.bowTier=6;
    assert(equippedWeaponAsset(19000)==ASSET_EQUIP_BOW_WAR);
    progress.style=STYLE_MAGIC;progress.staffTier=6;
    assert(equippedWeaponAsset(19000)==ASSET_EQUIP_STAFF_ARCHMAGE);
    assert(itemAssets[ITEM_RUNED_SWORD]==ASSET_ITEM_RUNED_SWORD);
    assert(itemAssets[ITEM_WAR_BOW]==ASSET_ITEM_WAR_BOW);
    assert(itemAssets[ITEM_ARCHMAGE_STAFF]==ASSET_ITEM_ARCHMAGE_STAFF);
    assert(itemAssets[ITEM_RUNED_SHIELD]==ASSET_ITEM_RUNED_SHIELD);
    px=QUARRY_MINE_APPROACH_X;py=QUARRY_MINE_APPROACH_Y;
    enterCave(18200,true);
    assert(insideCave && caveEnteredFromQuarry);
    leaveCave(18300);
    assert(!insideCave && !caveEnteredFromQuarry);
    assert(px==QUARRY_MINE_APPROACH_X && py==QUARRY_MINE_APPROACH_Y);
    progress.chunkX=progress.chunkY=0;
    selectWorldMap(0,0);navInit(nav);resetChunkRuntime(20000);
    assert(wizardTreeIndex()>=0);
    for(uint8_t slot=0;slot<CHICKEN_COUNT;slot++) {
        Rat &chicken=rats[CHICKEN_START+slot];
        assert(chicken.alive && chicken.level==1 && chicken.hp==3);
        assert(strcmp(enemyKind(chicken),"chicken")==0);
        for(auto &item:groundItems)item.active=false;
        chicken.hp=0;
        resolveEnemyDamage(21000,CHICKEN_START+slot,3,false);
        int feathers=0;
        for(const auto &item:groundItems)
            if(item.active && item.type==ITEM_CHICKEN_FEATHER)feathers+=item.amount;
        assert(feathers>=2 && feathers<=4);
    }
    progress.chunkY=-2;selectWorldMap(0,-2);resetChunkRuntime(22000);
    assert(wizardTreeIndex()==-1);
    for(uint8_t slot=0;slot<CHICKEN_COUNT;slot++)
        assert(!rats[CHICKEN_START+slot].alive);
    progress.chunkY=-3;selectWorldMap(0,-3);resetChunkRuntime(23000);
    assert(wizardTreeIndex()>=0 && rats[CHICKEN_START].alive);
    progress.apples=progress.healthPotions=progress.strengthPotions=progress.logs=0;
    progress.arrows=progress.runes=progress.mushrooms=progress.herbs=progress.flint=progress.runestones=0;
    progress.chickenFeathers=0;
    memset(packedEquipment,0,sizeof(packedEquipment));
    assert(pickupItem(ITEM_TRAIL_BREAD)==1 && inventoryCount(ITEM_TRAIL_BREAD)==1);
    assert(pickupItem(ITEM_HEARTY_STEW)==1 && pickupItem(ITEM_GREATER_HEALTH_POTION)==1);
    assert(pickupItem(ITEM_FOCUS_TONIC)==1);
    assert(itemAssets[ITEM_TRAIL_BREAD]==ASSET_ITEM_TRAIL_BREAD);
    assert(itemAssets[ITEM_HEARTY_STEW]==ASSET_ITEM_HEARTY_STEW);
    progress.hp=1;inventorySelection=0;useSelectedInventoryItem(24000);
    assert(progress.hp==std::min<uint8_t>(maxPlayerHp(),7) && inventoryCount(ITEM_TRAIL_BREAD)==0);
    progress.style=STYLE_RANGED;progress.bowTier=1;focusUntil=0;
    uint8_t unfocused=playerMaxHit(24100);focusUntil=84100;
    assert(playerMaxHit(24100)==unfocused+2);
    puts("PASS: frontier maps, local trades, consumables, hen drops/respawns, home/T2 regressions, banking and renders.");
}
