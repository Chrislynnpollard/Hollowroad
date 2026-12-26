#pragma once

// These IDs are appended by prepare_night_assets.py; gameplay items/saves stay unchanged.
static const uint16_t nightTorchAssets[] = {ASSET_NIGHT_TORCH_0,ASSET_NIGHT_TORCH_1,ASSET_NIGHT_TORCH_2,ASSET_NIGHT_TORCH_3};
static const uint16_t nightLanternAssets[] = {ASSET_NIGHT_LANTERN_0,ASSET_NIGHT_LANTERN_1,ASSET_NIGHT_LANTERN_2,ASSET_NIGHT_LANTERN_3};
static const uint16_t nightCampfireAssets[] = {ASSET_NIGHT_CAMPFIRE_0,ASSET_NIGHT_CAMPFIRE_1,ASSET_NIGHT_CAMPFIRE_2,ASSET_NIGHT_CAMPFIRE_3};
static const uint16_t nightPhaseAssets[] = {ASSET_NIGHT_PHASE_DAY,ASSET_NIGHT_PHASE_DUSK,ASSET_NIGHT_PHASE_NIGHT,ASSET_NIGHT_PHASE_DAWN};

bool visibleCarriedTorch() { return torchInHand(); }
int carriedTorchSide() { return heroOffHand[0][direction].x; }
void drawCarriedTorch(int worldX,int worldY,int cameraX,int cameraY,uint32_t now) {
    if(!visibleCarriedTorch())return;
    // The shaft's grip pivot is aligned to the actual off-hand equipment anchor.
    uint8_t pose=heroActionPose(now) ? 1 : 0;
    const auto &hand=heroOffHand[pose][direction];
    blitWorld(nightTorchAssets[(now/NIGHT_TORCH_FRAME_MS)%4],worldX+hand.x,worldY+hand.y,cameraX,cameraY);
}

void drawOutdoorLanterns(int cameraX,int cameraY,uint32_t now) {
    if(insideShop || insideTownBank || insideCave)return;
    uint16_t asset=nightLanternAssets[(now/NIGHT_LANTERN_FRAME_MS)%4];
    if(townLampsLit())for(int i=0;i<WORLD_PROP_COUNT;i++) {
        const auto &prop=worldProps[i];
        if(prop.asset!=ASSET_FRONTIER_LANTERN_POST)continue;
        // Lamp housing is 28 pixels above the foot pivot and 4 pixels right.
        int x=prop.x+4-cameraX,y=prop.y-28-cameraY;
        frame.fillRect(x-1,y-1,3,3,0xfdca);
        frame.drawPixel(x,y-1,(now/300)%2 ? 0xffb5 : 0xfff4);
    }
    if(atTownBankChunk())blitWorld(asset,townBank.doorX-20,townBank.doorY-5,cameraX,cameraY);
    // Reuse the authored cabin footprint; no new collision or map slots.
    blitWorld(asset,SHOP_DOOR_X-19,SHOP_DOOR_Y-5,cameraX,cameraY);
}

// Visual-only easing. Fuel, healing, danger and hand occupancy keep their rules.
uint8_t campfireEmberGlow(uint32_t now) {
    if(!campfireBurnUntil || !timeReached(now,campfireBurnUntil))return 0;
    uint32_t age=now-campfireBurnUntil;
    return age<5000 ? (5000-age)*72/5000 : 0;
}
uint8_t campfireVisualGlow(uint32_t now) {
    if(!campfireBurning(now))return campfireEmberGlow(now);
    uint32_t remaining=campfireBurnUntil-now;
    int strength=255;
    if(remaining<8000 && !(atCampSeat() && progress.logs>0))strength=72+remaining*183/8000;
    uint32_t phase=now%4800;
    int breath=(phase<2400 ? phase : 4800-phase)/400;
    return strength*(249+breath)/255;
}
bool calmCampPose(uint32_t now) {
    if(!resting || !usingCampfire() || walking || spellCastActive(spellCast,now))return false;
    for(const auto &enemy:rats)
        if(enemy.alive && enemy.engaged && hypotf(enemy.x-px,enemy.y-py)<64)return false;
    return true;
}
void drawCampfireAtmosphere(int worldX,int worldY,int cameraX,int cameraY,uint32_t now) {
    int x=worldX-cameraX,y=worldY-cameraY;
    uint8_t glow=campfireVisualGlow(now);
    if(!glow)return;
    for(int i=0;i<3;++i)frame.drawFastHLine(x-5+i*4,y-3+(i&1),2,glow>90?0xc589:0x8b65);
    if(!campfireBurning(now))return;
    // Two faint smoke wisps and occasional tiny embers; no busy particle shower.
    for(int i=0;i<2;++i) {
        uint32_t age=(now+i*2100)%4200;
        int rise=age/230;
        int drift=(age/700+i)%3-1;
        if(age<3000)frame.drawPixel(x+drift+i*3-2,y-15-rise,0x6269);
        if(age<650 && glow>180)frame.drawPixel(x+drift*2,y-10-age/100,0xeed2);
    }
}

constexpr uint8_t MAX_NIGHT_ART_LIGHTS=12;
struct NightArtLight { int16_t x,y; uint8_t radius,red,green,blue,strength; };
// All effects are screen-local and bounded, with no dynamic allocations or RNG.
uint8_t nightArtLights(NightArtLight *lights,int cameraX,int cameraY,uint32_t now) {
    uint8_t count=0;
    auto add=[&](int x,int y,uint8_t radius,uint8_t red=255,uint8_t green=221,uint8_t blue=164,uint8_t strength=255) {
        int sx=x-cameraX,sy=y-cameraY;
        if(sx+radius<0 || sx-radius>=SCREEN_W || sy+radius<HUD_H || sy-radius>=SCREEN_H-BAR_H)return;
        if(count<MAX_NIGHT_ART_LIGHTS)lights[count++]={(int16_t)sx,(int16_t)sy,radius,red,green,blue,strength};
    };
    if(visibleCarriedTorch()) {
        uint8_t sky=dayNightState(progress.worldTimeMs).illumination;
        uint8_t strength=insideCave ? 255 : std::min<int>(255,(224-sky)*255/64);
        add(px+carriedTorchSide(),py-24,74,255,221,164,strength);
    }
    if(!insideCave) {
        if(atGraveyardSurface() && graveyardKeeperVisible())
            add(graveyardKeeperX()+9,graveyardKeeperY()-8,48);
        uint8_t glow=campfireVisualGlow(now);
        if(glow)add(CAMPFIRE_X,CAMPFIRE_Y-5,88,255,221,164,glow);
        add(SHOP_DOOR_X-19,SHOP_DOOR_Y-14,43);
        if(atTownBankChunk())add(townBank.doorX-20,townBank.doorY-14,56);
        if(townLampsLit())for(int i=0;i<WORLD_PROP_COUNT;i++) {
            const auto &prop=worldProps[i];
            if(prop.asset==ASSET_FRONTIER_LANTERN_POST) {
                uint8_t flicker=248+(now/300+prop.x)%8;
                add(prop.x+4,prop.y-28,88,255,225,170,flicker);
            }
        }
        int wizard=wizardTreeIndex();
        if(wizard>=0)add(worldProps[wizard].x,worldProps[wizard].y-14,32);
    }
    if(spellRuntime.burning)add(spellRuntime.x,spellRuntime.y-7,44,255,197,124);
    if(spellCastActive(spellCast,now)) {
        bool heal=spellCast.kind==CAST_MEND;
        add(spellCast.x,spellCast.y-18,heal?42:38,heal?189:255,heal?255:204,heal?208:139);
    }
    return count;
}
