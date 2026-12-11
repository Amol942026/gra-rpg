#pragma once
// Included inside Game. Each lock, light setting and inhabitant survives a return to the tower.
static void addHighlandBeasts(std::vector<Enemy>& residents,const std::vector<Prop>& scenery){
 struct Habitat { int type; V home; };
 static constexpr Habitat habitats[]={
  {FrostLynx,{31,108}},{ShardHedgehog,{39,100}},{FrostLynx,{49,85}},{ShardHedgehog,{56,78}},
  {FrostLynx,{78,62}},{ShardHedgehog,{83,54}},{ShardHedgehog,{100,79}},{FrostLynx,{98,38}}
 };
 for(int i=0;i<int(std::size(habitats));++i){
  const int id=5100+i;
  if(std::any_of(residents.begin(),residents.end(),[&](const Enemy& e){return e.id==id;}))continue;
  const auto [type,home]=habitats[i];
  const auto& info=enemyInfo(type);
  const auto fits=[&](V at){
   if(ridge::margin(at)<info.radius+.35f||ridge::Light{}.blocked(at,info.radius))return false;
   for(const auto& prop:scenery)if(distance(at,prop.pos)<info.radius+propRadius(prop.type)+.30f)return false;
   for(const auto& e:residents)if(distance(at,e.home)<info.radius+e.radius()+.55f)return false;
   return true;
  };
  V at=home;bool found=fits(at);
  for(int ring=1;!found&&ring<=12;++ring)for(int j=0;!found&&j<16;++j){
   const float angle=(j+.37f*i)*AnimationPi/8;
   at=home+V{std::cos(angle),std::sin(angle)}*(ring*.50f);found=fits(at);
  }
  if(!found)continue;
  const auto guardian=std::find_if(residents.begin(),residents.end(),[](const Enemy& e){return e.type==CopperOwl;});
  residents.insert(guardian,{id,type,at,at,info.health,info.health});
 }
}
void buildRidge(){
 props.clear();enemies.clear();forage.clear();
 props.push_back({ridge::Portal,13,1});
 props.push_back({ridge::Refuge,RidgeRefuge,1.76f});
 props.push_back({ridge::Dome,RidgeDome,2.50f});
 for(V p:ridge::Mirrors)props.push_back({p,RidgeMirror,.96f});
 props.push_back({ridge::Gate+V{-1.6f,-1.6f},RidgeGate,1.28f});
 props.push_back({ridge::Vault+V{1.8f,-2.8f},RidgeGate,.94f});
 auto resident=[&](V at,int type){
  const auto& info=enemyInfo(type);
  enemies.push_back({5000+int(enemies.size()),type,at,at,info.health,info.health});
 };
 resident({34,106},SlateIbex);resident({45.7f,89.8f},EclipseMoth);
 resident({52,82},SlateIbex);resident({55,80},SlateIbex);resident({72,62},EclipseMoth);
 resident({82,64},SlateIbex);resident({94,78},EclipseMoth);resident({95,42},EclipseMoth);
 resident(ridge::Arena,CopperOwl);
 addHighlandBeasts(enemies,props);
 props.push_back({ridge::Pass+V{-2.8f,-2.3f},RidgeCairn,1.f});
 props.push_back({ridge::Fork+V{2.8f,1.9f},RidgeMeridian,1.06f});
 props.push_back({ridge::Vault+V{-3,2},RidgeMeridian,.89f});
 for(int y=16;y<124;y+=3)for(int x=13;x<123;x+=3){
  const unsigned seed=hash(x+671,y+317);const V at{x+.2f+float(seed%191)*.012f,y+.2f+float((seed/191)%191)*.012f};
  if(ridge::margin(at)<.85f||ridge::road(at)<2.05f||distance(at,ridge::Arena)<7.8f||
     distance(at,ridge::Vault)<2.8f||distance(at,ridge::Arrival)<2.8f)continue;
  const int roll=(seed>>11)%100;
  const bool lower=at.y>65;
  if(roll>=(lower?66:46))continue;
  const int type=lower&&roll<16?RidgePine:lower&&roll<34?RidgeJuniper:roll<9?RidgeMeridian:
                 roll<(lower?42:19)?RidgeCairn:RidgeSchist;
  const float size=(type==RidgePine?.95f:type==RidgeJuniper?.78f:type==RidgeMeridian?.72f:.54f)+float((seed>>19)%39)*.014f;
  if(std::any_of(props.begin(),props.end(),[&](const Prop& p){return distance(at,p.pos)<(type==p.type?3.5f:2.f)+propRadius(p.type);})||
     std::any_of(enemies.begin(),enemies.end(),[&](const Enemy& e){return distance(at,e.home)<2.f;}))continue;
  props.push_back({at,type,size});
 }
 ridgeCreated=true;
}
bool canTravelRidge()const{return mageReachable()&&recoveredDawnFragments()>=4&&recoveredDawnPart(3);}
bool travelToRidge(){
 if(!canTravelRidge()||!activateField(WorldLocation::Ridge))return false;
 resetFieldArrival(ridge::Arrival);sound(Cue::TeleportArrival,player);
 say("Grań Zaćmienia. Za schroniskiem prowadzą w górę ślady dawnych astronomów.");return true;
}
bool useRidgePortal(){
 if(!inRidge()||distance(player,ridge::Portal)>2.8f||dead()||storyBlocked()||allocationRequired||rolling()||heroImmobilized())return false;
 enterMageTower();dawnQuest=DawnQuest::AtTower;sound(Cue::TeleportArrival,player);return true;
}
int ridgeMirrorAt(V p,float range)const{
 if(inRidge())for(int i=0;i<3;i++)if(distance(p,ridge::Mirrors[i])<=range)return i;
 return -1;
}
float ridgeMirrorAngle(int index)const{
 const float target=index==0?(ridgeLight.steps?.34f:1.04f):
                    index==1?(ridgeLight.fork==1?.24f:ridgeLight.fork==2?1.18f:.79f):
                    ridgeLight.arena*1.57079633f+.23f;
 const float f=std::clamp((time-ridgeMirrorTurnAt[index])/.5f,0.f,1.f);
 if(f>=1)return target;
 return ridgeMirrorFrom[index]+std::remainder(target-ridgeMirrorFrom[index],6.28318531f)*f*f*(3-2*f);
}
bool pickRidgeShard(){
 if(!inRidge()||!owlFreed||dawnFragments()>=5)return false;
 for(const auto& e:enemies)if(e.type==CopperOwl&&!testSummon(e.id)&&!e.alive&&!e.dying()&&
   distance(player,e.pos)<=2.5f&&e.loot[QuestLootSlot].kind==Kind::DawnShard)
  return openCorpse(e.id)&&quickTransfer({Place::Corpse,QuestLootSlot,e.id});
 return false;
}
bool useRidgeMirror(int index,bool alternate=false){
 if(index<0||index>=3||ridgeMirrorAt(player,2.9f)!=index||dead()||rolling()||heroImmobilized()||allocationRequired||storyBlocked())return false;
 ridgeMirrorFrom[index]=ridgeMirrorAngle(index);ridgeMirrorTurnAt[index]=time;
 if(index==0){
  ridgeLight.steps=true;say("Promień roztopił lód. Kamienne schody prowadzą na przełęcz.");
 }else if(index==1){
  ridgeLight.fork=alternate?2:1;
  if(alternate){ridgeLight.vault=true;say("Lód puścił. Boczne przejście do Skarbca Kartografów jest otwarte.");}
  else{ridgeLight.gate=true;say("Słoneczny rygiel ustąpił. Brama obserwatorium jest otwarta.");}
 }else{
  ridgeLight.arena=(ridgeLight.arena+(alternate?3:1))%4;
  say("Smuga światła przesunęła się po śniegu. Zwab w nią Sowę podczas nalotu.");
 }
 sound(Cue::Ui,ridge::Mirrors[index]);return true;
}
void updateRidgeOwl(Enemy& owl,float dt,bool dodge){
 using ridge::Flight;
 if(dead())return;
 auto phase=[&](Flight next){owl.owlFlight=next;owl.owlClock=0;};
 if(owl.owlFlight==Flight::Watch){
  owl.owlCooldown=std::max(0.f,owl.owlCooldown-dt);
  if(owl.owlCooldown>0||distance(player,owl.pos)>11.5f||!clearEnemySegment(owl.pos,player,0))return;
  owl.owlFrom=owl.pos;owl.owlTarget=player;owl.owlWhistled=false;faceEnemyTowards(owl,player-owl.pos);phase(Flight::Rise);return;
 }
 const auto current=owl.owlFlight;
 owl.owlClock+=dt;const float t=std::min(1.f,owl.owlClock/ridge::duration(current));
 if(current==Flight::Above&&t>=.48f&&!owl.owlWhistled){
  sound(enemyAttackCue(owl.type),owl.owlTarget);owl.owlWhistled=true;
 }
 if(current==Flight::Dive){
  const V previous=owl.pos;
  // Use the actual position for the remaining approach. This also resumes an
  // older save made on a linear dive without snapping to a different position.
  const float prior=ridge::diveRemaining((owl.owlClock-dt)/ridge::Dive);
  const float ratio=prior>0?ridge::diveRemaining(t)/prior:0;
  owl.pos=owl.owlTarget+(previous-owl.owlTarget)*ratio;
  if(inRidge()&&!testSummon(owl.id)){
   const V lamp=ridge::Mirrors[2],end=ridgeLight.beamEnd();
   // Sample the travelled segment as well as its endpoints on a slow frame.
   for(int k=0;k<=4;k++)if(ridge::segment(previous+(owl.pos-previous)*(k*.25f),lamp,end)<.85f){
    if(distance(owl.pos,lamp)<1.9f)owl.pos=lamp+normalized(end-lamp)*2.f;
    sound(Cue::StoneHit,owl.pos);phase(Flight::Exposed);return;
   }
  }
 }
 if(t<1)return;
 if(current==Flight::Rise){phase(Flight::Above);return;}
 if(current==Flight::Above){phase(Flight::Dive);return;}
 if(current==Flight::Dive){
  const V approach=owl.owlTarget-owl.owlFrom;
  if(!dodge&&ridge::withinTalons(player,owl.owlTarget,approach))
   takeMonsterDamage(incomingDamage(float(owl.damage()),DamageType::Physical),player,.25f,normalized(approach),DamageType::Physical);
  owl.owlCooldown=ridge::OwlCooldown;
 }else{owl.owlCooldown=.85f;owl.owlWhistled=false;}
 phase(Flight::Watch);
}
