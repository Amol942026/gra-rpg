#pragma once
#include "generated/tower_atmosphere_motion.hpp"

namespace tower_atmosphere {
inline constexpr const char* Directory="assets/media/wieza-eldrina-ruch/";

template<size_t Count>
inline Vector4 sample(const float (&frames)[Count][4],float seconds,float period){
 const float clock=std::fmod(seconds,period);
 const float frame=(clock<0?clock+period:clock)*(Count-1)/period;
 const int index=std::min(int(frame),int(Count)-2);
 const float t=frame-index;
 const auto channel=[&](int i){return frames[index][i]+t*(frames[index+1][i]-frames[index][i]);};
 return {channel(0),channel(1),channel(2),channel(3)};
}

inline Texture2D texture(const char* name,bool mipmaps=false){
 const std::string path=std::string(Directory)+name;
 if(!FileExists(path.c_str()))return {};
 auto art=LoadTexture(path.c_str());
 if(art.id){
  if(mipmaps)GenTextureMipmaps(&art);
  SetTextureFilter(art,mipmaps?TEXTURE_FILTER_TRILINEAR:TEXTURE_FILTER_BILINEAR);
  SetTextureWrap(art,TEXTURE_WRAP_CLAMP);
 }
 return art;
}
}
