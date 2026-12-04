#pragma once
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
  const auto& spec=enemyAbilityProfile(e.type);
  clip=clips::Attack;
  if(e.abilityAge<spec.windup)phase=.5f*e.abilityAge/spec.windup;
  else if(e.abilityAge<spec.windup+spec.active)phase=.5f+.25f*(e.abilityAge-spec.windup)/spec.active;
  else phase=.75f+.25f*(e.abilityAge-spec.windup-spec.active)/spec.recovery;
 }else if(e.windup>0||e.strike>0){
  clip=clips::Attack;
  phase=e.windup>0?.5f*(1-e.windup/meleeWindup(e.type)):1-.5f*e.strike/meleeRecovery(e.type);
 }
 const bool contact=clip==clips::Attack&&phase>=.44f&&phase<=.59f;
 if(fall<0&&e.flash>0&&!contact){clip=clips::Hurt;phase=1-e.flash/enemyHitRecovery(e.type);}
 phase=std::clamp(phase,0.f,1.f);
 if(clip!=clips::Walk){
  const float edge=clip==clips::Death?phase:std::min(phase,1.f-phase);
  const float t=std::clamp(edge/.18f,0.f,1.f);
  weight*=1-t*t*(3-2*t);
 }
 const bool melee=clip==clips::Attack&&!e.abilityBusy()&&(e.type==BellKeeper||e.type==MarshLeech);
 if(melee&&e.type==BellKeeper)phase=keeperPlayback(phase);
 int frame=clip==clips::Walk?int(phase*clips::Frames):int(std::lround(phase*(clips::Frames-1)));
 const int side=clip==clips::Death?e.deathScreenSide():0;
 return {e.type-PeatToad,bearing,clip,std::min(frame,clips::Frames-1),coordinate-nearest,phase,gait,
         std::clamp(weight,0.f,1.f),motion.travelAxis,melee,side?side:(std::cos(yaw)<0.f?-1:1)};
}
inline float actorScale(int s){return enemyInfo(PeatToad+s).visualHeight*.92f/turn::RestHeight[s];}
inline int viewIndex(const ActorFrame& pose){
 const int count=int((toad::articulated(pose)?toad::body:paintings[pose.species]).views.size());
 const int index=int(std::lround((pose.bearing+pose.residual)*(count/Facings)));
 return (index+count)%count;
}
inline int walkingIndex(const ActorFrame& pose){
 if(meshGait(pose.species)||pose.clip!=clips::Walk||pose.gaitWeight<.025f||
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
inline void beginInk(const ActorFrame& pose,int mode,Vector4 bell,Vector3 bellView,Vector4 cloak,
                     int mantlePass=0,Vector4 mantleSockets={},Vector2 brush={}){
 const auto& rect=viewRect(pose);
 const auto& texture=viewPainting(pose).pages[rect.page].texture;
 const Vector4 limits{(rect.x+.5f)/texture.width,(rect.y+.5f)/texture.height,
                      (rect.x+rect.w-.5f)/texture.width,(rect.y+rect.h-.5f)/texture.height};
 BeginShaderMode(bodyInk);
 SetShaderValue(bodyInk,inkLimits,&limits,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkMode,&mode,SHADER_UNIFORM_INT);
 SetShaderValue(bodyInk,inkMantlePass,&mantlePass,SHADER_UNIFORM_INT);
 const Vector3 clothMotion{brush.x,brush.y,0.f};
 SetShaderValue(bodyInk,inkClothMotion,&clothMotion,SHADER_UNIFORM_VEC3);
 if(mantlePass!=0||brush.x!=0.f||brush.y!=0.f){
  const float x=float(rect.x)-rect.left,y=float(rect.y)-rect.top;
  const Vector4 texels{mantleSockets.x+x,mantleSockets.y+y,mantleSockets.z+x,mantleSockets.w+y};
  SetShaderValue(bodyInk,inkMantleSockets,&texels,SHADER_UNIFORM_VEC4);
 }
 const Vector4 hiddenLimb{};
 SetShaderValue(bodyInk,inkLimbReveal,&hiddenLimb,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkBellPose,&bell,SHADER_UNIFORM_VEC4);
 const float noVolume=0.f;
 SetShaderValue(bodyInk,inkSleeveVolume,&noVolume,SHADER_UNIFORM_FLOAT);
 if(bell.w>0.f){
  const auto layout=bellLayout();
  const int frames[]={layout.columns,layout.rows,layout.facings,layout.openings};
  const Vector2 cellOrigin{float(rect.x)-rect.left+turn::AnchorX[pose.species],float(rect.y)-rect.top};
  SetShaderValue(bodyInk,inkBellView,&bellView,SHADER_UNIFORM_VEC3);
  SetShaderValue(bodyInk,inkBellCloak,&cloak,SHADER_UNIFORM_VEC4);
  SetShaderValue(bodyInk,inkBellCellOrigin,&cellOrigin,SHADER_UNIFORM_VEC2);
  SetShaderValue(bodyInk,inkBellLayout,frames,SHADER_UNIFORM_IVEC4);
  SetShaderValueTexture(bodyInk,inkBell,bellPaint.texture);
 }
}
inline void beginPartInk(int mode,Vector4 reveal={},Vector3 plane={},float sleeveAbove=0.f){
 const Vector4 limits{0,0,1,1};
 BeginShaderMode(bodyInk);
 SetShaderValue(bodyInk,inkLimits,&limits,SHADER_UNIFORM_VEC4);
 SetShaderValue(bodyInk,inkMode,&mode,SHADER_UNIFORM_INT);
 const int noMantle=0;
 SetShaderValue(bodyInk,inkMantlePass,&noMantle,SHADER_UNIFORM_INT);
 const Vector3 clothMotion{0.f,0.f,sleeveAbove};
 SetShaderValue(bodyInk,inkClothMotion,&clothMotion,SHADER_UNIFORM_VEC3);
 const Vector4 noBell{};
 SetShaderValue(bodyInk,inkBellPose,&noBell,SHADER_UNIFORM_VEC4);
 const float noVolume=0.f;
 SetShaderValue(bodyInk,inkSleeveVolume,&noVolume,SHADER_UNIFORM_FLOAT);
 SetShaderValue(bodyInk,inkLimbReveal,&reveal,SHADER_UNIFORM_VEC4);
 if(reveal.x!=0.f&&reveal.y<=0.f)SetShaderValue(bodyInk,inkLimbPlane,&plane,SHADER_UNIFORM_VEC3);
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
 const float shapePhase=keeperFall?keeperKeys[0]:(punch||toadFall||wispFall?0.f:p.phase);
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
  for(int j=0;j<Vertices;j++){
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
 if(punch){
  const auto& [bendSpan,depthScale,axialCrouch]=melee_data::KeeperStrikeTorsoLean;
  const auto strike=keeperStrike(p.phase);
  const float yaw=(p.bearing+p.residual)*(2.f*PI/Facings);
  const float across=std::cos(yaw),forward=std::sin(yaw);
  const auto socket=keeper::sleeveSocket(p,-1,across);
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
  const auto tracks=fall::sample(fall::Wisp,p.phase);
  const float root=mesh.light.y+17.f,center=mesh.light.x;
  const float toeCenter=.5f*(mesh.feet[0].x+mesh.feet[1].x);
  const float sink=tracks[0]*std::max(0.f,-root-8.f);
  const float outward=std::sin(tracks[1]),down=std::cos(tracks[1]);
  const auto posePaint=[&](Vector2 v){
   // The lamp keeps its shape. Each hanging strand turns outwards from its root.
   const float length=std::max(0.f,v.y-root);
   const float bend=length*length/(length+5.f);
   const float axis=interpolate(center,toeCenter,std::clamp(length/std::max(-root,1.f),0.f,1.f));
   const float side=v.x-axis,fan=side/(std::abs(side)+6.f);
   return Vector2{v.x+tracks[2]*p.fallSide+1.23f*outward*bend*fan,
                  v.y+sink-(1.f-down-.05f*outward*(1.f+fan))*bend};
  };
  for(auto& v:mesh.vertex)v=posePaint(v);
  mesh.light=posePaint(mesh.light);
  for(auto& foot:mesh.feet){
   const auto at=posePaint({foot.x,foot.y});
   foot.x=at.x;foot.y=at.y;
  }
 }else if(keeperFall){
  const float yaw=(p.bearing+p.residual)*(2.f*PI/Facings);
  const float across=std::cos(yaw),forward=std::sin(yaw);
  // The supported ankles keep their locations as the weight drops into the knees.
  for(int side:{-1,1})mesh.planted[(side+1)/2]=keeper::legJoints(mesh,side,across,forward);
  for(auto& v:mesh.vertex)v.y+=keeperKeys[1];
  mesh.light.y+=keeperKeys[1];
 }
 Vector2 low{1e6f,1e6f},high{-1e6f,-1e6f};
 for(const auto& v:mesh.vertex){
  low.x=std::min(low.x,v.x);low.y=std::min(low.y,v.y);
  high.x=std::max(high.x,v.x);high.y=std::max(high.y,v.y);
 }
 mesh.bounds={low.x,low.y,high.x-low.x,high.y-low.y};
 if(mesh.feet[0].x>mesh.feet[1].x)std::swap(mesh.feet[0],mesh.feet[1]);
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
         k.melee==p.melee&&k.fallSide==p.fallSide;
 };
 if(next&&same(entries[(next-1)%entries.size()]))return entries[(next-1)%entries.size()].mesh;
 for(const auto& e:entries)if(same(e))return e.mesh;
 auto& e=entries[(next++)%entries.size()];
 e={p,buildSurface(p),rigRevision};return e.mesh;
}
namespace keeper {
struct Sleeve {
 Vector2 shoulder,elbow,cuff;
 float upperAngle,lowerAngle,width,depth;
 int side,view;
 float upperScale=1.f,lowerScale=1.f;
};

inline Vector2 rotate(Vector2 v,float angle){
 const float c=std::cos(angle),s=std::sin(angle);
 return {v.x*c-v.y*s,v.x*s+v.y*c};
}

// The shoulder follows the same triangles as the painted torso.
inline Vector2 pointOnBody(const Surface& mesh,Vector2 cell,int species=3){
 const float x=cell.x*Divisions/turn::CellW[species],y=cell.y*Divisions/turn::CellH[species];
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
inline constexpr float BellRestPitch=.21f;

inline bell_fit::Guide bellGuide(const ActorFrame& pose){
 const int next=(pose.bearing+(pose.residual>=0.f?1:-1)+Facings)%Facings;
 const auto& a=bell_fit::Guides[pose.bearing];
 const auto& b=bell_fit::Guides[next];
 const float t=std::abs(pose.residual);
 return {interpolate(a.x,b.x,t),interpolate(a.y,b.y,t),
         {interpolate(a.edge[0],b.edge[0],t),interpolate(a.edge[1],b.edge[1],t),
          interpolate(a.edge[2],b.edge[2],t)}};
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
 const auto action=pose.melee?Vector2{-.006f*keeperStrike(pose.phase).lean,.011f*keeperStrike(pose.phase).lean}:
                   pose.clip==clips::Attack||pose.clip==clips::Hurt?bellTilt(pose.clip,pose.phase):
                   Vector2{-.30f*across*swing,swing};
 const float weight=pose.clip==clips::Death?0.f:pose.gaitWeight;
 float castReach=1.f;
 if(pose.clip==clips::Attack&&!pose.melee){
  // Settle the lift within the raised mantle before projecting the far view.
  const float behind=marsh_leech::ease((fromFront-73.f)/75.f);
  const float raised=marsh_leech::ease(std::min(pose.phase,1.f-pose.phase)/.24f);
  castReach-=behind*raised;
 }
 const auto projection=projectBell(across,forward,gait.x*weight+action.x*castReach,
                                  BellRestPitch+gait.y*weight+action.y*castReach);
 const Vector4 cloak{guide.edge[0],guide.edge[1],guide.edge[2],std::copysign(1.f,across)};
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
  const int origin=(tile/layout.columns)*height*texture.width+(tile%layout.columns)*width;
  const auto at=[&](int px,int py){return bellPaint.alpha[origin+py*texture.width+px];};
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

inline float strikeSide(float across,float sideways){return across-.80f*sideways;}

inline Vector2 mossBrush(float across,float sideways,float brush){
 const auto& travel=melee_data::KeeperMossBrush;
 const float side=std::clamp(strikeSide(across,sideways)/.42f,-1.f,1.f);
 return {-travel[0]*side*brush,-travel[1]*brush};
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
 return socket;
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

inline Vector4 sleeveReveal(float depth,float pass){
 const float edge=sleeveCloakEdge(depth);
 if(edge>=SleeveH)return {};
 return {pass,0.f,edge,edge+SleeveSeamFeather};
}

inline Vector2 sleeveAxis(const Sleeve& arm){
 return rotate({0.f,1.f},arm.upperAngle);
}

template<class Project>inline Vector3 sleevePlane(const Sleeve& arm,Project project,bool forearm=false){
 const auto joint=forearm?arm.elbow:arm.shoulder;
 const auto origin=project(joint),axis=forearm?rotate({0.f,1.f},arm.lowerAngle):sleeveAxis(arm);
 const auto below=project({joint.x+axis.x,joint.y+axis.y});
 const Vector2 delta{below.x-origin.x,below.y-origin.y};
 const float inverse=1.f/std::max(.000001f,delta.x*delta.x+delta.y*delta.y);
 const float x=delta.x*inverse,y=delta.y*inverse;
 const float row=forearm?16.f+36.f*arm.upperScale:16.f;
 return {x,y,row-origin.x*x-origin.y*y};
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
 const float bend=interpolate(raisedBend,contactBend,drive.extension);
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

inline std::array<Sleeve,2> sleeves(const ActorFrame& pose,const Surface& mesh){
 const auto key=[](clips::Clip clip,float phase){
  const auto sample=sampleAt(clip,phase);
  const auto a=angles[sample.a],b=angles[sample.b];
  return Vector2{interpolate(a.x,b.x,sample.t),interpolate(a.y,b.y,sample.t)};
 };
 const auto action=pose.clip==clips::Walk||pose.melee?Vector2{}:key(pose.clip,pose.phase);
 constexpr float RecoveryStart=.54f;
 // Hold the contact pose as the source of the return. Blending between two moving
 // bends can reverse the wrist mid-arc when their signed angles pass opposite.
 const float strikePhase=std::min(pose.phase,RecoveryStart);
 const auto punch=pose.melee?keeperStrike(std::min(strikePhase,melee_data::KeeperStrikeSwingStart)):melee_data::KeeperKey{};
 const auto drive=pose.melee?keeperStrike(strikePhase):melee_data::KeeperKey{};
 const float yaw=(pose.bearing+pose.residual)*(2*PI/Facings);
 const float c=std::cos(yaw),s=std::sin(yaw);
 const float profile=c*c;
 const float width=.77f+.23f*s*s;
 const float flank=std::clamp((std::abs(s)-.24f)/.52f,0.f,1.f);
 const float sideClearance=flank*flank*(3.f-2.f*flank)*pose.gaitWeight;
 const float turn=std::clamp((std::abs(s)-.08f)/.86f,0.f,1.f);
 const float coatClearance=.82f*turn*turn*(3.f-2.f*turn);
 std::array<Sleeve,2> parts{};
 for(int side:{-1,1}){
  const float depth=-side*c;
  const auto where=sleeveSocket(pose,side,c);
  const auto shoulder=pointOnBody(mesh,where);
  float a,b,upperScale=1.f,lowerScale=1.f;
  float restUpper=0.f,restLower=0.f;
  const float punchWeight=side<0?punch.weight:0.f;
  if(pose.clip==clips::Death){
   const auto down=pointOnBody(mesh,{where.x,where.y+15.f});
   const float base=std::atan2(shoulder.x-down.x,down.y-shoulder.y);
   const auto fallen=fall::sample(fall::Keeper,pose.phase);
   const float roll=fallen[0],lag=fallen[3],flex=fallen[4];
   // Match the fall baked into this bearing, including the two axial views.
   const float swingSide=pose.bearing>Facings/4&&pose.bearing<=3*Facings/4?1.f:-1.f;
   const float open=-side*s*(.45f+.105f*std::max(0.f,-s))+.14f*c*profile;
   const float fold=.24f*side*s+.025f*c*profile;
   a=base+interpolate(open,swingSide*action.x,roll)+side*lag;
   b=a+interpolate(fold,swingSide*action.y,roll)-swingSide*flex*(.82f+.18f*side*c);
  }else{
   const float phase=pose.gaitPhase+(side>0?.5f:0.f);
   const auto step=key(clips::Walk,phase-std::floor(phase));
   // Keep the stride near the flank as the shoulders line up in profile.
   const float sway=pose.gaitWeight*(1.f-.58f*profile);
   const float swing=side*action.x+step.x*sway;
   const float fold=side*action.y+step.y*sway;
   // Both arms rest clear of the narrowed coat. Each elbow folds
   // as its own arm swings forward, half a step apart.
   const float spread=.45f+.105f*std::max(0.f,-s);
   a=-side*s*spread+.14f*c*profile+swing*(-c+.20f*side*s);
   b=a+.24f*side*s+.025f*c*profile+fold*(-c+.32f*side*s);
   // Keep the rooted shoulder and rigid links. Let the elbow ease out before
   // a returning step brings it into the coat on a turned view.
   const float outward=-side*std::copysign(1.f,s);
   a=guideSleeveOutward(a,outward,.39f,sideClearance);
   b=guideSleeveOutward(b,outward,.16f,sideClearance);
   restUpper=a;
   restLower=b;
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
  const bool guide=pose.clip!=clips::Death&&weight>0.f&&!cloakEdges.empty();
  std::array<Vector2,CloakRows> edge{};
  const float exterior=side*std::copysign(1.f,s);
  if(guide){
   edge=posedCloakEdge(pose,mesh,exterior);
   a=clearSleeve(edge,shoulder,upper,a,exterior,weight,false);
  }
  const auto attackGuide=strikeGuide(punch.side_clearance,c,s);
  const bool swinging=side<0&&drive.sweep>0.f;
  const Vector2 target=swinging?impactWrist(width,c,s,side):Vector2{};
  Vector2 lowerLink=lower;
  if(side<0&&attackGuide.weight>0.f&&!strikeEdges.empty()){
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
  if(swinging){
   sweepStrike(target,drive,upper,a,lowerLink,b);
   upperScale=upper.y/36.f;
   lowerScale=lowerLink.y/37.f;
  }
  if(side<0&&pose.melee&&pose.phase>RecoveryStart){
   const auto release=keeperReturn(pose.phase);
   const float direction=strikeSide(c,s);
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
  const auto link=rotate(upper,a);
  const Vector2 elbow{shoulder.x+link.x,shoulder.y+link.y};
  if(guide)b=clearSleeve(edge,elbow,lower,b,exterior,weight,true);
  const auto reach=rotate(lowerLink,b);
  parts[(side+1)/2]={shoulder,elbow,{elbow.x+reach.x,elbow.y+reach.y},a,b,width,depth,side,partView(pose),
                     upperScale,lowerScale};
 }
 if(parts[0].depth>parts[1].depth)std::swap(parts[0],parts[1]);
 return parts;
}

inline Vector2 tilePivot(const Sleeve& arm,int part){
 return {26.f+part*arm.side*3.f,16.f+part*36.f};
}

inline float sleevePaintWidth(const Sleeve& arm,int part){
 return arm.width*(part==0?1.23f:1.20f);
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
 const auto joint=part?arm.elbow:arm.shoulder;
 const auto offset=rotate({point.x-joint.x,point.y-joint.y},-(part?arm.lowerAngle:arm.upperAngle));
 const auto pivot=tilePivot(arm,part);
 const float x=pivot.x+offset.x/sleevePaintWidth(arm,part)-.5f;
 const float y=pivot.y+offset.y/(part?arm.lowerScale:arm.upperScale)-.5f;
 return partCoverage(ink,alpha,SleeveW,SleeveH,arm.view,arm.side,part,x,y);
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
  auto planted=pose.melee?mesh.planted[index]:joints;
  if(fallen)planted.ankle.y=interpolate(joints.ankle.y,mesh.planted[index].ankle.y,action[2]);
  const auto step=stepAt(pose.gaitPhase+(side>0?.5f:0.f));
  const float clearance=step.lift*weight;
  const Vector2 ankle{planted.ankle.x+axis.x*step.advance*weight,
                      planted.ankle.y+depthScale*step.advance*weight-clearance};
  const Vector2 kneeMotion{axis.x*step.knee*weight,(depthScale*step.knee-step.kneeLift)*weight};
  const float angle=std::atan2(joints.knee.x+kneeMotion.x-ankle.x,ankle.y-joints.knee.y-kneeMotion.y);
  const float length=std::max(4.f,std::hypot(planted.knee.x+kneeMotion.x-ankle.x,
                                            ankle.y-planted.knee.y-kneeMotion.y));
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

template<class Project>inline void draw(const Leg& leg,Color tint,Project project){
 rlCheckRenderBatchLimit(12);rlSetTexture(leg.front?frontInk.id:limbInk.id);rlBegin(RL_QUADS);
 rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 for(int part=0;part<3;part++){
  const bool planar=part==2&&(leg.front?frontDorsal:hindDorsal);
  const float end=part==2?leg.footEnd:float(PartH);
  for(Vector2 corner:{Vector2{0,0},Vector2{0,end},Vector2{PartW,end},Vector2{PartW,0}}){
   const Vector2 local{corner.x-Pivot.x,corner.y-Pivot.y};
   auto p=keeper::rotate(local,leg.angle[part]);
   if(planar)
    p={leg.palmAcross.x*local.x+leg.palmAlong.x*local.y,leg.palmAcross.y*local.x+leg.palmAlong.y*local.y};
   const auto at=project(Vector2{leg.at[part].x+p.x,leg.at[part].y+p.y});
   const float texX=planar&&leg.mirrorPalm?PartW-corner.x:corner.x;
   const float u=(PartW*part+texX)/(3*PartW);
   rlTexCoord2f(u,corner.y/PartH);
   rlVertex2f(at.x,at.y);
  }
 }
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
 const auto at=[&](int px,int py){return page.alpha[(rect.y+py)*page.texture.width+rect.x+px];};
 return interpolate(interpolate(at(ix,iy),at(jx,iy),x-ix),interpolate(at(ix,jy),at(jx,jy),x-ix),y-iy)/255.f;
}
inline float bodyCoverage(const ActorFrame& pose,const Surface& mesh,Vector2 point,Vector2* cell=nullptr){
 if(!CheckCollisionPointRec(point,mesh.bounds))return 0.f;
 const auto sample=[&](Vector2 xy){
  if(cell)*cell=xy;
  return registeredAlpha(pose,xy.x,xy.y);
 };
 if(walkingIndex(pose)>=0)return sample({point.x-mesh.bounds.x,point.y-mesh.bounds.y});
 auto inTriangle=[&](int a,int b,int c){
  const auto va=mesh.vertex[a],vb=mesh.vertex[b],vc=mesh.vertex[c];
  const float bx=vb.x-va.x,by=vb.y-va.y,cx=vc.x-va.x,cy=vc.y-va.y,det=bx*cy-by*cx;
  if(det>=-.00001f)return -1.f;
  const float dx=point.x-va.x,dy=point.y-va.y;
  const float wb=(dx*cy-dy*cx)/det,wc=(bx*dy-by*dx)/det,wa=1-wb-wc;
  if(std::min({wa,wb,wc})<-.000002f)return -1.f;
  const float u=(a%Side*wa+b%Side*wb+c%Side*wc)/Divisions;
  const float v=(a/Side*wa+b/Side*wb+c/Side*wc)/Divisions;
  return sample({u*turn::CellW[pose.species],v*turn::CellH[pose.species]});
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
  const float opacity=lower+upper*(1-lower);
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
template<class Project>inline void drawSurface(const ActorFrame& p,const Surface& mesh,Color tint,Project project){
 const auto& rect=viewRect(p);
 const auto& texture=viewPainting(p).pages[rect.page].texture;
 const float pad=walkingIndex(p)>=0?2*WalkMargin:0;
 const float w=turn::CellW[p.species]+pad,h=turn::CellH[p.species]+pad;
 std::array<Vector2,Vertices> points;
 std::array<float,Side> us,vs;
 for(int i=0;i<Side;i++){
  us[i]=(rect.x-rect.left+w*i/Divisions)/texture.width;
  vs[i]=(rect.y-rect.top+h*i/Divisions)/texture.height;
 }
 for(int i=0;i<Vertices;i++)points[i]=project(mesh.vertex[i]);
 rlCheckRenderBatchLimit(Divisions*Divisions*4);rlSetTexture(texture.id);rlBegin(RL_QUADS);
 rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 auto emit=[&](int x,int y){const auto v=points[y*Side+x];rlTexCoord2f(us[x],vs[y]);rlVertex2f(v.x,v.y);};
 for(int y=0;y<Divisions;y++)for(int x=0;x<Divisions;x++){emit(x,y);emit(x,y+1);emit(x+1,y+1);emit(x+1,y);}
 rlEnd();rlSetTexture(0);
}
template<class Project>inline void drawSleeve(const keeper::Sleeve& arm,Color tint,Project project){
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

template<class Project>inline void drawStrikeSleeve(const keeper::Sleeve& arm,Color tint,int mode,Project project,float front=1.f){
 Vector4 reveal{};
 Vector3 seam{};
 if(mode==0){
  const auto root=project(arm.shoulder),unit=project({arm.shoulder.x+1.f,arm.shoulder.y});
  const float scale=std::hypot(unit.x-root.x,unit.y-root.y);
  const auto& shade=melee_data::KeeperStrikeShoulderShade;
  reveal={front,-1.f,shade[0]*scale,shade[1]*scale};
  seam={root.x,root.y,0.f};
 }
 beginPartInk(mode,reveal,seam);
 drawSleeve(arm,tint,project);
 EndShaderMode();
}

template<class Project>inline void drawLeg(const keeper::Leg& leg,Color tint,Project project){
 constexpr int w=keeper::FootW,h=keeper::FootH;
 rlCheckRenderBatchLimit(8);rlSetTexture(keeper::footInk.id);rlBegin(RL_QUADS);
 rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 for(int part=0;part<2;part++){
  const auto origin=keeper::partOrigin(keeper::footInk,w,h,leg.view,leg.side,part);
  const float angle=part?leg.footAngle:leg.shinAngle,stretch=part?1.f:leg.shinLength;
  for(Vector2 corner:{Vector2{0,0},Vector2{0,h},Vector2{w,h},Vector2{w,0}}){
   const auto offset=keeper::rotate({(corner.x-20.f)*leg.width,(corner.y-40.f)*stretch},angle);
   const auto at=project(Vector2{leg.ankle.x+offset.x,leg.ankle.y+offset.y});
   rlTexCoord2f((origin[0]+corner.x)/keeper::footInk.width,(origin[1]+corner.y)/keeper::footInk.height);
   rlVertex2f(at.x,at.y);
  }
 }
 rlEnd();rlSetTexture(0);
}

template<class Project>inline void drawLayers(const ActorFrame& p,const Surface& mesh,Color tint,int mode,Project project,
                                             bool includeTopSleeve=true){
 const bool articulated=p.species==3&&keeper::ink.id;
 const auto arms=articulated?keeper::sleeves(p,mesh):std::array<keeper::Sleeve,2>{};
 const keeper::Sleeve* strikeArm=nullptr;
 if(articulated&&p.melee&&melee_data::KeeperStrikeSleeveForeground)
  strikeArm=arms.front().side<0?&arms.front():&arms.back();
 const auto lifting=strikeArm&&mode==0?keeperMantle(p.phase):melee_data::KeeperMantleKey{1.f,0.f};
 const bool brushing=lifting.brush_moss>0.f;
 const bool splitMantle=articulated&&mode==0&&p.clip!=clips::Death&&
                       (&arms.back()!=strikeArm||lifting.expose_sleeve<1.f)&&arms.back().depth>.04f;
 const float yaw=(p.bearing+p.residual)*(2.f*PI/Facings);
 const float across=splitMantle||brushing?std::cos(yaw):0.f;
 const auto brush=brushing?keeper::mossBrush(across,std::sin(yaw),lifting.brush_moss):Vector2{};
 const bool toadFront=toad::articulated(p)&&toad::frontInk.id;
 const auto front=toadFront?toad::frontLegs(p,mesh):std::array<toad::Leg,2>{};
 Vector4 bell{},cloak{};
 Vector3 bellView{};
 if(mode!=2&&p.species==3&&bellPaint.texture.id){
  const auto metal=keeper::bellPose(p,mesh);
  const auto point=project(metal.anchor),unit=project({metal.anchor.x+1.f,metal.anchor.y});
  bell={point.x,point.y,metal.angle,1.f};
  bellView={metal.heading,1.f/std::max(unit.x-point.x,.001f),metal.opening};
  cloak=metal.cloak;
 }
 const auto drawPart=[&](Vector4 reveal,const auto& draw,Vector3 plane=Vector3{},float sleeveAbove=0.f){
  beginPartInk(mode,reveal,plane,sleeveAbove);
  draw();
  EndShaderMode();
 };
 const auto drawArm=[&](const keeper::Sleeve& arm,Vector4 reveal){
  const auto plane=reveal.x!=0.f&&reveal.y==0.f?keeper::sleevePlane(arm,project):Vector3{};
  drawPart(reveal,[&]{drawSleeve(arm,tint,project);},plane,&arm==strikeArm?lifting.expose_sleeve:0.f);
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
 if(toad::articulated(p)){
  for(const auto& leg:toad::legs(p,mesh))drawToadLeg(leg,{});
  if(toadFront)for(const auto& leg:front)drawToadLeg(leg,{});
 }
 if(p.species==3&&keeper::footInk.id)
  for(const auto& leg:keeper::legs(p,mesh))drawPart({},[&]{drawLeg(leg,tint,project);});
 if(articulated)for(const auto& arm:arms){
  if(&arm==strikeArm&&lifting.expose_sleeve>=1.f)continue;
  const auto reveal=mode==0&&p.clip!=clips::Death?keeper::sleeveReveal(arm.depth,-1.f):Vector4{};
  drawArm(arm,reveal);
 }
 Vector4 mantle{};
 if(splitMantle||brushing){
  const auto left=keeper::sleeveSocket(p,1,across),right=keeper::sleeveSocket(p,-1,across);
  mantle={left.x,left.y,right.x,right.y};
 }
 const auto drawCloth=[&](int pass){
  beginInk(p,mode,bell,bellView,cloak,pass,mantle,brush);
  drawSurface(p,mesh,tint,project);
  EndShaderMode();
 };
 drawCloth(splitMantle?-1:0);
 // A near foreleg crosses the chest gradually as the toad turns.
 // The shoulder seam stays inside the painted body.
 if(toadFront&&mode==0)for(const auto& leg:front){
  const float t=std::clamp((leg.depth-.05f)/.59f,0.f,1.f);
  const float reveal=t*t*(3-2*t);
  if(reveal>0.f)drawToadLeg(leg,{reveal,2.f*toad::PartH,27.f,43.f});
 }
 // Each sleeve uses one seam below its mantle. The portion moved in
 // front is removed from the rear pass.
 if(articulated&&mode==0)for(const auto& arm:arms){
  if(&arm==strikeArm&&lifting.expose_sleeve>=1.f)continue;
  if(p.clip==clips::Death){
   const float reveal=keeper::frontSleeve(arm.depth);
   if(reveal>0.f)drawArm(arm,{reveal,104.f,33.f,54.f});
  }else{
   const auto reveal=keeper::sleeveReveal(arm.depth,1.f);
   if(reveal.x>0.f)drawArm(arm,reveal);
  }
 }
 if(splitMantle)drawCloth(1);
 if(includeTopSleeve&&strikeArm&&lifting.expose_sleeve>0.f)
  drawStrikeSleeve(*strikeArm,tint,mode,project,lifting.expose_sleeve);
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
 if(p.species==leech::Species&&leech::ready()&&(p.clip==clips::Walk||p.melee||p.clip==clips::Death)){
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
  if(probe)return leech::hit(shape,{(probe->x-x)/scale,(probe->y-y)/scale});
  const auto draw=[&](Color tint,int mode,float dx,float dy){
   beginPartInk(mode);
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
