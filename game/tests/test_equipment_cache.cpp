#include "../src/equipment_cache.h"
#include <cassert>
int main(){EquipmentCache<2,4> c;int reads=0;uint32_t hash=2166136261u;for(int i=0;i<4;++i)hash=(hash^3)*16777619u;
auto reader=[&](uint32_t,uint8_t*p,size_t n){++reads;memset(p,3,n);return true;};
assert(c.get(1,4,0,hash,reader));assert(c.get(1,4,0,hash,reader)&&reads==1);
assert(c.get(2,4,0,hash,reader));assert(c.get(1,4,0,hash,reader));assert(c.get(3,4,0,hash,reader));
assert(c.get(2,4,0,hash,reader)&&reads==4);assert(!c.get(4,5,0,hash,reader));
assert(!c.get(5,4,0,hash+1,reader));assert(!c.get(6,4,0,hash,[](uint32_t,uint8_t*,size_t){return false;}));
c.clear();assert(c.get(1,4,0,hash,reader));}
