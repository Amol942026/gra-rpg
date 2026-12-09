#pragma once

template<class Check>
void verifyMarshLakeBoats(Check check,std::ostream& log,const char* review){
 const Game saved=game;
 game=Game(12593);game.activateField(WorldLocation::Swamp);game.player=marsh::Arrival;game.time=2.1f;
 const auto isLakeBoat=[](const Prop& p){return p.type==MarshFerryBoat;};
 const auto boats=[&](const std::vector<Prop>& list){return std::count_if(list.begin(),list.end(),isLakeBoat);};
 const int expected=int(std::size(marsh::BoatLandings));
 check(boats(game.props)==expected,"the three large-lake boats and the three settlement boats are all accounted for");
 const float oldScale=renderScale;prepareCanvas(1);
 const auto target=LoadRenderTexture(WorldW,H);
 Image atlas=LoadImageFromTexture(marsh_art::scenery);
 int hullTexels=0;
 if(atlas.data){
  ImageCrop(&atlas,marsh_art::SceneryCells[MarshFerryBoat-MarshPropStart]);
  ImageFormat(&atlas,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  for(int n=0;n<atlas.width*atlas.height;++n)hullTexels+=static_cast<const Color*>(atlas.data)[n].a>=128;
  UnloadImage(atlas);
 }
 check(hullTexels>20000,"the reference silhouette comes from the actual high-density boat painting");
 const double start=GetTime();
 for(size_t n=0;n<std::size(marsh::BoatLandings);++n){
  const auto& site=marsh::BoatLandings[n];
  const auto found=std::find_if(game.props.begin(),game.props.end(),[&](const Prop& p){
   return p.type==MarshFerryBoat&&marsh::belongsToLanding(p.pos,p.size,site);
  });
  if(found==game.props.end()){check(false,"a separate boat occupies this lake shore");continue;}
  const auto index=found-game.props.begin();const Prop boat=*found;
  const V stern=boat.pos+marsh::BoatStern*boat.size,bow=boat.pos+marsh::BoatBow*boat.size;
  const V side{float(site.bankSide),0},keel=boat.pos+marsh::BoatKeel*boat.size;
  const V gunwale=keel+side*(marsh::BoatHalfBeam*boat.size);
  check(std::abs(marsh::shore(gunwale)+1.1f)<.015f&&marsh::shore(stern)<-.77f&&marsh::shore(bow)<-.77f&&
        marsh::shore(keel)<-1.18f&&marsh::shore(keel-side*boat.size)<-1.7f&&!game.walkable(boat.pos),
        "both ends and the keel are in water and the bank-facing gunwale touches the wet shoreline");
  float access=0;
  while(access<=2.5f&&!game.walkable(gunwale+side*access))access+=.1f;
  check(access<=2.5f,"walkable ground meets the shore-facing side of this hull");
  auto occupied=game.props;
  occupied.erase(std::remove_if(occupied.begin(),occupied.end(),isLakeBoat),occupied.end());
  game.addMarshLakeBoats(occupied,game.enemies,gunwale+side*access);
  check(boats(occupied)==expected,"a player standing at this berth leaves room for every boat to moor");
  V viewer=gunwale+side*access;
  for(V offset:{side*4.f+V{0,2.3f},side*4.f,side*3.f+V{0,-2.4f}})
   if(game.walkable(gunwale+offset)){viewer=gunwale+offset;break;}
  check(game.walkable(viewer),"a walkable spot on the bank overlooks the boat");
  game.player=viewer;prepareLiveWorld();
  Image scene=marshReviewImage(target);auto origin=screen(boat.pos);
  game.props.erase(game.props.begin()+index);prepareLiveWorld();
  Image bare=marshReviewImage(target);game.props.insert(game.props.begin()+index,boat);
  const Rectangle crop{std::floor(origin.x)-144,std::floor(origin.y)-152,288,208};
  int visible=0;
  if(scene.data&&bare.data){
   for(int y=int(crop.y);y<crop.y+crop.height;++y)for(int x=int(crop.x);x<crop.x+crop.width;++x){
    const auto a=static_cast<const Color*>(scene.data)[y*scene.width+x],b=static_cast<const Color*>(bare.data)[y*bare.width+x];
    visible+=std::abs(int(a.r)-b.r)+std::abs(int(a.g)-b.g)+std::abs(int(a.b)-b.b)>36;
   }
   if(review&&*review){
    fs::create_directories(review);ImageCrop(&scene,crop);ImageCrop(&bare,crop);
    check(ExportImage(scene,(fs::path(review)/("Lodz-"+std::to_string(n+1)+".png")).string().c_str()),"export the playable shoreline with its boat");
    check(ExportImage(bare,(fs::path(review)/("Brzeg-"+std::to_string(n+1)+".png")).string().c_str()),"export the same waterline under the visible hull");
   }
  }
  if(scene.data)UnloadImage(scene);if(bare.data)UnloadImage(bare);
  log<<"Lake boat "<<n+1<<": pivot "<<boat.pos.x<<", "<<boat.pos.y<<"; size "<<boat.size
     <<"; shore at stern / bow "<<marsh::shore(stern)<<", "<<marsh::shore(bow)
     <<"; gunwale "<<marsh::shore(gunwale)<<"; walkable bank distance "<<access<<"; visible pixels "<<visible<<'\n';
  check(hullTexels>0&&visible>.80f*(hullTexels/4.f)*boat.size*boat.size,
        "at least four fifths of a painted hull's pixel area is distinguishable against the bank");
 }
 log<<"Shore boat comparison render seconds: "<<GetTime()-start<<'\n';
 UnloadRenderTexture(target);prepareCanvas(oldScale);
 // The three old ferry props existed before v44 added three more beached lake boats.
 game.props.erase(std::remove_if(game.props.begin(),game.props.end(),isLakeBoat),game.props.end());
 const auto otherProps=game.props;
 for(int version:{43,44})for(int location:{0,1,2}){
  saves::Snapshot old{game,{},{},"QA"};
  old.game.props.insert(old.game.props.end(),{{{43,103},MarshFerryBoat,1.10f},{{104,103},MarshFerryBoat,.95f},{{69,79},MarshFerryBoat,1.02f}});
  if(version==44)old.game.props.insert(old.game.props.end(),{{{60.567f,56.75f},MarshFerryBoat,1.04f},{{118.75f,82.433f},MarshFerryBoat,1.10f},{{28.5f,96.5f},MarshFerryBoat,.98f}});
  old.game.player=marsh::BoatLandings[0].pos+V{.6f,.15f};
  if(location==1){old.game.activateField(WorldLocation::Forest);old.game.player=ForestArrival;}
  if(location==2)old.game.enterMageTower();
  try{
   saves::Archive data(false,{},version);data(old);
   saves::Archive file(false);std::string magic="EMBERFALL-SAVE";size_t size=data.bytes.size();auto hash=saves::checksum(data.bytes);
   int storedVersion=version;file(magic,storedVersion,size,hash);
   auto next=saves::decode(file.bytes+data.bytes);
   const auto& restored=next.game.fieldLocation==WorldLocation::Swamp?next.game.props:next.game.marshState.props;
   std::vector<Prop> others;std::copy_if(restored.begin(),restored.end(),std::back_inserter(others),[&](const Prop& p){return !isLakeBoat(p);});
   check(boats(restored)==expected&&others.size()==otherProps.size()&&std::equal(others.begin(),others.end(),otherProps.begin(),[](const Prop& a,const Prop& b){
    return a.type==b.type&&a.size==b.size&&distance(a.pos,b.pos)<.001f;
   }),"migrating an active or stored marsh preserves unrelated props and all six boats");
   for(const auto& site:marsh::BoatLandings){
    const auto boat=std::find_if(restored.begin(),restored.end(),[&](const Prop& p){return isLakeBoat(p)&&marsh::belongsToLanding(p.pos,p.size,site);});
    check(boat!=restored.end()&&std::abs(marsh::shore(boat->pos+(marsh::BoatKeel+V{site.bankSide*marsh::BoatHalfBeam,0})*boat->size)+1.1f)<.015f,
          "every old boat moves to its measured waterside berth");
   }
   if(location==0)check(next.game.walkable(next.game.player)&&distance(next.game.player,old.game.player)<.001f,
                  "the migrated boat leaves the saved visitor's position accessible");
   auto again=saves::decode(saves::encode(next));again.game.activateField(WorldLocation::Swamp);
   auto count=again.game.props.size();again.game.addMarshLakeBoats(again.game.props,again.game.enemies,marsh::Arrival);
   check(boats(again.game.props)==expected&&again.game.props.size()==count&&count==otherProps.size()+expected,
         "reloading, revisiting and refreshing the landings does not duplicate or lose boats");
  }catch(const std::exception& e){log<<e.what()<<'\n';check(false,"load the marsh boat migration fixture");}
 }
 game=saved;
}
