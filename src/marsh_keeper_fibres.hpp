#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "raylib.h"
#include "generated/marsh_keeper_turn.hpp"

// Lighting for the Keeper's 2D paintings. All distances below are in the
// artwork, never in screen space. Bake once, before filtering the turn.
namespace marsh_art::keeper::fibres {
inline unsigned char byte(float x){
 return static_cast<unsigned char>(std::clamp(x+.5f,0.f,255.f));
}
inline float unit(float x){return std::clamp(x,0.f,1.f);}
inline float green(Color c){
 return unit((c.g-c.r+3.f)/17.f)*unit((c.g-c.b-3.f)/23.f);
}
inline Color lit(Color c,float v){
 return {byte(c.r+v),byte(c.g+1.05f*v),byte(c.b+.61f*v),c.a};
}

enum class Alpha { Straight, Premultiplied };

// Restore local luminance lost to linear sampling. Work on one painting at
// a time, before upload, so a moving edge never picks up the ground colour.
// The coat wraps around 512 meridians. Nine samples span about three
// displayed pixels at the front. Enhance the less compressed vertical
// axis separately and leave the final angular low-pass intact.
template<bool loop=false>
inline void sharpen(Color* pixels,int pitch,int width,int height,float amount,Alpha alpha=Alpha::Straight){
 constexpr int dx=loop?9:1;
 const bool premultiplied=alpha==Alpha::Premultiplied;
 std::vector<Color> above(pixels,pixels+width),row(width);
 const auto luma=[](Color c){return (2*c.r+5*c.g+c.b)*.125f;};
 for(int y=1;y<height-1;++y){
  auto* dst=pixels+y*pitch;
  std::copy_n(dst,width,row.begin());
  for(int x=loop?0:1;x<(loop?width:width-1);++x){
   const auto c=row[x];
   if(premultiplied?c.a==0:c.a!=255)continue;
   const float mid=luma(c);
   const auto difference=[&](Color n){
    // The hanging moss uses premultiplied RGB. Compare pigment at shared
    // coverage so a transparent gap never acts like a black neighbour.
    if(premultiplied)return (mid*n.a-luma(n)*c.a)/255.f;
    return n.a==255?mid-luma(n):0.f;
   };
   const float across=difference(row[loop?(x+width-dx)%width:x-dx])
                     +difference(row[loop?(x+dx)%width:x+dx]);
   const float along=difference(above[x])+difference(dst[pitch+x]);
   const float limit=c.a*(loop?.16f:16.f/255.f);
   const float delta=std::clamp(.25f*amount*(across+(loop?1.6f:1.f)*along),-limit,limit);
   const auto channel=[&](unsigned char value){return std::min(c.a,byte(value+delta));};
   dst[x]={channel(c.r),channel(c.g),channel(c.b),c.a};
  }
  above.swap(row);
 }
}

inline void sharpenTiles(const Image& image,int w,int h,float amount,Alpha alpha=Alpha::Straight){
 auto* pixels=static_cast<Color*>(image.data);
 for(int y=0;y+h<=image.height;y+=h)for(int x=0;x+w<=image.width;x+=w)
  sharpen(pixels+y*image.width+x,image.width,w,h,amount,alpha);
}

// Cross-light the existing green ridges. A narrow bright side, a cool
// recess and a shadow cast down and to the right separate overlapping tips.
template<class Sample>
inline Color relief(Color c,Sample at){
 const auto height=[&](int x,int y){
  const Color p=at(x,y);
  return green(p)*p.g;
 };
 const float h=green(c)*c.g;
 const float up=height(0,-1),left=height(-1,0),right=height(1,0),down=height(0,1);
 const float ridge=h-.25f*(up+down+left+right);
 const float slope=.12f*(right-left)+.10f*(down-up);
 const float shade=.21f*std::max(0.f,height(-1,-2)-h-20.f);
 const float light=green(c)*(.64f*ridge+slope)-shade;
 return lit(c,std::clamp(light,-27.f,36.f));
}

// The two loops have different radii in loopUV. A square cutout has one
// size in artwork pixels (negative mirrors it), but its horizontal span
// on the strip is measured in angular samples, not pixels.
inline constexpr std::array<float,2> MossRelief{3.4f,8.f};
constexpr int Cell=192;
constexpr char Atlas[]="assets/media/dzwonnik-torfowiec/bog-moss.png";
struct Patch {
 int root,top,cell,size,sweep;
 constexpr int height() const {return size<0?-size:size;}
 constexpr int columns(int count,bool outer) const {
  const auto& p=marsh_keeper_turn::Projection;
  return int(height()*count*p[3]/(p[0]+MossRelief[outer])+.5f);
 }
};
constexpr Patch undergrowth[]{
 {501,79,5, 37, 2},{ 49,60,2, 33, 4},{110,95,0,-29,-3},{171,86,3, 29, 3},
 {219,68,4, 33,-2},{275,54,1, 34, 2},{308,87,3, 29, 2},{375,96,0, 27,-1},
 {453,76,2, 31, 3},{492,50,5, 30, 2}
};
constexpr Patch canopy[]{
 {  0,39,3, 33, 2},{ 58,32,0, 39, 3},{ 19,80,4, 39,-2},{ 85,82,2,-33, 1},
 {182,41,2, 34, 2},{213,83,0, 40, 2},{247,34,4,-42,-1},{271,70,2,-42, 2},
 {350,39,0, 40,-3},{437,41,3,-32, 4},{473,77,4,-34,-2}
};

// Integrate a footprint in the original transparent cell. Do this at
// loading time and keep it premultiplied all the way through filtering.
inline Color sample(const Color* atlas,int cell,float u,float v,float du,float dv){
 float r=0,g=0,b=0,a=0;
 const Color* origin=atlas+(cell%3)*Cell+(cell/3)*Cell*Cell*3;
 for(int y=0;y<5;++y)for(int x=0;x<3;++x){
  const int ix=int(Cell*(u+du*(x-1)/3.f)),iy=int(Cell*(v+dv*(y-2)/5.f));
  if(ix<0||iy<0||ix>=Cell||iy>=Cell)continue;
  const auto p=origin[iy*3*Cell+ix];
  const float w=p.a/(15.f*255.f);
  r+=p.r*w;g+=p.g*w;b+=p.b*w;a+=w;
 }
 return {byte(r),byte(g),byte(b),byte(255.f*a)};
}

// Different portions of the hanging growth, draped at the existing roots.
// Keep the full transparent gaps between tendrils, with cooler tips and
// warmer upper surfaces. The opacity is part of the cylindrical material.
inline Color trailing(const Image& moss,const Patch& f,float u,float v,int width,bool outer){
 const int seed=f.root+f.cell*19;
 const float spread=.67f+.054f*(seed%6);
 const float x0=(1-spread)*((seed%13)/12.f);
 const float du=spread/width,dv=1.f/f.height();
 const auto pixels=static_cast<const Color*>(moss.data);
 float a=0,light=0;
 for(int y=0;y<5;++y)for(int x=0;x<3;++x){
  const float s=x0+spread*u+du*(x-1)/3.f,t=v+dv*(y-2)/5.f;
  if(s<0||s>=1||t<0||t>=1)continue;
  const auto p=pixels[(651+int(568*t))*moss.width+687+int(506*s)];
  const float alpha=p.a/(15.f*255.f);
  a+=alpha;
  light+=alpha*(p.g*.74f+p.r*.26f);
 }
 const float coverage=unit(std::min(u,1-u)*11.f)*unit((1.f-v)*11);
 const float l=std::clamp((light*.93f-14.f*a)*(outer?1.06f:.90f),0.f,170.f*a)*coverage;
 return {byte(l*(.78f-.08f*v)),byte(l),byte(l*(.32f+.14f*v)),byte(255*a*coverage)};
}

// A few loose, tapering fibres trail from the crown of the painted clump.
// The darker edge of a blade covers the leaf under it before the sunlit rib.
template<int W>inline void looseEnds(Color* layer,const Patch& f){
 for(int strand=0;strand<5;++strand){
  const int seed=f.root+13*f.cell+strand*37;
  const float side=(strand%2?-1.f:1.f)*(f.size<0?-1.f:1.f);
  const int length=f.height()*((strand?34:49)+seed%34)/100;
  const float origin=f.root+side*(4.f+5.f*strand);
  const float bend=side*(10+seed%12);
  for(int j=0;j<length;++j){
   const float t=(j+.5f)/length;
   const float mid=origin+f.sweep*t+bend*std::sin(t*(1.9f+.16f*(seed%5)))
                  +side*2.5f*std::sin(9.f*t);
   const float w=.45f+(1.35f+.48f*(seed%4))*(1.f-t*t);
   const int y=f.top+f.height()/6+j;
   const float glint=(1.03f-.38f*t)+.18f*std::sin(seed+1.23f*j)+.12f*std::cos(.55f*j);
   for(int x=int(mid)-5;x<=int(mid)+9;++x){
    auto& c=layer[y*W+(x+W)%W];
    const float d=(x-mid)/w;
    const float rim=unit(1.15f-.88f*std::abs(d+.35f));
    const float coverage=unit(w+.7f-std::abs(x-mid));
    const float alpha=unit(t*6.f)*unit((1.f-t)*12.f)
                     *std::max(.87f*coverage,.47f*unit(w+1.f-std::abs(x-mid-3.f)));
    const float light=7.f+.96f*coverage*(34.f+rim*(100.f+seed%36))*glint;
    c={byte(c.r*(1-alpha)+alpha*light*.88f),byte(c.g*(1-alpha)+alpha*light),
       byte(c.b*(1-alpha)+alpha*light*.42f),byte(c.a+(255-c.a)*alpha)};
   }
  }
 }
}

template<int W,int H,std::size_t N>
inline void buildCurtain(Color* layer,const Color* atlas,const Image& moss,const Patch (&plants)[N],bool outer){
 for(const auto& f:plants){
  const int width=f.columns(W,outer),height=f.height();
  const int signedWidth=f.size<0?-width:width;
  for(int j=0;j<height;++j){
   const float t=(j+.5f)/height;
   for(int i=-width/2-std::abs(f.sweep);i<=width/2+std::abs(f.sweep);++i){
    const float u=.5f+(i-f.sweep*t)/signedWidth;
    if(u<0.f||u>=1.f)continue;
    const bool fringe=moss.data&&(outer?f.cell!=3:f.cell==0||f.cell==4);
    const auto p=fringe?trailing(moss,f,u,t,width,outer):sample(atlas,f.cell,u,t,1.f/width,1.f/height);
    if(!p.a)continue;
    auto& c=layer[(f.top+j)*W+(f.root+i+W)%W];
    const float gap=1.f-p.a/255.f;
    c={byte(p.r+c.r*gap),byte(p.g+c.g*gap),byte(p.b+c.b*gap),byte(p.a+c.a*gap)};
   }
  }
 }
 // The upper lip receives light. Undercuts and hanging tips remain much
 // darker. Preserve saturated alpha, including around isolated leaflets.
 const std::vector<Color> input(layer,layer+W*H);
 for(int y=4;y<H-2;++y)for(int x=0;x<W;++x){
  auto& c=layer[y*W+x];
  const float shadow=(2*input[(y-3)*W+(x+W-6)%W].a+
                       input[(y-4)*W+(x+W-8)%W].a+
                       input[(y-2)*W+(x+W-4)%W].a)*.25f;
  if(!c.a&&!shadow)continue;
  auto value=[&](int u,int v){return input[(y+v)*W+(x+W+u)%W].g;};
  const float avg=.25f*(value(-3,0)+value(3,0)+value(0,-2)+value(0,2));
  const float ridge=std::clamp(1.05f*(c.g-avg),-36.f,48.f);
  const float glare=.29f*(value(0,1)-value(0,-1));
  // Reveal the broad folds too. Keep this light on the painted tuft,
  // with a slightly cooler, darker recess underneath the outer layer.
  const float fold=.5f*c.g+.25f*(value(-2,0)+value(2,0))-92.f*c.a/255.f;
  float gain=(1.54f*c.g-25.f*c.a/255.f+ridge+glare+.54f*fold)/std::max(1,int(c.g));
  gain=.93f*(outer?1.f:.9f)*std::clamp(gain,.42f,2.02f);
  auto channel=[&](float v){return std::min(c.a,byte(v*gain));};
  const float shade=shadow*.81f*(1.f-c.a/255.f);
  c={byte(channel(c.r*(outer?1.f:.91f))+.022f*shade),byte(channel(c.g)+.042f*shade),
     byte(channel(c.b*(outer?1.07f:1.24f)+2.f*c.a/255.f)+.033f*shade),byte(c.a+shade)};
 }
 if(!outer)return;
 for(const auto& f:plants)looseEnds<W>(layer,f);
 // Bake the sun-facing ridge AND its offset contact shadow into the
 // same wrap before filtering. The rim cannot drift over the tendril
 // when the camera sees the far side of the mantle.
 const std::vector<Color> fibres(layer,layer+W*H);
 for(int y=4;y<H-3;++y)for(int x=0;x<W;++x){
  const int i=y*W+x;
  const auto tip=fibres[i];
  const auto above=fibres[(y-3)*W+(x+W-5)%W];
  if(!tip.a&&!above.a)continue;
  const auto side=fibres[y*W+(x+3)%W];
  const float a=tip.a/255.f;
  const float occlusion=.61f*above.a*(1-a);
  const float rim=std::max(0.f,a-above.a/255.f)*.59f+.41f*std::max(0.f,a-side.a/255.f);
  const float highlight=45.f*rim;
  const float shade=.86f-.1f*above.a/255.f;
  const auto opacity=byte(tip.a+occlusion);
  const auto litChannel=[&](float v){return std::min(opacity,byte(v));};
  layer[i]={litChannel(tip.r*shade+highlight+.04f*occlusion),
            litChannel(tip.g*shade+.96f*highlight+.07f*occlusion),
            litChannel(tip.b*shade+.39f*highlight+.055f*occlusion),opacity};
 }
}

template<int W,int H,std::size_t N>constexpr bool fits(const Patch (&plants)[N],bool outer){
 for(const auto& f:plants)
  if(f.cell<0||f.cell>=6||f.top<4||f.height()<=0||f.top+f.height()+4>H||
     f.columns(W,outer)<=0||f.columns(W,outer)>Cell||f.root<0||f.root>=W||
     f.sweep < -Cell||f.sweep>Cell)return false;
 return true;
}

template<int W,int H>inline bool appendCurtains(std::vector<Color>& sheet){
 static_assert(W==512&&fits<W,H>(undergrowth,false)&&fits<W,H>(canopy,true));
 constexpr int area=W*H;
 sheet.resize(4*area);
 Image atlas=LoadImage(Atlas);
 if(!atlas.data)return false;
 const bool ok=atlas.width==3*Cell&&atlas.height==2*Cell;
 if(ok){
  ImageFormat(&atlas,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const auto* source=static_cast<const Color*>(atlas.data);
  Image moss=LoadImage(ornament_art::Atlas);
  if(moss.data&&(moss.width!=1254||moss.height!=1254)){UnloadImage(moss);moss={};}
  if(moss.data)ImageFormat(&moss,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  buildCurtain<W,H>(sheet.data()+area*2,source,moss,undergrowth,false);
  buildCurtain<W,H>(sheet.data()+area*3,source,moss,canopy,true);
  if(moss.data)UnloadImage(moss);
 }
 UnloadImage(atlas);
 return ok;
}

struct Frond {int x,y,reach,bend;};

// Shoulder cells are premultiplied. Keep the soft edges in the same
// coverage field that the game uses for the cursor and the cast shadow.
inline void sleeve(Color* pixels,int pitch,int variant){
 constexpr Frond blades[2][4]{
  {{5,13,12,-2},{12,10,14,4},{9,7,17,1},{6,5,12,1}},
  {{6,12,16,-3},{13,11,15,3},{10,8,19,-2},{8,10,10,5}}
 };
 for(bool shadow:{true,false})for(const auto& leaf:blades[variant]){
  for(int y=0;y<leaf.reach;++y){
   const float t=(y+.5f)/leaf.reach;
   const float mid=leaf.x+leaf.bend*t*(2.f-t)+.75f*std::sin(5.f*t)+(shadow?.9f:0.f);
   const float width=1.6f-1.22f*t*t;
   for(int x=1;x<19;++x){
    auto& p=pixels[(y+leaf.y+(shadow?1:0))*pitch+x];
    const float u=x+.5f-mid;
    const float w=unit((width+.5f-std::abs(u)))*unit((y+1)*.25f);
    if(shadow){
     p=lit(p,-w*.53f*p.g);
    }else{
     const float ridge=unit(1.f-std::abs(u/width+.28f));
     const float light=(.62f+.38f*std::sin(t*3.f))*(58.f+108.f*ridge);
     auto over=[&](float v,float old){return byte(old+(v-old)*w);};
     p={over(.86f*light,p.r),over(light,p.g),over(.37f*light,p.b),over(255,p.a)};
    }
   }
  }
 }
}

// Thin arching grasses on the upper contour, seen mostly against the ground
// at the two tangencies of the shoulder line. The far half of the same
// ring passes behind the head. Composite behind the existing silhouette.
inline void crest(Color* cell,int pitch,int w,int left,int top,float scale,float heading){
 constexpr int roots[]={5,26,51,77,114,142,171,192,218,237,251,277,309,327,359,379,401,435,459,481,500};
 const float offset=3.1f*std::cos(heading);
 for(int root:roots){
  const float angle=root*(2*PI/512)-heading;
  const float side=std::sin(angle),depth=std::cos(angle);
  if(std::abs(side)<.50f)continue;
  for(int blade=-1;blade<=1;++blade){
   const float start=42.f+depth*4;
   const float h=std::min(start-top-1,12.f+float(root%10)-std::abs(blade)*2.5f);
   const float reach=5.8f+blade*2.9f;
   // Spread the bend over the full length. The end of a quadratic
   // sweep can skip a whole texel between rows on a short outside blade.
   const float bend=blade==1?-.85f:1.65f;
   for(int y=int(start-h);y<=int(start);++y){
    const float t=unit((start-y-.5f)/h);
    const float arch=reach*t+bend*std::sin(PI*t);
    const float center=(offset+side*(24.f+arch)+depth*(blade*3.f+t*2.f))/scale-left;
    const float width=(1.45f-1.16f*t)/scale;
    for(int x=int(center)-2;x<=int(center)+2;++x){
     if(x<2||x>=w-2)continue;
     auto& c=cell[(y-top)*pitch+x];
     if(c.a==255)continue;
     const float a=unit(width+.5f-std::abs(x+.5f-center))*unit((1.f-t)*12.f)
                  *unit((std::abs(side)-.50f)*3.f);
     if(a<=0)continue;
     const float light=(40.f+139.f*t)*(blade==0?1.f:(blade<0?.58f:.81f));
     const float over=c.a/255.f,behind=(1.f-over)*a;
     auto fill=[&](float v,float base){return byte((base*over+v*behind)/(over+behind));};
     c={fill(.86f*light,c.r),fill(light,c.g),fill(.40f*light,c.b),byte(255.f*(over+behind))};
    }
   }
  }
 }
}
}
