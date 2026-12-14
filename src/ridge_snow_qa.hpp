#pragma once

template<class Check>inline void checkRidgeSnow(const Game& baseline,Check check,std::ostream& log,const fs::path* review){
 game=baseline;game.player=ridge::Arrival;
 auto layer=LoadRenderTexture(W,H);
 auto sample=[&](float time){
  game.time=time;
  BeginTextureMode(layer);ClearBackground(BLANK);
  native_world::beginOpaqueFrame();wind_post::draw();native_world::finishOpaqueBackground();
  EndTextureMode();
  auto img=LoadImageFromTexture(layer.texture);
  if(img.data)ImageFlipVertical(&img);
  return img;
 };
 constexpr float t=7.85f;
 const auto hero=screen(game.player),origin=screenFlat({0,0});
 auto first=sample(t),later=sample(t+.35f),still=sample(t);
 game.player=game.player+V{1.7f,-.4f};
 const auto moved=screenFlat({0,0}),secondHero=screen(game.player);
 const int dx=int(moved.x-origin.x),dy=int(moved.y-origin.y);
 auto pan=sample(t);
 game.location=WorldLocation::MageTower;
 auto indoors=sample(t);
 int visible=0,bright=0,changed=0,leaks=0,drift=0,inside=0,peak=0,onHero=0;
 long long sum=0,error=0,signal=0;
 if(first.data&&later.data&&still.data&&pan.data&&indoors.data){
  auto alpha=[](Image img,int x,int y){return int(static_cast<const Color*>(img.data)[y*W+x].a);};
  auto nearHero=[](Vector2 p,int x,int y){return std::abs(p.x-x)<90&&std::abs(p.y-47-y)<120;};
  for(int y=0;y<H;++y)for(int x=0;x<W;++x){
   const int a=alpha(first,x,y),b=alpha(later,x,y);
   inside+=alpha(indoors,x,y)>0;
   if(x>=WorldW){leaks+=a>0||b>0;continue;}
   drift+=a!=alpha(still,x,y);
   visible+=a>=8;bright+=a>=128;changed+=std::abs(a-b)>=8;sum+=a;peak=std::max(peak,a);
   if(std::abs(x-hero.x)<20&&std::abs(y-hero.y+47)<38)onHero=std::max({onHero,a,b});
   const int u=x+dx,v=y+dy;
   if(std::min({x,y,WorldW-x,H-y,u,v,WorldW-u,H-v})<45||nearHero(hero,x,y)||nearHero(secondHero,u,v))continue;
   signal+=a;error+=std::abs(a-alpha(pan,u,v));
  }
 }
 const double mean=double(sum)/(WorldW*H*255);
 log<<"RidgeSnow visible "<<visible<<" changed "<<changed<<" coverage "<<mean<<" peak "<<peak
    <<" hero "<<onHero<<" HUD "<<leaks<<" pan "<<dx<<","<<dy<<" error "<<error<<"/"<<signal<<'\n';
 log<<"Snow pixels at half opacity or higher "<<bright<<'\n';
 check(visible>WorldW*H/100&&visible<WorldW*H/60&&changed>18000,
       "denser snowfall is visible across the weather loop");
 check(mean>.002&&mean<.0038&&peak>=110&&bright<WorldW*H/1000,
       "flakes at half opacity or higher cover less than one thousandth of the view");
 check(drift==0&&signal>20000&&error<signal/50,"paused flakes stay anchored to the terrain while the camera pans");
 check(inside==0&&leaks==0&&onHero<54,"snow is faint over the hero and absent indoors and over the side panel");
 for(auto frame:{first,later,still,pan,indoors})if(frame.data)UnloadImage(frame);
 UnloadRenderTexture(layer);game=baseline;
 if(!review)return;
 const auto dest=*review/"snieg";
 fs::create_directories(dest);
 const auto target=LoadRenderTexture(WorldW,H);
 game.player=ridge::Arrival+V{.9f,-.9f};game.time=6.9f;
 const Vector2 cursor=mouse;mouse={-20,-20};
 const auto start=GetTime();
 bool written=true;
 for(int n=0;n<80&&written;++n){
  const V move=n>=21&&n<33?V{-1,1}:V{};
  for(int k=0;k<3;++k)game.update(1.f/75,move,false);
  prepareLiveWorld();Image shot=marshReviewImage(target);
  if(!shot.data){written=false;break;}
  const auto p=screen(game.player);
  ImageCrop(&shot,{p.x-272,p.y-310,544,394});
  written=ExportImage(shot,(dest/TextFormat("%03d.png",n)).string().c_str());UnloadImage(shot);
 }
 log<<"SnowRenderSeconds "<<GetTime()-start<<" Frames 80\n";
 check(written&&distance(game.player,ridge::Arrival)<1.f,"captured falling snow and walking at the shelter in the gameplay renderer");
 UnloadRenderTexture(target);mouse=cursor;game=baseline;
}
