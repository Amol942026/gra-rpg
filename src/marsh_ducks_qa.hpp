#pragma once
#include "marsh_boats_qa.hpp"
inline bool runMarshDucksQA(const char* review){
 using namespace marsh_ducks;
 const fs::path out=review&&*review?fs::path(review):fs::path("qa-v21");
 fs::create_directories(out);
 std::ofstream log(out/"duck-tests.txt");bool passed=true;
 auto check=[&](bool ok,const char* label){log<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';passed&=ok;log.flush();};
 check(!audioSystem.available&&IsWindowHidden(),"wildlife QA runs hidden and silent");
 check(marsh_art::floorReady&&marsh_art::waterfowlLoc>=0,"terrain and waterfowl share the lake mist shader");
 verifyMarshRoad(check,log);verifyMarshWater(check,log);verifyMarshMist(check,log);
 verifyMarshLakeBoats(check,log,std::getenv("EMBERFALL_MARSH_BOAT_REVIEW"));
 const bool atlasReady=atlas.id&&atlas.width==CellWidth*Views&&atlas.height==CellHeight*Species&&atlas.mipmaps>1;
 check(atlasReady,"all three species use a single preloaded mipmapped atlas");
 if(!atlasReady||!marsh_art::floorReady)return false;
 Image sheet=LoadImageFromTexture(atlas);if(!sheet.data)return false;
 ImageFormat(&sheet,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 const auto* pixels=static_cast<Color*>(sheet.data);
 int intact=0;
 for(int row=0;row<Species;++row)for(int col=0;col<Views;++col){
  int solid=0,clipped=0;
  for(int y=0;y<CellHeight;++y)for(int x=0;x<CellWidth;++x){
   auto a=pixels[(row*CellHeight+y)*sheet.width+col*CellWidth+x].a;
   solid+=a>128;clipped+=a>12&&(x<2||y<2||x>=CellWidth-2||y>=CellHeight-2);
  }
  intact+=solid>700&&!clipped;
 }
 UnloadImage(sheet);
 check(intact==Species*Views,"every painted view and in-between has a body and a clear gutter");
 int speciesCount[Species]={},outside=0,backwards=0;
 bool facings[32]={};float leastGap=100,shallowest=-100;
 int offshore=0;
 for(int i=0;i<LaneCount;++i){
  if(i>=LakeCount)offshore+=route(i).count;
  for(int j=0;j<route(i).count;++j)++speciesCount[sample(i,j,0).species];
  for(int step=0;step<360;++step){
   const float t=step*circuitPeriod(i)/360.f;
   for(int j=0;j<route(i).count;++j){
    const auto b=sample(i,j,t);int f=view(b.facing);
    facings[b.facing.x<0?(32-f)%32:f]=true;
    constexpr float inv=.70710678f;
    const V direction{(b.facing.x+b.facing.y)*inv,(b.facing.y-b.facing.x)*inv},side{-direction.y,direction.x};
    auto margin=[&](V p){
     return i<LakeCount?marsh::shore(p):std::min({p.x,p.y,FarBank-p.x,FarBank-p.y});
    };
    shallowest=std::max(shallowest,margin(b.position));
    for(float wing:{-.28f,.28f}){
     const V wake=b.position-direction*.62f+side*wing;
     outside+=i<LakeCount?!marsh::deep(wake):margin(wake)>=-.55f;
    }
    const V travel=normalized(sample(i,j,t+.055f).position-b.position);
    backwards+=travel.x*direction.x+travel.y*direction.y<.96f;
    for(int k=0;k<j;++k)leastGap=std::min(leastGap,distance(b.position,sample(i,k,t).position));
   }
  }
 }
 check(offshore==18,"twelve offshore lanes carry eighteen ducks along the four marsh edges");
 log<<"Ducks per species: "<<speciesCount[0]<<", "<<speciesCount[1]<<", "<<speciesCount[2]
    <<"; lakes: "<<std::size(Lanes)<<"; shallowest shore distance: "<<shallowest<<"; minimum flock separation: "<<leastGap
    <<"; misaligned travel samples: "<<backwards<<"; bearings: "<<std::count(std::begin(facings),std::end(facings),true)<<'\n';
 check(*std::min_element(speciesCount,speciesCount+Species)>0&&shallowest<-1.5f&&outside==0,
       "all birds and their wakes stay in open water through complete circuits of every lake and the outer rim");
 check(leastGap>.70f&&backwards==0&&std::count(std::begin(facings),std::end(facings),true)==32,
       "flock mates stay apart, face their direction of travel and use all 32 bearings");
 const Game saved=game;const float oldScale=renderScale;
 game=Game(12593);game.activateField(WorldLocation::Swamp);
 welcome=paused=help=false;intro={};towerStory={};game.messageTime=0;
 game.player=marsh::FishingHuts[1].pos+marsh::HutPorch;
 game.time=2.3f;mouse={-9900,-9900};hovered={};prepareCanvas(1);prepareLiveWorld();
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id){check(false,"native wildlife capture target");game=saved;prepareCanvas(oldScale);return false;}
 auto surface=[&](bool mist,bool birds){
  BeginTextureMode(target);ClearBackground(BLACK);marsh_art::ground(mist);
  if(birds)marsh_ducks::draw();
  EndTextureMode();Image im=LoadImageFromTexture(target.texture);ImageFlipVertical(&im);return im;
 };
 Image bare=surface(false,false),swimming=surface(false,true),vapor=surface(true,false),together=surface(true,true);
 int seen=0,foggy=0,attenuated=0;
 if(bare.data&&swimming.data&&vapor.data&&together.data){
  for(int j=0;j<Lanes[0].count;++j){
   const auto at=project(sample(0,j,game.time).position,screenFlat({0,0}));int found=0;
   for(int y=std::max(0,int(at.y)-30);y<std::min(H,int(at.y)+10);++y)
    for(int x=std::max(0,int(at.x)-22);x<std::min(WorldW,int(at.x)+23);++x){
     const int n=y*WorldW+x;
     auto pixel=[&](Image im){return static_cast<const Color*>(im.data)[n];};
     auto diff=[](Color a,Color b){return std::abs(int(a.r)-b.r)+std::abs(int(a.g)-b.g)+std::abs(int(a.b)-b.b);};
     int clear=diff(pixel(swimming),pixel(bare)),fog=diff(pixel(together),pixel(vapor));
     found+=fog>18;
     if(clear>40&&diff(pixel(vapor),pixel(bare))>46){++foggy;attenuated+=fog<clear*.94f;}
    }
   seen+=found>35;
  }
 }
 log<<"Species visible from the fishing hut: "<<seen<<"/3; bird contrast attenuated by real mist: "<<attenuated<<'/'<<foggy<<'\n';
 check(seen==3,"all three species are visible from the fishing hut");
 check(foggy>60&&attenuated>.85f*foggy,"the same moving fog softens birds and their water surface");
 for(auto im:{bare,swimming,vapor,together})if(im.data)UnloadImage(im);
 if(review&&*review){
  fs::create_directories(out/"duck-frames");
  auto center=project(Lanes[0].center,screenFlat({0,0}));
  Rectangle crop{std::clamp(std::floor(center.x-222),0.f,float(WorldW-440)),
                 std::clamp(std::floor(center.y-129),0.f,float(H-258)),440,258};
  const double start=GetTime();bool written=true;
  for(int f=0;f<112&&written;++f){
   game.time=2.3f+f/20.f;prepareLiveWorld();Image frame=marshReviewImage(target);
   if(!frame.data){written=false;break;}
   ImageCrop(&frame,crop);
   written=ExportImage(frame,(out/"duck-frames"/TextFormat("%03d.png",f)).string().c_str());UnloadImage(frame);
  }
  std::ofstream(out/"render-seconds.txt")<<GetTime()-start;
  check(written,"exported the swimming flock from the playable lakeshore");
 }
 UnloadRenderTexture(target);game=saved;prepareCanvas(oldScale);
 return passed;
}
