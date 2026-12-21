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
 template<size_t N> void trace(const Site& s,const V (&lip)[N]){
  lo=hi=s.center;
  for(V p:lip){
   V v=s.center+unproject((p.x-192)*s.scale*(s.mirror?-1:1),(p.y-128)*s.scale);
   points.push_back(v);
   lo={std::min(lo.x,v.x),std::min(lo.y,v.y)};hi={std::max(hi.x,v.x),std::max(hi.y,v.y)};
  }
 }
 bool overlaps(V a,V b,float pad)const{
  return a.x<=hi.x+pad&&a.y<=hi.y+pad&&b.x>=lo.x-pad&&b.y>=lo.y-pad;
 }
 bool blocks(V p,float pad)const{
  if(!overlaps(p,p,pad))return false;
  bool inside=false;
  V a=points.back();
  for(V b:points){
   if(desertSegmentDistance(p,a,b)<=pad)return true;
   if((a.y>p.y)!=(b.y>p.y)&&p.x<a.x+(b.x-a.x)*(p.y-a.y)/(b.y-a.y))inside=!inside;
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
inline bool possible(V from,V to,float r){
 V lo{std::min(from.x,to.x),std::min(from.y,to.y)},hi{std::max(from.x,to.x),std::max(from.y,to.y)};
 for(const auto& outline:outlines)if(outline.overlaps(lo,hi,r))return true;
 return false;
}
inline bool blocked(V p,float radius=0){
 for(const auto& outline:outlines)if(outline.blocks(p,radius))return true;
 return false;
}
}
