#pragma once

// Presentation-only residents: no collision, combat targets, save slots or RNG.
enum SettlementRoom : uint8_t { NPC_OUTDOORS, NPC_SHOP, NPC_BANK, NPC_OTHER_SHOP };
struct SettlementNpc {
    int8_t chunkX,chunkY;
    SettlementRoom room;
    uint16_t x,y;
    uint8_t appearance;
    const char *name,*role,*lines[2];
};
static const SettlementNpc settlementNpcs[]={
    {0,0,NPC_OUTDOORS,360,320,0,"Edda","woodworker",{"Dry the logs before shaping them.","The workshop keeps the rain off."}},
    {0,0,NPC_OUTDOORS,248,336,1,"Pip","courier",{"Oldwood is up the north road.","I count bridges, not miles."}},
    {0,0,NPC_OUTDOORS,300,404,2,"Nell","gatherer",{"I leave the small shoots to grow.","A full pack makes a long walk."}},
    {0,-1,NPC_OUTDOORS,280,336,0,"Orin","woodcutter",{"Oldwood Inn has a warm hearth.","Oak makes a sturdy handle."}},
    {1,0,NPC_OUTDOORS,280,336,1,"Wren","bridge keeper",{"Keep to the boards at the crossing.","The inn is just off the road."}},
    {0,1,NPC_OUTDOORS,248,616,2,"Ada","smallholder",{"The cottage finally has a dry roof.","I trade after the morning chores."}},
    {1,1,NPC_OUTDOORS,344,328,0,"Dain","stoneworker",{"There is a bench by the workshop.","Measure twice. Carry stone once."}},
    {-3,2,NPC_OUTDOORS,344,328,2,"Bram","repairer",{"Quarry tools need patient hands.","The mine is no place to rush."}},
    {1,-3,NPC_OUTDOORS,280,336,1,"Tess","farmhand",{"Mossgate is the next stop east.","The fields keep us all busy."}},
    {2,-3,NPC_OUTDOORS,280,336,0,"Mina","baker",{"The inn gets my first warm loaves.","A town wakes one oven at a time."}},
    {2,-3,NPC_OUTDOORS,336,344,1,"Jory","porter",{"Bank your spare things before travel.","I know every heavy crate in town."}},
    {2,-3,NPC_OUTDOORS,304,400,2,"Sera","herbalist",{"I buy no plant I cannot name.","A quiet square is good for business."}},
    {2,-3,NPC_OUTDOORS,264,416,0,"Hale","carter",{"My cart needs more work than my boots.","The farms lie west of Mossgate."}},
    {2,-3,NPC_OUTDOORS,408,448,1,"Iona","traveller",{"I came for supper and stayed to rest.","There is comfort in a lit window."}},
    {2,-3,NPC_OUTDOORS,456,336,2,"Fenn","lamplighter",{"I check every lantern before dusk.","Even a little light helps a road."}},
    {0,0,NPC_SHOP,30,90,0,"Moss","shop assistant",{"The merchant keeps the prices.","I sort the stock. Mostly."}},
    {0,0,NPC_SHOP,98,100,1,"Lark","customer",{"I came for an axe, then saw the bows.","A shopping list saves gold."}},
    {0,-1,NPC_SHOP,30,90,2,"Hett","inn helper",{"Supper and rest are at the counter.","Orin always brings mud inside."}},
    {0,-1,NPC_SHOP,98,100,0,"Tobin","woodcutter",{"A warm room after a long shift.","Tomorrow I will try the oak trees."}},
    {1,0,NPC_SHOP,30,90,1,"Anwen","inn helper",{"The counter handles supper and beds.","Wet boots belong by the hearth."}},
    {1,0,NPC_SHOP,98,100,2,"Reed","traveller",{"The boards were slick this morning.","I will cross again in daylight."}},
    {2,-3,NPC_SHOP,26,82,0,"Una","inn helper",{"Ask at the counter for supper.","Mina brings the bread each morning."}},
    {2,-3,NPC_SHOP,102,94,1,"Ellis","merchant",{"Good roads bring good company.","I leave my spare coin at the bank."}},
    {2,-3,NPC_SHOP,26,110,2,"Cora","traveller",{"My boots can rest for one evening.","Mossgate feels a long way from home."}},
    {2,-3,NPC_BANK,26,98,1,"Len","bank clerk",{"The teller handles your deposits.","Keep your travelling pack light."}},
    {2,-3,NPC_BANK,102,120,0,"Bryn","customer",{"Just putting a few things away.","Better here than dropped on a road."}},
    {0,0,NPC_OTHER_SHOP,30,90,2,"Shop hand","assistant",{"The counter handles all purchases.","There is always stock to sort."}},
    {0,0,NPC_OTHER_SHOP,98,100,1,"Wayfarer","customer",{"Only buying what I can carry.","The road will still be there later."}},
};
constexpr size_t SETTLEMENT_NPC_COUNT=sizeof(settlementNpcs)/sizeof(settlementNpcs[0]);
static uint8_t settlementDialogueLine[SETTLEMENT_NPC_COUNT]{};
static uint32_t settlementChatterAt[HERO_COUNT]{};
static uint32_t settlementDialogueVersion=0;

bool settlementNpcVisible(size_t index) {
    const auto &n=settlementNpcs[index];
    if(insideCave)return false;
    if(n.room==NPC_OTHER_SHOP)
        return insideShop && !atInnChunk() && (progress.chunkX!=0 || progress.chunkY!=0);
    if(n.chunkX!=progress.chunkX || n.chunkY!=progress.chunkY)return false;
    if(n.room==NPC_BANK)return insideTownBank;
    if(n.room==NPC_SHOP)return insideShop;
    return !insideShop && !insideTownBank;
}
int nearestSettlementNpc() {
    int found=-1;float best=23;
    for(size_t i=0;i<SETTLEMENT_NPC_COUNT;++i)if(settlementNpcVisible(i)) {
        float d=hypotf(px-settlementNpcs[i].x,py-settlementNpcs[i].y);
        if(d<best){best=d;found=i;}
    }
    return found;
}
bool talkToSettlementNpc() {
    int i=nearestSettlementNpc();if(i<0)return false;
    const auto &n=settlementNpcs[i];
    tellf("%s (%s)\n%s",n.name,n.role,n.lines[settlementDialogueLine[i]++%2]);
    // Allow reading at accelerated simulation speeds as well as normal play.
    messageUntil=gameMillis()+4000u*testSpeed;
    settlementDialogueVersion=messageVersion;
    settlementChatterAt[activeHero]=millis()+45000;
    hasRendered=false;
    return true;
}
const char *settlementTalkPrompt() {
    int i=nearestSettlementNpc();if(i<0)return nullptr;
    static char label[40];snprintf(label,sizeof(label),"Enter/E: talk to %.20s",settlementNpcs[i].name);
    return label;
}


void updateSettlementChatter(uint32_t wallNow) {
    if(runtimeHero!=activeHero || !heroes[activeHero].alive || !progress.hp
        || menu || inventoryOpen || skillsOpen || bankOpen || insideCave
        || interactionPanel!=InteractionPanel::NONE || manualInnRest
        || !timeReached(gameMillis(),messageUntil)
        || !timeReached(wallNow,settlementChatterAt[activeHero]))return;
    for(const auto &enemy:rats)if(enemy.alive && enemy.engaged)return;
    if(nearestSettlementNpc()>=0)talkToSettlementNpc();
}
