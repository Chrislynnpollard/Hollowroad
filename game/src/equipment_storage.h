#pragma once
#include "equipment_cache.h"
#ifdef HOLLOWROAD_SD_ART
// One handle shared by all sprite reads; chunk saves use separate handles.
static EquipmentCache<> equipmentCache;
static File equipmentPack;
static bool equipmentArtFault = false;
static uint32_t equipmentRetryAt=0;
static const char *equipmentArtReason="unavailable";
static uint32_t equipmentFaultLoggedAt=0;
static bool equipmentFaultLogged=false,equipmentRecoveryPending=false;
static void failEquipmentArt(const char *reason,uint32_t actual=0,uint32_t expected=0) {
    uint32_t now=millis();
    if(!equipmentFaultLogged || strcmp(equipmentArtReason,reason) || now-equipmentFaultLoggedAt>=60000) {
        Serial.printf("SD_ART fault=%s actual=%lu expected=%lu\n",reason,(unsigned long)actual,(unsigned long)expected);
        equipmentFaultLoggedAt=now;equipmentFaultLogged=true;
    }
    equipmentArtReason=reason;equipmentArtFault=true;equipmentRecoveryPending=true;
    equipmentPack.close();equipmentRetryAt=now+3000;
}

static uint32_t equipmentPackEpoch = 0;
static uint32_t artU32(const uint8_t *p) { return p[0]|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24; }
bool openEquipmentPack() {
    if(equipmentPack)return true;
    uint32_t now=millis();
    if(equipmentArtFault && int32_t(now-equipmentRetryAt)<0)return false;
    equipmentRetryAt=now+3000;
    equipmentPack=SD.open("/hollowroad/equipment.pak",FILE_READ);
    uint8_t header[16];
    if(!equipmentPack){failEquipmentArt(SD.exists("/hollowroad/equipment.pak")?"open error":"pack not found");return false;}
    if(equipmentPack.size()!=EQUIPMENT_PACK_BYTES) {
        failEquipmentArt("wrong size",equipmentPack.size(),EQUIPMENT_PACK_BYTES);return false;
    }
    if(equipmentPack.read(header,sizeof(header))!=sizeof(header)) {failEquipmentArt("read error");return false;}
    if(memcmp(header,"HRAR",4) || artU32(header+4)!=1 || artU32(header+12)!=EQUIPMENT_PACK_BYTES-16) {
        failEquipmentArt("bad header");return false;
    }
    if(artU32(header+8)!=EQUIPMENT_PACK_SIGNATURE) {
        failEquipmentArt("wrong pack",artU32(header+8),EQUIPMENT_PACK_SIGNATURE);return false;
    }
    equipmentCache.clear(); ++equipmentPackEpoch;
    equipmentArtFault=false;
    return true;
}
const uint8_t *spritePixels(uint16_t asset) {
    if(asset>=ASSET_COUNT)return nullptr;
    const auto &sprite=spriteInfo[asset];
    if(sprite.pixels)return sprite.pixels;
    if(!openEquipmentPack())return nullptr;
    bool readFailed=false;
    const uint8_t *data=equipmentCache.get(asset,size_t(sprite.width)*sprite.height,sprite.offset,sprite.checksum,
        [&readFailed](uint32_t offset,uint8_t *out,size_t size) {
            readFailed=!(equipmentPack.seek(offset) && equipmentPack.read(out,size)==size);
            return !readFailed;
        });
    if(!data)failEquipmentArt(readFailed?"read error":"corrupt sprite",asset,sprite.checksum);
    if(data && equipmentRecoveryPending) {
        Serial.printf("SD_ART recovered bytes=%lu signature=%lu\n",(unsigned long)EQUIPMENT_PACK_BYTES,(unsigned long)EQUIPMENT_PACK_SIGNATURE);
        equipmentRecoveryPending=false;
    }
    return data;
}
#else
const uint8_t *spritePixels(uint16_t asset) { return asset<ASSET_COUNT?spriteInfo[asset].pixels:nullptr; }
#endif
