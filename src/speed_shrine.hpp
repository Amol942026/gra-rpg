// Included inside Game. Each gift has an independent slot for every field.
enum ShrineKind {SpeedGift,AttackGift,DefenseGift,ShrineCount};
static constexpr float ShrineRadius=.74f,ShrineRange=2.5f,ShrineBonus=.30f;
static constexpr double ShrineDuration=60.;
static constexpr float ShrinePulseDuration=1.5f;
struct Shrine {
 V pos{};
 bool spent=false;
 float pulseLeft=0;
 bool placed()const{return pos.x!=0||pos.y!=0;}
};
double speedSeconds=0,attackSeconds=0,defenseSeconds=0;
struct ShrineDescription {
 const char* id;const char* name;const char* gift;const char* effect;const char* label;
 unsigned salt;
 double Game::*timer;
};
inline static constexpr ShrineDescription ShrineTypes[ShrineCount]={
 {"speed-shrine","Kapliczka szybkości","Dar Wichru","Chód i bieg szybsze o 30% przez 60 s.","RUCH",0u,&Game::speedSeconds},
 {"attack-shrine","Kapliczka ataku","Dar Furii","Obrażenia od ataków bronią +30% przez 60 s.","ATAK",0x83a31c59u,&Game::attackSeconds},
 {"defense-shrine","Kapliczka obrony","Dar Ochrony","Pancerz fizyczny +30% przez 60 s.","PANCERZ",0x617b432fu,&Game::defenseSeconds}
};
std::array<std::array<Shrine,FieldRealms.size()>,ShrineCount> shrines{};
unsigned shrineSeed=0;
double shrineSeconds(int kind)const{return this->*ShrineTypes[kind].timer;}
float attackMultiplier(ImpactTime when={})const{
 const bool gift=when.step?when.active(when.step->attack):attackSeconds>0;
 return 1.f+(gift?ShrineBonus:0.f)+(furyActive(when)?EnchantmentBonus:0.f);
}

const Shrine* shrine(int kind)const{
 const int slot=regionIndex(location);
 if(slot<0||kind<0||kind>=ShrineCount)return nullptr;
 const auto& s=shrines[kind][slot];
 return s.placed()?&s:nullptr;
}
const Shrine* speedShrine()const{return shrine(SpeedGift);}
const Shrine* attackShrine()const{return shrine(AttackGift);}
const Shrine* defenseShrine()const{return shrine(DefenseGift);}
// A new expedition can reuse the old prop allocation while placing its
// shrines elsewhere. Spending a blessing leaves the same physical base.
bool refreshShrinePositions(std::array<V,ShrineCount>& previous)const{
 bool moved=false;
 for(int k=0;k<ShrineCount;k++){
  const auto* s=shrine(k);
  const V at=s?s->pos:V{};
  if(at.x!=previous[k].x||at.y!=previous[k].y){previous[k]=at;moved=true;}
 }
 return moved;
}
bool shrineBlocks(V p,float radius)const{
 for(int k=0;k<ShrineCount;k++)if(const auto* s=shrine(k);s&&distance(p,s->pos)<ShrineRadius+radius)return true;
 return false;
}
float shrineContact(V from,V delta,float radius)const{
 float first=2.f;
 for(int k=0;k<ShrineCount;k++)if(const auto* s=shrine(k))
  first=std::min(first,segmentCircle(from,delta,s->pos,ShrineRadius+radius));
 return first;
}

