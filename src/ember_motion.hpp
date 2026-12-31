#pragma once
#include "generated/ember_curves.hpp"

namespace ember_curves {
inline Sample at(float phase){
 const float frame=std::clamp(phase,0.f,1.f)*(std::size(Keys)-1);
 const int n=std::min(int(frame),int(std::size(Keys))-2);
 const auto &a=Keys[n],&b=Keys[n+1];
 const auto mix=[&](float l,float r){return l+(r-l)*(frame-n);};
 return {mix(a.height,b.height),mix(a.width,b.width),mix(a.heat,b.heat),
         mix(a.radius,b.radius),mix(a.burst,b.burst),mix(a.sparks,b.sparks)};
}
}
