#pragma once

// Short, outlined shaft with a steel point and two pale flights. Coordinates
// describe the tip, so the same primitive works for nocking, flight and impact.
void drawArrow(int x, int y, float dx, float dy, int length = 12) {
    float distance = hypotf(dx, dy);
    if (distance < .01f) { dx = 1; dy = 0; distance = 1; }
    dx /= distance; dy /= distance;
    auto line = [&](float a, float b, float c, float d, uint16_t color) {
        frame.drawLine(x + lroundf(dx*a - dy*b), y + lroundf(dy*a + dx*b),
                       x + lroundf(dx*c - dy*d), y + lroundf(dy*c + dx*d), color);
    };
    line(-length, 1, 0, 1, 0x2923);
    line(-length, 0, -2, 0, 0xe58d);
    line(-2, -1, 0, 0, 0xce79);
    line(-2, 1, 0, 0, 0xce79);
    line(-length, -2, -length+3, 0, 0xdedb);
    line(-length, 2, -length+3, 0, 0xdedb);
}

void drawBowPull(const BowVisual &shot, int worldX, int worldY,
                 int cameraX, int cameraY, uint32_t now) {
    float dx=shot.targetX-shot.x, dy=shot.targetY-shot.y;
    float distance=hypotf(dx,dy);
    if (distance < .01f) { dx=1; dy=0; distance=1; }
    dx/=distance; dy/=distance;
    uint32_t age=now-shot.started;
    float pull=age < BOW_DRAW_MS ? 1 + 5.0f*age/BOW_DRAW_MS : 0;
    int x=worldX-cameraX, y=worldY-cameraY;
    auto line=[&](float a,float b,float c,float d,uint16_t color) {
        frame.drawLine(x+lroundf(dx*a-dy*b),y+lroundf(dy*a+dx*b),
                       x+lroundf(dx*c-dy*d),y+lroundf(dy*c+dx*d),color);
    };
    // Bow hand stays forward; the string and drawing hand pull back to the cheek.
    line(4,-7,7,-4,0x8b65); line(7,-4,8,0,0xc4c9);
    line(8,0,7,4,0xc4c9); line(7,4,4,7,0x8b65);
    line(4,-7,4-pull,0,0xddd5); line(4-pull,0,4,7,0xddd5);
    line(0,2,7,0,0xc4c9); line(-3,3,4-pull,0,0xc4c9);
    if (age < BOW_DRAW_MS)
        drawArrow(x+lroundf(dx*(13-pull)),y+lroundf(dy*(13-pull)),dx,dy);
}

void drawArrowEffects(uint32_t now, int cameraX, int cameraY) {
    for (const auto &shot : bowVisuals) {
        if (!bowVisualActive(shot,now) || shot.chunkX!=progress.chunkX
            || shot.chunkY!=progress.chunkY || shot.cave!=insideCave
            || insideShop || insideTownBank) continue;
        uint32_t age=now-shot.started;
        if (age < BOW_DRAW_MS) continue;
        float tx=shot.targetX, ty=shot.targetY;
        if (shot.hit && rats[shot.target].alive) {
            tx=rats[shot.target].x; ty=rats[shot.target].y-8;
        }
        float dx=tx-shot.x, dy=ty-shot.y;
        float distance=std::max(1.0f,hypotf(dx,dy));
        float ux=dx/distance, uy=dy/distance;
        if (!shot.hit) { tx+=ux*10-uy*6; ty+=uy*10+ux*6; }
        if (age < ARROW_IMPACT_MS) {
            float t=float(age-BOW_DRAW_MS)/ARROW_FLIGHT_MS;
            float sx=shot.x+ux*13, sy=shot.y+uy*13;
            // A small arc keeps travel readable without a glowing tracer.
            float x=sx+(tx-sx)*t, y=sy+(ty-sy)*t-8*t*(1-t);
            drawArrow(lroundf(x)-cameraX,lroundf(y)-cameraY,tx-sx,ty-sy-8+16*t);
        } else {
            // On a hit the tip is buried; misses remain briefly on the ground.
            drawArrow(lroundf(tx)-cameraX,lroundf(ty)-cameraY,dx,dy,shot.hit?9:12);
            if (shot.hit && age < ARROW_IMPACT_MS+80) {
                frame.drawPixel(lroundf(tx)-cameraX+2,lroundf(ty)-cameraY-3,0xce79);
                frame.drawPixel(lroundf(tx)-cameraX-2,lroundf(ty)-cameraY+2,0xce79);
            }
        }
    }
}