// Leave a full lane around the base. A gap that fits the hero can still
// close the only route back to a large enemy's patrol (notably the Dune).
float shrineLaneBody()const{
 float body=0;
 for(int type=0;type<EnemyTypeCount;type++){
  const auto& info=enemyInfo(type);
  if(info.realm==location)body=std::max(body,info.radius);
 }
 return body;
}
bool shrineSiteClear(V p,bool protectPlayer,float body,bool ridgeVerge=false)const{
 // Keep activation circles and their minimap symbols distinct.
 for(int k=0;k<ShrineCount;k++)if(const auto* s=shrine(k);s&&distance(s->pos,p)<14.f)return false;
 if(nearFieldSite(location,p,inRidge()?3.2f:4.6f)||nearTreasure(p,location,5.25f)||
    (protectPlayer&&distance(p,player)<3.f))return false;
 if(hasFountains())for(V f:fountains())if(distance(p,f)<5.25f)return false;
 if(inRidge()){
  if(ridge::road(p)<(ridgeVerge?1.85f:2.35f)||ridge::nearBridgeLanding(p,1)||distance(p,ridge::Portal)<5.6f||
     distance(p,ridge::Refuge)<5.f||distance(p,ridge::Dome)<5.f)return false;
  for(V m:ridge::Mirrors)if(distance(p,m)<5.6f)return false;
 }else if(inMarsh()){
  if(marsh::road(p)<2.6f||distance(p,marsh::Portal)<5.5f||marsh::naturalShore(p)<2.f)return false;
 }else if(inVolcano()){
  if(volcanoPath(p)||volcanoBridge(p,-1.f)||distance(p,VolcanoPortal)<5.5f)return false;
 }else if(inDesert()){
  if(desertPath(p,.7f)||distance(p,DesertPortal)<5.5f)return false;
 }else if(forestPath(p,2.4f))return false;
 // The creature's centre must clear the shrine and its outer side must
 // clear the scenery. Leave some room for corners of the navigation grid.
 const float lane=ShrineRadius+body+.08f;
 if(!enemyPositionClear(p,std::max(ShrineRange+HeroBodyRadius,lane+body+.08f)))return false;
 for(const auto& e:enemies){
  // Keep the patrol clear even on a legacy map with the pass occupied.
  const bool terrace=ridgeVerge&&distance(p,ridge::Fork)<6.f;
  const float safe=enemyBoss(e.type)?9.f:terrace?ShrineRadius+e.radius()+.4f:3.2f;
  if(distance(e.pos,p)<safe||distance(e.home,p)<safe)return false;
 }
 for(const auto& item:forage)if(distance(item.pos,p)<2.3f)return false;
 for(const auto& item:ground)if(groundVisible(item)&&distance(item.pos,p)<2.3f)return false;
 // The ice and shore masks have irregular edges, so a centre test alone
 // cannot certify a whole disc. Check the actual ground around the rim.
 if(inRidge()||inMarsh()||inVolcano())for(int k=0;k<32;k++){
  const float angle=k*AnimationPi/16.f;
  const V dir{std::cos(angle),std::sin(angle)};
  if(blockedGround(p+dir*ShrineRange,HeroBodyRadius+.08f)||blockedGround(p+dir*lane,body+.08f))return false;
 }
 // Avoid hiding the front of the shrine behind a tall foreground canopy.
 if(location==WorldLocation::Forest)for(const auto& prop:props)if(forestCanopy(prop.type)){
  const V d=prop.pos-p;
  if(d.x+d.y>0&&d.x+d.y<14&&std::abs(d.x-d.y)<4.1f)return false;
 }
 return true;
}
void placeShrine(int kind,bool protectPlayer){
 const int slot=regionIndex(location);
 if(slot<0||shrines[kind][slot].placed())return;
 // A separate stream per map makes the draw independent of loot and travel order.
 const float body=shrineLaneBody();
 std::mt19937 local(shrineSeed^(0x9e3779b9u*(slot+1))^ShrineTypes[kind].salt);
 std::array<V,std::size(FieldSites)> sites{};
 int count=0;
 for(const auto& site:FieldSites)if(site.realm==location)sites[count++]=site.position;
 std::shuffle(sites.begin(),sites.begin()+count,local);
 // Prefer sites far enough from other markers to read both on the minimap.
 std::uniform_real_distribution<float> bearing(0,6.2831853f),outer(12.f,18.f),inner(inRidge()?3.2f:5.f,10.f);
 for(int pass=0;pass<6;pass++)for(int i=0;i<count;i++){
  const float phase=bearing(local);
  const bool wide=!inRidge()&&pass<2;
  for(int n=0;n<(inRidge()?32:12);n++){
   const float angle=phase+n*2.3999632f;
   const V p=sites[i]+V{std::cos(angle),std::sin(angle)}*(wide?outer(local):inner(local));
   if(wide&&nearFieldSite(location,p,12.f))continue;
   if(shrineSiteClear(p,protectPlayer,body)&&clearEnemySegment(sites[i],p,HeroBodyRadius)){
    shrines[kind][slot].pos=p;
    return;
   }
  }
 }
 // The ridge has just two broad clearings. Sample along the shoulder above
 // the stairs, then the far terrace if a returning player occupies the pass.
 // Keep the entire interaction ring, bridge landings and mirror ranges clear.
 if(inRidge()){
  auto ledge=[&](V site,V center,V along,V across){
   std::uniform_real_distribution<float> jitter(-1.f,1.f);
   // The terrace has very little spare clearance. Check its centre
   // if all the random offsets miss the lane.
   for(int i=0;i<=96;i++){
    const V p=i==96?center:center+along*jitter(local)+across*jitter(local);
    if(shrineSiteClear(p,protectPlayer,body,true)&&clearEnemySegment(site,p,HeroBodyRadius)){
     shrines[kind][slot].pos=p;
     return true;
    }
   }
   return false;
  };
  if(ledge(ridge::Pass,{48.9f,81.2f},{.75f,-.75f},{.16f,.16f})||
     ledge(ridge::Fork,{76.20f,62.36f},{.05f,.05f},{.025f,-.025f}))return;
 }
 // On crowded legacy maps, exhaust the walkable verges instead of relying
 // only on random attempts. A clear path to a named site is still required.
 for(int i=0;i<count;i++)for(int y=-14;y<=14;y++)for(int x=-14;x<=14;x++){
  const V p=sites[i]+V{float(x),float(y)};
  if(shrineSiteClear(p,protectPlayer,body)&&clearEnemySegment(sites[i],p,HeroBodyRadius)){
   shrines[kind][slot].pos=p;
   return;
  }
 }
}
void placeShrines(bool protectPlayer=false){
 // Rotate the order so every gift can occupy the narrower middle shelf.
 const int first=inRidge()?int(shrineSeed%ShrineCount):0;
 for(int k=0;k<ShrineCount;k++)placeShrine((first+k)%ShrineCount,protectPlayer);
}
// Old expeditions reserved a hero-sized path only. Keep valid positions
// exactly as saved. For a pinch point prefer the nearest safe position on
// the same patch of ground. Moving the base never renews its blessing.
void ensureShrineLanes(){
 const int slot=regionIndex(location);
 if(slot<0)return;
 const float body=shrineLaneBody();
 for(int k=0;k<ShrineCount;k++){
  auto& s=shrines[k][slot];
  if(!s.placed())continue;
  const V old=s.pos;
  s.pos={}; // Exclude the shrine itself from the clearance tests.
  if(!enemyPositionClear(old,ShrineRadius+2*body,0)){
   V nearby=old;
   if(repairFooting(nearby,[&](V p){
    return shrineSiteClear(p,true,body)&&clearEnemySegment(old,p,HeroBodyRadius);
   }))s.pos=nearby;
   else placeShrine(k,true);
  }
  if(!s.placed())s.pos=old;
 }
}
int nearbyShrine()const{
 for(int k=0;k<ShrineCount;k++)if(const auto* s=shrine(k);s&&distance(player,s->pos)<=ShrineRange)return k;
 return -1;
}
bool useShrine(int kind){
 const auto* s=shrine(kind);
 if(!s||!canUseFieldObject())return false;
 if(distance(player,s->pos)>ShrineRange){say("Podejdź bliżej kapliczki.");return false;}
 if(s->spent){say("Moc tej kapliczki już wygasła.");return false;}
 const auto& info=ShrineTypes[kind];
 double& remaining=this->*info.timer;
 if(remaining>0){say(std::string(info.gift)+" wciąż działa. Wróć, gdy wygaśnie.");return false;}
 cancelBow();
 auto& active=shrines[kind][regionIndex(location)];
 active.spent=true;
 active.pulseLeft=ShrinePulseDuration;
 remaining=ShrineDuration;
 sound(Cue::TowerRenewal,s->pos);
 say(std::string(info.gift)+" · "+info.effect);
 return true;
}
bool useSpeedShrine(){return useShrine(SpeedGift);}
