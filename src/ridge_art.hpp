#pragma once
#include "copper_owl_atlas.hpp"
namespace ridge_art {
inline Texture2D scenery{},passArt{},panorama{},rock{},field{},mini{};
inline Shader terrain{},highlandPalette{};
inline int speciesLoc=-1;
inline int originLoc=-1,clockLoc=-1,driftLoc=-1,mineralLoc=-1,skyLoc=-1;
inline Texture2D texture(const char* name){
 const std::string path=std::string("assets/media/gran-zacmienia/")+name;
 Texture2D t=LoadTexture(path.c_str());
 if(t.id)SetTextureFilter(t,TEXTURE_FILTER_BILINEAR);return t;
}
inline Vector2 mapPoint(V p){return {90+(p.x-p.y)*.77f,30+(p.x+p.y-119)*.82f};}
inline void load(){
 highlandPalette=LoadShader(nullptr,"assets/shaders/ubior-grani.fs");speciesLoc=GetShaderLocation(highlandPalette,"warden");
 scenery=texture("obiekty.png");passArt=texture("przelecz.png");panorama=texture("panorama.png");rock=texture("lupek.png");
 if(rock.id){GenTextureMipmaps(&rock);SetTextureFilter(rock,TEXTURE_FILTER_TRILINEAR);SetTextureWrap(rock,TEXTURE_WRAP_REPEAT);}
 loadOwl();
 constexpr int n=640;
 Image mask=GenImageColor(n,n,BLACK),map=GenImageColor(180,112,BLANK);
 auto pixels=static_cast<Color*>(mask.data);
 auto channel=[](float v){return static_cast<unsigned char>(std::lround(255*std::clamp(v,0.f,1.f)));};
 for(int y=0;y<n;y++)for(int x=0;x<n;x++){
  const V p{(x+.5f)*MapSize/n,(y+.5f)*MapSize/n};
  const float edge=ridge::margin(p),road=ridge::road(p);
  const bool bridge=ridge::bridgeDeck(p);
  pixels[y*n+x]={channel(.5f+edge/16),channel((2.f-road)/1.25f),static_cast<unsigned char>(bridge?255:0),255};
  if(edge>0){
   auto q=mapPoint(p);ImageDrawPixel(&map,int(q.x),int(q.y),bridge?rgb(146,127,99):road<1.6f?rgb(169,162,140):edge<.9f?rgb(69,77,94):rgb(108,125,141));
  }
 }
 field=LoadTextureFromImage(mask);mini=LoadTextureFromImage(map);UnloadImage(mask);UnloadImage(map);
 SetTextureFilter(field,TEXTURE_FILTER_BILINEAR);
 terrain=LoadShader("assets/shaders/mokradla.vs","assets/shaders/gran-zacmienia.fs");
 originLoc=GetShaderLocation(terrain,"origin");clockLoc=GetShaderLocation(terrain,"moment");
 driftLoc=GetShaderLocation(terrain,"cameraDrift");mineralLoc=GetShaderLocation(terrain,"mineral");skyLoc=GetShaderLocation(terrain,"horizon");
 const float extent=float(MapSize);SetShaderValue(terrain,GetShaderLocation(terrain,"extent"),&extent,SHADER_UNIFORM_FLOAT);
}
inline void prop(int type,int w,int h){
 const int i=type-RidgePropStart;
 const bool pass=i>=6;
 DrawTexturePro(pass?passArt:scenery,{float((i%3)*360),pass?512.f:float((i/3)*460),360,460},{0,0,float(w),float(h)},{},0,WHITE);
}
inline float mirrorWidth(int index,float row){
 const float angle=game.ridgeMirrorAngle(index);
 const float face=std::sqrt(.045f+.955f*std::cos(angle)*std::cos(angle));
 const float t=std::clamp((row-138.f)/11.f,0.f,1.f);
 return face+(1-face)*t*t*(3-2*t);
}
inline void ground(){
 const auto origin=screen({0,0});const Vector2 drift{(game.player.x-game.player.y)*.00047f,(game.player.x+game.player.y-140)*.00065f};
 BeginShaderMode(terrain);
 SetShaderValue(terrain,originLoc,&origin,SHADER_UNIFORM_VEC2);SetShaderValue(terrain,driftLoc,&drift,SHADER_UNIFORM_VEC2);
 SetShaderValue(terrain,clockLoc,&game.time,SHADER_UNIFORM_FLOAT);
 SetShaderValueTexture(terrain,mineralLoc,rock);SetShaderValueTexture(terrain,skyLoc,panorama);
 DrawTexturePro(field,{0,0,float(field.width),float(field.height)},{0,0,WorldW,H},{},0,WHITE);EndShaderMode();
}
inline void segment(V a,V b,Color c,float width=1,float rise=0){
 auto x=screen(a),y=screen(b);line(x.x,x.y-rise,y.x,y.y-rise,c,width);
}
inline void quad(V a,V b,V c,V d,Color color){
 auto p=screen(a),q=screen(b),r=screen(c),s=screen(d);
 if((q.x-p.x)*(r.y-p.y)-(q.y-p.y)*(r.x-p.x)>0){std::swap(q,s);}
 DrawTriangle(p,q,r,color);DrawTriangle(p,r,s,color);
}
inline void crossing(V a,V b,float width,int count,bool bridge){
 const V forward=normalized(b-a),side=V{-forward.y,forward.x}*width;
 const float span=distance(a,b);
 for(int i=0;i<count;i++){
  const V start=a+forward*(span*i/count),end=a+forward*(span*(i+1)/count);
  const int v=int(Game::hash(i,31)%14);
  quad(start-side,start+side,end+side,end-side,bridge?rgb(81+v,74+v,66+v):rgb(95+v,105+v,117+v));
  segment(start-side,start+side,bridge?rgb(130+v,117+v,93+v):rgb(147+v,154+v,161+v),2);
  if(bridge){
   segment(start-side*.70f,end-side*.70f,rgb(59,50,45),1);
   segment(start+side*.65f,end+side*.65f,rgb(61,56,52),1);
  }
 }
 if(!bridge)return;
 for(float sign:{-1.f,1.f}){
  const V offset=side*sign;
  for(int i=0;i<=6;i++){
   const V post=a+(b-a)*(i/6.f)+offset;const auto q=screen(post);
   line(q.x,q.y+2,q.x,q.y-27,rgb(76,67,56),5);line(q.x-1,q.y-23,q.x+1,q.y-26,rgb(175,160,119),3);
   if(i<6){
    const V next=a+(b-a)*((i+1)/6.f)+offset,mid=(post+next)*.5f;const auto m=screen(mid),n=screen(next);
    for(float h:{14.f,24.f}){line(q.x,q.y-h,m.x,m.y-h+3,rgb(109,96,78),2);line(m.x,m.y-h+3,n.x,n.y-h,rgb(109,96,78),2);}
   }
  }
 }
}
inline void ray(V a,V b){
 auto p=screen(a),q=screen(b);p.y-=65;
 line(p.x,p.y,q.x,q.y-3,rgb(250,198,103,34),8);
 line(p.x,p.y,q.x,q.y-3,rgb(255,225,146,153),1.8f);
 for(int i=0;i<8;i++){const float t=std::fmod(game.time*.23f+i/8.f,1.f);
  DrawCircleV({p.x+(q.x-p.x)*t,p.y+(q.y-p.y-3)*t},1.4f,Fade(Gold,.68f));}
 ellipse(q.x,q.y,18,8,rgb(255,219,129,54));
}
inline void routes(){
 if(passArt.id){
  // The posts are at x=53 and 1483 on the painted plate. Register them to the abutments.
  const auto left=screen(ridge::BridgeA),right=screen(ridge::BridgeB);
  const float dx=(right.x-left.x)/1430.f,dy=(right.y-left.y)/1430.f;
  const float scaleY=.93f;
  if(right.x+70>=0&&left.x-70<=WorldW&&std::max(left.y,right.y)+120>=0&&std::min(left.y,right.y)-240<=H){
   rlSetTexture(passArt.id);rlBegin(RL_QUADS);rlColor4ub(220,226,233,255);
   for(auto uv:std::array<Vector2,4>{{{0,0},{0,375},{1536,375},{1536,0}}}){
    rlTexCoord2f(uv.x/1536.f,uv.y/1024.f);
    rlVertex2f(left.x+(uv.x-53)*dx,left.y+(uv.x-53)*dy+(uv.y-250)*scaleY);
   }
   rlEnd();rlSetTexture(0);
  }
 }else crossing(ridge::BridgeA,ridge::BridgeB,1.58f,28,true);
 crossing(ridge::StairFoot+V{2,-3},ridge::StairHead,1.6f,19,false);
 const bool open[]={game.ridgeLight.steps,game.ridgeLight.gate,game.ridgeLight.vault};
 for(int i=0;i<3;i++){
  const auto& b=ridge::Barriers[i];const V side{-b.forward.y,b.forward.x};
  if(open[i])continue;
  for(int k=-13;k<=13;k++){
   const V base=b.center+side*(k*.33f);if(ridge::margin(base)<.1f)continue;
   const auto at=screen(base);const int n=Game::hash(k+17,i)%13;
   Vector2 l{at.x-13,at.y+4},r{at.x+13,at.y+4},top{at.x-5+n*.45f,at.y-15-n*(i==0?.7f:1.55f)};
   DrawTriangle(l,r,top,rgb(128+n,166+n,183+n,241));
   DrawTriangle({at.x,at.y+4},r,top,rgb(166+n,191+n,204+n,238));
   line(l.x,l.y,top.x,top.y,rgb(206,225,230),1);
  }
 }
 if(game.ridgeLight.steps)ray(ridge::Mirrors[0],ridge::Barriers[0].center);
 if(game.ridgeLight.fork)ray(ridge::Mirrors[1],game.ridgeLight.fork==1?ridge::Gate:ridge::VaultDoor);
 ray(ridge::Mirrors[2],game.ridgeLight.beamEnd());
}
template<class Paint>inline bool paintNative(int type,bool mask,Paint paint){
 if(mask||speciesLoc<0)return paint();
 const float warden=type==PassWarden?1.f:0.f;
 BeginShaderMode(highlandPalette);SetShaderValue(highlandPalette,speciesLoc,&warden,SHADER_UNIFORM_FLOAT);
 const bool hit=paint();EndShaderMode();return hit;
}
inline void unload(){
 if(highlandPalette.id&&highlandPalette.id!=rlGetShaderIdDefault())UnloadShader(highlandPalette);
 for(auto t:{scenery,passArt,owl,owlParts,panorama,rock,field,mini})if(t.id)UnloadTexture(t);
 owlMask.clear();owlPartMask.clear();
 if(terrain.id&&terrain.id!=rlGetShaderIdDefault())UnloadShader(terrain);
}
}
