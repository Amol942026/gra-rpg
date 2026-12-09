#pragma once
#include <cstddef>
#include <string>
#include <string_view>

namespace story_speech {
inline constexpr float GlyphsPerSecond=34.f;
inline constexpr float GlyphTime=1.f/GlyphsPerSecond;

inline char32_t glyph(std::string_view text,std::size_t& offset){
 const auto first=static_cast<unsigned char>(text[offset++]);
 if(first<0x80)return first;
 char32_t code=first&(first<0xe0?0x1f:first<0xf0?0x0f:0x07);
 while(offset<text.size()){
  const auto next=static_cast<unsigned char>(text[offset]);
  if((next&0xc0)!=0x80)break;
  code=(code<<6)|(next&0x3f);++offset;
 }
 return code;
}

inline float pause(char32_t c){
 switch(c){
  case U'.':case U'!':case U'?':case U'…':return .16f;
  case U',':case U';':case U':':case U'—':case U'–':return .105f;
  case U' ':return .014f;
  default:return 0.f;
 }
}

inline float duration(std::string_view text){
 float end=0;
 for(std::size_t at=0;at<text.size();){
  const char32_t c=glyph(text,at);
  end+=GlyphTime;
  if(at<text.size())end+=pause(c);
 }
 return end;
}

inline std::string visible(std::string_view text,float age){
 float end=0;std::size_t shown=0;
 for(std::size_t at=0;at<text.size();){
  const char32_t c=glyph(text,at);
  end+=GlyphTime;
  if(end>age)break;
  shown=at;
  end+=pause(c);
 }
 return std::string(text.substr(0,shown));
}
}
