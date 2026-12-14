#pragma once

void pursuitTests(){
    // Recorded approaches to real chests, a fountain, the oasis and bridge landings.
    // Keep scenery intact and isolate one pursuer so a second enemy cannot push it past a corner.
    struct Trial {WorldLocation field;int type;V from,start,end;bool cover;};
    const V bridge{lavaCenter(0,48),48};
    const Trial trials[]={
        {WorldLocation::Forest,0,{9.15f,41},{14.48f,42.88f},{14.48f,41},true},
        {WorldLocation::Desert,8,{44,12.15f},{42.12f,17.48f},{44,17.48f},true},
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
        bool hidden=false,clear=true,attacked=false;
        V seen=g.player;
        check(g.canSeePlayer(e)&&g.enemyPositionClear(e.pos,e.radius()),"the pursuit starts on legal ground in sight");
        for(int frame=0;frame<8/dt;frame++){
            const V delta=t.end-g.player;
            if(t.cover&&frame&&length(delta)>.005f)g.move(normalized(delta)*std::min(.2f,length(delta)));
            const bool visible=g.canSeePlayer(e);
            if(visible)seen=g.player;
            g.update(dt,!t.cover&&length(delta)>.08f?normalized(delta):V{},false);
            clear&=g.walkable(g.player)&&g.enemyPositionClear(e.pos,e.radius()-.0002f,0);
            if(t.cover&&!visible){
                hidden=true;
                check(e.behavior==EnemyBehavior::Chase&&distance(e.patrolGoal,seen)<.001f&&e.windup==0,
                      "a hidden hero is searched for at the last sighting and cannot be hit through cover");
            }
            if(e.windup>0){attacked=g.canSeePlayer(e);break;}
        }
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
        bool rounded=false,clear=true;
        for(int i=0;i<350&&e.windup==0;i++){
            g.update(.05f,{},false);
            rounded|=std::abs(e.pos.y-15)>10;
            clear&=e.behavior==EnemyBehavior::Chase&&g.enemyPositionClear(e.pos,e.radius(),0);
        }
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
