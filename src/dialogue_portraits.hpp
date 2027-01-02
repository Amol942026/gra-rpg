#pragma once
#include "generated/dialogue_articulation.hpp"

namespace dialogue_portraits {
enum class Speaker {Eldrin,Wanderer,Miron,Samir};
enum class Mouth {Open,Spread,Rounded,Teeth,Consonant,Closed,Silent};
inline Texture2D portraits{},samir{},hudPortrait{},hudNative{};
inline Shader speech{};
inline int tileLoc=-1,mouthLoc=-1,poseLoc=-1;
inline constexpr int Size=384,Stride=388;
// Centre, half width and slant of the neutral lip seam in each painting.
inline constexpr std::array<Vector4,4> LipSeams{{
 {204.5f/Size,192.f/Size,24.5f/Size,.052f},
 {214.f/Size,171.f/Size,22.f/Size,-.054f},
 {208.5f/Size,169.5f/Size,22.f/Size,.095f},
 {451.f/800,438.f/800,58.f/800,-.09f}
}};

inline Mouth articulation(char32_t c){
 switch(c){
  case U'a':case U'ą':case U'A':case U'Ą':return Mouth::Open;
  case U'e':case U'ę':case U'i':case U'y':case U'E':case U'Ę':case U'I':case U'Y':return Mouth::Spread;
  case U'o':case U'ó':case U'u':case U'O':case U'Ó':case U'U':return Mouth::Rounded;
  case U'f':case U'w':case U'F':case U'W':return Mouth::Teeth;
  case U'b':case U'm':case U'p':case U'B':case U'M':case U'P':return Mouth::Closed;
  default:return story_speech::pause(c)>0?Mouth::Silent:Mouth::Consonant;
 }
}

inline Vector4 shape(Mouth mouth,float progress){
 const float frame=progress*24.f;
 const int a=std::min(int(frame),23);
 const auto& keys=dialogue_articulation::Shapes[int(mouth)];
 const auto at=[&](int dim){return keys[a][dim]+(keys[a+1][dim]-keys[a][dim])*(frame-a);};
 return {at(0),at(1),at(2),at(3)};
}

inline Vector4 pose(std::string_view text,float age,bool complete){
 if(complete||age<=0)return {};
 float clock=0,jaw=0,seal=0,weight=0,width=0,rounding=0,teeth=0,silence=0;
 // Neighbouring sounds overlap. Vowels open the jaw while M, B and P
 // briefly close it, and punctuation gives the lips time to settle.
 for(size_t byte=0;byte<text.size();){
  const char32_t glyph=story_speech::glyph(text,byte);
  clock+=story_speech::GlyphTime;
  const float after=story_speech::pause(glyph);
  if(clock>=age+.076f)break;
  const auto mouth=articulation(glyph);
  if(mouth==Mouth::Silent&&after>.04f)
   silence=std::max(silence,storyEase((age-clock)/.045f)*storyEase((clock+after-age)/.040f));
  const float elapsed=age-clock;
  if(mouth!=Mouth::Silent&&elapsed>-.066f&&elapsed<.102f){
   const auto curve=shape(mouth,(elapsed+.066f)/.168f);
   if(mouth==Mouth::Closed)seal=std::max(seal,curve.x);
   else{
    jaw=std::max(jaw,curve.x);weight+=curve.x;
    width+=curve.x*curve.y;rounding+=curve.x*curve.z;teeth+=curve.x*curve.w;
   }
  }
  clock+=after;
 }
 const float end=story_speech::duration(text);
 const float fade=storyEase(age/.072f)*storyEase((end-age)/.09f)*(1.f-.92f*silence);
 if(weight<=.001f||fade<=0)return {};
 const float mixed=fade*(1.f-.91f*seal);
 return {jaw*mixed,width*mixed/weight,rounding/weight,teeth/weight};
}

inline constexpr Rectangle portraitSource(Speaker speaker){return speaker==Speaker::Samir?Rectangle{0,0,Size,Size}:Rectangle{float(2+int(speaker)*Stride),2,Size,Size};}
inline void load(){
 samir=LoadTexture("assets/media/samir/samir-face.png");
 if(samir.id){SetTextureFilter(samir,TEXTURE_FILTER_BILINEAR);SetTextureWrap(samir,TEXTURE_WRAP_CLAMP);}
 Image sheet=LoadImage("assets/media/portrety-dialogowe/portrety.png");
 if(!sheet.data)return;
 portraits=LoadTextureFromImage(sheet);
 // Filter the small portrait independently so the adjacent faces cannot bleed into it.
 const auto frame=portraitRect();
 Image face=ImageFromImage(sheet,portraitSource(Speaker::Wanderer));
 UnloadImage(sheet);
 if(face.data){
  ImageFormat(&face,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  // Fit the whole square below a narrow headroom strip. Continue the painted
  // backdrop from the temples and soften only the very tips touching row zero.
  const int margin=int(std::round(Size*(frame.height/frame.width-1)));
  ImageResizeCanvas(&face,Size,Size+margin,0,margin,BLANK);
  auto* pixels=static_cast<Color*>(face.data);
  for(int x=0;x<Size;++x){
   const float t=float(x)/Size;
   for(int y=0;y<margin;++y){
    const int row=(2*margin-1-y)*Size;
    const Color sky=ColorLerp(pixels[row+25],pixels[row+Size-25],t);
    const float crown=std::clamp(1.f-std::abs(t-.515f)*6.f,0.f,1.f);
    const float weight=std::clamp(1.f-(margin-y-.5f)/(2+9*crown),0.f,1.f);
    pixels[y*Size+x]=ColorLerp(sky,pixels[row+x],weight);
   }
  }
  hudNative=ornament_art::reduced(face,int(frame.width),int(frame.height),.7f);
  hudPortrait=ornament_art::reduced(face,int(frame.width)*2,int(frame.height)*2,.65f);
  UnloadImage(face);
  if(hudNative.id)SetTextureWrap(hudNative,TEXTURE_WRAP_CLAMP);
  if(hudPortrait.id){
   GenTextureMipmaps(&hudPortrait);
   SetTextureFilter(hudPortrait,TEXTURE_FILTER_TRILINEAR);SetTextureWrap(hudPortrait,TEXTURE_WRAP_CLAMP);
   rlTextureParameters(hudPortrait.id,RL_TEXTURE_MIPMAP_BIAS_RATIO,-32);
  }
 }
 if(!portraits.id)return;
 SetTextureFilter(portraits,TEXTURE_FILTER_BILINEAR);SetTextureWrap(portraits,TEXTURE_WRAP_CLAMP);
 speech=LoadShader(nullptr,"assets/shaders/usta-dialogow.fs");
 if(!IsShaderValid(speech)||speech.id==rlGetShaderIdDefault())return;
 tileLoc=GetShaderLocation(speech,"tile");mouthLoc=GetShaderLocation(speech,"mouth");
 poseLoc=GetShaderLocation(speech,"pose");
}
inline bool ready(){return portraits.id&&portraits.width==3*Stride&&portraits.height==Stride&&tileLoc>=0&&mouthLoc>=0&&poseLoc>=0;}
inline void unload(){
 if(samir.id)UnloadTexture(samir);samir={};
 if(portraits.id)UnloadTexture(portraits);
 if(hudPortrait.id)UnloadTexture(hudPortrait);
 if(hudNative.id)UnloadTexture(hudNative);
 hudPortrait=hudNative={};
 if(speech.id&&speech.id!=rlGetShaderIdDefault())UnloadShader(speech);
 portraits={};speech={};tileLoc=mouthLoc=poseLoc=-1;
}

inline Rectangle imageRect(Rectangle frame){
 const float gap=frame.width*.04f;
 return {frame.x+gap,frame.y+gap,frame.width-gap*2,frame.height-gap*2};
}
inline void draw(Speaker speaker,Rectangle frame,Color accent,Vector4 mouthPose={}){
 panel(frame,rgb(26,24,28));
 uiFrameBorder(frame,1.f,Fade(accent,.68f));
 const auto sheet=speaker==Speaker::Samir?samir:portraits;
 if(!sheet.id)return;
 const int index=int(speaker);
 const Rectangle src=portraitSource(speaker);
 const bool talking=ready()&&mouthPose.x>.004f;
 if(talking){
  const Vector4 tile{src.x/sheet.width,src.y/sheet.height,
                     src.width/sheet.width,src.height/sheet.height};
  BeginShaderMode(speech);
  SetShaderValue(speech,tileLoc,&tile,SHADER_UNIFORM_VEC4);
  SetShaderValue(speech,mouthLoc,&LipSeams[index],SHADER_UNIFORM_VEC4);
  SetShaderValue(speech,poseLoc,&mouthPose,SHADER_UNIFORM_VEC4);
 }
 DrawTexturePro(sheet,src,imageRect(frame),{},0,WHITE);
 if(talking)EndShaderMode();
 for(float dx:{0.f,frame.width-5.f})for(float dy:{0.f,frame.height-5.f})
  rect(frame.x+dx,frame.y+dy,5,5,Fade(accent,.59f));
}
}
