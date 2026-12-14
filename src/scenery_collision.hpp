#pragma once
// Inside ember. The canopy and roof can occlude actors. Only the base and
// load-bearing details that actually touch the ground obstruct movement.
inline bool hasOutlyingFeet(int type){
 return type>=MarshPropStart&&type<RidgePropStart&&type!=MarshPropStart+1&&type!=MarshCausewayLantern;
}
inline float supportScale(const Prop& p){
 return p.type==MarshFishingHut?marsh::hutArtSize(p.size):p.size;
}
inline float propCollisionReach(const Prop& p){
 if(!hasOutlyingFeet(p.type))return propRadius(p.type);
 // Conservative bound for the grid, including the offset bow of the ferry.
 return std::max(propRadius(p.type),2.7f*supportScale(p));
}
template<class Test> inline bool anyPropContact(const Prop& p,Test test){
 if(test(p.pos,propRadius(p.type)))return true;
 if(!hasOutlyingFeet(p.type))return false;
 const auto& profile=marsh_footprints::profiles[p.type-MarshPropStart];
 const float scale=supportScale(p);
 for(int i=0;i<profile.count;++i){
  const auto& foot=profile.feet[i];
  // Inverse of the 40/20 isometric projection at the sprite's (90,208) anchor.
  const float x=(foot.x-90)*scale/80,y=(foot.y-208)*scale/40;
  const float r=std::max(.10f,foot.rx/56.56854f)*scale;
  if(test(p.pos+V{y+x,y-x},r))return true;
 }
 return false;
}
inline bool propBlocks(const Prop& p,V at,float body){
 if(outsideCircleBounds(at-p.pos,propCollisionReach(p)+body))return false;
 return anyPropContact(p,[&](V center,float r){return distance(center,at)<r+body;});
}
// Used only for restored positions and exceptional contacts. Already legal
// coordinates must be preserved exactly across a save/load cycle.
template<class Clear> inline bool repairFooting(V& pos,Clear clear){
 if(clear(pos))return false;
 for(int ring=1;ring<=50;ring++)for(int i=0;i<32;i++){
  const float a=i*AnimationPi/16;
  const V candidate=pos+V{std::cos(a),std::sin(a)}*(.1f*ring);
  if(clear(candidate)){pos=candidate;return true;}
 }
 return false;
}
