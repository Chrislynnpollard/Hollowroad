#pragma once

// The room uses the existing shared bank and transaction UI. Indoor coordinates
// never enter the save: bankExteriorX/Y are the source-authored entrance.
void enterTownBank(bool automatic) {
    if(!atTownBankChunk() || insideShop || insideCave)return;
    insideTownBank=true;townBankAutomatic=automatic;townBankVisitComplete=false;
    bankExteriorX=townBank.doorX;bankExteriorY=townBank.doorY;
    px=64;py=132;direction=0;walking=false;
    seekingBank=seekingShop=resting=seekingCampfireFuel=false;
    chopTarget=runestoneTarget=-1;spellCast={};clearGatherVisuals();
    for(auto &rat:rats)rat.engaged=false;
    navInit(nav);hasRendered=false;saveSoon=true;
    telemetryText("town_bank_enter",automatic?"automatic":"manual");
    tell("Mossgate Bank.\nThe teller is ahead.");
}

void leaveTownBank(uint32_t now) {
    insideTownBank=false;bankOpen=false;automaticBanking=false;
    px=bankExteriorX;py=bankExteriorY+8;direction=2;walking=false;
    seekingBank=false;nextBankVisitAt=now+30000;invulnerableUntil=now+1500;
    navInit(nav);hasRendered=false;saveSoon=true;
    telemetryText("town_bank_leave","back_in_town");
    tell("Back in Mossgate.");
}

void updateTownBank(uint32_t now,float dt,float dx,float dy) {
    bool manual=hypotf(dx,dy)>.025f || heroManual();
    if(!manual) {
        float targetY=townBankVisitComplete?148:88;
        dx=constrain(64-px,-HERO_SPEED*dt,HERO_SPEED*dt);
        dy=constrain(targetY-py,-HERO_SPEED*dt,HERO_SPEED*dt);
    }
    float oldX=px,oldY=py;
    px=constrain(px+dx,16.f,112.f);py=constrain(py+dy,84.f,148.f);
    walking=hypotf(px-oldX,py-oldY)>.025f;
    if(walking)direction=facing(px-oldX,py-oldY);
    if(py<=90 && fabsf(px-64)<15 && !townBankVisitComplete) {
        townBankVisitComplete=true;openBank(0,townBankAutomatic);
    } else if(py>=144 && fabsf(px-64)<15)leaveTownBank(now);
}
