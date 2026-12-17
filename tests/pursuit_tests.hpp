#pragma once

// Repeat crowded approaches on real terrain with the hero in sight. The
// front rank holds its ground, then makes room after attacking. Everyone
// behind it must reach attack range without a patrol reset or clipping.
void packPursuitTests(){
    Game g(12593);
    struct Spawn {int type;V pos;};
    auto approach=[&](WorldLocation realm,V start,V goal,std::initializer_list<Spawn> pack,bool specials=false){
        g.activateField(realm);g.ridgeLight={true,true,true};
        g.player=start;g.hp=10000;g.enemies.clear();
        for(auto spawn:pack){
            g.enemies.push_back(g.makeEnemy(300+int(g.enemies.size()),spawn.type,spawn.pos));
            auto& e=g.enemies.back();
            if(!specials)e.boarChargeCd=e.boulderCd=e.abilityCd=e.eruptionCd=e.keeperRootsCd=e.sandPrisonCd=99;
            check(g.enemyPositionClear(e.pos,e.radius())&&g.canSeePlayer(e),"pack starts clear and in sight");
        }
        check(g.walkable(start)&&g.walkable(goal)&&separatedEnemies(g),"pack setup is legal");
        const auto initial=g.enemies;
        std::vector<int> release(pack.size(),-1);
        const V dir=normalized(goal-start);
        bool clear=true,stopped=false;
        size_t attacks=0;
        for(int frame=0;frame<(specials?32:22)*30&&attacks<pack.size();++frame){
            stopped|=distance(g.player,goal)<.075f||ridge::dot(goal-g.player,dir)<=0;
            g.update(1.f/30,frame&&!stopped?dir:V{},false,true);
            clear&=separatedEnemies(g);
            for(size_t j=0;j<pack.size();++j){
                auto& e=g.enemies[j];
                if(!e.alive)continue;
                clear&=g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
                if(release[j]<0){
                    clear&=e.behavior==EnemyBehavior::Chase&&!e.detour.unreachable;
                    if(e.windup>0){++attacks;release[j]=std::max(120,frame+12);}
                }
                if(frame==release[j])e.alive=false;
            }
        }
        check(clear&&stopped&&attacks==pack.size(),"all pursuers reach the hero in turn on clear ground");
        // Keep the entire pack alive while the hero walks in short bursts.
        // The last pursuer falls outside sight range long before the exit.
        if(realm==WorldLocation::Ridge&&!specials){
            g.player=start;g.enemies=initial;
            const V axis=normalized(ridge::BridgeB-ridge::BridgeA);
            const bool east=ridge::dot(axis,dir)>0;
            const V along=east?axis:axis*-1.f,exit=east?ridge::BridgeB:ridge::BridgeA;
            std::vector<bool> passed(pack.size());
            size_t count=0;
            for(int frame=0;frame<34*30&&count<pack.size();++frame){
                const bool moving=ridge::dot(g.player-exit,along)<4.f&&frame%30<11;
                g.update(1.f/30,moving?along:V{},false);
                clear&=separatedEnemies(g);
                for(size_t j=0;j<pack.size();++j){
                    const auto& e=g.enemies[j];
                    clear&=g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
                    if(passed[j])continue;
                    clear&=e.behavior==EnemyBehavior::Chase;
                    if(ridge::dot(e.pos-exit,along)>.55f){passed[j]=true;++count;}
                }
            }
            check(clear&&count==pack.size(),"a full pack follows across the bridge without turning into oncoming traffic");
            g.player=ridge::Arrival;
            for(int frame=0;frame<60;++frame)g.update(1.f/30,{},false);
            for(const auto& e:g.enemies)
                check(e.behavior!=EnemyBehavior::Chase,"queueing cannot sustain a chase once the hero leaves the area");
        }
    };
    // Speed shrine
    approach(WorldLocation::Forest,{10.8627415f,22.0650291f},{12.6033058f,20.4872665f},{
        {1,{14.174181f,23.3903065f}},{6,{12.8940353f,24.2818375f}},{2,{14.9314108f,24.4776096f}},
        {4,{11.6138897f,25.1733665f}},{5,{13.8027105f,25.5866013f}},{0,{15.6333952f,23.6657963f}},
        {1,{15.6886396f,25.5649147f}},{6,{16.4525356f,24.3870506f}},{2,{12.3711185f,26.2606697f}},
        {4,{13.1283474f,27.3479748f}}
    });
    // Narrow gap between desert props
    approach(WorldLocation::Desert,{5.03895903f,75.2068558f},{1.95834684f,76.0350647f},{
        {9,{6.99452019f,74.6811142f}},{10,{6.58950329f,73.1746063f}},{22,{7.34613228f,77.0096741f}},
        {8,{8.4624939f,74.0172272f}},{23,{7.84385967f,75.7989426f}},{23,{7.68364668f,78.2650986f}},
        {9,{6.44039917f,71.5992966f}},{10,{7.80156422f,72.5795212f}},{22,{9.12342358f,75.4549332f}},
        {8,{9.28662682f,78.1033783f}},{23,{7.71996307f,71.2552948f}},{23,{9.21613407f,72.7376785f}}
    });
    // Lava bridge
    approach(WorldLocation::Volcano,{23.9811459f,48},{28.1011467f,48},{
        {13,{21.9361458f,48}},{16,{22.2011452f,49.5600014f}},{21,{22.2011452f,46.4399986f}},
        {12,{22.2011452f,51.1199989f}},{16,{20.611145f,48.2599983f}},{12,{22.2011452f,44.8800011f}},
        {13,{20.611145f,46.7000008f}},{16,{20.8761463f,49.5600014f}},{21,{19.2861462f,47.7400017f}},
        {12,{20.611145f,45.1399994f}},{16,{20.8761463f,50.8600006f}},{12,{19.5511456f,49.2999992f}}
    });
    // Causeway
    approach(WorldLocation::Swamp,{49.757164f,124.180595f},{45.6791153f,123.411156f},{
        {24,{51.7863579f,124.563461f}},{25,{51.8151932f,122.981377f}},{24,{51.2367172f,126.047279f}},
        {25,{53.348793f,124.858261f}},{24,{53.3776245f,123.276176f}},{25,{52.8473549f,126.086586f}},
        {24,{54.9112244f,125.153061f}},{25,{54.1493797f,126.332253f}},{24,{54.9400558f,123.570976f}},
        {25,{55.4514084f,126.577919f}}
    });
    // Cloud bridge, western approach
    approach(WorldLocation::Ridge,{55.6507416f,76.2993622f},{58.2018433f,74.1127014f},{
        {FrostLynx,{54.0790825f,77.6464996f}},{ShardHedgehog,{55.3275146f,78.2886124f}},{SlateIbex,{53.4662514f,76.1171417f}},
        {ShardHedgehog,{56.1735458f,79.27565f}},{FrostLynx,{52.4510193f,74.9327011f}},{SlateIbex,{52.8718643f,78.6812592f}},
        {FrostLynx,{54.3214989f,79.1509094f}},{ShardHedgehog,{57.0195732f,80.2626801f}},{SlateIbex,{55.5059395f,80.5327606f}},
        {ShardHedgehog,{52.2590332f,77.1519012f}},{FrostLynx,{51.1065903f,75.4001846f}},{SlateIbex,{53.2834892f,80.3830795f}}
    });
    // Cloud bridge, eastern approach
    approach(WorldLocation::Ridge,{70.3492584f,63.7006378f},{67.7981567f,65.8872986f},{
        {FrostLynx,{71.9209213f,62.3534966f}},{ShardHedgehog,{72.3645477f,63.6854515f}},{SlateIbex,{71.3080902f,60.8241386f}},
        {ShardHedgehog,{72.9269333f,61.4911995f}},{FrostLynx,{73.3705597f,62.8231544f}},{SlateIbex,{74.0566025f,65.6595154f}},
        {FrostLynx,{70.4940567f,59.4672394f}},{ShardHedgehog,{74.4177856f,63.6377258f}},{SlateIbex,{74.1341553f,60.45644f}},
        {ShardHedgehog,{72.6845093f,59.9867859f}},{FrostLynx,{74.7149811f,62.3556671f}},{SlateIbex,{71.8704758f,58.6298866f}}
    });
    // Long queue with normal charge and volley cooldowns
    approach(WorldLocation::Ridge,{55.6507416f,76.2993622f},{58.2018433f,74.1127014f},{
        {SlateIbex,{54.0790825f,77.6464996f}},{ShardHedgehog,{55.4967232f,78.4860229f}},{FrostLynx,{53.4662514f,76.1171417f}},
        {SlateIbex,{56.5119553f,79.6704636f}},{FrostLynx,{52.4510193f,74.9327011f}},{ShardHedgehog,{54.3214989f,79.1509094f}},
        {SlateIbex,{52.4282417f,77.3493118f}},{ShardHedgehog,{53.041069f,78.8786621f}},{FrostLynx,{54.9663277f,80.3104095f}},
        {SlateIbex,{50.9373856f,75.2027817f}},{FrostLynx,{51.8658485f,79.5435562f}},{ShardHedgehog,{56.3839645f,81.1499329f}},
        {SlateIbex,{53.2834892f,80.3830795f}},{ShardHedgehog,{51.2210236f,78.3840714f}}
    },true);
}

