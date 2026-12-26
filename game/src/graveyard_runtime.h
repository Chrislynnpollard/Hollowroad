#pragma once

// Transient telegraphs are restarted after a chunk load; enemy cooldowns remain
// in the existing chunk cache. There are never more than three active/rising graves.
uint32_t graveyardRisingAt[ENCOUNTER_COUNT]{};
uint8_t graveyardLastPhase = 255;
bool graveyardWasHere = false;
constexpr uint32_t GRAVEYARD_RISE_MS = 3000;
constexpr uint8_t GRAVEYARD_MAX_ACTIVE = 3;
constexpr float GRAVEYARD_REVENANT_SPEED = 12.0f;
constexpr float GRAVEYARD_STALKER_SPEED = 24.0f;
constexpr float GRAVEYARD_SEARCH_SPEED = 20.0f;
constexpr float GRAVEYARD_SIGHT_RANGE = 160.0f;
constexpr uint32_t GRAVEYARD_MEMORY_MS = 10000;
constexpr uint16_t graveyardSearchPoints[][2]={{88,376},{280,376},{456,376},{680,376},
    {680,504},{456,504},{280,504},{88,504},{88,680},{280,680},{456,680},{680,680}};
// Short cached routes reuse the existing nav scratch grid, rather than allocating
// another full map per enemy. Replanning is bounded to once per second per actor.
struct GraveyardSearch {
    bool initialized=false,tracking=false;
    uint8_t patrol=0,count=0,cursor=0;
    uint16_t path[32]{};
    float lastX=0,lastY=0;
    uint32_t memoryUntil=0,planAt=0;
};
GraveyardSearch graveyardSearch[ENCOUNTER_COUNT]{};
constexpr uint32_t GRAVEYARD_KEEPER_RETREAT_MS = 6000;
constexpr int GRAVEYARD_SHACK_X = 176, GRAVEYARD_SHACK_DOOR_Y = 304;
uint8_t graveyardLastStoryBeat = 255;

inline bool atGraveyardSurface() {
    return atGraveyardMap() && !insideShop && !insideTownBank && !insideCave;
}

inline bool insideGraveyardGrounds() {
    return atGraveyardSurface() && px>68 && px<700 && py>335 && py<700;
}

bool graveyardEscapeGoal(float &goalX,float &goalY) {
    if (!insideGraveyardGrounds()) return false;
    DayPhase phase=dayNightState(progress.worldTimeMs).phase;
    if (phase==DAY_PHASE_DUSK) {
        chopTarget=forageTarget=runestoneTarget=-1;
        goalX=288;goalY=312;
        telemetryDecision("graveyard_exit","keeper_dusk_warning",-1,goalX,goalY);
        return true;
    }
    if (phase!=DAY_PHASE_NIGHT) return false;
    float nearest=1e9f;
    for (uint8_t i=0;i<ENCOUNTER_COUNT;++i) {
        if (rats[i].alive) nearest=fminf(nearest,hypotf(px-rats[i].x,py-rats[i].y));
        if (graveyardRisingAt[i]) nearest=fminf(nearest,hypotf(px-encounters[i].x,py-encounters[i].y));
    }
    goalX=px;goalY=py;
    if (nearest<110) {
        const uint16_t refuges[][2]={{88,376},{280,376},{456,376},{680,376},
            {88,504},{280,504},{456,504},{680,504},{88,680},{280,680},{456,680},{680,680}};
        float best=-1e9f;
        for (const auto &point:refuges) {
            float safety=220;
            for (uint8_t i=0;i<ENCOUNTER_COUNT;++i) {
                if (rats[i].alive) safety=fminf(safety,hypotf(point[0]-rats[i].x,point[1]-rats[i].y));
                if (graveyardRisingAt[i]) safety=fminf(safety,hypotf(point[0]-encounters[i].x,point[1]-encounters[i].y));
            }
            float score=safety-.4f*hypotf(point[0]-px,point[1]-py);
            if (score>best) { best=score;goalX=point[0];goalY=point[1]; }
        }
    }
    telemetryDecision("graveyard_survive",nearest<110?"avoid_restless_dead":"wait_for_dawn",-1,goalX,goalY);
    return true;
}

