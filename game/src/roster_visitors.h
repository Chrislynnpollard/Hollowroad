#pragma once

// Cosmetic snapshot only. No HP, inventory, bank, AI, combat or save ownership.
struct RosterVisitor {
    bool visible = false;
    uint8_t source = 0, facing = 2;
    int16_t x = 0, y = 0;
    char name[16]{};
    uint8_t equipped[GEAR_SLOT_COUNT]{};
    uint8_t style = STYLE_MELEE;
};
RosterVisitor rosterVisitor{};
uint32_t visitorNextAt = 0, visitorUntil = 0, visitorVisit = 0;
int16_t visitorChunkX = INT16_MIN, visitorChunkY = INT16_MIN;
uint8_t visitorFocusedHero = HERO_COUNT;
constexpr uint32_t VISITOR_STAY_MS = 45000;
constexpr uint32_t VISITOR_GAP_MS = 120000;

bool visitorLocation(const HeroRuntime &hero, float &x, float &y) {
    // Woods/gathering verges for gatherers, rest stops for combat travelers.
    if (hero.preferred == PREFER_WOODCUTTING || hero.preferred == PREFER_FORAGING) {
        for (uint16_t offset=0; offset<WORLD_PROP_COUNT; ++offset) {
            uint16_t i=(offset+visitorVisit*37)%WORLD_PROP_COUNT;
            const auto &p=worldProps[i];
            if (hero.preferred==PREFER_WOODCUTTING && isChoppableTree(p.asset)) {
                x=p.x; y=p.y;
                if (treeApproach(i,x,y) && canWalk(x,y)) return true;
            } else if (hero.preferred==PREFER_FORAGING && isForageProp(p.asset)) {
                x=p.x; y=forageApproachY(i);
                if (canWalk(x,y)) return true;
            }
        }
    }
    for (uint8_t b=0;b<bankChests.count;++b) {
        const auto &bank=bankChests[(b+visitorVisit)%bankChests.count];
        for (int dx : {32,-32,48,-48}) {
            x=bank.x+dx; y=bank.y+24;
            if (canWalk(x,y)) return true;
        }
    }
    return false;
}

void updateRosterVisitor(uint32_t wallNow) {
    bool changed=visitorChunkX!=progress.chunkX || visitorChunkY!=progress.chunkY
        || visitorFocusedHero!=activeHero;
    if (changed) {
        rosterVisitor.visible=false;
        visitorChunkX=progress.chunkX; visitorChunkY=progress.chunkY;
        visitorFocusedHero=activeHero;
        visitorNextAt=wallNow+15000;
        hasRendered=false;
    }
    DayPhase sky=dayNightState(progress.worldTimeMs).phase;
    bool graveyardClosing=atGraveyardMap() && (sky==DAY_PHASE_DUSK || sky==DAY_PHASE_NIGHT);
    if (insideShop || insideTownBank || insideCave || graveyardClosing) {
        if (rosterVisitor.visible) hasRendered=false;
        rosterVisitor.visible=false;
        visitorNextAt=wallNow+15000;
        return;
    }
    if (rosterVisitor.visible) {
        if (!timeReached(wallNow,visitorUntil)) return;
        rosterVisitor.visible=false;
        hasRendered=false;
    }
    if (!timeReached(wallNow,visitorNextAt)) return;
    visitorNextAt=wallNow+VISITOR_STAY_MS+VISITOR_GAP_MS;
    ++visitorVisit;
    // Some visits remain quiet. No game RNG draws or acceleration with test speed.
    if (visitorVisit%3==0) return;
    for (uint8_t offset=0;offset<HERO_COUNT;++offset) {
        uint8_t index=(visitorVisit+offset)%HERO_COUNT;
        const auto &hero=heroes[index];
        if (index==activeHero || !hero.alive || !hero.progress.hp) continue;
        uint8_t level=1;
        for (auto xp:hero.progress.skillXp) level=std::max(level,levelForXp(xp));
        uint8_t tier=chunkBiomeTier({progress.chunkX,progress.chunkY});
        if (tier>1 && level<tier*10) continue;
        float x,y;
        if (!visitorLocation(hero,x,y)) continue;
        rosterVisitor={};
        rosterVisitor.visible=true; rosterVisitor.source=index;
        rosterVisitor.x=(int16_t)x; rosterVisitor.y=(int16_t)y;
        rosterVisitor.facing=hero.direction%4;
        rosterVisitor.style=hero.progress.style;
        snprintf(rosterVisitor.name,sizeof(rosterVisitor.name),"%s",hero.name);
        for(uint8_t slot=0;slot<GEAR_SLOT_COUNT;++slot)
            rosterVisitor.equipped[slot]=equippedItem(hero.progress,slot);
        visitorUntil=wallNow+VISITOR_STAY_MS;
        hasRendered=false;
        return;
    }
}
