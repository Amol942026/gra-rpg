#pragma once

namespace marsh_roots_art {
inline Texture2D atlas{};
constexpr int Cell=128,Columns=8,Frames=32;
constexpr int RiseFrames=14,HoldFrames=6,RetreatFrames=12;
static_assert(RiseFrames+HoldFrames+RetreatFrames==Frames);
constexpr Vector2 FootAnchor{64,92};
constexpr Color Peat{28,30,18,255},Moss{158,187,94,255};

inline void load(){
 Image image=LoadImage("assets/media/mokradla-wiezy-topieli/wiezy-topieli.png");
 if(image.data&&image.width==Cell*Columns&&image.height==Cell*2*Frames/Columns){
  atlas=LoadTextureFromImage(image);
  if(atlas.id)SetTextureFilter(atlas,TEXTURE_FILTER_BILINEAR);
 }
 if(image.data)UnloadImage(image);
}
inline void unload(){if(atlas.id)UnloadTexture(atlas);atlas={};}
inline int frameAt(int first,int count,float phase){
 return first+int(std::lround((count-1)*std::clamp(phase,0.f,1.f)));
}
inline int castFrame(float elapsed){
 if(elapsed<MarshRoots.active)return frameAt(0,RiseFrames,elapsed/MarshRoots.active);
 return frameAt(RiseFrames+HoldFrames,RetreatFrames,(elapsed-MarshRoots.active)/MarshRootsFade);
}
inline int bindingFrame(float remaining){
 if(remaining<=MarshRootsFade)
  return frameAt(RiseFrames+HoldFrames,RetreatFrames,1.f-remaining/MarshRootsFade);
 const float elapsed=MarshRootsHold+MarshRootsFade-remaining;
 if(elapsed<MarshRoots.active)return frameAt(0,RiseFrames,elapsed/MarshRoots.active);
 return frameAt(RiseFrames,HoldFrames,(elapsed-MarshRoots.active)/(MarshRootsHold-MarshRoots.active));
}
inline void strands(Vector2 at,int frame,bool front){
 if(!atlas.id||frame<=0||frame>=Frames-1||at.x<-Cell||at.x>WorldW+Cell||at.y<-Cell||at.y>WorldH+Cell)return;
 const int cell=frame+(front?Frames:0);
 const Rectangle source{float(cell%Columns*Cell),float(cell/Columns*Cell),Cell,Cell};
 DrawTexturePro(atlas,source,{at.x,at.y,Cell,Cell},FootAnchor,0.f,WHITE);
}
inline void soil(V origin,float elapsed,float alpha){
 const auto at=screen(origin);
 ellipse(at.x,at.y,46,16,Fade(Peat,.53f*alpha));
 if(elapsed<=0.f||elapsed>=.47f)return;
 const float t=elapsed/.47f;
 for(int i=0;i<17;i++){
  const float angle=i*2.399963f,radius=.13f+(.28f+.026f*i)*t;
  auto mote=screen(origin+V{std::cos(angle),std::sin(angle)}*radius);
  mote.y-=(8.f+i%5*4.f)*4.f*t*(1.f-t);
  const float grain=i%3==0?1.38f:.82f;
  DrawEllipse(int(mote.x),int(mote.y),grain,grain*.72f,Fade(i%4==0?Moss:rgb(109,86,57),(1.f-t)*alpha*.8f));
 }
}
inline void warning(const Enemy& e){
 const auto at=e.keeperRootsTarget;
 const float t=e.abilityAge/MarshRoots.windup;
 terrain_surface::ring(at,MarshRootsRadius,Fade(Moss,.27f+.52f*t));
 terrain_surface::ring(at,MarshRootsRadius*.92f,Fade(Moss,.14f+.19f*t));
 for(int i=0;i<6;i++){
  const float angle=i*PI/3+.21f;
  const V radial{std::cos(angle),std::sin(angle)},cross{-radial.y,radial.x};
  const float span=.20f+.61f*marsh_leech::ease(t);
  V previous=at+radial*(MarshRootsRadius*.93f);
  for(int j=1;j<=6;j++){
   const float k=j/6.f;
   const V next=at+radial*(MarshRootsRadius*.93f-span*k)+cross*(std::sin(k*5+i)*.13f*k);
   const auto a=screen(previous),b=screen(next);
   combat_markers::strokeLine(a,b,3.f-1.6f*k,Fade(Peat,.7f));
   combat_markers::strokeLine({a.x,a.y-.7f},{b.x,b.y-.7f},1.f,Fade(Moss,.22f+t*.42f));
   previous=next;
  }
 }
}
inline bool visibleMiss(const Enemy& e){
 return e.alive&&e.keeperRootsCasting&&e.abilityMask==1&&e.abilityAge>=MarshRoots.windup&&
        e.abilityAge<MarshRoots.windup+MarshRoots.active+MarshRootsFade;
}
inline void patch(V at,int frame){
 const auto p=screen(at);
 strands(p,frame,false);strands(p,frame,true);
}
}
