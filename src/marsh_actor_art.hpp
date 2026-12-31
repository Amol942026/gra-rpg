#pragma once
#include "generated/marsh_roots_motion.hpp"
#include "generated/marsh_keeper_flank.hpp"
#include "marsh_turn_art.hpp"

namespace marsh_art {
struct ActorFrame {
 int species,bearing;
 clips::Clip clip;
 int frame;
 float residual,phase,gaitPhase,gaitWeight;
 ActorFacing travel{};
 bool melee=false;
 int fallSide=1;
 int punchSide=KeeperRightHand,punchArc=0;
 Vector2 punchAim{};
 float stepInPhase=0.f,stepInWeight=0.f;
 bool rootCast=false;
};
inline marsh_roots_motion::CastKey rootsGesture(float phase){
 const auto& keys=marsh_roots_motion::Cast;
 const float frame=std::clamp(phase,0.f,1.f)*(keys.size()-1);
 const auto i=std::min(std::size_t(frame),keys.size()-2);
 const auto a=keys[i],b=keys[i+1];
 const float t=frame-i;
 return {a.weight+(b.weight-a.weight)*t,a.upper+(b.upper-a.upper)*t,a.lower+(b.lower-a.lower)*t,
         a.spread+(b.spread-a.spread)*t,a.lift+(b.lift-a.lift)*t};
}
struct FoliagePose {
 Vector4 motion{},roots{};
 Vector2 view{1.f,0.f}; // texels per screen pixel, forward component of the heading
 Vector2 tips{},axis{1.f,0.f};
 float grassSide=0.f;
 Vector2 covers{};
};

inline melee_data::KeeperKey keeperStrike(float phase){
 const float key=std::clamp(phase,0.f,1.f)*(std::size(melee_data::Keeper)-1);
 const int i=std::min(int(key),int(std::size(melee_data::Keeper))-2);
 const auto a=melee_data::Keeper[i],b=melee_data::Keeper[i+1];
 const float t=key-i;
 return {a.weight+(b.weight-a.weight)*t,a.upper+(b.upper-a.upper)*t,
         a.lower+(b.lower-a.lower)*t,a.lean+(b.lean-a.lean)*t,
         a.spread+(b.spread-a.spread)*t,a.azimuth+(b.azimuth-a.azimuth)*t,
         a.wrist_azimuth+(b.wrist_azimuth-a.wrist_azimuth)*t,
         a.side_clearance+(b.side_clearance-a.side_clearance)*t,a.sweep+(b.sweep-a.sweep)*t,
         a.extension+(b.extension-a.extension)*t,
         a.body_drop+(b.body_drop-a.body_drop)*t};
}
inline float keeperPlayback(float phase){
 const auto& tempo=melee_data::KeeperTempo;
 const float key=phase*(std::size(tempo)-1);
 const int i=std::min(int(key),int(std::size(tempo))-2);
 return tempo[i].source_phase+(tempo[i+1].source_phase-tempo[i].source_phase)*(key-i);
}
inline melee_data::KeeperReturnKey keeperReturn(float phase){
 const auto& keys=melee_data::KeeperReturn;
 const float key=phase*(std::size(keys)-1);
 const int i=std::min(int(key),int(std::size(keys))-2);
 const auto a=keys[i],b=keys[i+1];
 const float t=key-i;
 return {a.weight+(b.weight-a.weight)*t,a.elbow_out+(b.elbow_out-a.elbow_out)*t,
         a.forearm_out+(b.forearm_out-a.forearm_out)*t};
}
inline melee_data::KeeperMantleKey keeperMantle(float phase){
 const auto& keys=melee_data::KeeperMantle;
 const float key=phase*(std::size(keys)-1);
 const int i=std::min(int(key),int(std::size(keys))-2);
 const auto a=keys[i],b=keys[i+1];
 const float t=key-i;
 return {a.expose_sleeve+(b.expose_sleeve-a.expose_sleeve)*t,
         a.brush_moss+(b.brush_moss-a.brush_moss)*t};
}
template<class Key,std::size_t N>
inline const Key* keeperShoulderInterval(const Key (&keys)[N],float phase,float& t){
 const Key* hi=std::lower_bound(keys+1,keys+N-1,phase,[](const Key& k,float p){return k.phase<p;});
 t=std::clamp((phase-hi[-1].phase)/(hi->phase-hi[-1].phase),0.f,1.f);
 return hi-1;
}
inline marsh_keeper_shoulder::StrikeLayerKey keeperStrikeLayer(float phase){
 float t;const auto* k=keeperShoulderInterval(marsh_keeper_shoulder::StrikeLayers,phase,t);
 return {phase,k[0].coveredTo+(k[1].coveredTo-k[0].coveredTo)*t,k[0].elbowGuide+(k[1].elbowGuide-k[0].elbowGuide)*t};
}
namespace toad {
inline constexpr Vector2 BellyCell{70.f,82.f};
inline constexpr float RestingBellyY=3.f;
inline bool articulated(const ActorFrame& pose){
 return pose.species==0&&limbInk.id;
}
}
inline float fallPhase(const Enemy& enemy){
 return enemy.alive?-1.f:enemy.corpseGrounded()?1.f:enemy.deathProgress()/enemy_death::groundContact(enemy.type);
}
inline ActorFrame actorFrame(const Enemy& e,float fall=-1.f){
 const auto& motion=fall>=0&&e.deathMotion.facingInitialized?e.deathMotion:e.animation;
 float yaw=int(motion.direction)*PI/4;
 if(motion.facingInitialized){
  const auto axis=actorFacing(motion.facingAngle);
  yaw=std::atan2(axis.y,axis.x);
 }
 const float coordinate=yaw*(Facings/(2.f*PI));
 const int nearest=int(std::lround(coordinate)),bearing=(nearest+Facings)%Facings;
 const float gait=motion.phase-std::floor(motion.phase);
 float weight=motion.motionInitialized?motion.moveBlend:(motion.moving?1.f:0.f);
 auto clip=clips::Walk;
 float phase=gait;
 if(fall>=0){clip=clips::Death;phase=fall;}
 else if(e.abilityBusy()){
  const auto& spec=e.abilityProfile();
  clip=clips::Attack;
  if(e.abilityAge<spec.windup)phase=.5f*e.abilityAge/spec.windup;
  else if(e.abilityAge<spec.windup+spec.active)phase=.5f+.25f*(e.abilityAge-spec.windup)/spec.active;
  else phase=.75f+.25f*(e.abilityAge-spec.windup-spec.active)/spec.recovery;
 }else if(e.windup>0||e.strike>0){
  clip=clips::Attack;
  phase=e.windup>0?.5f*(1-e.windup/meleeWindup(e.type)):1-.5f*e.strike/meleeRecovery(e.type);
 }
 const bool contact=clip==clips::Attack&&phase>=.44f&&phase<=.59f;
 const bool keeperSwing=e.type==BellKeeper&&clip==clips::Attack&&!e.abilityBusy();
 const bool rootCast=fall<0&&e.abilityBusy()&&e.activeAbility()==EnemyAbility::MarshRoots;
 if(fall<0&&e.flash>0&&!contact&&!keeperSwing&&!rootCast){clip=clips::Hurt;phase=1-e.flash/enemyHitRecovery(e.type);}
 phase=std::clamp(phase,0.f,1.f);
 // The wisp collapses from its last painted walking exposure. Keep that
 // exposure fixed even as the armature takes over the hanging tendrils.
 if(clip!=clips::Walk&&!(e.type==MarshLight&&clip==clips::Death)){
  const float edge=clip==clips::Death?phase:std::min(phase,1.f-phase);
  const float t=std::clamp(edge/.18f,0.f,1.f);
  weight*=1-t*t*(3-2*t);
 }
 const bool melee=clip==clips::Attack&&!e.abilityBusy()&&(e.type==BellKeeper||e.type==MarshLeech);
 if(melee&&e.type==BellKeeper)phase=keeperPlayback(phase);
 int frame=clip==clips::Walk?int(phase*clips::Frames):int(std::lround(phase*(clips::Frames-1)));
 const int side=clip==clips::Death?e.deathScreenSide():0;
 Vector2 aim{};
 if(keeperSwing&&length(e.keeperPunchAim)>.001f){
  const auto ground=screen(e.pos),target=screen(e.pos+e.keeperPunchAim);
  const float scale=enemyInfo(BellKeeper).visualHeight*.92f/turn::RestHeight[3];
  aim={(target.x-ground.x)/scale,(target.y-ground.y-73.f)/scale};
 }
 return {e.type-PeatToad,bearing,clip,std::min(frame,clips::Frames-1),coordinate-nearest,phase,gait,
         std::clamp(weight,0.f,1.f),motion.travelAxis,melee,side?side:(std::cos(yaw)<0.f?-1:1),
         e.keeperPunchSide,e.keeperPunchArc,aim,e.keeperStepPhase,e.keeperStepWeight,rootCast};
}
inline float actorScale(int s){return enemyInfo(PeatToad+s).visualHeight*.92f/turn::RestHeight[s];}
inline int viewIndex(const ActorFrame& pose){
 const int count=int((toad::articulated(pose)?toad::body:paintings[pose.species]).views.size());
 const int index=int(std::lround((pose.bearing+pose.residual)*(count/Facings)));
 return (index+count)%count;
}
inline int walkingIndex(const ActorFrame& pose){
 const bool wispFall=pose.species==MarshLight-PeatToad&&pose.clip==clips::Death;
 if(meshGait(pose.species)||(pose.clip!=clips::Walk&&!wispFall)||pose.gaitWeight<.025f||
    walkingPaintings[pose.species].views.empty())return -1;
 // Settle towards the nearest neutral step as movement fades.
 const float gait=pose.gaitPhase-std::round(pose.gaitPhase);
 const int step=(int(std::lround(gait*pose.gaitWeight*WalkFrames))+WalkFrames)%WalkFrames;
 return pose.bearing*WalkFrames+step;
}
inline Vector2 leechOffset(const Enemy& enemy,const ActorFrame& pose){
 if(pose.species!=leech::Species||!leech::ready())return {};
 return {enemy.crawlGrip.offset.x*pose.gaitWeight,enemy.crawlGrip.offset.y*pose.gaitWeight};
}
inline const Painting& viewPainting(const ActorFrame& pose){
 if(toad::articulated(pose))return toad::body;
 return walkingIndex(pose)>=0?walkingPaintings[pose.species]:paintings[pose.species];
}
inline const ViewRect& viewRect(const ActorFrame& pose){
 const int walk=walkingIndex(pose);
 return viewPainting(pose).views[walk>=0?walk:viewIndex(pose)];
}
inline void bindBell(Vector4 bell,Vector3 view,Vector4 cloak,Vector4 cellOrigin){
 const auto layout=bellLayout();
 const int frames[]={layout.columns,layout.rows,layout.facings,layout.openings};
 SetShaderValue(bodyInk,inkBellPose,&bell,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkBellView,&view,SHADER_UNIFORM_VEC3);
 SetShaderValue(bodyInk,inkBellCloak,&cloak,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkBellCellOrigin,&cellOrigin,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkBellLayout,frames,SHADER_UNIFORM_IVEC4);
 SetShaderValueTexture(bodyInk,inkBell,bellPaint.texture);
}
inline float mantleWidth(const ActorFrame& pose){
 const float turn=(pose.bearing+pose.residual)/Facings;
 return field_motion::sample(field_motion::keeperWidth,turn-std::floor(turn));
}
// The rear fringe has its own outline. Both sides use the same contact
// track so a change of depth order cannot move the fabric on the torso.
inline Vector3 mantleTurn(float forward){
 constexpr auto& keys=marsh_keeper_stride::Turn;
 const float at=std::min(std::abs(forward),1.f)*(keys.size()-1);
 const int i=std::min(int(at),int(keys.size())-2);
 return {forward<0.f?Lerp(keys[i].rear,keys[i+1].rear,at-i):0.f,
         Lerp(keys[i].fold,keys[i+1].fold,at-i),
         Lerp(keys[i].contact,keys[i+1].contact,at-i)};
}
// A coat drawn in one piece and the two depth passes of a split coat
// must read precisely the same pigment at each stitch.
inline void bindBark(const ActorFrame& pose,int mode){
 Vector4 frame{};
 if(mode==0&&pose.species==BellKeeper-PeatToad&&barkStrip.id){
  const auto& rect=viewRect(pose);
  const float rigid=pose.clip==clips::Death?1-marsh_leech::ease(pose.phase/.48f):1.f;
  frame={float(rect.x)-rect.left+turn::AnchorX[3],float(rect.y)-rect.top,
         (pose.bearing+pose.residual)/Facings,1+rigid*(mantleWidth(pose)-1)};
  SetShaderValueTexture(bodyInk,inkBark,barkStrip);
 }
 SetShaderValue(bodyInk,inkBarkFrame,&frame,SHADER_UNIFORM_VEC4);
}
inline void beginInk(const ActorFrame& pose,int mode,Vector4 bell,Vector3 bellView,Vector4 cloak,
                     int mantlePass=0,Vector4 mantleSockets={},FoliagePose foliage={}){
 const auto& rect=viewRect(pose);
 const auto& texture=viewPainting(pose).pages[rect.page].texture;
 const Vector4 limits{(rect.x+.5f)/texture.width,(rect.y+.5f)/texture.height,
                      (rect.x+rect.w-.5f)/texture.width,(rect.y+rect.h-.5f)/texture.height};
 if(pose.species!=3&&plainInk.begin(mode,limits))return;
 BeginShaderMode(bodyInk);
 SetShaderValue(bodyInk,inkLimits,&limits,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkMode,&mode,SHADER_UNIFORM_INT);
 SetShaderValue(bodyInk,inkMantlePass,&mantlePass,SHADER_UNIFORM_INT);
 bindBark(pose,mode);
 const float noSleeve=0.f;
 const Vector4 noGrassSource{};
 SetShaderValue(bodyInk,inkGrassSource,&noGrassSource,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkClothMotion,&noSleeve,SHADER_UNIFORM_FLOAT);
 SetShaderValue(bodyInk,inkFoliage,&foliage.motion,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkGrassSide,&foliage.grassSide,SHADER_UNIFORM_FLOAT);
 SetShaderValue(bodyInk,inkGrassCovers,&foliage.covers,SHADER_UNIFORM_VEC2);
 if(foliage.grassSide!=0.f||foliage.covers.x>0.f||foliage.covers.y>0.f)
  SetShaderValueTexture(bodyInk,inkGrassPaint,keeper::shoulderGrass);
 if(foliage.motion.w>0.f){
  SetShaderValue(bodyInk,inkLeafTips,&foliage.tips,SHADER_UNIFORM_VEC2);
  SetShaderValue(bodyInk,inkLeafAxis,&foliage.axis,SHADER_UNIFORM_VEC2);
  SetShaderValue(bodyInk,inkFoliageRoots,&foliage.roots,SHADER_UNIFORM_VEC4);
  SetShaderValue(bodyInk,inkFoliageView,&foliage.view,SHADER_UNIFORM_VEC2);
 }
 if(mantlePass!=0){
  const Vector4 yoke{0.f,0.f,0.f,pose.clip==clips::Walk?foliage.covers.x:0.f};
  SetShaderValue(bodyInk,inkWalkYoke,&yoke,SHADER_UNIFORM_VEC4);
  const Vector3 turn=yoke.w>0.f?mantleTurn(foliage.view.y):Vector3{};
  SetShaderValue(bodyInk,inkWalkMantle,&turn,SHADER_UNIFORM_VEC3);
  const float x=float(rect.x)-rect.left,y=float(rect.y)-rect.top;
  const Vector4 texels{mantleSockets.x+x,mantleSockets.y+y,mantleSockets.z+x,mantleSockets.w+y};
  SetShaderValue(bodyInk,inkMantleSockets,&texels,SHADER_UNIFORM_VEC4);
 }
 const Vector4 hiddenLimb{};
 SetShaderValue(bodyInk,inkLimbReveal,&hiddenLimb,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkSkinSocket,&hiddenLimb,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkArmLeaves,&hiddenLimb,SHADER_UNIFORM_VEC4);
 if(mantlePass!=0){
  const int count=int(paintings[3].views.size());
  const float facing=keeper::skin.id&&count?float(((viewIndex(pose)*keeper::PartViews+count/2)/count)%keeper::PartViews):-1.f;
  SetShaderValue(bodyInk,inkMossFacing,&facing,SHADER_UNIFORM_FLOAT);
  if(facing>=0)SetShaderValueTexture(bodyInk,inkMossStencil,keeper::skin);
 }
 const float noVolume=0.f;
 SetShaderValue(bodyInk,inkSleeveVolume,&noVolume,SHADER_UNIFORM_FLOAT);
 SetShaderValue(bodyInk,inkGripBlend,&noVolume,SHADER_UNIFORM_FLOAT);
 if(bell.w>0.f){
  const Vector4 cellOrigin{float(rect.x)-rect.left+turn::AnchorX[pose.species],float(rect.y)-rect.top,0.f,0.f};
  bindBell(bell,bellView,cloak,cellOrigin);
 }else SetShaderValue(bodyInk,inkBellPose,&bell,SHADER_UNIFORM_VEC4);
}
inline void beginPartInk(int mode,Vector4 reveal={},Vector4 plane={},float sleeveAbove=0.f){
 const Vector4 limits{0,0,1,1};
 BeginShaderMode(bodyInk);
 SetShaderValue(bodyInk,inkLimits,&limits,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkMode,&mode,SHADER_UNIFORM_INT);
 const int noMantle=0;
 SetShaderValue(bodyInk,inkMantlePass,&noMantle,SHADER_UNIFORM_INT);
 const Vector4 noBark{};SetShaderValue(bodyInk,inkBarkFrame,&noBark,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkClothMotion,&sleeveAbove,SHADER_UNIFORM_FLOAT);
 const Vector4 noBell{};
 SetShaderValue(bodyInk,inkGrassSource,&noBell,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkArmLeaves,&noBell,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkSkinSocket,&noBell,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkBellPose,&noBell,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkFoliage,&noBell,SHADER_UNIFORM_VEC4);
 const float noVolume=0.f;
 SetShaderValue(bodyInk,inkSleeveVolume,&noVolume,SHADER_UNIFORM_FLOAT);
 SetShaderValue(bodyInk,inkGripBlend,&noVolume,SHADER_UNIFORM_FLOAT);
 SetShaderValue(bodyInk,inkLimbReveal,&reveal,SHADER_UNIFORM_VEC4);
 if(reveal.x!=0.f&&reveal.y<=0.f)SetShaderValue(bodyInk,inkLimbPlane,&plane,SHADER_UNIFORM_VEC4);
}
struct Sample {int a,b;float t;};
inline Sample sampleAt(clips::Clip clip,float phase){
 const bool cycle=clip==clips::Walk;
 const float f=phase*(cycle?clips::Frames:clips::Frames-1);
 const int a=std::min(int(f),clips::Frames-1),b=cycle?(a+1)%clips::Frames:std::min(a+1,clips::Frames-1);
 return {int(clip)*clips::Frames+a,int(clip)*clips::Frames+b,f-a};
}
namespace keeper {
struct LegJoints {Vector2 ankle,knee;};
}
struct Surface {
 std::array<Vector2,Vertices> vertex;
 std::array<clips::Foot,2> feet;
 Vector2 light;
 Rectangle bounds;
 std::array<keeper::LegJoints,2> planted;
 Vector2 toadBelly;
 float toadPlanted;
 // Registration of the painted cell is separate from movement of the rig.
 float paintWidth=1;
 float toPaint(float x)const{
  return paintWidth==1?x:turn::AnchorX[3]+(x-turn::AnchorX[3])/paintWidth;
 }
 float fromPaint(float x)const{
  return paintWidth==1?x:turn::AnchorX[3]+(x-turn::AnchorX[3])*paintWidth;
 }
};
namespace keeper {
inline Vector2 pointOnBody(const Surface& mesh,Vector2 cell,int species);
inline Vector2 sleeveSocket(const ActorFrame& pose,int side,float across);
inline Vector2 rotate(Vector2 v,float angle);
inline LegJoints legJoints(const Surface& mesh,int side,float across,float forward){
 const Vector2 ankle{102.f+12.f*across+side*21.f*forward,144.f-4.8f*side*across};
 return {pointOnBody(mesh,ankle,3),pointOnBody(mesh,{ankle.x,ankle.y-26.f},3)};
}
}
inline float interpolate(float a,float b,float t){return a+(b-a)*t;}
inline void settleWisp(Surface& mesh,const ActorFrame& p){
 const auto tracks=fall::sample(fall::Wisp,p.phase);
 const float root=mesh.light.y+17.f,center=mesh.light.x;
 const float toeCenter=.5f*(mesh.feet[0].x+mesh.feet[1].x);
 const float sink=tracks[0]*std::max(0.f,-root-8.f);
 const float outward=std::sin(tracks[1]),down=std::cos(tracks[1]);
 const auto posePaint=[&](Vector2 v){
  // Keep the lamp rigid. The tendrils on the struck side tuck in a
  // little as the opposite side fans out towards the ground.
  const float length=std::max(0.f,v.y-root);
  const float bend=length*length/(length+5.f);
  const float axis=interpolate(center,toeCenter,std::clamp(length/std::max(-root,1.f),0.f,1.f));
  const float side=v.x-axis,fan=side/(std::abs(side)+6.f);
  const float sweep=outward*bend;
  return Vector2{v.x+tracks[2]*p.fallSide+sweep*(1.23f*fan+.13f*p.fallSide),
                 v.y+sink-(1.f-down-.05f*outward*(1.f+p.fallSide*fan))*bend};
 };
 for(auto& v:mesh.vertex)v=posePaint(v);
 mesh.light=posePaint(mesh.light);
 for(auto& foot:mesh.feet){
  const auto at=posePaint({foot.x,foot.y});
  foot.x=at.x;foot.y=at.y;
 }
}
inline void updateSurfaceBounds(Surface& mesh){
 Vector2 low{1e6f,1e6f},high{-1e6f,-1e6f};
 for(const auto& v:mesh.vertex){
  low.x=std::min(low.x,v.x);low.y=std::min(low.y,v.y);
  high.x=std::max(high.x,v.x);high.y=std::max(high.y,v.y);
 }
 mesh.bounds={low.x,low.y,high.x-low.x,high.y-low.y};
 if(mesh.feet[0].x>mesh.feet[1].x)std::swap(mesh.feet[0],mesh.feet[1]);
}
inline Surface buildSurface(const ActorFrame& p){
 Surface mesh{};
 const int s=p.species,w=turn::CellW[s],h=turn::CellH[s];
 const auto& rig=rigs[s];
 const int walk=walkingIndex(p);
 if(walk>=0){
  const auto& marks=walkingMarks[s][walk];
  mesh.light={marks.light[0]/16.f,marks.light[1]/16.f};
  for(int i=0;i<2;i++){
   const auto& f=marks.foot[i];
   mesh.feet[i]={f[0]/16.f,f[1]/16.f,f[2]/16.f};
  }
  mesh.bounds={-float(turn::AnchorX[s]+WalkMargin),-float(turn::AnchorY[s]+WalkMargin),
               float(w+2*WalkMargin),float(h+2*WalkMargin)};
  for(int row=0;row<Side;row++)for(int col=0;col<Side;col++)
   mesh.vertex[row*Side+col]={mesh.bounds.x+col*mesh.bounds.width/Divisions,
                             mesh.bounds.y+row*mesh.bounds.height/Divisions};
  if(p.clip==clips::Death){settleWisp(mesh,p);updateSurfaceBounds(mesh);}
  return mesh;
 }
 const int near=p.bearing,far=(near+(p.residual>=0?1:-1)+Facings)%Facings;
 // The keeper's fall chooses one side at contact. Its locked heading cannot
 // interpolate between the left and right falls in the two axial views.
 const float yawMix=s==3&&p.clip==clips::Death?0.f:std::abs(p.residual);
 const bool punch=p.melee&&s==3;
 const bool toadFall=p.clip==clips::Death&&toad::articulated(p);
 const bool wispFall=p.clip==clips::Death&&s==MarshLight-PeatToad;
 const bool keeperFall=p.clip==clips::Death&&s==BellKeeper-PeatToad;
 const auto keeperKeys=keeperFall?fall::sample(fall::Keeper,p.phase):std::array<float,6>{};
 const float shapePhase=keeperFall?keeperKeys[0]:(punch||p.rootCast||toadFall||wispFall?0.f:p.phase);
 const auto gait=sampleAt(clips::Walk,p.gaitPhase),action=sampleAt(p.clip,shapePhase);
 // An action begins and ends on its neutral key. Carry the underlying stride
 // through those boundaries, and use the same weights for the feet and lamp.
 std::array<int,5> keys{};
 std::array<float,5> weights{};
 int count=0;
 auto add=[&](int key,float weight){
  if(std::abs(weight)<.000001f)return;
  for(int i=0;i<count;i++)if(keys[i]==key){weights[i]+=weight;return;}
  keys[count]=key;weights[count++]=weight;
 };
 // The connected gait has a separate neutral stance, at the first attack key.
 const int neutral=meshGait(s)?clips::Frames:0;
 if(p.clip==clips::Walk)add(neutral,meshGait(s)?1-p.gaitWeight:1.f);
 else {add(action.a,1-action.t);add(action.b,action.t);add(neutral,-p.gaitWeight);}
 if(meshGait(s)||p.clip!=clips::Walk){
  add(gait.a,(1-gait.t)*p.gaitWeight);add(gait.b,gait.t*p.gaitWeight);
 }
 // Interpolate physical joint positions separately from the registered pigment.
 for(int i=0;i<count;i++){
  const auto* a=&rig.offsets[(near*Poses+keys[i])*Vertices];
  const auto* b=&rig.offsets[(far*Poses+keys[i])*Vertices];
  const float wa=(1-yawMix)*weights[i]/16.f,wb=yawMix*weights[i]/16.f;
  // The keeper's stride drives a single pivot below. Retain the contact
  // markers, but don't add the quantised, view-specific walk a second time.
  if(s!=BellKeeper-PeatToad||keys[i]>=clips::Frames)for(int j=0;j<Vertices;j++){
   auto& v=mesh.vertex[j];
   v.x+=a[j].x*wa+b[j].x*wb;v.y+=a[j].y*wa+b[j].y*wb;
  }
  const auto& ma=rig.marks[near*Poses+keys[i]];
  const auto& mb=rig.marks[far*Poses+keys[i]];
  mesh.light.x+=ma.light[0]*wa+mb.light[0]*wb;mesh.light.y+=ma.light[1]*wa+mb.light[1]*wb;
  for(int j=0;j<2;j++){
   auto& f=mesh.feet[j];
   f.x+=ma.foot[j][0]*wa+mb.foot[j][0]*wb;f.y+=ma.foot[j][1]*wa+mb.foot[j][1]*wb;
   f.rx+=ma.foot[j][2]*wa+mb.foot[j][2]*wb;
  }
 }
 for(int row=0;row<Side;row++)for(int col=0;col<Side;col++){
  auto& v=mesh.vertex[row*Side+col];
  v.x+=float(col*w)/Divisions-turn::AnchorX[s];
  v.y+=float(row*h)/Divisions-turn::AnchorY[s];
 }
 if(s==BellKeeper-PeatToad){
  // The painted mantle changes breadth with the source viewing angle.
  // Normalise its measured silhouette, then carry the whole trunk by one
  // translation and rotation. The bell, sleeves and legs use this same surface.
  const float width=mantleWidth(p);
  constexpr int mid=Divisions/2;
  auto pivot=mesh.vertex[mid*Side+mid];
  const auto top=mesh.vertex[(mid-3)*Side+mid],bottom=mesh.vertex[(mid+3)*Side+mid];
  float roll=std::atan2(top.x-bottom.x,bottom.y-top.y);
  if(p.gaitWeight>0.f){
   // Project the same cyclic weight transfer at the exact heading, including
   // the last steps blending into an action. No angle-specific scaling.
   const auto& cycle=marsh_keeper_stride::Stride;
   const float frame=(p.gaitPhase-std::floor(p.gaitPhase))*(cycle.size()-1);
   const int i=std::min(int(frame),int(cycle.size())-2);
   auto sample=[&](float marsh_keeper_stride::Key::*field){
    return Lerp(cycle[i].*field,cycle[i+1].*field,frame-i)*p.gaitWeight;
   };
   using Key=marsh_keeper_stride::Key;
   const float yaw=(p.bearing+p.residual)*(2.f*PI/Facings),side=std::sin(yaw);
   pivot.x+=sample(&Key::shift)*side;
   pivot.y+=sample(&Key::bob)+sample(&Key::depth)*std::cos(yaw);
   roll+=sample(&Key::roll)*side;
  }
  const float c=std::cos(roll),sn=std::sin(roll);
  const float rigid=keeperFall?1-marsh_leech::ease(p.phase/.48f):1.f;
  mesh.paintWidth=1.f+rigid*(width-1.f);
  for(int row=0;row<Side;++row)for(int col=0;col<Side;++col){
   auto& v=mesh.vertex[row*Side+col];
   const float x=(col-mid)*float(w)/Divisions,y=(row-mid)*float(h)/Divisions;
   v.x+=rigid*(pivot.x+c*x-sn*y-v.x);
   v.y+=rigid*(pivot.y+sn*x+c*y-v.y);
  }
 }
 if(punch){
  const auto& [bendSpan,depthScale,axialCrouch]=melee_data::KeeperStrikeTorsoLean;
  const auto strike=keeperStrike(p.phase);
  const float yaw=(p.bearing+p.residual)*(2.f*PI/Facings);
  const float across=std::cos(yaw),forward=std::sin(yaw);
  const auto socket=keeper::sleeveSocket(p,p.punchSide,across);
  const auto shoulder=keeper::pointOnBody(mesh,socket,s);
  const float load=marsh_leech::ease((1.f-socket.y/h)/.67f);
  const float drop=strike.body_drop*load*(1.f-axialCrouch*forward*forward);
  const Vector2 travel{across*strike.lean*load,
                       (depthScale*forward*strike.lean+drop)*load};
  const float radius=std::hypot(bendSpan,travel.x);
  const float sine=travel.x/radius,cosine=bendSpan/radius;
  // The feet keep their own supports while the complete coat rotates rigidly.
  for(int side:{-1,1})mesh.planted[(side+1)/2]=keeper::legJoints(mesh,side,across,forward);
  for(auto& v:mesh.vertex){
   const float x=v.x-shoulder.x,y=v.y-shoulder.y;
   v.x+=travel.x+(cosine-1.f)*x-sine*y;
   v.y+=travel.y+sine*x+(cosine-1.f)*y;
  }
 }else if(p.rootCast){
  const float yaw=(p.bearing+p.residual)*(2.f*PI/Facings);
  for(int side:{-1,1})mesh.planted[(side+1)/2]=keeper::legJoints(mesh,side,std::cos(yaw),std::sin(yaw));
  const float lift=rootsGesture(p.phase).lift;
  for(auto& v:mesh.vertex)v.y-=lift;
  mesh.light.y-=lift;
 }else if(toadFall){
  const auto keys=fall::sample(fall::Toad,p.phase);
  const float roll=p.fallSide*keys[1];
  const auto posePaint=[&](Vector2 v){
   const auto body=keeper::rotate({v.x,v.y+31.f},roll);
   return Vector2{body.x+12.f*roll,body.y-31.f+keys[0]};
  };
  // The underside uses a point on the opaque chest shared by every heading.
  // Apply the landing correction to the whole torso before posing the legs.
  mesh.toadBelly=posePaint(keeper::pointOnBody(mesh,toad::BellyCell,s));
  mesh.toadPlanted=keys[3];
  const float settle=(toad::RestingBellyY-mesh.toadBelly.y)*mesh.toadPlanted;
  mesh.toadBelly.y+=settle;
  for(auto& v:mesh.vertex){v=posePaint(v);v.y+=settle;}
  mesh.light=posePaint(mesh.light);mesh.light.y+=settle;
  for(auto& foot:mesh.feet){
   const auto at=posePaint({foot.x,foot.y});
   foot.x=at.x;foot.y=at.y+settle;
  }
 }else if(wispFall){
  settleWisp(mesh,p);
 }else if(keeperFall){
  const float yaw=(p.bearing+p.residual)*(2.f*PI/Facings);
  const float across=std::cos(yaw),forward=std::sin(yaw);
  // The supported ankles keep their locations as the weight drops into the knees.
  for(int side:{-1,1})mesh.planted[(side+1)/2]=keeper::legJoints(mesh,side,across,forward);
  for(auto& v:mesh.vertex)v.y+=keeperKeys[1];
  mesh.light.y+=keeperKeys[1];
 }
 updateSurfaceBounds(mesh);
 return mesh;
}
inline const Surface& surface(const ActorFrame& p){
 struct Entry { ActorFrame key{};Surface mesh{};unsigned revision=0; };
 // Last poses are shared by shadow, body, outline and pointer probes.
 static std::array<Entry,48> entries{};
 static unsigned next=0;
 auto same=[&](const Entry& e){
  const auto& k=e.key;
  return e.revision==rigRevision&&k.species==p.species&&k.bearing==p.bearing&&k.clip==p.clip&&
         k.residual==p.residual&&k.phase==p.phase&&k.gaitPhase==p.gaitPhase&&k.gaitWeight==p.gaitWeight&&
         k.melee==p.melee&&k.rootCast==p.rootCast&&k.fallSide==p.fallSide&&k.punchSide==p.punchSide;
 };
 if(next&&same(entries[(next-1)%entries.size()]))return entries[(next-1)%entries.size()].mesh;
 for(const auto& e:entries)if(same(e))return e.mesh;
 auto& e=entries[(next++)%entries.size()];
 e={p,buildSurface(p),rigRevision};return e.mesh;
}
namespace keeper {
inline constexpr auto& RimColumns=marsh_keeper_shoulder::MossColumns;
static_assert(RimColumns.size()==17&&RimColumns.front()==-32.f&&RimColumns.back()==32.f);
using MossRim=std::array<float,RimColumns.size()>;

struct Sleeve {
 Vector2 shoulder,elbow,cuff;
 float upperAngle,lowerAngle,width,depth;
 int side,view;
 float upperScale=1.f,lowerScale=1.f;
 float mossPressure=0.f;
 float grip=0.f,tipPressure=0.f,outward=0.f;
 Vector2 coatAxis{1.f,0.f};
 bool striking=false;
 bool continuousSkin=false;
 bool walkingHem=false;
 bool castingHem=false;
 float coveredTo=78.f;
 float canopyLift=0.f,canopyCover=0.f,brushReach=0.f,brushSettle=0.f;
 float coverBlend=0.f;
 float castSeat=0.f;
 MossRim castRim{};
 float viewOffset=0.f;
 Vector4 walkYoke{};
 Vector3 walkMantle{};
 Vector3 tuftLift{};
 float handoff=1.f;
};
inline void poseCastHem(Sleeve& arm,float phase,Vector2 rest,Vector2 heading);

inline float barkKey(float phase,float BarkMotion::*channel){
 const float f=std::clamp(phase,0.f,1.f)*(barkMotion.size()-1);
 const auto i=std::min(std::size_t(f),barkMotion.size()-2);
 return interpolate(barkMotion[i].*channel,barkMotion[i+1].*channel,f-i);
}

inline Vector2 rotate(Vector2 v,float angle){
 const float c=std::cos(angle),s=std::sin(angle);
 return {v.x*c-v.y*s,v.x*s+v.y*c};
}

// The shoulder follows the same triangles as the painted torso.
inline Vector2 pointOnBody(const Surface& mesh,Vector2 cell,int species=3){
 const float x=mesh.fromPaint(cell.x)*Divisions/turn::CellW[species],y=cell.y*Divisions/turn::CellH[species];
 const int col=int(x),row=int(y),i=row*Side+col;
 const float u=x-col,v=y-row;
 const auto a=mesh.vertex[i],c=mesh.vertex[i+Side+1];
 const auto b=mesh.vertex[i+(v>=u?Side:1)];
 const float wa=1-std::max(u,v),wb=std::abs(u-v),wc=std::min(u,v);
 return {a.x*wa+b.x*wb+c.x*wc,a.y*wa+b.y*wb+c.y*wc};
}

struct BellPose {
 Vector2 socket,anchor;
 Vector4 cloak;
 float angle,opening,heading,fromFront,sight;
};
inline constexpr float BellRestPitch=marsh_keeper_shoulder::BellRestPitch;

// These three anchors follow one periodic motion, including the hidden half.
// Only a collapsing body needs the sockets baked into the falling pose.
inline Vector2 mantleMount(const ActorFrame& pose,int side,Vector2 rest){
 const float heading=(pose.bearing+pose.residual)/Facings;
 const auto& keys=marsh_keeper_turn::Mounts;
 const float frame=(heading-std::floor(heading))*(keys.size()-1);
 const int i=std::min(int(frame),int(keys.size())-2);
 const auto sample=[&](const marsh_keeper_turn::Key& k){
  if(side<0)return Vector2{k.rightX,k.rightY};
  if(side>0)return Vector2{k.leftX,k.leftY};
  return Vector2{k.bellX,k.bellY};
 };
 const Vector2 mount=Vector2Lerp(sample(keys[i]),sample(keys[i+1]),frame-i);
 const float upright=pose.clip==clips::Death?1-marsh_leech::ease(pose.phase/.48f):1.f;
 return {Lerp(rest.x,turn::AnchorX[3]+mount.x/mantleWidth(pose),upright),Lerp(rest.y,mount.y,upright)};
}

inline float bellLift(const ActorFrame& pose){
 return pose.clip==clips::Attack&&!pose.melee&&!pose.rootCast?
        marsh_leech::ease(std::min(pose.phase,1.f-pose.phase)/.24f):0.f;
}

inline bell_fit::Guide bellGuide(const ActorFrame& pose){
 const int next=(pose.bearing+(pose.residual>=0.f?1:-1)+Facings)%Facings;
 const auto& a=bell_fit::Guides[pose.bearing];
 const auto& b=bell_fit::Guides[next];
 const float t=std::abs(pose.residual);
 const Vector2 original{interpolate(a.x,b.x,t),interpolate(a.y,b.y,t)};
 auto hook=mantleMount(pose,0,original);
 // The back of the hood narrows above the shoulders. As the bell goes
 // behind it, seat the suspension under that fold instead of letting
 // the metal poke through the top. The visible pin stays on the arc.
 const float facing=std::sin(2*PI*(pose.bearing+pose.residual)/Facings);
 // When tolling, the lifted rim reaches the rear fold slightly earlier.
 const float upright=pose.clip==clips::Death?1-marsh_leech::ease(pose.phase/.48f):1.f;
 const float fold=upright*marsh_leech::ease((-facing-.18f+.09f*bellLift(pose))/.86f);
 hook.x=Lerp(hook.x,turn::AnchorX[3],.38f*fold);
 hook.y+=4.f*fold;
 // Preserve the painted overlap of the bell rim relative to its new hook.
 const float side=std::copysign(1.f,std::cos(2*PI*(pose.bearing+pose.residual)/Facings));
 const float shift=side*(hook.x-original.x);
 return {hook.x,hook.y,{interpolate(a.edge[0],b.edge[0],t)+shift,
                        interpolate(a.edge[1],b.edge[1],t)+shift,
                        interpolate(a.edge[2],b.edge[2],t)+shift}};
}

inline Vector2 bellTilt(clips::Clip clip,float phase){
 const bool walking=clip==clips::Walk;
 const auto& track=bellMotion[int(clip)];
 const float frame=phase*(walking?BellSamples:BellSamples-1);
 const int a=int(frame)%BellSamples,b=walking?(a+1)%BellSamples:std::min(a+1,BellSamples-1);
 const float step=frame-std::floor(frame);
 return {interpolate(track[a].x,track[b].x,step),interpolate(track[a].y,track[b].y,step)};
}
struct BellProjection {float angle,heading,sight,nearward;};

inline BellProjection projectBell(float across,float forward,float side,float pitch){
 const float sinSide=std::sin(side),cosSide=std::cos(side);
 const float sinPitch=std::sin(pitch),cosPitch=std::cos(pitch);
 const float cosElevation=std::sqrt(1.f-ActorGroundSquash*ActorGroundSquash);
 const float along=sinPitch,lateral=sinSide*cosPitch,down=cosSide*cosPitch;
 const float right=across*along+forward*lateral;
 const float nearward=forward*along-across*lateral;
 const float length=cosElevation*down+ActorGroundSquash*nearward;
 const float sight=cosElevation*nearward-ActorGroundSquash*down;
 // Resolve the camera into the tilted bell's front and side axes. The atlas
 // uses this same view for the oval lip, the eye, and the painted relief.
 const float face=cosElevation*(forward*cosPitch+across*sinSide*sinPitch)+ActorGroundSquash*cosSide*sinPitch;
 const float flank=cosElevation*across*cosSide-ActorGroundSquash*sinSide;
 return {std::atan2(-right,length),std::atan2(face,flank)/(2.f*PI),sight,nearward};
}

inline BellPose bellPose(const ActorFrame& pose,const Surface& mesh){
 const float bodyHeading=(pose.bearing+pose.residual)/Facings;
 const float yaw=bodyHeading*(2.f*PI);
 const float forward=std::sin(yaw),across=std::cos(yaw);
 const float fromFront=360.f*std::abs(std::remainder(bodyHeading-.25f,1.f));
 // Register the hanger on the collar notch in each of the painted torso views.
 const auto guide=bellGuide(pose);
 const Vector2 socket{guide.x,guide.y};
 const auto anchor=pointOnBody(mesh,socket);
 const auto below=pointOnBody(mesh,{socket.x,socket.y+14.f});
 const float bodyAngle=std::atan2(anchor.x-below.x,below.y-anchor.y);
 const auto gait=bellTilt(clips::Walk,pose.gaitPhase);
 const float swing=pose.clip==clips::Death?fall::sample(fall::Keeper,pose.phase)[5]:0.f;
 const auto action=pose.rootCast?Vector2{0.f,.016f*rootsGesture(pose.phase).lift}:
                   pose.melee?Vector2{-.006f*keeperStrike(pose.phase).lean,.011f*keeperStrike(pose.phase).lean}:
                   pose.clip==clips::Attack||pose.clip==clips::Hurt?bellTilt(pose.clip,pose.phase):
                   Vector2{-.30f*across*swing,swing};
 const float weight=pose.clip==clips::Death?0.f:pose.gaitWeight;
 // Settle the lift within the raised mantle before projecting the far view.
 const float castReach=1.f-marsh_leech::ease((fromFront-73.f)/75.f)*bellLift(pose);
 const auto projection=projectBell(across,forward,gait.x*weight+action.x*castReach,
                                  BellRestPitch+gait.y*weight+action.y*castReach);
 // The metal has a fixed physical diameter. Register the three occlusion
 // guides relative to its hanger in the same units, even in a profile view.
 const float side=std::copysign(1.f,across),origin=side*(socket.x-turn::AnchorX[3]);
 // As the forward folds come round the side, the inner edge of the cloak
 // meets the rim about two pixels earlier. Taper to zero beyond profile.
 const float overlap=2.f*marsh_leech::ease((fromFront-45.f)/23.f)*marsh_leech::ease((110.f-fromFront)/42.f);
 const auto edge=[&](float x){return origin+(x-origin+overlap)/mesh.paintWidth;};
 const Vector4 cloak{edge(guide.edge[0]),edge(guide.edge[1]),edge(guide.edge[2]),side};
 const float view=turnedBell()?(projection.sight-BellSightMin)/(BellSightMax-BellSightMin):
                               .53f+.12f*forward+.70f*projection.nearward;
 return {socket,anchor,cloak,bodyAngle+projection.angle,std::clamp(view,0.f,1.f),projection.heading,fromFront,projection.sight};
}

inline float bellInFront(const BellPose& bell,Vector2 cell){
 const auto& rows=bell_fit::Rows;
 const float t=std::clamp((cell.y-rows[0])/(rows[1]-rows[0]),0.f,1.f);
 const float u=std::clamp((cell.y-rows[1])/(rows[2]-rows[1]),0.f,1.f);
 const float edge=interpolate(bell.cloak.x,bell.cloak.y,t)+(bell.cloak.z-bell.cloak.y)*u;
 return marsh_leech::ease(bell.cloak.w*(cell.x-turn::AnchorX[3])-edge+.5f);
}

inline float bellAlpha(const BellPose& bell,Vector2 point){
 if(!bellPaint.texture.id)return 0.f;
 const Vector2 delta{point.x-bell.anchor.x,point.y-bell.anchor.y};
 const auto local=rotate(delta,-bell.angle);
 const Vector2 uv{(local.x+18.f)/36.f,(local.y+6.f)/42.f};
 if(uv.x<0.f||uv.x>=1.f||uv.y<0.f||uv.y>=1.f)return 0.f;
 const auto& texture=bellPaint.texture;
 const auto layout=bellLayout();
 if(!layout.columns)return 0.f;
 const int width=texture.width/layout.columns,height=texture.height/layout.rows;
 const float x=std::clamp(uv.x*width-.5f,0.f,float(width-1));
 const float y=std::clamp(uv.y*height-.5f,0.f,float(height-1));
 const int ix=int(x),iy=int(y),jx=std::min(ix+1,width-1),jy=std::min(iy+1,height-1);
 const auto alpha=[&](int tile){
  const int left=(tile%layout.columns)*width,top=(tile/layout.columns)*height;
  const auto at=[&](int px,int py){return bellPaint.alpha.at(left+px,top+py);};
  return interpolate(interpolate(at(ix,iy),at(jx,iy),x-ix),interpolate(at(ix,jy),at(jx,jy),x-ix),y-iy)/255.f;
 };
 const int lifts=layout.openings;
 const float lift=bell.opening*(lifts-1);
 const int low=int(lift),high=std::min(low+1,lifts-1);
 const auto opening=[&](int heading){return interpolate(alpha(heading*lifts+low),alpha(heading*lifts+high),lift-low);};
 if(layout.facings==1)return opening(0);
 const float heading=(bell.heading-std::floor(bell.heading))*layout.facings;
 const int first=int(heading)%layout.facings;
 return interpolate(opening(first),opening((first+1)%layout.facings),heading-std::floor(heading));
}

inline Vector2 shoulderSocket(const ActorFrame& pose,int side){
 if(!hasSockets){
  const float yaw=(pose.bearing+pose.residual)*(2*PI/Facings);
  return {102+3*std::cos(yaw)+side*24*std::sin(yaw),56-5*side*std::cos(yaw)};
 }
 const float index=(pose.bearing+pose.residual)*(float(ViewCount)/Facings);
 const int first=int(std::floor(index)),a=(first+ViewCount)%ViewCount,b=(a+1)%ViewCount;
 const auto left=sockets[a][side>0],right=sockets[b][side>0];
 const float t=index-first;
 return {interpolate(left.x,right.x,t),interpolate(left.y,right.y,t)};
}

struct StrikeGuide {
 float side,weight;
};

inline float strikeSide(float across,float sideways){
 // In profile the elbow goes forward of the chest. Once both shoulders are
 // visible it rises on the right flank rather than passing the free hand.
 const float profile=1.f-marsh_leech::ease((std::abs(sideways)-.22f)/.54f);
 return profile*across-.80f*sideways;
}

inline float mossResponse(float pressure){
 const auto& keys=marsh_keeper_shoulder::Foliage;
 const float frame=std::clamp(pressure,0.f,1.f)*(keys.size()-1);
 const auto i=std::min(std::size_t(frame),keys.size()-2);
 return interpolate(keys[i],keys[i+1],frame-i);
}

inline float grassLift(const Sleeve& arm){
 if(!arm.striking)return arm.coverBlend;
 const float load=std::max(arm.mossPressure,arm.tipPressure);
 // Register the cut pieces with the resting paint while they still coincide.
 // Once the arm bears their weight they stay opaque for the entire sweep.
 return hasMossMotion?std::min(arm.handoff,marsh_leech::ease(load/.12f)):float(load>0.f);
}
inline marsh_keeper_stride::MossKey mossAtStep(float phase){
 const auto& keys=marsh_keeper_stride::Moss;
 const float at=(phase-std::floor(phase))*(keys.size()-1);
 const auto i=std::min(std::size_t(at),keys.size()-2);
 return {interpolate(keys[i].support,keys[i+1].support,at-i),
         interpolate(keys[i].tip,keys[i+1].tip,at-i)};
}
inline marsh_keeper_shoulder::GaitContactKey sampleMossPress(float pressure){
 const auto& keys=marsh_keeper_shoulder::GaitContact;
 const float at=std::clamp(pressure,0.f,1.f)*(keys.size()-1);
 const auto i=std::min(std::size_t(at),keys.size()-2);
 return {interpolate(keys[i].lift,keys[i+1].lift,at-i),interpolate(keys[i].brush,keys[i+1].brush,at-i)};
}
inline marsh_keeper_shoulder::CastMossKey castMossPress(float phase){
 const auto& keys=marsh_keeper_shoulder::CastMoss;
 const float at=std::clamp(phase,0.f,1.f)*(keys.size()-1);
 const auto i=std::min(std::size_t(at),keys.size()-2);
 const auto a=keys[i],b=keys[i+1];
 return {interpolate(a.cover,b.cover,at-i),interpolate(a.lift,b.lift,at-i),
         interpolate(a.curl,b.curl,at-i),interpolate(a.seat,b.seat,at-i)};
}
inline float castHemPressure(float depth){
 const auto& keys=marsh_keeper_shoulder::CastHemResponse;
 const float at=std::clamp(depth/marsh_keeper_shoulder::CastHemTravel,0.f,1.f)*(keys.size()-1);
 const auto i=std::min(std::size_t(at),keys.size()-2);
 return interpolate(keys[i],keys[i+1],at-i);
}
inline float castHemSettle(float phase){
 using namespace marsh_keeper_shoulder;
 const float progress=std::clamp((phase-CastHemSettleStart)/(CastHemSettleEnd-CastHemSettleStart),0.f,1.f);
 const float at=progress*(CastHemSettle.size()-1);
 const auto i=std::min(std::size_t(at),CastHemSettle.size()-2);
 return interpolate(CastHemSettle[i],CastHemSettle[i+1],at-i);
}

template<class Project>inline FoliagePose gaitFoliage(const ActorFrame& pose,const std::array<Sleeve,2>& arms,Vector2 heading,Project project,
                                                    bool supported=true){
 const auto& leftArm=arms[arms[0].side<0];
 const auto& rightArm=arms[arms[0].side>0];
 const auto left=project(leftArm.shoulder),right=project(rightArm.shoulder);
 const auto origin=project({0.f,0.f}),unit=project({1.f,0.f});
 const float scale=std::max(.001f,std::hypot(unit.x-origin.x,unit.y-origin.y));
 const auto& punching=pose.punchSide==KeeperLeftHand?leftArm:rightArm;
 const float stroke=punching.striking?grassLift(punching):0.f;
 const float brush=punching.striking?marsh_leech::ease(std::max(punching.mossPressure,punching.tipPressure)/.18f):0.f;
 const Vector2 covers=supported?Vector2{leftArm.coverBlend,rightArm.coverBlend}:Vector2{};
 FoliagePose f{{leftArm.mossPressure,rightArm.mossPressure,heading.x,std::max({pose.gaitWeight,brush,covers.x,covers.y})},
               {left.x,left.y,right.x,right.y},{1.f/scale,heading.y},
               {leftArm.tipPressure,rightArm.tipPressure},rightArm.coatAxis,0.f,covers};
 if(shoulderGrass.id&&stroke>0.f){
  f.grassSide=punching.side*stroke;
  if(punching.side==KeeperLeftHand){f.motion.x*=1.f-stroke;f.tips.x*=1.f-stroke;}
  else {f.motion.y*=1.f-stroke;f.tips.y*=1.f-stroke;}
 }
 return f;
}

inline StrikeGuide strikeGuide(float clearance,float across,float sideways){
 const float direction=strikeSide(across,sideways);
 const float visibleSide=marsh_leech::ease((std::abs(direction)-.08f)/.14f);
 return {std::copysign(1.f,direction),clearance*visibleSide};
}

inline float strikeEdge(const ActorFrame& pose,float row,float side){
 const int count=int(strikeEdges.size());
 const float view=(pose.bearing+pose.residual)*(float(count)/Facings);
 const int first=int(std::floor(view)),a=(first+count)%count,b=(a+1)%count;
 const float r=std::clamp((row-StrikeFirstRow)/StrikeRowStep,0.f,float(StrikeRows-1));
 const int low=std::min(int(r),StrikeRows-2);
 const auto sample=[&](int index){
  const auto select=[&](int y){return side>0.f?strikeEdges[index][y].y:strikeEdges[index][y].x;};
  return interpolate(select(low),select(low+1),r-low);
 };
 return interpolate(sample(a),sample(b),view-first);
}

inline Vector2 sleeveSocket(const ActorFrame& pose,int side,float across){
 auto socket=shoulderSocket(pose,side);
 // The local shoulder width still separates both arms in a diagonal.
 const float open=pose.clip==clips::Death?1.f-fall::sample(fall::Keeper,pose.phase)[0]:1.f;
 socket.x-=9.f*across*across*across*open;
 return mantleMount(pose,side,socket);
}

inline float frontSleeve(float depth){
 const float t=std::clamp((depth+.54f)/.92f,0.f,1.f);
 return t*t*(3-2*t);
}

inline float sleeveCloakEdge(float depth){
 const float near=std::clamp((depth-.04f)/.72f,0.f,1.f);
 return interpolate(float(SleeveH),25.f,near*near*(3.f-2.f*near));
}

constexpr float SleeveSeamFeather=3.f;

inline Vector4 sleeveReveal(float depth,float pass,float wholeDepth){
 const float edge=sleeveCloakEdge(depth);
 if(edge>=SleeveH)return {};
 return {pass,-.5f*wholeDepth,edge,edge+SleeveSeamFeather};
}

inline Vector2 sleeveAxis(const Sleeve& arm){
 return rotate({0.f,1.f},arm.upperAngle);
}

inline float sleeveDepth(float depth){
 using namespace marsh_keeper_shoulder;
 return marsh_leech::ease((depth-NearStart)/(NearFull-NearStart));
}

template<class Project>inline Vector4 sleevePlane(const Sleeve& arm,Project project){
 const auto origin=project(arm.shoulder),axis=sleeveAxis(arm);
 const auto below=project({arm.shoulder.x+axis.x,arm.shoulder.y+axis.y});
 const Vector2 delta{below.x-origin.x,below.y-origin.y};
 const float inverse=1.f/std::max(.000001f,delta.x*delta.x+delta.y*delta.y);
 const float x=delta.x*inverse,y=delta.y*inverse;
 return {x,y,16.f-origin.x*x-origin.y*y,std::copysign(sleeveDepth(arm.depth),arm.outward)};
}

inline float guideSleeveOutward(float angle,float outward,float limit,float blend){
 constexpr float EaseRange=.14f;
 const float direction=angle*outward;
 const float start=limit+EaseRange;
 if(direction>=start)return angle;
 const float corrected=limit+EaseRange*std::exp((direction-start)/EaseRange);
 return interpolate(angle,outward*corrected,blend);
}

inline std::array<Vector2,CloakRows> posedCloakEdge(const ActorFrame& pose,const Surface& mesh,float side){
 std::array<Vector2,CloakRows> edge{};
 const int count=int(cloakEdges.size());
 const float view=(pose.bearing+pose.residual)*(float(count)/Facings);
 const int first=int(std::floor(view)),a=(first+count)%count,b=(a+1)%count;
 for(int i=0;i<CloakRows;i++){
  const auto here=cloakEdges[a][i],next=cloakEdges[b][i];
  const float x=interpolate(side>0?here.y:here.x,side>0?next.y:next.x,view-first);
  edge[i]=pointOnBody(mesh,{x,float(CloakFirstRow+i*CloakRowStep)});
 }
 return edge;
}

inline float cloakEdgeAt(const std::array<Vector2,CloakRows>& edge,float y){
 if(y<=edge.front().y)return edge.front().x;
 for(int i=1;i<CloakRows;i++)if(y<=edge[i].y){
  const auto a=edge[i-1],b=edge[i];
  return interpolate(a.x,b.x,(y-a.y)/std::max(.01f,b.y-a.y));
 }
 return edge.back().x;
}

inline float clearSleeve(const std::array<Vector2,CloakRows>& edge,Vector2 joint,Vector2 link,
                         float requested,float side,float weight,bool forearm){
 const float outward=-side;
 const auto clears=[&](float angle){
  const auto d=rotate(link,outward*angle);
  const auto margin=[&](float t){return side*(joint.x+t*d.x-cloakEdgeAt(edge,joint.y+t*d.y));};
  return margin(1.f)>(forearm?5.f:2.5f)&&(!forearm||margin(.62f)>3.f);
 };
 float low=requested*outward;
 if(clears(low))return requested;
 float high=forearm?.82f:1.08f;
 if(low>=high)return requested;
 for(int i=0;i<8;i++){
  const float mid=(low+high)*.5f;
  if(clears(mid))high=mid;else low=mid;
 }
 return interpolate(requested,outward*high,weight);
}

struct StrikeOutline {
 std::array<Vector2,StrikeRows> cloth{};
 std::array<Vector2,6> bell{};
 float side;
 bool metal;

