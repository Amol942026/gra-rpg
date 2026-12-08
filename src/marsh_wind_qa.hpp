#pragma once

template<class Check>
void verifyMarshWind(Check check,std::ostream& report){
 const bool ready=wind_post::marshUniform>=0&&wind_post::marshLandUniform>=0&&
                  marsh_art::mistBanks.id&&marsh_art::land.id;
 check(ready,"marsh wind uses loaded painted wisps and the lake depth mask");
 if(!ready)return;
 const auto target=LoadRenderTexture(W,H);
 check(target.id!=0,"marsh wind can be sampled at native resolution");
 if(!target.id)return;
 const Game saved=game;
 const float oldScale=renderScale;
 prepareCanvas(1.f);
 game.activateField(WorldLocation::Swamp);
 game.player=marsh::FishingHuts[1].pos+marsh::HutPorch;
 const Vector2 origin=screenFlat({0,0}),player=screen(game.player);
 const auto layer=[&](float time){
  game.time=time;
  BeginTextureMode(target);ClearBackground(BLANK);
  native_world::beginOpaqueFrame();wind_post::draw();native_world::finishOpaqueBackground();
  EndTextureMode();
  Image image=LoadImageFromTexture(target.texture);
  if(image.data)ImageFlipVertical(&image);
  return image;
 };
 constexpr float start=8.6f;
 const Image first=layer(start),later=layer(10.05f);
 game.player=game.player+V{1.25f,-.90f};
 const Vector2 moved=screenFlat({0,0});
 const Image panned=layer(start);
 const int dx=int(moved.x-origin.x),dy=int(moved.y-origin.y);
 const auto pixel=[](Image image,int x,int y){return static_cast<const Color*>(image.data)[y*W+x];};
 int occupied=0,dry=0,dense=0,animated=0,green=0,peak=0,deep=0,lakePeak=0,heroPeak=0,hud=0,registration=0,error=0,signal=0;
 if(first.data&&later.data&&panned.data){
  for(int y=16;y<H-16;y+=3)for(int x=0;x<W;x+=3){
   const auto a=pixel(first,x,y);
   const int opacity=std::max(a.a,pixel(later,x,y).a);
   if(x>=WorldW){hud+=opacity!=0;continue;}
   peak=std::max(peak,opacity);
   animated+=std::abs(int(a.a)-pixel(later,x,y).a)>=3;
   const float u=(x+.5f-origin.x)/80.f,v=(y+.5f-origin.y)/40.f;
   const float shore=marsh::shore({u+v,v-u});
   if(shore>.60f){
    ++dry;dense+=a.a>=26;
    if(a.a>=6){++occupied;green+=a.g>a.r&&a.g>a.b;}
   }
   if(shore<-2.4f){++deep;lakePeak=std::max(lakePeak,opacity);}
   if(std::hypot(float(x)-player.x,float(y)-player.y+47.f)<36.f)heroPeak=std::max(heroPeak,opacity);
  }
  // The hero and viewport edge fades are deliberately local. Compare the
  // shared band of world pixels beyond both fades after an integer camera pan.
  for(int y=700;y<806;++y)for(int x=30;x<WorldW-30;++x){
   if(x+dx<30||x+dx>=WorldW-30||y+dy<700||y+dy>=806)continue;
   const int before=pixel(first,x,y).a,after=pixel(panned,x+dx,y+dy).a;
   registration+=before>=3;
   signal+=before;
   error+=std::abs(before-after);
  }
 }
 report<<"Marsh wind green / visible land, dense / land, changing, peak, water peak / samples, hero, HUD, aligned error / signal: "
       <<green<<'/'<<occupied<<", "<<dense<<'/'<<dry<<", "<<animated<<", "<<peak<<", "
       <<lakePeak<<'/'<<deep<<", "<<heroPeak<<", "<<hud<<", "<<error<<'/'<<signal<<'\n';
 check(dry>1000&&dense>.30f*dry&&green==occupied&&animated>960&&peak>=65,
       "denser green fog covers the marsh ground and changes as it drifts");
 const float maximum=255.f*wind_post::MarshMist.opacity;
 check(peak<=std::ceil(maximum)+1&&deep>800&&lakePeak<=std::ceil(.18f*maximum)+1,
       "light green fog leaves the open lake and its pale fog clear");
 check(heroPeak<=std::ceil(.24f*maximum)+2&&hud==0,
       "fog keeps the hero readable and stays inside the world viewport");
 check(registration>500&&error<std::max(12,signal/45),"marsh wind stays fixed in world coordinates during a camera pan");
 for(Image image:{first,later,panned})if(image.data)UnloadImage(image);
 UnloadRenderTexture(target);game=saved;prepareCanvas(oldScale);
}

inline bool captureMarshWind(const fs::path& output){
 prepareMarshBestiary(false);
 game.player=marsh::CausewayLantern+V{2.1f,-.25f};
 game.facing=normalized(marsh::CausewayLantern-game.player);
 game.animation.face(game.facing.x,game.facing.y);
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const auto frames=output/"wind-frames";
 fs::create_directories(frames);
 const auto lantern=screen(marsh::CausewayLantern);
 const Rectangle crop{lantern.x-214,lantern.y-198,536,343};
 constexpr int Fps=20,FrameCount=72;
 const double start=GetTime();
 bool written=true;
 for(int f=0;f<FrameCount&&written;++f){
  game.time=8.6f+float(f)/Fps;
  prepareLiveWorld();
  Image image=marshReviewImage(target);
  if(!image.data){written=false;break;}
  ImageCrop(&image,crop);
  written=image.width==536&&image.height==343&&ExportImage(image,(frames/TextFormat("%03d.png",f)).string().c_str());
  UnloadImage(image);
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return written;
}
