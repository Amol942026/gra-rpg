#pragma once
#include "tower_chamber_pose.hpp"
namespace world_shadows {
inline Shader maskShader{},softShader{},footprintShader{};
inline RenderTexture2D mask{},softMask{};
struct Uniforms {int texel=-1,strength=-1,ink=-1,receiver=-1,logicalSize=-1;};
inline Uniforms uniforms{};
struct FootprintUniforms {int bounds=-1,knots=-1,count=-1;};
inline FootprintUniforms footprintUniforms{};
inline void soften();
inline bool ready=false,chamberFrame=false;
inline int visibleCasters=0,preparedActors=0;
inline float maskScale=.8f;inline Vector2 maskOffset{};
inline void init(){
 if(maskShader.id)return;
 const char* maskCode=R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
out vec4 finalColor;
void main(){
 // Preserve subpixel coverage when a filtered edge crosses a shadow texel.
 float a=texture(texture0,fragTexCoord).a;
 if(a<=.38)discard;
 finalColor=vec4(fragColor.a*smoothstep(.38,.86,a));
}
)GLSL";
 const char* softCode=R"GLSL(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 texel;
uniform float strength;
uniform vec3 ink;
uniform vec4 receiver;
uniform vec2 logicalSize;
out vec4 finalColor;
void main(){
 // Four symmetric bilinear taps keep a soft penumbra with less bandwidth.
 vec2 d=texel*.34;
 float a=(texture(texture0,fragTexCoord+d).a+texture(texture0,fragTexCoord-d).a+
          texture(texture0,fragTexCoord+vec2(d.x,-d.y)).a+texture(texture0,fragTexCoord+vec2(-d.x,d.y)).a)*.25;
 if(receiver.z>0.0){
  vec2 point=vec2(fragTexCoord.x,1.0-fragTexCoord.y)*logicalSize;
  float edge=length((point-receiver.xy)/receiver.zw);
  a*=1.0-smoothstep(.988,1.0,edge);
 }
 float opacity=a*strength;
 finalColor=vec4(ink*opacity,opacity);
}
)GLSL";
 const char* footprintCode=R"GLSL(#version 330
