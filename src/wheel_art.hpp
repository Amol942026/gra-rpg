#pragma once
namespace wheel_art {
// One shared sector and hub at double resolution. Coverage is computed once
// from circle and radial half-planes, including the two ends of each arc.
struct Shape { Texture2D fill{},rim{}; };
inline Shape sector,hub;
inline void bake(Shape& shape,int w,int h,float pivot,bool center){
 if(shape.fill.id)return;
 Image base=GenImageColor(2*w,2*h,WHITE),rim=GenImageColor(2*w,2*h,WHITE);
 if(base.data&&rim.data){
  const float c=std::cos(21.5f*DEG2RAD),s=std::sin(21.5f*DEG2RAD);
  auto coverage=[](float d){return static_cast<unsigned char>(std::clamp(.5f-2*d,0.f,1.f)*255+.5f);};
  for(int y=0;y<2*h;++y)for(int x=0;x<2*w;++x){
   const float dx=(x+.5f)*.5f-w*.5f,dy=(y+.5f)*.5f-pivot,r=std::hypot(dx,dy);
   const float d=center?r-71:std::max({76-r,r-216,std::abs(dx)*c+dy*s});
   static_cast<Color*>(base.data)[y*base.width+x].a=coverage(d+.4f);
   static_cast<Color*>(rim.data)[y*base.width+x].a=coverage(std::abs(d+.5f)-.66f);
  }
  shape.fill=LoadTextureFromImage(base);shape.rim=LoadTextureFromImage(rim);
  for(auto t:{&shape.fill,&shape.rim}){GenTextureMipmaps(t);SetTextureFilter(*t,TEXTURE_FILTER_TRILINEAR);}
 }
 UnloadImage(base);UnloadImage(rim);
}
inline void load(){bake(sector,168,152,220,false);bake(hub,148,148,74,true);}
inline void unload(){for(auto t:{&sector,&hub}){UnloadTexture(t->fill);UnloadTexture(t->rim);*t={};}}
inline void draw(Vector2 p,float angle,Color fill,Color rim,bool center=false){
 const auto& shape=center?hub:sector;
 auto layer=[&](Texture2D t,Color tint){
  DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{p.x,p.y,t.width*.5f,t.height*.5f},
                 {t.width*.25f,center?74.f:220.f},angle,tint);
 };
 layer(shape.fill,fill);layer(shape.rim,rim);
}
}
