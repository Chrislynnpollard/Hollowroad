#pragma once

// Map the existing shop interaction coordinates onto the landscape stage.
// Trading, the cellar entrance, saves and movement retain their world positions.
int hutScreenX(float x) { return 24 + lroundf((x - 16) * 2); }
int hutScreenY(float y) { return 84 + lroundf((y - 80) * .65f); }

void drawGoblinHut(uint16_t heroAsset, uint8_t heroBob, uint32_t now) {
    auto vertical=[&](int x,int y,int h,uint16_t color) { frame.fillRect(x,y,1,h,color); };
    constexpr uint16_t dark=0x18c3, timber=0x5145, edge=0x8b47;
    frame.fillRect(0,HUD_H,SCREEN_W,SCREEN_H-HUD_H-BAR_H,0x2986);
    // Uneven horizontal wall boards, dark posts and a low, crooked roof beam.
    for(int y=24;y<51;y+=8) {
        frame.fillRect(4,y,232,7,y%16?0x5145:0x59a6);
        for(int x=12+(y%3)*19;x<236;x+=61) vertical(x,y,7,dark);
    }
    for(int x:{3,70,166,232}) {
        frame.fillRect(x,22,5,30,dark); vertical(x+1,23,28,edge);
    }
    frame.fillRect(0,22,240,3,timber);
    // Wide planks with staggered joins, knots and scuffs instead of one tile.
    for(int row=0;row<8;row++) {
        int y=50+row*8;
        frame.fillRect(5,y,230,7,row%3==0?0x6a88:row%3==1?0x6207:0x59c6);
        for(int x=5+(row*23)%49;x<234;x+=49) {
            vertical(x,y,7,0x3904);
            frame.drawFastHLine(x+7,y+3,9+(row%3)*3,0x7248);
            if(x+29<234)frame.drawFastHLine(x+25,y+5,3,0x3904);
        }
    }
    // Faded, asymmetrical runner keeps the trading aisle visually distinct.
    frame.fillRect(83,71,74,40,0x3904);
    frame.fillRect(86,73,68,38,0x69a6);
    frame.drawRect(89,76,62,34,0xb389);
    for(int y=79;y<108;y+=9) {
        frame.drawLine(116,y,120,y-3,0x9389);frame.drawLine(120,y-3,124,y,0x9389);
        frame.drawLine(116,y,120,y+3,0x9389);frame.drawLine(120,y+3,124,y,0x9389);
    }
    for(int x=87;x<155;x+=5)vertical(x,109,3,0xc4c9);

    // Left: salvaged weapons, a patched work mat and a single stacked crate.
    frame.fillRect(12,28,48,3,edge);frame.fillRect(12,45,48,3,timber);
    blitWorld(ASSET_SHIELD_WOOD,24,47,0,0);
    blitWorld(ASSET_SWORD_SHORT,43,46,0,0);
    blitWorld(ASSET_BOW,58,48,0,0);
    frame.fillRect(13,75,52,25,0x3186);frame.drawRect(15,77,48,21,0x5a89);
    blitWorld(ASSET_SHOP_CRATE,28,81,0,0);
    blitWorld(ASSET_WOOD_AXE,47,91,0,0);
    blitWorld(ASSET_FIREWOOD_LOGS,26,102,0,0);
    frame.drawLine(54,94,61,90,0x9cf3);frame.drawLine(55,96,62,92,0x5acb);

    // Right: colored bottles, a rune cabinet and a squat stove with rising steam.
    frame.fillRect(177,27,47,22,0x20e3);
    blitWorld(ASSET_POTION_HEALTH,184,44,0,0);
    blitWorld(ASSET_RUNE_TEAL,202,43,0,0);
    blitWorld(ASSET_POTION_HEALTH,218,44,0,0);
    frame.fillRect(175,46,51,3,edge);
    frame.fillRect(201,52,6,19,0x39a7);vertical(202,53,17,0x6b4d);
    frame.fillRect(192,69,25,24,0x2925);frame.drawRect(193,70,23,22,0x736c);
    frame.fillRect(197,78,15,10,0x4103);
    int flicker=(now/140)%3;
    frame.fillRect(200,81-flicker,3,6+flicker,0xec64);
    frame.fillRect(205,83-flicker,3,4+flicker,0xfda7);
    frame.drawFastHLine(190,70,29,0x9c71);
    for(int i=0;i<3;i++) {
        int rise=(now/110+i*5)%15;
        frame.drawFastHLine(203+((rise+i)%3)-1,67-rise,2,0x8c71);
    }
    blitWorld(ASSET_FIREWOOD_LOGS,222,102,0,0);
    // Shop sign, lantern, ledger and merchant anchor the center of the room.
    frame.fillRect(79,25,82,11,dark);frame.drawRect(79,25,82,11,edge);
    const char *sign=atInnChunk()?localInnName():"GOBLIN HUT";
    frame.setTextColor(0xfde9);frame.setCursor(120-3*strlen(sign),27);frame.print(sign);
    blitWorld(nightLanternAssets[(now/NIGHT_LANTERN_FRAME_MS)%4],75,58,0,0);
    bool trading=!timeReached(now,tradeVisualUntil);
    blitWorld(ASSET_IMP_MERCHANT,120+(trading?(now/120)%2:0),63-(now/300)%2,0,0);
    frame.fillRect(91,65,59,13,timber);frame.drawRect(91,65,59,13,dark);
    frame.fillRect(89,63,63,4,edge);frame.drawFastHLine(90,63,61,0xc4c9);
    for(int x=96;x<149;x+=13)vertical(x,68,8,0x3904);
    frame.fillRect(96,61,9,4,0xddd5);vertical(100,61,4,0x8b65);
    blitWorld(ASSET_GOLD_COINS,139,66,0,0);
    if(!atTownBankChunk() && progress.ladderDiscovered) {
        int x=hutScreenX(CABIN_LADDER_X),y=hutScreenY(CABIN_LADDER_Y);
        blitWorld(ASSET_CABIN_LADDER_DOWN,x,y,0,0);
    }
    // Entrance light and threshold remain visible below the standing hero.
    frame.fillRect(107,109,26,4,0xc4c9);frame.drawFastHLine(107,109,26,0xeee9);
    int heroX=hutScreenX(px),heroY=hutScreenY(py);
    drawIndoorSettlementNpcs(0,0,false,true);
    drawPlayer(heroAsset,heroX,heroY-heroBob,0,0,now);
    drawIndoorSettlementNpcs(0,0,true,true);
    const ShopVisit &visit=shopVisits[activeHero];
    if(!atTownBankChunk() && visit.selection.kind!=PURCHASE_NONE && (visit.phase==VISIT_SELECT
        || visit.phase==VISIT_RETURN || visit.phase==VISIT_PAY)) {
        int iconY=std::max(HUD_H+18,heroY-34);
        frame.fillRect(heroX-9,iconY-17,18,18,0x18c3);
        frame.drawRect(heroX-9,iconY-17,18,18,0xc4c9);
        blitWorld(visit.selection.asset,heroX,iconY,0,0);
    }
    if(trading) {
        float t=constrain(1.0f-(tradeVisualUntil-now)/1100.0f,0.0f,1.0f);
        float fromX=tradeVisualToHero?120:heroX,fromY=tradeVisualToHero?65:heroY-12;
        float toX=tradeVisualToHero?heroX:120,toY=tradeVisualToHero?heroY-12:65;
        blitWorld(tradeVisualAsset,fromX+(toX-fromX)*t,fromY+(toY-fromY)*t-8*t*(1-t),0,0);
    }
}

void drawHutStatus() {
    int y=SCREEN_H-BAR_H;
    frame.fillRect(0,y,SCREEN_W,BAR_H,0x10c3);
    frame.drawFastHLine(0,y,SCREEN_W,0x8b47);
    frame.setTextColor(0xfde9);frame.setCursor(4,y+3);frame.printf("%.38s",shopStatus);
    frame.setTextColor(0xddd5);frame.setCursor(4,y+13);
#ifdef CARDPUTER_HOLLOWROAD
    frame.print(manualInteractionPrompt());
#else
    frame.print("Auto trade");frame.setCursor(170,y+13);frame.print("Enter: exit");
#endif
}