// Cosmetic story staging on the existing world clock, never an entry window.
// The shack has static collision and no interior/door interaction at any hour.
inline uint32_t graveyardNightAge() {
    DayNightState sky=dayNightState(progress.worldTimeMs);
    return sky.phase==DAY_PHASE_NIGHT ? DAY_PHASE_NIGHT_MS-sky.phaseRemainingMs : 0;
}

inline bool graveyardKeeperVisible() {
    return dayNightState(progress.worldTimeMs).phase!=DAY_PHASE_NIGHT
        || graveyardNightAge()<GRAVEYARD_KEEPER_RETREAT_MS;
}

inline int graveyardKeeperX() {
    DayNightState sky=dayNightState(progress.worldTimeMs);
    if (sky.phase==DAY_PHASE_NIGHT)
        return 288-112*std::min<uint32_t>(5000,graveyardNightAge())/5000;
    if (sky.phase==DAY_PHASE_DUSK)
        return 224 + (uint64_t)64*(DAY_PHASE_DUSK_MS-sky.phaseRemainingMs)/DAY_PHASE_DUSK_MS;
    if (sky.phase==DAY_PHASE_DAWN)
        return 176+112*std::min<uint32_t>(6000,DAY_PHASE_DAWN_MS-sky.phaseRemainingMs)/6000;
    uint32_t t=(progress.worldTimeMs%24000)/187;
    return 224+(t<=64?t:128-t);
}

inline int graveyardKeeperY() {
    if (dayNightState(progress.worldTimeMs).phase==DAY_PHASE_NIGHT && graveyardNightAge()>5000)
        return 316-12*std::min<uint32_t>(1000,graveyardNightAge()-5000)/1000;
    return 316;
}

// Demand belongs to the keeper, shared across the roster and persisted in NVS.
constexpr uint8_t KEEPER_LOG_BUNDLE=8;
constexpr uint32_t KEEPER_LOG_PAY=100;
bool keeperDemandLoaded=false,keeperPaidToday=false;
bool keeperDemandAvailable() {
    if(!keeperDemandLoaded) {
        keeperPaidToday=storage.getUInt("keeperpaid",0)!=0;
        keeperDemandLoaded=true;
    }
    return !keeperPaidToday;
}
void resetKeeperDemand() {
    keeperDemandLoaded=true;keeperPaidToday=false;
    storage.putUInt("keeperpaid",0);
}
bool keeperWorkActive() {
    return challengeDrive.journey==CHALLENGE_SEEK_KEEPER
        && dayNightState(progress.worldTimeMs).phase==DAY_PHASE_DAY
        && keeperDemandAvailable();
}
bool deliverKeeperWood() {
    if(!atGraveyardSurface() || !graveyardKeeperVisible()
        || hypotf(px-graveyardKeeperX(),py-graveyardKeeperY())>=32)return false;
    if(dayNightState(progress.worldTimeMs).phase!=DAY_PHASE_DAY) {
        tell("Work waits until tomorrow.\nLeave before dark.\nMy shack is no refuge.");return false;
    }
    if(!keeperDemandAvailable()) {tell("Enough wood for today.\nCome back tomorrow.\nLeave before dark.");return false;}
    if(progress.logs<KEEPER_LOG_BUNDLE) {
        tell("Clear dead trees inside.\nEight logs: 100 gold.\nWood and labor. Before dusk.");return false;
    }
    if(progress.gold>GOLD_CAP-KEEPER_LOG_PAY) {tell("Your purse is full.");return false;}
    if(storage.putUInt("keeperpaid",1)!=sizeof(uint32_t)) {tell("Cannot record delivery.\nKeep your wood for now.");return false;}
    keeperPaidToday=true;progress.logs-=KEEPER_LOG_BUNDLE;addGold(progress,KEEPER_LOG_PAY);
    chopTarget=-1;saveDirty=saveSoon=true;
    if(challengeDrive.journey==CHALLENGE_SEEK_KEEPER)challengeDrive.journey=CHALLENGE_RETURN_HOME;
    saveProgress(gameMillis());
    telemetryText("keeper_firewood","8 logs delivered: 40 gold wood + 60 clearing fee");
    tell("40 for wood, 60 for clearing.\n100 gold. Enough for today.\nGo before the gate closes.");return true;
}
bool chooseKeeperWorkGoal(float &goalX,float &goalY) {
    if(!atGraveyardSurface())return false;
    if(challengeDrive.journey!=CHALLENGE_SEEK_KEEPER
        && preferredSkill!=PREFER_WOODCUTTING)return false;
    if(dayNightState(progress.worldTimeMs).phase!=DAY_PHASE_DAY || !keeperDemandAvailable())return false;
    if(!progress.axeTier && progress.logs<KEEPER_LOG_BUNDLE)return false;
    seekingShop=seekingBank=seekingCraft=false;forageTarget=runestoneTarget=-1;
    if(progress.logs>=KEEPER_LOG_BUNDLE) {
        chopTarget=-1;goalX=graveyardKeeperX();goalY=graveyardKeeperY();
        if(hypotf(px-goalX,py-goalY)<28)deliverKeeperWood();
        return true;
    }
    if(!inventoryRoomFor(ITEM_LOG))return false;
    float best=1e9f;bool foundLogs=false;
    for(const auto &item:groundItems) {
        if(!item.active || item.inCave || item.type!=ITEM_LOG || !timeReached(gameMillis(),item.retryAfter))continue;
        float distance=hypotf(px-item.x,py-item.y);
        if(distance<best){best=distance;goalX=item.x;goalY=item.y;foundLogs=true;}
    }
    if(foundLogs){chopTarget=-1;return true;}
    best=1e9f;int selected=-1;
    for(int i=0;i<WORLD_PROP_COUNT;++i) {
        const auto &tree=worldProps[i];
        if(tree.asset!=ASSET_TREE_DEAD || tree.y<=341 || tree.y>=700
            || tree.x<=68 || tree.x>=700 || treeStates[i].chopped)continue;
        float x,y;if(!treeApproach(i,x,y))continue;
        float distance=hypotf(px-x,py-y);
        if(distance<best){best=distance;selected=i;goalX=x;goalY=y;}
    }
    if(selected<0)return false;
    chopTarget=selected;return true;
}

