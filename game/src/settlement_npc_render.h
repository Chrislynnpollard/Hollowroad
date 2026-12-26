#pragma once
int hutScreenX(float x);
int hutScreenY(float y);
void drawSettlementNpc(size_t index,int cameraX,int cameraY,bool hut) {
    const auto &n=settlementNpcs[index];
    static const uint16_t art[3][4]={
        {ASSET_TOWN_RESIDENT_0_NORTH,ASSET_TOWN_RESIDENT_0_EAST,ASSET_TOWN_RESIDENT_0_SOUTH,ASSET_TOWN_RESIDENT_0_WEST},
        {ASSET_TOWN_RESIDENT_1_NORTH,ASSET_TOWN_RESIDENT_1_EAST,ASSET_TOWN_RESIDENT_1_SOUTH,ASSET_TOWN_RESIDENT_1_WEST},
        {ASSET_TOWN_RESIDENT_2_NORTH,ASSET_TOWN_RESIDENT_2_EAST,ASSET_TOWN_RESIDENT_2_SOUTH,ASSET_TOWN_RESIDENT_2_WEST}};
    uint8_t direction=hypotf(px-n.x,py-n.y)<44?facing(px-n.x,py-n.y):2;
    blitWorld(art[n.appearance][direction],hut?hutScreenX(n.x):n.x,hut?hutScreenY(n.y):n.y,cameraX,cameraY);
}
void drawIndoorSettlementNpcs(int cameraX,int cameraY,bool foreground,bool hut) {
    if(!insideShop && !insideTownBank)return;
    // Indoor actors are authored in ascending foot order within each room.
    for(size_t i=0;i<SETTLEMENT_NPC_COUNT;++i)
        if(settlementNpcVisible(i) && (settlementNpcs[i].y>py)==foreground)
            drawSettlementNpc(i,cameraX,cameraY,hut);
}
