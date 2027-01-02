#pragma once
#include "terrain_masks.hpp"
#include "copper_owl_atlas.hpp"
#include "ridge_residents.hpp"
#include "ground_cache.hpp"
namespace ridge_art {
inline Texture2D scenery{},passArt{},panorama{},rock{},field{},mini{},stairArt{},stairFlight{},stairStone{},mirrorFootprint{};
inline Shader terrain{},iceFoot{};
inline int meltLoc=-1;
inline Texture2D refuge{},observatory{},porchWalls{},settledProps{},footprints{},glow{},ridgeContacts{},weatherMask{};
inline int weatherLoc=-1;
inline constexpr marsh_footprints::Foot pineRoots[]={{25,190,7,2},{48,195,11,3},{69,193,12,4},{88,183,17,5},{112,193,12,3},{137,193,9,3},{158,186,6,2}};
inline constexpr marsh_footprints::Foot slateBed[]={{40,192,6,2},{54,196,10,3},{81,198,16,5},{104,197,14,4},{125,193,10,3},{137,191,6,2}};
inline constexpr marsh_footprints::Foot cairnBed[]={{39,193,6,2},{53,197,10,3},{76,198,15,4},{101,199,15,4},{124,195,12,3},{140,191,6,2}};
inline constexpr marsh_footprints::Profile supports[]={marsh_footprints::profile(pineRoots,.79f,9),
 marsh_footprints::profile(slateBed,.54f,8),marsh_footprints::profile(cairnBed,.49f,7)};
inline int supportIndex(int type){return type==RidgePine?0:type==RidgeSchist?1:type==RidgeCairn?2:-1;}
inline Shader sunlight{},domeReveal{};
inline int domeEllipse=-1;
inline int lightTime=-1,lightLength=-1;
inline int originLoc=-1,clockLoc=-1,driftLoc=-1,mineralLoc=-1,skyLoc=-1;
inline int iceToesLoc=-1;
inline int layerLoc=-1,scrollLoc=-1;
inline ground_cache::Layer cliffs{};
inline Texture2D texture(const char* name){
 const std::string path=std::string("assets/media/gran-zacmienia/")+name;
 Texture2D t=LoadTexture(path.c_str());
 if(t.id)SetTextureFilter(t,TEXTURE_FILTER_BILINEAR);return t;
}
// The deck and its depth-sorted posts sample the same part of the pass
// atlas. Compensate for the downsampling of plank grain and rope fibres
// once at load time. Never pick up the matte beyond a silhouette.
inline Texture2D loadPass(){
 const char* path="assets/media/gran-zacmienia/przelecz.png";
 Image sheet=LoadImage(path);
 if(!sheet.data)return {};
 ImageFormat(&sheet,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 auto* texels=static_cast<Color*>(sheet.data);
 const int w=sheet.width,h=std::min(375,sheet.height);
 const std::vector<Color> source(texels,texels+w*h);
 auto luma=[](Color p){return (p.r*54+p.g*183+p.b*19)/256;};
 for(int y=2;y<h-2;++y)for(int x=2;x<w-2;++x){
  const int at=y*w+x;
  Color& pixel=texels[at];
  if(pixel.a<128)continue;
  const int center=luma(pixel);
  int near=0,far=0;
  for(int step:{-w,w,-1,1}){
   auto difference=[&](int i){
    const auto sample=source[at+i];
    return (center-luma(sample))*int(sample.a)/255;
   };
   near+=difference(step);
   far+=difference(step*2);
  }
  const int delta=std::clamp((near*3+far)/16,-28,28);
  auto sharpen=[&](int channel){return static_cast<unsigned char>(std::clamp(channel+delta,0,255));};
  pixel={sharpen(pixel.r),sharpen(pixel.g),sharpen(pixel.b),pixel.a};
 }
 Texture2D texture=LoadTextureFromImage(sheet);UnloadImage(sheet);
 if(texture.id)SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
 return texture;
}
inline Vector2 mapPoint(V p){return terrain_masks::Ridge.point(p);}
inline terrain_masks::Pixels buildMasks(){
 constexpr int n=640;
 terrain_masks::Pixels result(n);
 auto pixels=result.field.data();
 auto channel=[](float v){return static_cast<unsigned char>(std::lround(255*std::clamp(v,0.f,1.f)));};
 for(int y=0;y<n;y++)for(int x=0;x<n;x++){
  const V p{(x+.5f)*MapSize/n,(y+.5f)*MapSize/n};
  const float edge=ridge::landMargin(p),road=ridge::road(p);
  const bool bridge=ridge::bridgeDeck(p);
  pixels[y*n+x]={channel(.5f+edge/16),channel((2.f-road)/1.25f),static_cast<unsigned char>(bridge?255:0),255};
 }
 return result;
}
// Low drifts in the lee of the ridges. Like the surrounding powder they
// are walkable. Keep every footprint on the same ledge, clear of the route.
struct Drift {V at;float width;int variant;bool reversed;};
inline Texture2D driftAtlas{};
inline std::vector<Drift> drifts;
inline void prepareDrifts(){
 drifts.clear();
 Image sheet=LoadImage("assets/media/zaspy/drifts.png");
 if(!sheet.data)return;
 if(sheet.width!=1024||sheet.height!=512){UnloadImage(sheet);return;}
 ImageFormat(&sheet,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 auto pixels=static_cast<Color*>(sheet.data);
 // Follow each mound's actual outline. Let the shelf's granular colour
 // show through its skirt while preserving the sharp windward crest.
 for(int row=0;row<2;++row)for(int x=0;x<sheet.width;++x){
  const auto point=[&](int y)->Color&{return pixels[(row*256+y)*sheet.width+x];};
  int bottom=255;
  while(bottom>=0&&point(bottom).a<96)--bottom;
  for(int y=0;y<256;++y){
   auto& c=point(y);
   if(!c.a)continue;
   const float k=std::clamp((bottom-y+2.f)/83.f,0.f,1.f);
   const float light=c.r*.28f+c.g*.54f+c.b*.18f;
   // White crests, cool blue occlusion. Feather coverage near the shelf
   // independently of the albedo so even a small drift keeps a white top.
   const float shade=std::clamp((216-light)/137,0.f,1.f);
   const float white=std::min(253.f,light*.86f+64.f);
   c.r=static_cast<unsigned char>(white-18.f*shade);
   c.g=static_cast<unsigned char>(white-6.f*shade);
   c.b=static_cast<unsigned char>(std::min(255.f,white+4.f+14.f*shade));
   c.a=static_cast<unsigned char>(c.a*k*k*(3-2*k)*(.72f+.28f*(1-shade)));
  }
 }
 driftAtlas=LoadTextureFromImage(sheet);UnloadImage(sheet);
 if(!driftAtlas.id)return;
 GenTextureMipmaps(&driftAtlas);SetTextureFilter(driftAtlas,TEXTURE_FILTER_TRILINEAR);
 std::mt19937 prng(81249);
 auto unit=[&](){return float(prng()>>8)/16777216.f;};
 for(const auto& shelf:ridge::Shelves){
  int wanted=std::max(3,int(shelf.rx*shelf.ry*.088f));
  for(int tries=0;wanted&&tries<240;tries++){
   const V p=shelf.center+V{(unit()*2-1)*shelf.rx,(unit()*2-1)*shelf.ry};
   const float width=72+unit()*95,radius=width*.009f;
   if(ridge::landMargin(p)<radius+.25f||ridge::road(p)<radius+1.4f||
      ridge::nearBridgeLanding(p,radius)||ridge::nearLanding(p,radius)||
      distance(p,ridge::Portal)<3||distance(p,ridge::Dome)<5||distance(p,ridge::Refuge)<4)continue;
   bool clear=true;
   for(V m:ridge::Mirrors)if(distance(p,m)<radius+1.6f)clear=false;
   for(auto& d:drifts)if(distance(p,d.at)<(width+d.width)*.011f)clear=false;
   if(!clear)continue;
   drifts.push_back({p,width,int(prng()%4),unit()<.5f});--wanted;
  }
 }
}
inline void drawDrifts(){
 for(const auto& d:drifts){
  const auto p=screen(d.at);
  const float r=d.width*.5f;
  if(p.x<-r||p.y<-r||p.x>WorldW+r||p.y>WorldH+r)continue;
  const Rectangle uv{512.f*(d.variant%2),256.f*(d.variant/2),d.reversed?-512.f:512.f,256};
  DrawTexturePro(driftAtlas,uv,{p.x-r,p.y-r*.64f,d.width,r},{},0,WHITE);
 }
}
inline void load(std::future<terrain_masks::Pixels>& work){
 prepareDrifts();
 refuge=LoadTexture("assets/media/gran-przyczolki/schronisko.png");
 observatory=LoadTexture("assets/media/gran-obserwatorium/obserwatorium.png");
 porchWalls=LoadTexture("assets/media/gran-obserwatorium/przedmurze.png");
 settledProps=LoadTexture("assets/media/gran-przyczolki/przyziemie.png");
 footprints=LoadTexture("assets/media/gran-przyczolki/styk.png");
 for(auto t:{refuge,observatory,porchWalls,settledProps,footprints})if(t.id)SetTextureFilter(t,TEXTURE_FILTER_BILINEAR);
 domeReveal=LoadShader("assets/shaders/mokradla.vs","assets/shaders/obserwatorium.fs");
 domeEllipse=GetShaderLocation(domeReveal,"revealEllipse");
 sunlight=LoadShader("assets/shaders/mokradla.vs","assets/shaders/slonce-grani.fs");
 lightTime=GetShaderLocation(sunlight,"moment");lightLength=GetShaderLocation(sunlight,"span");
 Image halo=GenImageColor(96,96,WHITE);
 auto* rgba=static_cast<Color*>(halo.data);
 for(int y=0;y<96;y++)for(int x=0;x<96;x++){
  const float dx=(x-47.5f)/47.5f,dy=(y-47.5f)/47.5f;
  const float fall=std::max(0.f,1.f-dx*dx-dy*dy);
  rgba[y*96+x].a=static_cast<unsigned char>(255*fall*fall*fall);
 }
 glow=LoadTextureFromImage(halo);UnloadImage(halo);SetTextureFilter(glow,TEXTURE_FILTER_BILINEAR);
 iceFoot=LoadShader(nullptr,"assets/shaders/podstawa-lodu.fs");
 meltLoc=GetShaderLocation(iceFoot,"thaw");
 stairArt=LoadTexture("assets/media/gran-bestie-i-schody/schody.png");
 if(stairArt.id)SetTextureFilter(stairArt,TEXTURE_FILTER_BILINEAR);
 stairFlight=LoadTexture("assets/media/gran-mur-i-cokoly/schodnia.png");
 if(stairFlight.id){GenTextureMipmaps(&stairFlight);SetTextureFilter(stairFlight,TEXTURE_FILTER_TRILINEAR);}
 stairStone=LoadTexture("assets/media/gran-mur-i-cokoly/lico.png");
 if(stairStone.id){GenTextureMipmaps(&stairStone);SetTextureFilter(stairStone,TEXTURE_FILTER_TRILINEAR);}
 mirrorFootprint=LoadTexture("assets/media/gran-mur-i-cokoly/posadowienie.png");
 if(mirrorFootprint.id)SetTextureFilter(mirrorFootprint,TEXTURE_FILTER_BILINEAR);
 ridge_residents::load();
 scenery=texture("obiekty.png");passArt=loadPass();panorama=texture("panorama.png");rock=texture("lupek.png");
 ridgeContacts=LoadTexture("assets/media/niebo-grani/podparcie.png");
 weatherMask=LoadTexture("assets/media/niebo-grani/maska-chmur.png");
 for(auto tex:{ridgeContacts,weatherMask})if(tex.id)SetTextureFilter(tex,TEXTURE_FILTER_BILINEAR);
 if(rock.id){GenTextureMipmaps(&rock);SetTextureFilter(rock,TEXTURE_FILTER_TRILINEAR);SetTextureWrap(rock,TEXTURE_WRAP_REPEAT);}
 loadOwl();
 auto pixels=work.get();
 field=LoadTextureFromImage(pixels.ground());
 mini=terrain_masks::Ridge.bake([&](V p){
  const Color mask=pixels.at(p);
  const float edge=(mask.r/255.f-.5f)*16,road=2-mask.g*1.25f/255.f;
  if(mask.b)return rgb(146,127,99);
  if(edge<=0)return BLANK;
  return road<1.6f?rgb(169,162,140):edge<.9f?rgb(69,77,94):rgb(108,125,141);
 });
 SetTextureFilter(field,TEXTURE_FILTER_BILINEAR);
 terrain=startup_shaders::files("ridge","assets/shaders/mokradla.vs","assets/shaders/gran-zacmienia.fs");
 originLoc=GetShaderLocation(terrain,"origin");clockLoc=GetShaderLocation(terrain,"moment");
 driftLoc=GetShaderLocation(terrain,"cameraDrift");mineralLoc=GetShaderLocation(terrain,"mineral");skyLoc=GetShaderLocation(terrain,"horizon");
 iceToesLoc=GetShaderLocation(terrain,"iceToes[0]");
 layerLoc=GetShaderLocation(terrain,"layer");scrollLoc=GetShaderLocation(terrain,"scroll");
 weatherLoc=GetShaderLocation(terrain,"weatherMask");
 const float extent=float(MapSize);SetShaderValue(terrain,GetShaderLocation(terrain,"extent"),&extent,SHADER_UNIFORM_FLOAT);
}
inline void prop(int type,int w,int h){
 if((type==RidgeRefuge&&refuge.id)||(type==RidgeDome&&observatory.id)){
  DrawTexturePro(type==RidgeRefuge?refuge:observatory,{0,0,720,920},{0,0,float(w),float(h)},{},0,WHITE);return;
 }
 if((type==RidgeJuniper||type==RidgeMeridian)&&settledProps.id){
  DrawTexturePro(settledProps,{type==RidgeJuniper?0.f:360.f,0,360,460},{0,0,float(w),float(h)},{},0,WHITE);return;
 }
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
// Logical rows in the 180 × 230 painting: the masonry carries the weight
// above the loose snow and stones, which extend in front of this footing.
inline constexpr float MirrorFoot=192.f,MirrorGlass=115.f,MirrorScale=.96f;
inline void contact(int slot,V pos,Vector2 base,float size){
 if(!footprints.id||base.x+90*size<0||base.x-90*size>WorldW||base.y+34*size<0||base.y-22*size>WorldH)return;
 ground_support::decal(pos,base,footprints,{float(slot*360),0,360,112},
                {base.x-90*size,base.y-22*size,180*size,56*size},WHITE);
}
template<class Paint>inline void mirrorStrips(int index,Vector2 base,float size,bool upright,Paint paint){
 constexpr float cuts[]={0,138,142,146,149,230};
 float widths[6];for(int i=0;i<6;i++)widths[i]=90*size*mirrorWidth(index,cuts[i]);
 for(int i=0;i<5;i++){
  std::array<Vector2,4> points{},uv{};
  for(int j=0;j<4;j++){
   const int band=i+(j==1||j==2);const bool right=j>=2;
   const float row=cuts[band];
   points[j]={base.x+(right?1:-1)*widths[band],base.y+(row-MirrorFoot)*size};
   uv[j]={right?1.f:0.f,upright?row/230.f:1.f-row/230.f};
  }
  paint(points,uv);
 }
}
inline void mirrorContact(V world){
 const auto p=screen(world);
 if(p.x<-65||p.x>WorldW+65||p.y<-20||p.y>WorldH+20)return;
 if(mirrorFootprint.id)DrawTexturePro(mirrorFootprint,{0,0,320,144},
  {p.x-80*MirrorScale,p.y-32*MirrorScale,160*MirrorScale,72*MirrorScale},{},0,WHITE);
}
constexpr int PorchDrawType=21,PorchColumns=16,PorchStrip=27;
inline void appendPorchWalls(std::vector<DrawObject>& objects){
 if(!game.inRidge()||!porchWalls.id)return;
 const auto base=screen(ridge::Refuge);
 if(base.x<-320||base.x>WorldW+320||base.y<-110||base.y>WorldH+115)return;
 for(int i=0;i<PorchColumns;i++){
  const float x=272+(i+.5f)*PorchStrip;
  if(x>480&&x<538)continue; // open steps between the parapets
  const float toe=x<346?816.f:x<500?816.f-(x-346)*.27f:780.f-(x-559)*.25f;
  const V foot=ridge::refugePoint(x,toe);
  objects.push_back({foot.x+foot.y+game.elevation(foot)*.8f,PorchDrawType,i});
 }
}
inline void paintPorchWall(int strip){
 const auto base=screen(ridge::Refuge);const float scale=1.76f*ridge::RefugeScale/4.f;
 const float x=float(strip*PorchStrip);
 DrawTexturePro(porchWalls,{x,0,PorchStrip,172},
                {base.x+(272-360+x)*scale,base.y+(660-4*ridge::RefugeFoot)*scale,PorchStrip*scale,172*scale},{},0,WHITE);
}
inline int iceMask(){
 return (!game.ridgeLight.steps?1:0)|(!game.ridgeLight.gate?2:0)|(!game.ridgeLight.vault?4:0);
}
inline void rockInputs(Vector2 origin,int ice,bool live=false){
 SetShaderValue(terrain,originLoc,&origin,SHADER_UNIFORM_VEC2);
 std::array<Vector3,3> ends{};
 for(int i=0;i<3;i++){
  const V p=ridge::iceSpan(i).front;
  float remaining=(ice&(1<<i))?1.f:0.f;
  if(live&&game.ridgeMelt[i]>0)remaining*=1-sun_wind::at(sun_wind::iceTail,1-game.ridgeMelt[i]/ridge::MeltDuration);
  ends[i]={p.x,p.y,remaining};
 }
 SetShaderValueV(terrain,iceToesLoc,ends.data(),SHADER_UNIFORM_VEC3,3);
}
inline void prepareGround(){
 const ground_cache::View view{screen({0,0}),iceMask()};
 cliffs.update(view,terrain,layerLoc,scrollLoc,field,[&]{
  rockInputs({},view.variant);
  SetShaderValueTexture(terrain,mineralLoc,rock);
 });
}
inline void ground(bool useCache=true){
 const ground_cache::View view{screen({0,0}),iceMask()};
 const int layer=useCache&&cliffs.matches(view)?2:0;
 const Vector2 drift{(game.player.x-game.player.y)*.00047f,(game.player.x+game.player.y-140)*.00065f};
 BeginShaderMode(terrain);
 if(layerLoc>=0)SetShaderValue(terrain,layerLoc,&layer,SHADER_UNIFORM_INT);
 const auto input=layer?cliffs.surface.texture:field;
 if(layer){
  const Vector3 scroll=cliffs.coordinates(view);
  SetShaderValue(terrain,scrollLoc,&scroll,SHADER_UNIFORM_VEC3);
 }else{
  rockInputs(view.origin,view.variant,true);
  SetShaderValueTexture(terrain,mineralLoc,rock);
 }
 SetShaderValue(terrain,driftLoc,&drift,SHADER_UNIFORM_VEC2);
 SetShaderValue(terrain,clockLoc,&game.time,SHADER_UNIFORM_FLOAT);
 SetShaderValueTexture(terrain,skyLoc,panorama);
 SetShaderValueTexture(terrain,weatherLoc,weatherMask);
 DrawTexturePro(input,backdropCrop(input),{0,0,WorldW,WorldH},{},0,WHITE);EndShaderMode();
 // The cached cliff is static. Redraw only the rock directly below a
 // melting seal with the live shader, preserving the world and sky UVs.
 if(!layer)return;
 for(int i=0;i<3;i++){
  if(game.ridgeMelt[i]<=0)continue;
  const auto tip=screen(ridge::iceSpan(i).front);
  Rectangle patch{tip.x-48,tip.y-146,96,450};
  if(patch.x>=WorldW||patch.x+patch.width<=0||patch.y>=WorldH||patch.y+patch.height<=0)continue;
  const int direct=0;
  auto uv=backdropCrop(field);
  uv.x+=uv.width*patch.x/WorldW;uv.y+=uv.height*patch.y/WorldH;
  uv.width*=patch.width/WorldW;uv.height*=patch.height/WorldH;
  BeginShaderMode(terrain);
  SetShaderValue(terrain,layerLoc,&direct,SHADER_UNIFORM_INT);
  rockInputs(view.origin,view.variant,true);
  SetShaderValueTexture(terrain,mineralLoc,rock);
  SetShaderValueTexture(terrain,skyLoc,panorama);
  SetShaderValueTexture(terrain,weatherLoc,weatherMask);
  DrawTexturePro(field,uv,patch,{},0,WHITE);
  EndShaderMode();
 }
}
inline void segment(V a,V b,Color c,float width=1,float rise=0){
 auto x=screen(a),y=screen(b);line(x.x,x.y-rise,y.x,y.y-rise,c,width);
}
inline void quad(V a,V b,V c,V d,Color color){
 auto p=screen(a),q=screen(b),r=screen(c),s=screen(d);
 if((q.x-p.x)*(r.y-p.y)-(q.y-p.y)*(r.x-p.x)>0){std::swap(q,s);}
 DrawTriangle(p,q,r,color);DrawTriangle(p,r,s,color);
}
inline void fallbackBridge(V a,V b,float width,int count){
 const V forward=normalized(b-a),side=V{-forward.y,forward.x}*width;
 const float span=distance(a,b);
 for(int i=0;i<count;i++){
  const V start=a+forward*(span*i/count),end=a+forward*(span*(i+1)/count);
  const int v=int(Game::hash(i,31)%14);
  quad(start-side,start+side,end+side,end-side,rgb(81+v,74+v,66+v));
  segment(start-side,start+side,rgb(130+v,117+v,93+v),2);
  segment(start-side*.70f,end-side*.70f,rgb(59,50,45),1);
  segment(start+side*.65f,end+side*.65f,rgb(61,56,52),1);
 }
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
#include "ridge_stairs_art.hpp"
inline bool beamTarget(int mirror,V& target){
 if(mirror==0){target=ridge::Barriers[0].center;return game.ridgeLight.steps||game.ridgeMelt[0]>0;}
 if(mirror==1){target=game.ridgeLight.fork==1?ridge::Gate:ridge::VaultDoor;return game.ridgeLight.fork!=0;}
 target=game.ridgeLight.beamEnd();return true;
}
inline void radiance(Vector2 p,float width,float height,Color tint,float angle=0){
 DrawTexturePro(glow,{0,0,96,96},{p.x,p.y,width,height},{width*.5f,height*.5f},angle,tint);
}
inline void ray(int index){
 V target;if(!beamTarget(index,target))return;
 auto p=screen(ridge::Mirrors[index]),q=screen(target);
 p.y-=(MirrorFoot-MirrorGlass)*MirrorScale;
 if(std::max(p.x,q.x)<-45||std::min(p.x,q.x)>WorldW+45||std::max(p.y,q.y)<-35||std::min(p.y,q.y)>WorldH+35)return;
 const float dx=q.x-p.x,dy=q.y-p.y,span=std::hypot(dx,dy);
 if(span<1)return;
 const Vector2 n{-dy/span,dx/span};
 BeginBlendMode(BLEND_ADDITIVE);
 BeginShaderMode(sunlight);
 const float time=game.time+2.7f*index;
 SetShaderValue(sunlight,lightTime,&time,SHADER_UNIFORM_FLOAT);SetShaderValue(sunlight,lightLength,&span,SHADER_UNIFORM_FLOAT);
 rlSetTexture(rlGetTextureIdDefault());rlBegin(RL_QUADS);rlColor4ub(255,255,255,255);
 for(auto uv:std::array<Vector2,4>{{{0,0},{0,1},{1,1},{1,0}}}){
  const float cross=(uv.y*2-1)*30.f;
  rlTexCoord2f(uv.x,uv.y);rlVertex2f(p.x+dx*uv.x+n.x*cross,p.y+dy*uv.x+n.y*cross);
 }
 rlEnd();rlSetTexture(0);EndShaderMode();
 const float flicker=.96f+.04f*std::sin(game.time*2.7f+index);
 radiance(p,42,37,Fade(rgb(255,204,120),.52f*flicker));
 radiance(p,12,10,Fade(rgb(255,251,221),.98f));
 const float angle=std::atan2(dy,dx)*RAD2DEG;
 radiance(q,77,32,rgb(255,201,125,94),angle);radiance(q,36,13,rgb(255,237,182,156),angle);
 native_world::endBlendMode();
}
// Keep the posts in depth order with walkers. The atlas already includes
// the deck and posts together, so reuse only the upright above each footing.
constexpr int BridgePostDrawType=22;
inline void bridgePatch(float x0,float y0,float x1,float y1,unsigned char opacity=255){
 const auto left=screen(ridge::BridgeA),right=screen(ridge::BridgeB);
 if(right.x+70<0||left.x-70>WorldW||std::max(left.y,right.y)+140<0||std::min(left.y,right.y)-240>WorldH)return;
 const float dx=(right.x-left.x)/ridge::BridgePostSpan,dy=(right.y-left.y)/ridge::BridgePostSpan;
 rlSetTexture(passArt.id);rlBegin(RL_QUADS);rlColor4ub(220,226,233,opacity);
 for(auto uv:std::array<Vector2,4>{{{x0,y0},{x0,y1},{x1,y1},{x1,y0}}}){
  rlTexCoord2f(uv.x/1536.f,uv.y/1024.f);
  rlVertex2f(left.x+(uv.x-ridge::BridgePostX)*dx,left.y+(uv.x-ridge::BridgePostX)*dy+(uv.y-ridge::BridgeDeckRow)*ridge::BridgeArtHeight);
 }
 rlEnd();rlSetTexture(0);
}
inline void appendBridgePosts(std::vector<DrawObject>& objects){
 if(!game.inRidge()||!passArt.id)return;
 int index=0;
 for(const auto& post:ridge::bridgePosts()){
  const V foot=post.center;
  objects.push_back({foot.x+foot.y+game.elevation(foot)*.8f,BridgePostDrawType,index++});
 }
}
inline void paintBridgePost(int index){
 const auto& post=ridge::bridgePosts()[index];
 const auto foot=screen(post.center),hero=screen(game.player);
 const float overlap=hero.y<foot.y?(1-ridge::stairBlend(13,40,std::abs(foot.x-hero.x)))*
                                   (1-ridge::stairBlend(126,161,foot.y-hero.y)):0;
 bridgePatch(post.x-24,post.front()?100.f:28.f,post.x+24,post.footRow,static_cast<unsigned char>(255-156*overlap));
}
inline void routes(){
 drawDrifts();
 for(const V p:ridge::Mirrors)mirrorContact(p);
 if(passArt.id)bridgePatch(0,0,1536,375);
 else fallbackBridge(ridge::BridgeA,ridge::BridgeB,1.58f,28);
 astronomicalStairs();
 const bool open[]={game.ridgeLight.steps,game.ridgeLight.gate,game.ridgeLight.vault};
 for(int i=0;i<3;i++)if(!open[i])frozenSeal(i);
}
inline void unload(){
 cliffs.unload();
 if(driftAtlas.id)UnloadTexture(driftAtlas);
 driftAtlas={};drifts.clear();
 for(auto tex:{ridgeContacts,weatherMask})if(tex.id)UnloadTexture(tex);
 ridgeContacts=weatherMask={};
 ridge_residents::unload();
 for(auto t:{scenery,passArt,owl,owlParts,panorama,rock,field,mini,stairArt,stairFlight,stairStone,mirrorFootprint,refuge,observatory,porchWalls,settledProps,footprints,glow})if(t.id)UnloadTexture(t);
 owlMask.clear();owlPartMask.clear();
 if(iceFoot.id&&iceFoot.id!=rlGetShaderIdDefault())UnloadShader(iceFoot);
 iceFoot={};
 if(terrain.id&&terrain.id!=rlGetShaderIdDefault())UnloadShader(terrain);
 if(sunlight.id&&sunlight.id!=rlGetShaderIdDefault())UnloadShader(sunlight);
 if(domeReveal.id&&domeReveal.id!=rlGetShaderIdDefault())UnloadShader(domeReveal);
}
}
