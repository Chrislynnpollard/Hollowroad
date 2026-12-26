#pragma once

// Mossgate is an earned destination, not a hard level-locked border.
constexpr uint16_t MOSSGATE_INN_PRICE=gameRules::MOSSGATE_INN_PRICE;
constexpr uint32_t MOSSGATE_INN_REST_MS=gameRules::MOSSGATE_INN_REST_MS;
uint32_t mossgateArrivalUntil=0;

// Existing roadside cabins share the inn service while retaining their shops
// and cave ladders. Only Mossgate grants the saved one-time welcome stay.
struct RoadsideInn { int8_t chunkX,chunkY; const char *name; uint16_t price; };
static constexpr RoadsideInn roadsideInns[] = {
    {0,-1,"OLDWOOD INN",10},
    {1,0,"FERNWATER INN",15},
};
const RoadsideInn *localRoadsideInn() {
    for(const auto &inn:roadsideInns)
        if(progress.chunkX==inn.chunkX && progress.chunkY==inn.chunkY)return &inn;
    return nullptr;
}
bool atInnChunk() { return atTownBankChunk() || localRoadsideInn(); }
const char *localInnName() {
    const auto *inn=localRoadsideInn();return inn?inn->name:"WAYFARER INN";
}
bool innWelcomeAvailable() {
    return atTownBankChunk() && (progress.discoveryFlags&MOSSGATE_REACHED)
        && !(progress.discoveryFlags&MOSSGATE_INN_WELCOME);
}
uint16_t localInnPrice() {
    const auto *inn=localRoadsideInn();
    return inn?inn->price:innWelcomeAvailable()?0:MOSSGATE_INN_PRICE;
}

void wakeMossgateInnSleepers() {
    if (dayNightState(progress.worldTimeMs).phase != DAY_PHASE_DAY) return;
    // Unfocused saves stay frozen; wake only when this hero is controlled.
    if (mossgateInnSleeping[runtimeHero]) {
        mossgateInnSleeping[runtimeHero]=false;
        resting=false;
        shopEnteredAt=gameMillis()-12000;
    }
}

bool inMossgateSanctuary(float x,float y) {
    return atTownBankChunk() && !insideShop && !insideTownBank && !insideCave
        && x>=mossgate.west && x<=mossgate.east && y>=mossgate.north && y<=mossgate.south;
}

bool mossgateJourneyReady() {
    return skillLevel(styleSkill())>=gameRules::MOSSGATE_COMBAT_LEVEL
        && skillLevel(SKILL_DEFENCE)>=gameRules::MOSSGATE_DEFENCE_LEVEL
        && progress.clothChestTier>0 && torchOwned()
        && (progress.apples>=3 || progress.healthPotions>0);
}

void updateMossgateArrival(uint32_t now) {
    if(!inMossgateSanctuary(px,py) || (progress.discoveryFlags&MOSSGATE_REACHED))return;
    progress.discoveryFlags|=MOSSGATE_REACHED;
    mossgateArrivalUntil=now+5000;
    challengeDrive.journey=CHALLENGE_EXPLORE_MOSSGATE;
    challengeDrive.exploreUntil=now+5*60*1000;
    saveSoon=saveDirty=true;
    tell("Mossgate, at last.\nYour first inn stay\nis on the house.");
    telemetryText("discovery","mossgate_reached");
}

bool mossgateInnAffordable() {
    return atInnChunk() && (!atTownBankChunk() || (progress.discoveryFlags&MOSSGATE_REACHED))
        && progress.gold>=localInnPrice();
}

bool chooseMossgateRecovery(float &x,float &y) {
    if(!atInnChunk() || insideShop || insideTownBank || insideCave
        || (progress.hp*100>=maxPlayerHp()*REST_END_PERCENT
            && dayNightState(progress.worldTimeMs).phase==DAY_PHASE_DAY) || !mossgateInnAffordable())return false;
    resting=true;seekingShop=true;seekingBank=seekingCampfireFuel=false;chopTarget=-1;
    x=SHOP_DOOR_X;y=SHOP_DOOR_Y;
    telemetryDecision("inn",atTownBankChunk()?"mossgate_recovery":"roadside_recovery",-1,x,y);
    return true;
}

// Payment and recovery occur together at completion. Leaving/restarting during
// supper cannot charge for an unfinished stay or consume the free welcome.
bool updateMossgateInn(uint32_t now,bool manual) {
    uint32_t &startedAt = mossgateInnStartedAt[runtimeHero];
    if (mossgateInnSleeping[runtimeHero]) {
        if (!manual && insideShop && atInnChunk()) return true;
        mossgateInnSleeping[runtimeHero] = false;
        resting = false;
    }
    if(!insideShop || !atInnChunk() || manual || (progress.hp>=maxPlayerHp() && !startedAt
        && dayNightState(progress.worldTimeMs).phase==DAY_PHASE_DAY)) {
        startedAt=0;return false;
    }
    if(!mossgateInnAffordable()){startedAt=0;return false;}
    if(!startedAt) {
        startedAt=now?now:1;walking=false;
        if(!innWelcomeAvailable())
            snprintf(shopStatus,sizeof(shopStatus),"SUPPER & REST  %uG",localInnPrice());
        else snprintf(shopStatus,sizeof(shopStatus),"SUPPER & REST  WELCOME");
        tell("A hot meal.\nA quiet moment.\nThe road can wait.");
    }
    if(timeReached(now,startedAt+MOSSGATE_INN_REST_MS)) {
        uint16_t price=localInnPrice();
        progress.gold-=price;progress.hp=maxPlayerHp();
        if(atTownBankChunk())progress.discoveryFlags|=MOSSGATE_INN_WELCOME;
        bool overnight = dayNightState(progress.worldTimeMs).phase != DAY_PHASE_DAY;
        resting=overnight;startedAt=0;shopEnteredAt=now-12000;
        if (overnight) {
            mossgateInnSleeping[runtimeHero] = true;
            if (runtimeHero == activeHero) innHandoffHero = runtimeHero;
        }
        saveSoon=saveDirty=true;
        if (overnight) snprintf(shopStatus,sizeof(shopStatus),"RESTING UNTIL DAY");
        else snprintf(shopStatus,sizeof(shopStatus),"RESTED  -%uG",price);
        tellf("Rested at %s.\nFull health.  %u gold.",localInnName(),price);
        telemetryRecord(atTownBankChunk()?"mossgate_inn_stay":"roadside_inn_stay","\"price\":%u,\"time_advanced_ms\":0",price);
    }
    return true;
}