void pursuitTests(){
    packPursuitTests();
    // The opening admits a sight ray but not a body. Exercise the custom
    // locomotion code as well as the shared animation path for every walker.
    for(int type=0;type<EnemyTypeCount;type++){
        if(type==CopperOwl)continue; // aerial approach has a bank and a locked dive
        Game g=emptyArena();g.player={18,15};
        // Even a ranged wisp must get past these rocks to reach attack range.
        g.props={{{14,14.25f},1,1},{{14,15.75f},1,1}};
        g.enemies={g.makeEnemy(713,type,{12,15})};
        auto& e=g.enemies.front();
        e.abilityCd=e.boarChargeCd=e.boulderCd=e.eruptionCd=e.sandPrisonCd=e.keeperRootsCd=99;
        Game::faceEnemyTowards(e,g.player-e.pos);
        bool sidestepped=false,facing=true;
        for(int n=0;n<45;n++){
            g.update(1.f/60,{},false);
            if(e.behavior!=EnemyBehavior::Chase||e.plantedAttack()||e.chargeBusy())continue;
            sidestepped|=std::abs(e.pos.y-15)>.01f;
            V v=g.player-e.pos;
            const float aim=std::atan2(.5f*(v.x+v.y),v.x-v.y);
            facing&=std::cos(e.animation.targetAngle-aim)>.99999f&&std::cos(e.animation.facingAngle-aim)>.95f;
        }
        check(sidestepped,("ground enemy takes the detour, type "+std::to_string(type)).c_str());
        check(facing,("the moving pose looks at the hero, type "+std::to_string(type)).c_str());
    }
    // Recorded approaches to real chests, a fountain, the oasis and bridge landings.
    // Keep scenery intact and isolate one pursuer so a second enemy cannot push it past a corner.
    struct Trial {WorldLocation field;int type;V from,start,end;bool cover;};
    const V bridge{lavaCenter(0,48),48};
    const Trial trials[]={
        {WorldLocation::Forest,0,{9.15f,41},{14.48f,42.88f},{14.48f,41},true},
        {WorldLocation::Desert,8,{44,12.15f},{42.12f,17.48f},{44,17.48f},true},
        {WorldLocation::Desert,SandCobraType,{44,12.15f},{42.12f,17.48f},{44,17.48f},true},
        {WorldLocation::Volcano,SlagCrawlerType,{17,43.85f},{19.38f,38.52f},{17,38.52f},true},
        {WorldLocation::Swamp,PeatToad,{57.9847f,21.9847f},{60.4243f,27.083f},{61.7536f,25.7536f},true},
        {WorldLocation::Ridge,SlateIbex,{97.15f,83},{102.48f,84.88f},{102.48f,83},true},
        {WorldLocation::Volcano,ObsidianSentinelType,bridge-V{3.7f,3.2f},bridge-V{.8f,0},bridge+V{2.15f,0},false},
        {WorldLocation::Ridge,SlateIbex,{73.5577f,62.9262f},{70.3037f,63.7397f},{67.8741f,65.8222f},false},
        {WorldLocation::Swamp,MarshLeech,{37,101.25f},{39.4f,101.25f},{42.95f,101.25f},false},
        {WorldLocation::Desert,8,{16.7737f,38.7715f},{18.294f,40.2918f},{21.0517f,43.0495f},false}
    };
    for(const auto& t:trials){
        Game g;g.activateField(t.field);g.ridgeLight={true,true,true};g.player=t.start;
        g.enemies={g.makeEnemy(610,t.type,t.from)};
        auto& e=g.enemies.front();
        e.abilityCd=e.boarChargeCd=e.boulderCd=e.eruptionCd=99;
        const float dt=t.cover?1.f/30:1.f/60;
        bool hidden=false,clear=true,attacked=false,facing=true;
        V seen=g.player;
        check(g.canSeePlayer(e)&&g.enemyPositionClear(e.pos,e.radius()),"the pursuit starts on legal ground in sight");
        for(int frame=0;frame<8/dt;frame++){
            const V delta=t.end-g.player;
            if(t.cover&&frame&&length(delta)>.005f)g.move(normalized(delta)*std::min(.2f,length(delta)));
            const bool visible=g.canSeePlayer(e);
            if(visible)seen=g.player;
            g.update(dt,!t.cover&&length(delta)>.08f?normalized(delta):V{},false);
            clear&=g.walkable(g.player)&&g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
            if(e.behavior==EnemyBehavior::Chase&&!e.plantedAttack()&&!e.chargeBusy()){
                const V toHero=g.player-e.pos;
                const float aim=std::atan2(.5f*(toHero.x+toHero.y),toHero.x-toHero.y);
                facing&=std::cos(e.animation.targetAngle-aim)>.99999f;
            }
            if(t.cover&&!visible){
                hidden=true;
                check(e.behavior==EnemyBehavior::Chase&&distance(e.patrolGoal,seen)<.001f&&e.windup==0,
                      "a hidden hero is searched for at the last sighting and cannot be hit through cover");
            }
            if(e.windup>0){attacked=g.canSeePlayer(e);break;}
        }
        check(facing,"pursuit tracks the hero's current bearing while the route uses the last sighting");
        check(clear&&attacked&&(!t.cover||hidden),"the pursuer rounds the obstacle and can attack from safe ground");
    }
    {
        Game g=emptyArena();g.player={18,15};
        g.props={{{15,14.25f},1,1},{{15,15.75f},1,1}};
        g.enemies={g.makeEnemy(713,BoarType,{12,15})};
        auto& e=g.enemies[0];e.boarChargeCd=0;
        check(g.canSeePlayer(e)&&!g.clearEnemySegment(e.pos,g.player,e.radius()),"a sight ray fits the gap but a boar does not");
        g.update(.05f,{},false);
        check(!e.chargeBusy()&&std::abs(e.pos.y-15)>.001f,"the boar sidesteps instead of charging into a narrow gap");
    }
    {
        Game g=emptyArena();g.player={18,15};
        for(int i=-7;i<7;i++)g.props.push_back({{15,15.75f+1.5f*i},1,1});
        g.enemies={g.makeEnemy(714,1,{12,15})};
        auto& e=g.enemies[0];
        check(g.canSeePlayer(e),"the wolf can see through a gap in a long line of rocks");
        bool rounded=false,clear=true,front=true;
        for(int i=0;i<350&&e.windup==0;i++){
            g.update(.05f,{},false);
            rounded|=std::abs(e.pos.y-15)>10;
            const auto v=g.player-e.pos;
            front&=std::cos(e.animation.facingAngle-std::atan2(.5f*(v.x+v.y),v.x-v.y))>.96f;
            clear&=e.behavior==EnemyBehavior::Chase&&g.enemyPositionClear(e.pos,e.radius(),0);
        }
        check(front,"the rendered wolf heading stays on the hero through the long detour");
        check(clear&&rounded&&e.windup>0,"the wolf stays in pursuit all the way around the long rock barrier");
    }
    {
        Game g=emptyArena();g.player={18,15};
        for(int i=-9;i<80;i++)g.props.push_back({{15,15.75f+1.5f*i},1,1});
        g.enemies={g.makeEnemy(714,1,{12,15})};
        auto& e=g.enemies[0];
        for(int i=0;i<10;i++)g.update(.05f,{},false);
        check(e.behavior!=EnemyBehavior::Chase&&e.windup==0&&e.pos.x<15,
              "a sealed barrier cannot be crossed while searching for a longer route");
        g.player={12,19};g.update(.05f,{},false);
        check(e.behavior==EnemyBehavior::Chase&&e.pos.y>15,"returning to the accessible side restarts pursuit");
    }
    {
        // All 35 approaches that used to end in a return to patrol.
        Game g;
        int tried=0;
        auto pursue=[&](int type,V from,V start,V end){
            ++tried;
            g.enemies={g.makeEnemy(122,type,from)};g.player=start;g.hp=900;
            auto& e=g.enemies.front();
            e.boarChargeCd=e.boulderCd=e.abilityCd=e.eruptionCd=e.keeperRootsCd=99;e.sandPrisonCd=99;
            check(g.walkable(start)&&g.walkable(end)&&g.enemyPositionClear(from,e.radius())&&g.canSeePlayer(e),
                  "the recorded chase begins on legal ground with a visible hero");
            const V dir=normalized(end-start);
            bool clear=true,stop=false;
            for(int f=0;f<50*60&&e.windup==0;f++){
                stop|=distance(g.player,end)<.08f||ridge::dot(end-g.player,dir)<=0;
                g.update(1.f/60,stop?V{}:dir,false);
                clear&=e.behavior==EnemyBehavior::Chase&&g.walkable(g.player)&&g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
            }
            check(clear&&e.windup>0&&g.canSeePlayer(e),"the pursuer reaches attack range without a patrol reset or clipping");
        };
        g.activateField(WorldLocation::Ridge);g.ridgeLight={true,true,true};
        const V d=normalized(ridge::BridgeB-ridge::BridgeA),side{-d.y,d.x},mid=ridge::BridgeA;
        for(float offset:{-2.f,-1.5f,-1.f,-.6f,.6f,1.f,1.5f,2.f})for(float back:{2.7f,3.4f}){
            if(offset==-2.f&&back==3.4f)continue; // Outside the original approach set.
            pursue(SlateIbex,mid-d*back+side*offset,mid-d*.4f,mid+d*2.8f);
        }
        g.activateField(WorldLocation::Swamp);
        auto shore=[&](int pond,int k,float offset,int type=BellKeeper){
            const auto& lake=marsh::Pools[pond];
            const float angle=k*AnimationPi/4;
            const V normal{std::cos(angle),std::sin(angle)},along{-normal.y,normal.x};
            const V p=lake.center+V{lake.extent.x*normal.x,lake.extent.y*normal.y}+normal*offset;
            pursue(type,p-along*3.f,p-along*.6f,p+along*2.95f);
        };
        for(float shift:{0.f,.25f,.5f}){
            shore(2,7,1+shift);shore(10,1,shift);shore(12,1,shift,PeatToad);
        }
        for(int i=-1;i<=6;++i)shore(12,0,i*.25f);
        shore(12,1,0);shore(13,7,.25f);
        g.activateField(WorldLocation::Desert);
        pursue(DesertBossType,{16.77372742f,38.77150345f},{18.29400635f,40.29178238f},{21.05172157f,43.04949951f});
        check(tried==35,"all former returns are covered");
    }
    {
        Game g=emptyArena();g.player={17.6f,15.48f};
        g.props.push_back({{15,15},1,1});
        g.enemies={g.makeEnemy(715,1,{12.3f,15.48f}),g.makeEnemy(716,1,{12.4f,17.18f})};
        bool reached[2]{},clear=true;
        for(int frame=0;frame<480&&(!reached[0]||!reached[1]);frame++){
            g.update(1.f/60,{},false);
            for(int i=0;i<2;i++){
                const auto& e=g.enemies[i];
                reached[i]|=e.windup>0;
                clear&=g.enemyPositionClear(e.pos,e.radius(),0);
            }
        }
        check(clear&&reached[0]&&reached[1],"both wolves can get around a rock and each other to attack");
    }
    {
        Game g;g.activateField(WorldLocation::Ridge);
        for(const auto& gate:ridge::Barriers){
            const V a=gate.center-gate.forward*2.f,b=gate.center+gate.forward*2.f;
            g.ridgeLight={};
            check(!g.owlFlightLane(a,b)&&!g.clearEnemySegment(a,b,0),"closed gates block flight and ground perception");
            g.ridgeLight={true,true,true};
            check(g.owlFlightLane(a,b),"the owl can fly through a released gate");
        }
    }
}
