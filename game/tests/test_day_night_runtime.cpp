#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"

#include <cassert>
#include <filesystem>

int main(int argc, char **argv) {
    sim::runtime.output = argc > 1 ? argv[1] : "/tmp/idleatom-day-night-runtime";
    sim::runtime.nvs = argc > 2 ? argv[2] : "/tmp/idleatom-day-night-runtime.nvs";
    std::filesystem::create_directories(sim::runtime.output);
    SD.root = sim::runtime.output / "sd";
    setup();

    Rat common{};
    assert(enemyRespawnDelay(common, 0) == RAT_RESPAWN_MS);
    assert(enemyRespawnDelay(common, DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS
        + DAY_PHASE_NIGHT_MS / 2) < RAT_RESPAWN_MS);
    Rat boss{};
    boss.isBoss = true;
    assert(enemyRespawnDelay(boss, DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS
        + DAY_PHASE_NIGHT_MS / 2) == BOSS_RESPAWN_MS);
    Rat caveImp{};
    caveImp.isCaveImp = true;
    assert(enemyRespawnDelay(caveImp, DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS
        + DAY_PHASE_NIGHT_MS / 2) == CAVE_IMP_RESPAWN_MS);

    progress.chunkX = progress.chunkY = 0;
    progress.clothChestTier = 1;
    progress.shieldTier = 1;
    progress.hp = maxPlayerHp();
    progress.gold = 100;
    progress.worldTimeMs = DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS - 1;
    progress.nightFlags = 0;
    insideShop = insideCave = false;
    px = WORLD_SPAWN_X;
    py = WORLD_SPAWN_Y;
    float goalX = 0, goalY = 0;
    assert(chooseGoal(goalX, goalY));
    assert(goalX == SHOP_DOOR_X && goalY == SHOP_DOOR_Y);

    uint32_t now = gameMillis();
    insideShop = true;
    px = 64;
    py = 88;
    shopEnteredAt = now - 20000;
    nextTradeAt = 0;
    // Purchases now settle at checkout after a shelf visit.
    manualControl=false;insideTownBank=false;
    shopVisits[runtimeHero]={VISIT_PAY,plannedShopSelection(),now,true};
    updateShop(now, 0, 0, 0);
    assert(torchOwned() && progress.gold == 60);
    assert(ambientLightLevel() == DAYLIGHT_LEVEL);

    insideShop = false;
    progress.nightFlags = 0;
    progress.worldTimeMs = DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS - 1;
    progress.gold = 0;
    progress.logs = 1;
    px = WORLD_SPAWN_X;
    py = WORLD_SPAWN_Y;
    resting = seekingCampfireFuel = false;
    assert(chooseGoal(goalX, goalY));
    assert(goalX == CAMP_SEAT_X && goalY == CAMP_SEAT_Y);
    px = CAMP_SEAT_X;
    py = CAMP_SEAT_Y;
    updateVitals(now);
    assert(progress.logs == 0 && campfireBurning(now));
    assert(ambientLightLevel() >= 150);

    progress.worldTimeMs = DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS + DAY_PHASE_NIGHT_MS / 2;
    progress.apples = APPLE_RESERVE;
    resting = seekingCampfireFuel = false;
    campfireBurnUntil = 0;
    px = WORLD_SPAWN_X;
    py = WORLD_SPAWN_Y;
    assert(chooseGoal(goalX, goalY));
    assert(goalX == SHOP_DOOR_X && goalY == SHOP_DOOR_Y);
    insideShop = true;
    assert(ambientLightLevel() == DAYLIGHT_LEVEL);

    progress.worldTimeMs = DAY_CYCLE_MS + 1234;
    progress.nightFlags = NIGHT_TORCH_OWNED;
    resetProgress();
    assert(progress.worldTimeMs == 1234);
    assert(!torchOwned());

    insideShop = insideCave = false;
    progress.worldTimeMs = DAY_PHASE_DAY_MS + DAY_PHASE_DUSK_MS + DAY_PHASE_NIGHT_MS / 2;
    uint16_t white = 0xffff;
    pixels[HUD_H * pixelStride] = white;
    pixels[0] = white;
    applyAmbientLightToFrame();
    assert(pixels[HUD_H * pixelStride] != white);
    assert(pixels[0] == white);
    progress.nightFlags = NIGHT_TORCH_OWNED;
    assert(ambientLightLevel() >= 160);

    // Warm light is local, and the HUD/menu are composited after world shading.
    frame.fillScreen(0xffff);
    applyAmbientLightToFrame();
    int cameraX=constrain((int)px-SCREEN_W/2,0,WORLD_WIDTH-SCREEN_W);
    int cameraY=constrain((int)py-VIEW_CENTER_Y,0,WORLD_HEIGHT-SCREEN_H);
    auto colorAt=[&](int x,int y) {
        uint16_t raw=pixels[y*pixelStride+x];return (uint16_t)((raw<<8)|(raw>>8));
    };
    uint16_t near=colorAt((int)px+carriedTorchSide()-cameraX,(int)py-24-cameraY);
    uint16_t far=colorAt(0,SCREEN_H-BAR_H-1);
    assert((near>>11)>(far>>11)+10);
    assert(colorAt(0,0)==0xffff);
    auto rng=sim::runtime.rng;
    for(auto &enemy:rats)enemy.alive=false;
    gameClock=sim::runtime.now=10000;
    menu=true;confirmRetire=false;render(10000);
    assert(colorAt(6,37)==0x10c3);
    assert(rng==sim::runtime.rng);
    menu=false;
    puts("PASS: day/night rules, torch purchase, palette lighting falloff, readable UI, render RNG isolation");

    // A lit torch occupies the off hand mechanically, not just in the artwork.
    insideShop=insideCave=false;
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000;
    progress.nightFlags=NIGHT_TORCH_OWNED;progress.shieldTier=2;
    preferredSkill=PREFER_RANGED;progress.style=STYLE_RANGED;
    progress.bowTier=1;progress.arrows=20;
    assert(torchInHand() && combatShieldTier()==0);
    rats[0]={};rats[0].alive=true;rats[0].hp=10;rats[0].x=px+10;rats[0].y=py;
    playerAttackAt=0;spellCast={};
    playerAttack(20000,0);
    assert(progress.arrows==20 && rats[0].hp==10);
    updateTorchHands();
    assert(progress.style==STYLE_MELEE && preferredSkill==PREFER_RANGED);
    assert(actualTrainingSkill()==SKILL_ATTACK);
    uint32_t rangedXp=progress.skillXp[SKILL_RANGED],attackXp=progress.skillXp[SKILL_ATTACK];
    awardDamageXp(2);
    assert(progress.skillXp[SKILL_RANGED]==rangedXp && progress.skillXp[SKILL_ATTACK]>attackXp);
    progress.worldTimeMs=0;updateTorchHands();
    assert(!torchInHand() && combatShieldTier()==2 && progress.style==STYLE_RANGED);
    insideCave=true;updateTorchHands();
    assert(torchInHand() && combatShieldTier()==0 && progress.style==STYLE_MELEE);
    insideCave=false;insideShop=true;updateTorchHands();
    assert(!torchInHand() && combatShieldTier()==2 && progress.style==STYLE_RANGED);
    puts("PASS: torch occupies off hand, blocks shield defence/bow fire, restores daytime bow, trains actual weapon");

    // Rest is visual-only and gives way immediately to movement, danger or casting.
    insideShop=insideCave=false;progress.nightFlags=0;progress.logs=0;
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000;
    px=CAMP_SEAT_X;py=CAMP_SEAT_Y;resting=true;walking=false;spellCast={};
    for(auto &enemy:rats)enemy.alive=false;
    gameClock=sim::runtime.now=30000;campfireBurnUntil=90000;
    assert(calmCampPose(30000));
    rats[0].alive=rats[0].engaged=true;rats[0].x=px+30;rats[0].y=py;
    assert(!calmCampPose(30000));rats[0].alive=false;
    walking=true;assert(!calmCampPose(30000));walking=false;
    spellCast=SpellCastVisual(CAST_MEND,30000);assert(!calmCampPose(30000));spellCast={};
    assert(campfireVisualGlow(82000)>campfireVisualGlow(88000));
    assert(campfireVisualGlow(90000)>0 && campfireVisualGlow(95000)==0);
    assert(!campfireBurning(90000)); // Ember afterglow never extends gameplay fuel.
    uint8_t before[sizeof(progress)];memcpy(before,&progress,sizeof(progress));
    rng=sim::runtime.rng;
    for(int age=0;age<4800;age+=240) {
        gameClock=sim::runtime.now=30000+age;render(gameClock);
    }
    assert(memcmp(before,&progress,sizeof(progress))==0 && rng==sim::runtime.rng);
    puts("PASS: calm rest pose, immediate danger/movement override, visual-only ember decay and RNG isolation");

    auto prepareNight = [&](int8_t chunkX,int8_t chunkY) {
        progress.chunkX=chunkX;progress.chunkY=chunkY;
        selectWorldMap(chunkX,chunkY);navInit(nav);
        insideShop=insideTownBank=insideCave=manualControl=false;
        resting=seekingCampfireFuel=seekingShop=seekingBank=seekingCraft=false;
        challengeDrive.journey=CHALLENGE_IDLE;chopTarget=-1;
        progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS+1000;
        progress.nightFlags=0;progress.logs=0;progress.gold=0;
        progress.clothChestTier=progress.shieldTier=1;
        progress.hp=maxPlayerHp();bankStore.counts[ITEM_LOG]=0;
        campfireBurnUntil=0;gameClock=sim::runtime.now=100000;
        px=WORLD_SPAWN_X;py=WORLD_SPAWN_Y;
    };
    prepareNight(0,0);
    progress.logs=1;progress.gold=100;
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS-1;
    assert(chooseGoal(goalX,goalY));
    assert(goalX==CAMP_SEAT_X && goalY==CAMP_SEAT_Y && !seekingShop);
    progress.logs=0;bankStore.counts[ITEM_LOG]=12;
    assert(chooseGoal(goalX,goalY) && seekingBank && !seekingShop);
    assert(goalX==bankChests[activeBankChest].x && goalY==bankChests[activeBankChest].y+18);

    prepareNight(townBank.chunkX,townBank.chunkY);
    progress.discoveryFlags=MOSSGATE_REACHED|MOSSGATE_INN_WELCOME;
    progress.gold=MOSSGATE_INN_PRICE;progress.logs=12;
    campfireBurnUntil=gameClock+CAMPFIRE_BURN_MS;
    assert(chooseGoal(goalX,goalY) && seekingShop);
    assert(goalX==SHOP_DOOR_X && goalY==SHOP_DOOR_Y);
    progress.gold=MOSSGATE_INN_PRICE-1;seekingShop=false;
    assert(chooseGoal(goalX,goalY) && !seekingShop);
    assert(nearestTownLamp(goalX,goalY,TOWN_LAMP_REST_RADIUS)>=0);
    progress.discoveryFlags=MOSSGATE_REACHED;progress.gold=0;
    assert(chooseGoal(goalX,goalY) && seekingShop);
    assert(goalX==SHOP_DOOR_X && goalY==SHOP_DOOR_Y);

    // A completed shopper must leave for better shelter, but not abandon checkout.
    prepareNight(0,0);
    progress.logs=1;enterShop(gameClock);
    updateShop(gameClock,0,0,0);
    assert(insideShop && shopVisits[runtimeHero].phase==VISIT_COUNTER);
    px=64;py=114;shopVisits[runtimeHero]={VISIT_EXIT};
    updateShop(gameClock,0,0,0);
    assert(!insideShop);
    assert(chooseGoal(goalX,goalY) && goalX==CAMP_SEAT_X && goalY==CAMP_SEAT_Y);
    px=goalX;py=goalY;updateVitals(gameClock);
    assert(progress.logs==0 && campfireBurning(gameClock));
    gameClock+=CAMPFIRE_BURN_MS;
    assert(chooseGoal(goalX,goalY) && seekingShop);
    enterShop(gameClock);px=64;py=114;shopVisits[runtimeHero]={VISIT_EXIT};
    updateShop(gameClock,0,0,0);
    assert(insideShop);
    bankStore.counts[ITEM_LOG]=1;
    updateShop(gameClock,0,0,0);
    assert(!insideShop);

    prepareNight(townBank.chunkX,townBank.chunkY);
    progress.discoveryFlags=MOSSGATE_REACHED|MOSSGATE_INN_WELCOME;
    enterShop(gameClock);px=64;py=114;shopEnteredAt=gameClock-20000;
    updateShop(gameClock,0,0,0);
    assert(!insideShop);
    assert(chooseGoal(goalX,goalY) && !seekingShop);
    assert(nearestTownLamp(goalX,goalY,TOWN_LAMP_REST_RADIUS)>=0);
    puts("PASS: inn before fire, fire before shopping, and imp shelter only without a fire or lamp");
}
