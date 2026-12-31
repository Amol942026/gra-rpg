#pragma once
#include "tower_atmosphere.hpp"
#include "ornament_art.hpp"

namespace tower_balcony {
Texture2D valley{},effects{},back{},front{},kit{},stone{};

// Paint a river coordinate field once, in source pixels. Narrow the banks at
// the bridge and leave its entire stone arch and the near boulder untouched.
inline Texture2D valleyFlow(){
 Image image=LoadImage("assets/media/wieza-eldrina-ruch/dolina-efekty.png");
 if(!image.data)return {};
 ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 ImageResizeCanvas(&image,1024,768,0,0,BLANK);
 struct Bank{int y,left,right;};
 constexpr Bank channel[]={
  {610,787,798},{619,805,815},{627,800,807},{635,776,791},{641,789,798},
  {649,765,783},{665,701,741},{672,702,738},{676,726,735},{687,692,721},
  {697,684,720},{706,693,734},{717,732,751},{727,752,783},{736,760,789},
  {747,741,777},{759,713,757},{769,687,747},{781,678,761},{791,648,734},
  {805,647,722},{817,620,718},{824,620,718},{835,660,665},{846,640,684},
  {860,634,692},{868,626,701},{880,569,733},{903,533,704},{920,510,737},
  {948,451,794},{960,445,844},{979,444,901},{1002,456,943},{1038,485,985},
  {1064,528,967},{1097,525,930},{1136,544,867},{1161,536,850}};
 auto pixels=static_cast<Color*>(image.data);
 const auto byte=[](float x){return static_cast<unsigned char>(std::clamp(x,0.f,1.f)*255+.5f);};
 int row=0;
 for(int y=0;y<560;++y){
  const int py=y+608;
  if(py>=1161)break;
  while(channel[row+1].y<py)++row;
  const auto a=channel[row],b=channel[row+1];
  const float f=float(py-a.y)/(b.y-a.y),l=a.left+f*(b.left-a.left),r=a.right+f*(b.right-a.right);
  const float dx=.5f*(b.right+b.left-a.left-a.right)/(b.y-a.y);
  for(int x=0;x<600;++x){
   const int px=x+420;
   const float d=std::min(px-l,r-px);
   float mask=std::clamp(d/4.f,0.f,1.f);
   if(py<610||(py>814&&py<836)||(py>=980&&py<1011&&px>542&&px<608))mask=0;
   const float u=float(py-610)/551;
   pixels[(y+164)*image.width+8+x]={byte((px-l)/(r-l)),byte(u*(1.55f-.55f*u)),
     byte(.5f+.13f*std::clamp(dx,-3.f,3.f)),byte(mask)};
  }
 }
 auto tex=LoadTextureFromImage(image);UnloadImage(image);
 SetTextureFilter(tex,TEXTURE_FILTER_BILINEAR);return tex;
}

inline std::array<ornament_art::Tile,6> deck{};
inline void bakeTerrace();
Shader flowShader{};
int effectsLoc=-1,motionLoc=-1,clockLoc=-1,riverLoc=-1;
void load(){
 valley=LoadTexture("assets/media/taras-eldrina/dolina.png");
 effects=valleyFlow();
 kit=LoadTexture("assets/media/taras-eldrina/taras.png");
 stone=LoadTexture("assets/media/taras-eldrina/kamien.png");
 for(auto tex:{&kit,&stone})if(tex->id){GenTextureMipmaps(tex);SetTextureFilter(*tex,TEXTURE_FILTER_TRILINEAR);}
 if(valley.id&&effects.id){
  flowShader=LoadShader(nullptr,"assets/shaders/dolina-ruch.fs");
  if(IsShaderValid(flowShader)&&flowShader.id!=rlGetShaderIdDefault()){
   effectsLoc=GetShaderLocation(flowShader,"effects");
   motionLoc=GetShaderLocation(flowShader,"motion");
   clockLoc=GetShaderLocation(flowShader,"clock");
   riverLoc=GetShaderLocation(flowShader,"riverMotion");
  }
 }
 if(!valley.id){
  valley=LoadTexture("assets/sprites/tower-valley.png");
 }
 back=LoadTexture("assets/sprites/tower-balcony-back.png");
 front=LoadTexture("assets/sprites/tower-balcony-front.png");
 for(auto texture:{valley,back,front})if(texture.id)SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
 bakeTerrace();
}
void unload(){
 for(auto& tile:deck)tile.free();
 for(auto texture:{valley,effects,back,front,kit,stone})if(texture.id)UnloadTexture(texture);
 if(flowShader.id&&flowShader.id!=rlGetShaderIdDefault())UnloadShader(flowShader);
 valley=effects=back=front=kit=stone={};flowShader={};effectsLoc=motionLoc=clockLoc=riverLoc=-1;
}
void birds(float time,float displacement=0){
 using namespace tower_atmosphere_motion;
 struct Flock {float period,offset,altitude,size;int count;};
 constexpr Flock flocks[]={{25.f,8.35f,206.f,1.f,5},{34.f,17.4f,299.f,1.30f,4}};
 for(const auto& flock:flocks){
  const float clock=std::fmod(time+flock.offset,flock.period);
  if(clock>=19.f)continue;
  for(int i=0;i<flock.count;++i){
   const float phase=clock/19.f;
   const float x=-111.f+displacement+1325.f*phase-i*(19.f+3.f*(i%2));
   if(x<-22||x>WorldW+22)continue;
   const float y=flock.altitude+std::sin(phase*6.f+.69f*i)*10.f+(i%2?7.f:-6.f)*i+15.f*phase;
   const auto pose=tower_atmosphere::sample(Wings,time+.137f*i,WingsPeriod);
   const float scale=flock.size*(.86f+.09f*(i%3));
   const float flap=pose.x*scale;
   const Color ink=rgb(33+i*2,42+i*2,49+i*2,218);
   const auto at=[&](float dx,float dy){return Vector2{x+dx*scale,y+dy*scale};};
   poly({at(5.8f,-.5f),at(1.f,-1.7f),at(-5.4f,-.5f+pose.z),at(-2.2f,1.4f),at(2.4f,1.f)},ink);
   poly({at(1.0f,-.7f),at(-1.0f,-3.3f-flap*3.4f),at(-4.4f*pose.y,-4.2f-flap*5.f),
         at(-3.2f,-1.2f-flap*2.f),at(-2.7f,1.f)},ink);
   poly({at(.4f,.3f),at(-.9f,2.1f+flap*3.2f),at(-4.3f*pose.y,4.0f+flap*5.f),at(-3.2f,1.2f),at(-2.f,-.35f)},ink);
  }
 }
}
void landscape(float time,Rectangle source,Rectangle destination,Color tint,float approach=0){
 if(!valley.id)return;
 const bool live=effectsLoc>=0&&motionLoc>=0&&clockLoc>=0&&riverLoc>=0;
 if(live){
  using namespace tower_atmosphere_motion;
  auto gust=tower_atmosphere::sample(Valley,time,ValleyPeriod);
  gust.z=observatory_motion::at(observatory_motion::fog,std::fmod(time,8.f)/8);
  gust.w=observatory_motion::at(observatory_motion::flame,std::fmod(time,8.f)/8);
  const auto current=tower_atmosphere::sample(River,time,RiverPeriod);
  const Vector3 clock{std::fmod(412.f+approach*44.f+time*15.3f,1370.f),std::fmod(62.f+approach*71.f+time*8.6f,1184.f),
                      std::fmod(time,24.f)/24.f};
  BeginShaderMode(flowShader);
  SetShaderValueTexture(flowShader,effectsLoc,effects);
  SetShaderValue(flowShader,motionLoc,&gust,SHADER_UNIFORM_VEC4);
  SetShaderValue(flowShader,clockLoc,&clock,SHADER_UNIFORM_VEC3);
  SetShaderValue(flowShader,riverLoc,&current,SHADER_UNIFORM_VEC4);
 }
 DrawTexturePro(valley,source,destination,{0,0},0,tint);
 if(live)EndShaderMode();
}
inline float viewProgress(V player){
 const float t=std::clamp((towerBalconyLocal(player).x-2.8f)/(11.12f-2.8f),0.f,1.f);
 return t*t*(3-2*t);
}
inline Rectangle valleyWindow(float t){
 // Uniform camera pullback. The close framing favours the left bank,
 // leaving most of the extra scenery on the side of the open balcony.
 auto crop=backdropCrop(valley);
 const float margin=.165f*(1.f-t);
 crop.x+=crop.width*margin*.055f;
 crop.y+=crop.height*margin*.37f;
 crop.width*=1-margin;crop.height*=1-margin;
 return crop;
}
void panorama(float time,bool withBirds=true,float reveal=1.f){
 if(!valley.id)return;
 landscape(time,valleyWindow(reveal),{0,0,WorldW,WorldH},WHITE,1.f-reveal);
 if(withBirds)birds(time,58.f*(1.f-reveal));
}
// Endpoints and the collision discs use the same local centres. Each
// static layer is painted at four samples per axis on a transparent FBO.
inline void paintDeck(Vector2 anchor,int layer,Texture2D roseArt){
 const auto at=[&](float x,float y){return Vector2{anchor.x+x,anchor.y+y};};
 const auto stroke=[&](Vector2 a,Vector2 b,Color c,float width=1.f){DrawLineEx(a,b,width,c);};
 const auto surface=[&](Texture2D tex,Rectangle r,Vector2 a,Vector2 b,Vector2 c,Vector2 d,Color tint){
  rlSetTexture(tex.id);rlBegin(RL_QUADS);rlColor4ub(tint.r,tint.g,tint.b,tint.a);
  const float u=r.x/tex.width,v=r.y/tex.height,du=r.width/tex.width,dv=r.height/tex.height;
  rlTexCoord2f(u,v);rlVertex2f(a.x,a.y);
  rlTexCoord2f(u,v+dv);rlVertex2f(d.x,d.y);
  rlTexCoord2f(u+du,v+dv);rlVertex2f(c.x,c.y);
  rlTexCoord2f(u+du,v);rlVertex2f(b.x,b.y);
  rlEnd();rlSetTexture(0);
 };
 const Color bronze=rgb(183,144,82),shadow=rgb(28,36,53),lip=rgb(133,151,154);
 if(layer>=2){
  const int k=layer-2;
  const bool near=k>=2;
  const auto p=at((k%2)*TowerPostX,near?TowerPostY:-TowerPostY);
  const float w=near?31:30,h=w*3.58f;
  ellipse(p.x,p.y+1,14,4,Fade(shadow,.72f));
  DrawTexturePro(kit,{35,531,175,622},{p.x-w*.5f,p.y-h+4,w,h},{},0,near?WHITE:rgb(224,233,251));
  // Gold lips and inlaid star on the shaft, visible even at normal zoom.
  stroke({p.x-8,p.y-4},{p.x+8,p.y-4},bronze,.9f);
  stroke({p.x-9,p.y-h*.623f},{p.x+9,p.y-h*.623f},rgb(216,181,114),1.f);
  diamond(p.x,p.y-h*.385f,3.8f,6,shadow);
  diamond(p.x,p.y-h*.385f,3.f,5,bronze);
  diamond(p.x,p.y-h*.385f,1.6f,3.1f,rgb(64,106,144));
  return;
 }
 const auto railing=[&](float x,float y,float end,float rise,Rectangle r,Color color){
  surface(kit,r,at(x,y-59),at(end,rise-59),at(end,rise+3),at(x,y+3),color);
 };
 constexpr Rectangle longRail{21,111,1216,315},shortRail{38,111,350,315};
 if(layer==0){
  // The actual stone floor extends down through three courses of masonry.
  for(int row=0;row<3;row++){
   const float top=62+row*7.f,low=top+7;
   const Color side=rgb(113-row*18,134-row*17,159-row*16);
   surface(stone,{23,44,682,114},at(-5,top),at(251,top),at(251,low),at(-5,low),side);
   surface(stone,{135,24,331,100},at(251,top),at(298,top-24),at(298,low-24),at(251,low),shade(side,.82f));
   surface(stone,{153,0,412,203},at(298,top-100),at(298,top-24),at(298,low-24),at(298,low-100),shade(side,.68f));
   const Color border=row==0?bronze:shadow;
   stroke(at(-5,low),at(251,low),border,1.4f);
   stroke(at(251,low),at(298,low-24),border,1.4f);
  }
  for(int row=0;row<6;++row)for(int col=0;col<7;++col){
   const auto edge=[](float y){return std::min(298.f,298.f-2*(std::abs(y)-38));};
   const float y=-62+row*(124.f/6),bottom=y+124.f/6;
   const float x=-5+col*42.5f,right=x+42.5f;
   const float a=col==6?edge(y):right,b=col==6?edge(bottom):right;
   const unsigned seed=Game::hash(row,41+col);
   Color tint=rgb(158+seed%22,173+seed%19,200+seed%18);
   const float s=col%2?-1.f:1.f;
   surface(stone,{float(col%2?731:5),float(seed%165),s*720,523},at(x,y),at(a,y),at(b,bottom),at(x,bottom),tint);
   stroke(at(x,y),at(a,y),Fade(shadow,.66f));
   stroke(at(x,y),at(x,bottom),Fade(shadow,.68f));
   stroke(at(x+1,y+1),at(a,y+1),Fade(lip,.38f));
  }
  for(int s:{-1,1})for(float pad:{5.f,9.f}){
   const float y=s*(62-pad),h=s*(38-pad*.5f);
   stroke(at(0,y),at(250-pad,y),bronze,1.4f);
   stroke(at(250-pad,y),at(298-pad,h),bronze,1.4f);
   stroke(at(298-pad,h),at(298-pad,0),bronze,1.4f);
  }
  const auto rose=at(138,0);
  ellipse(rose.x,rose.y+1,69,34,shadow);
  ellipseOutline(rose.x,rose.y,71,35,bronze);
  DrawTexturePro(roseArt.id?roseArt:kit,roseArt.id?Rectangle{0,0,float(roseArt.width),float(roseArt.height)}:Rectangle{251,589,521,517},{rose.x-66,rose.y-33,132,66},{},0,rgb(202,211,228));
  for(float x:{37.f,234.f}){
   auto p=at(x,0);
   diamond(p.x,p.y,14,7,bronze);diamond(p.x,p.y,11,5,shadow);diamond(p.x,p.y,5,2,lip);
  }
  railing(0,-62,250,-62,longRail,rgb(185,202,225));
  railing(250,-62,296,-39,shortRail,rgb(192,202,218));
  stroke(at(0,-120),at(250,-120),rgb(208,177,119),1.2f);
  stroke(at(250,-120),at(296,-97),bronze,1.2f);
  return;
 }
 // Viewed along its length, the end rail has a very narrow top face.
 for(int j=0;j<=4;++j){
  const float y=-38+j*19;
  stroke(at(296,y-57),at(296,y),shadow,7);
  stroke(at(295,y-57),at(295,y),lip,3);
  diamond(anchor.x+296,anchor.y+y-3,6,3,bronze);
 }
 stroke(at(296,-96),at(296,-18),shadow,8);
 stroke(at(296,-96),at(296,-18),bronze,5);
 stroke(at(294,-96),at(294,-18),rgb(250,220,149),1.2f);
 stroke(at(297,-96),at(297,-18),rgb(96,71,55),1.6f);
 for(float y:{-96.f,-57.f,-18.f}){
  diamond(anchor.x+296,anchor.y+y,5,4,shadow);
  diamond(anchor.x+296,anchor.y+y,4,3,bronze);
  ellipse(anchor.x+295,anchor.y+y-1,2.1f,1.8f,rgb(234,211,162));
 }
 railing(250,62,296,39,shortRail,WHITE);
 railing(0,62,250,62,longRail,WHITE);
 stroke(at(0,4),at(250,4),rgb(224,190,126),1.35f);
 stroke(at(250,4),at(296,-19),rgb(208,170,102),1.35f);
 stroke(at(0,62),at(250,62),lip,1.1f);
}
inline Rectangle section(int layer){
 if(layer==0)return {-8,-126,316,214};
 if(layer==1)return {-4,-102,312,172};
 const float x=((layer-2)%2)*TowerPostX;
 return {x-18,(layer<4?-TowerPostY:TowerPostY)-110,36,118};
}
inline void bakeTerrace(){
 if(!kit.id||!stone.id)return;
 Image compass=LoadImage("assets/media/detale-obserwatorium/rozeta.png");
 Texture2D rose{};
 if(compass.data){
  ImageFormat(&compass,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  // Remove the matte outside the brass rim before filtering.
  for(int y=0;y<compass.height;++y)for(int x=0;x<compass.width;++x){
   const float u=2*(x+.5f)/compass.width-1,v=2*(y+.5f)/compass.height-1;
   auto& c=static_cast<Color*>(compass.data)[y*compass.width+x];
   c.a=static_cast<unsigned char>(255.f*std::clamp((.981f-std::sqrt(u*u+v*v))*140.f,0.f,1.f));
  }
  rose=LoadTextureFromImage(compass);UnloadImage(compass);
  if(rose.id){GenTextureMipmaps(&rose);SetTextureFilter(rose,TEXTURE_FILTER_TRILINEAR);}
 }
 for(int i=0;i<int(deck.size());++i){
  const auto r=section(i);
  constexpr int detail=4;
  const auto target=LoadRenderTexture(int(r.width)*detail,int(r.height)*detail);
  if(!target.id)break;
  BeginTextureMode(target);
  ClearBackground(BLANK);
  BeginMode2D({{0,0},{0,0},0,detail});
  native_world::beginSourceOver();
  paintDeck({-r.x,-r.y},i,rose);
  EndBlendMode();EndMode2D();EndTextureMode();
  auto pixels=LoadImageFromTexture(target.texture);
  UnloadRenderTexture(target);
  if(!pixels.data)break;
  ImageFlipVertical(&pixels);
  deck[i].bake(pixels,int(r.width),int(r.height));
  UnloadImage(pixels);
 }
 if(rose.id)UnloadTexture(rose);
}
void terrace(bool foreground){
 const auto anchor=screen(towerBalconyPoint(6.1f));
 if(anchor.x>WorldW+36||anchor.x<-340)return;
 if(!deck.back().normal.id){
  const auto tex=foreground?front:back;
  if(tex.id)DrawTexturePro(tex,{0,0,480,320},{anchor.x-64,anchor.y-160,480,320},{},0,WHITE);
  return;
 }
 const auto draw=[&](int i,float opacity){
  const auto r=section(i);
  deck[i].draw(anchor.x+r.x,anchor.y+r.y,opacity);
 };
 const auto q=towerBalconyLocal(game.player);
 if(foreground){
  const float close=ridge::stairBlend(.45f,1.8f,q.y)*ridge::stairBlend(5.8f,7.3f,q.x);
  draw(1,1.f-.49f*close);
 }else draw(0,1);
 const auto hero=screen(game.player);
 for(int k=0;k<4;++k){
  const bool near=k>=2;
  const Vector2 p{anchor.x+k%2*TowerPostX,anchor.y+(near?TowerPostY:-TowerPostY)};
  const auto flame=observatory_motion::at(observatory_motion::flame,std::fmod(game.time+1.6f*k,8.f)/8);
  if(!foreground)ridge_art::radiance({p.x,p.y+(near?-9.f:9.f)},54,24,Fade(rgb(255,182,96),.28f*flame));
  if(foreground!=(p.y>hero.y))continue;
  const float opacity=foreground?.32f+.68f*ridge::stairBlend(9.f,34.f,std::abs(p.x-hero.x)):1.f;
  draw(2+k,opacity);
  const Vector2 f{p.x,p.y-(near?31:30)*3.58f*.826f+4};
  ridge_art::radiance(f,30,30,Fade(rgb(250,156,53),.25f*flame*opacity));
  ridge_art::radiance(f,12,15,Fade(rgb(255,228,147),.48f*flame*opacity));
 }
}
}
