#pragma once
// Third realm; coordinates and IDs are independent of existing saves.
inline constexpr V VolcanoArrival{8,62},VolcanoPortal{8,65},VolcanoBossHome{54.8f,18.2f};
// The outer inlay and its glow fit entirely between the two foothills.
inline constexpr float VolcanoSealRadius=3.18f;
inline constexpr int VolcanoBossId=2099;
inline constexpr int VolcanoSceneryRevision=9;
// Visual channels continue beyond the playable field, with no exposed end cap.
inline constexpr float VolcanoBridgeHalfSpan=5.3f,VolcanoBridgeHalfDepth=2.8f;
inline constexpr float VolcanoRiverStart=-16,VolcanoRiverEnd=MapSize+16,VolcanoRiverDepth=38;
inline constexpr int VolcanoRiverSegments=int((VolcanoRiverEnd-VolcanoRiverStart)*2);
inline constexpr std::array<float,7> VolcanoStrides={{34,40,28,35,32,36,84}};
inline constexpr std::array<V,2> VolcanoFountains={{{17,41},{55,28}}};
inline constexpr std::array<V,12> VolcanoBridges={{{27,48},{27,22},{50,34},{50,58},{27,80},{50,80},{27,94},{50,94},
 {27,114},{50,114},{27,132},{50,132}}};
