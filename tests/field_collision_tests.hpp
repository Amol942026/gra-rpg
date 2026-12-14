#pragma once
void fieldCollisionTests(){
 for(auto realm:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge}){
  Game field;field.activateField(realm);
  for(const auto& e:field.enemies)for(const auto& chest:field.chests)if(chest.location==realm){
   check(distance(e.home,chest.pos)>=e.radius()+ChestRadius,"patrol anchors keep the whole body clear of treasure");
  }
  field.ridgeLight={true,true,true};
  for(auto& chest:field.chests)if(chest.location==realm){
   for(bool opened:{false,true}){
    chest.opened=opened;
    const V c=chest.pos;
    check(!field.enemyPositionClear(c,.4f)&&!field.clearEnemySegment(c-V{1.5f,0},c+V{1.5f,0},.4f),
          "closed and open chests block both AI placement and paths");
    int approaches=0;
    for(V dir:{V{1,0},V{-1,0},V{0,1},V{0,-1}}){
     Enemy e=field.makeEnemy(300,0,c+dir*1.6f);
     if(!field.enemyPositionClear(e.pos,e.radius())||!field.walkable(e.pos))continue;
     ++approaches;
     field.player=e.pos;
     field.move(dir*-3.2f);
     check(field.walkable(field.player)&&distance(field.player,c)>=ChestRadius+HeroBodyRadius&&
           distance(field.player,e.pos)<1.f,"a long movement cannot skip a chest or put the hero's feet inside");
     field.enemies={e};
     for(int frame=0;frame<8;++frame){
      field.moveEnemies(.05f,{dir*-3.f});
      check(distance(field.enemies[0].pos,c)>=ChestRadius+e.radius(),"ordinary enemy movement stops at the chest");
     }
    }
    check(approaches>0,"test reaches each actual chest");
   }
  }
  if(field.inDesert()){
   auto charger=field.makeEnemy(301,BoarType,DesertOasis-V{4,0});
   field.enemies.clear();
   check(field.chargeObstacleTime(charger,{8,0})<.15f,"charge stops at the near bank of the oasis");
   charger.pos=DesertFountains[0]-V{3,0};
   check(field.chargeObstacleTime(charger,{6,0})<.25f,"charge stops before the desert fountain");
  }
  if(field.inMarsh()){
   for(const auto& p:field.props)if(p.type==MarshFishingHut||p.type==MarshPropStart+5){
    const auto& supports=marsh_footprints::profiles[p.type-MarshPropStart];
    for(int i=0;i<supports.count;i++){
     const auto f=supports.feet[i];
     const float scale=p.type==MarshFishingHut?marsh::hutArtSize(p.size):p.size;
     const float u=(f.x-90)*scale/40,v=(f.y-208)*scale/20;
     const V foot=p.pos+V{u+v,v-u}*.5f;
     check(!field.walkable(foot)&&!field.enemyPositionClear(foot,.4f),"painted piles and net posts are solid at ground level");
    }
   }
   const V dir=normalized({1,-1});
   auto large=field.makeEnemy(302,7,marsh::MillSluice);
   large.pos=marsh::MillSluice+dir*(propRadius(MarshSluice)+large.radius()+.055f);
   check(field.enemyPositionClear(large.pos,large.radius()),"large creature can stand on the dry side of the sluice");
   field.enemies={large};
   for(int step=0;step<24;step++){
    field.moveEnemies(1.f/120,{dir*-3.2f});
    const V at=field.enemies.front().pos;
    check(!marsh::deep(at,large.radius())&&distance(at,marsh::MillSluice+V{.5f,-1.3f})>=large.radius()+.1f,
          "the sluice cannot displace an enemy into the pond or trap it inside a pier");
   }
  }
  if(field.inMarsh()||field.inRidge()){
   // A resting monster is pressed against a real bank / cliff by its neighbour.
   const V edge=field.inMarsh()?V{18,5.92786f}:V{105.6f,19};
   const V push=field.inMarsh()?V{0,1}:V{-1,0};
   auto a=field.makeEnemy(303,0,edge);
   auto b=field.makeEnemy(304,0,edge-push*(2*a.radius()+.003f));
   check(field.enemyPositionClear(a.pos,a.radius())&&field.enemyPositionClear(b.pos,b.radius()),"crowd starts on solid ground");
   field.enemies={a,b};
   for(int frame=0;frame<10;frame++){
    field.moveEnemies(.05f,{{},push*3});
    for(auto& e:field.enemies)check(field.enemyPositionClear(e.pos,e.radius(),0),"crowd cannot push a monster over an edge");
    check(distance(field.enemies[0].pos,field.enemies[1].pos)>=a.radius()+b.radius()-.001f,"neighbour yields at the edge");
   }
  }
 }
}
