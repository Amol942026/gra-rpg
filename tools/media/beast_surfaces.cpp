// Offline pigment bake for Emberfall. Inputs are the unmodified game art and
// the 4x4 Krita master. See art/pipeline/REPORT.md for the source receipt.
// Keep the original poses, alpha, tile layout and anchors. Never process
// flow fields, signed distance maps, masks or registration guides.
#include "raylib.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs=std::filesystem;
namespace {
struct Pixels {
 Image image{};
 explicit Pixels(const fs::path& path):image(LoadImage(path.string().c_str())){
  if(!image.data)throw std::runtime_error("Missing image: "+path.string());
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 }
 Pixels(int width,int height):image(GenImageColor(width,height,BLANK)){}
 Pixels(const Pixels&)=delete;
 ~Pixels(){UnloadImage(image);}
 Color& operator()(int x,int y)const{return static_cast<Color*>(image.data)[y*image.width+x];}
 void save(const fs::path& path)const{
  fs::create_directories(path.parent_path());
  if(fs::exists(path)||!ExportImage(image,path.string().c_str()))throw std::runtime_error(path.string());
 }
};
float lum(Color c){return .26f*c.r+.64f*c.g+.10f*c.b;}
unsigned char byte(float v){return static_cast<unsigned char>(std::clamp(v+.5f,0.f,255.f));}
float mix(float a,float b,float t){return a+(b-a)*t;}
Color blend(Color a,Color b,float t){
 return {byte(mix(a.r,b.r,t)),byte(mix(a.g,b.g,t)),byte(mix(a.b,b.b,t)),byte(mix(a.a,b.a,t))};
}
enum Swatch { Wolf,Boar,Bone,Stone,Chitin,Leather,Bark,Gel,Sand,Copper,Scale,Lava,Drake,Toad,Moss,Owl };
constexpr int Side=256,Margin=24,Span=Side-2*Margin;
struct Pigments {
 Pixels tiles{Side*4,Side*4};
 float mean[16]{};
 explicit Pigments(const fs::path& source){
  Pixels master(source);
  if(master.image.width!=2048||master.image.height!=2048)throw std::runtime_error("Expected 2048px master");
  for(int id=0;id<16;++id){
   double total=0;
   for(int y=0;y<Side;y++)for(int x=0;x<Side;x++){
    // The painted swatches have a small irregular border. Stay inside it.
    int u=id%4*512+12+x*488/Side,v=id/4*512+12+y*488/Side;
    Color c=blend(blend(master(u,v),master(u+1,v),.5f),blend(master(u,v+1),master(u+1,v+1),.5f),.5f);
    total+=lum(c);
    tiles(id%4*Side+x,id/4*Side+y)=c;
   }
   mean[id]=float(total/(Side*Side));
  }
 }
 Color sample(int id,float u,float v)const{
  return tiles(id%4*Side+std::clamp(int(u*Side),0,Side-1),id/4*Side+std::clamp(int(v*Side),0,Side-1));
 }
 // Make the two meridians coincide on cylindrical surfaces.
 Color wrap(int id,float u,float v)const{
  const Color main=sample(id,.08f+.84f*u,v);
  const float edge=std::max(0.f,1.f-std::min(u,1-u)/.09f);
  if(!edge)return main;
  return blend(main,sample(id,u<.5f?.92f+.84f*u:.08f-.84f*(1-u),v),edge*.5f);
 }
};
struct Recipe {int swatch;Color ground;float relief,pigment;};
// Each cell targets the value range of the original creature in game light.
// Opaque joints share their neighbour's hue without duplicating emblems.
constexpr Recipe recipes[]={
 {Gel,    { 91,145, 62,221},.98f,.30f}, // slime
 {Wolf,   {114,120,115,208},1.13f,.16f},
 {Bone,   {197,185,151,219},.79f,.34f},
 {Stone,  { 95,114,101,247},1.07f,.23f}, // guardian, rune
 {Boar,   {101, 75, 58,214},.95f,.21f},
 {Chitin, { 61, 78, 64,235},1.06f,.62f},
 {Leather,{121, 78, 52,236},1.54f,.64f},
 {Bark,   { 88, 70, 47,237},.91f,.49f},
 {Scale,  {173,111, 58,201},.89f,.40f}, // scorpion
 {Copper, {155, 91, 48,219},1.01f,.62f},
 {Scale,  {161,108, 66,255},.76f,.38f},
 {Sand,   {214,166,100,255},.51f,.28f},
 {Moss,   { 76,102, 61,214},.84f,.30f},
 {Wolf,   {170,171,153,212},.84f,.22f},
 {Boar,   {137,101, 81,202},.68f,.27f},
 {Leather,{112, 50, 39,218},1.11f,.19f},
 {Moss,   { 60, 84, 49,201},.85f,.24f},
 {Stone,  { 94,110,101,233},.98f,.22f}, // undressed stone
 {Sand,   {202,150, 88,208},.57f,.25f}, // dune hands and feet
};
void skins(const Pigments& source,const Pixels& original,const fs::path& out){
 if(original.image.width!=512||original.image.height!=640)throw std::runtime_error("Unexpected underlying material map");
 Pixels atlas(Side*4,Side*5);
 for(int id=0;id<int(std::size(recipes));id++){
  const auto& r=recipes[id];
  for(int y=0;y<Side;y++)for(int x=0;x<Side;x++){
   const float u=std::clamp((x-Margin)/float(Span-1),0.f,1.f);
   const float v=std::clamp((y-Margin)/float(Span-1),0.f,1.f);
   const auto old=original(id%4*128+int(u*127+.5f),id/4*128+int(v*127+.5f));
   const Color ink=source.wrap(r.swatch,u,v);
   const float l=lum(ink),m=source.mean[r.swatch];
   float light=(l-m)*r.relief;
   if(r.swatch==Stone||r.swatch==Sand||r.swatch==Boar||r.swatch==Wolf){
    // Break up broad shapes with finer streaks sampled from the same
    // pigment. Mirror the second pass at its folds to keep it continuous.
    const float s=std::abs(2*u-1),t=std::abs(2*v-1);
    auto detail=r.swatch==Stone?source.wrap(Stone,t,s):source.wrap(r.swatch,s,t);
    light=light*.77f+(lum(detail)-m)*(r.swatch==Sand?.32f:.50f);
   }
   if(r.swatch==Sand){
    // A few glints and pits between the wind-carved lines, in material
    // coordinates so that grains stay attached when the crest moves.
    unsigned seed=unsigned(u*206)*0x9e3779b9u+unsigned(v*186)*0x85ebca6bu;
    seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;
    light+=float(seed%37)-18;
    if(seed%21==0)light+=(seed&128)?43.f:-49.f;
   }
   // Chroma is relative to the stock ground. Highlights stay slightly warm,
   // deep creases shift cool rather than going to black.
   auto channel=[&](float base,float raw,float bias){
    return byte(base+light*(light<0?.85f:1.f)+r.pigment*(raw-l-bias)+std::max(0.f,-light)*.09f);
   };
   Color c{channel(r.ground.r,ink.r,22),channel(r.ground.g,ink.g,-1),
           channel(r.ground.b,ink.b,-22),r.ground.a};
   if(id==3||id==5||id==8){ // retain the old inlays and natural carapace marks
    const float keep=(old.a/255.f)*(id==8?.52f:.86f);
    c=blend(c,old,keep);c.a=std::max(r.ground.a,old.a);
   }else if(id==0||id==11||id==9||id==15||id==6||id==4||id==1||id==13){
    const float keep=(old.a/255.f)*(id==0?.25f:id==11?.13f:id==4?.36f:.25f);
    c=blend(c,old,keep);c.a=r.ground.a;
   }
   atlas(id%4*Side+x,id/4*Side+y)=c;
  }
 }
 atlas.save(out);
}

// Pre-rendered views already carry highlights that travel with the pose.
// Separate narrow ridges from broader modelling, using opaque neighbours
// only. A texture fixed to the rectangle would slide when the actor turns.
struct Grade {
 int swatch;
 float fine,broad,contrast,saturation,lift;
 int tile=0;
 float grain=0;
};
Grade recipe(const std::string& path){
 auto has=[&](const char* fragment){return path.find(fragment)!=std::string::npos;};
 if(has("cobra-"))return {Scale,.46f,.43f,1.08f,1.08f,0,has("parts")?256:512,.40f};
 if(has("sporekin"))return {Leather,.48f,.44f,1.11f,1.10f,0,148,.22f};
 if(has("dune-eye"))return {Sand,.50f,.46f,1.10f,1.12f,-3,148,.38f};
 if(has("jackal-"))return {Boar,.60f,.53f,1.10f,1.10f,0};
 if(has("reaper-"))return {Copper,.58f,.52f,1.14f,1.18f,4};
 if(has("quadruped-"))return {Chitin,.38f,.46f,1.12f,1.16f,1,256,.28f};
 if(has("drake-hd"))return {Drake,.53f,.52f,1.16f,1.19f,1,512,.35f};
 if(has("salamander-"))return {Toad,.54f,.49f,1.12f,1.17f,5,384,.34f};
 if(has("cinderhorn-"))return {Boar,.28f,.40f,1.08f,1.11f,1,256,.24f};
 if(has("fire-imp"))return {Lava,.50f,.41f,1.11f,1.12f,4};
 if(has("ash-wraith"))return {Wolf,.38f,.36f,1.10f,1.09f,3};
 if(has("sentinel"))return {Copper,.54f,.41f,1.13f,1.15f,3};
 if(has("varkhor"))return {Lava,.43f,.36f,1.10f,1.13f,0,256,.24f};
 if(has("toad-"))return {Toad,.56f,.45f,1.15f,1.17f,0};
 if(has("leech-"))return {Chitin,.67f,.54f,1.16f,1.15f,6};
 if(has("walk-2")||has("views-2"))return {Moss,.51f,.37f,1.13f,1.10f,2};
 if(has("keeper-bell"))return {Copper,.55f,.42f,1.18f,1.15f,4};
 if(has("keeper-")||has("views-3"))return {Moss,.43f,.38f,1.14f,1.15f,-1};
 if(has("ridge-paint"))return {Wolf,.39f,.39f,1.08f,1.12f,0,256,.18f};
 if(has("rys-i-jez"))return {Boar,.33f,.34f,1.08f,1.08f,0,256,.26f};
 if(has("miedziana-sowa"))return {Owl,.35f,.31f,1.07f,1.06f,1};
 throw std::runtime_error("Unassigned material: "+path);
}
int tileMaterial(const std::string& path,int id,int swatch){
 if(path.find("drake-hd")!=std::string::npos)return id==1?Leather:id==7?Bone:Drake;
 if(path.find("quadruped-")!=std::string::npos)return id==7?Bone:Chitin;
 if(path.find("salamander-")!=std::string::npos)return id==0?Drake:id==7?Bone:Toad;
 if(path.find("cinderhorn-")!=std::string::npos)return id==7?Bone:Boar;
 if(path.find("ridge-paint")!=std::string::npos)return id==5?Bone:id==6||id==7?Copper:Wolf;
 if(path.find("rys-i-jez")!=std::string::npos)return id==11||id==14||id==15?Stone:id<8?Wolf:Boar;
 return swatch;
}
void paint(const Pigments& source,const Pixels& base,const std::string& path,const fs::path& out){
 const auto g=recipe(path);
 int w=base.image.width,h=base.image.height;
 if(w>2048||h>2048)throw std::runtime_error("Unexpected dimensions");
 Pixels result(w,h);
 const int step=std::max(1,g.tile?g.tile/144:1);
 // Extract ink colours from the same material at several values.
 // Use the existing drawing's value for correspondence on packed poses.
 std::array<Color,256> washes{};
 for(int i=0;i<256;i++){
  const float value=(i-96)*.82f+source.mean[g.swatch];
  float r=0,b=0,sum=0;
  for(int y=3;y<Side;y+=7)for(int x=3;x<Side;x+=7){
   Color c=source.sample(g.swatch,x/float(Side),y/float(Side));
   const float d=lum(c)-value,weight=1/(1+d*d*.0036f);
   r+=(c.r-lum(c))*weight;b+=(c.b-lum(c))*weight;sum+=weight;
  }
  washes[i]={byte(128+r/sum),128,byte(128+b/sum),255};
 }
 const auto relief=[&](int x,int y,float center,int stride){
  float difference=0;
  for(auto p:{std::pair{-stride,0},std::pair{stride,0},std::pair{0,-stride},std::pair{0,stride}}){
   int u=x+p.first,v=y+p.second;
   if(u<0||u>=w||v<0||v>=h)continue;
   if(g.tile&&(x/g.tile!=u/g.tile||y/g.tile!=v/g.tile))continue;
   const Color other=base(u,v);
   if(other.a>=196)difference+=std::clamp(center-lum(other),-54.f,54.f);
  }
  return .25f*difference;
 };
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  const auto old=base(x,y);
  auto& color=result(x,y);
  color=old;
  if(old.a<122||std::min({old.r,old.g,old.b})>=244)continue;
  const float l=lum(old);
  const float rim=relief(x,y,l,step)*g.fine+relief(x,y,l,step*3)*g.broad;
  const float alpha=std::min(1.f,(old.a-122)/100.f);
  const float gate=std::clamp(std::min(l*.038f,(255-l)*.018f),0.f,1.f);
  const float shift=std::clamp(rim,-24.f,28.f)+std::clamp((l-92)*(g.contrast-1),-9.f,9.f)+g.lift;
  float grain=0,warm=0;
  if(g.tile){
   const int tile=(y/g.tile)*(w/g.tile)+x/g.tile;
   auto id=tileMaterial(path,tile,g.swatch);
   float u=(x%g.tile+.5f)/g.tile,v=(y%g.tile+.5f)/g.tile;
   // On the Old World sprites, the albedo of each independently moving
   // piece repeats in exactly the same UV rectangle across all headings.
   if(path.find("sporekin")!=std::string::npos){
    id=old.r>old.g*1.55f?Bark:Bone;
    u=std::clamp(1.48f*u-.24f,0.f,1.f);
   }
   const auto pat=source.wrap(id,u,v);
   const float intensity=g.grain*(1.f-.52f*std::min(1.f,std::abs(rim)*.05f));
   grain=(lum(pat)-source.mean[id])*intensity;
   warm=(float(pat.r)-pat.b-36)*intensity*.36f;
   if(id==Lava){grain*=.8f;warm=std::max(0.f,warm)*1.75f;}
  }
  const auto wash=washes[byte(l+rim)];
  const float edge=std::clamp(rim*.24f,-3.f,4.5f);
  float red=(int(wash.r)-128)*.19f,blue=(int(wash.b)-128)*.19f;
  if(g.tile){red*=.35f;blue*=.35f;}
  auto finish=[&](int original,float accent){
   const float delta=shift+(original-l)*(g.saturation-1)+grain+accent;
   return byte(original+alpha*gate*delta);
  };
  color={finish(old.r,warm+edge+red),finish(old.g,warm*.08f-.36f*red-.16f*blue),finish(old.b,-.72f*warm-.55f*edge+blue),old.a};
 }
 result.save(out);
}
}
int main(int argc,char** argv){
 if(argc!=6||std::string(argv[1])!="--no-audio")return 2;
 SetTraceLogLevel(LOG_ERROR);
 try{
  Pigments palette(argv[2]);
  const fs::path input=argv[3],output=argv[4];
  std::ifstream list(argv[5]);std::string path;int count=0;
  if(!list)throw std::runtime_error("Missing input list");
  while(std::getline(list,path)){
   if(path.empty())continue;
   if(path.rfind("assets/",0)!=0||path.find("..")!=std::string::npos||path.find(".png")!=path.size()-4)
    throw std::runtime_error("Expected a relative asset path");
   Pixels base(input/path);
   if(path=="assets/sprites/creature-paints.png"){
    skins(palette,base,output/"assets/media/faktury-bestii/skory.png");
   }else{
    paint(palette,base,path,output/path);
    Pixels proof(output/path);
    if(proof.image.width!=base.image.width||proof.image.height!=base.image.height)throw std::runtime_error(path);
    for(int y=0;y<base.image.height;y++)for(int x=0;x<base.image.width;x++)
     if(proof(x,y).a!=base(x,y).a)throw std::runtime_error("Alpha mismatch: "+path);
   }
   std::cout<<path<<'\n'<<std::flush;
   ++count;
  }
  std::cout<<count<<" sheets\n";return count?0:3;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
