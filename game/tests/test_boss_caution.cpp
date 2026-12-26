#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
int main(){
 char dir[]="/tmp/hr-boss-XXXXXX";assert(mkdtemp(dir));SD.root=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.nvs";setup();
 sim::runtime.now=gameClock=50000;insideShop=insideTownBank=insideCave=false;manualControl=false;
 progress.style=STYLE_MELEE;progress.hp=maxPlayerHp();preferredSkill=PREFER_ATTACK;
 resting=seekingShop=seekingBank=seekingCraft=seekingCave=false;chopTarget=-1;challengeDrive.journey=CHALLENGE_IDLE;
 px=403;py=260;for(auto &r:rats)r={};
 Rat &boss=rats[0];boss.alive=boss.isBoss=true;boss.level=10;boss.hp=50;boss.x=px+10;boss.y=py;
 assert(!preparedForBoss(boss) && nearestRatInRange()<0);
 progress.learnedSpells=SPELL_FIREBLAST;progress.emberDust=4;spellCast={};spellRuntime={};
 updateSpells(gameClock);assert(spellCast.kind!=CAST_FIRE && !boss.engaged);
 boss.engaged=true;assert(unpreparedBossThreat() && combatRetreatNeeded());assert(nearestRatInRange()==0);
 float gx,gy;assert(chooseGoal(gx,gy));assert(!strcmp(telemetryReason,"unprepared_boss_retreat"));
 assert(gx==SHOP_DOOR_X && gy==SHOP_DOOR_Y);
 // Full health does not cancel the retreat while the overpowering boss remains nearby.
 resting=seekingShop=false;updateHero(.033f,0,0);assert(resting && seekingShop);
 // Manual play can deliberately pick a boss fight.
 boss.engaged=false;manualControl=true;resting=seekingShop=false;assert(nearestRatInRange()==0);
 manualControl=false;progress.skillXp[SKILL_ATTACK]=xpTable[10];progress.skillXp[SKILL_DEFENCE]=xpTable[10];
 assert(preparedForBoss(boss) && nearestRatInRange()==0);
 boss.engaged=true;assert(!combatRetreatNeeded());
 // Normal wildlife remains eligible, regardless of this boss-specific caution.
 progress.skillXp[SKILL_ATTACK]=progress.skillXp[SKILL_DEFENCE]=0;boss.isBoss=false;boss.engaged=false;
 assert(preparedForBoss(boss) && nearestRatInRange()==0);
 puts("PASS: boss caution, spell pull prevention, early retreat, self-defense, manual and prepared heroes");
}
