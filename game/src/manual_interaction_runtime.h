#pragma once

void toggleManualControl() {
    manualControl=!manualControl;
    if(manualControl) {
        seekingShop=seekingBank=seekingCave=seekingCraft=seekingCampfireFuel=false;
        chopTarget=forageTarget=runestoneTarget=-1;
        walking=false;
    }
    tell(manualControl?"Manual control.\nYou steer; fights continue.":"Auto control.\nThe hero decides.");
}

void openInteractionMenu(InteractionPanel panel) {
    interactionPanel=panel;interactionSelection=0;interactionStatus[0]=0;
    menu=inventoryOpen=skillsOpen=false;walking=false;
    if(insideShop) {
        shopVisits[runtimeHero]={};
        manualInnRest=false;mossgateInnStartedAt[runtimeHero]=0;
        mossgateInnSleeping[runtimeHero]=false;
    }
    if(bankOpen)automaticBanking=false;
    hasRendered=false;
}

uint8_t manualShopOfferCount() {
    uint8_t count=3;
    for(uint8_t item=0;item<ITEM_TYPE_COUNT;item++)
        if(itemDefinitions[item].buy && shopItemUnlocked(item))count++;
    return count;
}

ShopSelection manualShopOffer(uint8_t row) {
    if(row==0)return {PURCHASE_LOG,ITEM_LOG,LOG_PRICE,ASSET_FIREWOOD_LOGS,SHELF_SUPPLIES};
    if(row==1)return {PURCHASE_AXE,SHOP_ITEM_NONE,AXE_PRICE,ASSET_WOOD_AXE,SHELF_SUPPLIES};
    if(row==2)return {PURCHASE_TORCH,SHOP_ITEM_NONE,TORCH_PRICE,ASSET_NIGHT_TORCH_0,SHELF_SUPPLIES};
    row-=3;
    for(uint8_t item=0;item<ITEM_TYPE_COUNT;item++)if(itemDefinitions[item].buy && shopItemUnlocked(item)) {
        if(!row)return {PURCHASE_ITEM,item,itemDefinitions[item].buy,itemAssets[item],SHELF_GEAR};
        row--;
    }
    return {};
}

const char *manualShopOfferName(const ShopSelection &offer) {
    switch(offer.kind) {
        case PURCHASE_LOG:return "Firewood";
        case PURCHASE_AXE:return "Wood axe";
        case PURCHASE_TORCH:return "Night torch";
        case PURCHASE_ITEM:return itemNames[offer.item];
        default:return "Unavailable";
    }
}

void buyManualShopOffer(const ShopSelection &offer,uint32_t now) {
    if(offer.kind==PURCHASE_NONE || !insideShop) {tell("Offer no longer available.");return;}
    if(offer.kind==PURCHASE_ITEM && (offer.item>=ITEM_TYPE_COUNT || !itemDefinitions[offer.item].buy || !shopItemUnlocked(offer.item))) {tell("Armor not unlocked yet.");return;}
    if(offer.kind==PURCHASE_AXE && progress.axeTier) {tell("You already have an axe.");return;}
    if(offer.kind==PURCHASE_TORCH && torchOwned()) {tell("You already have a torch.");return;}
    if(progress.gold<offer.price) {
        tellf("Need %uG; you have %luG.",offer.price,(unsigned long)progress.gold);return;
    }
    if((offer.kind==PURCHASE_ITEM || offer.kind==PURCHASE_LOG) && !inventoryRoomFor(offer.item)) {
        tell("No inventory space.");return;
    }
    if(offer.kind==PURCHASE_ITEM || offer.kind==PURCHASE_LOG) {
        ShopItemOffer item{offer.item,offer.price,manualShopOfferName(offer)};
        if(!buyShopItem(progress,item,[](uint8_t type){return pickupItem(type)>0;})) {
            tell("Purchase could not complete.");return;
        }
    } else {
        progress.gold-=offer.price;
        if(offer.kind==PURCHASE_AXE)progress.axeTier=1;
        else progress.nightFlags|=NIGHT_TORCH_OWNED;
    }
    tradeVisualAsset=offer.asset;tradeVisualToHero=true;tradeVisualUntil=now+1100;
    tellf("Bought %.22s for %uG.",manualShopOfferName(offer),offer.price);
    telemetryRecord("manual_shop_purchase","\"kind\":%u,\"item\":%u,\"price\":%u",
        offer.kind,offer.item,offer.price);
    saveBank();saveDirty=saveSoon=true;
}

uint8_t interactionRowCount() {
    switch(interactionPanel) {
        case InteractionPanel::SHOP:return atInnChunk()?5:4;
        case InteractionPanel::BUY:return manualShopOfferCount()+1;
        case InteractionPanel::BANK:return 3;
        default:return 0;
    }
}

void interactionRowLabel(uint8_t row,char *label,size_t size) {
    if(interactionPanel==InteractionPanel::BUY) {
        if(row==manualShopOfferCount())snprintf(label,size,"Back");
        else {
            auto offer=manualShopOffer(row);
            snprintf(label,size,"%-25.25s %uG",manualShopOfferName(offer),offer.price);
        }
    } else if(interactionPanel==InteractionPanel::BANK) {
        snprintf(label,size,"%s",row==0?"Deposit carried":row==1?"Withdraw to bag":"Back");
    } else if(row==0)snprintf(label,size,"Buy items");
    else if(row==1)snprintf(label,size,"Sell surplus");
    else if(row==2 && atInnChunk()) {
        if(!innWelcomeAvailable())snprintf(label,size,"Rest / supper - %uG",localInnPrice());
        else snprintf(label,size,"Rest / supper - FREE welcome");
    } else snprintf(label,size,"%s",row==(atInnChunk()?3:2)?"Leave":"Back");
}

