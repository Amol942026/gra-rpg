#pragma once

inline bool runDesertTumbleweedsQA(const char* review){
 using namespace desert_tumbleweeds;
 const fs::path out=review&&*review?fs::path(review):fs::path("qa-tumbleweeds");
 fs::create_directories(out);
 std::ofstream log(out/"tests.txt");
 bool passed=true;
 const auto check=[&](bool ok,const char* label){
  log<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';passed&=ok;
 };
 check(IsWindowHidden()&&!audioSystem.available,"hidden window and no audio device");
 const bool atlasReady=atlas.id&&atlas.width==448&&atlas.height==192&&atlas.mipmaps>=8;
 check(atlasReady,"both paintings, contact shadow and mipmaps load in a single atlas");
 if(!atlasReady)return false;
 const auto contactTarget=LoadRenderTexture(144,112);
 if(!contactTarget.id){check(false,"native ground-contact render target");return false;}
 float highestGap=0,deepestContact=0;
 int contactFrames=0;
 for(float diameter:{MinDiameter,MaxDiameter})for(int variant=0;variant<2;++variant)for(int turn=0;turn<16;++turn){
  const float angle=2*PI*turn/16.f;
  visible={{Vector2{72,80},Pose{{},angle,0.f,1.f},0.f,diameter/tumbleweed_contact::Diameter,variant}};
  BeginTextureMode(contactTarget);ClearBackground(BLANK);draw(0);EndTextureMode();
  Image pixels=LoadImageFromTexture(contactTarget.texture);
  if(pixels.data){
   ImageFlipVertical(&pixels);
   const auto* colors=static_cast<const Color*>(pixels.data);
   int bottom=-1;
   for(int y=0;y<pixels.height;++y)for(int x=0;x<pixels.width;++x)
    if(colors[y*pixels.width+x].a>=40)bottom=y;
   if(bottom>=0){
    ++contactFrames;
    highestGap=std::max(highestGap,80.f-(bottom+1));
    deepestContact=std::max(deepestContact,bottom+1-80.f);
   }
   UnloadImage(pixels);
  }
 }
 UnloadRenderTexture(contactTarget);
 visible.clear();
 log<<"Contact poses: "<<contactFrames<<"; highest gap px: "<<highestGap
    <<"; furthest contact px under surface: "<<deepestContact<<'\n';
 check(contactFrames==64&&highestGap<=2.f&&deepestContact<=2.f,
       "painted twigs stay in contact as both silhouettes roll through a full turn");

 const Game saved=game;
 const float oldScale=renderScale;
 game=Game(12593);
 game.activateField(WorldLocation::Desert);
 const auto paths=buildRoutes(game);
 int rolled=0,invalid=0,reverse=0,both[2]={},grounded=0,hops=0;
 float maxChangeOfElevation=0,maxHop=0;
 bool hiddenReset=true;
 std::array<bool,16> quadrants{};
 float minDiameter=100.f,maxDiameter=0;
 for(const auto& route:paths){
  ++both[route.variant];
  quadrants[int(route.center.y/36)*4+int(route.center.x/36)]=true;
  minDiameter=std::min(minDiameter,route.diameter);maxDiameter=std::max(maxDiameter,route.diameter);
  const float start=route.period-route.delay;
  hiddenReset&=sample(route,start-.03f).opacity==0&&sample(route,start+.001f).opacity<.01f;
  Pose previous=sample(route,start);
  float minHeight=100,maxHeight=-100;
  for(int step=1;step<240;++step){
   const auto pose=sample(route,start+route.passage*step/240.f);
   const float height=game.elevation(pose.position);
   minHeight=std::min(minHeight,height);maxHeight=std::max(maxHeight,height);
   invalid+=!game.walkable(pose.position)||desertWater(pose.position,.40f);
   if(pose.opacity>.05f&&previous.opacity>.05f){
    const V delta=pose.position-previous.position;
    reverse+=delta.x-delta.y<=0||pose.turn<=previous.turn;
    ++rolled;
   }
   grounded+=pose.lift<.18f;hops+=pose.lift>1.f;
   maxHop=std::max(maxHop,pose.lift);
   previous=pose;
  }
  maxChangeOfElevation=std::max(maxChangeOfElevation,maxHeight-minHeight);
 }
 log<<"Paths: "<<paths.size()<<"; variants: "<<both[0]<<'/'<<both[1]<<"; rolling samples: "<<rolled
    <<"; grounded: "<<grounded<<"; hops: "<<hops<<"; max hop px: "<<maxHop
    <<"; max elevation change: "<<maxChangeOfElevation<<"; blocked: "<<invalid<<"\n";
 check(paths.size()==Crossings.size()&&both[0]>0&&both[1]>0&&invalid==0,
       "all desert crossings stay on walkable sand, away from solid props and water");
 log<<"Occupied desert sectors: "<<std::count(quadrants.begin(),quadrants.end(),true)
    <<"/16; diameters px: "<<minDiameter<<" to "<<maxDiameter<<'\n';
 check(std::all_of(quadrants.begin(),quadrants.end(),[](bool covered){return covered;})&&minDiameter>=MinDiameter&&maxDiameter>=52,
       "larger tumbleweeds populate all sixteen sectors of the desert");
 check(rolled>6000&&reverse==0&&hiddenReset,"gusts roll the plants downwind before the next passage");
 check(grounded>4800&&hops>0&&maxHop<=7&&maxChangeOfElevation>.6f,
       "plants track dune height and hop only a few pixels");
 if(const char* legacy=std::getenv("EMBERFALL_TUMBLEWEED_LEGACY")){
  bool legacyGood=false;
  try{
   const auto snapshot=saves::read(legacy);
   const auto oldRoutes=buildRoutes(snapshot.game);
   legacyGood=snapshot.game.inDesert()&&oldRoutes.size()>=Crossings.size()-2;
   for(const auto& route:oldRoutes)for(int step=0;step<=96;++step)
    legacyGood&=snapshot.game.walkable(path(route,step/96.f));
   log<<"Legacy paths: "<<oldRoutes.size()<<'\n';
  }catch(const std::exception& error){log<<"Legacy save error: "<<error.what()<<'\n';}
  check(legacyGood,"an existing campaign save receives safe crossings when loaded");
 }
 if(paths.empty()){game=saved;return false;}

 welcome=paused=help=false;intro={};towerStory={};game.messageTime=0;
 mouse={-9900,-9900};hovered={};
 const Route& first=paths.front();
 game.player=DesertArrival+V{2.f,2.1f};
 const float firstPass=first.period-first.delay;
 game.time=firstPass+first.passage*.38f;
 prepareCanvas(1.f);prepareLiveWorld();prepareVisible();
 const auto countAmbient=[](const auto& order){
  return std::count_if(order.begin(),order.end(),[](const auto& object){return object.type==DrawType;});
 };
 check(!visible.empty()&&countAmbient(worldDrawOrder(true))>0&&countAmbient(worldDrawOrder())==0,
       "the world renderer depth sorts visible plants while pointer picking ignores them");
 const Pose tracked=sample(first,game.time);
 const auto anchor=screen(tracked.position);
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id){check(false,"native render target");game=saved;prepareCanvas(oldScale);return false;}
 const auto shot=marshReviewImage(target);
 const auto heldAtlas=atlas;atlas={};
 const auto bare=marshReviewImage(target);
 atlas=heldAtlas;
 int differences=0;
 if(shot.data&&bare.data){
  const auto* withPlant=static_cast<const Color*>(shot.data);
  const auto* withoutPlant=static_cast<const Color*>(bare.data);
  for(int y=std::max(0,int(anchor.y)-58);y<std::min(H,int(anchor.y)+18);++y)
   for(int x=std::max(0,int(anchor.x)-36);x<std::min(WorldW,int(anchor.x)+36);++x){
    const int j=y*WorldW+x;
    differences+=std::abs(int(withPlant[j].r)-withoutPlant[j].r)+
                 std::abs(int(withPlant[j].g)-withoutPlant[j].g)+
                 std::abs(int(withPlant[j].b)-withoutPlant[j].b)>25;
   }
 }
 log<<"Visible plant and shadow pixels near entrance: "<<differences<<'\n';
 check(differences>100,"the rolling plant and its shadow draw under desert weather at the entrance");
 if(shot.data)UnloadImage(shot);
 if(bare.data)UnloadImage(bare);

 if(review&&*review){
  fs::create_directories(out/"frames");
  const auto center=screen(first.center);
  constexpr int width=568,height=288,frameCount=108;
  const Rectangle crop{std::clamp(std::floor(center.x-width*.5f),0.f,float(WorldW-width)),
                       std::clamp(std::floor(center.y-height*.53f),0.f,float(H-height)),width,height};
  const double began=GetTime();
  bool success=true;
  for(int frame=0;frame<frameCount&&success;++frame){
   game.time=firstPass+first.passage*(.105f+.785f*frame/(frameCount-1));
   prepareLiveWorld();
   auto image=marshReviewImage(target);
   if(!image.data){success=false;break;}
   ImageCrop(&image,crop);
   success=ExportImage(image,(out/"frames"/TextFormat("%03d.png",frame)).string().c_str());
   UnloadImage(image);
  }
  std::ofstream(out/"render-seconds.txt")<<GetTime()-began;
  check(success,"the playable desert scene exports all preview frames");
 }
 UnloadRenderTexture(target);
 game.activateField(WorldLocation::Forest);
 prepareVisible();
 check(visible.empty()&&countAmbient(worldDrawOrder(true))==0,"tumbleweeds are exclusive to the desert");
 game=saved;
 cached=false;
 prepareCanvas(oldScale);
 return passed;
}
