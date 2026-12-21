#pragma once
void performanceCollisionTests(){
 auto compareElevation=[](const auto& hills,V p,float sampled){
  float expected=0;
  for(const auto& hill:hills){
   const V delta=p-hill.center;
   if(std::abs(delta.x)>=hill.radius.x||std::abs(delta.y)>=hill.radius.y)continue;
   const float x=delta.x/hill.radius.x,y=delta.y/hill.radius.y,t=1-x*x-y*y;
   if(t>0)expected+=hill.height*t*t;
  }
  check(expected==sampled,"indexed elevation keeps the exact sum of overlapping hills");
 };
 for(int y=-2;y<=MapSize*2+2;y++)for(int x=-2;x<=MapSize*2+2;x++){
  const V p{x*.5f,y*.5f};
  compareElevation(terrain_height::Forest,p,terrain_height::sample<terrain_height::Forest>(p));
  compareElevation(terrain_height::Desert,p,terrain_height::sample<terrain_height::Desert>(p));
  compareElevation(terrain_height::Volcano,p,terrain_height::sample<terrain_height::Volcano>(p));
 }
 // Moving the same row of bodies across a grid line cannot change
 // the outcome. The first pair can displace the query or a later body
 // into a cell that was empty when the pass began.
 for(bool vertical:{false,true})for(bool flip:{false,true}){
  auto run=[&](float center){
   auto g=emptyArena();g.chests={};g.shrines={};
   for(float offset:{-1.6f,.01f,-1.f,1.f}){
    const float at=center+(flip?-offset:offset);
    g.enemies.push_back(g.makeEnemy(251+int(g.enemies.size()),0,vertical?V{40,at}:V{at,40}));
   }
   g.moveEnemies(0,std::vector<V>(g.enemies.size()));
   std::array<float,4> end{};
   for(size_t i=0;i<end.size();i++){
    const V p=g.enemies[i].pos;
    end[i]=(vertical?p.y:p.x)-center;
   }
   return end;
  };
  check(run(36)==run(39),"grid boundaries do not change ordered crowd separation");
 }
 auto legacyConstrain=[](const Game& g,Enemy& e){
  float radius=e.radius();V before=e.pos;e.pos.x=std::clamp(e.pos.x,1.6f+radius,MapWalkMax-radius);e.pos.y=std::clamp(e.pos.y,1.6f+radius,MapWalkMax-radius);float correction=distance(before,e.pos);
  if(g.inDesert()&&desertWater(e.pos,radius)){V d=e.pos-DesertOasis;float n=length(d),gap=2.45f+radius+.002f;correction=std::max(correction,gap-n);e.pos=DesertOasis+normalized(n>.0001f?d:V{1,0})*gap;}
  if(g.inDesert())for(V f:DesertFountains){V d=e.pos-f;float n=length(d),gap=FountainRadius+radius+.002f;if(n<gap){correction=std::max(correction,gap-n);e.pos=f+normalized(n>.00001f?d:V{1,0})*gap;}}
  for(const auto& chest:g.chests)if(chest.location==g.location){
   V d=e.pos-chest.pos;float n=length(d),gap=ChestRadius+radius+.002f;
   if(n<gap){correction=std::max(correction,gap-n);e.pos=chest.pos+(n>.00001f?d*(1/n):V{1,0})*gap;}
  }
  for(int k=0;k<Game::ShrineCount;k++)if(const auto* shrine=g.shrine(k)){
   const V d=e.pos-shrine->pos;const float n=length(d),gap=Game::ShrineRadius+radius+.002f;
   if(n<gap){correction=std::max(correction,gap-n);e.pos=shrine->pos+(n>.00001f?d*(1/n):V{1,0})*gap;}
  }
  for(const auto& p:g.props){V delta=e.pos-p.pos;float d=length(delta),clearance=radius+propRadius(p.type)+.002f;if(d<clearance){correction=std::max(correction,clearance-d);V normal=d>.00001f?delta*(1/d):V{1,0};e.pos=p.pos+normal*clearance;}}
  return correction;
 };
 for(int location=0;location<2;location++){
  Game g;if(location)g.activateField(WorldLocation::Desert);
  Game::LocalGrid grid;float reach=.004f;
  for(int type=0;type<EnemyTypeCount;type++)reach=std::max(reach,enemyInfo(type).radius+.004f);
  for(int index=int(g.props.size())-1;index>=0;--index){
   const auto& p=g.props[index];grid.insert(index,p.pos.x,p.pos.y,propRadius(p.type)+reach);
  }
  for(int i=0;i<8000;i++){
   unsigned h=Game::hash(i,137);V p{float(h%7601)*.01f-2,float((h>>12)%7601)*.01f-2};Enemy a{};a.type=i%EnemyTypeCount;
   if(i%2==0){const auto& prop=g.props[i%g.props.size()];float angle=(h%6283)*.001f,radius=a.radius()+propRadius(prop.type)+.002f+(int(h%5)-2)*.00005f;p=prop.pos+V{std::cos(angle),std::sin(angle)}*radius;}
   bool walk=true;if(g.inDesert()&&(desertWater(p,HeroBodyRadius)||nearDesertFountain(p,HeroBodyRadius)))walk=false;if(p.x<1.6f||p.y<1.6f||p.x>MapWalkMax||p.y>MapWalkMax)walk=false;
   for(const auto& chest:g.chests)if(chest.location==g.location&&distance(p,chest.pos)<ChestRadius+HeroBodyRadius)walk=false;
   for(const auto& prop:g.props)if(distance(p,prop.pos)<propRadius(prop.type)+HeroBodyRadius)walk=false;
   for(int k=0;k<Game::ShrineCount;k++)if(const auto* s=g.shrine(k);s&&distance(p,s->pos)<Game::ShrineRadius+HeroBodyRadius)walk=false;
   check(g.walkable(p)==walk,"broad phase preserves exact player collision, including tangency");
   bool clear=true;float radius=a.radius();if(g.inDesert()&&(desertWater(p,radius)||nearDesertFountain(p,radius)))clear=false;if(p.x<1.6f+radius||p.y<1.6f+radius||p.x>MapWalkMax-radius||p.y>MapWalkMax-radius)clear=false;
   for(const auto& chest:g.chests)if(chest.location==g.location&&distance(p,chest.pos)<ChestRadius+radius+.003f)clear=false;
   for(const auto& prop:g.props)if(distance(p,prop.pos)<radius+propRadius(prop.type)+.003f)clear=false;
   for(int k=0;k<Game::ShrineCount;k++)if(const auto* s=g.shrine(k);s&&distance(p,s->pos)<Game::ShrineRadius+(radius+.003f))clear=false;
   check(g.enemyPositionClear(p,radius)==clear,"broad phase preserves AI clearance for every enemy radius");
   a.pos=p;Enemy b=a,c=a;float before=legacyConstrain(g,a),after=g.constrainEnemy(b);
   float indexed=g.constrainEnemy(c,&grid);
   // The unindexed reference predates the final map-boundary check.
   // Preserve it exactly inside the field and project only outlying axes.
   const float low=MapWalkMin+radius,high=MapWalkMax-radius;
   const V expected{std::clamp(a.pos.x,low,high),std::clamp(a.pos.y,low,high)};
   check(c.pos.x>=low&&c.pos.x<=high&&c.pos.y>=low&&c.pos.y<=high,"scenery cannot push the indexed body off the field");
   check(expected.x==c.pos.x&&expected.y==c.pos.y&&before==indexed,"grid preserves each exact correction including contacts on cell borders");
   check(expected.x==b.pos.x&&expected.y==b.pos.y&&before==after,"broad phase keeps enemy collision correction bit-identical");
  }
 }
}
