#pragma once

// Shared firmware/simulator runtime. Materials live in a capped character pouch.
constexpr uint16_t MEND_LESSON_PRICE = gameRules::MEND_LESSON_PRICE, FIRE_LESSON_PRICE = gameRules::FIRE_LESSON_PRICE;
constexpr uint16_t BALM_PRICE = gameRules::BALM_PRICE, EMBER_PRICE = gameRules::EMBER_PRICE;
constexpr uint16_t SPELL_STOCK_TARGET = gameRules::SPELL_STOCK_TARGET;
constexpr uint32_t SPELL_GOLD_RESERVE = gameRules::SPELL_GOLD_RESERVE;
constexpr uint16_t SPELL_MINIMUM_RESTOCK = 5;
constexpr float FIRE_RADIUS = gameRules::FIRE_RADIUS;

uint16_t wizardPurchasePrice() {
    if (!(progress.learnedSpells & SPELL_MEND)) return MEND_LESSON_PRICE;
    if (progress.woodlandBalm < 3) return BALM_PRICE * SPELL_MINIMUM_RESTOCK;
    if (!(progress.learnedSpells & SPELL_FIREBLAST)) return FIRE_LESSON_PRICE;
    if (progress.emberDust < 3) return EMBER_PRICE * SPELL_MINIMUM_RESTOCK;
    return 0;
}

bool chooseWizardGoal(uint32_t now, float &goalX, float &goalY) {
    int tree = wizardTreeIndex();
    uint16_t price = wizardPurchasePrice();
    if (tree < 0 || !price || progress.gold < price + SPELL_GOLD_RESERVE
        || progress.clothChestTier == 0 || progress.shieldTier == 0
        || !timeReached(now, wizardTradeAt)) return false;
    seekingShop = seekingBank = seekingCraft = false;
    chopTarget = runestoneTarget = -1;
    goalX = worldProps[tree].x;
    goalY = worldProps[tree].y + 22;
    telemetryDecision("wizard", "lesson_or_materials", tree, goalX, goalY);
    if (hypotf(px-goalX, py-goalY) > 7) return true;
    const char *purchase;
    uint16_t amount = 1;
    if (!(progress.learnedSpells & SPELL_MEND)) {
        progress.learnedSpells |= SPELL_MEND;
        purchase = "Mend lesson";
    } else if (progress.woodlandBalm < 3) {
        amount = std::min<uint32_t>(SPELL_STOCK_TARGET-progress.woodlandBalm,
            (progress.gold-SPELL_GOLD_RESERVE)/BALM_PRICE);
        price = amount*BALM_PRICE;
        progress.woodlandBalm += amount;
        purchase = "woodland balm";
    } else if (!(progress.learnedSpells & SPELL_FIREBLAST)) {
        progress.learnedSpells |= SPELL_FIREBLAST;
        purchase = "Fireblast lesson";
    } else {
        amount = std::min<uint32_t>(SPELL_STOCK_TARGET-progress.emberDust,
            (progress.gold-SPELL_GOLD_RESERVE)/EMBER_PRICE);
        price = amount*EMBER_PRICE;
        progress.emberDust += amount;
        purchase = "ember dust";
    }
    progress.gold -= price;
    wizardTradeAt = now + 1500;
    saveSoon = saveDirty = true;
    tellf("Oak wizard: %s\n%u gold", purchase, price);
    if (telemetryEnabled) telemetryRecord("wizard_purchase", "\"purchase\":\"%s\",\"price\":%u,\"amount\":%u",
        purchase, price, amount);
    return true;
}

void spellDamage(uint32_t now, uint8_t index, uint8_t amount) {
    Rat &enemy = rats[index];
    if (!enemy.alive) return;
    uint8_t damage = std::min<uint8_t>(enemy.hp, amount);
    enemy.hp -= damage;
    if (telemetryEnabled) telemetryRecord("spell_damage", "\"enemy\":%u,\"damage\":%u,\"hp_left\":%u,\"killed\":%u",
        index, damage, enemy.hp, enemy.hp == 0);
    resolveEnemyDamage(now, index, damage, true);
    saveDirty = true;
}

