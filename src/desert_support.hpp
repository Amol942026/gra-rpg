#pragma once
namespace desert_support {
// In the same 180 x 230 cell as the wind and pointer masks. The contact
// axis passes through the roots or wheels, excluding crowns and shadows.
struct Foot {float row,x,rx,ry;};
inline Foot foot(int type){
 switch(type){
 case 7:return {206,0,20,6};
 case 8:return {206,0,15,5};
 case 9:return {204,-6,39,9};
 case 10:return {205,-4,30,9};
 case 11:return {206,-2,18,4};
 case 12:return {206,0,20,6};
 case 23:return {204,0,39,8};
 case 24:return {202,-6,48,7};
 case 25:return {205,0,29,6};
 case 26:return {195,0,48,9};
 case 27:return {201,3,51,9};
 default:return {208,0,0,0};
 }
}
inline float elevation(V pos){return terrain_surface::supportHeight(WorldLocation::Desert,pos);}
struct Seat {Vector2 anchor;float slope;};
inline Seat seat(const Prop& p,const Foot& f,float size){
 const float half=f.rx*size;
 auto height=[&](float x){
  const float offset=(x+f.x*size)/80;
  return elevation(p.pos+V{offset,-offset});
 };
 const float middle=height(0),left=height(-half),right=height(half);
 // Press a rigid base fractionally into the sand, favouring the lower
 // bearing point. Keep the trunk upright, even on a side slope.
 const float sink=std::min(5.f,std::max(0.f,middle-std::min(left,right))*.72f);
 const auto center=screenFlat(p.pos);
 return {{center.x,center.y-middle+sink},std::clamp((left-right)/(2*half),-.28f,.28f)};
}
inline Vector2 mount(const Prop& p,Vector2 fallback){
 if(!game.inDesert())return fallback;
 const auto f=foot(p.type);
 if(!f.rx)return fallback;
 const float size=propArtSize(p);
 auto at=seat(p,f,size).anchor;
 at.y+=(208-f.row)*size;
 return at;
}
inline void contact(const Prop& p){
 const auto f=foot(p.type);
 if(f.rx==0)return;
 const float size=propArtSize(p);
 const auto [anchor,gradient]=seat(p,f,size);
 const float x=anchor.x+f.x*size,rx=f.rx*size,ry=f.ry*size;
 if(x+rx*2<0||x-rx*2>WorldW||anchor.y+ry*3<0||anchor.y-ry*3>WorldH)return;
 // Contact is local ambient occlusion, separate from the long sun shadow.
 // Slant it with the projected contour, including at the edges of the dune.
 rlPushMatrix();rlTranslatef(x,anchor.y+size,0);
 rlRotatef(std::atan(gradient)*RAD2DEG,0,0,1);
 intro_art::glow(0,0,rx*1.72f,ry*2.15f,rgb(66,33,12,116));
 intro_art::glow(0,1,rx*1.16f,ry*1.22f,rgb(40,22,10,190));
 rlPopMatrix();
}
}