bool interactWithGraveyardStory() {
    if (!atGraveyardSurface()) return false;
    if (hypotf(px-GRAVEYARD_SHACK_X,py-GRAVEYARD_SHACK_DOOR_Y)<28) {
        tell(graveyardKeeperVisible()
            ? "Keeper's home. Always locked.\nVisitors are not welcome."
            : "The bolt is drawn.\nNo answer from inside.\nHe warned you to leave.");
        return true;
    }
    if (graveyardKeeperVisible() && hypotf(px-graveyardKeeperX(),py-graveyardKeeperY())<32) {
        if(dayNightState(progress.worldTimeMs).phase==DAY_PHASE_DAY) {deliverKeeperWood();return true;}
        tell(graveyardGateClosed
            ? "Keeper: I warned you.\nMy door stays locked."
            : "Leave before dark.\nThe dead rise here.\nMy shack is no refuge.");
        return true;
    }
    return false;
}

inline bool graveyardGroundPoint(float x,float y) {
    return x>68 && x<700 && y>341 && y<700;
}

bool graveyardClearSegment(float x,float y,float tx,float ty) {
    int samples=std::max(1,(int)ceilf(hypotf(tx-x,ty-y)/2));
    for(int step=0;step<=samples;++step) {
        float t=step/(float)samples, sx=x+(tx-x)*t,sy=y+(ty-y)*t;
        if(!graveyardGroundPoint(sx,sy) || !canWalk(sx,sy))return false;
    }
    return true;
}