void releaseSpell(uint32_t now) {
    if (spellCast.released || spellCast.kind==CAST_NONE) return;
    uint16_t delay=spellCast.kind==CAST_MEND ? MEND_RELEASE_MS : FIRE_IMPACT_MS;
    if (now-spellCast.started < delay) return;
    spellCast.released=true;
    if (spellCast.kind==CAST_MEND) {
        uint8_t healed=std::min<int>(gameRules::MEND_HEAL,maxPlayerHp()-progress.hp);
        progress.hp+=healed;
        spellRuntime.healUntil=now+650;
        grantSkillXp(SKILL_MAGIC,8);
        tellf("Mend restores %u HP.\nWoodland balm -1",healed);
    } else {
        spellRuntime.burning=true;
        spellRuntime.x=spellCast.targetX;spellRuntime.y=spellCast.targetY;
        spellRuntime.started=now;spellRuntime.ticks=0;
        uint8_t first=insideCave ? CAVE_IMP_START : 0;
        uint8_t last=insideCave ? ENEMY_COUNT : SURFACE_ENEMY_COUNT;
        for(uint8_t i=first;i<last;++i)
            if(rats[i].alive && rats[i].engaged
                && hypotf(rats[i].x-spellRuntime.x,rats[i].y-spellRuntime.y)<=FIRE_RADIUS)
                spellDamage(now,i,gameRules::FIRE_INITIAL_DAMAGE);
        tell("Fireblast!\nThe ground burns.");
    }
    saveSoon=saveDirty=true;
    if(telemetryEnabled)telemetryText("spell_release",spellCast.kind==CAST_MEND ? "mend" : "fireblast");
}

void beginSpellCast(SpellCastKind kind,uint32_t now,float targetX,float targetY) {
    spellCast={kind,now,px,py,targetX,targetY,direction,false};
    if(kind==CAST_FIRE)direction=spellCast.facing=facing(targetX-px,targetY-py);
    walking=false;
    chopTarget=runestoneTarget=-1;
    gatherVisual={};
    playerEffectUntil=now;
    saveSoon=saveDirty=true;
    tell(kind==CAST_MEND ? "You gather woodland light..." : "You kindle an ember...");
    if(telemetryEnabled)telemetryText("spell_cast",kind==CAST_MEND ? "mend" : "fireblast");
}

void updateSpells(uint32_t now) {
    if (!progress.hp || insideShop) return;
    releaseSpell(now);
    uint8_t first = insideCave ? CAVE_IMP_START : 0;
    uint8_t last = insideCave ? ENEMY_COUNT : SURFACE_ENEMY_COUNT;
    if (spellRuntime.burning) {
        while (spellRuntime.ticks < gameRules::FIRE_TICKS
            && now-spellRuntime.started >= (spellRuntime.ticks+1)*gameRules::FIRE_TICK_INTERVAL_MS) {
            spellRuntime.ticks++;
            for (uint8_t i=first; i<last; ++i) {
                const Rat &enemy = rats[i];
                if (enemy.alive && enemy.engaged
                    && hypotf(enemy.x-spellRuntime.x, enemy.y-spellRuntime.y) <= FIRE_RADIUS)
                    spellDamage(now, i, gameRules::FIRE_TICK_DAMAGE);
            }
        }
        if (spellRuntime.ticks == gameRules::FIRE_TICKS) spellRuntime.burning = false;
    }
    // Each cast gets its own readable anticipation, release, and recovery.
    if (spellCastActive(spellCast,now)) return;
    if ((progress.learnedSpells & SPELL_MEND) && progress.woodlandBalm
        && timeReached(now, spellRuntime.mendReady)
        && progress.hp * 2 <= maxPlayerHp() && maxPlayerHp()-progress.hp >= gameRules::MEND_HEAL) {
        progress.woodlandBalm--;
        spellRuntime.mendReady=now+gameRules::MEND_COOLDOWN_MS;
        beginSpellCast(CAST_MEND,now,px,py);
        return;
    }
    if (!(progress.learnedSpells & SPELL_FIREBLAST) || !progress.emberDust
        || !timeReached(now, spellRuntime.fireReady)) return;
    // Spell targeting is independent of weapon range and basic-attack ammunition.
    int target = -1;
    float nearest = 56;
    for (uint8_t i=first; i<last; ++i) {
        if (!rats[i].alive) continue;
        if(!heroManual() && !rats[i].engaged && !preparedForBoss(rats[i]))continue;
        if (!rats[i].engaged && (nearbyCombatThreats()>0 || resting || seekingShop || seekingBank || seekingCraft
            || chopTarget >= 0 || preferredSkill == PREFER_WOODCUTTING
            || challengeDrive.journey == CHALLENGE_RETURN_HOME)) continue;
        float distance = hypotf(rats[i].x-px,rats[i].y-py);
        if (distance < nearest) { nearest=distance; target=i; }
    }
    if (target < 0) return;
    Rat &enemy = rats[target];
    int engaged = 0;
    for (uint8_t i=first; i<last; ++i)
        if (rats[i].alive && rats[i].engaged && hypotf(rats[i].x-enemy.x,rats[i].y-enemy.y)<=FIRE_RADIUS) engaged++;
    // Save dust on weak targets, but use it to help an existing group fight.
    if (enemy.hp < 5 && engaged < 2) return;
    progress.emberDust--;
    spellRuntime.fireReady=now+12000;
    enemy.engaged=true;
    beginSpellCast(CAST_FIRE,now,enemy.x,enemy.y);
}