 float edge(float y)const{
  float x=-1000.f;
  if(y>=cloth.front().y){
   x=side*cloth.back().x;
   for(int i=1;i<StrikeRows;i++)if(y<=cloth[i].y){
    const auto a=cloth[i-1],b=cloth[i];
    x=side*interpolate(a.x,b.x,(y-a.y)/std::max(.01f,b.y-a.y));
    break;
   }
  }
  if(metal)for(int i=0;i<int(bell.size());i++){
   const auto a=bell[i],b=bell[(i+1)%bell.size()];
   if(y>=std::min(a.y,b.y)&&y<std::max(a.y,b.y))
    x=std::max(x,side*interpolate(a.x,b.x,(y-a.y)/(b.y-a.y)));
  }
  return x;
 }
};

inline StrikeOutline strikeOutline(const ActorFrame& pose,const Surface& mesh,float side){
 const auto metal=bellPose(pose,mesh);
 StrikeOutline result{{},{},side,metal.fromFront<160.f};
 for(int i=0;i<StrikeRows;i++){
  const float y=StrikeFirstRow+i*StrikeRowStep;
  result.cloth[i]=pointOnBody(mesh,{strikeEdge(pose,y,side),y});
 }
 constexpr std::array<Vector2,6> bellHull={{{-6,-5},{6,-5},{17,24},{17,36},{-17,36},{-17,24}}};
 for(std::size_t i=0;i<bellHull.size();i++){
  const auto offset=rotate(bellHull[i],metal.angle);
  result.bell[i]={metal.anchor.x+offset.x,metal.anchor.y+offset.y};
 }
 return result;
}

inline void steerStrikeLink(const StrikeOutline& outline,Vector2 joint,Vector2& link,float& angle,
                             float weight,bool upper){
 if(weight<=0.f)return;
 const auto reach=rotate(link,angle);
 const float authored=outline.side*reach.x;
 float required=authored;
 if(upper){
  // Guide the elbow near its intended height, with the shoulder fixed to the coat.
  for(float pad:{-8.f,0.f,8.f})
   required=std::max(required,outline.edge(joint.y+reach.y+pad)+8.f-outline.side*joint.x);
 }else for(float t:{.31f,.61f,1.f}){
  const float y=joint.y+reach.y*t;
  const float edge=std::max({outline.edge(y-4.f),outline.edge(y),outline.edge(y+4.f)});
  required=std::max(required,(edge+6.f-outline.side*joint.x)/t);
 }
 if(required<=authored)return;
 const float limit=upper?40.5f:41.4f;
 const float keepLift=melee_data::KeeperStrikeLift*reach.y;
 const float xLimit=std::sqrt(std::max(0.f,limit*limit-keepLift*keepLift));
 const float x=std::max(authored,std::min(xLimit,interpolate(authored,required,weight)));
 const float vertical=std::sqrt(std::max(0.f,limit*limit-x*x));
 const float y=std::clamp(reach.y,-vertical,vertical);
 const float length=std::max(std::hypot(x,y),upper?20.16f:21.f);
 link.y=std::sqrt(length*length-link.x*link.x);
 angle=std::atan2(link.x,link.y)-std::atan2(outline.side*x,y);
}

inline int partView(const ActorFrame& pose){
 const int facings=int(paintings[3].views.size());
 if(facings==0)return 0;
 return ((viewIndex(pose)*PartViews+facings/2)/facings)%PartViews;
}

inline Vector2 strikeProjection(float pitch,float azimuth,float flare,float across,float facing,int side){
 const float reach=std::sin(pitch);
 const float forward=reach*std::cos(azimuth),lateral=reach*std::sin(azimuth)+flare;
 const float towardCamera=facing*forward-side*across*lateral;
 return {across*forward+side*facing*lateral,std::cos(pitch)+ActorGroundSquash*towardCamera};
}

inline void rootCastLink(float pitch,float spread,float weight,Vector2 heading,int side,float& angle,float& scale){
 const auto link=strikeProjection(pitch,.12f,spread,heading.x,heading.y,side);
 const float aim=std::atan2(-link.x,link.y);
 angle+=std::remainder(aim-angle,2.f*PI)*weight;
 // Let the sleeve foreshorten as it aims at the camera. A long projected
 // link at this point whips around the socket and jerks the moss sideways.
 scale=interpolate(1.f,std::clamp(std::hypot(link.x,link.y),.09f,1.08f),weight);
}

// The free hand stays on its anatomical flank. Both links are keyed in the
// boss's forward/lateral plane and projected just like the striking arm.
inline void guardLink(float forward,float outside,float c,float s,float weight,float& angle,float& scale){
 const float down=std::sqrt(1.f-forward*forward-outside*outside);
 const Vector2 projected{c*forward+s*outside,down+ActorGroundSquash*(s*forward-c*outside)};
 const float goal=std::atan2(-projected.x,projected.y);
 angle+=weight*std::remainder(goal-angle,2.f*PI);
 scale=interpolate(1.f,std::hypot(projected.x,projected.y),weight);
}

template<std::size_t Keys>inline std::array<float,4> drawnLinks(const std::array<std::array<RaiseKey,Keys>,Facings>& track,
                                                                const ActorFrame& pose,float phase){
 const bool mirror=pose.punchSide==KeeperLeftHand;
 const float actual=pose.bearing+pose.residual;
 const float view=mirror?Facings*.5f-actual:actual;
 const int first=int(std::floor(view)),a=(first+Facings)%Facings,b=(a+1)%Facings;
 const float frame=std::clamp(phase,0.f,1.f)*(Keys-1);
 const int i=std::min(int(frame),int(Keys)-2);
 std::array<float,4> links{};
 for(int j=0;j<4;j++){
  const float u=interpolate(track[a][i][j],track[a][i+1][j],frame-i);
  const float v=interpolate(track[b][i][j],track[b][i+1][j],frame-i);
  const float value=interpolate(u,v,view-first)/128.f;
  links[j]=mirror&&(j==0||j==2)?-value:value;
 }
 return links;
}

inline void poseRaisedLink(Vector2 axis,float weight,Vector2& link,float& angle){
 const auto original=rotate(link,angle);
 const float x=interpolate(original.x,axis.x,weight),y=interpolate(original.y,axis.y,weight);
 // A hand travelling towards the lens can pass almost directly in front of
 // its elbow. Its painted pivot has to reach that point as well.
 link.x=std::copysign(std::min(std::abs(link.x),.25f*std::hypot(x,y)),link.x);
 link.y=std::sqrt(std::max(.01f,x*x+y*y-link.x*link.x));
 const float aim=std::atan2(link.x,link.y)-std::atan2(x,y);
 angle+=std::remainder(aim-angle,2.f*PI);
}

inline Vector2 impactWrist(float width,float across,float facing,int side){
 const auto impact=keeperStrike(.50f);
 const auto link=[&](float pitch,float azimuth,float flare,float x,float length){
  const auto aim=strikeProjection(pitch,azimuth,flare,across,facing,side);
  const float scale=std::clamp(std::hypot(aim.x,aim.y),.56f,1.12f);
  return rotate({x,length*scale},std::atan2(-aim.x,aim.y));
 };
 const auto upper=link(impact.upper,impact.azimuth,.24f+impact.spread,side*3.f*width,36.f);
 const auto lower=link(impact.lower,impact.wrist_azimuth,.09f+.68f*impact.spread,side*width,37.f);
 return {upper.x+lower.x,upper.y+lower.y};
}

inline void sweepStrike(Vector2 target,const melee_data::KeeperKey& drive,
                        Vector2& upper,float& a,Vector2& lower,float& b){
 const auto first=rotate(upper,a),second=rotate(lower,b);
 const auto turn=[](Vector2 from,Vector2 to){
  return std::atan2(from.x*to.y-from.y*to.x,from.x*to.x+from.y*to.y);
 };
 const float raisedBend=turn(first,second);
 const auto& flex=melee_data::KeeperStrikeElbowFlex;
 const float contactBend=std::clamp(flex[1]*raisedBend,-flex[0],flex[0]);
 const float extension=hasBarkMotion?barkKey(drive.extension,&BarkMotion::extension):drive.extension;
 const float bend=interpolate(raisedBend,contactBend,extension);
 // Match the projected contact reach with both lengths on the same scale.
 // The elbow opens on its original side as the whole chain sweeps down.
 const float scale=std::hypot(target.x,target.y)/std::hypot(36.f+37.f*std::cos(contactBend),37.f*std::sin(contactBend));
 const float upperLength=interpolate(std::hypot(upper.x,upper.y),36.f*scale,drive.extension);
 const float lowerLength=interpolate(std::hypot(lower.x,lower.y),37.f*scale,drive.extension);
 const Vector2 start{first.x+second.x,first.y+second.y};
 const float fistAngle=std::atan2(start.y,start.x)+drive.sweep*turn(start,target);
 const float axis=fistAngle-std::atan2(lowerLength*std::sin(bend),upperLength+lowerLength*std::cos(bend));
 upper.y=std::sqrt(upperLength*upperLength-upper.x*upper.x);
 lower.y=std::sqrt(lowerLength*lowerLength-lower.x*lower.x);
 a=axis-std::atan2(upper.y,upper.x);
 b=axis+bend-std::atan2(lower.y,lower.x);
}

// Catmull-Rom with neighbours from the same cycle keeps the velocity
// continuous between keys and across the end of a stride.
inline float sleeveArc(float p,float q,float r,float s,float t){
 return q+.5f*t*((r-p)+t*((2*p-5*q+4*r-s)+t*(3*(q-r)+s-p)));
}

inline Vector2 swingAtStep(float phase,float outward,float forward){
 constexpr auto& path=marsh_keeper_stride::Swing;
 constexpr int frames=int(path.size())-1; // Last key repeats the first.
 const float at=(phase-std::floor(phase))*frames;
 const int i=std::min(int(at),frames-1);
 const auto project=[&](int k){
  const auto& key=path[k];
  return Vector2{outward*key.upperOut+forward*key.upperForward,
                 outward*key.lowerOut+forward*key.lowerForward};
 };
 const auto p=project((i+frames-1)%frames),a=project(i),b=project(i+1),q=project((i+2)%frames);
 return {sleeveArc(p.x,a.x,b.x,q.x,at-i),sleeveArc(p.y,a.y,b.y,q.y,at-i)};
}

// Measured along each upper arm, before the heading projects it sideways.
inline Vector3 tuftLiftAtStep(float phase,float weight){
 constexpr auto& path=marsh_keeper_stride::Tufts;
 static_assert(path.size()==marsh_keeper_stride::Swing.size());
 const float at=(phase-std::floor(phase))*(path.size()-1);
 const int i=std::min(int(at),int(path.size())-2);
 const auto& a=path[i];
 const auto& b=path[i+1];
 return {weight*Lerp(a.inner,b.inner,at-i),weight*Lerp(a.middle,b.middle,at-i),
         weight*Lerp(a.outer,b.outer,at-i)};
}

// The fist and the elbow share the same shoulder-space transform. Sample in
// playback time: the whole downswing occupies very few source phase units.
inline FlankKey flankPose(float phase){
 const auto& clock=melee_data::KeeperTempo;
 static_assert(std::size(Flank)==std::size(clock));
 const auto after=std::upper_bound(std::begin(clock)+1,std::end(clock)-1,phase,
                                   [](float p,const auto& k){return p<k.source_phase;});
 const auto i=after-std::begin(clock)-1;
 const float t=(phase-clock[i].source_phase)/(clock[i+1].source_phase-clock[i].source_phase);
 const auto& a=Flank[i];const auto& b=Flank[i+1];
 return {interpolate(a.ex,b.ex,t),interpolate(a.ey,b.ey,t),interpolate(a.fx,b.fx,t),
         interpolate(a.fy,b.fy,t),interpolate(a.carry,b.carry,t),interpolate(a.aim,b.aim,t),
         interpolate(a.profileElbow,b.profileElbow,t),interpolate(a.profileFist,b.profileFist,t),
         interpolate(a.openSeam,b.openSeam,t),interpolate(a.tuck,b.tuck,t),interpolate(a.engage,b.engage,t)};
}

inline void flankLinks(const ActorFrame& pose,const FlankKey& key,Vector2 target,
                       Vector2& elbow,Vector2& wrist){
 const float side=float(pose.punchSide);
 elbow={side*key.ex,key.ey};
 wrist={side*key.fx,key.fy};
 if(key.aim<=0.f)return;
 // Retarget the descent around the socket. Rotating the whole arc to a
 // diagonal target can sweep below it and strike upwards on the last tick.
 constexpr auto hit=Flank[90];
 const Vector2 reference{side*hit.fx,hit.fy};
 const float angle=key.aim*std::atan2(reference.x*target.y-reference.y*target.x,
                                     reference.x*target.x+reference.y*target.y);
 const float scale=interpolate(1.f,std::hypot(target.x,target.y)/std::hypot(hit.fx,hit.fy),key.aim);
 const float span2=wrist.x*wrist.x+wrist.y*wrist.y;
 const float along=(elbow.x*wrist.x+elbow.y*wrist.y)/span2;
 const float bend=(elbow.x*wrist.y-elbow.y*wrist.x)/span2;
 wrist=rotate({wrist.x*scale,wrist.y*scale},angle);
 if(pose.phase<=.5f&&target.y>0.f){
  const float down=marsh_leech::ease((key.aim-.07f)/.35f);
  wrist.y=interpolate(wrist.y,target.y*(key.fy/hit.fy),down);
 }
 // Keep the authored elbow flex as the projected reach changes.
 elbow={along*wrist.x+bend*wrist.y,along*wrist.y-bend*wrist.x};
 if(pose.punchAim.x==0.f&&pose.punchAim.y==0.f){
  // With no target, keep the shallow bend of the unopposed extension.
  elbow.x-=side*.10f*key.aim*wrist.y;
  elbow.y+=side*.10f*key.aim*wrist.x;
 }
}

inline std::array<Sleeve,2> poseSleeves(const ActorFrame& pose,const Surface& mesh,const Sleeve* lastStep){
 const auto key=[](clips::Clip clip,float phase){
  const auto sample=sampleAt(clip,phase);
  const auto a=angles[sample.a],b=angles[sample.b];
  if(clip==clips::Walk){
   const auto before=angles[(sample.a+clips::Frames-1)%clips::Frames];
   const auto after=angles[(sample.b+1)%clips::Frames];
   return Vector2{sleeveArc(before.x,a.x,b.x,after.x,sample.t),sleeveArc(before.y,a.y,b.y,after.y,sample.t)};
  }
  return Vector2{interpolate(a.x,b.x,sample.t),interpolate(a.y,b.y,sample.t)};
 };
 const auto action=pose.clip==clips::Walk||pose.melee?Vector2{}:key(pose.clip,pose.phase);
 constexpr float RecoveryStart=.54f;
 // Hold the contact pose as the source of the return. Blending between two moving
 // bends can reverse the wrist mid-arc when their signed angles pass opposite.
 const float strikePhase=std::min(pose.phase,RecoveryStart);
 const auto punch=pose.melee?keeperStrike(std::min(strikePhase,melee_data::KeeperStrikeSwingStart)):melee_data::KeeperKey{};
 const auto drive=pose.melee?keeperStrike(strikePhase):melee_data::KeeperKey{};
 const auto layers=pose.melee?keeperStrikeLayer(pose.phase):marsh_keeper_shoulder::StrikeLayerKey{0.f,78.f,0.f};
 const float yaw=(pose.bearing+pose.residual)*(2*PI/Facings);
 const float c=std::cos(yaw),s=std::sin(yaw);
 const float profile=c*c;
 const float width=1.f-(.23f-.17f*pose.gaitWeight)*profile;
 const float flank=std::clamp((std::abs(s)-.24f)/.52f,0.f,1.f);
 const float sideClearance=flank*flank*(3.f-2.f*flank)*pose.gaitWeight;
 const float turn=std::clamp((std::abs(s)-.08f)/.86f,0.f,1.f);
 const float coatClearance=.82f*turn*turn*(3.f-2.f*turn);
 const bool falling=pose.clip==clips::Death;
 const bool stride=pose.clip==clips::Walk||(falling&&pose.gaitWeight>0.f);
 std::array<Sleeve,2> parts{};
 for(int side:{-1,1}){
  const float depth=-side*c;
  const auto where=sleeveSocket(pose,side,c);
  const auto shoulder=pointOnBody(mesh,where);
  float a,b,upperScale=1.f,lowerScale=1.f;
  float restUpper=0.f,restLower=0.f,pressure=0.f,tipPressure=0.f;
  const bool punching=pose.melee&&side==pose.punchSide;
  const float keepStride=lastStep&&punching?1.f-marsh_leech::ease((pose.phase-.045f)/.17f):0.f;
  const float punchWeight=punching?punch.weight:0.f;
  const float phase=pose.gaitPhase+(side>0?.5f:0.f);
  const auto step=key(clips::Walk,phase-std::floor(phase));
  const float spread=.45f+.105f*std::max(0.f,-s);
  a=-side*s*spread+.14f*c*profile;
  b=a+.24f*side*s+.025f*c*profile;
  // The fall inherits the actual projected reach of the final stride.
  // Its declining gait weight releases the seam and the arm together.
  if(stride){
   // The elbow leads the wrist. Project both Blender tracks into the
   // current view, then solve the links at their original lengths.
   const auto swing=swingAtStep(phase,side*s,c);
   const auto angle=[](float x,float y,float reach){
    return std::atan2(x,y)-std::asin(std::clamp(reach/std::hypot(x,y),-1.f,1.f));
   };
   a=interpolate(a,angle(side*3.f*width,36.f,swing.x),pose.gaitWeight);
   b=interpolate(b,angle(side*width,37.f,swing.y),pose.gaitWeight);
  }
  if(falling){
   const auto down=pointOnBody(mesh,{where.x,where.y+15.f});
   const float base=std::atan2(shoulder.x-down.x,down.y-shoulder.y);
   const auto fallen=fall::sample(fall::Keeper,pose.phase);
   const float roll=fallen[0],lag=fallen[3],flex=fallen[4];
   // Match the fall baked into this bearing, including the two axial views.
   const float swingSide=pose.bearing>Facings/4&&pose.bearing<=3*Facings/4?1.f:-1.f;
   const float fold=b-a;
   // Let the lower arm take the weight on the impacted side. Keep the
   // shoulder joint at the original painted socket throughout the fall.
   const float brace=pose.fallSide*roll*roll;
   a=base+interpolate(a,swingSide*action.x,roll)+side*lag+.061f*brace;
   b=a+interpolate(fold,swingSide*action.y,roll)-swingSide*flex*(.82f+.18f*side*c)+.107f*brace;
  }else{
   // The upper arm compresses the fringe as it advances. A small contribution
   // from the bending elbow lets the tips settle after the shoulder turns back.
   pressure=mossResponse((.78f*step.x+.22f*step.y+.153f)/.365f)*pose.gaitWeight;
   const auto trailing=key(clips::Walk,phase-.065f-std::floor(phase-.065f));
   tipPressure=mossResponse((.78f*trailing.x+.22f*trailing.y+.153f)/.365f)*pose.gaitWeight;
   const bool toll=pose.clip==clips::Attack&&!pose.melee;
   if(!stride){
    const float sway=pose.gaitWeight*(1.f-.58f*profile);
    const float swing=(toll?0.f:side*action.x)+step.x*sway;
    const float fold=(toll?0.f:side*action.y)+step.y*sway;
    const float drive=swing*(-c+.20f*side*s);
    a+=drive;
    b+=drive+fold*(-c+.32f*side*s);
    const float outward=-side*std::copysign(1.f,s);
    a=guideSleeveOutward(a,outward,.39f,sideClearance);
    b=guideSleeveOutward(b,outward,.16f,sideClearance);
   }
   restUpper=a;
   restLower=b;
   if(pose.rootCast){
    const auto cast=rootsGesture(pose.phase);
    rootCastLink(cast.upper,cast.spread,cast.weight,{c,s},side,a,upperScale);
    rootCastLink(cast.lower,.28f*cast.spread,cast.weight,{c,s},side,b,lowerScale);
   }else if(toll){
    // Both arms open away from the ribs during the toll. Reflect only the
    // lateral displacement, never the forward component of the two hands.
    a+=action.x*(.22f*c-side*s);
    b+=(action.x+action.y)*(-side*s)+(.20f*action.x-.34f*action.y)*c;
   }
   if(pose.melee&&!punching){
    const auto& keys=marsh_keeper_shoulder::Guard;
    const float frame=pose.phase*(keys.size()-1);
    const int i=std::min(int(frame),int(keys.size()-2));
    const float guard=interpolate(keys[i],keys[i+1],frame-i);
    const auto& links=marsh_keeper_shoulder::GuardLinks;
    guardLink(links[0],side*links[1],c,s,guard,a,upperScale);
    guardLink(links[2],side*links[3],c,s,guard,b,lowerScale);
   }
   if(punchWeight>0.f){
    const auto project=[&](float pitch,float azimuth,float flare,float& angle,float& scale){
     const auto link=strikeProjection(pitch,azimuth,flare,c,s,side);
     const float aim=std::atan2(-link.x,link.y);
     angle+=std::remainder(aim-angle,2.f*PI)*punchWeight;
     scale=interpolate(1.f,std::clamp(std::hypot(link.x,link.y),.56f,1.12f),punchWeight);
    };
    project(punch.upper,punch.azimuth,.24f+punch.spread,a,upperScale);
    project(punch.lower,punch.wrist_azimuth,.09f+.68f*punch.spread,b,lowerScale);
   }
  }
  Vector2 upper{side*3.f*width,36.f*upperScale};
  const Vector2 lower{side*width,37.f*lowerScale};
  const float weight=coatClearance*pose.gaitWeight*(1.f-punchWeight);
  // The keyed lift already starts at the last walking elbow and wrist.
  // A second correction against the idle coat would push just the wrist
  // out on the first frame and pull it back as the gait weight fades.
  const bool guide=!stride&&!(punching&&lastStep)&&weight>0.f&&!cloakEdges.empty();
  std::array<Vector2,CloakRows> edge{};
  const float exterior=side*std::copysign(1.f,s);
  if(guide){
   edge=posedCloakEdge(pose,mesh,exterior);
   a=clearSleeve(edge,shoulder,upper,a,exterior,weight,false);
  }
  auto attackGuide=strikeGuide(punch.side_clearance,-side*c,s);
  attackGuide.side*=-side;
  const bool swinging=punching&&drive.sweep>0.f;
  const Vector2 contact=swinging?impactWrist(width,c,s,side):Vector2{};
  Vector2 target=contact;
  if(swinging&&(pose.punchAim.x!=0.f||pose.punchAim.y!=0.f)){
   const Vector2 offset{pose.punchAim.x-shoulder.x,pose.punchAim.y-shoulder.y};
   const float reach=std::min(1.f,83.f/std::max(.01f,std::hypot(offset.x,offset.y)));
   target={offset.x*reach,offset.y*reach};
  }
  Vector2 lowerLink=lower;
  const int arc=pose.punchArc?pose.punchArc:keeperLiftArc(-side*c,s);
  const float keyedLift=punching&&hasRaiseTrack?(lastStep?1.f:marsh_leech::ease(pose.phase/.035f)):0.f;
  if(punching&&keyedLift<1.f&&attackGuide.weight>0.f&&!strikeEdges.empty()){
   // Keep the raised arm's shape fixed while the leaning coat moves below it.
   ActorFrame chamber=pose;
   chamber.phase=std::min(pose.phase,melee_data::KeeperStrikeSwingStart);
   const auto chamberSurface=swinging?buildSurface(chamber):Surface{};
   const auto& guideSurface=swinging?chamberSurface:mesh;
   const auto outline=strikeOutline(chamber,guideSurface,attackGuide.side);
   const auto root=pointOnBody(guideSurface,where);
   steerStrikeLink(outline,root,upper,a,attackGuide.weight,true);
   upperScale=upper.y/36.f;
   const auto offset=rotate(upper,a);
   const Vector2 elbow{root.x+offset.x,root.y+offset.y};
   steerStrikeLink(outline,elbow,lowerLink,b,attackGuide.weight,false);
   lowerScale=lowerLink.y/37.f;
  }
  if(keyedLift>0.f){
   // Hold the final authored elbow bend as the starting configuration of the strike.
   const auto& lift=hasOutsideRaise&&arc<0?outsideRaise:raiseTrack;
   auto links=drawnLinks(lift,pose,pose.phase/RaiseEnd);
   if(lastStep){
    // Start exactly where this hand ended its stride. Release the offset
    // after the fist is rising so it never returns to the idle hip first.
    const auto hip=drawnLinks(lift,pose,0.f);
    const auto& from=*lastStep;
    const std::array<float,4> stride{from.elbow.x-from.shoulder.x,from.elbow.y-from.shoulder.y,
                                     from.cuff.x-from.elbow.x,from.cuff.y-from.elbow.y};
    for(size_t j=0;j<links.size();j++)links[j]+=(stride[j]-hip[j])*keepStride;
   }
   const float weight=lastStep?1.f:keyedLift*(1.f-pose.gaitWeight);
   poseRaisedLink({links[0],links[1]},weight,upper,a);
   poseRaisedLink({links[2],links[3]},weight,lowerLink,b);
   upperScale=upper.y/36.f;
   lowerScale=lowerLink.y/37.f;
  }
  if(swinging){
   if(hasFrontalStroke){
    const auto& stroke=hasOutsideStroke&&arc<0?outsideStroke:strokeTrack;
    const auto links=drawnLinks(stroke,pose,drive.sweep);
    Vector2 biceps{links[0],links[1]},forearm{links[2],links[3]};
    if(drive.sweep>=1.f)forearm={contact.x-biceps.x,contact.y-biceps.y};
    if(target.x!=contact.x||target.y!=contact.y){
     // Carry both bones as one hinged arm. Translating each end independently
     // can pull the elbow through its own shoulder on a head-on strike.
     const float t=marsh_leech::ease(drive.sweep);
     const float distance=std::hypot(target.x,target.y);
     const float scale=interpolate(1.f,distance/std::max(.01f,std::hypot(contact.x,contact.y)),t);
     const float angle=t*std::atan2(contact.x*target.y-contact.y*target.x,contact.x*target.x+contact.y*target.y);
     const auto aim=[&](Vector2 v){return rotate({v.x*scale,v.y*scale},angle);};
     const Vector2 fist=aim({biceps.x+forearm.x,biceps.y+forearm.y});
     const float bend=biceps.x*forearm.y-biceps.y*forearm.x;
     biceps=aim(biceps);
     // When the fist points almost straight away from the camera, keep an
     // elbow visible beside it even if the projected fist lands near the socket.
     if(distance<25.f){
      const float beside=t*std::copysign(std::min(25.f-distance,.5f*distance),bend);
      const float direction=std::atan2(fist.y,fist.x);
      biceps.x+=beside*std::sin(direction);biceps.y-=beside*std::cos(direction);
     }
     forearm={fist.x-biceps.x,fist.y-biceps.y};
    }
    poseRaisedLink(biceps,1.f,upper,a);
    poseRaisedLink(forearm,1.f,lowerLink,b);
   }else sweepStrike(target,drive,upper,a,lowerLink,b);
   upperScale=upper.y/36.f;
   lowerScale=lowerLink.y/37.f;
  }
  if(punching&&pose.phase>RecoveryStart){
   const auto release=keeperReturn(pose.phase);
   const float direction=-side*strikeSide(-side*c,s);
   const float outward=std::copysign(marsh_leech::ease(std::abs(direction)/.28f),direction);
   // Let the elbow lead down the flank. At the last key both links match the rest pose.
   const auto lowerAlongSide=[&](float rest,float excursion,float limit){
    const float amount=outward*excursion;
    const float room=std::max(.08f,limit+std::copysign(1.f,amount)*rest);
    return rest-std::copysign(room*(1.f-std::exp(-std::abs(amount)/room)),amount);
   };
   const float upperAim=lowerAlongSide(restUpper,release.elbow_out,.96f);
   const float lowerAim=lowerAlongSide(restLower,release.forearm_out,1.12f);
   const float strikeAngle=std::atan2(-target.x,target.y);
   // Lower the arm from the shoulder and carry a single relative elbow bend.
   const float atContact=std::remainder(b-a,2.f*PI);
   const float atSide=std::remainder(lowerAim-upperAim,2.f*PI);
   const float from=restUpper+std::remainder(strikeAngle-restUpper,2.f*PI)+
                    std::remainder(a-strikeAngle,2.f*PI);
   a=interpolate(from,upperAim,release.weight);
   b=a+interpolate(atContact,atSide,release.weight);
   upperScale=interpolate(upperScale,1.f,release.weight);
   lowerScale=interpolate(lowerScale,1.f,release.weight);
   upper.y=36.f*upperScale;
   lowerLink.y=37.f*lowerScale;
  }
  const float flankWeight=punching&&arc<0?marsh_leech::ease((s-.44f)/.16f):0.f;
  const auto flankKey=punching?flankPose(pose.phase):FlankKey{};
  if(flankWeight>0.f){
   const float blend=flankWeight*flankKey.carry;
   Vector2 elbow,wrist;
   flankLinks(pose,flankKey,target,elbow,wrist);
   poseRaisedLink(elbow,blend,upper,a);
   poseRaisedLink({wrist.x-elbow.x,wrist.y-elbow.y},blend,lowerLink,b);
   upperScale=upper.y/36.f;lowerScale=lowerLink.y/37.f;
  }else if(punching&&flankKey.profileElbow>0.f){
   // In profile the visible flank is the leading edge. Keep both links
   // within reach as the wrist passes the bell, including on the way back.
   const float forward=-side*marsh_leech::ease((-side*c-.55f)/.25f)*marsh_leech::ease((s+.35f)/.35f);
   const auto shift=[&](Vector2& bone,float& angle,float dx,float limit){
    auto axis=rotate(bone,angle);
    axis.x+=forward*dx;
    const float k=std::min(1.f,limit/std::max(.01f,std::hypot(axis.x,axis.y)));
    poseRaisedLink({axis.x*k,axis.y*k},1.f,bone,angle);
   };
   if(forward!=0.f&&arc>0){
    shift(upper,a,flankKey.profileElbow,40.5f);
    shift(lowerLink,b,flankKey.profileFist-flankKey.profileElbow,41.4f);
    upperScale=upper.y/36.f;lowerScale=lowerLink.y/37.f;
   }
  }
  const auto link=rotate(upper,a);
  Vector2 elbow{shoulder.x+link.x,shoulder.y+link.y};
  if(guide)b=clearSleeve(edge,elbow,lower,b,exterior,weight,true);
  const auto reach=rotate(lowerLink,b);
  const Vector2 cuff{elbow.x+reach.x,elbow.y+reach.y};
  if(swinging&&hasFrontalStroke&&layers.elbowGuide>0.f&&(pose.punchAim.x!=0.f||pose.punchAim.y!=0.f)){
   // Keep the outside bend when aiming the fist into the screen. The shoulder
   // stays sewn to the coat and the cuff still reaches the original impact.
   const Vector2 span{cuff.x-shoulder.x,cuff.y-shoulder.y};
   const float length=std::max(.01f,std::hypot(span.x,span.y));
   const float outside=std::copysign(1.f,side*s);
   const Vector2 normal{outside*span.y/length,-outside*span.x/length};
   const float pole=normal.x*link.x+normal.y*link.y;
   const float facing=marsh_leech::ease((std::abs(s)-.27f)/.57f)*marsh_leech::ease((target.y-12.f)/32.f);
   const float shift=(1.f-flankWeight)*facing*layers.elbowGuide*std::max(0.f,std::min(10.f,.14f*length)-pole);
   if(shift>0.f){
    elbow.x+=normal.x*shift;elbow.y+=normal.y*shift;
    poseRaisedLink({elbow.x-shoulder.x,elbow.y-shoulder.y},1.f,upper,a);
    poseRaisedLink({cuff.x-elbow.x,cuff.y-elbow.y},1.f,lowerLink,b);
    upperScale=upper.y/36.f;lowerScale=lowerLink.y/37.f;
   }
  }
  parts[(side+1)/2]={shoulder,elbow,cuff,a,b,width,depth,side,partView(pose),
                     upperScale,lowerScale,pressure};
  auto& skinPose=parts[(side+1)/2];
  skinPose.continuousSkin=skin.id!=0;
  const bool striking=punching&&hasBarkMotion;
  if(striking)skinPose.coveredTo=layers.coveredTo;
  if(striking){
   float t;const auto* k=keeperShoulderInterval(marsh_keeper_shoulder::MossSupport,pose.phase,t);
   skinPose.canopyLift=interpolate(k[0].lift,k[1].lift,t);
   if(hasMossMotion)skinPose.canopyCover=interpolate(k[0].cover,k[1].cover,t);
   skinPose.brushReach=interpolate(k[0].brush,k[1].brush,t);
   skinPose.brushSettle=interpolate(k[0].settle,k[1].settle,t);
  }
  if(striking)skinPose.grip=barkKey(pose.phase,&BarkMotion::grip)*(GripSteps-1);
  skinPose.mossPressure=striking?barkKey(pose.phase,&BarkMotion::canopy):pressure;
  skinPose.tipPressure=striking?barkKey(pose.phase,&BarkMotion::tips):tipPressure;
  skinPose.striking=striking;
  skinPose.outward=std::clamp(side*s-c*marsh_keeper_shoulder::FoliageHinge[3],-1.f,1.f);
  // Both the cut-out leaves and their mask must roll with the walking coat.
  if(stride||pose.melee||pose.rootCast){
   const float x=mesh.vertex[1].x-mesh.vertex[0].x,y=mesh.vertex[1].y-mesh.vertex[0].y;
   const float length=std::max(.001f,std::hypot(x,y));skinPose.coatAxis={x/length,y/length};
  }
  if(shoulderGrass.id&&pose.rootCast){
   poseCastHem(skinPose,pose.phase,{restUpper,restLower},{c,s});
  }else if(shoulderGrass.id&&(stride||pose.melee)){
   const float seamWeight=marsh_leech::ease(pose.gaitWeight/.65f);
   // Keep the collar seated on both sides, even during a stationary punch.
   // The lifting sleeve carries the moss rim out of the same opening.
   const float seated=falling?seamWeight:1.f-flankKey.openSeam;
   skinPose.walkMantle=mantleTurn(s);
   // Register both shoulders in the same Blender contour, independent of
   // the arm's facing tile. Do not bend or rescale the painted material.
   constexpr int seam=marsh_keeper_stride::SeamRow;
   constexpr auto rim=marsh_keeper_stride::Profile[seam-marsh_keeper_stride::FirstRow];
   skinPose.walkYoke={(where.x-turn::AnchorX[3])*mesh.paintWidth-c*rim.forward,
                      where.y-seam,rim.radius-.8f,seated};
   skinPose.viewOffset=std::remainder((pose.bearing+pose.residual)*float(PartViews)/Facings-skinPose.view,float(PartViews));
   // A turn changes the projected reach of the elbow but not the height
   // of the arm in its stride. Keep both moss tracks in the sleeve's time.
   if(stride){
    skinPose.coverBlend=falling?0.f:seamWeight;
    skinPose.walkingHem=pose.gaitWeight>0.f;
    const auto moss=mossAtStep(phase);
    skinPose.canopyLift=moss.support*pose.gaitWeight;
    skinPose.brushReach=moss.tip*pose.gaitWeight;
    skinPose.tuftLift=tuftLiftAtStep(phase,pose.gaitWeight);
   }else if(!punching){
    const float weight=pose.stepInWeight*(1.f-marsh_leech::ease(pose.phase/.215f));
    skinPose.tuftLift=tuftLiftAtStep(pose.stepInPhase+(side>0?.5f:0.f),weight);
   }
  }
  if(striking||skinPose.castingHem){
   // The cast and the punch already measure support on the raised sleeve.
   // When stepping into a punch, release the last stride as the fist rises.
   const float load=std::clamp(skinPose.canopyLift,0.f,1.f);
   const float tip=std::clamp(skinPose.tipPressure,0.f,1.f);
   Vector3 press{5.f*tip,8.f*load,6.f*load+tip};
   if(striking){
    // Slide the sleeve ends inside the rising mantle instead of painting
    // a second fringe over it. Keep the final stride until the arms part.
    skinPose.handoff=flankKey.engage;
    press=Vector3Lerp(press,{29.f,31.f,30.f},flankKey.tuck);
   }
   skinPose.tuftLift=keepStride>0.f?Vector3Lerp(press,lastStep->tuftLift,keepStride):press;
  }
 }
 if(parts[0].depth>parts[1].depth)std::swap(parts[0],parts[1]);
 return parts;
}

inline std::array<Sleeve,2> sleeves(const ActorFrame& pose,const Surface& mesh){
 if(pose.melee&&pose.stepInWeight>0.f&&pose.phase<.215f&&hasRaiseTrack){
  ActorFrame walk=pose;
  walk.clip=clips::Walk;walk.melee=false;
  walk.phase=walk.gaitPhase=pose.stepInPhase;walk.gaitWeight=pose.stepInWeight;
  const auto stride=poseSleeves(walk,buildSurface(walk),nullptr);
  return poseSleeves(pose,mesh,&stride[stride[0].side!=pose.punchSide]);
 }
 return poseSleeves(pose,mesh,nullptr);
}

inline Vector2 tilePivot(const Sleeve& arm,int part){
 return {26.f+part*arm.side*3.f,16.f+part*36.f};
}

inline float sleevePaintWidth(const Sleeve& arm,int part){
 return arm.width*(part==0?1.23f:1.20f);
}

// Each band shares its edges with both neighbours. In particular there is one
// painted elbow, even in a foreshortened view of the striking arm.
constexpr std::array<float,14> SkinBands{0,8,16,30,40,46,52,58,65,74,78,84,89,104};
struct SkinRow {Vector2 center,across;};

inline std::array<SkinRow,SkinBands.size()> skinRows(const Sleeve& arm){
 const Vector2 upper{arm.elbow.x-arm.shoulder.x,arm.elbow.y-arm.shoulder.y};
 const Vector2 lower{arm.cuff.x-arm.elbow.x,arm.cuff.y-arm.elbow.y};
 const float u=std::max(.01f,std::hypot(upper.x,upper.y)),v=std::max(.01f,std::hypot(lower.x,lower.y));
 const Vector2 a{upper.x/u,upper.y/u},b{lower.x/v,lower.y/v};
 const float endOn=arm.grip/(GripSteps-1)*marsh_leech::ease((21.f-v)/15.f);
 const float palm=interpolate(std::min(11.f,.49f*v),7.8f,endOn);
 const float roll=std::atan2(b.x,b.y);
 const auto hand=rotate(b,endOn*roll);
 const Vector2 wrist{arm.cuff.x-palm*hand.x,arm.cuff.y-palm*hand.y};
 const float bend=std::atan2(a.x*b.y-a.y*b.x,a.x*b.x+a.y*b.y);
 std::array<SkinRow,SkinBands.size()> rows{};
 for(std::size_t i=0;i<rows.size();i++){
  const float y=SkinBands[i];
  Vector2 center{};
  if(y<=52.f){
   const float d=y<16.f?(y-16.f)*std::min(1.f,u/20.f):(y-16.f)*u/36.f;
   center={arm.shoulder.x+a.x*d,arm.shoulder.y+a.y*d};
  }else if(y<78.f){
   const float t=(y-52.f)/26.f;
   center={interpolate(arm.elbow.x,wrist.x,t),interpolate(arm.elbow.y,wrist.y,t)};
  }else{
   const float tail=interpolate(std::min(1.f,v/18.f),.75f,endOn);
   const float d=(y-89.f)*(y<89.f?palm/11.f:tail);
   center={arm.cuff.x+hand.x*d,arm.cuff.y+hand.y*d};
  }
  const float hinge=marsh_leech::ease((y-39.f)/26.f);
  const auto along=rotate(a,bend*hinge+endOn*roll*marsh_leech::ease((y-59.f)/19.f));
  const float width=arm.width*(1.02f+.04f*std::sin(PI*hinge));
  rows[i]={center,{along.y*width,-along.x*width}};
 }
 return rows;
}

inline Vector2 skinVertex(SkinRow row,float x){
 return {row.center.x+(x-26.f)*row.across.x,row.center.y+(x-26.f)*row.across.y};
}

inline Vector2 skinOrigin(int slot,int view){
 const int cell=slot*PartViews+view;
 return {float((cell%SkinColumns)*SleeveW),float((cell/SkinColumns)*SleeveH)};
}

inline int openSkinSlot(const Sleeve& arm){return arm.side==KeeperLeftHand?GripSteps:0;}

inline float skinTexel(int slot,int view,Vector2 uv){
 if(uv.x<1||uv.x>=SleeveW-1||uv.y<1||uv.y>=SleeveH-1)return 0.f;
 const auto origin=skinOrigin(slot,view);
 const float x=uv.x+origin.x-.5f,y=uv.y+origin.y-.5f;
 const int k=int(y)*skin.width+int(x);
 return interpolate(interpolate(skinAlpha[k],skinAlpha[k+1],x-int(x)),
                    interpolate(skinAlpha[k+skin.width],skinAlpha[k+skin.width+1],x-int(x)),y-int(y))/255.f;
}

// Match shoulderLock and drapeShoulder on the same triangles as the arm.
// The loose ends can extend a few pixels past the original wood.
inline float tuftCoverage(const Sleeve& arm,Vector2 uv){
 if(!shoulderTufts.id||uv.y>=42.f)return 0.f;
 const float x=(uv.x-26.f)*arm.side,y=uv.y-16.f;
 const float top=std::max(0.f,8.f-y);
 const float edge=marsh_leech::ease((17.5f-.01f*top*top-std::abs(x))*.5f)*marsh_leech::ease((y+6.f)/8.f);
 if(edge<=0.f)return 0.f;
 const auto tuft=[](float dx,float dy,int column){
  if(std::abs(dx)>=9.5f||dy>=25.5f)return 0.f;
  const float u=column+dx-.5f,v=std::max(0.f,dy+5.5f);
  const int ix=int(u),iy=int(v),k=iy*TuftWidth+ix;
  const auto row=[&](int i){return Lerp(tuftAlpha[i],tuftAlpha[i+1],u-ix);};
  return Lerp(row(k),row(k+TuftWidth),v-iy)/255.f;
 };
 const auto lift=arm.tuftLift;
 const float inner=tuft(-x-8.f-.12f*lift.x,y+lift.x,10);
 const float outer=tuft( x-8.f-.12f*lift.z,y+lift.z,10);
 const float middle=tuft(-x,y-1.f+lift.y,30);
 return edge*(1.f-(1.f-inner)*(1.f-outer)*(1.f-middle));
}

inline float skinCoverage(const Sleeve& arm,int part,Vector2 point){
 constexpr float margin=25.f;
 if(point.x<std::min({arm.shoulder.x,arm.elbow.x,arm.cuff.x})-margin||
    point.x>std::max({arm.shoulder.x,arm.elbow.x,arm.cuff.x})+margin||
    point.y<std::min({arm.shoulder.y,arm.elbow.y,arm.cuff.y})-margin||
    point.y>std::max({arm.shoulder.y,arm.elbow.y,arm.cuff.y})+margin)return 0.f;
 const auto rows=skinRows(arm);
 const int stage=int(arm.grip);
 const auto pigment=[&](int grip,Vector2 uv){
  if(grip==0||uv.y<=72.f)return skinTexel(openSkinSlot(arm),arm.view,uv);
  // The left knuckles occupy the unused upper rows of each right grip tile.
  if(arm.side==KeeperLeftHand)uv.y=std::min(uv.y,SleeveH-.5f)-60.f;
  return skinTexel(grip,arm.view,uv);
 };
 float alpha=0.f;
 for(std::size_t i=0;i+1<rows.size();i++){
  if(part==0?SkinBands[i]>=58:SkinBands[i+1]<=46)continue;
  for(float left:{0.f,26.f}){
   const auto a=skinVertex(rows[i],left),b=skinVertex(rows[i+1],left);
   const auto c=skinVertex(rows[i+1],left+26),d=skinVertex(rows[i],left+26);
   for(bool second:{false,true}){
    const Vector2 e=second?d:b;
    const Vector2 v{c.x-a.x,c.y-a.y},w{e.x-a.x,e.y-a.y},z{point.x-a.x,point.y-a.y};
    const float det=v.x*w.y-v.y*w.x;
    if(std::abs(det)<.001f)continue;
    const float s=(z.x*w.y-z.y*w.x)/det,t=(v.x*z.y-v.y*z.x)/det;
    if(s<-.0001f||t<-.0001f||s+t>1.0001f)continue;
    const Vector2 uv{left+26*(s+(second?t:0.f)),interpolate(SkinBands[i],SkinBands[i+1],s+(second?0.f:t))};
    float ink=pigment(stage,uv);
    if(uv.y<42.f)ink+=(1.f-ink)*tuftCoverage(arm,uv);
    if(arm.grip>stage&&uv.y>72.f)
     ink=interpolate(ink,pigment(stage+1,uv),arm.grip-stage);
    alpha=std::max(alpha,ink);
   }
  }
 }
 return alpha;
}

inline float partCoverage(Texture2D tex,const std::vector<unsigned char>& mask,int w,int h,
                          int view,int side,int part,float x,float y){
 if(!tex.id||x<0||x>=w-1||y<0||y>=h-1)return 0.f;
 const auto origin=partOrigin(tex,w,h,view,side,part);
 const int ix=int(x),iy=int(y);
 const int start=(origin[1]+iy)*tex.width+origin[0]+ix;
 return interpolate(interpolate(mask[start],mask[start+1],x-ix),
                    interpolate(mask[start+tex.width],mask[start+tex.width+1],x-ix),y-iy)/255.f;
}

inline float coverage(const Sleeve& arm,int part,Vector2 point){
 if(arm.continuousSkin)return skinCoverage(arm,part,point);
 const auto joint=part?arm.elbow:arm.shoulder;
 const auto offset=rotate({point.x-joint.x,point.y-joint.y},-(part?arm.lowerAngle:arm.upperAngle));
 const auto pivot=tilePivot(arm,part);
 const float x=pivot.x+offset.x/sleevePaintWidth(arm,part)-.5f;
 const float y=pivot.y+offset.y/(part?arm.lowerScale:arm.upperScale)-.5f;
 return partCoverage(ink,alpha,SleeveW,SleeveH,arm.view,arm.side,part,x,y);
}

inline constexpr auto& GrassRows=marsh_keeper_shoulder::MossRows;
struct GrassCard {
 int tile;
 std::array<Vector2,GrassRows.size()> ribs;
};
inline int grassStitch(int layer){return layer==1||layer==5?-1:layer==2||layer==6?1:0;}

// Coordinates are measured in the coat plane from the painted shoulder socket.
inline Vector2 grassLocal(const Sleeve& arm,Vector2 point){
 const float x=point.x-arm.shoulder.x,y=point.y-arm.shoulder.y;
 return {arm.coatAxis.x*x+arm.coatAxis.y*y,arm.coatAxis.x*y-arm.coatAxis.y*x};
}
// Match both outlines in bodyInk when testing the pointer silhouette.
enum class ShoulderLayer { Moss, Wood };
inline float yokeCoverage(const Sleeve& arm,Vector2 local,ShoulderLayer layer){
 const auto& seam=arm.walkYoke;
 float weight=layer==ShoulderLayer::Moss&&arm.striking?1.f:seam.w;
 if(weight<=0.f)return 1.f;
 const float y=seam.y+local.y;
 float span=seam.z;
 if(layer==ShoulderLayer::Wood){
  // The cut belongs to the socket, never to the passing forearm or fist.
  weight*=1.f-marsh_leech::ease((std::hypot(local.x,local.y)-18.f)/12.f);
  constexpr auto& opening=marsh_keeper_stride::SleeveOpening;
  const float row=std::clamp(y,0.f,float(opening.size()-1));
  const int i=std::min(int(row),int(opening.size())-2);
  span=Lerp(opening[i],opening[i+1],row-i);
 }else if(y>0.f){
  const float flare=1.f-arm.walkMantle.y*(1.f-marsh_leech::ease((y-15.75f)/5.f));
  const float curve=.023f+.011f*marsh_leech::ease((y-16.f)/4.f);
  span+=y*y*curve*flare;
 }
 if(y<0.f)span-=.044f*y*y;
 return Lerp(1.f,marsh_leech::ease((span-std::abs(local.x+seam.x)+.75f)/1.5f),weight);
}
inline float castHemDepth(const Sleeve& arm,MossRim* rim=nullptr){
 if(!arm.continuousSkin)return 0.f;
 const auto rows=skinRows(arm);
 const int slot=openSkinSlot(arm);
 float depth=0.f;
 // Near the socket the upper sleeve already shares the coat seam. Sample
 // its rising edge farther along the arm to find the first touch.
 for(std::size_t row=4;row<=6;row++)for(float x=10.5f;x<=42.5f;x+=4.f){
  const float ink=skinTexel(slot,arm.view,{x,SkinBands[row]});
  if(ink<.35f)continue;
  const auto local=grassLocal(arm,skinVertex(rows[row],x));
  const float edge=local.y+.38f*std::max(0.f,std::abs(local.x)-22.f)+2.f*(1.f-ink);
  depth=std::max(depth,marsh_keeper_shoulder::CastHemEdge-edge);
 }
 if(!rim||depth<=0.f)return depth;
 for(std::size_t row=2;row<=6;row++)for(float x=10.5f;x<=42.5f;x+=4.f){
  const float ink=marsh_leech::ease((skinTexel(slot,arm.view,{x,SkinBands[row]})-.21f)/.48f);
  if(ink<=0.f)continue;
  const auto local=grassLocal(arm,skinVertex(rows[row],x));
  const float height=ink*std::clamp(25.f-.62f*local.y,12.f,37.f);
  for(std::size_t col=0;col<rim->size();col++){
   const float near=marsh_leech::ease(1.f-std::abs(RimColumns[col]-local.x)/23.f);
   (*rim)[col]=std::max((*rim)[col],height*near);
  }
 }
 return depth;
}
inline void poseCastHem(Sleeve& arm,float phase,Vector2 rest,Vector2 heading){
 using namespace marsh_keeper_shoulder;
 arm.castingHem=true;
 arm.castSeat=castMossPress(phase).seat;
 const float settle=castHemSettle(phase);
 arm.brushSettle=settle;
 const int count=int(CastHemTrail.size());
 const auto weight=[&](int i){return i>=0&&i<count?CastHemTrail[i].weight:0.f;};
 // During lowering, bring the filtered sleeve contour back into step with the
 // arm. The sewn strips reach the coat before the loose edges come to rest.
 const int first=settle>0.f?-CastHemSeamLead:0;
 for(int i=first;i<count;i++){
  const float raising=(1.f-settle)*weight(i);
  const float sewn=raising+settle*weight(i+CastHemSeamLead);
  const float fringe=raising+settle*weight(i+CastHemFringeLead);
  const float overall=.5f*(sewn+fringe);
  if(overall<=0.f)continue;
  const float samplePhase=phase-i*CastHemTrail[1].lag;
  if(samplePhase<0.f)continue;
  const auto key=castMossPress(samplePhase);
  if(key.lift<=0.f)continue;
  Sleeve sample=arm;
  if(i!=0){
   const auto pose=rootsGesture(samplePhase);
   float upper=rest.x,lower=rest.y,upperScale=1.f,lowerScale=1.f;
   rootCastLink(pose.upper,pose.spread,pose.weight,heading,arm.side,upper,upperScale);
   rootCastLink(pose.lower,.28f*pose.spread,pose.weight,heading,arm.side,lower,lowerScale);
   const auto elbow=rotate({arm.side*3.f*arm.width,36.f*upperScale},upper);
   const auto wrist=rotate({arm.side*arm.width,37.f*lowerScale},lower);
   sample.elbow={arm.shoulder.x+elbow.x,arm.shoulder.y+elbow.y};
   sample.cuff={sample.elbow.x+wrist.x,sample.elbow.y+wrist.y};
  }
  MossRim rim{};
  const float depth=castHemDepth(sample,&rim);
  const float support=castHemPressure(depth);
  const float lift=key.lift*support;
  arm.coverBlend+=overall*key.cover*marsh_leech::ease(depth/3.5f);
  arm.canopyLift+=overall*lift;
  arm.brushReach+=overall*key.curl*support;
  for(std::size_t col=0;col<rim.size();col++){
   const float loose=marsh_leech::ease(std::abs(RimColumns[col])/RimColumns.back());
   arm.castRim[col]+=interpolate(sewn,fringe,loose)*lift*rim[col];
  }
 }
 arm.mossPressure=arm.canopyLift;
 arm.tipPressure=arm.brushReach;
}
inline Vector2 grassPoint(const Sleeve& arm,Vector2 at){
 return {arm.shoulder.x+arm.coatAxis.x*at.x-arm.coatAxis.y*at.y,
         arm.shoulder.y+arm.coatAxis.y*at.x+arm.coatAxis.x*at.y};
}
inline Vector2 grassUV(const GrassCard& card,Vector2 local){
 const float y=local.y+GrassOrigin.y;
 for(std::size_t row=0;row+1<GrassRows.size();row++){
  const auto a=card.ribs[row],b=card.ribs[row+1];
  if(y>b.y)continue;
  const float t=(y-a.y)/(b.y-a.y);
  return {local.x+GrassOrigin.x-interpolate(a.x,b.x,t),interpolate(GrassRows[row],GrassRows[row+1],t)};
 }
 return {-1.f,-1.f};
}

inline float rimLift(const MossRim& rim,float x){
 const float index=std::clamp((x-RimColumns.front())/(RimColumns[1]-RimColumns[0]),0.f,float(rim.size()-1));
 const int col=std::min(int(index),int(rim.size()-2));
 return interpolate(rim[col],rim[col+1],index-col);
}
inline float rimPin(const Sleeve& arm){return arm.castingHem?-24.f:arm.walkingHem?0.f:-4.f;}
inline float rimFreeEdge(const Sleeve& arm){return arm.castingHem?24.f:17.f;}
inline float mossLayerLift(const Sleeve& arm,int layer,float rise){
 if(arm.walkingHem){
  if(layer==3)return 0.f;
  // Each lock rises together. The strands at the outer edge trail the
  // centre by a fraction of a step instead of passing a wave across it.
  const float lag=std::abs(marsh_keeper_shoulder::MossBlades[layer].x)/20.f;
  // The ends project past the sleeve contact. Give them a longer arc
  // and carry the entire last section rigidly from the 17 px mark.
  constexpr float tipReach=1.25f;
  return tipReach*interpolate(rise,arm.brushReach,lag);
 }
 return layer!=3||arm.striking?rise:arm.castingHem?.88f*rise:0.f;
}
inline float carryRim(const Sleeve& arm,float y,float lift){
 const float root=rimPin(arm);
 return lift*(arm.striking?1.f:std::clamp((y-root)/(rimFreeEdge(arm)-root),0.f,1.f));
}
inline float releaseRim(const Sleeve& arm,float y,float lift){
 const float edge=rimFreeEdge(arm);
 if(arm.striking||y>=edge-lift)return y+lift;
 const float root=rimPin(arm);
 return y+std::max(0.f,y-root)*lift/(edge-root-lift);
}
struct MossContact {Vector2 upper,wrist;float direction,lean,load;MossRim rim;};
inline MossContact mossContact(const Sleeve& arm){
 const auto upper=grassLocal(arm,arm.elbow),wrist=grassLocal(arm,arm.cuff);
 if(arm.walkingHem){
  // One contact height across a blade. The projected elbow controls
  // only the slight rotation of the hanging ends, never the lift.
  MossContact contact{upper,wrist,0.f,-.010f*arm.brushReach*upper.x/21.f,
                      std::max(arm.canopyLift,arm.brushReach),{}};
  contact.rim.fill(arm.canopyLift);
  return contact;
 }
 const float elbowSide=upper.x/std::max(.01f,std::hypot(upper.x,upper.y));
 const float wristSide=wrist.x/std::max(.01f,std::hypot(wrist.x,wrist.y));
 const float swing=std::clamp((elbowSide+.30f*wristSide+.18f*arm.outward)/.72f,-1.f,1.f);
 // At contact the fist crosses the shoulder line. The moss stays rooted
 // on the same side of the collar even as the arm reverses direction.
 const float root=arm.striking?.70f*marsh_leech::ease((std::abs(arm.outward)-.1f)/.72f):0.f;
 const float direction=interpolate(swing,arm.outward,root);
 const float endOn=arm.striking?0.f:.58f*(1.f-marsh_leech::ease(std::abs(arm.outward)/.36f));
 const float lean=std::clamp(-.92f*arm.outward-(.18f+endOn)*direction,-1.f,1.f);
 const float load=marsh_leech::ease(std::max(arm.mossPressure,arm.tipPressure)/.48f)*(.68f+.32f*arm.canopyLift);
 MossContact contact{upper,wrist,direction,lean,arm.striking||arm.coverBlend>0.f?load:0.f,{}};
 if(arm.castingHem){
  contact.lean=std::clamp(-.20f*arm.outward-.24f*direction,-.44f,.44f);
  const auto& contour=arm.castRim;
  for(std::size_t i=0;i<contour.size();i++)
   contact.rim[i]=.70f*contour[i]+.15f*(contour[i==0?i:i-1]+contour[std::min(i+1,contour.size()-1)]);
  return contact;
 }
 if(!arm.continuousSkin||contact.load<=0.f||arm.canopyLift<=0.f)return contact;
 const auto& rig=marsh_keeper_shoulder::MossRim;
 const auto rows=skinRows(arm);
 const int slot=openSkinSlot(arm);
 // Work against the visible bark contour. A narrow part of the hem climbs
 // with the upper sleeve while the unpressed side and central seam stay put.
 for(std::size_t row=arm.striking?3:2;row<=6;row++){
  for(float x=10.5f;x<=42.5f;x+=4.f){
   const float ink=skinTexel(slot,arm.view,{x,SkinBands[row]});
   if(ink<.5f)continue;
   const auto at=grassLocal(arm,skinVertex(rows[row],x));
   const float crest=arm.striking?rig.crest:20.f;
   const float limit=arm.striking?rig.limit:9.5f;
   const float rise=std::clamp((crest-at.y)*rig.gain,0.f,limit);
   for(std::size_t col=0;col<contact.rim.size();col++){
    const float across=RimColumns[col];
    const float near=marsh_leech::ease(1.f-std::abs(across-at.x)/rig.contactSpan);
    contact.rim[col]=std::max(contact.rim[col],rise*near);
   }
  }
 }
 // Let the bend roll along the cloth. The opposite side above the stitch
 // remains rooted, including when a diagonal strike moves inward in view.
 const auto pressure=contact.rim;
 const float side=std::clamp(.86f*direction+.14f*arm.outward,-1.f,1.f);
 const float carrying=arm.canopyLift*marsh_leech::ease(std::max(arm.mossPressure,arm.tipPressure)/.55f);
 for(std::size_t col=0;col<pressure.size();col++){
  const float anchored=marsh_leech::ease((RimColumns[col]*side+8.f)/rig.core);
  const float previous=pressure[col==0?col:col-1],next=pressure[std::min(col+1,pressure.size()-1)];
  contact.rim[col]=anchored*carrying*(.68f*pressure[col]+.16f*(previous+next));
 }
 return contact;
}

inline GrassCard grassCard(const Sleeve& arm,int layer,const MossContact& contact){
 GrassCard card{(2*layer+(arm.side==KeeperLeftHand))*PartViews+arm.view,{}};
 if(layer==3||contact.load<=0.f){
  for(std::size_t row=1;row<GrassRows.size();row++)card.ribs[row].y=GrassRows[row];
  return card;
 }
 const auto& blade=marsh_keeper_shoulder::MossBlades[layer];
 if(arm.walkingHem){
  // Rigid short links pivot together below the sewn band. Keep the same
  // axes in grassUV so the pointer follows the painted tips.
  constexpr std::size_t hinge=4;
  const float pivot=GrassRows[hinge];
  const auto tangent=rotate({0.f,1.f},contact.lean*blade.compliance);
  for(std::size_t i=1;i<=hinge;i++)card.ribs[i].y=GrassRows[i];
  for(std::size_t i=hinge+1;i<GrassRows.size();i++){
   const float length=GrassRows[i]-pivot;
   card.ribs[i]={length*tangent.x,pivot+length*tangent.y};
  }
  return card;
 }
 const auto distance=[&](Vector2 a,Vector2 b){
  const float x=blade.x-a.x,y=blade.y-a.y,dx=b.x-a.x,dy=b.y-a.y;
  const float t=std::clamp((x*dx+y*dy)/std::max(.01f,dx*dx+dy*dy),0.f,1.f);
  return std::hypot(x-t*dx,y-t*dy);
 };
 // The contact front moves across the painted blades. Leaves behind it
 // release part of their load before the remaining ones start their return.
 const float touch=marsh_leech::ease(1.f-std::min(distance({},contact.upper),distance(contact.upper,contact.wrist))/25.f);
 const float across=std::clamp(.5f-blade.x*contact.direction/39.f,0.f,1.f);
 const float onset=.04f+.63f*across+blade.slack-.09f*touch;
 const float retreat=.13f+.56f*(1.f-across)+.045f*touch;
 const float trailing=1.f-(.66f-.24f*touch)*marsh_leech::ease((arm.brushReach-onset-.36f)/.47f);
 const float strength=contact.load*(.58f+.42f*touch)*blade.compliance*trailing;
 // The first span stays sewn to the coat. Successive short links give under
 // pressure and keep their length, so an intact painted patch never swings.
 for(std::size_t row=0;row+1<GrassRows.size();row++){
  const auto link=marsh_keeper_shoulder::MossLinks[row];
  const float pressed=marsh_leech::ease((arm.brushReach-onset-link.delay)/.41f);
  const float falling=1.f-marsh_leech::ease((arm.brushSettle-retreat-link.delay*.50f)/.30f);
  const float bend=contact.lean*std::min(1.44f,link.bend*strength*pressed*falling);
  const auto step=rotate({0.f,GrassRows[row+1]-GrassRows[row]},bend);
  card.ribs[row+1]={card.ribs[row].x+step.x,card.ribs[row].y+step.y};
 }
 return card;
}
inline GrassCard grassCard(const Sleeve& arm,int layer){return grassCard(arm,layer,mossContact(arm));}

inline int nextGrassView(const Sleeve& arm){
 return (arm.view+(arm.viewOffset>=0.f?1:-1)+PartViews)%PartViews;
}

inline bool tracksGrassEdge(const Sleeve& arm){
 return arm.walkingHem&&grassEdges.id&&barkStrip.id;
}

// Upper arm axis in the coat plane and lift of the contacting moss tips.
// Use the measured elbow, including its lateral offset in the painted cell.
inline Vector3 sleeveFrame(const Sleeve& arm,Vector2 upper){
 const float length=std::max(.001f,std::hypot(upper.x,upper.y));
 return {upper.x/length,upper.y/length,marsh_keeper_stride::SeatSupport*arm.canopyLift+
                                      marsh_keeper_stride::SeatTip*arm.brushReach};
}

inline float sleeveFringe(const Sleeve& arm,Vector2 local,Vector2 upper){
 const auto frame=sleeveFrame(arm,upper);
 constexpr auto& edge=marsh_keeper_stride::SleeveSeat;
 const float pos=std::clamp(local.x*frame.y-local.y*frame.x+16.f,0.f,32.f);
 const int i=std::min(int(pos),31);
 const float x=std::clamp((pos-16.f)*arm.side/8.f,-1.f,1.f);
 const auto lift=arm.tuftLift;
 const float rise=Lerp(lift.y,x<0.f?lift.x:lift.z,std::abs(x));
 const float tip=Lerp(edge[i],edge[i+1],pos-i)-Lerp(frame.z,rise,.8f);
 const float along=local.x*frame.x+local.y*frame.y;
 return 1.f-arm.walkYoke.w*marsh_leech::ease((along-tip+.65f)/1.30f);
}

inline float grassCoverage(const Sleeve& arm,Vector2 point){
 const float lift=grassLift(arm);
 if(!shoulderGrass.id||lift<=0.f||std::abs(point.x-arm.shoulder.x)>64.f||std::abs(point.y-arm.shoulder.y)>64.f)return 0.f;
 float coverage=0.f;
 const auto contact=mossContact(arm);
 const auto local=grassLocal(arm,point);
 // On a strike, trim the original cloth before its individual blades bend.
 // The clipped outline then travels with each blade, including in hit tests.
 const float yoke=arm.striking?1.f:yokeCoverage(arm,local,ShoulderLayer::Moss)*
                                    (tracksGrassEdge(arm)?sleeveFringe(arm,local,contact.upper):1.f);
 if(yoke<=0.f)return 0.f;
 const float rise=rimLift(contact.rim,local.x);
 for(int layer:GrassCover){
  if(layer*GrassSheetHeight>=shoulderGrass.height)continue;
  const auto card=grassCard(arm,layer,contact);
  const auto uv=grassUV(card,{local.x,releaseRim(arm,local.y,mossLayerLift(arm,layer,rise))});
  const float x=uv.x-.5f,y=uv.y-.5f;
  if(x<0||x>=GrassW-1||y<0||y>=GrassH-1)continue;
  const int ix=int(x),iy=int(y),w=shoulderGrass.width;
  const auto sample=[&](const std::vector<unsigned char>& channel,int tile){
   const int first=((tile/GrassCols)*GrassH+iy)*w+(tile%GrassCols)*GrassW+ix;
   const float a=interpolate(channel[first],channel[first+1],x-ix);
   const float b=interpolate(channel[first+w],channel[first+w+1],x-ix);
   return interpolate(a,b,y-iy);
  };
  float alpha;
  if(tracksGrassEdge(arm)){
   const auto next=card.tile-arm.view+nextGrassView(arm);
   const float d=interpolate(sample(grassDistances,card.tile),sample(grassDistances,next),std::abs(arm.viewOffset));
   alpha=std::clamp((d-127.5f)/16.f+.5f,0.f,1.f);
  }else{
   alpha=sample(grassAlpha,card.tile)/255.f;
   if(arm.striking)alpha*=yokeCoverage(arm,Vector2Subtract(uv,GrassOrigin),ShoulderLayer::Moss);
  }
  coverage+=(1.f-coverage)*lift*alpha*yoke;
 }
 return coverage;
}

struct Leg {
 Vector2 ankle,ground;
 float shinAngle,shinLength,footAngle,width,clearance,depth;
 int side,view;
};

inline Stride stepAt(float phase){
 const float key=(phase-std::floor(phase))*stride.size();
 const int i=int(key);
 const auto a=stride[i],b=stride[(i+1)%stride.size()];
 const float t=key-i;
 return {interpolate(a.advance,b.advance,t),interpolate(a.lift,b.lift,t),
         interpolate(a.knee,b.knee,t),interpolate(a.kneeLift,b.kneeLift,t),
         interpolate(a.pitch,b.pitch,t)};
}

inline std::array<Leg,2> legs(const ActorFrame& pose,const Surface& mesh){
 std::array<Leg,2> result{};
 const float yaw=(pose.bearing+pose.residual)*(2*PI/Facings);
 const float c=std::cos(yaw),s=std::sin(yaw);
 const auto axis=pose.travel.x!=0.f||pose.travel.y!=0.f?pose.travel:ActorFacing{c,s};
 const float depthScale=ActorGroundSquash*axis.y;
 const bool fallen=pose.clip==clips::Death;
 const auto action=fallen?fall::sample(fall::Keeper,pose.phase):std::array<float,6>{};
 const float weight=pose.gaitWeight;
 const float width=.79f+.21f*s*s;
 const float rear=std::clamp((-s-.38f)/.56f,0.f,1.f);
 const float heel=rear*rear*(3.f-2.f*rear);
 // Match the support to the rear heel as the directional paint covers the toes.
 const Vector2 sole=footInk.width>2*FootW?
  Vector2{6.f*c*width*(1.f-heel),interpolate(4.6f*s,3.f,heel)}:Vector2{0,7.8f};
 for(int side:{-1,1}){
  const int index=(side+1)/2;
  const float depth=-side*c;
  const auto joints=legJoints(mesh,side,c,s);
  auto planted=pose.melee||pose.rootCast?mesh.planted[index]:joints;
  if(fallen)planted.ankle.y=interpolate(joints.ankle.y,mesh.planted[index].ankle.y,action[2]);
  const auto step=stepAt(pose.gaitPhase+(side>0?.5f:0.f));
  const float clearance=step.lift*weight;
  const Vector2 ankle{planted.ankle.x+axis.x*step.advance*weight,
                      planted.ankle.y+depthScale*step.advance*weight-clearance};
  const Vector2 kneeMotion{axis.x*step.knee*weight,(depthScale*step.knee-step.kneeLift)*weight};
  float angle=std::atan2(joints.knee.x+kneeMotion.x-ankle.x,ankle.y-joints.knee.y-kneeMotion.y);
  const float length=std::max(4.f,std::hypot(planted.knee.x+kneeMotion.x-ankle.x,
                                            ankle.y-planted.knee.y-kneeMotion.y));
  if(pose.melee){
   // During a deep lean the outer knee used to reach into an oversized
   // fold. Keep the ankle planted and rotate the shin a little inwards
   // as its upper end approaches the side of the fitted coat.
   const auto pivot=mesh.vertex[(Divisions/2)*(Side+1)];
   const float roll=std::atan2(mesh.vertex[1].y-mesh.vertex[0].y,mesh.vertex[1].x-mesh.vertex[0].x);
   const float hip=(ankle.x-pivot.x)*std::cos(roll)+(ankle.y-pivot.y)*std::sin(roll);
   const float radius=length*(23.f/26.f);
   const float socket=hip+radius*std::sin(angle-roll);
   const float excess=std::max(0.f,std::abs(socket)-24.f);
   if(excess>0.f){
    const float limit=std::copysign(24.f+1.5f*excess/(1.5f+excess),socket);
    const float bend=std::asin(std::clamp((limit-hip)/radius,-1.f,1.f));
    angle=interpolate(angle,roll+bend,marsh_leech::ease(std::abs(keeperStrike(pose.phase).lean)/8.f));
   }
  }
  const float groundAngle=step.pitch*c*weight;
  const float footAngle=fallen?interpolate(groundAngle,angle,action[0]):groundAngle;
  const auto contact=rotate(sole,footAngle);
  result[index]={ankle,{ankle.x+contact.x,ankle.y+contact.y+clearance},angle,
                 length/26.f,footAngle,width,clearance,depth,side,partView(pose)};
 }
 if(result[0].depth>result[1].depth)std::swap(result[0],result[1]);
 return result;
}

inline float coverage(const Leg& leg,int part,Vector2 point){
 const auto offset=rotate({point.x-leg.ankle.x,point.y-leg.ankle.y},-(part?leg.footAngle:leg.shinAngle));
 const float x=19.5f+offset.x/leg.width,y=39.5f+offset.y/(part?1.f:leg.shinLength);
 return partCoverage(footInk,footAlpha,FootW,FootH,leg.view,leg.side,part,x,y);
}
}

namespace toad {
struct Leg {
 std::array<Vector2,3> at;
 std::array<float,3> angle;
 float depth;
 bool front=false;
 Vector2 sole{};
 float support=0.f;
 Vector2 palmAcross{},palmAlong{};
 bool mirrorPalm=false;
 float footEnd=PartH;
};

struct PawPlane {Vector2 across,along;};
inline PawPlane pawPlane(float c,float s,float splay,float tilt){
 const float magnitude=std::sqrt(1+splay*splay);
 const float ahead=(c+splay*s)/magnitude,depth=(s-splay*c)/magnitude;
 return {{depth,-ActorGroundSquash*ahead},{ahead,ActorGroundSquash*depth+tilt}};
}

inline float supportEase(float x){
 const float t=std::clamp(x,0.f,1.f);
 return t*t*(3-2*t);
}

// At the rear the heel hides the digits in the forward part of the flat card.
inline float rearPawOcclusion(float s){return supportEase((-s-.90f)/.08f);}

inline float footAngle(float c,float s,float side,float pitch,float lift,Vector2 shin){
 const float forward=.72f*std::sin(pitch),outward=side*.16f*std::abs(forward);
 const Vector2 toe{c*forward+s*outward,.40f+.46f*std::cos(pitch)+.16f*(s*forward-c*outward)};
 const float length=std::hypot(toe.x,toe.y);
 const Vector2 axis{toe.x/length,toe.y/length};
 // Preserve the drawn top of the paw as the shin folds around the ankle.
 const float down=std::max(.31f,shin.y),guideLength=std::hypot(shin.x,down);
 const float t=std::clamp((lift-1.f)/9.f,0.f,1.f);
 const float follow=t*t*(3-2*t)*.56f;
 return std::atan2(-interpolate(axis.x,shin.x/guideLength,follow),interpolate(axis.y,down/guideLength,follow));
}

inline std::array<Leg,2> legs(const ActorFrame& pose,const Surface& mesh){
 const auto gait=sampleAt(clips::Walk,pose.gaitPhase);
 const float yaw=(pose.bearing+pose.residual)*(2*PI/Facings);
 const float c=std::cos(yaw),s=std::sin(yaw),weight=pose.gaitWeight;
 const float rear=std::max(0.f,-s)*std::max(0.f,-s);
 const bool dying=pose.clip==clips::Death;
 const float loose=dying?fall::sample(fall::Toad,pose.phase)[2]:0.f;
 const float occlusion=rearPawOcclusion(s)*(1.f-.90f*loose);
 const float footEnd=hindDorsal?Pivot.y+interpolate(15.f,5.4f,occlusion):float(PartH);
 std::array<Leg,2> result{};
 for(int i=0;i<2;i++){
  const float side=float(2*i-1);
  const auto rest=keys[0][i],a=keys[gait.a][i],b=keys[gait.b][i];
  const float advance=weight*interpolate(a.advance,b.advance,gait.t);
  const float lift=weight*interpolate(a.lift,b.lift,gait.t);
  const float pitch=interpolate(rest.pitch,interpolate(a.pitch,b.pitch,gait.t),weight);
  const Vector2 hip=keeper::pointOnBody(mesh,{70-23*c+side*17*s,64+.22f*(-23*s-side*17*c)},0);
  Vector2 ankle{(advance-27)*c+side*18*s,
                83+.23f*(-27*s-side*18*c)+advance*s*ActorGroundSquash-lift-turn::AnchorY[0]};
  // Leave room for the folded shins even when the rear feet project onto
  // their hips head-on. The bend direction then stays continuous on turns.
  Vector2 span{ankle.x-hip.x,std::max(8.f,ankle.y-hip.y)};
  float support=0.f;
  Vector2 soleOffset{};
  PawPlane plane{};
  if(hindDorsal){
   const float phase=pose.gaitPhase-i*.018f;
   const float step=phase-std::floor(phase);
   const float stance=step<.5f?1-supportEase((step-.18f)/.16f):supportEase((step-.72f)/.13f);
   support=pose.clip==clips::Walk||dying?interpolate(1.f,stance,weight):0.f;
   const float splay=side*(interpolate(.32f-.10f*rear,.68f-.22f*rear,support)+.94f*loose)*(1.f-.86f*occlusion);
   const float tip=(1.f-support)*(.11f+.13f*std::sin(pitch));
   plane=pawPlane(c,s,splay,tip);
   const float pad=9.5f-(2.75f*rear+2.f*occlusion)*support;
   soleOffset={pad*plane.along.x,pad*plane.along.y};
   if(support>0.f){
    // The fall opens each paw out in the ground plane while the hip drops.
    const float travel=(step<.5f?step:step-1.f)*weight*PeatToadHopCycle/actorScale(0);
    const float lateral=side*(22.f+11.5f*rear);
    const float out=side*(26.f+3.f*side*pose.fallSide)*loose;
    const float back=-20.f-(9.f-3.f*side*pose.fallSide)*loose;
    const Vector2 ground{(back-travel)*c+(lateral+out)*s,
      86.5f+.23f*(back*s-lateral*c)-(travel*s+out*c)*ActorGroundSquash-turn::AnchorY[0]};
    span={interpolate(span.x,ground.x-soleOffset.x-hip.x,support),
          interpolate(span.y,ground.y-soleOffset.y-hip.y,support)};
   }
  }
  const float reach=std::hypot(span.x,span.y);
  const Vector2 axis=reach>.001f?Vector2{span.x/reach,span.y/reach}:Vector2{0,1};
  const float length=std::clamp(reach,Shin-Thigh+.25f,Thigh+Shin-.25f);
  const float along=(Thigh*Thigh-Shin*Shin+length*length)/(2*length);
  const float bend=-side*std::sqrt(Thigh*Thigh-along*along);
  const Vector2 knee{hip.x+along*axis.x+bend*axis.y,hip.y+along*axis.y-bend*axis.x};
  ankle={hip.x+axis.x*length,hip.y+axis.y*length};
  const Vector2 shin{(ankle.x-knee.x)/Shin,(ankle.y-knee.y)/Shin};
  result[i]={{hip,knee,ankle},{std::atan2(hip.x-knee.x,knee.y-hip.y),
     std::atan2(-shin.x,shin.y),hindDorsal?std::atan2(-plane.along.x,plane.along.y):
     footAngle(c,s,side,pitch,lift,shin)},-side*c,false,
     {ankle.x+soleOffset.x,ankle.y+soleOffset.y},support,plane.across,plane.along,side>0.f,footEnd};
 }
 if(result[0].depth>result[1].depth)std::swap(result[0],result[1]);
 return result;
}

inline std::array<Leg,2> frontLegs(const ActorFrame& pose,const Surface& mesh){
 const float tick=(pose.gaitPhase-std::floor(pose.gaitPhase))*frontKeyCount;
 const int first=int(tick),next=(first+1)%frontKeyCount;
 const float yaw=(pose.bearing+pose.residual)*(2*PI/Facings);
 const float c=std::cos(yaw),s=std::sin(yaw);
 const bool dying=pose.clip==clips::Death;
 const float loose=dying?fall::sample(fall::Toad,pose.phase)[2]:0.f;
 std::array<Leg,2> legs{};
 for(int i=0;i<2;i++){
  const float side=float(2*i-1);
  const auto a=frontKeys[first][i],b=frontKeys[next][i],rest=frontKeys[0][i];
  const auto sample=[&](float FrontStep::*value){
   return interpolate(rest.*value,interpolate(a.*value,b.*value,tick-first),pose.gaitWeight);
  };
  const float reach=sample(&FrontStep::reach),spread=side*sample(&FrontStep::spread);
  const float drop=sample(&FrontStep::drop),lead=sample(&FrontStep::lead);
  const float swing=15+.31f*(reach-7);
  const Vector2 shoulder=keeper::pointOnBody(mesh,{70+swing*c+side*17*s,63+.23f*(swing*s-side*17*c)},0);
  Vector2 span{c*reach+s*spread,drop+.12f*(s*reach-c*spread)};
  const Vector2 airToes{c*lead+side*3*s,std::max(4.f,sample(&FrontStep::toeDrop)+.23f*(s*lead-c*side*3))};
  const float phase=pose.gaitPhase-i*.018f;
  const float step=phase-std::floor(phase);
  const float layDown=frontDorsal?.59f:.62f;
  const float release=frontDorsal?.197f:.181f;
  const float stance=step<.5f?1-supportEase((step-.025f)/release):supportEase((step-layDown)/(.785f-layDown));
  const float support=pose.clip==clips::Walk||dying?interpolate(1.f,stance,pose.gaitWeight):0.f;
  const Vector2 landToes{c+side*.34f*s,.10f+.34f*std::max(0.f,s)-.05f*side*c};
  const float airLength=std::hypot(airToes.x,airToes.y),landLength=std::hypot(landToes.x,landToes.y);
  float angle=std::atan2(-interpolate(airToes.x/airLength,landToes.x/landLength,support),
                         interpolate(airToes.y/airLength,landToes.y/landLength,support));
  Vector2 soleOffset=keeper::rotate({1.8f*std::sin(angle),8.f},angle),across{},alongPaw{};
  if(frontDorsal){
   const float splay=side*(interpolate(.15f,.34f,support)+(1.34f+.16f*side*pose.fallSide)*loose);
   // The top of the paw stays up. Rotate it in the ground plane, with
   // the handedness of the painted digits preserved through every turn.
   const auto plane=pawPlane(c,s,splay,(1-support)*.019f*sample(&FrontStep::toeDrop));
   across=plane.across;alongPaw=plane.along;
   // Put the pad of the longest painted digit at the support point.
   soleOffset={12.5f*alongPaw.x,12.5f*alongPaw.y};
   angle=std::atan2(-alongPaw.x,alongPaw.y);
  }
  if(support>0.f){
   // During stance the pad stays on one projected ground point as the body advances.
   const float elapsed=interpolate(.22f,(step<.5f?step+1.f:step)-.78f,pose.gaitWeight);
   const float travel=elapsed*PeatToadHopCycle/actorScale(0);
   const float lateral=side*22.f,out=side*(27.f+3.f*side*pose.fallSide)*loose;
   const float ahead=38.f-(4.f+3.f*side*pose.fallSide)*loose;
   const float away=std::max(0.f,-s);
   const float toesAway=frontDorsal?3.f*std::max(0.f,(.34f*side*c-s)/std::sqrt(1.1156f)):0.f;
   const Vector2 ground{(ahead-travel)*c+(lateral+out)*s,
     88.5f-(frontDorsal?13.2f:2.f)*away-toesAway+.23f*(ahead*s-lateral*c)
       -(travel*s+out*c)*ActorGroundSquash-turn::AnchorY[0]};
   span={interpolate(span.x,ground.x-soleOffset.x-shoulder.x,support),
         interpolate(span.y,ground.y-soleOffset.y-shoulder.y,support)};
  }
  const float distance=std::hypot(span.x,span.y);
  constexpr float minReach=Forearm-UpperArm+.4f,maxReach=UpperArm+Forearm-.6f;
  const float load=support*support;
  const float cushion=3.2f*(frontDorsal?1.f-load*load:1.f),shortReach=maxReach-cushion;
  const float t=std::clamp((distance-shortReach)/std::max(.001f,2*cushion),0.f,1.f);
  const float airReach=distance<shortReach?distance:shortReach+cushion*t*(2-t);
  const float length=std::clamp(frontDorsal?airReach:interpolate(airReach,distance,support),minReach,maxReach);
  const Vector2 axis=distance>.001f?Vector2{span.x/distance,span.y/distance}:Vector2{0,1};
  const float along=(UpperArm*UpperArm-Forearm*Forearm+length*length)/(2*length);
  const float bend=side*std::sqrt(UpperArm*UpperArm-along*along);
  const Vector2 elbow{shoulder.x+along*axis.x+bend*axis.y,shoulder.y+along*axis.y-bend*axis.x};
  const Vector2 wrist{shoulder.x+axis.x*length,shoulder.y+axis.y*length};
  const float depth=std::clamp(-side*c+.50f*s,-1.f,1.f);
  legs[i]={{shoulder,elbow,wrist},{std::atan2(shoulder.x-elbow.x,elbow.y-shoulder.y),
    std::atan2(elbow.x-wrist.x,wrist.y-elbow.y),angle},depth,true,
    {wrist.x+soleOffset.x,wrist.y+soleOffset.y},support,across,alongPaw,side<0.f};
 }
 if(legs[0].depth>legs[1].depth)std::swap(legs[0],legs[1]);
 return legs;
}

inline float coverage(const Leg& leg,int part,Vector2 point){
 const auto origin=leg.at[part];
 const Vector2 d{point.x-origin.x,point.y-origin.y};
 auto p=keeper::rotate(d,-leg.angle[part]);
 if(part==2&&(leg.front?frontDorsal:hindDorsal)){
  const auto a=leg.palmAcross,b=leg.palmAlong;
  const float det=a.x*b.y-a.y*b.x;
  p={(b.y*d.x-b.x*d.y)/det,(a.x*d.y-a.y*d.x)/det};
  if(leg.mirrorPalm)p.x=-p.x;
  if(Pivot.y+p.y>=leg.footEnd)return 0.f;
 }
 const float x=2*(Pivot.x+p.x)-.5f,y=2*(Pivot.y+p.y)-.5f;
 if(x<0||x>=2*PartW-1||y<0||y>=2*PartH-1)return 0;
 const int ix=int(x),iy=int(y);
 const auto& mask=leg.front?frontAlpha:alpha;
 const auto get=[&](int dx,int dy){return mask[(iy+dy)*(6*PartW)+2*PartW*part+ix+dx];};
 return interpolate(interpolate(get(0,0),get(1,0),x-ix),
                    interpolate(get(0,1),get(1,1),x-ix),y-iy)/255.f;
}

template<class Visit>inline void corners(const Leg& leg,Visit visit){
 for(int part=0;part<3;part++){
  const bool planar=part==2&&(leg.front?frontDorsal:hindDorsal);
  const float end=part==2?leg.footEnd:float(PartH);
  for(Vector2 corner:{Vector2{0,0},Vector2{0,end},Vector2{PartW,end},Vector2{PartW,0}}){
   const Vector2 local{corner.x-Pivot.x,corner.y-Pivot.y};
   auto p=keeper::rotate(local,leg.angle[part]);
   if(planar)
    p={leg.palmAcross.x*local.x+leg.palmAlong.x*local.y,leg.palmAcross.y*local.x+leg.palmAlong.y*local.y};
   const float texX=planar&&leg.mirrorPalm?PartW-corner.x:corner.x;
   const float u=(PartW*part+texX)/(3*PartW);
   visit(Vector2{leg.at[part].x+p.x,leg.at[part].y+p.y},u,corner.y/PartH);
  }
 }
}
template<class Project>inline void draw(const Leg& leg,Color tint,Project project){
 rlCheckRenderBatchLimit(12);rlSetTexture(leg.front?frontInk.id:limbInk.id);rlBegin(RL_QUADS);
 rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 corners(leg,[&](Vector2 v,float u,float w){
  const auto at=project(v);
  rlTexCoord2f(u,w);rlVertex2f(at.x,at.y);
 });
 rlEnd();rlSetTexture(0);
}
}

inline std::array<clips::Foot,2> supports(const ActorFrame& p){
 if(rigs[p.species].marks.empty())return {};
 const auto& mesh=surface(p);
 if(p.species!=3||!keeper::footInk.id||p.clip==clips::Death)return mesh.feet;
 const auto legs=keeper::legs(p,mesh);
 std::array<clips::Foot,2> feet{};
 for(int i=0;i<2;i++)feet[i]={legs[i].ground.x,legs[i].ground.y,9.f-.48f*legs[i].clearance};
 if(feet[0].x>feet[1].x)std::swap(feet[0],feet[1]);
 return feet;
}
inline Vector2 lightCore(const ActorFrame& p){return rigs[p.species].marks.empty()?Vector2{}:surface(p).light;}
inline float registeredAlpha(const ActorFrame& pose,float x,float y){
 const auto& rect=viewRect(pose);
 const auto& page=viewPainting(pose).pages[rect.page];
 x=std::clamp(x-rect.left-.5f,0.f,float(rect.w-1));
 y=std::clamp(y-rect.top-.5f,0.f,float(rect.h-1));
 const int ix=int(x),iy=int(y),jx=std::min(ix+1,rect.w-1),jy=std::min(iy+1,rect.h-1);
 const auto at=[&](int px,int py){return page.alpha.at(rect.x+px,rect.y+py);};
 return interpolate(interpolate(at(ix,iy),at(jx,iy),x-ix),interpolate(at(ix,jy),at(jx,jy),x-ix),y-iy)/255.f;
}
inline float bodyCoverage(const ActorFrame& pose,const Surface& mesh,Vector2 point,Vector2* cell=nullptr){
 if(!CheckCollisionPointRec(point,mesh.bounds))return 0.f;
 const auto sample=[&](Vector2 xy){
  xy.x=mesh.toPaint(xy.x);
  if(cell)*cell=xy;
  return registeredAlpha(pose,xy.x,xy.y);
 };
 const bool baked=walkingIndex(pose)>=0;
 // A falling wisp still uses the padded walk cell, but its tendrils have
 // left the rectangular grid. Follow the same triangles as drawSurface.
 if(baked&&pose.clip==clips::Walk)return sample({point.x-mesh.bounds.x,point.y-mesh.bounds.y});
 const float pad=baked?2*WalkMargin:0;
 auto inTriangle=[&](int a,int b,int c){
  const auto va=mesh.vertex[a],vb=mesh.vertex[b],vc=mesh.vertex[c];
  const float bx=vb.x-va.x,by=vb.y-va.y,cx=vc.x-va.x,cy=vc.y-va.y,det=bx*cy-by*cx;
  if(det>=-.00001f)return -1.f;
  const float dx=point.x-va.x,dy=point.y-va.y;
  const float wb=(dx*cy-dy*cx)/det,wc=(bx*dy-by*dx)/det,wa=1-wb-wc;
  if(std::min({wa,wb,wc})<-.000002f)return -1.f;
  const float u=(a%Side*wa+b%Side*wb+c%Side*wc)/Divisions;
  const float v=(a/Side*wa+b/Side*wb+c/Side*wc)/Divisions;
  return sample({u*(turn::CellW[pose.species]+pad),v*(turn::CellH[pose.species]+pad)});
 };
 for(int row=0;row<Divisions;row++)for(int col=0;col<Divisions;col++){
  const int a=row*Side+col,b=a+Side,c=b+1,d=a+1;
  const auto& v=mesh.vertex;
  if(point.y<std::min({v[a].y,v[b].y,v[c].y,v[d].y})||point.x<std::min({v[a].x,v[b].x,v[c].x,v[d].x})||
     point.y>std::max({v[a].y,v[b].y,v[c].y,v[d].y})||point.x>std::max({v[a].x,v[b].x,v[c].x,v[d].x}))continue;
  const float top=inTriangle(a,b,c);
  if(top>=0.f)return top;
  const float bottom=inTriangle(a,c,d);
  if(bottom>=0.f)return bottom;
 }
 return 0.f;
}
inline float visibleBellAlpha(const ActorFrame& pose,const Surface& mesh,const keeper::BellPose& bell,Vector2 point){
 const float bronze=keeper::bellAlpha(bell,point);
 if(bronze<=0.f)return 0.f;
 Vector2 cell{};
 const float coat=bodyCoverage(pose,mesh,point,&cell);
 return bronze*(1.f-coat*(1.f-keeper::bellInFront(bell,cell)));
}
inline bool hitBody(const ActorFrame& pose,const Surface& mesh,Vector2 point){
 // Raylib's source-alpha blend writes coverage squared into a clear RGBA target.
 const float coverage=bodyCoverage(pose,mesh,point);
 return coverage*coverage>=8.f/255;
}
inline bool hit(const ActorFrame& pose,const Surface& mesh,Vector2 point){
 float bronze=0.f;
 if(pose.species==3&&bellPaint.texture.id){
  // Front and rear layers have the same combined silhouette.
  bronze=keeper::bellAlpha(keeper::bellPose(pose,mesh),point);
  if(bronze*bronze>=8.f/255)return true;
 }
 if(toad::articulated(pose)){
  const auto hitsLeg=[&](const auto& limbs){
   for(const auto& leg:limbs){
    float opacity=0;
    for(int part=0;part<3;part++)opacity+=toad::coverage(leg,part,point)*(1-opacity);
    if(opacity*opacity>=8.f/255)return true;
   }
   return false;
  };
  if(hitsLeg(toad::legs(pose,mesh))||(toad::frontInk.id&&hitsLeg(toad::frontLegs(pose,mesh))))return true;
 }
 if(pose.species==3&&keeper::ink.id)for(const auto& arm:keeper::sleeves(pose,mesh)){
  const float upper=keeper::coverage(arm,0,point),lower=keeper::coverage(arm,1,point);
  const float sleeve=(lower+upper*(1-lower))*keeper::yokeCoverage(arm,keeper::grassLocal(arm,point),keeper::ShoulderLayer::Wood);
  const float opacity=sleeve+(1.f-sleeve)*keeper::grassCoverage(arm,point);
  if(opacity*opacity>=8.f/255)return true;
 }
 if(pose.species==3&&keeper::footInk.id)for(const auto& leg:keeper::legs(pose,mesh)){
  const float shin=keeper::coverage(leg,0,point),foot=keeper::coverage(leg,1,point);
  const float opacity=foot+shin*(1-foot);
  if(opacity*opacity>=8.f/255)return true;
 }
 const float coverage=bronze+(1.f-bronze)*bodyCoverage(pose,mesh,point);
 return coverage*coverage>=8.f/255;
}
// Isolated reference draws without layer metadata use the complete grid.
struct BodyLayers {
 int pass=0;
 Vector4 sockets{},bell{};
 Vector3 bellView{};
 const FoliagePose* leaves=nullptr;
};
template<class Project>inline void drawSurface(const ActorFrame& p,const Surface& mesh,Color tint,Project project,BodyLayers layers={}){
 const auto& [pass,sockets,bell,bellView,foliage]=layers;
 const auto& leaves=foliage?*foliage:FoliagePose{};
 const int walk=walkingIndex(p),index=walk>=0?walk:viewIndex(p);
 const auto& painting=viewPainting(p);
 const auto& rect=painting.views[index];
 const auto& texture=painting.pages[rect.page].texture;
 const auto* cells=foliage&&painting.occupancy.size()==painting.views.size()?&painting.occupancy[index]:nullptr;
 const float pad=walk>=0?2*WalkMargin:0;
 const float w=turn::CellW[p.species]+pad,h=turn::CellH[p.species]+pad;
 std::array<Vector2,Vertices> points;
 std::array<float,Side> us,vs;
 for(int i=0;i<Side;i++){
  us[i]=(rect.x-rect.left+mesh.toPaint(w*i/Divisions))/texture.width;
  vs[i]=(rect.y-rect.top+h*i/Divisions)/texture.height;
 }
 for(int i=0;i<Vertices;i++)points[i]=project(mesh.vertex[i]);
 rlCheckRenderBatchLimit(Divisions*Divisions*4);rlSetTexture(texture.id);rlBegin(RL_QUADS);
 rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 auto emit=[&](int x,int y){const auto v=points[y*Side+x];rlTexCoord2f(us[x],vs[y]);rlVertex2f(v.x,v.y);};
 // Bell and swinging moss can add pigment outside the original silhouette.
 // Their shader windows are in posed space, not in the torso's UVs.
 const bool moving=pass>0&&leaves.motion.w>0.f;
 const float reach=moving?60.f/std::max(.0001f,leaves.view.x*std::hypot(leaves.axis.x,leaves.axis.y)):0.f;
 const float bronze=bell.w>0?42.f/std::max(.0001f,bellView.y):0.f;
 for(int y=0;y<Divisions;y++)for(int x=0;x<Divisions;x++){
  const float left=mesh.toPaint(w*x/Divisions),right=mesh.toPaint(w*(x+1)/Divisions);
  bool painted=!cells;
  if(cells){
   const int first=std::clamp(int(std::floor(left*Divisions/w)),0,Divisions-1);
   const int last=std::clamp(int(std::ceil(right*Divisions/w)),1,Divisions);
   painted=((*cells)[y]&((1u<<last)-(1u<<first)))!=0;
  }
  if(painted&&pass>0){
   // mantleAt is zero beyond 24.5 texels sideways or 40.7 below a socket.
   const float top=h*y/Divisions;
   auto fixed=[&](float u,float v){return right>=u-26&&left<=u+26&&top<=v+42;};
   painted=fixed(sockets.x,sockets.y)||fixed(sockets.z,sockets.w);
  }
  if(!painted){
   if(!moving&&!bronze)continue;
   const int i=y*Side+x;
   const auto a=points[i],b=points[i+1],c=points[i+Side],d=points[i+Side+1];
   auto spans=[&](float u,float v,float radius){
    return std::min({a.x,b.x,c.x,d.x})<=u+radius&&std::max({a.x,b.x,c.x,d.x})>=u-radius&&
           std::min({a.y,b.y,c.y,d.y})<=v+radius&&std::max({a.y,b.y,c.y,d.y})>=v-radius;
   };
   if(!(bronze&&spans(bell.x,bell.y,bronze))&&
      !(moving&&(spans(leaves.roots.x,leaves.roots.y,reach)||spans(leaves.roots.z,leaves.roots.w,reach))))continue;
  }
  emit(x,y);emit(x,y+1);emit(x+1,y+1);emit(x+1,y);
 }
 rlEnd();rlSetTexture(0);
}
enum class BarkSection { Whole, Shoulder, AgainstGrass, Swing };
inline float sleeveWrap(const keeper::Sleeve& arm){
 if(!arm.striking||!keeper::shoulderGrass.id)return 0.f;
 const Vector2 elbow{arm.elbow.x-arm.shoulder.x,arm.elbow.y-arm.shoulder.y};
 const Vector2 fore{arm.cuff.x-arm.elbow.x,arm.cuff.y-arm.elbow.y};
 const float along=std::clamp(-(elbow.x*fore.x+elbow.y*fore.y)/std::max(.01f,fore.x*fore.x+fore.y*fore.y),0.f,1.f);
 const float reach=std::hypot(elbow.x+along*fore.x,elbow.y+along*fore.y);
 return marsh_leech::ease((31.f-reach)/12.f)*marsh_leech::ease((arm.canopyCover-.22f)/.25f);
}
inline void bindSleeveTufts(const keeper::Sleeve& arm){
 const Vector4 tufts{arm.tuftLift.x,arm.tuftLift.y,arm.tuftLift.z,keeper::shoulderTufts.id?float(arm.side):0.f};
 SetShaderValue(bodyInk,inkSleeveTufts,&tufts,SHADER_UNIFORM_VEC4);
}
inline bool sleeveCarriesGrass(const keeper::Sleeve& arm){
 return 108.f*arm.canopyCover-2.f>arm.coveredTo-3.f||sleeveWrap(arm)>0.f;
}
template<class Project>inline void drawBarkArm(const keeper::Sleeve& arm,Color tint,Project project,BarkSection section=BarkSection::Whole){
 using namespace keeper;
 const int slot=openSkinSlot(arm);
 const float blend=-arm.side*arm.grip;
 SetShaderValue(bodyInk,inkGripBlend,&blend,SHADER_UNIFORM_FLOAT);
 const auto root=project(arm.shoulder),unit=project({arm.shoulder.x+1.f,arm.shoulder.y});
 const Vector4 socket{root.x,root.y,1.f/std::max(.001f,std::hypot(unit.x-root.x,unit.y-root.y)),0.f};
 SetShaderValue(bodyInk,inkSkinSocket,&socket,SHADER_UNIFORM_VEC4);
 bindSleeveTufts(arm);
 if(shoulderTufts.id)SetShaderValueTexture(bodyInk,inkGrassPaint,shoulderTufts);
 SetShaderValue(bodyInk,inkWalkYoke,&arm.walkYoke,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkWalkMantle,&arm.walkMantle,SHADER_UNIFORM_VEC3);
 if(arm.walkYoke.w>0.f)SetShaderValue(bodyInk,inkLeafAxis,&arm.coatAxis,SHADER_UNIFORM_VEC2);
 SetShaderValue(bodyInk,inkCastSeat,&arm.castSeat,SHADER_UNIFORM_FLOAT);
 const float boundary=arm.coveredTo,feather=std::clamp(78.f-boundary,0.f,1.25f);
 const bool distal=section==BarkSection::Swing||section==BarkSection::AgainstGrass;
 const float wrap=distal?sleeveWrap(arm):0.f;
 const bool carrying=distal&&sleeveCarriesGrass(arm);
 const float beneath=108.f*arm.canopyCover-2.f;
 if(section==BarkSection::AgainstGrass&&!carrying)return;
 const Vector4 division=section==BarkSection::Whole?Vector4{}:
                        Vector4{distal?boundary:-boundary,feather,section==BarkSection::Swing?beneath:-beneath,carrying?1.25f:0.f};
 SetShaderValue(bodyInk,inkBarkDivision,&division,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkBarkWrap,&wrap,SHADER_UNIFORM_FLOAT);
 if(arm.striking&&!shoulderGrass.id&&arm.mossPressure>0){
  const Vector4 leaves{arm.mossPressure,arm.tipPressure,arm.outward,
                       arm.side*marsh_leech::ease(arm.mossPressure/.18f)};
  const float facing=float(arm.view);
  SetShaderValue(bodyInk,inkArmLeaves,&leaves,SHADER_UNIFORM_VEC4);
  SetShaderValue(bodyInk,inkLeafAxis,&arm.coatAxis,SHADER_UNIFORM_VEC2);
  SetShaderValue(bodyInk,inkMossFacing,&facing,SHADER_UNIFORM_FLOAT);
  SetShaderValueTexture(bodyInk,inkMossStencil,skin);
 }
 const auto rows=skinRows(arm);
 const auto origin=skinOrigin(slot,arm.view);
 const Vector4 bounds{(origin.x+.5f)/skin.width,(origin.y+.5f)/skin.height,
                      (origin.x+SleeveW-.5f)/skin.width,(origin.y+SleeveH-.5f)/skin.height};
 SetShaderValue(bodyInk,inkLimits,&bounds,SHADER_UNIFORM_VEC4);
 rlCheckRenderBatchLimit(int(rows.size()-1)*8);rlSetTexture(skin.id);rlBegin(RL_QUADS);
 rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 const auto emit=[&](Vector2 v,float x,float y){
  const auto at=project(v);
  rlTexCoord2f((origin.x+x)/skin.width,(origin.y+y)/skin.height);rlVertex2f(at.x,at.y);
 };
 // Keep the original painted triangles in both passes as the exposed sleeve
 // advances from the palm to the upper arm. Its root stays under the fringe.
 for(std::size_t i=0;i+1<rows.size();i++){
  if(section==BarkSection::Shoulder&&SkinBands[i]>=boundary+feather)break;
  if(distal&&SkinBands[i+1]<=boundary-feather)continue;
  if(carrying&&section==BarkSection::Swing&&SkinBands[i+1]<=beneath-division.w)continue;
  if(section==BarkSection::AgainstGrass&&wrap==0.f&&SkinBands[i]>=beneath+division.w)break;
  for(float x:{0.f,26.f}){
   emit(skinVertex(rows[i],x),x,SkinBands[i]);emit(skinVertex(rows[i+1],x),x,SkinBands[i+1]);
   emit(skinVertex(rows[i+1],x+26),x+26,SkinBands[i+1]);emit(skinVertex(rows[i],x+26),x+26,SkinBands[i]);
  }
 }
 rlEnd();rlSetTexture(0);
}

template<class Project>inline void drawSleeve(const keeper::Sleeve& arm,Color tint,Project project){
 if(arm.continuousSkin){drawBarkArm(arm,tint,project);return;}
 constexpr int w=keeper::SleeveW,h=keeper::SleeveH;
 const float volume=1.f;
 SetShaderValue(bodyInk,inkSleeveVolume,&volume,SHADER_UNIFORM_FLOAT);
 rlCheckRenderBatchLimit(8);rlSetTexture(keeper::ink.id);rlBegin(RL_QUADS);
 rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 for(int part=0;part<2;part++){
  const auto origin=keeper::partOrigin(keeper::ink,w,h,arm.view,arm.side,part);
  const auto pivot=keeper::tilePivot(arm,part);
  const auto joint=part?arm.elbow:arm.shoulder;
  const float angle=part?arm.lowerAngle:arm.upperAngle;
  for(Vector2 corner:{Vector2{0,0},Vector2{0,h},Vector2{w,h},Vector2{w,0}}){
   const auto offset=keeper::rotate({(corner.x-pivot.x)*keeper::sleevePaintWidth(arm,part),
                                    (corner.y-pivot.y)*(part?arm.lowerScale:arm.upperScale)},angle);
   const auto at=project(Vector2{joint.x+offset.x,joint.y+offset.y});
   rlTexCoord2f((origin[0]+corner.x)/keeper::ink.width,(origin[1]+corner.y)/keeper::ink.height);
   rlVertex2f(at.x,at.y);
  }
 }
 rlEnd();rlSetTexture(0);
}

template<class Project>inline void drawStrikeSleeve(const keeper::Sleeve& arm,Color tint,int mode,Project project,float front=1.f,BarkSection section=BarkSection::Whole){
 Vector4 reveal{};
 Vector4 seam{};
 if(mode==0){
  const auto root=project(arm.shoulder),unit=project({arm.shoulder.x+1.f,arm.shoulder.y});
  const float scale=std::hypot(unit.x-root.x,unit.y-root.y);
  const auto& shade=melee_data::KeeperStrikeShoulderShade;
  reveal={front,-1.f,shade[0]*scale,shade[1]*scale};
  seam={root.x,root.y,0.f,0.f};
 }
 beginPartInk(mode,reveal,seam);
 if(arm.continuousSkin)drawBarkArm(arm,tint,project,section);
 else drawSleeve(arm,tint,project);
 EndShaderMode();
}

template<class Visit>inline void grassVertices(const keeper::Sleeve& arm,const keeper::MossContact& support,
                                              int rimColumns,Visit visit){
 using namespace keeper;
 for(int layer:GrassCover){
  if(layer*GrassSheetHeight>=shoulderGrass.height)continue;
  const auto card=grassCard(arm,layer,support);
  const bool sewnCrown=layer==3&&!arm.striking&&!arm.castingHem;
  const int columns=sewnCrown?1:rimColumns;
  const auto vertex=[&](std::size_t row,float column){
   const auto rib=card.ribs[row];
   const float x=std::clamp(column,rib.x-GrassOrigin.x,rib.x+GrassW-GrassOrigin.x);
   const float y=rib.y-GrassOrigin.y;
   const float lift=carryRim(arm,y,mossLayerLift(arm,layer,rimLift(support.rim,x)));
   visit(grassPoint(arm,{x,y-lift}),((card.tile%GrassCols)*GrassW+x-rib.x+GrassOrigin.x)/shoulderGrass.width,
                ((card.tile/GrassCols)*GrassH+GrassRows[row])/shoulderGrass.height);
  };
  const std::size_t step=layer==3&&!arm.castingHem?GrassRows.size()-1:1;
  for(std::size_t row=0;row+step<GrassRows.size();row+=step){
   float start=-100.f;
   for(int col=0;col<columns;col++){
    const float end=col==columns-1?100.f:RimColumns[col];
    // Both rows are clipped at the same coat coordinate. In each strip the
    // rim lift is affine, so hit testing can invert the warp on the same ink.
    const float left=std::min(card.ribs[row].x,card.ribs[row+step].x)-GrassOrigin.x;
    const float right=std::max(card.ribs[row].x,card.ribs[row+step].x)+GrassW-GrassOrigin.x;
    if(end>left&&start<right){
     vertex(row,start);vertex(row+step,start);vertex(row+step,end);vertex(row,end);
    }
    start=end;
   }
  }
 }
}

enum class CoatView {Complete, UnderSleeve, ShoulderYoke, WithoutStrikeGrass, WithoutSleeves, MantleOnly};
template<class Project>inline void drawShoulderGrass(const ActorFrame& pose,const keeper::Sleeve& arm,Color tint,float opacity,Project project,
                                                    int mode=0,const keeper::BellPose* posedBell=nullptr,CoatView view=CoatView::Complete){
 using namespace keeper;
 const auto support=mossContact(arm);
 // Hover, projected shadow and hit detection follow the same walking edge.
 const bool moving=tracksGrassEdge(arm);
 beginPartInk(mode);
 auto yoke=arm.walkYoke;
 if(arm.striking)yoke.w=1.f;
 SetShaderValue(bodyInk,inkWalkYoke,&yoke,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkWalkMantle,&arm.walkMantle,SHADER_UNIFORM_VEC3);
 if(mode==0||moving||arm.striking){
  Vector4 arc{};
  if(arm.striking)arc.w=-1.f; // Cut the moving hem in its resting coordinates.
  if(moving){
   const auto frame=sleeveFrame(arm,support.upper);
   bindSleeveTufts(arm);
   SetShaderValue(bodyInk,inkSleeveFrame,&frame,SHADER_UNIFORM_VEC3);
   const int next=nextGrassView(arm);
   arc={float((next%GrassCols-arm.view%GrassCols)*GrassW)/grassEdges.width,
        float((next/GrassCols-arm.view/GrassCols)*GrassH)/grassEdges.height,
        std::abs(arm.viewOffset),1.f+float(next-arm.view)/(2*PartViews)};
  }
  SetShaderValue(bodyInk,inkGrassArc,&arc,SHADER_UNIFORM_VEC4);
  bindBark(pose,mode);
  const auto& rect=viewRect(pose);
  const auto& paint=viewPainting(pose).pages[rect.page].texture;
  const float yaw=(pose.bearing+pose.residual)*(2.f*PI/Facings);
  const auto socket=sleeveSocket(pose,arm.side,std::cos(yaw));
  const Vector4 source{rect.x-rect.left+socket.x,rect.y-rect.top+socket.y,1.f/paint.width,1.f/paint.height};
  const Vector4 bounds{(rect.x+.5f)/paint.width,(rect.y+.5f)/paint.height,
                       (rect.x+rect.w-.5f)/paint.width,(rect.y+rect.h-.5f)/paint.height};
  SetShaderValue(bodyInk,inkLimits,&bounds,SHADER_UNIFORM_VEC4);
  SetShaderValue(bodyInk,inkGrassSource,&source,SHADER_UNIFORM_VEC4);
  const float toPaint=1.f/surface(pose).paintWidth;
  SetShaderValue(bodyInk,inkGrassToPaint,&toPaint,SHADER_UNIFORM_FLOAT);
  SetShaderValueTexture(bodyInk,inkGrassPaint,paint);
  const auto root=project(arm.shoulder),unit=project({arm.shoulder.x+1.f,arm.shoulder.y});
  const float inverseScale=1.f/std::max(.001f,std::hypot(unit.x-root.x,unit.y-root.y));
  const Vector4 contact{root.x,root.y,shoulderHem.id?inverseScale:0.f,arm.outward};
  constexpr MossRim fixedRidge{};
  const auto& liftedRidge=arm.castingHem?support.rim:fixedRidge;
  SetShaderValue(bodyInk,inkGrassContact,&contact,SHADER_UNIFORM_VEC4);
  SetShaderValueV(bodyInk,inkGrassRidgeLift,liftedRidge.data(),SHADER_UNIFORM_FLOAT,int(liftedRidge.size()));
  SetShaderValue(bodyInk,inkLeafAxis,&arm.coatAxis,SHADER_UNIFORM_VEC2);
  if(shoulderHem.id)SetShaderValueTexture(bodyInk,inkGrassHem,shoulderHem);
  if(mode==0&&bellPaint.texture.id&&view!=CoatView::MantleOnly){
   const auto bell=posedBell?*posedBell:bellPose(pose,surface(pose));
   const auto at=project(bell.anchor);
   bindBell({at.x,at.y,bell.angle,-1.f},{bell.heading,inverseScale,bell.opening},
            bell.cloak,{bell.socket.x-turn::AnchorX[3],bell.socket.y,
                        rect.x-rect.left+bell.socket.x,rect.y-rect.top+bell.socket.y});
  }
 }
 tint.a=static_cast<unsigned char>(std::lround(tint.a*opacity));
 const bool liftingEdge=std::any_of(support.rim.begin(),support.rim.end(),[](float height){return height>0.f;});
 const int rimColumns=liftingEdge&&!arm.walkingHem?int(RimColumns.size())+1:1;
 rlCheckRenderBatchLimit(int(4*rimColumns*GrassCover.size()*(GrassRows.size()-1)));rlSetTexture(moving?grassEdges.id:shoulderGrass.id);rlBegin(RL_QUADS);
 rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 grassVertices(arm,support,rimColumns,[&](Vector2 v,float u,float w){
  const auto at=project(v);
  rlTexCoord2f(u,w);rlVertex2f(at.x,at.y);
 });
 rlEnd();rlSetTexture(0);
 EndShaderMode();
}

template<class Visit>inline void footCorners(const keeper::Leg& leg,Visit visit){
 constexpr int w=keeper::FootW,h=keeper::FootH;
 for(int part=0;part<2;part++){
  const auto origin=keeper::partOrigin(keeper::footInk,w,h,leg.view,leg.side,part);
  const float angle=part?leg.footAngle:leg.shinAngle,stretch=part?1.f:leg.shinLength;
  for(Vector2 corner:{Vector2{0,0},Vector2{0,h},Vector2{w,h},Vector2{w,0}}){
   const auto offset=keeper::rotate({(corner.x-20.f)*leg.width,(corner.y-40.f)*stretch},angle);
   visit(Vector2{leg.ankle.x+offset.x,leg.ankle.y+offset.y},(origin[0]+corner.x)/keeper::footInk.width,(origin[1]+corner.y)/keeper::footInk.height);
  }
 }
}
template<class Project>inline void drawLeg(const keeper::Leg& leg,Color tint,Project project){
 rlCheckRenderBatchLimit(8);rlSetTexture(keeper::footInk.id);rlBegin(RL_QUADS);
 rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 footCorners(leg,[&](Vector2 v,float u,float w){
  const auto at=project(v);
  rlTexCoord2f(u,w);rlVertex2f(at.x,at.y);
 });
 rlEnd();rlSetTexture(0);
}

template<class Project>inline void drawLayers(const ActorFrame& p,const Surface& mesh,Color tint,int mode,Project project,
                                             CoatView view=CoatView::Complete){
 const bool articulated=p.species==3&&keeper::ink.id;
 float wholeDepth=0.f;
 if(articulated&&p.clip!=clips::Death){
  // Match the depth order at both clip boundaries before the action
  // takes over the sleeve pose.
  const float action=p.clip==clips::Walk?0.f:marsh_leech::ease(std::min(p.phase,1.f-p.phase)/.18f);
  wholeDepth=1.f-action;
 }
 const auto arms=articulated?keeper::sleeves(p,mesh):std::array<keeper::Sleeve,2>{};
 const bool drawSleeves=articulated&&view!=CoatView::WithoutSleeves&&view!=CoatView::MantleOnly;
 const keeper::Sleeve* strikeArm=nullptr;
 if(articulated&&p.melee&&melee_data::KeeperStrikeSleeveForeground)
  strikeArm=arms.front().side==p.punchSide?&arms.front():&arms.back();
 const auto lifting=strikeArm&&mode==0?keeperMantle(p.phase):melee_data::KeeperMantleKey{1.f,0.f};
 const bool supportedMoss=arms[0].coverBlend>0.f||arms[1].coverBlend>0.f;
 const bool movingMoss=articulated&&mode==0&&p.clip!=clips::Death&&
                       (supportedMoss||p.gaitWeight>0.f||(strikeArm&&(strikeArm->mossPressure>0.f||strikeArm->tipPressure>0.f)));
 const bool splitMantle=articulated&&mode==0&&p.clip!=clips::Death&&
                       (movingMoss||((&arms.back()!=strikeArm||lifting.expose_sleeve<1.f)&&arms.back().depth>.04f));
 const float yaw=(p.bearing+p.residual)*(2.f*PI/Facings);
 const float across=std::cos(yaw);
 const auto foliage=movingMoss?keeper::gaitFoliage(p,arms,{across,std::sin(yaw)},project):FoliagePose{};
 const bool top=view!=CoatView::UnderSleeve&&strikeArm&&lifting.expose_sleeve>0.f;
 const bool splitYoke=top&&foliage.grassSide!=0.f&&foliage.view.y>.68f;
 const bool toadFront=toad::articulated(p)&&toad::frontInk.id;
 const auto front=toadFront?toad::frontLegs(p,mesh):std::array<toad::Leg,2>{};
 Vector4 bell{},cloak{};
 Vector3 bellView{};
 keeper::BellPose metal{};
 if(mode!=2&&p.species==3&&bellPaint.texture.id&&view!=CoatView::MantleOnly){
  metal=keeper::bellPose(p,mesh);
  const auto point=project(metal.anchor),unit=project({metal.anchor.x+1.f,metal.anchor.y});
  bell={point.x,point.y,metal.angle,1.f};
  bellView={metal.heading,1.f/std::max(unit.x-point.x,.001f),metal.opening};
  cloak=metal.cloak;
 }
 const auto drawPart=[&](Vector4 reveal,const auto& draw){
  if(!plainInk.begin(mode,{0,0,1,1},reveal))beginPartInk(mode,reveal);
  draw();
  EndShaderMode();
 };
 const auto drawArm=[&](const keeper::Sleeve& arm,Vector4 reveal){
  const auto plane=reveal.x!=0.f&&reveal.y<=0.f?keeper::sleevePlane(arm,project):Vector4{};
  beginPartInk(mode,reveal,plane,&arm==strikeArm?lifting.expose_sleeve:0.f);
  drawSleeve(arm,tint,project);
  EndShaderMode();
 };
 const auto inFront=[&](const keeper::Sleeve& arm){
  return mode==0&&wholeDepth==1.f&&keeper::sleeveDepth(arm.depth)==1.f;
 };
 const auto drawToadLeg=[&](const toad::Leg& leg,Vector4 reveal){
  Color color=tint;
  if(mode==0){
   const float light=.91f+.09f*leg.depth;
   color.r=static_cast<unsigned char>(color.r*light);
   color.g=static_cast<unsigned char>(color.g*light);
   color.b=static_cast<unsigned char>(color.b*light);
  }
  drawPart(reveal,[&]{toad::draw(leg,color,project);});
 };
 Vector4 mantle{};
 if(splitMantle){
  const auto left=keeper::sleeveSocket(p,1,across),right=keeper::sleeveSocket(p,-1,across);
  mantle={left.x,left.y,right.x,right.y};
 }
 const auto drawCloth=[&](int pass){
  beginInk(p,mode,bell,bellView,cloak,pass,mantle,foliage);
  drawSurface(p,mesh,tint,project,{pass,mantle,bell,bellView,&foliage});
  EndShaderMode();
 };
 if(view==CoatView::ShoulderYoke){
  if(splitYoke)drawCloth(2);
  return;
 }
 if(toad::articulated(p)){
  for(const auto& leg:toad::legs(p,mesh))drawToadLeg(leg,{});
  if(toadFront)for(const auto& leg:front)drawToadLeg(leg,{});
 }
 if(p.species==3&&keeper::footInk.id)
  for(const auto& leg:keeper::legs(p,mesh))drawPart({},[&]{drawLeg(leg,tint,project);});
 if(drawSleeves)for(const auto& arm:arms){
  if((&arm==strikeArm&&lifting.expose_sleeve>=1.f)||inFront(arm))continue;
  const auto reveal=mode==0&&p.clip!=clips::Death?keeper::sleeveReveal(arm.depth,-1.f,wholeDepth):Vector4{};
  drawArm(arm,reveal);
 }
 drawCloth(splitMantle?-1:0);
 // A near foreleg crosses the chest gradually as the toad turns.
 // The shoulder seam stays inside the painted body.
 if(toadFront&&mode==0)for(const auto& leg:front){
  const float t=std::clamp((leg.depth-.05f)/.59f,0.f,1.f);
  const float reveal=t*t*(3-2*t);
  if(reveal>0.f)drawToadLeg(leg,{reveal,2.f*toad::PartH,27.f,43.f});
 }
 // In locomotion near and far depth is shared by the connected sleeve.
 // The painted moss covers its root in the layer drawn last.
 if(drawSleeves&&mode==0)for(const auto& arm:arms){
  if(&arm==strikeArm&&lifting.expose_sleeve>=1.f)continue;
  if(p.clip==clips::Death){
   const float reveal=keeper::frontSleeve(arm.depth);
   if(reveal>0.f)drawArm(arm,{reveal,104.f,33.f,54.f});
  }else if(inFront(arm)){
   drawArm(arm,{});
  }else{
   const auto reveal=keeper::sleeveReveal(arm.depth,1.f,wholeDepth);
   if(reveal.x>0.f)drawArm(arm,reveal);
  }
 }
 if(splitMantle)drawCloth(splitYoke?3:1);
 if(supportedMoss)
  for(const auto& arm:arms)if(arm.coverBlend>0.f)
   drawShoulderGrass(p,arm,tint,arm.coverBlend,project,mode,&metal,view);
 if(foliage.grassSide!=0.f&&strikeArm){
  if(top)drawStrikeSleeve(*strikeArm,tint,mode,project,lifting.expose_sleeve,BarkSection::Shoulder);
  if(splitYoke)drawCloth(2);
  if(top&&sleeveCarriesGrass(*strikeArm))drawStrikeSleeve(*strikeArm,tint,mode,project,lifting.expose_sleeve,BarkSection::AgainstGrass);
  if(view!=CoatView::WithoutStrikeGrass)drawShoulderGrass(p,*strikeArm,tint,std::abs(foliage.grassSide),project,mode,&metal,view);
  if(top)drawStrikeSleeve(*strikeArm,tint,mode,project,lifting.expose_sleeve,BarkSection::Swing);
 }else if(top)
  drawStrikeSleeve(*strikeArm,tint,mode,project,lifting.expose_sleeve);
 if(mode!=0&&strikeArm&&keeper::shoulderGrass.id&&keeper::grassLift(*strikeArm)>0.f){
  drawShoulderGrass(p,*strikeArm,tint,keeper::grassLift(*strikeArm),project,mode);
 }
}

inline bool usesLeechParts(const ActorFrame& p){
 return p.species==leech::Species&&leech::ready()&&(p.clip==clips::Walk||p.melee||p.clip==clips::Death);
}
inline auto leechPose(const Enemy& e,const ActorFrame& p){
 const float facing=p.bearing+p.residual;
 const auto spine=marsh_leech::follow(e.crawlGrip,p.gaitPhase,facing*(2.f*PI/Facings),p.gaitWeight);
 auto shape=leech::pose(facing,p.gaitPhase,p.gaitWeight,&spine);
 if(p.melee)leech::bite(shape,facing,p.phase);
 if(p.clip==clips::Death){
  if(e.deathWindup>0.f||e.deathStrike>0.f){
   const float started=e.deathWindup>0.f?.5f*(1.f-e.deathWindup/meleeWindup(e.type)):
                                           1.f-.5f*e.deathStrike/meleeRecovery(e.type);
   leech::bite(shape,facing,started,1.f-enemy_death::ease(p.phase/.37f));
  }
  leech::settle(shape,facing,p.phase,float(e.deathSide()));
 }
 return shape;
}
inline Rectangle layerBounds(const Enemy& e){
 const auto p=actorFrame(e,e.alive?-1.f:1.f);
 if(rigs[p.species].marks.empty())return {};
 const float scale=actorScale(p.species);
 const auto offset=leechOffset(e,p);
 Vector2 lo{1000,1000},hi{-1000,-1000};
 const auto include=[&](Vector2 v){
  lo={std::min(lo.x,v.x),std::min(lo.y,v.y)};
  hi={std::max(hi.x,v.x),std::max(hi.y,v.y)};
 };
 if(usesLeechParts(p)){
  const auto shape=leechPose(e,p);
  for(int i=0;i<leech::Parts;i++){
   const auto& k=shape[i];
   for(auto v:leech::parts[i].corners)include({k.x+k.c*v.x-k.s*v.y,k.y+k.s*v.x+k.c*v.y});
  }
 }else{
  const auto& mesh=surface(p);
  const auto b=mesh.bounds;
  include({b.x,b.y});include({b.x+b.width,b.y+b.height});
  const auto vertex=[&](Vector2 v,float,float){include(v);};
  if(p.species==3){
   // The bell is sampled inside the mantle. The feet, moving sleeves
   // and shoulder moss extend beyond it and use their own geometry.
   if(keeper::footInk.id)for(const auto& leg:keeper::legs(p,mesh))footCorners(leg,vertex);
   if(keeper::ink.id)for(const auto& arm:keeper::sleeves(p,mesh)){
    if(!arm.continuousSkin)return {};
    for(const auto& row:keeper::skinRows(arm)){
     include(keeper::skinVertex(row,0));include(keeper::skinVertex(row,52));
    }
    if(keeper::shoulderGrass.id&&(arm.coverBlend>0||p.melee))
     grassVertices(arm,keeper::mossContact(arm),int(keeper::RimColumns.size())+1,vertex);
   }
  }
  if(toad::articulated(p)){
   for(const auto& leg:toad::legs(p,mesh))toad::corners(leg,vertex);
   if(toad::frontInk.id)for(const auto& leg:toad::frontLegs(p,mesh))toad::corners(leg,vertex);
  }
 }
 return {offset.x+lo.x*scale,offset.y+lo.y*scale,(hi.x-lo.x)*scale,(hi.y-lo.y)*scale};
}

inline bool actor(const Enemy& e,float x,float y,Color outline=BLANK,const Vector2* probe=nullptr,
                  bool shadow=false,float size=1,float fall=-1.f){
 const auto p=actorFrame(e,fall);
 const float scale=actorScale(p.species)*size;
 if(scale<=0||rigs[p.species].marks.empty())return false;
 const auto offset=leechOffset(e,p);
 x+=offset.x*size;y+=offset.y*size;
 Color tint=!shadow&&fall<0&&e.flash>0?Color{255,214,208,255}:WHITE;
 if(!shadow&&p.clip==clips::Death)
  tint=ColorLerp(WHITE,p.species==2?Color{150,144,108,255}:Color{213,205,187,255},p.phase*p.phase);
 if(usesLeechParts(p)){
  const auto shape=leechPose(e,p);
  if(probe)return leech::hit(shape,{(probe->x-x)/scale,(probe->y-y)/scale});
  const auto draw=[&](Color tint,int mode,float dx,float dy){
   if(!plainInk.begin(mode,{0,0,1,1}))beginPartInk(mode);
   leech::draw(shape,tint,mode,[&](Vector2 v){return Vector2{x+dx+scale*v.x,y+dy+scale*v.y};});
   EndShaderMode();
  };
  if(outline.a&&!shadow){
   draw(outline,1,-1,0);draw(outline,1,1,0);draw(outline,1,0,-1);draw(outline,1,0,1);
  }
  draw(tint,shadow?2:0,0,0);
  return true;
 }
 const auto& mesh=surface(p);
 if(probe)return hit(p,mesh,{(probe->x-x)/scale,(probe->y-y)/scale});
 auto draw=[&](Color color,int mode,float dx=0,float dy=0){
  drawLayers(p,mesh,color,mode,[&](Vector2 v){return Vector2{x+dx+scale*v.x,y+dy+scale*v.y};});
 };
 if(outline.a&&!shadow){
  draw(outline,1,-1,0);draw(outline,1,1,0);draw(outline,1,0,-1);draw(outline,1,0,1);
 }
 draw(tint,shadow?2:0);
 return true;
}
}
