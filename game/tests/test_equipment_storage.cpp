#define IDLEATOM_SIMULATOR
#define HOLLOWROAD_TEST_SD_ART
#include "../src/main.cpp"
#include <cassert>
int main(){
    char dir[]="/tmp/hr-sd-art-XXXXXX";assert(mkdtemp(dir));SD.root=dir;
    auto destination=std::filesystem::path(dir)/"hollowroad/equipment.pak";
    const auto original=std::filesystem::path(__FILE__).parent_path().parent_path()/"sdcard/hollowroad/equipment.pak";
    assert(!openEquipmentPack() && equipmentArtFault);
    assert(!strcmp(equipmentArtReason,"pack not found"));
    std::filesystem::create_directories(destination.parent_path());std::filesystem::copy_file(original,destination);
    sim::runtime.now=4000;assert(openEquipmentPack() && !equipmentArtFault);
    equipmentPack.close();SD.failRead=true;
    assert(!openEquipmentPack());assert(!strcmp(equipmentArtReason,"open error"));
    SD.failRead=false;sim::runtime.now+=4000;assert(openEquipmentPack());
    const auto id=ASSET_EQUIP_TINLEAF_DIRK;assert(!spriteInfo[id].pixels);
    assert(spritePixels(id));auto misses=equipmentCache.misses;
    for(int i=0;i<100;++i)assert(spritePixels(id));assert(equipmentCache.misses==misses);
    // Every streamed sprite matches its checked payload and all resident sprites work.
    for(int i=0;i<ASSET_COUNT;++i)assert(spritePixels(i));
    assert(!spritePixels(0xffff));
    equipmentPack.close();
    {std::fstream file(destination,std::ios::binary|std::ios::in|std::ios::out);file.seekp(8);file.put(0);file.put(0);file.put(0);file.put(0);}
    assert(!openEquipmentPack());assert(!strcmp(equipmentArtReason,"wrong pack"));
    std::filesystem::copy_file(original,destination,std::filesystem::copy_options::overwrite_existing);
    sim::runtime.now+=4000;assert(openEquipmentPack());equipmentPack.close();
    {std::fstream file(destination,std::ios::binary|std::ios::in|std::ios::out);file.seekp(spriteInfo[id].offset);file.put(0xff);}
    assert(openEquipmentPack());assert(!spritePixels(id) && equipmentArtFault);assert(!strcmp(equipmentArtReason,"corrupt sprite"));
    // Reinsert/recover after backoff; header identity and each payload are checked.
    std::filesystem::copy_file(original,destination,std::filesystem::copy_options::overwrite_existing);
    sim::runtime.now+=4000;assert(spritePixels(id) && !equipmentArtFault);
    equipmentPack.close();std::filesystem::resize_file(destination,16);assert(!openEquipmentPack());assert(!strcmp(equipmentArtReason,"wrong size"));
    puts("PASS: SD pack, cached hits, all sprites, wrong/truncated/corrupt pack and recovery");
}