void updateGraveyardHunter(uint8_t index,uint32_t now,float deltaTime) {
    Rat &rat=rats[index];GraveyardSearch &search=graveyardSearch[index];
    if(!search.initialized) {
        search={};search.initialized=true;
        float nearest=1e9f;
        for(uint8_t i=0;i<12;++i) {
            float distance=hypotf(rat.x-graveyardSearchPoints[i][0],rat.y-graveyardSearchPoints[i][1]);
            if(distance<nearest){nearest=distance;search.patrol=i;}
        }
    }
    bool visible=insideGraveyardGrounds() && timeReached(now,invulnerableUntil)
        && hypotf(px-rat.x,py-rat.y)<=GRAVEYARD_SIGHT_RANGE
        && graveyardClearSegment(rat.x,rat.y,px,py);
    bool wasTracking=search.tracking;
    if(visible) {
        search.tracking=true;search.lastX=px;search.lastY=py;
        search.memoryUntil=now+GRAVEYARD_MEMORY_MS;
    } else if(!insideGraveyardGrounds() || timeReached(now,search.memoryUntil)) search.tracking=false;
    if(wasTracking!=search.tracking) {
        search.count=search.cursor=0;search.planAt=now;
        telemetryRecord("graveyard_hunt","\"enemy\":%u,\"tracking\":%u",index,search.tracking);
    }
    rat.engaged=search.tracking;
    float goalX=search.tracking?search.lastX:graveyardSearchPoints[search.patrol][0];
    float goalY=search.tracking?search.lastY:graveyardSearchPoints[search.patrol][1];
    float distance=hypotf(goalX-rat.x,goalY-rat.y);
    if(!search.tracking && distance<5) {
        search.patrol=(search.patrol+1)%12;search.count=search.cursor=0;
        goalX=graveyardSearchPoints[search.patrol][0];goalY=graveyardSearchPoints[search.patrol][1];
        distance=hypotf(goalX-rat.x,goalY-rat.y);
    }
    if(search.tracking && distance<=(visible?15.0f:3.0f)) {
        rat.direction=facing(goalX-rat.x,goalY-rat.y);return;
    }
    float targetX=goalX,targetY=goalY;
    if(!graveyardClearSegment(rat.x,rat.y,goalX,goalY)) {
        if(timeReached(now,search.planAt)) {
            search.planAt=now+1000;search.count=search.cursor=0;
            float nextX,nextY;
            if(navNextPoint(nav,rat.x,rat.y,goalX,goalY,nextX,nextY)) {
                int cell=navCellNear(nav,rat.x,rat.y);
                if(cell>=0) {
                    search.path[search.count++]=cell;
                    while(search.count<32 && nav.distance[cell]>0) {
                        uint16_t best=cell,next;
                        for(uint8_t direction=0;direction<4;++direction)
                            if(navNeighbor(nav,cell,direction,next) && nav.distance[next]<nav.distance[best])best=next;
                        if(best==cell)break;
                        search.path[search.count++]=best;cell=best;
                    }
                }
            }
        }
        while(search.cursor<search.count
            && hypotf(rat.x-navCellX(search.path[search.cursor]),rat.y-navCellY(search.path[search.cursor]))<1)
            ++search.cursor;
        if(search.cursor>=search.count)return;
        targetX=navCellX(search.path[search.cursor]);targetY=navCellY(search.path[search.cursor]);
    } else { search.count=search.cursor=0; }
    float dx=targetX-rat.x,dy=targetY-rat.y,length=hypotf(dx,dy);
    if(length<=0)return;
    float step=fminf(length,(search.tracking?GRAVEYARD_STALKER_SPEED:GRAVEYARD_SEARCH_SPEED)*deltaTime);
    if(visible && targetX==goalX && targetY==goalY)step=fminf(step,fmaxf(0,length-15));
    float oldX=rat.x,oldY=rat.y;
    if(graveyardClearSegment(rat.x,rat.y,rat.x+dx/length*step,rat.y+dy/length*step))
        movePlayer(rat.x,rat.y,dx/length*step,dy/length*step);
    rat.walking=hypotf(rat.x-oldX,rat.y-oldY)>.02f;
    if(rat.walking)rat.direction=facing(dx,dy);
}

