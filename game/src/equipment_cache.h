#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// Fixed storage, no heap allocations or per-pixel I/O. A returned pointer is
// valid until the next cache lookup; callers consume a whole sprite at once.
template<size_t Slots = 32, size_t MaxBytes = 1024>
class EquipmentCache {
    struct Entry { uint16_t asset = 0; uint32_t age = 0; uint8_t bytes[MaxBytes]{}; };
    Entry entries[Slots]{};
    uint32_t clock = 0;
public:
    uint32_t hits = 0, misses = 0;
    void clear() { for (auto &e: entries) { e.asset=0; e.age=0; } clock=hits=misses=0; }
    template<class Reader>
    const uint8_t *get(uint16_t asset, size_t size, uint32_t offset, uint32_t checksum, Reader read) {
        if (asset==0xffff || !size || size > MaxBytes) return nullptr;
        if (++clock == 0) { for(auto &e:entries)e.age=0; clock=1; }
        Entry *victim=&entries[0];
        for(auto &e:entries) {
            if(e.asset==uint32_t(asset)+1) { e.age=clock; ++hits; return e.bytes; }
            if(e.asset==0 || (victim->asset!=0 && e.age<victim->age))victim=&e;
        }
        ++misses;
        victim->asset=0;
        if(!read(offset,victim->bytes,size))return nullptr;
        uint32_t hash=2166136261u;
        for(size_t i=0;i<size;++i) {
            if(victim->bytes[i]>=64)return nullptr;
            hash=(hash^victim->bytes[i])*16777619u;
        }
        if(hash!=checksum)return nullptr;
        victim->asset=asset+1; victim->age=clock;
        return victim->bytes;
    }
};
