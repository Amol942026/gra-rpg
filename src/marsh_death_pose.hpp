#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include "generated/marsh_death_data.hpp"

namespace marsh_art::fall {
template<std::size_t Frames,std::size_t Channels>
inline std::array<float,Channels> sample(const float (&track)[Frames][Channels],float phase){
 const float frame=std::clamp(phase,0.f,1.f)*(Frames-1);
 const auto first=std::min(std::size_t(frame),Frames-2);
 const float t=frame-first;
 std::array<float,Channels> value{};
 for(std::size_t i=0;i<Channels;i++)value[i]=track[first][i]+t*(track[first+1][i]-track[first][i]);
 return value;
}
}
