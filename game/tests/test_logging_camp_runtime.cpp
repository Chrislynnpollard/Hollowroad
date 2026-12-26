#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <assert.h>

static void screenshot(const char *name) {
    render(gameMillis());
    std::filesystem::copy_file(sim::runtime.output/"screen.rgb565", sim::runtime.output/(std::string(name)+".rgb565"),
                               std::filesystem::copy_options::overwrite_existing);
    std::filesystem::copy_file(sim::runtime.output/"screen-text.json", sim::runtime.output/(std::string(name)+"-text.json"),
                               std::filesystem::copy_options::overwrite_existing);
}

int main(int argc, char **argv) {
    assert(argc >= 3);
    sim::runtime.output=argv[1]; sim::runtime.nvs=argv[2];
    std::filesystem::create_directories(sim::runtime.output);
    setup();
    bool seeded=argc>3 && strncmp(argv[3],"seed=",5)==0;
    if (seeded) randomSeed(strtoul(argv[3]+5,nullptr,10));
    if (argc>3 && strcmp(argv[3],"generation")==0) {
        assert(hasForemanAxe());
        assert(clearCharacterPreferences()); accountProgress={}; loadAccountProgress();
        assert(hasForemanAxe()); storage.putUInt("generation",0); return 0;
    }
    if (argc>3 && strcmp(argv[3],"legacy")==0) {
        // Recreate the previous v12 Deadfall reward, before an account blob existed.
        assert(clearCharacterPreferences());
        storage.remove("account"); accountProgress={};
        progress.chunkX=0; progress.chunkY=-1; progress.discoveryFlags=7; progress.axeTier=1;
        px=loggingCamp.approachX; py=loggingCamp.approachY;
        bankStore.counts[ITEM_LOG]=6; bankStore.counts[ITEM_HEALTH_POTION]=2;
        bankStore.counts[ITEM_CLOTH_CHEST_1]=1;
        saveProgress(gameMillis()); saveBank(); storage.putUInt("generation",CHARACTER_GENERATION);
        return 0;
    }
    if (argc>3 && strcmp(argv[3],"reborn")==0) {
        assert(hasForemanAxe() && progress.axeTier==2 && progress.discoveryFlags==0);
        assert(progress.chunkX==0 && progress.chunkY==0);
        progress.chunkX=0; progress.chunkY=-1; selectWorldMap(0,-1); resetChunkRuntime(gameMillis());
        assert(rats[loggingCamp.encounter].alive && rats[loggingCamp.encounter].isCampWarden);
        assert(!claimLoggingCamp(gameMillis()));
        return 0;
    }
    if (argc>3 && !seeded) {
        assert(progress.chunkX==0 && progress.chunkY==-1);
        assert(progress.discoveryFlags==7 && progress.axeTier==2);
        assert(bankStore.counts[ITEM_LOG]==6 && bankStore.counts[ITEM_HEALTH_POTION]==2);
        assert(bankStore.counts[ITEM_CLOTH_CHEST_1]==1);
        assert(!rats[loggingCamp.encounter].alive);
        uint32_t gold=progress.gold;
        px=loggingCamp.approachX; py=loggingCamp.approachY;
        assert(!claimLoggingCamp(gameMillis()));
        assert(progress.gold==gold);
        assert(hasForemanAxe());
        handlePlayerDeath(gameMillis());
        assert(progress.axeTier==2 && progress.discoveryFlags==7 && progress.skillXp[0]==0);
        assert(bankStore.counts[ITEM_LOG]==0);
        return 0;
    }
    assert(!rats[0].isCampWarden);
    progress.chunkX=0; progress.chunkY=-1;
    selectWorldMap(0,-1); navInit(nav); resetChunkRuntime(gameMillis());
    auto &warden=rats[loggingCamp.encounter];
    assert(warden.isCampWarden && warden.alive && warden.level==6 && warden.isHumanoid && !warden.isBoss);
    assert(strcmp(enemyKind(warden),"briar_jack")==0);
    assert(canWalk(loggingCamp.approachX,loggingCamp.approachY));
    px=loggingCamp.approachX; py=loggingCamp.approachY;
    updateLoggingCamp(gameMillis());
    assert(progress.discoveryFlags==DEADFALL_FOUND);
    assert(!claimLoggingCamp(gameMillis()));
    assert(bankStore.counts[ITEM_LOG]==0);

    for (int skill=0;skill<SKILL_COUNT;skill++) progress.skillXp[skill]=xpTable[5];
    progress.hp=maxPlayerHp(); progress.style=STYLE_MELEE; preferredSkill=PREFER_ATTACK;
    progress.swordTier=2; progress.shieldTier=1; progress.clothChestTier=progress.clothPantsTier=1;
    progress.healthPotions=1;
    progress.apples=3; progress.gold=progress.saleCredit=0;
    challengeDrive.journey=CHALLENGE_IDLE;
    nextShopVisitAt=nextBankVisitAt=gameMillis()+10000000;
    for (int i=0;i<ENEMY_COUNT;i++) if (i!=loggingCamp.encounter) {
        rats[i].alive=false; rats[i].respawnAt=gameMillis()+10000000;
    }
    px=384; py=492; progress.discoveryFlags=0;
    updateLoggingCamp(gameMillis()); screenshot("guarded");
    // Walk to the sign, then fight and recover the cache without manual input.
    progress.discoveryFlags=0;
    px=360; py=512;
    float x,y;
    progress.hp=1; assert(!chooseLoggingCampGoal(x,y)); progress.hp=maxPlayerHp();
    challengeDrive.journey=CHALLENGE_RETURN_HOME;
    assert(!chooseLoggingCampGoal(x,y)); challengeDrive.journey=CHALLENGE_IDLE;
    for (int frame=0;frame<20000 && !(progress.discoveryFlags&DEADFALL_CLAIMED);frame++) {
        sim::runtime.now+=33;
        loop();
    }
    if (!(progress.discoveryFlags&DEADFALL_CLAIMED))
        fprintf(stderr,"Deadfall stalled: flags %lu hp %u at %.1f,%.1f goal %s/%s warden %u/%u\n",
                (unsigned long)progress.discoveryFlags,progress.hp,px,py,telemetryGoal,telemetryReason,warden.alive,warden.hp);
    assert(progress.discoveryFlags==7 && !warden.alive);
    assert(progress.axeTier==2 && progress.gold>=60);
    assert(bankStore.counts[ITEM_LOG]==6 && bankStore.counts[ITEM_HEALTH_POTION]==2);
    assert(bankStore.counts[ITEM_CLOTH_CHEST_1]==1);
    assert(!claimLoggingCamp(gameMillis()));
    screenshot("recovered");
    // A full pack still recovers the reward into the shared bank, without
    // discarding food or overflowing inventory. Restore the pre-claim fixture.
    progress.discoveryFlags=DEADFALL_FOUND|DEADFALL_CLEARED;
    bankStore.counts[ITEM_LOG]=bankStore.counts[ITEM_HEALTH_POTION]=bankStore.counts[ITEM_CLOTH_CHEST_1]=0;
    progress.apples=INVENTORY_SLOT_COUNT; progress.healthPotions=progress.strengthPotions=0;
    progress.gold=0;
    px=loggingCamp.approachX; py=loggingCamp.approachY;
    assert(claimLoggingCamp(gameMillis()));
    assert(progress.apples==INVENTORY_SLOT_COUNT && inventorySlotsUsed()==INVENTORY_SLOT_COUNT);
    assert(bankStore.counts[ITEM_LOG]==6 && bankStore.counts[ITEM_HEALTH_POTION]==2);
    assert(bankStore.counts[ITEM_CLOTH_CHEST_1]==1);
    updateRats(gameMillis()+BOSS_RESPAWN_MS,0);
    assert(!warden.alive);
    // Cache eviction cannot resurrect a completed encounter.
    memset(chunkRuntimeCache,0,sizeof(chunkRuntimeCache)); resetChunkRuntime(gameMillis());
    assert(!rats[loggingCamp.encounter].alive);
    saveProgress(gameMillis());
    resetProgress(); assert(progress.discoveryFlags==0 && progress.axeTier==2);
    puts("PASS: Deadfall approach, autonomous combat/recovery, safe priorities, rewards, and no repeat claims.");
}