void drawTreeWizard(int x, int y, uint32_t now) {
    (void)now;
    // The vendor stands behind the source-backed storefront counter.
    frame.fillRect(x-3,y-11,7,6,0x6015);
    frame.fillRect(x-2,y-16,5,5,0xf5b6);
    for (int row=0;row<6;++row) frame.drawFastHLine(x-row/2,y-22+row,1+row,0x6015);
    frame.drawFastHLine(x-5,y-16,12,0x981f);
}

// Fixed directions keep particles deterministic and avoid render-time random rolls.
static const int16_t spellCircle[16][2] = {
    {256,0},{237,98},{181,181},{98,237},{0,256},{-98,237},{-181,181},{-237,98},
    {-256,0},{-237,-98},{-181,-181},{-98,-237},{0,-256},{98,-237},{181,-181},{237,-98}
};
void spellRing(int x,int y,int rx,int ry,uint16_t color,int gaps=0) {
    for(int i=0;i<16;++i) {
        if(gaps && i%3==gaps-1)continue;
        const auto &a=spellCircle[i],&b=spellCircle[(i+1)%16];
        frame.drawLine(x+a[0]*rx/256,y+a[1]*ry/256,x+b[0]*rx/256,y+b[1]*ry/256,color);
    }
}
void spellStar(int x,int y,int radius,uint16_t color) {
    frame.drawFastHLine(x-radius,y,radius*2+1,color);
    frame.drawLine(x,y-radius,x,y+radius,color);
    frame.drawPixel(x-1,y-1,color);frame.drawPixel(x+1,y+1,color);
}

void drawSpellGround(uint32_t now,int cameraX,int cameraY) {
    if(insideShop)return;
    if(spellRuntime.burning) {
        int x=(int)spellRuntime.x-cameraX,y=(int)spellRuntime.y-cameraY;
        spellRing(x,y,22,12,0x4100,1);
        // Scorched, irregular embers sit beneath feet instead of covering actors.
        for(int i=0;i<24;++i) {
            int dx=(i*17%41)-20,dy=(i*11%23)-11;
            if(dx*dx+dy*dy*3>440)continue;
            frame.drawFastHLine(x+dx,y+dy,2+(i%3),0x30a1);
            if((now/120+i)%4==0)frame.drawPixel(x+dx,y+dy,0xd240);
        }
    }
    if(!spellCastActive(spellCast,now))return;
    uint32_t age=now-spellCast.started;
    uint16_t release=spellCast.kind==CAST_MEND ? MEND_RELEASE_MS : FIRE_RELEASE_MS;
    if(age>release+420)return;
    int x=(int)spellCast.x-cameraX,y=(int)spellCast.y-cameraY+1;
    bool heal=spellCast.kind==CAST_MEND;
    int radius=age<release ? 10+age*9/release : 19+(age-release)/55;
    uint16_t color=heal ? 0x5e8d : 0xfba0;
    spellRing(x,y,radius,radius/2,color,1);
    spellRing(x,y,radius-4,(radius-4)/2,heal ? 0x2c68 : 0x99c0,2);
    for(int i=0;i<4;++i) {
        const auto &v=spellCircle[(i*4+(age/70))%16];
        int sx=x+v[0]*radius/256,sy=y+v[1]*radius/512;
        frame.drawLine(sx-1,sy,sx,sy-2,0xffb2);
        frame.drawLine(sx,sy-2,sx+2,sy,0xffb2);
    }
}

