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
// Missiles can cross the abyss. Sweep just the solid parts of the ridge:
// posts are disks, beams and walls are strips with round end caps.
template<class Circle=decltype(&segmentCircle)>
inline float ridgeStructureContact(const ridge::Light& light,V from,V delta,float pad,Circle contact=segmentCircle){
 float first=light.sealContact(from,delta,pad);
 const V mid=from+delta*.5f;
 const float extent=.5f*std::max(std::abs(delta.x),std::abs(delta.y))+pad+.0001f;
 auto circle=[&](V p,float r){first=std::min(first,contact(from,delta,p,r));};
 auto edge=[&](V a,V b,float r){
  const V axis=b-a;const float len=length(axis);
  if(len>0)first=std::min(first,ridge::stripContact(from-a,delta,{axis.y/len,-axis.x/len},r,0,len));
 };
 if(mid.x>35-extent&&mid.x<52+extent&&mid.y>81-extent&&mid.y<102+extent)
  for(int i=0;i<4;i++)circle(ridge::stairPost(i),ridge::StairPostRadius+pad);
 if(ridge::nearBridgeLanding(mid,extent)){
  for(const auto& post:ridge::bridgePosts()){
   const float beam=ridge::BridgePostRadius+pad,brace=ridge::BridgeBraceRadius+pad;
   circle(post.center,beam);
   if(!post.front())continue;
   circle(post.base,beam);edge(post.base,post.center,beam);
   circle(post.brace,brace);edge(post.base,post.brace,brace);
  }
 }
 if(!outsideCircleBounds(mid-ridge::Refuge,8+extent)){
  if(ridge::refugeFoundation(from,pad))return 0;
  const auto& wall=ridge::refugeWalls();
  for(size_t i=0,j=wall.size()-1;i<wall.size();j=i++){
   edge(wall[j],wall[i],pad);
   if(pad>0)circle(wall[i],pad);
  }
 }
 return first;
}
// The remaining velocity at a circular base is its tangential component.
// With a fixed input direction the half-angle tangent grows by exp(ds/r).
// Integrating along the rim keeps the endpoint independent of frame splits.
struct FootprintHit {
 float fraction=2;
 V center{};
 float radius=0;
 V slide(V start,V stride,V* carry=nullptr)const{
  // A tiny outward step can round back into the circle on one axis.
  // Stop there. Using it to reconstruct an inward arc would reverse it.
  // Carry rounding in local coordinates. Adding it to the input
  // direction instead can turn a push against a tree into a sidestep.
  const V offset=(start-center)+(carry?*carry:V{});
  if(carry)*carry={};
  if(offset.x*stride.x+offset.y*stride.y>=0)return start;
  const float step=length(stride),distanceLeft=step*(1-fraction);
  const V forward=stride*(1/step),side{-forward.y,forward.x};
  const V radial=normalized(offset+stride*fraction);
  // Measure both components directly. Recovering a tiny cosine from
  // 1 - sin² at a grazing contact magnifies coordinate rounding.
  const float sine=radial.x*side.x+radial.y*side.y;
  const float cosine=std::max(0.f,-radial.x*forward.x-radial.y*forward.y);
  // Stay outside after rounding a world coordinate to float. Ignore tiny
  // lateral noise when walking directly into the centre of a footprint.
  const float r=radius+.00002f;
  if(std::abs(sine)*std::min(1.f,radius)<.0001f)return center-forward*r;
  auto stored=[&](V relative){
   const V end=center+relative;
   if(carry)*carry=relative-(end-center);
   return end;
  };
  const float u=sine/(1+cosine)*std::exp(distanceLeft/radius);
  if(std::abs(u)>=1){
   // Past the tangent point the rest of the stride is unobstructed.
   return stored(side*std::copysign(r,u)+forward*(radius*std::log(std::abs(u))));
  }
  return stored((side*(2*u)+forward*(u*u-1))*(r/(1+u*u)));
 }
};
// Given two legal endpoints, find an obstructed sample between them.
// The envelope covers half a segment plus the slope of the shoreline
// (at most 1.7 per tile). Refine only close to the contour. The extra
// clearance is for skipping safe intervals, never for blocking movement.
template<class Blocked>
inline float interiorContact(V start,V delta,Blocked blocked){
 const float span=length(delta);
 auto search=[&](auto& self,float lo,float hi)->float{
  const float mid=(lo+hi)*.5f;
  const V p=start+delta*mid;
  const float half=(hi-lo)*(.5f*span);
  if(!blocked(p,half*1.7f+.00002f))return 2;
  if(blocked(p,0))return mid;
  if(half<.0005f)return 2;
  const float left=self(self,lo,mid);
  return left<=1?left:self(self,mid,hi);
 };
 return search(search,0.f,1.f);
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
