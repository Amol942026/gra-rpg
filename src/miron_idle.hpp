#pragma once
#include "generated/atelier_motion.hpp"

namespace atelier_motion {
struct Sample {int i;float part;};
template<class T,size_t N>
inline Sample phase(const T (&)[N],float time){
 const float period=(N-1)/36.f;
 float t=std::fmod(time,period);
 if(t<0)t+=period;
 const float frame=36.f*t;
 const int i=std::min(int(frame),int(N)-2);
 return {i,frame-i};
}
inline Vector4 breeze(float time){
 const auto [i,t]=phase(accents,time);
 const Air a=accents[i],b=accents[i+1];
 const auto mix=[=](int l,int r){return (l+(r-l)*t)/120.f;};
 return {mix(a.herbs,b.herbs),mix(a.flame,b.flame),mix(a.rise,b.rise),mix(a.angle,b.angle)};
}
}

namespace miron_idle {
using atelier_motion::layers;
inline constexpr int Samples=sizeof(atelier_motion::frames)/sizeof(atelier_motion::Gesture);
inline constexpr float Period=(Samples-1)/36.f;
enum Part {Waist,BookSleeve,Upper,Coat,Head,Coin,Counter,Count};
static_assert(Count==sizeof(layers)/sizeof(layers[0]));
inline Texture2D sheet{};
inline std::vector<unsigned char> opacity;
inline bool load(){
 Image image=LoadImage("assets/media/pracownia-eldrina/miron-warstwy.png");
 if(!image.data)return false;
 for(auto& r:layers)if(r.u+r.width>image.width||r.v+r.height>image.height){
  UnloadImage(image);return false;
 }
 ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 sheet=LoadTextureFromImage(image);
 if(sheet.id){
  SetTextureFilter(sheet,TEXTURE_FILTER_BILINEAR);
  const auto* pixels=static_cast<Color*>(image.data);
  opacity.resize(sheet.width*sheet.height);
  for(size_t i=0;i<opacity.size();i++)opacity[i]=pixels[i].a;
 }
 UnloadImage(image);return sheet.id!=0;
}
inline void unload(){
 if(sheet.id)UnloadTexture(sheet);
 sheet={};opacity.clear();
}

// Every cutout is a rigid plane. The elbow belongs to the upper arm, the
// neck to the coat. The second sleeve swings about the wrist on the ledger.
struct Joint {
 Vector2 pivot{},position{};
 float degrees=0,c=1,s=0;
 Vector2 forward(Vector2 q)const{
  const float x=q.x-pivot.x,y=q.y-pivot.y;
  return {position.x+c*x-s*y,position.y+s*x+c*y};
 }
 Vector2 inverse(Vector2 q)const{
  const float x=q.x-position.x,y=q.y-position.y;
  return {pivot.x+c*x+s*y,pivot.y-s*x+c*y};
 }
};
using Pose=std::array<Joint,Count>;
inline Pose pose(float time){
 const auto [i,t]=atelier_motion::phase(atelier_motion::frames,time);
 const auto& a=atelier_motion::frames[i];
 const auto& b=atelier_motion::frames[i+1];
 const auto mix=[=](int l,int r){return (l+(r-l)*t)/256.f;};
 Pose result{};
 const auto place=[&](Part id,float angle,Part parent=Count){
  const Vector2 pin{layers[id].pivotX,layers[id].pivotY};
  if(parent!=Count)angle+=result[parent].degrees;
  result[id]={pin,parent==Count?pin:result[parent].forward(pin),angle,
              std::cos(angle*DEG2RAD),std::sin(angle*DEG2RAD)};
 };
 place(Waist,0);place(Counter,0);
 place(Coat,mix(a.coat,b.coat));
 result[Coat].position.x+=mix(a.dx,b.dx);result[Coat].position.y+=mix(a.dy,b.dy);
 place(Head,mix(a.head,b.head),Coat);
 place(Upper,mix(a.upper,b.upper),Coat);
 place(Coin,mix(a.coin,b.coin),Upper);
 place(BookSleeve,mix(a.ledger,b.ledger));
 return result;
}
inline bool contains(Vector2 point,float time){
 if(point.x<153||point.x>358||point.y<245||point.y>=580)return false;
 const auto joints=pose(time);
 for(int i=Count-1;i>=0;--i){
  const auto& r=layers[i];
  const Vector2 src=joints[i].inverse(point);
  const int x=int(std::floor(src.x))-r.x,y=int(std::floor(src.y))-r.y;
  if(x>=0&&y>=0&&x<r.width&&y<r.height&&opacity[(y+r.v)*sheet.width+x+r.u]>=210)return true;
 }
 return false;
}
inline void draw(Vector2 foot,float scale,Color tint,bool hover,float time){
 const auto joints=pose(time);
 const float size=.5f*scale;
 const auto world=[&](Vector2 v){return Vector2{foot.x+(v.x-256)*size,foot.y+(v.y-540)*size};};
 const auto paint=[&](Vector2 shift,Color color){
  for(int i=0;i<Count;i++){
   const auto& r=layers[i];const auto& j=joints[i];const Vector2 pin=world(j.position);
   const float w=float(r.width),h=float(r.height);
   DrawTexturePro(sheet,{float(r.u),float(r.v),w,h},{pin.x+shift.x,pin.y+shift.y,w*size,h*size},
                  {(r.pivotX-r.x)*size,(r.pivotY-r.y)*size},j.degrees,color);
  }
 };
 // Resolve one outline from the union. An edge on a sleeve is not an
 // outside contour when the apron or counter is behind it.
 if(actor_art::drawWithEdgeCoverage(hover?Gold:BLANK,world({148,240}),world({365,585}),
                                     [&]{paint({},tint);},hover?1.6f:0.f))return;
 if(hover)for(int i=0;i<8;i++)paint({1.5f*std::cos(i*PI/4),1.5f*std::sin(i*PI/4)},Gold);
 paint({},tint);
}
}