inline constexpr std::array<int,12> VolcanoBridgeRivers={{0,0,1,1,0,1,0,1,0,1,0,1}};
inline bool nearVolcanoFountain(V p,float padding=0){for(V f:VolcanoFountains)if(distance(p,f)<FountainRadius+padding)return true;return false;}
inline constexpr float LavaHalfWidth=1.6f;
struct LavaChannel {
 float center,sway,frequency,phase;
 bool overlaps(float lo,float hi)const{
  const float extent=sway+LavaHalfWidth+.01f;
  return lo<=center+extent&&hi>=center-extent;
 }
};
inline constexpr LavaChannel LavaChannels[]={{27,3.2f,.12f,0},{50,3.f,.14f,1}};
inline float lavaCenter(int river,float y){
 const auto& channel=LavaChannels[river==0?0:1];
 return channel.center+std::sin(y*channel.frequency+channel.phase)*channel.sway;
}
// Conservative horizontal extents of the two meanders plus the lava radius.
// Most paths never meet either channel, even along their longest diagonal.
inline bool possibleLava(float start,float end,float pad){
 const float lo=std::min(start,end)-pad,hi=std::max(start,end)+pad;
 return LavaChannels[0].overlaps(lo,hi)||LavaChannels[1].overlaps(lo,hi);
}
// |dx/dy| of a river centreline is bounded by sway * frequency.
// Use the closest quarter-tile sample only to reject distant segments.
// Keep a small margin for rounding and the original test near the bank.
inline bool touchesRiverStrip(int river,float lo,float hi,float a,float b){
 const float mid=(a+b)*.5f;
 if(!(mid>=0&&mid<=MapSize))return true;
 static const auto samples=[]{
  std::array<std::array<float,MapSize*4+1>,2> x{};
  for(int r=0;r<2;++r)for(int j=0;j<=MapSize*4;++j)x[r][j]=lavaCenter(r,float(j)*.25f);
  return x;
 }();
 const auto& channel=LavaChannels[river];
 const float center=samples[river][int(4*mid+.5f)];
 const float extent=LavaHalfWidth+.001f+channel.sway*channel.frequency*(.125f+.5f*std::abs(a-b));
 return lo<=center+extent&&hi>=center-extent;
}
// A straight stride between the sides of a single bridge stays on
// the deck wherever it crosses that river. Sweeping along a deck edge
// otherwise splits the entire stride into fractions of a pixel.
inline bool lavaStepPossible(V from,V to,float pad){
 if(!possibleLava(from.x,to.x,pad))return false;
 if(pad>VolcanoBridgeHalfDepth)return true;
 static_assert(VolcanoBridgeHalfSpan>=LavaHalfWidth+VolcanoBridgeHalfDepth);
 const float lo=std::min(from.x,to.x)-pad,hi=std::max(from.x,to.x)+pad;
 for(size_t river=0;river<std::size(LavaChannels);river++){
  if(!LavaChannels[river].overlaps(lo,hi))continue;
  if(!touchesRiverStrip(int(river),lo,hi,from.y,to.y))continue;
  bool covered=false;
  for(size_t i=0;i<VolcanoBridges.size();i++){
   if(VolcanoBridgeRivers[i]!=int(river))continue;
   const float y=VolcanoBridges[i].y;
   if(std::max(std::abs(from.y-y),std::abs(to.y-y))<=VolcanoBridgeHalfDepth-pad){
    covered=true;break;
   }
  }
  if(!covered)return true;
 }
 return false;
}
inline bool volcanoBridge(V p,float padding=0){
 for(size_t i=0;i<VolcanoBridges.size();i++){const auto bridge=VolcanoBridges[i];int river=VolcanoBridgeRivers[i];
  if(std::abs(p.y-bridge.y)<=VolcanoBridgeHalfDepth-padding&&std::abs(p.x-lavaCenter(river,p.y))<=VolcanoBridgeHalfSpan)return true;
 }return false;
}
inline bool volcanoLava(V p,float padding=0){
 if(p.y<1-padding||p.y>MapSize-1+padding)return false;
 // Skip the trigonometry for the other river even at a bridge.
 for(int river=0;river<2;river++){
  if(!LavaChannels[river].overlaps(p.x-padding,p.x+padding))continue;
  if(!touchesRiverStrip(river,p.x-padding,p.x+padding,p.y,p.y))continue;
  if(std::abs(p.x-lavaCenter(river,p.y))<LavaHalfWidth+padding)
   return !volcanoBridge(p,padding);
 }
 return false;
}
inline V lavaBankNormal(V p,float padding,float tolerance){
 if(!possibleLava(p.x,p.x,padding+tolerance))return {};
 for(int i=0;i<2;++i){
  const float offset=p.x-lavaCenter(i,p.y);
  if(std::abs(std::abs(offset)-LavaHalfWidth-padding)>tolerance)continue;
  const auto& c=LavaChannels[i];
  const float slope=c.sway*c.frequency*std::cos(p.y*c.frequency+c.phase);
  return normalized(V{1,-slope})*(offset>0?1.f:-1.f);
 }
 return {};
}
inline const std::array<std::array<V,6>,15> VolcanoRoads={{
 std::array<V,6>{{VolcanoArrival,{16,54},{lavaCenter(0,48),48},{38,43},{lavaCenter(1,34),34},VolcanoBossHome}},
 std::array<V,6>{{{16,54},{17,41},{17,23},{lavaCenter(0,22),22},{37,26},{43,38}}},
 std::array<V,6>{{{38,43},{39,58},{55.5f,58},{55,52},{61,42},{60,27}}},
 std::array<V,6>{{{60,27},{70,30},{80,31},{92,26},{94,42},{91,56}}},
 std::array<V,6>{{{61,61},{75,64},{91,56},{91,76},{92,91},{78,94}}},
 std::array<V,6>{{{16,54},{14,72},{18,80},{lavaCenter(0,80),80},{39,80},{lavaCenter(1,80),80}}},
 std::array<V,6>{{{39,58},{39,80},{39,94},{lavaCenter(1,94),94},{66,94},{78,94}}},
 std::array<V,6>{{{14,72},{12,90},{lavaCenter(0,94),94},{39,94},{39,80},{lavaCenter(1,80),80}}},
 std::array<V,6>{{{39,80},{lavaCenter(1,80),80},{62,80},{76,80},{91,76},{92,91}}},
 std::array<V,6>{{{12,90},{14,102},{16,114},{lavaCenter(0,114),114},{38,114},{43,114}}},
 std::array<V,6>{{{39,94},{38,114},{39,132},{lavaCenter(1,132),132},{63,132},{80,129}}},
 std::array<V,6>{{{16,114},{16,132},{lavaCenter(0,132),132},{39,132},{43,114},{lavaCenter(1,114),114}}},
 std::array<V,6>{{{43,114},{lavaCenter(1,114),114},{65,114},{86,108},{109,113},{131,133}}},
 std::array<V,6>{{{92,26},{111,16},{132,23},{131,48},{115,67},{91,56}}},
 std::array<V,6>{{{115,67},{132,79},{129,104},{109,113},{103,133},{80,129}}}
}};
inline bool volcanoPath(V p){for(const auto& road:VolcanoRoads)for(int i=1;i<6;i++)if(desertSegmentDistance(p,road[i-1],road[i])<1.4f)return true;return false;}
inline const char* volcanoRegion(V p){
 if(p.x>=PreviousMapSize)return p.y<53?"Szkliste Zbocza":p.y<104?"Kuźnie Czarnego Dymu":"Obsydianowe Pustkowie";
 if(p.y>=PreviousMapSize)return p.x<49?"Przesmyki Lawy":"Grzbiety Pumeksu";
 if(p.x>=72)return p.y<54?"Wschodnie Kuźnie":"Bazaltowe Wzgórza";
 if(p.y>=72)return p.x<25?"Południowe Pogorzelisko":"Przełęcz Żaru";
 return distance(p,VolcanoArrival)<8?"Brama Popiołu":distance(p,VolcanoBossHome)<11?"Tron Serca Kaldery":p.x<24?"Popielne Pogorzelisko":p.x>51?"Obsydianowe Kuźnie":"Rozłam Żaru";
}
struct VolcanoSpawn {V pos;int type;};
inline constexpr std::array<VolcanoSpawn,120> VolcanoSpawns={{{{16,57},12},{{8,50},13},{{17,48},14},{{11,37},15},{{18,30},16},{{10,22},17},
 {{17,16},12},{{35,20},13},{{37,31},14},{{35,39},15},{{40,48},16},{{35,57},17},
 {{18,66},13},{{38,65},12},{{61,61},14},{{62,50},15},{{56,46},16},{{63,36},17},
 {{57,27},12},{{41,14},13},{{63,24},14},{{46,22},15},{{56,9},16},{{65,9},17},
 {{10,12},14},{{36,9},15},{{44,63},16},{{20,9},17},{{63,68},12},{{57,64},13},
    {{78,9},12},{{78,24},13},{{78,39},14},{{78,54},15},{{78,69},16},
    {{78,84},17},{{78,97},12},{{88,9},13},{{88,24},14},{{88,39},15},
    {{88,54},16},{{88,69},17},{{88,84},12},{{88,97},13},{{97,24},14},
    {{97,39},15},{{97,54},16},{{97,69},17},{{97,84},12},{{97,97},13},
    {{10,81},14},{{20,81},15},{{37,81},16},{{62,81},17},{{70,81},12},
    {{10,95},13},{{20,95},14},{{37,95},15},{{62,95},16},{{70,95},17},
    {{108.6f,13.8f},14},{{117.3f,12.6f},13},{{126.4f,12.4f},12},{{133.7f,13.3f},16},{{108.5f,28},13},
    {{115.1f,28.5f},13},{{127.5f,29},13},{{136.3f,30.8f},16},{{106.6f,45.4f},13},{{115.1f,46.9f},17},
    {{127.5f,45.2f},15},{{136,45.2f},17},{{107,62.5f},12},{{116.8f,63.6f},12},{{126.9f,64},12},
    {{135.7f,65.2f},17},{{107.6f,79.4f},16},{{116.8f,80.1f},14},{{127.3f,79.4f},12},{{135.4f,81},17},
    {{105.8f,98},15},{{116.3f,96.9f},14},{{125.8f,97.6f},17},{{135.4f,98.6f},15},{{106.3f,115.3f},17},
    {{117.3f,113.1f},17},{{127.5f,113.7f},12},{{135.5f,114.5f},15},{{106.5f,130},14},{{115.1f,132},13},
    {{126.8f,132.7f},12},{{136.9f,130.9f},14},{{12.5f,108.1f},16},{{23.3f,107.1f},16},{{39.7f,106.9f},13},
    {{54,106.5f},17},{{64.8f,105.7f},16},{{81.5f,107},13},{{94.4f,106},16},{{11.9f,117.5f},12},
    {{24.1f,116.4f},13},{{39.4f,117.6f},15},{{52.9f,116.9f},14},{{65.5f,118.2f},15},{{79,118.2f},16},
    {{94,117},13},{{11.9f,126.5f},12},{{23.2f,124.4f},14},{{39.8f,125.3f},15},{{53.8f,125.5f},17},
    {{67,127.4f},14},{{80.2f,127.1f},15},{{92.5f,126.9f},15},{{12.6f,133.9f},14},{{30.4f,134.1f},16},
    {{37.8f,135.2f},16},{{47.8f,134.2f},14},{{65.7f,133.6f},15},{{79.6f,135.6f},12},{{93.5f,134.8f},17}
}};
