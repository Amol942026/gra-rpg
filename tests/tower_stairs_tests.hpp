#pragma once
void towerStairsTests(){
 Game g;g.enterMageTower();g.dawnQuest=DawnQuest::AtTower;
 struct Corner {int floor;V start,heading;};
 const Corner corners[]={
  {0,{12.44456196f,18.18688011f},{-1,-1}},
  {1,{18.71184731f,11.34517384f},{-1,1}},
  {2,{12.48021984f,17.63253212f},{-1,-1}},
  {2,{8.531526566f,17.98822784f},{1,-1}},
  {3,{12.51183128f,15.33262062f},{-1,1}},
  {4,{17.67424583f,15.42999935f},{-1,-1}}
 };
 for(const auto& corner:corners){
  g.towerFloor=corner.floor;
  V reference{};
  for(int hz:{144,20,30,60,120,240}){
   // Keep the original incident directions. Three legacy starting
   // footprints now lie inside the wider posts, so start on the same
   // radial line just outside the new contact patch.
   V start=corner.start;
   for(int dir:{-1,1})if(g.stairPresent(dir)&&towerStairBlocked(start,dir)){
    const V base=towerStairBase(dir);
    const auto box=towerStairFootprint(dir);
    const V cornerAt=base+V{std::clamp(start.x-base.x,box.left,box.right),
                            std::clamp(start.y-base.y,-box.halfWidth,box.halfWidth)};
    start=cornerAt+normalized(start-cornerAt)*(TowerStairPlayerRadius+.001f);
   }
   V at=start,carry{};
   bool clear=g.walkable(at);
   const auto step=normalized(corner.heading)*(4.8f/hz);
   for(int i=0;i<hz/2;i++){
    const V next=g.travelEnd(at,step,terrain_height::Travel::Surface,&carry);
    clear=clear&&g.walkable(next)&&distance(at,next)<=length(step)+.0001f;
    at=next;
   }
   if(hz==144)reference=at;
   check(clear&&distance(at,start)>1.1f&&distance(at,reference)<.03f,
         "round the stair post onto the rail without sticking or entering the shaft");
  }
 }
 for(int floor=0;floor<TowerFloorCount;floor++){
  g.towerFloor=floor;
  for(int direction:{1,-1}){
   V base=towerStairBase(direction);float sign=direction==1?-1.f:1.f;
   check(g.walkable(towerStairApproach(direction))&&g.walkable(base+V{-sign,0}),"stair approach stays clear of masonry on each floor");
   for(float t:{.5f,1.2f,2.2f})check(g.walkable(base+V{sign*t,0})==!g.stairPresent(direction),"raised flight and open stairwell block walking only when the staircase exists");
   if(g.stairPresent(direction)){
    g.player=base+V{-sign,0};check(g.stairReachable(direction),"real stair entrance remains within shared floor-change interaction range");
    for(int i=0;i<20;i++)g.move({sign*.1f,0});check((g.player.x-base.x)*sign<=-.47f,"movement cannot pass through the raised staircase or into the open shaft");
    g.player=base+V{sign,-TowerStairWidth*.5f-.1f};check(!g.walkable(g.player),"stone balustrade has a matching physical collision boundary");
   }
  }
 }
 g.towerFloor=0;g.player=TowerArrival;check(g.walkable(g.player),"tower arrival remains safely clear of full-size stairs");
}
