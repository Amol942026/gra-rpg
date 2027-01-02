#pragma once
// Shared by the ground renderer, navigation, swept motion and minimap.
namespace caldera_rifts {
struct Site { V center; int shape; float scale; bool mirror; };
inline constexpr std::array<Site,16> sites={{
 {{7,16},0,0.90f,false},
 {{66,45},1,0.82f,true},
 {{116,34},2,1.00f,false},
 {{20,72},3,0.79f,false},
 {{101,73},1,0.94f,true},
 {{130,71},2,0.76f,false},
 // Open the fork away from the rock on the riverbank. Leave a route
 // between the lip and the rock for both the drake and the cinderhorn.
 {{44.5f,100},3,0.98f,true},
 {{88,123},0,0.85f,true},
 {{137,126},2,1.00f,false},
 {{109,55},3,0.79f,false},
 {{9,110},0,0.94f,true},
 {{115,100},1,0.76f,false},
 {{85,12},0,0.85f,true},
 {{74,87},1,0.90f,false},
 {{31,87},2,0.82f,false},
 {{61,100},0,0.94f,true},
}};
// Trace the inside of the lip in half-resolution atlas cells. Keep the
// indentations walkable, including the land between the forked openings.
inline constexpr V lip0[]={
 {37,233},{98,185},{128,146},{109,131},{188,107},{233,69},{268,69},{330,33},{355,21},{327,58},{273,101},{272,128},{226,163},{198,170},{181,198},{123,219},{90,218}
};
inline constexpr V lip1[]={
 {32,31},{98,55},{102,99},{132,98},{175,88},{162,108},{177,144},{229,145},{264,133},{243,153},{248,178},{292,196},{318,199},{365,243},{289,222},{260,225},{200,216},{218,186},{154,181},{108,171},{115,132},{140,125},{65,121},{48,109},{58,79}
};
inline constexpr V lip2[]={
 {25,78},{72,103},{111,111},{177,141},{213,129},{278,102},{312,101},{348,115},{371,104},{317,139},{302,159},{264,166},{234,184},{179,204},{142,195},{124,179},{88,174},{76,154},{47,143}
};
inline constexpr V lip3[]={
 {24,51},{79,62},{122,77},{144,65},{167,100},{185,108},{238,92},{239,72},{268,61},{329,34},{269,83},{254,107},{183,129},{231,132},{243,149},{289,147},{320,196},{349,220},{277,209},{245,188},{206,179},{161,192},{147,184},{139,160},{87,134},{61,136},{65,107},{40,98}
};
inline V unproject(float dx,float dy){return {dx/80+dy/40,dy/40-dx/80};}
struct Outline {
 V lo{},hi{};
 std::vector<V> points;
 // Bound the distance to the lip over a small square. Even with float
 // roundoff its points are less than .18 tiles from the center. A cell
 // can rule out contact, but the boundary still uses the original edges.
 static constexpr int Scale=4;
 static constexpr float Margin=.72f/Scale;
 V origin{};
 int stride=0,rows=0;
 std::vector<float> cells;

