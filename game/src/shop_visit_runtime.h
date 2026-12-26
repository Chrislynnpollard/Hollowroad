#pragma once

ShopSelection plannedShopSelection() {
    if (!desiredPurchasePrice()) return {};
    if (seekingCampfireFuel && !progress.logs && !bankStore.counts[ITEM_LOG])
        return {PURCHASE_LOG, ITEM_LOG, LOG_PRICE, ASSET_FIREWOOD_LOGS, SHELF_SUPPLIES};
    if (nightTorchPurchaseReady() && progress.gold >= TORCH_PRICE + TORCH_GOLD_RESERVE)
        return {PURCHASE_TORCH, SHOP_ITEM_NONE, TORCH_PRICE, ASSET_NIGHT_TORCH_0, SHELF_SUPPLIES};
    if (preferredSkill == PREFER_WOODCUTTING && !progress.axeTier)
        return {PURCHASE_AXE, SHOP_ITEM_NONE, AXE_PRICE, ASSET_WOOD_AXE, SHELF_SUPPLIES};
    if (resting && progress.logs < SHOP_LOG_TARGET && !bankStore.counts[ITEM_LOG])
        return {PURCHASE_LOG, ITEM_LOG, LOG_PRICE, ASSET_FIREWOOD_LOGS, SHELF_SUPPLIES};
    ShopItemOffer offer=nextShopItemOffer();
    if (offer.item==SHOP_ITEM_NONE) return {};
    ShopShelf shelf=SHELF_GEAR;
    if (offer.item==ITEM_GREATER_HEALTH_POTION || offer.item==ITEM_FOCUS_TONIC
        || offer.item==ITEM_TEAL_RUNE) shelf=SHELF_POTIONS;
    if (offer.item==ITEM_TRAIL_BREAD || offer.item==ITEM_HEARTY_STEW
        || offer.item==ITEM_STONEBLOOM_AXE) shelf=SHELF_SUPPLIES;
    return {PURCHASE_ITEM,offer.item,offer.price,itemAssets[offer.item],shelf};
}

bool sameShopSelection(const ShopSelection &a,const ShopSelection &b) {
    return a.kind==b.kind && a.item==b.item && a.price==b.price;
}

void updateHutVisit(uint32_t now,float dt,float dx,float dy) {
    ShopVisit &visit=shopVisits[runtimeHero];
    if (heroManual() || hypotf(dx,dy)>.025f) {
        visit={}; // Leaving automatic control abandons the unpurchased selection.
        float oldX=px,oldY=py;
        px=constrain(px+dx,16.0f,112.0f);py=constrain(py+dy,80.0f,116.0f);
        walking=hypotf(px-oldX,py-oldY)>.025f;
        if(walking)direction=facing(px-oldX,py-oldY);
        snprintf(shopStatus,sizeof(shopStatus),"Manual exploration");
#ifdef CARDPUTER_HOLLOWROAD
        if(hypotf(dx,dy)>.025f && py>=113 && fabsf(px-64)<12)leaveShop(now);
#endif
        return;
    }
    float goalX=64,goalY=88;
    if(visit.phase==VISIT_SHELF || visit.phase==VISIT_SELECT) {
        goalX=visit.selection.shelf==SHELF_POTIONS?102:28;
        goalY=visit.selection.shelf==SHELF_SUPPLIES?101:81;
    } else if(visit.phase==VISIT_EXIT) goalY=114;
    float vx=goalX-px,vy=goalY-py,distance=hypotf(vx,vy);
    // Use a measured walking pace, including on long diagonal shelf trips.
    float step=std::min(distance, std::max(0.0f,dt)*24.0f);
    walking=distance>.5f;
    if(walking) { px+=vx/distance*step;py+=vy/distance*step;direction=facing(vx,vy); }
    if(distance>step+.5f) {
        snprintf(shopStatus,sizeof(shopStatus),"%s",visit.phase==VISIT_SHELF?"Browsing the shelves"
            :visit.phase==VISIT_RETURN?"Taking selection to the imp"
            :visit.phase==VISIT_EXIT?"Heading for the door":"Walking to the counter");
        return;
    }
    px=goalX;py=goalY;walking=false;direction=0;
    auto pause=[&](uint32_t duration) {
        if(!visit.waiting) {visit.deadline=now+duration;visit.waiting=true;}
        return timeReached(now,visit.deadline);
    };
    auto phase=[&](ShopVisitPhase next) {visit.phase=next;visit.waiting=false;};
    switch(visit.phase) {
    case VISIT_COUNTER:
        if(!pause(1300)) return;
        // Existing sale policy and reserves remain in force, but buying is gated.
        performShopTrade(now,false);
        if(tradeVisualUntil==now+1100) {visit.deadline=now+1300;return;}
        visit.selection=plannedShopSelection();
        if(visit.selection.kind==PURCHASE_NONE || progress.gold<visit.selection.price) {
            snprintf(shopStatus,sizeof(shopStatus),"Nothing affordable today");
            phase(VISIT_RECEIPT);
        } else phase(VISIT_SHELF);
        break;
    case VISIT_SHELF:
        phase(VISIT_SELECT);
        snprintf(shopStatus,sizeof(shopStatus),"Choosing %s",visit.selection.kind==PURCHASE_ITEM
            ?itemNames[visit.selection.item]:visit.selection.kind==PURCHASE_LOG?"firewood"
            :visit.selection.kind==PURCHASE_TORCH?"a torch":"an axe");
        break;
    case VISIT_SELECT:
        if(pause(2300)) phase(VISIT_RETURN);
        break;
    case VISIT_RETURN:
        phase(VISIT_PAY);snprintf(shopStatus,sizeof(shopStatus),"Checking out at the counter");
        break;
    case VISIT_PAY:
        if(!pause(1300)) return;
        // Recheck need, capacity and price at checkout; never silently substitute.
        if(sameShopSelection(visit.selection,plannedShopSelection())
            && progress.gold>=visit.selection.price) performShopTrade(now,true);
        else snprintf(shopStatus,sizeof(shopStatus),"Selection no longer needed");
        visit.selection={};phase(VISIT_RECEIPT);
        break;
    case VISIT_RECEIPT:
        if(pause(1400)) phase(VISIT_EXIT);
        break;
    case VISIT_EXIT:
        if(shouldShelterWithImp(now)) {
            snprintf(shopStatus,sizeof(shopStatus),"Sheltering until morning");return;
        }
        leaveShop(now);
        break;
    }
}