void backFromInteraction() {
    if(interactionPanel==InteractionPanel::BUY)openInteractionMenu(InteractionPanel::SHOP);
    else {interactionPanel=InteractionPanel::NONE;hasRendered=false;}
}

void activateInteraction() {
    uint32_t now=gameMillis();
    if(interactionPanel==InteractionPanel::BUY) {
        if(interactionSelection==manualShopOfferCount()){backFromInteraction();return;}
        buyManualShopOffer(manualShopOffer(interactionSelection),now);
    } else if(interactionPanel==InteractionPanel::BANK) {
        if(interactionSelection==2){backFromInteraction();return;}
        transferSelectedBankItem(interactionSelection==0);
    } else if(interactionPanel==InteractionPanel::SHOP) {
        if(interactionSelection==0){openInteractionMenu(InteractionPanel::BUY);return;}
        if(interactionSelection==1) {
            if(progress.gold>=GOLD_CAP)tell("Your purse is full.");
            else if(progress.saleCredit) {
                uint16_t paid=std::min<uint32_t>(progress.saleCredit,GOLD_CAP-progress.gold);
                progress.saleCredit-=paid;addGold(progress,paid);
                tellf("Sold loot for %uG.",paid);saveDirty=saveSoon=true;
            } else if(!sellInventorySurplus(now))tell("Nothing spare to sell.");
        } else if(interactionSelection==2 && atInnChunk()) {
            if(!mossgateInnAffordable())tellf("Need %uG for supper and rest.",localInnPrice());
            else if(updateMossgateInn(now,false)) {
                interactionPanel=InteractionPanel::NONE;manualInnRest=true;
                hasRendered=false;return;
            } else tell("You are already fully rested.");
        } else if(interactionSelection==(atInnChunk()?3:2)) {
            leaveShop(now);return;
        } else {backFromInteraction();return;}
    }
    snprintf(interactionStatus,sizeof(interactionStatus),"%.38s",message);
    for(char *c=interactionStatus;*c;c++)if(*c=='\n')*c=' ';
    hasRendered=false;
}

void activateCardputerSelection() {
    if(interactionPanel!=InteractionPanel::NONE)activateInteraction();
    else if(bankOpen)openInteractionMenu(InteractionPanel::BANK);
    else if(inventoryOpen)useSelectedInventoryItem(gameMillis());
    else if(skillsOpen)trainSkillRow(skillsSelection);
    else if(menu)activateMenuItem();
    else inspect();
    hasRendered=false;
}

const char *manualInteractionPrompt() {
    if(insideShop) {
        if(!atTownBankChunk() && progress.ladderDiscovered
            && hypotf(px-CABIN_LADDER_X,py-CABIN_LADDER_Y)<18)return "Enter/E: cellar ladder";
        if(hypotf(px-64,py-88)<18)return atInnChunk()?"Enter/E: trade or rest":"Enter/E: trade";
        if(hypotf(px-64,py-114)<12)return "Enter/E: leave";
        if(const char *talk=settlementTalkPrompt())return talk;
        return "Counter: trade   Door: leave";
    }
    if(insideTownBank) {
        if(hypotf(px-64,py-88)<18)return "Enter/E: bank counter";
        if(hypotf(px-64,py-148)<18)return "Enter/E: leave bank";
        if(const char *talk=settlementTalkPrompt())return talk;
        return "Counter north   Door south";
    }
    if(insideCave) {
        if(hypotf(px-CAVE_LADDER_X,py-CAVE_LADDER_Y)<22)return "Enter/E: climb ladder";
        if(hypotf(px-CAVE_ENTRY_X,py-CAVE_ENTRY_Y)<22)return "Enter/E: leave cave";
        return nullptr;
    }
    if(atOldQuarryChunk() && hypotf(px-QUARRY_MINE_APPROACH_X,py-QUARRY_MINE_APPROACH_Y)<30)
        return "Enter/E: enter mine";
    if(hypotf(px-CAVE_APPROACH_X,py-CAVE_APPROACH_Y)<26)return "Enter/E: enter cave";
    if(hypotf(px-SHOP_DOOR_X,py-SHOP_DOOR_Y)<22)
        return atInnChunk()?"Enter/E: enter inn":"Enter/E: enter shop";
    for(uint8_t i=0;i<bankChests.count;i++)
        if(hypotf(px-bankChests[i].x,py-bankChests[i].y)<30)return "Enter/E: open bank";
    if(hypotf(px-craftingStation.approachX,py-craftingStation.approachY)<24)return "Enter/E: craft";
    if(progress.chunkX==0 && progress.chunkY==0 && hypotf(px-CAMP_SEAT_X,py-CAMP_SEAT_Y)<24)
        return "Enter/E: rest / light fire";
    if(const char *talk=settlementTalkPrompt())return talk;
    if(heroManual())for(int i=0;i<WORLD_PROP_COUNT;i++)
        if(isChoppableTree(worldProps[i].asset) && !treeStates[i].chopped
            && hypotf(px-worldProps[i].x,py-worldProps[i].y)<30)return "Enter/E: chop tree";
    return nullptr;
}