 static bool rayCrosses(V p,V a,V b){
  return (a.y>p.y)!=(b.y>p.y)&&p.x<a.x+(b.x-a.x)*(p.y-a.y)/(b.y-a.y);
 }
 template<size_t N> void trace(const Site& s,const V (&lip)[N]){
  lo=hi=s.center;
  for(V p:lip){
   V v=s.center+unproject((p.x-192)*s.scale*(s.mirror?-1:1),(p.y-128)*s.scale);
   points.push_back(v);
   lo={std::min(lo.x,v.x),std::min(lo.y,v.y)};hi={std::max(hi.x,v.x),std::max(hi.y,v.y)};
  }
  origin={std::floor(lo.x-2.f),std::floor(lo.y-2.f)};
  stride=int(std::ceil(hi.x+2.f-origin.x))*Scale;
  rows=int(std::ceil(hi.y+2.f-origin.y))*Scale;
  cells.reserve(size_t(stride*rows));
  for(int y=0;y<rows;y++)for(int x=0;x<stride;x++){
   const V center=origin+V{(x+.5f)/Scale,(y+.5f)/Scale};
   float gap=1e6f;
   V a=points.back();
   bool inside=false;
   for(V b:points){
    gap=std::min(gap,desertSegmentDistance(center,a,b));
    if(rayCrosses(center,a,b))inside=!inside;
    a=b;
   }
   cells.push_back(inside?-gap:gap);
  }
 }
 bool overlaps(V a,V b,float pad)const{
  return a.x<=hi.x+pad&&a.y<=hi.y+pad&&b.x>=lo.x-pad&&b.y>=lo.y-pad;
 }
 bool blocks(V p,float pad)const{
  if(!overlaps(p,p,pad))return false;
  if(pad>=0&&pad<=2.f){
   const int x=int((p.x-origin.x)*Scale),y=int((p.y-origin.y)*Scale);
   if(x>=0&&x<stride&&y>=0&&y<rows){
    const float gap=cells[y*stride+x];
    if(pad<gap-Margin)return false;
    if(pad>=gap+Margin)return true;
   }
  }
  bool inside=false;
  V a=points.back();
  for(V b:points){
   if(desertSegmentDistance(p,a,b)<=pad)return true;
   if(rayCrosses(p,a,b))inside=!inside;
   a=b;
  }
  return inside;
 }
};
inline const auto outlines=[]{
 std::array<Outline,sites.size()> result;
 for(size_t i=0;i<sites.size();++i){
  auto& shape=result[i];const Site& s=sites[i];
  switch(s.shape){
   case 0:shape.trace(s,lip0);break;
   case 1:shape.trace(s,lip1);break;
   case 2:shape.trace(s,lip2);break;
   case 3:shape.trace(s,lip3);break;
  }
 }
 return result;
}();
// Accelerate the common case of a step far from a fissure. Each cell
// retains all lips whose expanded bounds meet it. The exact polygon
// still decides contact, including the walkable gaps within a fork.
struct LipIndex {
 static constexpr float Reach=2.f;
 static constexpr int None=-1,Many=-2;
 static_assert(sites.size()<128);
 std::array<signed char,MapSize*MapSize> cell{};
 LipIndex(){
  cell.fill(None);
  for(int id=0;id<int(outlines.size());++id){
   const auto& o=outlines[id];
   const int x0=std::max(0,int(o.lo.x-Reach)-1),x1=std::min(MapSize-1,int(o.hi.x+Reach)+1);
   const int y0=std::max(0,int(o.lo.y-Reach)-1),y1=std::min(MapSize-1,int(o.hi.y+Reach)+1);
   for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
    auto& hit=cell[y*MapSize+x];
    hit=hit==None?id:Many;
   }
  }
 }
};
inline int nearLip(V p,float reach){
 if(!(reach<=LipIndex::Reach&&p.x>=0&&p.y>=0&&p.x<MapSize&&p.y<MapSize))return LipIndex::Many;
 static const LipIndex grid;
 return grid.cell[int(p.y)*MapSize+int(p.x)];
}
inline bool possible(V from,V to,float r){
 V lo{std::min(from.x,to.x),std::min(from.y,to.y)},hi{std::max(from.x,to.x),std::max(from.y,to.y)};
 const int id=nearLip(from,r+std::max(hi.x-lo.x,hi.y-lo.y));
 if(id==LipIndex::None)return false;
 if(id>=0)return outlines[id].overlaps(lo,hi,r);
 for(const auto& outline:outlines)if(outline.overlaps(lo,hi,r))return true;
 return false;
}
inline bool blocked(V p,float radius=0){
 const int id=nearLip(p,radius);
 if(id==LipIndex::None)return false;
 if(id>=0)return outlines[id].blocks(p,radius);
 for(const auto& outline:outlines)if(outline.blocks(p,radius))return true;
 return false;
}
// A sight line has zero width. At a sharp tip its intersection can
// be shorter than the smallest step of a footprint sweep. Test the
// actual polygon edges so the same ray stays clear as it shortens.
inline bool crossesLip(V from,V to){
 const V lo{std::min(from.x,to.x),std::min(from.y,to.y)},hi{std::max(from.x,to.x),std::max(from.y,to.y)};
 const auto side=[](V a,V b,V p){
  return (double(b.x)-a.x)*(double(p.y)-a.y)-(double(b.y)-a.y)*(double(p.x)-a.x);
 };
 for(const auto& shape:outlines)if(shape.overlaps(lo,hi,0)){
  V a=shape.points.back();
  for(V b:shape.points){
   if(std::max(a.x,b.x)>=lo.x&&std::min(a.x,b.x)<=hi.x&&
      std::max(a.y,b.y)>=lo.y&&std::min(a.y,b.y)<=hi.y&&
      side(from,to,a)*side(from,to,b)<=0&&side(a,b,from)*side(a,b,to)<=0)return true;
   a=b;
  }
 }
 return false;
}
// Use the nearest edge of the actual outline, including the round
// contact made by a foot grazing the tip of a fork.
inline V lipNormal(V p,float limit){
 V nearest{};
 for(const auto& shape:outlines)if(shape.overlaps(p,p,limit)){
  V a=shape.points.back();
  for(V b:shape.points){
   const V line=b-a,offset=p-a;
   const float span=line.x*line.x+line.y*line.y;
   const float t=span>0?std::clamp((offset.x*line.x+offset.y*line.y)/span,0.f,1.f):0.f;
   const V delta=offset-line*t;
   const float gap=length(delta);
   if(gap<=limit){limit=gap;nearest=delta;}
   a=b;
  }
 }
 return normalized(nearest);
}
}
