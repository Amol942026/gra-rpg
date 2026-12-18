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
