#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>

int main(int argc,char **argv) {
    char dir[]="/tmp/hr-actions-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.nvs";SD.root=dir;setup();
    insideShop=insideTownBank=insideCave=false;
    sim::runtime.now=1000;
    auto rng=sim::runtime.rng;
    beginGatherVisual(GATHER_MINE,-1,120,65,20000);
    assert(actionEffects[0].kind==ACTION_RUNES && actionEffects[0].started==1000);
    sim::runtime.now=1100;
    beginGatherVisual(GATHER_MINE,-1,120,65,22000);
    assert(actionEffects[0].started==1000); // Fast ticks cannot restart the effect.
    assert(visibleActionEffect(actionEffects[0],1500));
    assert(!visibleActionEffect(actionEffects[0],1620));
    ++progress.chunkX;assert(!visibleActionEffect(actionEffects[0],1100));--progress.chunkX;
    insideCave=true;assert(!visibleActionEffect(actionEffects[0],1100));insideCave=false;
    ++actionEffects[0].hero;assert(!visibleActionEffect(actionEffects[0],1100));--actionEffects[0].hero;
    ActionEffect wrap;wrap.kind=ACTION_HIT;wrap.started=UINT32_MAX-100;
    assert(actionEffectActive(wrap,50));assert(!actionEffectActive(wrap,600));
    for(int kind=ACTION_CHIPS;kind<=ACTION_DEFEAT;++kind) {
        clearGatherVisuals();sim::runtime.now=1000;
        beginActionEffect((ActionEffectKind)kind,120,65);
        uint64_t previous=0;
        for(int phase=0;phase<3;++phase) {
            frame.fillRect(0,0,SCREEN_W,SCREEN_H,0x21a6);
            drawActionEffects(1120+phase*180,0,0);
            uint64_t hash=1469598103934665603ULL;
            for(size_t i=0;i<frame.bufferLength();++i) hash=(hash^((uint8_t*)frame.getBuffer())[i])*1099511628211ULL;
            if(phase) assert(hash!=previous);previous=hash;
            if(argc>1) {
                std::filesystem::create_directories(argv[1]);
                std::ofstream out(std::filesystem::path(argv[1])/(std::to_string(kind)+"_"+std::to_string(phase)+".rgb565"),std::ios::binary);
                out.write((char*)frame.getBuffer(),frame.bufferLength());
            }
        }
    }
    assert(sim::runtime.rng==rng);
    clearGatherVisuals();for(auto &effect:actionEffects)assert(!actionEffectActive(effect,1100));
    puts("PASS: real-time effects, accelerated repeat suppression, scene/hero isolation, clock wrap, clear and RNG preservation.");
}
