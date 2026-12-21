#pragma once

inline bool runFourRegionsSceneryQA(const char* review){
 const fs::path out=review&&*review?fs::path(review):fs::path("qa-scenery-four-regions");
 fs::create_directories(out);
 std::ofstream log(out/"tests.txt");
 bool passed=true;
 const auto check=[&](bool ok,const char* label){
  log<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';passed&=ok;log.flush();
 };
 check(IsWindowHidden()&&!audioSystem.available,"the game runs hidden and silent");
 const Game saved=game;
 const float oldScale=renderScale;
 prepareCanvas(1.f);intro={};towerStory={};welcome=paused=help=false;
 mouse={-9000,-9000};hovered={};
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const auto photo=[&](const char* name,Vector2 anchor,int width,int height){
  const double start=GetTime();
  prepareLiveWorld();auto capture=marshReviewImage(target);
  if(!capture.data)return false;
  const Rectangle rect{std::clamp(std::floor(anchor.x-width*.5f),0.f,float(WorldW-width)),
                       std::clamp(std::floor(anchor.y-height*.53f),0.f,float(H-height)),float(width),float(height)};
  ImageCrop(&capture,rect);
  const bool good=ExportImage(capture,(out/name).string().c_str());UnloadImage(capture);
  log<<"Render "<<name<<" seconds: "<<GetTime()-start<<'\n';
  return good;
 };

 game=Game(12593);game.player={11.5f,132.5f};game.time=1.5f;game.messageTime=0;
 // Render the baked material with identical UVs and road coverage on both sides.
 const auto detail=LoadRenderTexture(580,335);
 const Vector2 worldAt{TerrainOriginX+(game.player.x-game.player.y)*40,90+(game.player.x+game.player.y)*20};
 const Camera2D crop{{290,168},worldAt,0,1};
 const auto swatch=[&](bool turf){
  BeginTextureMode(detail);ClearBackground(BLANK);BeginMode2D(crop);
  const bool ready=terrain_paint::bake(true,turf);
  EndMode2D();EndTextureMode();
  Image im=ready?LoadImageFromTexture(detail.texture):Image{};
  if(im.data)ImageFlipVertical(&im);return im;
 };
 Image old=detail.id?swatch(false):Image{},now=detail.id?swatch(true):Image{};
 int grass=0,road=0,roadErrors=0;
 double oldTexture=0,newTexture=0;
 if(old.data&&now.data){
  const auto* a=static_cast<const Color*>(old.data);
  const auto* b=static_cast<const Color*>(now.data);
  Image mask=terrain_paint::routeMask(true);
  const auto* marks=static_cast<const Color*>(mask.data);
  const auto tone=[](Color color){return (.23*color.r+.62*color.g+.15*color.b);};
  for(int y=2;y<333;y+=2)for(int x=2;x<578;x+=2){
   const float dx=(x-290)/80.f,dy=(y-168)/40.f;
   const int mx=int((game.player.x+dx+dy)*terrain_paint::Samples);
   const int my=int((game.player.y+dy-dx)*terrain_paint::Samples);
   if(mx<1||my<1||mx>=terrain_paint::MaskSize-1||my>=terrain_paint::MaskSize-1)continue;
   const float cover=marks[my*terrain_paint::MaskSize+mx].r/255.f;
   const int k=y*580+x;
   if(a[k].a<245||b[k].a<245)continue;
   if(cover<.075f){
    ++grass;oldTexture+=std::abs(tone(a[k])-tone(a[k+2]));newTexture+=std::abs(tone(b[k])-tone(b[k+2]));
   }
   if(cover>.998f){++road;roadErrors+=std::abs(tone(a[k])-tone(b[k]))>4;}
  }
  UnloadImage(mask);
  if(review&&*review){ExportImage(old,(out/"forest-material-before.png").string().c_str());ExportImage(now,(out/"forest-material-after.png").string().c_str());}
 }
 log<<"Forest grass pixels: "<<grass<<"; local contrast: "<<oldTexture/std::max(grass,1)
    <<" to "<<newTexture/std::max(grass,1)<<"; solid road pixels / affected: "<<road<<'/'<<roadErrors<<'\n';
 check(grass>4000&&newTexture>oldTexture*1.07&&oldTexture>0,"new turf and scattered upright blades give the forest floor relief in the baked GPU texture");
 check(road>180&&roadErrors<road*.09,"the grass softly meets the existing trail and leaves its core readable");
 if(old.data)UnloadImage(old);
 if(now.data)UnloadImage(now);
 if(detail.id)UnloadRenderTexture(detail);
 if(review&&*review)check(photo("Trawa-w-Wielkiej-Kniei.png",screen(game.player),738,442),"export the forest floor in the real gameplay renderer");

 if(review&&*review){
  const Game forest=game;
  fs::create_directories(out/"drzewiec");
  const auto tree=std::find_if(game.enemies.begin(),game.enemies.end(),[](const auto& e){return e.type==7;});
  bool ok=tree!=game.enemies.end();
  if(ok){
   const auto actor=*tree;
   game.enemies.assign(1,actor);auto& e=game.enemies.front();
   game.player=actor.pos+V{-3,3};
   for(int n=0;n<108&&ok;n++){
    const bool walk=n<72;const float angle=.80f*PI+2*PI*std::min(n,72)/72;
    const auto at=screen(actor.pos);
    e.pos=toWorld({at.x+47*std::sin(angle),at.y-23.5f*std::cos(angle)});
    auto& a=e.animation;
    a.facingInitialized=a.motionInitialized=true;a.facingAngle=std::atan2(std::sin(angle)*ActorGroundSquash,std::cos(angle));
    a.moveBlend=walk?1.f:0.f;a.moving=walk;a.phase=(n%24)/24.f;
    if(!walk){
     const float t=(n-72)/30.f;
     e.windup=std::max(0.f,TreantSwingWindup-t);
     e.strike=t<TreantSwingWindup?0.f:std::max(0.f,TreantSwingWindup+TreantSwingRecovery-t);
    }
    game.time+=1.f/30;
    auto mid=screen(e.pos);mid.y-=68;
    ok=photo(TextFormat("drzewiec/%03d.png",n),mid,224,208);
   }
  }
  game=forest;
  check(ok,"capture a full walking turn and a treant strike in the forest");
 }
 // Compare the same live scene after the pedestal pulse has ended.
 {
  const Game forest=game;
  auto grab=[&](){prepareLiveWorld();return marshReviewImage(target);};
  auto changed=[](const Image& a,const Image& b,Vector2 p){
   if(!a.data||!b.data)return 0;
   int count=0;
   for(int y=int(p.y)-88;y<int(p.y)+15;++y)for(int x=int(p.x)-55;x<int(p.x)+55;++x){
    auto l=GetImageColor(a,x,y),r=GetImageColor(b,x,y);
    count+=std::abs(l.r-r.r)+std::abs(l.g-r.g)+std::abs(l.b-r.b)>46;
   }
   return count;
  };
  auto center=screen(game.player);
  Image off=grab();
  for(int k=0;k<Game::ShrineCount;++k){
   game=forest;
   if(auto* s=game.shrine(k))game.player=s->pos+V{1.7f,0};
   check(game.useShrine(k),"activate the corresponding blessing in gameplay");
   game.player=forest.player;game.messageTime=0;
   auto& timer=game.*Game::ShrineTypes[k].timer;
   timer=34;
   auto on=grab();int pixels=changed(on,off,center);
   log<<"Visible blessing "<<k<<" pixels "<<pixels<<'\n';
   if(on.data)UnloadImage(on);
   check(pixels>180,"the long blessing is visible at the hero away from its shrine");
   if(review&&*review){
    std::string dir="dar"+std::to_string(k);
    fs::create_directories(out/dir);
    bool ok=true;
    for(int i=0;i<128&&ok;++i){
     timer=34-i/30.;game.time=forest.time+i/30.f;
     game.animation.idleTime=forest.animation.idleTime+i/30.f;
     ok=photo(TextFormat("%s/%03d.png",dir.c_str(),i),{center.x,center.y-41},132,144);
    }
    check(ok,"record the blessing in the live player scene");
   }
   timer=0;game.time=forest.time;game.animation=forest.animation;
   auto expired=grab();
   check(expired.data&&changed(expired,off,center)==0,"a spent blessing leaves no marks on the player");
   if(expired.data)UnloadImage(expired);
  }
  if(off.data)UnloadImage(off);
  game=forest;
 }
 game.activateField(WorldLocation::Volcano);
 game.messageTime=0;
 int trees=0,anchored=0;
 float greatestSlope=0;
 Prop display{};
 for(const auto& prop:game.props){
  if(prop.type!=caldera_tree_fit::Type)continue;
  ++trees;
  const auto base=screen(prop.pos);
  const auto fit=caldera_tree_fit::mount(prop,base);
  const auto root=fit.vertex(caldera_tree_fit::Collar.x,caldera_tree_fit::Collar.y);
  anchored+=std::hypot(root.x-base.x,root.y-base.y)<.01f&&calderaTreeContains(fit,root);
  const float slope=length(fit.slope);
  if(slope>greatestSlope){greatestSlope=slope;display=prop;}
 }
 log<<"Caldera trees: "<<trees<<"; grounded root collars and masks: "<<anchored<<"; maximum ash slope: "<<greatestSlope<<'\n';
 check(trees>0&&anchored==trees&&greatestSlope>.28f,"all Caldera trees pin their opaque root collar to the raised terrain");
 if(trees&&review&&*review){
  game.player=display.pos+V{2.3f,2.1f};
  check(photo("Korzenie-w-Kalderze.png",screen(display.pos),364,299),"export a Caldera tree standing on a sloped gameplay surface");
 }

 std::array<int,MarshPropStart> seen{};
 int samples=0;float worst=0,baseError=0,strongest=-1;
 for(const auto& prop:game.props)if(caldera_tree_fit::supports(prop.type)){
  const auto base=screen(prop.pos);
  const auto fit=caldera_tree_fit::mount(prop,base);
  seen[prop.type]++;
  if(prop.type!=caldera_tree_fit::Type&&length(fit.slope)>strongest){
   strongest=length(fit.slope);display=prop;
  }
  for(float x:{30.f,60.f,fit.foot.x,120.f,150.f}){
   const float dx=(x-fit.foot.x)*fit.size;
   const float dy=prop.type==VolcanoDecorationStart+4?-.28f*dx:0.f;
   const V probe=prop.pos+V{dx/80+dy/40,dy/40-dx/80};
   // Compare height differences before the camera rounds each separate
   // world anchor to the nearest pixel. The object itself is snapped once.
   const float delta=fractionalActorAnchor(probe,screen(probe)).y-fractionalActorAnchor(prop.pos,base).y;
   baseError=std::max(baseError,std::abs(base.y+delta-dy-fit.vertex(x,fit.foot.y).y));
  }
  for(float x:{37.f,78.f,103.f,142.f})for(float y:{41.f,136.f,184.f,197.f,220.f}){
   const auto pixel=fit.local(fit.vertex(x,y));
   worst=std::max(worst,std::hypot(pixel.x-x,pixel.y-y));samples++;
  }
 }
 const int types=int(std::count_if(seen.begin(),seen.end(),[](int count){return count>0;}));
 log<<"Caldera supports "<<types<<" types, "<<samples<<" mask samples, max deviation "<<worst<<" px, foot error "<<baseError<<" px\n";
 check(types==13&&worst<.01f&&baseError<.01f,"all Caldera supports and pointer masks follow the raised terrain");
 std::array<int,6> styles{};float lo=100,hi=0;
 bool dry=true;V detailPoint{};
 for(const auto& fault:volcano_art::faults){
  ++styles[fault.pattern];lo=std::min(lo,fault.length);
  if(fault.length>hi){hi=fault.length;detailPoint=fault.center;}
  dry&=!volcanoLava(fault.center)&&volcano_roads::distanceTo(fault.center)>2.f;
 }
 log<<"Caldera faults "<<volcano_art::faults.size()<<" sizes "<<lo<<" to "<<hi<<"\n";
 check(dry&&hi-lo>2&&*std::min_element(styles.begin(),styles.end())>0,"six patterns of basalt faults in varied sizes avoid lava and crossings");
 if(review&&*review){
  game.player=display.pos+V{2.1f,2.1f};
  check(photo("Podparcie.png",screen(display.pos),486,326),"show the steepest non-tree support");
  game.player=detailPoint+V{3,3};
  check(photo("Bazalt.png",screen(detailPoint),624,360),"show cracked basalt in gameplay");
 }

 check(volcano_art::chasms.id&&volcano_art::widePatches.size()==caldera_rifts::sites.size(),"the terrain uses one full-resolution patch per chasm");
 int pinned=0,dryRims=0,clearSites=0;
 for(size_t i=0;i<caldera_rifts::sites.size();++i){
  auto& shape=caldera_rifts::outlines[i];
  const auto& site=caldera_rifts::sites[i];
  const V edge=shape.points[shape.points.size()/2];
  bool dry=true,clear=true;
  for(V p:shape.points)dry&=!volcanoLava(p,.75f)&&volcano_roads::distanceTo(p)>1.45f;
  for(auto& actor:game.enemies)clear&=!shape.blocks(actor.pos,actor.radius());
  for(auto& prop:game.props)clear&=!shape.blocks(prop.pos,propRadius(prop.type));
  for(int k=0;k<Game::ShrineCount;++k)if(auto s=game.shrine(k))clear&=!shape.blocks(s->pos,Game::ShrineRadius);
  V a{shape.lo.x-1,edge.y},b{shape.hi.x+1,edge.y};
  bool stops=!game.heroTerrainClear(edge)&&game.heroGroundContact(a,b-a)<=1&&game.groundStepBlocked(a,b,.42f);
  if(!dry||!clear||!stops)log<<"Rift "<<i<<" clear "<<clear<<" dry "<<dry<<" stops "<<stops<<'\n';
  pinned+=stops;dryRims+=dry;clearSites+=clear;
  if(review&&*review){
   game.player=site.center+V{1.5f,-1.5f};
   repairFooting(game.player,[&](V at){return game.walkable(at);});
   check(photo(TextFormat("Rozpadlina-%02d.png",int(i)),screen(site.center),454,300),"record the walkable rim and chasm");
  }
 }
 const int nRifts=int(caldera_rifts::sites.size());
 check(nRifts&&pinned==nRifts,"no walking, running, rolling or enemy step can cross the opening");
 check(dryRims==nRifts&&clearSites==nRifts,"the lips avoid lava channels, roads, scenery, shrines and spawn points");
 game.activateField(WorldLocation::Swamp);
 game.messageTime=0;
 using namespace marsh_pond_life;
 std::array<int,std::size(marsh::Pools)> pads{};
 int outside=0,rocking=0;
 for(const auto& lily:lilies){
  ++pads[lily.lake];
  float floor=10,peak=-10;
  for(int frame=0;frame<60;++frame){
   const float t=frame*.117f;
   const auto current=marsh_art::sampleMotion(marsh_water_data::Motion,marsh_water_data::Period,t);
   const auto pose=leafPose(lily,t,current);
   outside+=marsh::shore(pose.position)>-1.10f;
   floor=std::min(floor,pose.lift);peak=std::max(peak,pose.lift);
  }
  rocking+=peak-floor>1.f;
 }
 log<<"Marsh lily patches: "<<lilies.size()<<"; ponds covered: "<<std::count_if(pads.begin(),pads.end(),[](int count){return count>0;})
    <<"; animated within the lake: "<<rocking<<"; invalid positions: "<<outside<<'\n';
 check(atlas.id&&atlas.width==480&&atlas.height==256&&atlas.mipmaps>=8,"all marsh plants and frog poses share one mipmapped atlas");
 check(*std::min_element(pads.begin(),pads.end())>=3&&outside==0&&rocking==int(lilies.size()),
       "lily leaves and blossoms stay in every pond and follow the moving water");
 int validCrossings=0;
 for(auto route:Passages){
  const bool safe=findCrossing(game,route);
  if(!safe)log<<"Blocked frog route: "<<route.source<<" to "<<route.destination<<'\n';
  const auto crest=frogPose(route,Emerge+.46f*FirstLeap);
  const auto land=frogPose(route,Emerge+FirstLeap+.10f);
  const auto ending=frogPose(route,SplashAt+.32f);
  const bool clear=safe&&game.walkable(route.bank)&&marsh::shore(route.bank)>.4f&&
                   marsh::shore(route.from)<=-.9f&&marsh::shore(route.to)<=-.9f&&
                   lakeAt(route.from)==route.source&&lakeAt(route.to)==route.destination&&
                   game.solidContact(route.from,route.bank-route.from,FrogClearance)>1.f&&
                   game.solidContact(route.bank,route.to-route.bank,FrogClearance)>1.f;
  validCrossings+=clear&&crest.lift>18.f&&distance(land.position,route.bank)<.01f&&land.lift==0&&
                  distance(ending.position,route.to)<.01f&&ending.opacity==0;
 }
 log<<"Pond-to-pond frog crossings with a dry landing: "<<validCrossings<<'/'<<std::size(Passages)<<'\n';
 check(validCrossings==int(std::size(Passages)),"frogs jump over dry banks, enter different ponds and dive beneath the surface");
 auto route=Passages[0];
 findCrossing(game,route);
 game.player=route.bank;
 for(V shift:{V{3,0},V{-3,0},V{4,1},V{-4,-1}})if(game.walkable(route.bank+shift)){
  game.player=route.bank+shift;break;
 }
 game.time=route.period-route.offset+Emerge+.31f;
 prepareLiveWorld();
 Image marshShot=marshReviewImage(target);
 const auto objects=worldDrawOrder(true);
 const bool submitted=std::any_of(objects.begin(),objects.end(),[](const auto& object){return object.type==DrawType;});
 check(marshShot.data&&submitted&&!frogs.empty(),"frog is visible during the first jump in the real depth-sorted playfield");
 if(marshShot.data)UnloadImage(marshShot);
 if(review&&*review){
  fs::create_directories(out/"marsh-frames");
  const Vector2 center=screen(route.bank);
  const Rectangle region{std::clamp(center.x-337.f,0.f,float(WorldW-674)),
                         std::clamp(center.y-203.f,0.f,float(H-406)),674,406};
  const double start=GetTime();
  bool exported=true;
  for(int frame=0;frame<108&&exported;++frame){
   game.time=route.period-route.offset+frame/40.f;
   prepareLiveWorld();auto image=marshReviewImage(target);
   if(!image.data){exported=false;break;}
   ImageCrop(&image,region);
   exported=ExportImage(image,(out/"marsh-frames"/TextFormat("%03d.png",frame)).string().c_str());
   UnloadImage(image);
  }
  log<<"Marsh render seconds: "<<GetTime()-start<<'\n';
  check(exported,"the game records lilies, both frog jumps and the landing splash");
 }

 UnloadRenderTexture(target);
 if(review&&*review){
  const auto desert=(out/"desert").string();
  check(runDesertTumbleweedsQA(desert.c_str()),"the expanded desert routes pass their own renderer and migration check");
 }else check(runDesertTumbleweedsQA(nullptr),"the expanded desert routes pass their own renderer check");
 game=saved;prepareCanvas(oldScale);
 return passed;
}