void drawSpellEffects(uint32_t now,int cameraX,int cameraY) {
    if(insideShop)return;
    if(spellRuntime.burning) {
        uint32_t age=now-spellRuntime.started;
        int x=(int)spellRuntime.x-cameraX,y=(int)spellRuntime.y-cameraY;
        for(int i=0;i<13;++i) {
            int dx=(i*19%39)-19,dy=(i*13%23)-11;
            if(dx*dx+dy*dy*2>430)continue;
            int flicker=(now/80+i*3)%5;
            int height=4+flicker+(age%1000<180 ? 4 : 0);
            if(age>2450)height=std::max(2,height-(int)(age-2450)/90);
            frame.drawLine(x+dx-1,y+dy,x+dx,y+dy-height+2,0xd240);
            frame.drawLine(x+dx,y+dy,x+dx+1,y+dy-height,0xfd20);
            frame.drawLine(x+dx,y+dy,x+dx,y+dy-height/2,0xffaa);
            if(flicker>2)frame.drawPixel(x+dx+1,y+dy-height-3,0xfbc0);
        }
    }
    if(!spellCastActive(spellCast,now))return;
    uint32_t age=now-spellCast.started;
    bool heal=spellCast.kind==CAST_MEND;
    uint16_t release=heal ? MEND_RELEASE_MS : FIRE_RELEASE_MS;
    int x=(int)spellCast.x-cameraX,y=(int)spellCast.y-cameraY;
    if(age<release) {
        int charge=age*100/release;
        // Bare, raised hands and a bright core connect the effect to the hero.
        if(torchInHand()) {
            const auto &hand=heroMainHand[0][direction];
            frame.fillCircle(x+hand.x,y+hand.y-charge/25,2,0xf5b6);
        } else {
            frame.fillCircle(x-7,y-16-charge/25,2,0xf5b6);
            frame.fillCircle(x+7,y-16-charge/25,2,0xf5b6);
        }
        frame.fillCircle(x,y-20,2+charge/28,heal ? 0x2c68 : 0xb200);
        frame.fillCircle(x,y-20,1+charge/35,heal ? 0x7fb6 : 0xfd20);
        frame.drawPixel(x,y-21,0xfff5);
        for(int i=0;i<8;++i) {
            const auto &v=spellCircle[(i*2+age/35)%16];
            int radius=26-charge/5;
            int sx=x+v[0]*radius/256,sy=y-18+v[1]*radius/320;
            spellStar(sx,sy,i%3==0?1:0,heal ? 0xbff4 : 0xffa5);
        }
        return;
    }
    if(heal) {
        uint32_t since=age-release;
        if(since<550) {
            int radius=10+since/28;
            spellRing(x,y-14,radius,radius,0x5f93,1);
            spellRing(x,y+2,16+since/40,7+since/90,0xffb2,2);
        }
        // Two strands spiral upwards, then dissolve into leaves and gold sparks.
        for(int strand=0;strand<2;++strand)for(int i=0;i<8;++i) {
            int rise=(since/22+i*5)%43;
            int phase=(since/45+i*2+strand*8)%16;
            int sx=x+spellCircle[phase][0]*11/256,sy=y-3-rise;
            frame.drawFastHLine(sx,sy,2, strand ? 0x7fb6 : 0x36c9);
            if(i%3==0)spellStar(sx,sy,1,0xffb2);
        }
        if(since<480) {
            int cy=y-25-since/40;
            frame.fillRect(x-1,cy-4,3,9,0xbff4);
            frame.fillRect(x-4,cy-1,9,3,0xbff4);
            frame.drawPixel(x,cy-5,0xfff5);
        }
        return;
    }
    if(age<FIRE_IMPACT_MS) {
        float t=(age-FIRE_RELEASE_MS)/(float)FIRE_FLIGHT_MS;
        for(int trail=4;trail>=0;--trail) {
            float u=std::max(0.f,t-trail*.085f);
            int sx=(int)(spellCast.x+(spellCast.targetX-spellCast.x)*u)-cameraX;
            int sy=(int)(spellCast.y-20+(spellCast.targetY-spellCast.y+16)*u-48*u*(1-u))-cameraY;
            frame.fillCircle(sx,sy,trail?2:5,trail ? 0xd240 : 0xb200);
            if(!trail) {
                frame.fillCircle(sx,sy,4,0xfd20);frame.fillCircle(sx,sy,2,0xffed);
                spellStar(sx,sy,2,0xfff5);
            }
        }
        return;
    }
    uint32_t impact=age-FIRE_IMPACT_MS;
    int tx=(int)spellCast.targetX-cameraX,ty=(int)spellCast.targetY-cameraY-4;
    if(impact<320) {
        int radius=6+impact/10;
        spellRing(tx,ty,radius,radius*2/3,impact<100?0xfff5:0xfd20,1);
        spellRing(tx,ty+4,radius+4,radius/3,0xfbe0,2);
        for(int i=0;i<12;++i) {
            const auto &v=spellCircle[(i*5)%16];
            int distance=8+impact*(13+i%4)/160;
            int sx=tx+v[0]*distance/256,sy=ty+v[1]*distance/320+impact*impact/12000;
            frame.drawLine(sx,sy,sx-v[0]*3/256,sy-v[1]*3/256,i%3?0xfd20:0xffed);
        }
        if(impact<90) {
            frame.fillCircle(tx,ty,7-impact/18,0xffaa);
            spellStar(tx,ty,12-impact/12,0xfff5);
        }
    }
}