in vec2 fragTexCoord;
uniform vec4 bounds;
uniform vec4 knots[11];
uniform int count;
out vec4 finalColor;
void main(){
 vec2 point=bounds.xy+fragTexCoord*bounds.zw;
 float coverage=0.0;
 for(int i=1;i<count;i++){
  vec4 a=knots[i-1],b=knots[i];
  vec2 edge=b.xy-a.xy;
  float t=clamp(dot(point-a.xy,edge)/max(dot(edge,edge),0.0001),0.0,1.0);
  vec4 section=mix(a,b,t);
  float d=length(point-section.xy);
  coverage=max(coverage,section.w*(1.0-smoothstep(section.z*0.38,section.z,d)));
 }
 finalColor=vec4(coverage);
}
)GLSL";
 maskShader=LoadShaderFromMemory(nullptr,maskCode);softShader=LoadShaderFromMemory(nullptr,softCode);
 footprintShader=LoadShaderFromMemory(nullptr,footprintCode);
 footprintUniforms={GetShaderLocation(footprintShader,"bounds"),GetShaderLocation(footprintShader,"knots[0]"),
                    GetShaderLocation(footprintShader,"count")};
 shadow_geometry::prepareBatch();actor_art::creaturePreparation.init();
 uniforms={GetShaderLocation(softShader,"texel"),GetShaderLocation(softShader,"strength"),GetShaderLocation(softShader,"ink"),GetShaderLocation(softShader,"receiver"),GetShaderLocation(softShader,"logicalSize")};
}
inline void unload(){actor_art::creaturePreparation.shutdown();shadow_geometry::unloadBatch();if(mask.id)UnloadRenderTexture(mask);if(softMask.id)UnloadRenderTexture(softMask);softMask={};if(maskShader.id)UnloadShader(maskShader);if(softShader.id)UnloadShader(softShader);if(footprintShader.id)UnloadShader(footprintShader);mask={};maskShader={};softShader={};footprintShader={};uniforms={};footprintUniforms={};ready=false;}
inline void quad(Texture2D texture,const std::array<Vector2,4>& p,const std::array<Vector2,4>& uv){
 const bool reverse=(p[1].x-p[0].x)*(p[2].y-p[0].y)-(p[1].y-p[0].y)*(p[2].x-p[0].x)>0;
 const int normal[]={0,1,2,3},flipped[]={0,3,2,1};const int* order=reverse?flipped:normal;
 rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(255,255,255,255);
 for(int i=0;i<4;i++){int k=order[i];rlTexCoord2f(uv[k].x,uv[k].y);rlVertex2f(p[k].x,p[k].y);}rlEnd();rlSetTexture(0);
}
inline Vector2 projected(Vector2 p,float y){auto q=shadow_math::billboard(p.x,p.y,y);return {q.x,q.y};}
inline void sprite(Texture2D texture,Rectangle bounds,Vector2 base,bool inverted=true){
 std::array<Vector2,4> p={projected({bounds.x,bounds.y},base.y),projected({bounds.x,bounds.y+bounds.height},base.y),
 projected({bounds.x+bounds.width,bounds.y+bounds.height},base.y),projected({bounds.x+bounds.width,bounds.y},base.y)};
 float top=inverted?1:0,bottom=1-top;
 quad(texture,p,{{{0,top},{0,bottom},{1,bottom},{1,top}}});
}
inline void supportedSprite(const marsh_footprints::Profile& support,Texture2D texture,Rectangle src,Rectangle local,Vector2 base,float size,float pivot){
 if(!texture.id)return;
 const auto uv=[&](float x,float y){return Vector2{(src.x+(x-local.x)*src.width/local.width)/texture.width,
  (src.y+(y-local.y)*src.height/local.height)/texture.height};};
 const auto at=[&](float x,float y){
  auto q=marsh_footprints::castPoint(support,x,y);
  return Vector2{base.x+(q.x-90)*size,base.y+(q.y-pivot)*size};
 };
 float left=local.x;
 for(int i=0;i<=support.count;i++){
  const float right=i==support.count?local.x+local.width:support.feet[i].x;
  const float a=marsh_footprints::groundRow(support,left),b=marsh_footprints::groundRow(support,right);
  const auto strip=[&](float tl,float tr,float bl,float br){
   quad(texture,{{at(left,tl),at(left,bl),at(right,br),at(right,tr)}},
                {{uv(left,tl),uv(left,bl),uv(right,br),uv(right,tr)}});
  };
  strip(local.y,local.y,a,b);
  strip(a,b,local.y+local.height,local.y+local.height);
  left=right;
 }
}
inline void marshSprite(int id,Texture2D texture,Rectangle src,Rectangle local,Vector2 base,float size){
 supportedSprite(marsh_footprints::profiles[id],texture,src,local,base,size,208.f);
}
inline void prop(const Prop& value){
 Vector2 base=screen(value.pos);Texture2D texture=propArt[value.type].texture;visibleCasters++;
 if(value.type>=MarshPropStart&&value.type<RidgePropStart){
  marshSprite(value.type-MarshPropStart,texture,{0,float(texture.height),float(texture.width),-float(texture.height)},
              {0,0,180,230},base,propArtSize(value));return;
 }
 if(game.inMarsh()&&value.type==13&&volcano_art::gateFrame().id){
  marshSprite(marsh_footprints::Portal,volcano_art::gateFrame(),{0,0,360,460},{0,0,180,230},base,value.size);return;
 }
 if(value.type==13&&volcano_art::gateFrame().id){sprite(volcano_art::gateFrame(),{base.x-90*value.size,base.y-208*value.size,180*value.size,230*value.size},base,false);return;}
 if(value.type==ForestDecorationStart){
  supportedSprite(caldera_tree_fit::logProfile,texture,{0,float(texture.height),float(texture.width),-float(texture.height)},
                  {0,0,180,230},base,propArtSize(value),propFootRow(value.type));
  return;
 }
 if(caldera_tree_fit::supports(value.type)&&ridge_art::supportIndex(value.type)<0){
  const bool atlas=volcanoSceneryProp(value.type);
  if(atlas)texture=volcano_art::propTexture(value);
  caldera_tree_fit::strips(caldera_tree_fit::mount(value,base),atlas,true,
   [&](const auto& p,const auto& uv){quad(texture,p,uv);},atlas?volcano_art::propUV(value):Rectangle{0,0,1,1});
  return;
 }
 const float size=propArtSize(value);
 const int support=ridge_art::supportIndex(value.type);
 if(support>=0){
  supportedSprite(ridge_art::supports[support],texture,{0,float(texture.height),float(texture.width),-float(texture.height)},
                  {0,0,180,230},base,size,propFootRow(value.type));return;
 }
 if(value.type==RidgeMirror){
  const int index=game.ridgeMirrorAt(value.pos,.01f);
  if(index>=0){
   ridge_art::mirrorStrips(index,base,size,false,[&](auto points,const auto& uv){
    for(auto& q:points)q=projected(q,base.y);quad(texture,points,uv);
   });return;
  }
 }
 if(!tree_wind::moves(value.type)){sprite(texture,{base.x-90*size,base.y-propFootRow(value.type)*size,180*size,230*size},base);return;}
 // Use the exact same connected wind strips as the crown artwork.
 const auto& wind=tree_wind::samples(value,game.time);
 const int step=graphicsQuality.detail().plantStep;
 rlCheckRenderBatchLimit(46*4);rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(255,255,255,255);
 for(int y=0;y<230;y+=step){
  const int end=std::min(y+step,230);
  const auto band=prop_coverage::profiles[value.type].strip(y,end,texture.id);
  if(band.empty())continue;
  float top=base.y+(y-208)*size,bottom=base.y+(end-208)*size;
  float left0=base.x+(-90+(tree_wind::cached?wind.bends[y/5]:treeBend(value,float(y),game.time)))*size;
  float left1=base.x+(-90+(tree_wind::cached?wind.bends[end/5]:treeBend(value,float(end),game.time)))*size;
  const float a=band.left*180*size,b=band.right*180*size;
  const auto vertex=[&](float x,float yy,float u,float v){
   auto q=projected({x,yy},base.y);rlTexCoord2f(u,v);rlVertex2f(q.x,q.y);
  };
  // Projecting onto the ground reverses the winding of the upright strip.
  vertex(left0+a,top,band.left,1-y/230.f);
  vertex(left0+b,top,band.right,1-y/230.f);
  vertex(left1+b,bottom,band.right,1-end/230.f);
  vertex(left1+a,bottom,band.left,1-end/230.f);
 }
 rlEnd();rlSetTexture(0);
}
template<class Draw>inline void billboard(float anchorY,Draw draw){
 // The affine ground projection is also used for vector art such as Eldrin.
 float matrix[]={1,0,0,0,-shadow_math::LightX,-shadow_math::LightY,0,0,0,0,1,0,
                 shadow_math::LightX*anchorY,(1+shadow_math::LightY)*anchorY,0,1};
 rlPushMatrix();rlMultMatrixf(matrix);draw();rlPopMatrix();
}
inline void player(Vector2 p,float size=1,const AnimationState* special=nullptr){
 actor_art::shadowCacheKey=0;
 actor_art::drawPlayer(game,p.x,p.y,size,special);
 actor_art::shadowCacheKey=-1;visibleCasters++;
}
inline void mage(Vector2 p,float size,float time,float casting){
 billboard(p.y,[&]{eldrin_art::draw(p,size,time,casting,false);});visibleCasters++;
}
inline void furniture(int type,Vector2 base,float time,int floor){
 if(type==CharmerObjectType){
  billboard(base.y,[&]{charmer_art::draw(base,time);});++visibleCasters;return;
 }
 if(type==MerchantObjectType){
  constexpr float size=tower_furniture::MerchantScale;
  billboard(base.y+14.f*size,[&]{tower_furniture::drawSprite(tower_furniture::MerchantSprite,base,size,WHITE,false,time);});
  ++visibleCasters;return;
 }
 auto parts=tower_furniture::parts(type,time,floor);
 for(int i=0;i<parts.count;i++){
  const auto& part=parts.values[i];if(part.id==tower_furniture::Flame)continue; // A flame emits light.
  Vector2 at{base.x+part.shift.x,base.y+part.shift.y};
  const auto& ground=tower_furniture::groundShadows[part.id];
  if(ground.art.id)shadow_geometry::draw(ground,at);
  else billboard(base.y,[&]{tower_furniture::drawPart(part,base,time);});
 }visibleCasters++;
}
inline void arrow(const Arrow& shot){
 arrow_art::draw(shot,true);
}
inline bool near(Vector2 p,float extent=240){return p.x>-extent&&p.x<WorldW+extent&&p.y>-extent*.5f&&p.y<WorldH+extent*.6f;}
inline void beginMaskBlend(){
 // Treat overlapping faces and casters as a coverage union, including during a fade.
 rlSetBlendFactors(RL_ONE,RL_ONE,RL_MAX);
 BeginBlendMode(BLEND_CUSTOM);
}
inline void legacyCorpseShadow(const Enemy& e,Vector2 p){
 const float progress=e.deathProgress(),weight=enemy_death::restingBlend(e.type,progress);
 const auto& ground=fallen_art::spriteFor(e).ground;
 // Overlap full-strength intervals so shared silhouette pixels keep their density.
 const float outgoing=ground.art.id?enemy_death::ease(2*(1-weight)):1.f;
 const float incoming=enemy_death::ease(2*weight);
 animatedLegacyCorpse(e,p.x,p.y,progress,BLANK,nullptr,true,outgoing);
 if(e.type==3&&incoming>0&&actor_art::guardianSpread(progress)<1){
  actor_art::Rig fragments(p.x,p.y,GuardianBodyScale,e.animation.direction,true);
  actor_art::buildFallenGuardian(fragments,e.deathSide(),actor_art::guardianSpread(progress));
  fragments.drawShadow(incoming);
 }else shadow_geometry::draw(ground,p,incoming);
}
inline void contactShadow(Vector2 p,Rectangle base,float coverage){
 if(coverage<=0)return;
 const Vector2 center{p.x+base.x+base.width*.5f,p.y+base.y+base.height*.5f};
 constexpr int Segments=24;
 std::array<Vector2,Segments+2> fan;
 fan[0]=center;
 for(int i=0;i<=Segments;i++){
  const float angle=i*(2*PI/Segments);
  fan[i+1]={center.x+std::cos(angle)*base.width*.5f,center.y+std::sin(angle)*base.height*.5f};
 }
 DrawTriangleFan(fan.data(),int(fan.size()),Fade(WHITE,coverage));
}
inline bool footprintReady(){
 return footprintShader.id&&footprintUniforms.bounds>=0&&footprintUniforms.knots>=0&&footprintUniforms.count>=0;
}
template<std::size_t N>inline void softFootprint(Vector2 base,const std::array<Vector4,N>& knots){
 static_assert(N>=2&&N<=11);
 Vector2 low{knots[0].x,knots[0].y},high=low;
 for(const auto k:knots){
  low.x=std::min(low.x,k.x-k.z);low.y=std::min(low.y,k.y-k.z);
  high.x=std::max(high.x,k.x+k.z);high.y=std::max(high.y,k.y+k.z);
 }
 const Vector4 bounds{low.x,low.y,high.x-low.x,high.y-low.y};
 const float left=base.x+low.x,right=base.x+high.x;
 const float top=base.y+low.y*ActorGroundSquash,bottom=base.y+high.y*ActorGroundSquash;
 constexpr int count=int(N);
 BeginShaderMode(footprintShader);
 SetShaderValue(footprintShader,footprintUniforms.bounds,&bounds,SHADER_UNIFORM_VEC4);
 SetShaderValueV(footprintShader,footprintUniforms.knots,knots.data(),SHADER_UNIFORM_VEC4,count);
 SetShaderValue(footprintShader,footprintUniforms.count,&count,SHADER_UNIFORM_INT);
 quad({rlGetTextureIdDefault()},{{{left,top},{left,bottom},{right,bottom},{right,top}}},{{{0,0},{0,1},{1,1},{1,0}}});
 BeginShaderMode(maskShader);
}
inline void leechGroundShadow(const Enemy& enemy,const marsh_art::ActorFrame& pose,Vector2 base){
 const auto offset=marsh_art::leechOffset(enemy,pose);
 base={base.x+offset.x,base.y+offset.y};
 const float yaw=(pose.bearing+pose.residual)*2.f*PI/marsh_art::Facings;
 const auto spine=marsh_leech::follow(enemy.crawlGrip,pose.gaitPhase,yaw,pose.gaitWeight);
 const auto fall=pose.clip==marsh_art::clips::Death?
                  marsh_art::fall::sample(marsh_art::fall::Leech,pose.phase):std::array<float,3>{};
 const auto axis=marsh_leech::axis(yaw);
 const float scale=marsh_art::actorScale(pose.species),side=float(enemy.deathSide());
 const auto contact=[&](ActorFacing point,float station){
  if(fall[2]==0.f)return point;
  const auto move=marsh_art::leech::fallOffset(station,axis,side,fall[2]);
  return ActorFacing{point.x+scale*move.x,point.y+scale*move.y};
 };
 const auto knot=[](ActorFacing p,float radius,float opacity,float relief){
  return Vector4{p.x+shadow_math::LightX*relief,(p.y+shadow_math::LightY*relief)/ActorGroundSquash,radius,opacity};
 };
 constexpr int Samples=(marsh_leech::Rings+1)/2;
 std::array<Vector4,Samples+1> knots{};
 const float front=std::sin(PI*marsh_leech::reach(pose.gaitPhase));
 const float rear=std::sin(PI*marsh_leech::pull(pose.gaitPhase));
 knots[0]=knot(contact(spine.mouth,0.f),13.4f,.86f-.12f*front*front*pose.gaitWeight,6.f-.54f*fall[0]);
 for(int i=0;i<Samples;i++){
  const float t=float(i)/(Samples-1),end=t*t*t*t;
  const float width=1.f-.47f*t*t+.09f*std::sin(PI*t);
  // Leave a soft cast beyond the visible belly while the mask still meets the suckers.
  const float relief=(7.f+12.f*std::sin(PI*t))*(1.f-.15f*fall[1]);
  knots[i+1]=knot(contact(spine.rings[i*2].point,t),19.5f*width,
                  .92f-.12f*end*rear*rear*pose.gaitWeight,relief);
 }
 softFootprint(base,knots);
}
inline Vector2 wispShadowCore(const marsh_art::ActorFrame& pose){
 using namespace marsh_art;
 if(pose.clip!=clips::Walk||walkingMarks[pose.species].empty())return lightCore(pose);
 auto rest=pose;rest.gaitWeight=0.f;
 const auto idle=lightCore(rest);
 const float heading=pose.bearing+pose.residual,phase=pose.gaitPhase*WalkFrames;
 const int b=int(std::floor(heading)),s=int(std::floor(phase));
 const float turn=heading-b,step=phase-s;
 const auto mark=[&](int b0,int s0){
  const auto& m=walkingMarks[pose.species][(b0+Facings)%Facings*WalkFrames+(s0%WalkFrames)];
  return Vector2{m.light[0]/16.f,m.light[1]/16.f};
 };
 const auto lerp=[](Vector2 a,Vector2 b,float w){return Vector2{interpolate(a.x,b.x,w),interpolate(a.y,b.y,w)};};
 const auto left=lerp(mark(b,s),mark(b,s+1),step),right=lerp(mark(b+1,s),mark(b+1,s+1),step);
 return lerp(idle,lerp(left,right,turn),pose.gaitWeight);
}
inline std::array<Vector4,3> wispShadowFootprint(const marsh_art::ActorFrame& pose){
 const auto core=wispShadowCore(pose);
 const float scale=marsh_art::actorScale(pose.species);
 const float height=std::clamp(-core.y*scale,20.f,66.f)*.63f;
 const float yaw=(pose.bearing+pose.residual)*2.f*PI/marsh_art::Facings;
 const float x=core.x*scale*.78f,y=shadow_math::LightY*height/ActorGroundSquash;
 const float cast=shadow_math::LightX*height;
 return {{{-.6f-5.f*std::cos(yaw),-4.f*std::sin(yaw),5.8f,.27f},
          {x+cast*.58f,y*.58f,8.5f,.42f},{x+cast,y,10.6f,.51f}}};
}
inline float keeperShadowGround(float x,const std::array<marsh_art::clips::Foot,2>& feet){
 const float center=(feet[0].x+feet[1].x)*.5f;
 const float separation=feet[1].x-feet[0].x;
 // When the feet cross in projection, use their shared ground height.
 // The slope must go through zero before the left and right supports swap.
 const float width=std::abs(separation);
 const float spread=std::clamp((width-3.f)/25.f,0.f,1.f);
 const float balance=std::clamp((x-center)*std::copysign(1.f,separation)/std::max(1.f,width),-.5f,.5f);
 const float weight=.5f+balance*spread*spread*(3.f-2.f*spread);
 return marsh_art::interpolate(feet[0].y,feet[1].y,weight);
}
inline void marshActorShadow(const Enemy& enemy,Vector2 base){
 const auto pose=marsh_art::actorFrame(enemy,marsh_art::fallPhase(enemy));
 if(marsh_art::rigs[pose.species].marks.empty())return;
 if(enemy.type==MarshLeech&&marsh_art::leech::ready()&&footprintReady()){
  leechGroundShadow(enemy,pose,enemy.alive?base:fractionalActorAnchor(enemy.pos,base));
  return;
 }
 if(enemy.alive&&enemy.type==MarshLight&&footprintReady()){
  softFootprint(base,wispShadowFootprint(pose));
  return;
 }
 const auto& mesh=marsh_art::surface(pose);
 const auto feet=marsh_art::supports(pose);
 const float scale=marsh_art::actorScale(pose.species);
 const float leftY=feet[0].rx>0?feet[0].y:feet[1].y,rightY=feet[1].rx>0?feet[1].y:feet[0].y;
 constexpr float standingRelief[]={.65f,.17f,.69f,.82f};
 const float fall=pose.clip==marsh_actor_frames::Death?pose.phase:0.f;
 const float bellyContact=mesh.toadPlanted;
 const float relief=standingRelief[pose.species]*(1-.54f*fall)*(1-.72f*bellyContact);
 const bool keeper=enemy.type==BellKeeper&&enemy.alive;
 // Project the very same articulated outline used for drawing and picking. The
 // near/far feet sit at different depths even when one leg crosses the other.
 marsh_art::drawLayers(pose,mesh,WHITE,2,[&](Vector2 v){
  const float t=std::clamp((v.x-feet[0].x)/std::max(1.f,feet[1].x-feet[0].x),0.f,1.f);
  const float height=keeper?keeperShadowGround(v.x,feet):marsh_art::interpolate(leftY,rightY,t);
  const float ground=marsh_art::interpolate(height,mesh.toadBelly.y,bellyContact);
  const float elevation=std::max(0.f,ground-v.y);
  return Vector2{base.x+scale*(v.x+shadow_math::LightX*elevation*relief),
                 base.y+scale*(v.y+elevation*(1+shadow_math::LightY*relief))};
 });
 BeginShaderMode(maskShader);
 if(bellyContact>0.f){
  const float x=mesh.toadBelly.x*scale,y=mesh.toadBelly.y*scale;
  if(footprintReady()){
   const float depth=(y+1.5f)/ActorGroundSquash;
   softFootprint(base,std::array<Vector4,3>{{
    {x-13.f*scale,depth,11.f*scale,.78f*bellyContact},
    {x,depth,12.f*scale,.96f*bellyContact},
    {x+13.f*scale,depth,11.f*scale,.78f*bellyContact}}});
  }else contactShadow(base,{x-24.f*scale,y-4.f*scale,48.f*scale,10.f*scale},.88f*bellyContact);
 }
 for(const auto& foot:feet){
  if(foot.rx<=0)continue;
  // The lantern often rests on a single filament. Keep its contact visible after the
  // mask is filtered, centered on that frame's actual touching tip.
  const bool filament=enemy.type==MarshLight;
  const float rx=std::max(filament?3.6f:1.7f,foot.rx*scale*1.25f);
  const float ry=std::max(filament?2.65f:1.35f,rx*.40f);
  contactShadow(base,{foot.x*scale-rx,foot.y*scale-ry,2*rx,2*ry},.86f*(1.f-bellyContact));
 }
 if(marsh_art::toad::articulated(pose)){
  const auto contact=[&](const auto& legs){
   const float rx=3.4f+1.6f*bellyContact,ry=1.5f+1.f*bellyContact;
   for(const auto& leg:legs)
    contactShadow(base,{leg.sole.x*scale-rx,leg.sole.y*scale-ry,2*rx,2*ry},
                  (.60f+.23f*bellyContact)*leg.support*leg.support);
  };
  if(marsh_art::toad::hindDorsal)contact(marsh_art::toad::legs(pose,mesh));
  if(marsh_art::toad::frontInk.id)contact(marsh_art::toad::frontLegs(pose,mesh));
 }
}
inline Rectangle paintedGroundFootprint(const Enemy& e){
 if(e.type==CinderhornType)return regional_enemy_art::cinderhornFootprint(e);
 if(e.type==SporekinType)return regional_enemy_art::sporekinFootprint(e);
 return {};
}
inline bool paintedCorpseShadow(const Enemy& e,Vector2 p){
 const float progress=e.deathProgress(),weight=e.corpseGrounded()?1.f:enemy_death::restingBlend(e.type,progress);
 if(newDesertEnemy(e.type)){
  // The reaper can land diagonally with a detached sickle, and the jackal
  // can fall end-on. A fixed ellipse leaves a gap beneath either pose.
  if(weight<1){
   billboard(p.y,[&]{regionalCorpse(e,p.x,p.y,BLANK,nullptr,true,1-weight);});
   BeginShaderMode(maskShader);
  }
  if(weight>0){
   regionalCorpse(e,p.x+1,p.y+2,BLANK,nullptr,true,weight);
   BeginShaderMode(maskShader);
  }
  return true;
 }
 const auto base=paintedGroundFootprint(e);
 if(base.width<=0)return false;
 if(weight<1){
  billboard(p.y,[&]{regionalCorpse(e,p.x,p.y,BLANK,nullptr,true,enemy_death::ease(2*(1-weight)));});
 }
 contactShadow(p,base,enemy_death::ease(2*weight));
 return true;
}
inline void calderaCorpseShadow(const Enemy& e,Vector2 p){
 if(e.type==ObsidianSentinelType){
  // The receiving mesh already samples height at every point. Stamp the
  // actual loose plates into that flat mask, leaving gaps between them.
  const float phase=e.corpseGrounded()?1.f:std::min(e.deathProgress()/enemy_death::groundContact(e.type),1.f);
  const float landed=enemy_death::window(phase,.55f,.94f);
  if(landed<1){
   volcano_actors::death(e,p.x,p.y,e.deathProgress(),BLANK,nullptr,true,1-landed);
   BeginShaderMode(maskShader);
  }
  if(landed>0){
   sentinel_death_art::fragmentsAt(e,p.x+landed,p.y+1.6f*landed,phase,BLANK,nullptr,true,landed,nullptr,true);
   BeginShaderMode(maskShader);
  }
  return;
 }
 const auto base=volcano_actors::groundFootprint(e);
 const float weight=base.width<=0?0.f:e.corpseGrounded()?1.f:enemy_death::restingBlend(e.type,e.deathProgress());
 if(weight<1){
  volcano_actors::death(e,p.x,p.y,e.deathProgress(),BLANK,nullptr,true,enemy_death::ease(2*(1-weight)));
  // Restore coverage before drawing the fading contact patch; it needs
  // the caster's opacity in the red channel, just like the next object.
  if(volcano_actors::turn_art::forType(e.type)&&volcano_actors::turn_art::filtered())BeginShaderMode(maskShader);
 }
 // The silhouette is painted from an elevated camera. Its full height must
 // not be cast as though the corpse were still standing over the terrain.
 contactShadow(p,base,enemy_death::ease(2*weight));
}
inline void prepare(bool chamber=false){
 tree_wind::beginFrame();
 init();ready=false;chamberFrame=chamber;visibleCasters=0;preparedActors=0;
 // Snap the mask origin to the chosen grid so it cannot shimmer when the
 // camera moves by one native pixel. The composite restores the remainder.
 const float divisor=float(graphicsQuality.detail().shadowDivisor);
 maskScale=chamber?1.f:renderScale/divisor;maskOffset={};
 int width=int(std::ceil((chamber?W:WorldW)*double(maskScale)-.001)),height=int(std::ceil((chamber?H:WorldH)*double(maskScale)-.001));
 if(!chamber){
  const auto camera=cameraPixels();
  auto snap=[&](float v){return (v-std::floor(v/divisor)*divisor+divisor)/renderScale;};
  maskOffset={snap(camera.x),snap(camera.y)};width+=2;height+=2;
 }
 const bool raised=!chamber&&!game.inTower()&&!game.inMarsh()&&!game.inRidge();
 if(raised){maskOffset.y+=terrain_height::MaxPixels;height+=int(std::ceil(terrain_height::MaxPixels*maskScale*2));}
 if(!mask.id||mask.texture.width!=width||mask.texture.height!=height){
  if(mask.id)UnloadRenderTexture(mask);
  mask=render_targets::colorOnly(width,height);
  SetTextureFilter(mask.texture,TEXTURE_FILTER_BILINEAR);
  // The blur footprint crosses the texture edge. Never borrow a caster
  // from the opposite side of the screen.
  SetTextureWrap(mask.texture,TEXTURE_WRAP_CLAMP);
 }
 if(!mask.id||!IsShaderValid(maskShader)||!IsShaderValid(softShader))return;
 struct FlatScope{bool previous;FlatScope(bool active):previous(flatGroundProjection){flatGroundProjection=active;}~FlatScope(){flatGroundProjection=previous;}} flatScope(raised);
 actor_art::beginShadowFrame();shadow_geometry::beginBatch(maskShader);BeginTextureMode(mask);ClearBackground(BLANK);BeginMode2D({{maskOffset.x*maskScale,maskOffset.y*maskScale},{0,0},0,maskScale});
 BeginShaderMode(maskShader);beginMaskBlend();rlDisableBackfaceCulling();
 if(chamber){
  float time=intro.chamber()?intro.time:towerStory.time;
  float charge=intro.chamber()?(intro.phase==IntroPhase::Charging?storyEase(intro.age/IntroSequence::ChargeTime):intro.phase==IntroPhase::Departing?1:0):0;
  const ChamberCast cast(time);
  actor_art::shadowElevation=charge*24;player({cast.hero.x,cast.hero.y-charge*24},cast.heroSize,&cast.pose);actor_art::shadowElevation=0;
  mage(cast.mage,cast.mageSize,time,charge);
  // The finale's masonry and lights already cast shadows on the painted floor.
  if((intro.chamber()&&!eldrin_art::chamber.id)||(!intro.chamber()&&!towerStory.finale())){
   for(float x:{242.f,1200.f})billboard(511,[&]{intro_art::pillar(x,181,330);});
   billboard(490,[&]{intro_art::candle(329,490,time);});billboard(494,[&]{intro_art::candle(1118,494,time+2);});
  }
 }else if(game.inTower()){
  player(screen(game.player));
  const auto& furnishings=game.furnishings();
  for(const auto& object:furnishings)furniture(object.type,screen(object.pos),game.time,game.towerFloor);
  for(int dir:{1,-1})if(game.stairPresent(dir)){shadow_geometry::draw(tower_stairs::groundShadows[tower_stairs::index(dir)],screen(towerStairBase(dir)));visibleCasters++;}
  if(game.towerFloor==0)mage(screen(MagePosition),eldrin_art::WorldSize,game.time,towerStory.phase==TowerPhase::TravelOut?storyEase(towerStory.age/.9f):0);
 }else{
  const WorldView view;
  for(const auto& p:game.props){
   if(!view.prop(p,true))continue;
   Vector2 q=screen(p.pos);
   // Projected bounds include the crown, ground pivot and maximum wind bend.
   const float size=propArtSize(p);
   if(q.x>-260*size&&q.x<WorldW+115*size&&q.y>-70*size&&q.y<WorldH+12*size)prop(p);
  }
  if(game.inMarsh())for(const auto& chest:game.chests)if(chest.location==game.location){
   Vector2 at=screen(chest.pos);if(!near(at,120))continue;
   const bool raised=chest.opened&&treasure_art::lidFrame(chest)>=0;
   treasure_art::layers(chest,[&](Texture2D tex,Texture2D,const unsigned char*,Rectangle src){
    marshSprite(raised?marsh_footprints::OpenChest:marsh_footprints::ClosedChest,tex,src,{-38,25,256,256},at,treasure_art::Scale);
   });
   visibleCasters++;
  }
  if(game.inRidge())for(const auto& chest:game.chests)if(chest.location==game.location){
   const auto at=screen(chest.pos);if(!near(at,110))continue;
   const Rectangle r=treasure_art::bounds(chest,at);
   treasure_art::layers(chest,[&](Texture2D tex,Texture2D,const unsigned char*,Rectangle src){
    const float u=src.x/tex.width,v=src.y/tex.height,u1=(src.x+src.width)/tex.width,v1=(src.y+src.height)/tex.height;
    quad(tex,{{projected({r.x,r.y},at.y),projected({r.x,r.y+r.height},at.y),
         projected({r.x+r.width,r.y+r.height},at.y),projected({r.x+r.width,r.y},at.y)}},
         {{{u,v},{u,v1},{u1,v1},{u1,v}}});
   });
   visibleCasters++;
  }
  actor_art::creaturePreparation.begin();
  for(const auto& e:game.enemies){
   if(!view.actor(e))continue;
   const auto feet=e.alive?livingEnemyScreen(e):screen(e.pos);
   Vector2 p=e.alive?feet:corpseDrawPoint(e,feet);
   const ground_support::Plane::Scope ridgeFit(!e.alive&&game.inRidge()?CorpseSupport(e,feet).plane:ground_support::Plane{});
   const bool simple=graphicsQuality.detail().contactShadows&&e.alive&&!enemyBoss(e.type);
   if(simple){
    if(!near(p,210))continue;
    const float r=std::clamp(e.radius()*51.f,13.f,45.f);
    contactShadow(p,{-r,-r*.42f,2*r,r*.88f},.84f);
    if(marshEnemy(e.type)||regionalEnemy(e.type)||ridgeResident(e.type)||e.type>=VolcanoFirstType){
     ++visibleCasters;continue;
    }
   }
   if(!e.alive&&!e.corpseGrounded()&&e.type<LegacyEnemyTypeCount){
    if(near(p,270)){legacyCorpseShadow(e,p);visibleCasters++;}
    continue;
   }
   if(e.type==CopperOwl){
    if(near(p,245)&&!e.alive){
     // Grow the projected mask during the final descent alongside the
     // contact shadow, instead of switching on a full silhouette at impact.
     const auto state=ridge_art::owlState(e);
     const auto ink=Fade(WHITE,enemy_death::window(state.ground,.60f,1.f));
     if(ink.a){
      const auto drawing=ridge_art::owlDrawing(state);
      billboard(p.y,[&]{ridge_art::paintOwl(drawing,p.x,p.y-drawing.anchorY,1,ink);});
      visibleCasters++;
     }
    }
    continue;
   }
   if(ridgeResident(e.type)){
    if(!e.alive)p=fractionalActorAnchor(e.pos,p);
    if(near(p,175)){billboard(p.y,[&]{ridge_residents::draw(e,p.x,p.y,BLANK,nullptr,true);});visibleCasters++;}
    continue;
   }
   if(marshEnemy(e.type)){if(near(p,210)){marshActorShadow(e,p);visibleCasters++;}continue;}
   if(regionalEnemy(e.type)){
    if(near(p,215)){
     if(e.alive||!paintedCorpseShadow(e,p))
      billboard(p.y,[&]{if(e.alive)regional_enemy_art::draw(e,p.x,p.y,BLANK,nullptr,true);else regionalCorpse(e,p.x,p.y,BLANK,nullptr,true);});
     if(!e.alive)beginMaskBlend();
     visibleCasters++;
    }
    continue;
   }
   if(e.alive){
    float half=enemyBoss(e.type)?150:90,height=enemyInfo(e.type).visualHeight;
    bool casts=p.x>-(half+shadow_math::LightX*height)&&p.x<WorldW+half
           &&p.y>-(half*.55f+shadow_math::LightY*height)&&p.y<WorldH+half*.55f;
    bool body=p.x>-140&&p.x<WorldW+140&&p.y>-20&&p.y<WorldH+160;
    if(!casts&&!body)continue;
    actor_art::shadowCasting=casts&&!simple;actor_art::shadowCacheKey=100+e.id;
    actor_art::drawEnemy(e,p.x,p.y);
    actor_art::shadowCacheKey=-1;actor_art::shadowCasting=true;
   }else if(e.type>=VolcanoFirstType){
    if(near(p,200))calderaCorpseShadow(e,p);
   }else{
    const auto& shadow=fallen_art::spriteFor(e).ground;
    const auto& tex=shadow.art.texture;
    if(p.x+tex.width*.5f-shadow.origin.x<0||p.x-shadow.origin.x>WorldW||p.y+tex.height*.5f-shadow.origin.y<0||p.y-shadow.origin.y>WorldH)continue;
    shadow_geometry::draw(shadow,p);
   }
   // Directional cutouts merge their layers with a dedicated coverage shader.
   if(e.alive&&volcano_actors::turn_art::forType(e.type)&&volcano_actors::turn_art::filtered())BeginShaderMode(maskShader);
   visibleCasters++;
   if(e.alive&&e.type==3&&e.boulderWindup>0&&guardian_art::stone.id){
    auto socket=Game::boulderHand(e,e.boulderProgress());Vector2 p=screen(socket.ground);
    if(near(p,200))sprite(guardian_art::stone,{p.x-BoulderSpriteSize*.5f,p.y-socket.height-BoulderSpriteSize*.5f,BoulderSpriteSize,BoulderSpriteSize},p,false);
   }
  }
  actor_art::creaturePreparation.dispatch();
  for(int k=0;k<Game::ShrineCount;k++)if(const auto* s=game.shrine(k)){
   const auto p=screen(s->pos);
   if(near(p,200)){billboard(p.y,[&]{shrine_art::draw(k,p,1.f,true);});visibleCasters++;}
  }
  if(game.hasFountains())for(int i=0;i<FountainCount;i++){Vector2 p=screen(game.fountains()[i]);if(near(p,200)){billboard(p.y,[&]{fountain_art::draw(i,false);});visibleCasters++;}}
  for(const auto& shot:game.arrows)if(near(screen(shot.pos),70)){arrow(shot);visibleCasters++;}
  for(const auto& b:game.boulders){Vector2 p=screen(b.pos);if(near(p,200)&&guardian_art::stone.id){sprite(guardian_art::stone,{p.x-BoulderSpriteSize*.5f,p.y-b.height-BoulderSpriteSize*.5f,BoulderSpriteSize,BoulderSpriteSize},p,false);visibleCasters++;}}
  for(const auto& impact:game.boulderImpacts)if(near(screen(impact.pos),180)&&guardian_art::fragments.id)for(int piece=0;piece<guardian_break::Pieces;piece++){
   Vector2 p=guardian_art::fragmentGround(impact,piece);billboard(p.y,[&]{guardian_art::fragment(impact,piece);});visibleCasters++;
  }
  if(!game.dead()||int(game.time*5)%2==0)player(screen(game.player));
  if(game.sandTrapped()){Vector2 p=screen(game.player);billboard(p.y,[&]{sand_prison::drawMound(p,false);sand_prison::drawMound(p,true);});}
  for(const auto& item:game.forage)if(!item.value.empty()&&view.nearPoint(item.pos,45,45,45)&&near(screen(item.pos),40)&&(dragging.place!=Place::Forage||dragging.index!=item.id)){
   Vector2 p=screen(item.pos);billboard(p.y,[&]{icon(item.value,p.x,p.y-12,.68f);});visibleCasters++;
  }
 }
 for(const auto& item:game.ground)if(game.groundVisible(item)&&!item.value.empty()&&near(screen(item.pos),110)&&(dragging.place!=Place::Ground||dragging.index!=item.id||item.value.count>1)){
  if(ground_items::laidOut(item.value.kind))continue; // Contact shadow is drawn with the lying item.
  const auto at=ground_items::place(item,screen(item.pos));
  billboard(at.pivot.y,[&]{ground_items::draw(item,at);});visibleCasters++;
 }
 actor_art::creaturePreparation.finish();
 shadow_geometry::flushBatch();
 // A sprite-only batch may still be queued when there are no mesh casters.
 EndBlendMode();EndShaderMode();rlEnableBackfaceCulling();EndMode2D();EndTextureMode();
 preparedActors=int(actor_art::frameRigs.size());actor_art::endShadowPreparation();ready=true;soften();
}
inline void soften(){
 if(!ready)return;
 if(!softMask.id||softMask.texture.width!=mask.texture.width||softMask.texture.height!=mask.texture.height){
  if(softMask.id)UnloadRenderTexture(softMask);
  softMask=render_targets::colorOnly(mask.texture.width,mask.texture.height);
  SetTextureFilter(softMask.texture,TEXTURE_FILTER_BILINEAR);
  SetTextureWrap(softMask.texture,TEXTURE_WRAP_CLAMP);
 }
 BeginTextureMode(softMask);
 // One sampling grid for both axes, including the elevated terrain padding.
 // A narrow, symmetric coverage filter keeps contours legible in motion.
 float texel[]={1.f/mask.texture.width,1.f/mask.texture.height};
 float strength=chamberFrame?.32f:game.inDesert()?.34f:game.inTower()?.30f:.32f;
 float ink[]={.025f,.04f,.05f};
 SetShaderValue(softShader,uniforms.texel,texel,SHADER_UNIFORM_VEC2);
 SetShaderValue(softShader,uniforms.strength,&strength,SHADER_UNIFORM_FLOAT);
 SetShaderValue(softShader,uniforms.ink,ink,SHADER_UNIFORM_VEC3);
 float logicalSize[]={mask.texture.width/maskScale,mask.texture.height/maskScale};
 Vector2 floor=screen(TowerCenter);float receiver[]={floor.x+maskOffset.x,floor.y+maskOffset.y,game.inTower()?TowerRadius*56.5685f:0.f,TowerRadius*28.2843f};
 if(chamberFrame){receiver[0]=720;receiver[1]=460;receiver[2]=540;receiver[3]=148;}
 SetShaderValue(softShader,uniforms.receiver,receiver,SHADER_UNIFORM_VEC4);
 SetShaderValue(softShader,uniforms.logicalSize,logicalSize,SHADER_UNIFORM_VEC2);
 BeginShaderMode(softShader);
 // The shader emits premultiplied coverage and writes every pixel.
 rlSetBlendFactors(RL_ONE,RL_ZERO,RL_FUNC_ADD);
 BeginBlendMode(BLEND_CUSTOM);
 DrawTexturePro(mask.texture,{0,0,float(mask.texture.width),-float(mask.texture.height)},{0,0,float(softMask.texture.width),float(softMask.texture.height)},{0,0},0,WHITE);native_world::endBlendMode();EndShaderMode();EndTextureMode();
}
inline void draw(){
 if(!ready||!softMask.id)return;
 // Filtering happens once at mask resolution, not nine times per world pixel.
 BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 if(!chamberFrame&&!game.inTower()&&!game.inMarsh()&&!game.inRidge())terrain_surface::draw(softMask.texture,true,maskScale,maskOffset);
 else DrawTexturePro(softMask.texture,{0,0,float(softMask.texture.width),-float(softMask.texture.height)},
 {-maskOffset.x,-maskOffset.y,softMask.texture.width/maskScale,softMask.texture.height/maskScale},{0,0},0,WHITE);
 native_world::endBlendMode();
}
}
