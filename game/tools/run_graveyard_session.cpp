// Staged inputs, real firmware loop and framebuffer. Never touches device saves.
#define IDLEATOM_SIMULATOR
#define HOLLOWROAD_TEST_SD_ART
#include "../src/main.cpp"
#include <cassert>
#include <iostream>

int main(int argc,char **argv) {
    if(argc!=4 && argc!=5) {std::cerr<<"Usage: graveyard_session NEW_OUTPUT_DIR SD_SOURCE SEED [AUTO_AFTER_MS=36000]\n";return 2;}
    std::filesystem::path output=argv[1];
    if(std::filesystem::exists(output)) {std::cerr<<"Output must be new.\n";return 2;}
    std::filesystem::create_directories(output/"sd/hollowroad");
    std::filesystem::copy_file(std::filesystem::path(argv[2])/"hollowroad/equipment.pak",
                              output/"sd/hollowroad/equipment.pak");
    sim::runtime.output=output;sim::runtime.nvs=output/"save.nvs";
    SD.root=(output/"sd").string();
    uint32_t autoAfter=argc==5?std::stoul(argv[4]):36000;
    unsigned seed=std::stoul(argv[3]);sim::runtime.rng.seed(seed);setup();
    progress.chunkX=0;progress.chunkY=-4;
    progress.worldTimeMs=DAY_PHASE_DAY_MS+DAY_PHASE_DUSK_MS-15000;
    for(auto &xp:progress.skillXp)xp=xpTable[20];
    progress.hp=maxPlayerHp();progress.nightFlags|=NIGHT_TORCH_OWNED;
    progress.swordTier=2;progress.clothChestTier=1;progress.shieldTier=1;
    progress.apples=6;progress.healthPotions=2;
    preferredSkill=PREFER_ATTACK;progress.style=STYLE_MELEE;
    suggestionUntil=nextActivityReviewAt=gameMillis()+600000;
    insideShop=insideTownBank=insideCave=false;
    resting=seekingShop=seekingBank=seekingCraft=seekingCave=false;
    chopTarget=forageTarget=runestoneTarget=-1;
    px=288;py=344;manualControl=true;cardputerGameVisible=true;
    selectSurfaceWorldMap(0,-4);resetChunkRuntime(gameMillis());updateGraveyard(gameMillis(),true);
    assert(atGraveyardMap() && skillLevel(SKILL_ATTACK)==20 && canWalk(px,py));
    telemetryRecord("capture_setup","\"seed\":%u,\"level\":20,\"staged_start\":true,\"sd_art\":true",seed);
    const uint32_t start=sim::runtime.now,duration=215000;
    const uint32_t initialLives=heroes[activeHero].lives;
    std::ofstream video(output/"frames.rgb",std::ios::binary);
    std::ofstream trace(output/"capture.jsonl");
    std::ofstream textFrames(output/"text-frames.jsonl");
    uint32_t nextFrame=0;int frames=0,maxActive=0,maxEngaged=0;
    bool previousAlive[ENCOUNTER_COUNT]{},previousRising[ENCOUNTER_COUNT]{};
    bool sawRetreat=false,sawDawn=false,earlyEnemy=false;
    int births=0;uint32_t elapsed=0;
    for(;elapsed<duration;elapsed+=33) {
        // Ignore the warning, then walk east and south into the burial field.
        // Use the Cardputer key adapter, not position rewrites.
        hollowRoadSetKeys(false,elapsed>=27000 && elapsed<31000 && py<416,
                          false,elapsed>=23000 && elapsed<27000 && px<352,false,false,false);
        if(elapsed>=autoAfter && manualControl) {
            manualControl=false;
            telemetryRecord("capture_control","\"mode\":\"autonomous\",\"elapsed_ms\":%u",elapsed);
        }
        sim::runtime.now=start+elapsed+33;loop();
        int alive=0,rising=0,engaged=0;
        for(int i=0;i<ENCOUNTER_COUNT;++i) {
            bool a=rats[i].alive,r=graveyardRisingAt[i]!=0;
            alive+=a;rising+=r;engaged+=a&&rats[i].engaged;
            if(a&&!previousAlive[i])++births;
            if(a!=previousAlive[i] || r!=previousRising[i])
                trace<<"{\"event\":\"grave\",\"elapsed_ms\":"<<elapsed<<",\"id\":"<<i
                     <<",\"alive\":"<<a<<",\"rising\":"<<r<<"}\n";
            previousAlive[i]=a;previousRising[i]=r;
        }
        maxActive=std::max(maxActive,alive+rising);maxEngaged=std::max(maxEngaged,engaged);
        if(graveyardKeeperVisible() && dayNightState(progress.worldTimeMs).phase==DAY_PHASE_NIGHT
            && alive+rising)earlyEnemy=true;
        sawRetreat|=!graveyardKeeperVisible();
        sawDawn|=dayNightState(progress.worldTimeMs).phase==DAY_PHASE_DAWN;
        if(elapsed>=nextFrame) {
            nextFrame+=99;++frames;
            textFrames<<"[";
            bool firstText=true;
            for(const auto &command:sim::runtime.lastText) {
                if(!firstText)textFrames<<",";
                firstText=false;
                textFrames<<"{\"x\":"<<command.x<<",\"y\":"<<command.y
                          <<",\"color\":"<<command.color<<",\"text\":\""
                          <<sim::jsonEscape(command.text)<<"\"}";
            }
            textFrames<<"]\n";

            for(int y=0;y<SCREEN_H;++y)for(int x=0;x<SCREEN_W;++x) {
                uint16_t c=sim::swapColor(pixels[y*pixelStride+x]);
                char rgb[]={char((c>>11)*255/31),char(((c>>5)&63)*255/63),char((c&31)*255/31)};
                video.write(rgb,3);
            }
            trace<<"{\"event\":\"frame\",\"frame\":"<<frames-1<<",\"elapsed_ms\":"<<elapsed
                 <<",\"phase\":\""<<dayPhaseName(dayNightState(progress.worldTimeMs).phase)
                 <<"\",\"hp\":"<<int(progress.hp)<<",\"x\":"<<px<<",\"y\":"<<py
                 <<",\"alive\":"<<alive<<",\"rising\":"<<rising<<",\"engaged\":"<<engaged
                 <<",\"keeper_visible\":"<<graveyardKeeperVisible()<<",\"gate_closed\":"<<graveyardGateClosed
                 <<",\"goal\":\""<<telemetryGoal<<"\",\"reason\":\""<<telemetryReason<<"\"}\n";
        }
        if(heroes[activeHero].lives!=initialLives)break;
    }
    while(telemetryQueue.size)telemetryFlush();
    std::ofstream summary(output/"summary.json");
    summary<<"{\"auto_after_ms\":"<<autoAfter<<",\"seed\":"<<seed<<",\"frames\":"<<frames<<",\"frame_interval_ms\":99,\"elapsed_ms\":"<<elapsed
           <<",\"deaths\":"<<(heroes[activeHero].lives!=initialLives)<<",\"final_hp\":"<<int(progress.hp)
           <<",\"max_hp\":"<<int(maxPlayerHp())<<",\"births\":"<<births<<",\"max_active\":"<<maxActive
           <<",\"max_engaged\":"<<maxEngaged<<",\"keeper_retreated\":"<<sawRetreat
           <<",\"dawn_reached\":"<<sawDawn<<",\"enemy_before_keeper_inside\":"<<earlyEnemy<<"}\n";
    std::cout<<"Captured "<<frames<<" frames in "<<output<<"\n";
}