void updateGraveyard(uint32_t now, bool loaded=false) {
    if (loaded) {
        memset(graveyardRisingAt,0,sizeof(graveyardRisingAt));
        for(auto &search:graveyardSearch)search={};
    }
    if (!atGraveyardMap()) {
        for(auto &search:graveyardSearch)search={};
        graveyardWasHere=false;
        graveyardLastStoryBeat=255;
        memset(graveyardRisingAt,0,sizeof(graveyardRisingAt));
        return;
    }
    DayPhase phase=dayNightState(progress.worldTimeMs).phase;
    uint8_t beat=phase==DAY_PHASE_NIGHT ? (graveyardKeeperVisible()?2:3)
        : phase==DAY_PHASE_DUSK ? (dayNightState(progress.worldTimeMs).phaseRemainingMs<=30000?1:0) : 4;
    bool closed=phase==DAY_PHASE_NIGHT;
    bool changed=closed!=graveyardGateClosed;
    graveyardGateClosed=closed;
    if (changed || loaded) {
        // A visitor standing in the doorway stays on their side of the gate.
        if (atGraveyardSurface() && graveyardGateBlocks(px,py)) py=py<=335 ? 328 : 342;
        navInit(nav);
        nav.goalCell=-1;
    }
    if (atGraveyardSurface() && (!graveyardWasHere || phase!=graveyardLastPhase || loaded || beat!=graveyardLastStoryBeat)) {
        if (phase==DAY_PHASE_DUSK) tell(beat==1
            ? "Keeper: Last warning!\nLeave. I will not let you in."
            : "Keeper: The dead rise at dark.\nLeave now. My shack stays locked.");
        else if (closed && graveyardKeeperVisible()) tell("The gate locks.\nThe keeper turns for home.\nYou were warned.");
        else if (closed) tell(insideGraveyardGrounds()
            ? "His door shuts. A bolt slides.\nYou stayed. You are alone."
            : "The keeper has bolted his door.\nThe graves are silent. For now.");
        else if (phase==DAY_PHASE_DAWN) tell("Dawn. The dead grow still.\nThe keeper opens the gate.");
        else tell("Hollowrest Graveyard\nLeave before dark.\nThe keeper offers no shelter.");
    }
    graveyardWasHere=atGraveyardSurface();
    graveyardLastPhase=phase;
    graveyardLastStoryBeat=beat;
    uint8_t active=0,stalkers=0,revenants=0;
    for (uint8_t i=0;i<ENCOUNTER_COUNT;++i)
        if (rats[i].alive || graveyardRisingAt[i]) {
            ++active;
            if(rats[i].enemyDefinition==ENEMY_BONE_STALKER)++stalkers;else ++revenants;
        }
    for (uint8_t i=0;i<ENCOUNTER_COUNT;++i) {
        Rat &rat=rats[i];
        if(!rat.alive || !closed || graveyardKeeperVisible())graveyardSearch[i]={};
        // No disturbance can begin while the keeper is still outside, even
        // when returning to a cached map at the beginning of a new night.
        if (!closed || graveyardKeeperVisible()) {
            rat.alive=rat.engaged=rat.walking=false;
            rat.biteAt=rat.tongueAt=0;
            rat.respawnAt=now+(closed?2000:8000)+i*4000;
            graveyardRisingAt[i]=0;
            continue;
        }
        if (!atGraveyardSurface() || loaded || rat.alive) continue;
        if (graveyardRisingAt[i]) {
            if (now-graveyardRisingAt[i]>=GRAVEYARD_RISE_MS) {
                spawnRat(i,now,true);
                graveyardRisingAt[i]=0;
                telemetryRecord("graveyard_rise","\"enemy\":%u,\"x\":%.0f,\"y\":%.0f",i,rat.x,rat.y);
            }
        } else if (timeReached(now,rat.respawnAt)) {
            rat.respawnAt=now+(uint32_t)random(20000,45001);
            bool stalker=rat.enemyDefinition==ENEMY_BONE_STALKER;
            // Reserve room for the second type: at most two slow and one fast.
            if (active<GRAVEYARD_MAX_ACTIVE && (stalker?stalkers<1:revenants<2) && random(100)<35) {
                if(stalker)++stalkers;else ++revenants;
                graveyardRisingAt[i]=now ? now : 1;
                ++active;
                if (hypotf(px-encounters[i].x,py-encounters[i].y)<100)
                    tell("The soil begins to move...");
            }
        }
    }
}
