#pragma once

// Only the distant layers use this mask. Ground shading, shadow receivers,
// sprite depth and hit testing still use the full raised surface.
namespace backdrop_visibility {
inline bool enabled=true;

template<class Draw> inline void behindLand(bool opaque,Draw paint){
 const auto draw=[&](bool masked=false){
  if constexpr(std::is_invocable_v<Draw,bool>)paint(masked);
  else paint();
 };
 const auto& surface=terrain_surface::surfaces[int(game.location)];
 if(!enabled||!opaque||!surface.texture){draw();return;}
 // Forest turf, basalt and sand are all opaque from 2.25 tiles inwards.
 // This leaves the irregular coast, the sand blend and a filtering margin
 // intact. Elevation shifts both projected map axes by -height / 40.
 constexpr float low=2.25f;
 const float high=MapSize-1.f-low-surface.maxRise/40.f;
 const Vector2 o=screenFlat({0,0});
 const float minX=-o.x/80-o.y/40,minY=(o.x-WorldW)/80-o.y/40;
 const float span=WorldW/80.f+WorldH/40.f;
 if(minX>low&&minY>low&&minX+span<high&&minY+span<high)return;

 // The backing target has just been cleared. Reject hidden fragments before
 // running the expensive sky, waves and cliff shaders. The background quads
 // use raylib's ordinary 2D depth near -1. Never let them occlude each other.
 static const auto clear=reinterpret_cast<void(*)(unsigned)>(glfwGetProcAddress("glClear"));
 static const auto get=reinterpret_cast<void(*)(unsigned,int*)>(glfwGetProcAddress("glGetIntegerv"));
 static const auto compare=reinterpret_cast<void(*)(unsigned)>(glfwGetProcAddress("glDepthFunc"));
 if(!clear||!get||!compare){draw();return;}
 rlDrawRenderBatchActive();
 // Actors may leave GL_LESS selected. The first quad in a fresh raylib
 // batch lies exactly on the clear plane and needs GL_LEQUAL here.
 int previous=0;
 get(0x0B74,&previous); // GL_DEPTH_FUNC
 compare(0x0203);
 rlEnableDepthTest();
 rlColorMask(false,false,false,false);
 rlSetTexture(rlGetTextureIdDefault());rlBegin(RL_QUADS);
 for(V p:{V{low,low},V{low,high},V{high,high},V{high,low}})
  rlVertex3f(o.x+(p.x-p.y)*40,o.y+(p.x+p.y)*20,-.25f);
 rlEnd();rlSetTexture(0);
 rlDrawRenderBatchActive();
 rlColorMask(true,true,true,true);
 rlDisableDepthMask();
 draw(true);
 rlDrawRenderBatchActive();
 rlEnableDepthMask();
 rlDisableDepthTest();
 compare(previous);
 clear(0x00000100); // GL_DEPTH_BUFFER_BIT, ready for the first actor
}
}
