#define IDLEATOM_SIMULATOR
#include "../src/main.cpp"
#include <cassert>
int main(){
    char dir[]="/tmp/hr-save-integrity-XXXXXX";assert(mkdtemp(dir));
    sim::runtime.output=dir;sim::runtime.nvs=std::filesystem::path(dir)/"save.bin";
    SD.root=std::filesystem::path(dir)/"sd";setup();
    static_assert(sizeof(HeroBankRecord)<=1984 && sizeof(HeroRecord)<=1984);
    runtimeHero=activeHero=0;
    for(int h=0;h<HERO_COUNT;++h){
        for(int i=0;i<ITEM_TYPE_COUNT;++i){heroBanks[h].counts[i]=h*1000+i;heroes[h].packed[i]=i+h;}
        heroBanks[h].saleCredit=10+h;
    }
    restoreHeroBank(0);memcpy(packedEquipment,heroes[0].packed,sizeof(packedEquipment));
    assert(saveHeroRoster() && saveHeroBanks());
    for(auto &bank:heroBanks)bank={};assert(loadHeroBanks());
    for(int h=0;h<HERO_COUNT;++h){for(int i=0;i<ITEM_TYPE_COUNT;++i)assert(heroBanks[h].counts[i]==h*1000+i);assert(heroBanks[h].saleCredit==10+h);}
    assert(loadHeroRoster());for(int h=0;h<HERO_COUNT;++h)for(int i=0;i<ITEM_TYPE_COUNT;++i)assert(heroes[h].packed[i]==i+h);
    // Half-written future bank generation must leave the committed snapshot usable.
    BankCommit commit;assert(readBankCommit(commit));
    HeroBankRecord partial;partial.generation=commit.generation+1;partial.bank.counts[123]=900;
    partial.checksum=bankChecksum(&partial.bank,sizeof(partial.bank));
    assert(storage.putBytes(bankSlotKey(0,partial.generation&1),&partial,sizeof(partial))==sizeof(partial));
    assert(loadHeroBanks() && heroBanks[0].counts[123]==123);
    // Corruption, schema mismatch and truncated records fail closed.
    const char *key=bankSlotKey(2,commit.generation&1);HeroBankRecord corrupt;
    assert(storage.getBytes(key,&corrupt,sizeof(corrupt))==sizeof(corrupt));auto saved=corrupt;
    corrupt.bank.counts[123]^=1;storage.putBytes(key,&corrupt,sizeof(corrupt));assert(!loadHeroBanks());
    for(auto &bank:heroBanks)for(auto value:bank.counts)assert(!value);
    corrupt=saved;--corrupt.itemCount;storage.putBytes(key,&corrupt,sizeof(corrupt));assert(!loadHeroBanks());
    storage.putBytes(key,&saved,sizeof(saved)-1);assert(!loadHeroBanks());
    storage.putBytes(key,&saved,sizeof(saved));assert(loadHeroBanks());
    HeroRosterHeader header;assert(validCurrentRoster(header));--header.version;header.checksum=checksumRosterHeader(header);
    storage.putBytes("roster",&header,sizeof(header));assert(!validCurrentRoster(header) && !loadHeroRoster());
    SaveBlob blob={SAVE_MAGIC,uint16_t(SAVE_VERSION-1),progress};storage.putBytes("save",&blob,sizeof(blob));assert(!loadProgress());
    blob.version=SAVE_VERSION;storage.putBytes("save",&blob,sizeof(blob)-1);assert(!loadProgress());
    // All 142 death-loot columns and the checksum survive disk round trips.
    for(auto &site:deathLootSites)site={};deathLootSites[0].active=true;
    for(int i=0;i<ITEM_TYPE_COUNT;++i)deathLootSites[0].counts[i]=i+1;
    saveDeathLootSites();for(auto &site:deathLootSites)site={};loadDeathLootSites();
    for(int i=0;i<ITEM_TYPE_COUNT;++i)assert(deathLootSites[0].counts[i]==i+1);
#ifdef CARDPUTER_HOLLOWROAD
    DeathLootDiskState loot;loot.checksum=checksumDeathLoot(loot);const char *path="/hollowroad/test-loot.bin";
    auto write=[&](){auto file=SD.open(path,FILE_WRITE);assert(file);file.write((uint8_t*)&loot,sizeof(loot));};
    write();DeathLootDiskState loaded;assert(loadDeathLootFile(path,loaded));
    --loot.version;write();assert(!loadDeathLootFile(path,loaded));++loot.version;loot.checksum^=1;write();assert(!loadDeathLootFile(path,loaded));
#endif
    printf("PASS: current saves, partial-write recovery and incompatible/corrupt record rejection (hero %zu, bank %zu bytes)\n",sizeof(HeroRecord),sizeof(HeroBankRecord));
}
