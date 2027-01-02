#pragma once
#include "../src/developer_mode.hpp"

// Repeat crowded approaches on real terrain with the hero in sight. The
// front rank holds its ground, then makes room after attacking. Everyone
// behind it must reach attack range without a patrol reset or clipping.
void packPursuitTests(){
    {
        // The leading pursuer needs to step towards a neighbour braced
        // against the bank. Both can reach the hero on their own.
        struct Bend {int seed,type;V player,a,b;};
        constexpr Bend bends[]={
            {13894,SlateIbex,{117.708038f,38.7224464f},{115.937073f,38.02882f},{115.320404f,39.5073509f}},
            {14165,PeatToad,{73.4189987f,89.5575256f},{72.1070328f,91.2629623f},{71.1141357f,90.1095047f}},
            {14165,PeatToad,{73.448616f,89.5302124f},{72.0334625f,91.3284302f},{70.8233109f,90.3935699f}},
            {14165,PeatToad,{73.3930359f,89.5252151f},{72.1380463f,91.2185974f},{71.0630264f,90.1369476f}},
            {14165,PeatToad,{73.3782654f,89.6347122f},{72.1269455f,91.1589127f},{70.8603287f,90.2108154f}}
        };
        for(auto c:bends){
            Game base(c.seed);
            base.activateField(enemyInfo(c.type).realm);
            if(c.type==SlateIbex)base.ridgeLight={true,true,true,true,true};
            base.player=c.player;
            base.level=10; // The first kill must not pause the second chase for point allocation.
            const int id=c.type==SlateIbex?818:817;
            base.enemies={base.makeEnemy(id,c.type,c.a),base.makeEnemy(id+1,c.type,c.b)};
            check(base.walkable(base.player)&&separatedEnemies(base),"both pursuers start clear beside the bank");
            for(int hz:{20,60,90,165})for(bool reverse:{false,true}){
                Game field=base;
                if(reverse)std::reverse(field.enemies.begin(),field.enemies.end());
                int attacked=0;
                bool clear=true;
                for(int k=0;k<8*hz&&attacked<2;k++){
                    for(auto& e:field.enemies)if(chargingSpecies(e.type))e.boarChargeCd=BoarChargeFirstDelay;
                    field.update(1.f/hz,{},false);
                    clear&=separatedEnemies(field,.00025f);
                    for(auto& e:field.enemies)if(e.alive){
                        clear&=field.enemyPositionClear(e.pos,e.radius()-.00025f,0)&&e.behavior==EnemyBehavior::Chase;
                        if(e.windup>0){++attacked;field.hit(e,50000);}
                    }
                }
                check(clear&&!field.allocationRequired&&attacked==2,"the second pursuer yields at a bend and both can attack without clipping or losing pursuit");
            }
        }
    }
    {
        // A volley alerted several residents beyond sight. The followers
        // need to round the same corner as each lead attacker falls.
        struct Ambush {WorldLocation map;int type,hz;V archer;std::vector<V> start;};
        const Ambush ambushes[]={
            {WorldLocation::Desert,8,60,{63,1.625f},{{55,10}, {55.0037079f,7.98499489f}, {56.7548332f,9.68550873f},
                {53.4996529f,8.97534752f}, {54.2980766f,12.9669514f}, {53.0651627f,11.1228848f}}},
            {WorldLocation::Desert,8,20,{122,141.375f},{{132,131.300003f}, {129.346466f,132.726685f}, {134.175613f,134.003189f},
                {131.798767f,133.046906f}, {129.072662f,128.571884f}, {127.574944f,130.739883f}}},
            {WorldLocation::Desert,8,20,{86.729996f,9.042675f},{{79,8}, {80.852562f,7.63063812f}, {81.401886f,10.6999226f},
                {75.4548416f,7.71788549f}}},
            {WorldLocation::Desert,8,20,{68.98856f,52.97851f},{{60,43}, {59.7715111f,45.7020607f}, {61.7041702f,42.0908432f},
                {62.733036f,43.8355637f}, {57.6586952f,43.8183594f}, {61.559742f,46.0024147f}}},
            {WorldLocation::Desert,8,0,{68.98856f,52.97851f},{{60,43}, {61.9459534f,45.489151f}, {59.3856735f,45.1566887f},
                {63.4782524f,43.0371056f}, {58.2072296f,43.3240128f}, {61.8250389f,41.4953156f}}},
            {WorldLocation::Desert,8,60,{51.125f,71.625f},{{53,65}, {55.9676247f,66.5144272f}, {55.159153f,64.3159256f},
                {53.6039124f,67.0653763f}}},
            {WorldLocation::Swamp,PeatToad,0,{77.125f,46.125f},{{87,52}, {83.8229446f,50.4719086f}, {84.6702347f,54.0287437f},
                {88.6306534f,49.9736481f}, {86.3405685f,48.5664673f}, {90.2558365f,50.7936821f}}}
        };
        for(const auto& a:ambushes){
            Game field;
            field.activateField(a.map);
            field.player=a.archer;
            field.developerSession=true;field.level=DeveloperLevel; // Allow each kill to grant XP without pausing this multi-kill chase.
            field.enemies.clear();
            for(auto at:a.start){
                auto e=field.makeEnemy(602+int(field.enemies.size()),a.type,at);
                e.abilityCd=120;
                check(field.enemyPositionClear(at,e.radius())&&field.arrowObstruction(at,a.archer-at)>1,
                      "the ambushed pursuer starts clear with an open arrow lane");
                field.enemies.push_back(e);
            }
            check(field.walkable(a.archer)&&separatedEnemies(field),"archer and pack start on legal ground");
            for(auto& e:field.enemies)
                field.hit(e,1,DamageType::Physical,false,e.pos-field.player,HitSource::BowArrow,Kind::Arrow);
            std::vector<float> leave(a.start.size(),-1);
            size_t attacked=0;
            bool clear=true;
            float time=0;
            constexpr int rates[]={20,132,27,51,60,78,33};
            for(int step=0;time<24&&attacked<a.start.size();++step){
                for(size_t j=0;j<leave.size();++j)
                    if(field.enemies[j].alive&&leave[j]>=0&&time>=leave[j])field.hit(field.enemies[j],50000);
                const float dt=1.f/(a.hz?a.hz:rates[step%std::size(rates)]);
                field.update(dt,{},false);
                time+=dt;
                clear&=separatedEnemies(field,.00025f);
                for(size_t j=0;j<leave.size();++j){
                    const auto& e=field.enemies[j];
                    if(leave[j]>=0)continue;
                    clear&=field.enemyPositionClear(e.pos,e.radius()-.00025f,0)&&e.behavior==EnemyBehavior::Chase;
                    if(e.windup>0){++attacked;leave[j]=std::max(3.5f,time+.58f);}
                }
            }
            check(clear&&attacked==a.start.size(),"each follower reaches the archer without giving up or clipping");
        }
    }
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
        // At 60 Hz the eastern group used to wedge a hedgehog between two
        // wider neighbours before the posts, even with an empty deck ahead.
        if(realm==WorldLocation::Ridge&&!specials)for(int hz:{30,60}){
            g.player=start;g.enemies=initial;
            const V axis=normalized(ridge::BridgeB-ridge::BridgeA);
            const bool east=ridge::dot(axis,dir)>0;
            const V along=east?axis:axis*-1.f,exit=east?ridge::BridgeB:ridge::BridgeA;
            std::vector<bool> passed(pack.size());
            size_t count=0;
            for(int frame=0;frame<34*hz&&count<pack.size();++frame){
                const bool moving=ridge::dot(g.player-exit,along)<4.f&&frame%hz<hz*.36f;
                g.update(1.f/hz,moving?along:V{},false);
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
            for(int frame=0;frame<2*hz;++frame)g.update(1.f/hz,{},false);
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

    // At the entry a post hides the hero from the second ibex. Its patrol
    // touches the leader's flank before it can join the same chase.
    const V axis=normalized(ridge::BridgeB-ridge::BridgeA),side{-axis.y,axis.x};
    const V merge=ridge::BridgeA-axis*Game::BridgeMergeBack;
    g.player=ridge::BridgeA+axis*4.f;
    g.enemies={g.makeEnemy(300,SlateIbex,merge-side*.277f),
               g.makeEnemy(301,SlateIbex,merge+side*1.326f)};
    for(auto& e:g.enemies){
        check(g.enemyPositionClear(e.pos,e.radius(),0),"ibex starts outside the bridge support");
        e.boarChargeCd=99;
    }
    check(g.canSeePlayer(g.enemies[0])&&!g.canSeePlayer(g.enemies[1]),"only the leader sees the hero past the post");
    bool clear=true;
    for(int f=0;f<3*60;f++){
        g.update(1.f/60,{},false);
        clear&=separatedEnemies(g,.0002f);
        for(const auto& e:g.enemies)clear&=g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
    }
    for(const auto& e:g.enemies)
        check(clear&&ridge::dot(e.pos-ridge::BridgeA,axis)>0,"side contact cannot prevent the leader entering the crossing");

    // At B both actors are moving when the hero passes behind a post.
    // Reproduce the approach to either side of the remembered point.
    for(int hz:{20,30,45,60}){
        Game approach(147931);approach.activateField(WorldLocation::Ridge);
        approach.ridgeLight={true,true,true};
        const V at=ridge::BridgeB+axis*4.12f-side*4.16f;
        const V seen=ridge::BridgeB+axis*.46f;
        approach.player=seen;
        approach.enemies={approach.makeEnemy(313,ShardHedgehog,at)};
        auto& last=approach.enemies.front();
        check(approach.canSeePlayer(last),"the last pursuer initially sees the bridge entrance");
        const Game start=approach;
        approach.update(1.f/hz,axis*-1.f,false);
        const float travel=distance(approach.player,seen);
        const float tracked=ridge::dot(seen-last.patrolGoal,axis);
        auto visibleAt=[&](float step){
            Game probe=start;
            probe.update(step/(travel*hz),axis*-1.f,false);
            return probe.canSeePlayer(probe.enemies.front());
        };
        check(!approach.clearEnemySegment(at,approach.player,0)&&last.behavior==EnemyBehavior::Chase&&
              tracked>.001f&&tracked+.001f<travel&&distance(last.patrolGoal,seen-axis*tracked)<.0001f&&
              visibleAt(tracked-.001f)&&!visibleAt(tracked+.001f)&&last.windup==0&&last.abilityAge<0,
              "the remembered point is on the stride within a thousandth of a tile of losing sight");
        approach.enemies={approach.makeEnemy(313,ShardHedgehog,at)};
        approach.update(1.f/hz,axis*-1.f,false);
        check(approach.enemies.front().behavior!=EnemyBehavior::Chase,
              "a fresh patrol behind the post cannot track a concealed hero");
    }

    // Unaccompanied, the ibex has room to align. A premature shortcut
    // followed by a return to the mark made it pace between two points.
    for(float lateral:{-1.5f,-.95f})for(int hz:{25,60}){
        Game solo(12593);solo.activateField(WorldLocation::Ridge);
        solo.ridgeLight={true,true,true};
        solo.player=ridge::BridgeA+axis*3.75f+side*.92f;
        const V at=ridge::BridgeA-axis*1.85f+side*lateral;
        solo.enemies={solo.makeEnemy(5000,SlateIbex,at)};
        auto& e=solo.enemies.front();
        e.boarChargeCd=100;
        check(solo.walkable(solo.player)&&solo.enemyPositionClear(at,e.radius())&&solo.canSeePlayer(e),
              "lone ibex sees the hero across the post");
        const int hp=solo.hp;
        bool legal=true;
        for(int frame=0;frame<5*hz&&solo.hp==hp;frame++){
            solo.update(1.f/hz,{},false);
            legal&=solo.enemyPositionClear(e.pos,e.radius()-.0002f,0);
        }
        check(legal&&solo.hp<hp,"a lone ibex follows through instead of turning back towards the merge mark");
    }

    // Two moths round the same outcrop beside landing B. They are
    // on one bank, and their short opposing turns are not a bridge queue.
    for(int hz:{20,60,144}){
        Game bank(5372765,Difficulty::Hard);bank.activateField(WorldLocation::Ridge);
        bank.level=45; // Don't pause at the first kill to distribute a level-up.
        bank.ridgeLight={true,true,true};
        bank.player={68.4726944f,60.4424629f};
        bank.enemies={bank.makeEnemy(819,EclipseMoth,{69.7910385f,59.0935173f}),
                      bank.makeEnemy(820,EclipseMoth,{70.2446899f,59.9758835f})};
        for(auto& e:bank.enemies){
            bank.rememberPursuitTarget(e,bank.player);
            e.abilityCd=10;
            e.detour.target=bank.player;
        }
        bank.enemies[0].detour.turns={{69.6146393f,59.3958626f},{69.8401947f,59.1891365f}};
        bank.enemies[1].detour.turns={{69.9241028f,59.9013367f},{70.1609573f,59.8130302f}};
        int arrivals=0;
        bool legal=bank.walkable(bank.player)&&separatedEnemies(bank);
        for(int frame=0;frame<4*hz&&arrivals<2;frame++){
            bank.update(1.f/hz,{},false);
            legal&=separatedEnemies(bank,.0002f);
            for(auto& e:bank.enemies)if(e.alive){
                legal&=bank.enemyPositionClear(e.pos,e.radius(),0);
                if(e.windup>0){++arrivals;bank.hit(e,50000);}
            }
        }
        check(legal&&arrivals==2,"two moths on the same bank can yield and take turns approaching the hero");
    }

    // Two lynxes abreast on the last span. Separation has already pushed
    // the leader past a turn on its route around the posts. The next
    // waypoint grazes a post but the direct approach to the hero is clear.
    for(int hz:{30,60,144}){
        Game exit(147931);exit.activateField(WorldLocation::Ridge);
        exit.ridgeLight={true,true,true};
        exit.player={52.8588715f,78.6923904f};
        exit.enemies={exit.makeEnemy(303,FrostLynx,{56.7236099f,75.5476608f}),
                      exit.makeEnemy(305,FrostLynx,{56.8559303f,74.1977768f})};
        for(auto& e:exit.enemies){
            exit.rememberPursuitTarget(e,exit.player);
            e.boarChargeCd=10;
            e.detour.target=exit.player;
        }
        exit.enemies[0].detour.turns={{54.4834671f,77.7211685f},{54.5692062f,77.6753693f},
                                      {56.8192062f,75.4253693f}};
        exit.enemies[1].detour.turns={{54.1748734f,77.5096817f},{56.7998734f,74.8846817f}};
        const V out=normalized(ridge::BridgeA-ridge::BridgeB);
        bool crossed[2]{},legal=exit.walkable(exit.player)&&separatedEnemies(exit);
        for(int frame=0;frame<3*hz&&!(crossed[0]&&crossed[1]);++frame){
            exit.update(1.f/hz,{},false);
            legal&=separatedEnemies(exit,.0002f);
            for(size_t i=0;i<2;++i){
                const auto& e=exit.enemies[i];
                legal&=exit.enemyPositionClear(e.pos,e.radius(),0);
                crossed[i]|=ridge::dot(e.pos-ridge::BridgeA,out)>.55f;
            }
        }
        check(legal&&crossed[0]&&crossed[1],"the leader takes the clear exit instead of reversing into the queue");
    }

    // Let the group catch up on the deck, double back through it, then
    // cross again. A stale lateral detour used to pin the leader at A.
    struct Rank {int type,back,across;};
    enum class Turn { Entrance, FirstSpan, LastSpan, OppositeSpan, OppositeLast };
    auto turnBack=[](int hz,std::initializer_list<Rank> pack,Turn route=Turn::Entrance,
                      float rail=0,bool specials=false,unsigned seed=147931){
        const bool atBank=route==Turn::Entrance,far=route==Turn::LastSpan||route==Turn::OppositeLast;
        const bool reverse=route==Turn::OppositeSpan||route==Turn::OppositeLast;
        const V entry=reverse?ridge::BridgeB:ridge::BridgeA,exit=reverse?ridge::BridgeA:ridge::BridgeB;
        const V alongDeck=normalized(exit-entry),acrossDeck{-alongDeck.y,alongDeck.x};
        Game g(seed);g.activateField(WorldLocation::Ridge);
        g.ridgeLight={true,true,true};g.hp=50000;g.enemies.clear();
        g.player=entry-alongDeck*.46f;
        for(auto rank:pack){
            const V at=entry-alongDeck*(2.f+rank.back*.265f)+acrossDeck*(rank.across*.26f);
            auto e=g.makeEnemy(300+int(g.enemies.size()),rank.type,at);
            if(!specials)e.boarChargeCd=e.boulderCd=e.abilityCd=e.eruptionCd=e.keeperRootsCd=e.sandPrisonCd=99;
            check(g.enemyPositionClear(at,e.radius())&&g.canSeePlayer(e),"turnaround pack starts clear and in sight");
            g.enemies.push_back(e);
        }
        bool legal=separatedEnemies(g),chasing=true;
        const float span=distance(ridge::BridgeA,ridge::BridgeB);
        const float stops[]={atBank?2.45f:(far?span-1.6f:7.f),
                             atBank?-1.27f:(far?span-8.f:.36f),span+4.1f};
        std::vector<bool> passed(pack.size());
        int leg=0;
        size_t count=0;
        for(int frame=0;frame<60*hz&&(leg<3||count<pack.size());++frame){
            const float x=ridge::dot(g.player-entry,alongDeck);
            if(leg<3&&(x-stops[leg])*(leg==1?-1.f:1.f)>=0)++leg;
            const bool moving=leg<3&&frame%hz<.36f*hz;
            V direction=alongDeck*(leg==1?-1.f:1.f);
            if(rail!=0){
                const float along=std::clamp(std::min(x-.43f,span-x-.43f)/1.83f,0.f,1.f);
                const float offset=ridge::dot(g.player-entry,acrossDeck);
                direction=normalized(direction+acrossDeck*std::clamp((rail*along-offset)*2.5f,-1.f,1.f));
            }
            g.update(1.f/hz,moving?direction:V{},false);
            g.sounds.clear();
            legal&=g.walkable(g.player)&&separatedEnemies(g,.0002f);
            for(size_t i=0;i<pack.size();++i){
                const auto& e=g.enemies[i];
                legal&=g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
                if(passed[i])continue;
                chasing&=e.behavior==EnemyBehavior::Chase;
                if(leg>=2&&ridge::dot(e.pos-exit,alongDeck)>.55f){passed[i]=true;++count;}
            }
        }
        check(legal&&leg==3,"the hero can turn through the queue without clipping");
        check(chasing&&count==pack.size(),"a double turn cannot leave pursuers wedged at the first post");
    };
    turnBack(60,{{SlateIbex,2,0},{FrostLynx,0,6},{ShardHedgehog,0,-6},{SlateIbex,0,12},
                 {ShardHedgehog,0,-11},{FrostLynx,5,-5}},Turn::Entrance,0,false,12593);
    turnBack(20,{{ShardHedgehog,2,0},{SlateIbex,0,6},{ShardHedgehog,0,-5},{FrostLynx,0,-10},
                 {SlateIbex,0,13},{FrostLynx,7,0},{ShardHedgehog,5,-5},{SlateIbex,0,-16},
                 {ShardHedgehog,6,5},{FrostLynx,5,10},{SlateIbex,13,0}},Turn::Entrance,0,false,12593);
    // At the rail a lynx has priority at the merge, but turns slightly
    // towards the flank of the ibex waiting to let it through.
    const std::initializer_list<Rank> railPack={{SlateIbex,2,0},{FrostLynx,0,6},{ShardHedgehog,0,-6},{SlateIbex,0,12},
                 {ShardHedgehog,0,-11},{FrostLynx,5,-5},{SlateIbex,6,5},{FrostLynx,0,-16},
                 {ShardHedgehog,8,-1},{SlateIbex,13,1},{ShardHedgehog,6,11},{FrostLynx,5,-14},
                 {SlateIbex,11,-6},{FrostLynx,5,16}};
    turnBack(45,railPack,Turn::Entrance,93*.01f);
    // The aligned lynx must not yield to the hedgehog that has just
    // stopped beside it to let it take the first step between the posts.
    turnBack(30,railPack);
    // Opposite rail. The forward lane narrows while two bodies meet.
    turnBack(90,railPack,Turn::Entrance,-1.15f);
    // This turn leaves a hedgehog with a stale detour a fraction of
    // a step behind the entrance, just outside the merging strip.
    turnBack(60,{{ShardHedgehog,2,0},{SlateIbex,0,6},{ShardHedgehog,0,-5},{FrostLynx,0,-10},
                 {SlateIbex,0,13},{FrostLynx,7,0},{ShardHedgehog,5,-5},{SlateIbex,0,-16},
                 {ShardHedgehog,6,5}},Turn::FirstSpan,-1.15f,true);
    turnBack(20,{{SlateIbex,2,0},{FrostLynx,0,6},{ShardHedgehog,0,-6},{SlateIbex,0,12},
                 {ShardHedgehog,0,-11},{FrostLynx,5,-5},{SlateIbex,6,5}},Turn::FirstSpan,-1.15f,true);
    // From B, a lynx standing on the bank must make room for the
    // hedgehog that has already lined up with the planks.
    turnBack(45,{{SlateIbex,2,0},{FrostLynx,3,6},{ShardHedgehog,4,-6},{SlateIbex,0,-15},
                 {ShardHedgehog,8,0},{FrostLynx,5,11},{SlateIbex,9,6},{FrostLynx,9,-5},
                 {ShardHedgehog,6,-11}},Turn::OppositeSpan,-93*.01f);
    // The leading ibex must be able to step off the narrowing shoulder
    // even when a second ibex is only a hair's breadth behind it.
    turnBack(60,{{SlateIbex,2,0},{FrostLynx,3,6},{ShardHedgehog,4,-6},{SlateIbex,0,-15},
                 {ShardHedgehog,8,0},{FrostLynx,5,11},{SlateIbex,9,6},{FrostLynx,9,-5},
                 {ShardHedgehog,6,-11},{SlateIbex,14,0},{ShardHedgehog,8,15},{FrostLynx,11,-10},
                 {SlateIbex,13,11},{FrostLynx,15,-6}},Turn::OppositeLast,-79*.01f,true,778967);
    // A turn at the opposite landing wedges the lynx between the
    // bank and an ibex. The rest of the queue must leave turning room.
    turnBack(20,{{ShardHedgehog,2,0},{SlateIbex,4,6},{ShardHedgehog,0,-5},{FrostLynx,7,0},
                 {SlateIbex,0,-15},{FrostLynx,5,-5},{ShardHedgehog,6,-10},{SlateIbex,6,12},
                 {ShardHedgehog,12,0},{FrostLynx,10,5},{SlateIbex,11,-6},{FrostLynx,9,-14}},
             Turn::OppositeSpan,-1.15f,true);
    // After turning at the rail the leading hedgehog must leave the
    // bank before it narrows, even when the ibex is right behind it.
    turnBack(45,railPack,Turn::FirstSpan,93*.01f);
    const std::initializer_list<Rank> centrePack={{ShardHedgehog,2,0},{SlateIbex,0,6},{ShardHedgehog,0,-5},{FrostLynx,0,-10},
                 {SlateIbex,0,13},{FrostLynx,7,0},{ShardHedgehog,5,-5},{SlateIbex,0,-16},
                 {ShardHedgehog,6,5},{FrostLynx,5,10},{SlateIbex,13,0},{FrostLynx,10,-5},
                 {ShardHedgehog,5,-13},{SlateIbex,11,7}};
    // An ibex caught between two neighbours can enter at a slight
    // angle without first squeezing sideways onto the exact mark.
    turnBack(90,centrePack);
    // Near the far end, the last arrivals rely on a shared sighting.
    // Keep charges and volleys enabled this time.
    turnBack(90,centrePack,Turn::LastSpan,0,true);
    // A wide pack fills the bank after two turns and several charges.
    // Once clear of the posts the leaders must spread out for the ibex.
    turnBack(90,centrePack,Turn::LastSpan,-1.15f,true);
    // When the front rank surrounds the hero, going back over the
    // bridge to circle it would block the followers still crossing.
    const std::initializer_list<Rank> flankPack={{FrostLynx,2,0},{ShardHedgehog,0,5},{SlateIbex,0,-6},{ShardHedgehog,0,10},
                 {FrostLynx,0,-12},{SlateIbex,8,0},{FrostLynx,5,5},{ShardHedgehog,0,15},
                 {SlateIbex,5,12},{ShardHedgehog,6,-6},{FrostLynx,5,-14},{SlateIbex,11,6},
                 {FrostLynx,11,-5},{ShardHedgehog,14,0}};
    turnBack(60,flankPack,Turn::FirstSpan,0,true);
    // The line behind the front rank must reach dry ground even
    // when the first two pursuers keep exchanging places.
    turnBack(45,flankPack,Turn::LastSpan,-93*.01f);
    // When the front rank surrounds the hero, an ibex without its own
    // detour should keep its side instead of turning across the exit.
    turnBack(45,flankPack,Turn::LastSpan,-1.15f,true);

    // Formation reverses at the far landing. A neighbour pushes
    // the last ibex half a step beyond the end of the queue.
    turnBack(45,{{SlateIbex,2,0},{FrostLynx,3,6},{ShardHedgehog,4,-6},{SlateIbex,0,-15},
                 {ShardHedgehog,8,0},{FrostLynx,5,11},{SlateIbex,9,6},{FrostLynx,9,-5},
                 {ShardHedgehog,6,-11},{SlateIbex,14,0},{ShardHedgehog,8,15},{FrostLynx,11,-10},
                 {SlateIbex,13,11},{FrostLynx,15,-6}},Turn::OppositeSpan,-79*.01f,true,778967);

    // A follower pushes the lynx beyond its turn. The next leg fits.
    turnBack(30,{{FrostLynx,2,0},{ShardHedgehog,0,-5},{SlateIbex,4,6},{ShardHedgehog,7,0},
                 {FrostLynx,5,-5},{SlateIbex,0,-15},{FrostLynx,5,12},{ShardHedgehog,6,-10},
                 {SlateIbex,13,0},{ShardHedgehog,10,5},{FrostLynx,10,-7},{SlateIbex,11,11}},
                 Turn::OppositeSpan,93*.01f);
    // A short retreat makes the old attack spot useless at the exit.
    turnBack(90,{{FrostLynx,2,0},{ShardHedgehog,0,5},{SlateIbex,0,-6},{ShardHedgehog,0,10},
                 {FrostLynx,0,-12},{SlateIbex,8,0},{FrostLynx,5,5},{ShardHedgehog,0,15},
                 {SlateIbex,5,12}},Turn::LastSpan,1.15f);
    // A stuck hedgehog needs the queue to stop pressing it against
    // the rail for a moment when it turns after firing a volley.
    turnBack(30,{{ShardHedgehog,2,0},{SlateIbex,0,6},{ShardHedgehog,0,-5},{FrostLynx,0,-10},
                 {SlateIbex,0,13},{FrostLynx,7,0},{ShardHedgehog,5,-5},{SlateIbex,0,-16},
                 {ShardHedgehog,6,5},{FrostLynx,5,10},{SlateIbex,13,0},{FrostLynx,10,-5}},
                 Turn::FirstSpan,-1.15f,true);

    // Two hedgehogs and a lynx meet abreast at a narrowing bank.
    turnBack(45,{{SlateIbex,2,0},{FrostLynx,0,6},{ShardHedgehog,0,-6},{SlateIbex,0,12},
                 {ShardHedgehog,0,-11},{FrostLynx,5,-5},{SlateIbex,6,5}},Turn::FirstSpan,93*.01f);

    // A diagonal step toward the centre line can face a trailing
    // neighbour. Only the body ahead is entitled to brake the queue.
    g=Game(147931);g.activateField(WorldLocation::Ridge);
    g.ridgeLight={true,true,true};g.player=ridge::BridgeB+axis*4.1f;
    const V first=ridge::BridgeA+axis*2.7f-side*.5f;
    const float gap=2.f*enemyInfo(ShardHedgehog).radius+.005f;
    const V second=first-axis*.22f+side*std::sqrt(gap*gap-.22f*.22f);
    g.enemies={g.makeEnemy(300,ShardHedgehog,first),g.makeEnemy(301,ShardHedgehog,second)};
    for(auto& e:g.enemies){
        e.behavior=EnemyBehavior::Chase;e.patrolGoal=g.player;e.patrolGoalActive=true;
        check(g.enemyPositionClear(e.pos,e.radius(),0),"the diagonal step starts on the deck");
    }
    const V v=g.chaseVelocity(g.enemies.front(),axis*.6f+side*.8f,1.8f,1.f/30,false);
    g.moveEnemies(1.f/30,{v,V{}});
    check(ridge::dot(g.enemies.front().pos-first,axis)>0&&separatedEnemies(g,.0002f),
          "the rear pursuer cannot pin the front pursuer across the lane");

    // Opposing posts and compound tree bases can block both halves of a
    // radial correction. Check the actual clearance after each update.
    auto squeeze=[&](Spawn a,Spawn b,V va,V vb){
        g.enemies={g.makeEnemy(300,a.type,a.pos),g.makeEnemy(301,b.type,b.pos)};
        for(auto& e:g.enemies){
            check(g.enemyPositionClear(e.pos,e.radius()),"opposing pair starts clear of terrain");
            e.behavior=EnemyBehavior::Chase;
        }
        bool legal=separatedEnemies(g);
        for(int f=0;f<30;f++){
            g.moveEnemies(1.f/60,{va,vb});
            legal&=separatedEnemies(g,.0002f);
            for(const auto& e:g.enemies)legal&=g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
        }
        check(legal,"pinned pursuers stay separate and clear of all neighbouring supports");
    };
    squeeze({FrostLynx,{69.0314026f,64.4680328f}},{FrostLynx,{70.2699051f,63.9859772f}},
            axis*1.3f,axis*-1.75f);
    g.activateField(WorldLocation::Forest);
    squeeze({0,{102.779991f,82.880661f}},{1,{104.055138f,83.0886765f}},
            {.873453617f,-1.63082147f},{-1.22755635f,2.29196525f});
    squeeze({6,{128.471481f,91.7297897f}},{5,{127.119484f,91.7341766f}},
            {-1.70677495f,.713736296f},{2.58322692f,-1.08024955f});
    // A valid close contact used to turn into a growing overlap when
    // a trunk pushed a restored pair apart from the scenery again.
    g=Game(91338);g.activateField(WorldLocation::Forest);
    squeeze({6,{123.207741f,114.864235f}},{1,{123.297409f,113.575348f}},
            {1.76462269f,-.555523694f},{-2.48001003f,.78073597f});
}

void pursuitTests(){
    {
        // The scorpion can strike across a bend, but cannot move its
        // whole body any closer during recovery.
        Game g(919386);g.activateField(WorldLocation::Desert);
        g.player={9.97903538f,122.679207f};
        g.enemies={g.makeEnemy(30991,8,{9.72768307f,124.188316f})};
        auto& e=g.enemies.front();
        g.rememberPursuitTarget(e,g.player);
        e.attack=.8f;
        const float reach=g.normalAttackRange(e);
        check(g.blockedMeleeApproach(e,distance(e.pos,g.player),reach)&&g.canSeePlayer(e),
              "the scorpion reaches the hero's edge from a blocked approach");
        for(int i=0;i<20;i++)g.update(1.f/60,{},false);
        check(e.detour.inspected&&e.windup==0&&distance(e.pos,e.home)<.001f,
              "recovery holds a verified firing position without repeated searches");
        auto moved=g;
        moved.player={9.9036665f,122.836029f};
        moved.update(1.f/60,{},false);
        check(!moved.enemies.front().detour.inspected||distance(moved.enemies.front().detour.target,g.player)>.01f,
              "moving the hero invalidates the previously checked position");
        for(int i=0;i<60&&e.windup<=0;i++)g.update(1.f/60,{},false);
        check(e.windup>0,"resting at a bank does not prevent the next attack");
    }
    {
        Game g(27642);g.activateField(WorldLocation::Ridge);
        g.ridgeLight={true,true,true};
        const V recent{68.3911743f,60.6843796f},old{68.4947586f,61.4683952f};
        g.player=recent;
        g.enemies={g.makeEnemy(30451,EclipseMoth,{71.1784744f,62.8374405f}),
                   g.makeEnemy(30453,SlateIbex,{72.2519302f,61.3841553f})};
        auto& leader=g.enemies.front();auto& rear=g.enemies.back();
        g.rememberPursuitTarget(leader,recent);g.rememberPursuitTarget(rear,old);
        check(g.nearCrossing(leader)&&!g.canSeePlayer(leader)&&!g.canSeePlayer(rear)&&
              g.clearEnemySegment(leader.pos,rear.pos,0),"a post hides the hero from two nearby pursuers");
        g.followBridgeTrail(leader);
        check(distance(leader.patrolGoal,recent)<.0001f,"a follower cannot replace a direct sighting with a stale hint");
    }
    {
        Game g(12593);g.activateField(WorldLocation::Ridge);
        g.ridgeLight={true,true,true};
        const V axis=normalized(ridge::BridgeB-ridge::BridgeA),side{-axis.y,axis.x};
        g.player=ridge::BridgeA+axis*2.9238f;
        g.enemies={g.makeEnemy(303,SlateIbex,ridge::BridgeA-axis*1.23468f+side*2.49582f),
                   g.makeEnemy(312,SlateIbex,ridge::BridgeA-axis*.73461f+side*.01357f)};
        auto& last=g.enemies.front();auto& witness=g.enemies.back();
        const V goal=ridge::BridgeA+axis*2.88835f;
        g.rememberPursuitTarget(last,goal);g.rememberPursuitTarget(witness,g.player);
        check(!g.canSeePlayer(last)&&g.canSeePlayer(witness)&&g.clearEnemySegment(last.pos,witness.pos,0),
              "only the neighbour between the posts sees the stationary hero");
        last.patrolWait=.25f;last.detour.queueDelay=20.f;
        g.followBridgeTrail(last);
        check(last.patrolWait>1&&distance(last.patrolGoal,goal)<.0001f&&last.detour.queueDelay==20.f,
              "an eyewitness can confirm the same spot after a long queue without restarting the route");
        last.patrolWait=.25f;
        g.player=ridge::Arrival;
        g.followBridgeTrail(last);
        check(last.patrolWait==.25f,"the same stale sighting cannot keep a queue alive");
    }
    // A broad ibex can only stand at the near edge of a last sighting on
    // this bank. Replanning the same final step once per collision slice
    // used to refresh its memory forever, even with no visible target.
    // Depending on the approach, the planner can report a last waypoint at
    // the current feet or an empty route to the same position.
    auto checkLedge=[](int seed,V hidden,V last,V ledge){
        Game field(seed,Difficulty::Hard);
        field.activateField(WorldLocation::Ridge);
        field.ridgeLight={true,true,true};
        field.player=hidden;
        field.enemies={field.makeEnemy(5003,SlateIbex,ledge)};
        const auto& ibex=field.enemies.front();
        check(field.walkable(hidden)&&field.walkable(last)&&field.enemyPositionClear(ledge,ibex.radius(),0)&&
              field.canSeePlayer(ibex,last)&&!field.canSeePlayer(ibex),"ridge ledge separates the hero from the last sighting");
        for(int hz:{20,30,60,144,240}){
            auto g=field;
            auto& e=g.enemies.front();
            g.rememberPursuitTarget(e,last);
            for(int i=0;i<hz;i++)g.update(1.f/hz,{},false);
            check(e.behavior==EnemyBehavior::Chase&&distance(e.pos,ledge)<.002f&&
                  e.patrolWait<g.pursuitMemory(e)-.8f&&e.windup==0,
                  "an unseen last waypoint costs time, without a strike through cover");
            auto hiddenRun=g;
            for(int i=0;i<hz*4;i++)hiddenRun.update(1.f/hz,{},false);
            check(hiddenRun.enemies.front().behavior!=EnemyBehavior::Chase&&hiddenRun.hp==field.hp,
                  "a fully investigated last sighting expires");
            g.player=last;
            for(int i=0;i<hz&&e.windup==0;i++)g.update(1.f/hz,{},false);
            check(e.windup>0&&e.behavior==EnemyBehavior::Chase,"reappearing at the ledge resumes the attack");
        }
    };
    checkLedge(12593,{59.88233566f,82.08826447f},{60.2668304f,81.5362854f},{58.7831421f,80.4839401f});
    checkLedge(285921,{59.88236237f,82.08823395f},{60.2283707f,81.6008759f},{58.7907257f,80.4864578f});

    // After losing sight near a rift, Varkhor can get inside his windup
    // distance but not close the final gap used to inspect an empty spot.
    {
        Game field(496114);
        field.activateField(WorldLocation::Volcano);
        constexpr V hidden{11.2646141f,50.4034119f},last{12.0825987f,49.5503387f};
        constexpr V origin{13.4793606f,51.8074799f};
        field.player=hidden;
        field.enemies={field.makeEnemy(30631,VolcanoBossType,origin)};
        const auto& boss=field.enemies.front();
        check(field.walkable(hidden)&&field.walkable(last)&&field.enemyPositionClear(origin,boss.radius(),0)&&
              field.canSeePlayer(boss,last)&&!field.canSeePlayer(boss),"a rift hides the player after a sighting");
        for(int hz:{20,60,144,240}){
            Game g=field;
            auto& e=g.enemies.front();
            g.rememberPursuitTarget(e,last);
            for(int i=0;i<3*hz;++i)g.update(1.f/hz,{},false);
            check(e.behavior==EnemyBehavior::Chase&&distance(e.pos,last)<g.normalAttackRange(e)&&
                  e.patrolWait<g.pursuitMemory(e)-.65f&&e.windup==0,
                  "investigating a hidden player inside the boss reach uses pursuit memory");
            auto hiddenRun=g;
            for(int i=0;i<5*hz;++i)hiddenRun.update(1.f/hz,{},false);
            check(hiddenRun.enemies.front().behavior!=EnemyBehavior::Chase&&hiddenRun.hp==field.hp,
                  "a boss finishes an investigation without hitting through cover");
            g.player=last;
            for(int i=0;i<hz&&e.windup==0;i++)g.update(1.f/hz,{},false);
            check(e.windup>0&&e.behavior==EnemyBehavior::Chase,"the boss can still punish an exposed player");
        }
    }

    // A tangent chosen around a circular obstruction is slightly farther
    // out than a lattice endpoint. Both must count as a completed search.
    for(const bool forest:{true,false}){
        Game g(529041);
        if(!forest)g.activateField(WorldLocation::Desert);
        const V at=forest?V{87.2656326f,35.22435f}:V{104.547897f,8.47056007f};
        const V last=forest?V{85.3867493f,40.6643753f}:V{107.408798f,8.22058487f};
        g.player=forest?V{84.4081345f,39.9289169f}:V{107.311249f,7.17105007f};
        g.enemies={g.makeEnemy(56,forest?3:8,at)};
        auto& e=g.enemies.front();
        check(g.canSeePlayer(e,last)&&!g.canSeePlayer(e),"the hero walked behind cover");
        g.rememberPursuitTarget(e,last);
        for(int i=0;i<9*60&&e.behavior==EnemyBehavior::Chase;++i)g.update(1.f/60,{},false);
        check(e.behavior!=EnemyBehavior::Chase&&g.hp==g.maxHp(),"a tangent detour does not restart at its last step");
    }

    // A broad body may need a second approach from the first vantage
    // point before the hidden hero is visible. Do not stop a stride early.
    {
        Game g(27642);
        g.activateField(WorldLocation::Volcano);
        constexpr V origin{126.525742f,119.651421f},last{125.885178f,122.953262f};
        g.player={127.763916f,123.461395f};
        g.enemies={g.makeEnemy(56,VolcanoBossType,origin)};
        auto& e=g.enemies.front();
        check(g.canSeePlayer(e,last)&&!g.canSeePlayer(e),"the first corner hides the hero");
        g.rememberPursuitTarget(e,last);
        for(int i=0;i<8*48&&!e.windup;++i)g.update(1.f/48,{},false);
        check(g.canSeePlayer(e)&&e.windup>0,"a second approach exposes the hidden hero");
    }
    packPursuitTests();
    {
        // A sighting tucked against a trunk fits the hero, but the centre
        // of a drake cannot get within a quarter tile of it from any side.
        Game base(14606);
        base.props={{{15,15},1,1}};
        base.shrines={};
        const V last{15-propRadius(1)-HeroBodyRadius-.01f,15};
        const V at=last-V{1.20f,0};
        base.player={15+propRadius(1)+.5f,15};
        auto drake=base.makeEnemy(2023,EmberDrakeType,at);
        base.rememberPursuitTarget(drake,last);
        base.enemies={drake};
        check(base.walkable(last)&&base.walkable(base.player)&&!base.canSeePlayer(drake)&&
              base.enemyPositionClear(at,drake.radius())&&base.clearEnemySegment(at,last,0),
              "the last sighting is visible while the hero is hidden behind the tree");
        for(int hz:{20,60,144}){
            Game g=base;
            g.update(1.f/hz,{},false);
            const auto& e=g.enemies.front();
            check(e.behavior==EnemyBehavior::Chase&&!e.detour.unreachable&&e.pos.x>at.x&&
                  g.enemyPositionClear(e.pos,e.radius(),0)&&distance(e.patrolGoal,last)<.0001f,
                  "a large pursuer approaches the last sighting without tracking through cover or giving up");
        }
        drake.patrolGoal={11,15};
        check(base.searchGap(drake)==.25f,"a clear sighting retains the usual search radius");
    }
    {
        // Reproduced during a fourteen-body pursuit. The former alternation
        // created a detour on one substep and threw it away on the next.
        Game g(147931);
        g.activateField(WorldLocation::Ridge);
        g.ridgeLight={true,true,true};
        g.player={56.9989433f,74.2657928f};
        const V at{55.75f,76.375f},motion=g.player-V{56.9965744f,74.2733078f};
        g.enemies={g.makeEnemy(301,SlateIbex,at)};
        auto& e=g.enemies.front();
        g.rememberPursuitTarget(e,g.player);
        check(g.canSeePlayer(e)&&g.clearEnemySegment(at,ridge::BridgeA,e.radius()),
              "a wide pursuer has a clear line to the bridge entrance");
        const auto v=g.pursuitVelocity(e,1.f/480,g.normalAttackRange(e),true,motion);
        check(e.detour.turns.empty()&&length(v)>0&&ridge::dot(normalized(v),normalized(ridge::BridgeA-at))>.999f,
              "align to the opening while the rail obstructs the approach, even without a stale detour");
    }
    {
        // The large dune cannot put its centre 1.90 tiles from the very
        // corner. There is still a legal stance within its actual impact.
        Game base(12593);
        base.activateField(WorldLocation::Desert);
        base.player={MapWalkMin,MapWalkMin};
        const V at{5.0157795f,3.14756346f};
        auto dune=base.makeEnemy(DesertBossId,DesertBossType,at);
        dune.sandPrisonCd=SandPrisonInterval;
        base.enemies={dune};
        check(base.walkable(base.player)&&base.canSeePlayer(dune)&&base.enemyPositionClear(at,dune.radius()),
              "the corner and the dune's approach are both playable");
        for(int hz:{20,60,144}){
            Game g=base;
            bool clear=true,windup=false;
            for(int i=0;i<5*hz&&g.hp==base.hp;i++){
                const V from=g.enemies.front().pos;
                g.update(1.f/hz,{},false);
                const auto& e=g.enemies.front();
                clear&=g.enemyPositionClear(e.pos,e.radius()-.0002f,0)&&
                       g.clearEnemySegment(from,e.pos,e.radius()-.0002f);
                if(e.windup>0){
                    windup=true;
                    clear&=distance(e.pos,g.player)<LargeBossMeleeReach&&g.clearStrikeLane(e,e.pos,g.player);
                }
            }
            check(windup&&clear&&g.hp<base.hp,"the dune attacks a cornered archer without crossing the map boundary");
        }
        base.player={15,15};base.props.clear();
        dune.pos={17,15};
        check(!base.blockedMeleeApproach(dune,2,Game::LargeBossWindupRange)&&
              !base.blockedMeleeApproach(dune,LargeBossMeleeReach,Game::LargeBossWindupRange),
              "open ground and the impact boundary never extend the dune's windup range");
    }
    {
        // A lynx and an ibex can fit abreast with nearly no slack. Turning
        // both towards the middle at once used to cancel both steps.
        Game base(147931);
        base.activateField(WorldLocation::Ridge);
        base.ridgeLight={true,true,true,true,true};
        base.level=15;base.attributes[int(Attribute::Vitality)]=20;base.hp=base.maxHp();
        const V axis=normalized(ridge::BridgeA-ridge::BridgeB),side{-axis.y,axis.x};
        // A step parallel to the diagonal deck can round the clearance
        // down to zero, in particular on the other half of the bridge.
        struct Lane {float at,offset;};
        for(Lane lane:std::array<Lane,3>{{{5.47f,1.15f},{12,-1.15f},{12,-.95f}}})
        for(float lead:{-.08f,.08f})for(bool reverse:{false,true})for(int hz:{20,60}){
            Game g=base;
            const V middle=ridge::BridgeB+axis*lane.at;
            g.player=middle+axis*4.5f+side*lane.offset;
            g.enemies={g.makeEnemy(5000,FrostLynx,middle+side*.79995f+axis*lead),
                       g.makeEnemy(5001,SlateIbex,middle-side*.65995f)};
            if(reverse)std::swap(g.enemies[0],g.enemies[1]);
            bool clear=g.walkable(g.player)&&separatedEnemies(g);
            for(auto& e:g.enemies){
                e.boarChargeCd=e.abilityCd=10;
                clear&=g.canSeePlayer(e)&&g.enemyPositionClear(e.pos,e.radius());
            }
            int landed=0;
            for(int i=0;i<7*hz&&landed<2;i++){
                const float hp=g.hp;
                g.update(1.f/hz,{},false);
                clear&=separatedEnemies(g,.0002f);
                for(auto& e:g.enemies)if(e.alive){
                    clear&=g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
                    if(g.hp<hp&&e.strike>0){++landed;g.hit(e,50000);}
                }
            }
            check(clear&&landed==2,"both animals can close in and strike in turn without pushing each other over a rail");
        }
    }
    {
        // Stepping off the centre line to reach a hero beside the rail
        // must never reverse the previous stride back to the merge point.
        struct Landing {int type;V start,target;};
        constexpr Landing trials[]={
            {SlateIbex,{53.891754f,77.016823f},{56.169525f,75.064446f}},
            {SlateIbex,{54.269978f,76.824333f},{56.618252f,73.955429f}},
            {EclipseMoth,{53.977123f,76.482674f},{57.261452f,73.707047f}},
            {EclipseMoth,{72.375389f,62.622490f},{67.901199f,67.313614f}}
        };
        Game base(12593);
        base.activateField(WorldLocation::Ridge);
        base.ridgeLight={true,true,true,true,true};
        for(auto c:trials)for(int hz:{20,25,60,144}){
            Game g=base;
            g.player=c.target;
            g.enemies={g.makeEnemy(5000,c.type,c.start)};
            auto& e=g.enemies.front();
            e.boarChargeCd=e.abilityCd=10;
            bool clear=g.walkable(g.player)&&g.canSeePlayer(e)&&g.enemyPositionClear(c.start,e.radius());
            for(int i=0;i<6*hz&&g.hp==base.hp;i++){
                const auto from=e.pos;
                g.update(1.f/hz,{},false);
                clear&=g.clearEnemySegment(from,e.pos,e.radius()-.00025f)&&!e.detour.unreachable;
            }
            check(clear&&g.hp<base.hp,"a pursuer at the posts reaches the rail while its special attack is cooling down");
        }
    }
    {
        // Shoot the actual residents from gaps between rocks, cacti and
        // reeds. A clear ray by itself does not leave room for their feet.
        struct Ambush {int id;V archer;};
        const Ambush shots[]={
            {1003,{63,1.625f}}, {1027,{87,1.625f}}, {1083,{122,141.375f}},
            {1027,{86.729996f,9.042675f}}, {1027,{86.77408f,8.635424f}},
            {1021,{47.28266f,71.73878f}}, {1107,{54.93054f,141.29074f}},
            {1012,{19.78412f,45.96557f}}, {1018,{68.98856f,52.97851f}},
            {1024,{51.125f,71.625f}}, {1051,{24.4375f,94.625f}},
            {4022,{77.125f,46.125f}}
        };
        Game map;
        for(const auto shot:shots){
            map.activateField(shot.id==4022?WorldLocation::Swamp:WorldLocation::Desert);
            Game g=map;
            auto* resident=g.findEnemy(shot.id);
            check(resident&&g.walkable(shot.archer),"the ambush uses a resident and a legal firing position");
            const auto patrol=*resident;
            g.enemies={patrol};g.enemies.front().patrolWait=3.1f;
            g.player=shot.archer;
            check(g.quickTransfer({Place::Bag,4})&&g.beginBow(patrol.pos-g.player),"draw at the ambushed resident");
            g.bowDrawTime=BowDrawDuration;
            check(g.releaseBow(true),"fire from behind cover");
            bool clear=true;
            for(int step=0;step<400&&g.hp==g.maxHp();step++){
                g.update(.05f,{},false);
                clear&=g.enemyPositionClear(g.enemies.front().pos,patrol.radius()-.0002f,0);
            }
            check(clear,"the approach stays clear even between the two closest supports");
            check(g.enemies.front().hp<patrol.hp&&g.hp<g.maxHp(),"the resident can reach the archer and strike back");
        }
    }
    {
        // Lead the original scorpion around the sandstone, then spend the
        // full nocking and drawing time firing back from inside the bend.
        for(int hz:{20,25,60,120}){
            Game g(111523);
            g.activateField(WorldLocation::Desert);
            g.player={60.7111702f,39.9426651f};
            const V archer{62.0298615f,38.4389839f};
            const auto* resident=g.findEnemy(1018);
            check(resident&&g.walkable(archer)&&g.walkable(g.player)&&g.canSeePlayer(*resident),
                  "the scorpion sees the hero entering the sandstone bend");
            if(!resident)continue;
            const auto start=*resident;
            g.enemies={start};
            auto& e=g.enemies.front();
            check(g.quickTransfer({Place::Bag,4}),"equip the bow before drawing the pursuer in");
            bool clear=true;
            const auto advance=[&](float dt,V move){
                const V from=e.pos;
                g.update(dt,move,false);
                clear&=g.walkable(g.player)&&g.enemyPositionClear(e.pos,e.radius()-.0002f,0)&&
                       g.clearEnemySegment(from,e.pos,e.radius()-.0002f);
            };
            for(int i=0;i<hz&&distance(g.player,archer)>.0005f;i++){
                V to=archer-g.player;
                advance(std::min(1.f/hz,length(to)/WalkSpeed),normalized(to));
            }
            check(distance(g.player,archer)<.001f&&g.beginBow(e.pos-g.player),"the archer reaches the firing spot");
            for(int i=0;i<hz*3&&g.bowDrawing&&g.bowDrawTime<BowDrawDuration-.00001f;i++){
                g.aimBow(e.pos-g.player);
                advance(1.f/hz,{});
            }
            g.aimBow(e.pos-g.player);
            check(g.releaseBow(true),"fire the held arrow in the bend");
            const float hp=g.hp;
            for(int i=0;i<hz*12&&(g.hp==hp||e.hp==start.hp);i++)advance(1.f/hz,{});
            check(clear&&e.hp<start.hp&&g.hp<hp,"the skirting scorpion takes a hit and can return it on legal ground");
        }
    }
    {
        // The hero stopped just after rounding a support. The final sighting
        // is either a few centimetres beyond a failed route or a saved
        // attempt at exactly the same point. Keep the real scenery.
        struct Chase {int seed;WorldLocation map;int type;V from,hero,last;};
        const Chase cases[]={
            {27341,WorldLocation::Desert,8,{86.49818f,116.21286f},{86.00063f,112.04841f},{85.78673f,111.86337f}},
            {376000,WorldLocation::Desert,8,{87.68310f,117.69443f},{83.74026f,115.44199f},{83.74026f,115.44199f}},
            {129731,WorldLocation::Desert,8,{53.55728f,139.18492f},{51.965f,141.2383f},{52.03484f,141.2383f}},
            {913653,WorldLocation::Desert,8,{17.0392704f,46.7702827f},{18.8069496f,46.1422806f},{18.77f,46.14f}},
            {913924,WorldLocation::Swamp,PeatToad,{31.75074f,41.48518f},{30.20868f,41.57862f},{30.12663f,41.56474f}},
            {129460,WorldLocation::Ridge,ShardHedgehog,{16.53064f,108.52549f},{19.75125f,105.84569f},{19.69133f,105.82368f}}
        };
        for(auto c:cases)for(int hz:{20,60,144}){
            Game g(c.seed);g.activateField(c.map);g.player=c.hero;
            g.enemies={g.makeEnemy(817,c.type,c.from)};
            auto& e=g.enemies.front();
            e.detour.unreachable=true;e.detour.target=c.last;e.detour.progressTime=.5f;
            const bool ranged=c.type==ShardHedgehog;
            check(g.walkable(g.player)&&g.canSeePlayer(e)&&g.enemyPositionClear(c.from,e.radius(),0),
                  "the narrow pursuit starts on legal ground in sight");
            if(ranged)check(!g.canAimEnemyAbility(e,c.from,c.hero),"a clear sightline can still block a volley");
            const float hp=g.hp;
            bool clear=true,warned=false;
            for(int i=0;i<20*hz&&g.hp==hp;++i){
                const V from=e.pos;
                g.update(1.f/hz,{},false);
                clear&=g.enemyPositionClear(e.pos,e.radius()-.0001f,0)&&
                       g.clearEnemySegment(from,e.pos,e.radius()-.0001f);
                if(ranged){
                    if(e.abilityBusy())warned|=g.canAimEnemyAbility(e,e.pos,g.player);
                }else if(e.windup>0)warned|=g.clearStrikeLane(e,e.pos,g.player)&&
                    distance(e.pos,g.player)<enemyInfo(c.type).attackReach+HeroBodyRadius;
            }
            check(clear&&warned&&g.hp<hp,"the pursuer rounds the full supports and attacks from a legal position");
        }
    }
    {
        // A wide tree cannot fit between these trunks. It must not reach
        // through them, but it can hit the hero after the hero comes out.
        Game g(112065);g.player={35.145134f,78.25672f};
        g.enemies={g.makeEnemy(817,7,{36.18395f,76.22842f})};
        auto& e=g.enemies.front();
        check(g.walkable(g.player)&&g.canSeePlayer(e)&&g.enemyPositionClear(e.pos,e.radius(),0),
              "the sheltered hero is visible through the trunks");
        const float hp=g.hp;
        for(int i=0;i<120;i++)g.update(1.f/60,{},false);
        check(g.hp==hp,"an unreachable hero cannot be struck through cover");
        for(V at:{V{35.3f,78.85f},V{36.64f,79.08f},V{36.97f,76.72f}}){
            for(int i=0;i<100&&g.hp==hp&&distance(g.player,at)>.005f;i++){
                const V step=at-g.player;
                g.update(std::min(1.f/60,length(step)/WalkSpeed),normalized(step),false);
            }
        }
        for(int i=0;i<300&&g.hp==hp;i++)g.update(1.f/60,{},false);
        check(g.hp<hp,"pursuit resumes after the hero leaves the narrow shelter");
    }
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
                // The AI can finish rounding the corner within this update.
                // A new last sighting requires a clear ray from the new feet.
                const bool found=g.canSeePlayer(e)&&distance(e.patrolGoal,g.player)<.001f;
                check(e.behavior==EnemyBehavior::Chase&&(distance(e.patrolGoal,seen)<.001f||found)&&e.windup==0,
                      "a hidden hero is searched for at the last sighting and cannot be hit through cover");
                if(g.canSeePlayer(e)&&(t.type==SandCobraType||t.type==SlateIbex))
                    check(found,"the pursuing enemy reacquires a visible hero within the step around cover");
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
        // A palm grazes the last step, although both endpoints are legal.
        // Do not chase an unwalkable chord forever with the wave on cooldown.
        Game desert;desert.activateField(WorldLocation::Desert);
        desert.player={86.729996f,9.042675f};
        for(V from:{V{85.204895f,9.16382313f},V{81.614502f,8.48146057f}})for(int hz:{20,60,144}){
            Game g=desert;
            g.enemies={g.makeEnemy(1027,CopperScarabType,from)};
            auto& e=g.enemies.front();e.abilityCd=30;
            const auto hp=g.hp;
            bool clear=true;
            for(int frame=0;frame<4*hz&&g.hp==hp;frame++){
                g.update(1.f/hz,{},false);
                clear&=g.enemyPositionClear(e.pos,e.radius(),0);
            }
            check(clear&&g.hp<hp&&!e.abilityCasts&&g.clearStrikeLane(e,e.pos,g.player)&&
                  distance(e.pos,g.player)<g.blockedMeleeLimit(e.type),
                  "the scarab can land a real melee hit between the palms");
        }
    }
    {
        // Behind this reed bed only a thin strip of shoreline lies in
        // range of the bell. The keeper must reach it and wait, not
        // patrol or plan the same zero-length step every frame.
        Game bank;bank.activateField(WorldLocation::Swamp);
        bank.player={77.125f,46.125f};
        for(int hz:{20,60,144}){
            Game g=bank;
            g.enemies={g.makeEnemy(4022,BellKeeper,{87,52})};
            auto& e=g.enemies.front();e.keeperRootsCd=60;e.abilityCd=6.7;
            const auto hp=g.hp;
            g.hit(e,1,DamageType::Physical,false,e.pos-g.player,HitSource::BowArrow,Kind::Arrow);
            bool chasing=true,waiting=false;
            for(int frame=0;frame<15*hz&&g.hp==hp;frame++){
                g.update(1.f/hz,{},false);
                chasing&=e.behavior==EnemyBehavior::Chase&&g.enemyPositionClear(e.pos,e.radius(),0);
                if(!e.abilityCasts&&e.abilityCd>0&&distance(e.pos,g.player)<=enemyAbilityProfile(e.type).maxRange&&
                   e.detour.turns.empty()&&g.canAimEnemyAbility(e,e.pos,g.player))waiting=true;
            }
            check(chasing&&waiting&&e.abilityCasts==1&&g.hp<hp,
                  "the keeper can wait for and land the wave on the last strip of shore");
        }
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
    // From the cliff behind the front brace only a sliver of the ibex
    // is exposed. It can reach the archer by rounding the other end.
    for(int hz:{20,60,120,165}){
        Game g(10731,Difficulty::Easy);
        g.activateField(WorldLocation::Ridge);
        g.ridgeLight.steps=true;
        g.player={60.40007f,78.91098f};
        g.enemies={g.makeEnemy(5003,SlateIbex,{55,80})};
        auto& e=g.enemies.front();
        e.pos={57.0798f,81.2916f};e.patrolWait=.6f;
        const V aim=e.pos-g.player;
        const V side=normalized(V{-aim.y,aim.x});
        check(g.walkable(g.player)&&distance(e.pos,e.home)<PatrolRadius&&
              g.enemyPositionClear(e.pos,e.radius())&&!g.canSeePlayer(e),
              "the ibex can patrol behind the bridge strut");
        g.equipment[0]=item(Kind::Bow);
        g.bag[0]=item(Kind::Arrow,0,50);
        check(g.beginBow(aim-side*(.9f*e.radius()),&e),"aim at the exposed flank");
        g.advanceAttackHold(BowDrawDuration+BowNockDuration+.01f);
        check(g.releaseBow(true),"fire past the near strut");
        const float hp=g.hp,life=e.hp;
        bool clear=true,around=false;
        for(int i=0;i<8*hz&&g.hp==hp;++i){
            g.update(1.f/hz,{},false);
            clear&=!ridge::bridgePostBlocked(e.pos,e.radius()-.0001f)&&!e.detour.unreachable;
            around|=!e.detour.turns.empty();
        }
        check(clear&&around&&e.hp<life&&g.hp<hp&&g.canSeePlayer(e),
              "the hit ibex rounds the brace and lands a legal strike");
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
