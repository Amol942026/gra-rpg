#pragma once
#include "generated/varkhor_rig.hpp"

// One set of bound plates for all bearings. Every pass uses the same joints,
// including the first frame of the six-part ash dissolve.
namespace basalt {
constexpr int Cell=256,Width=3*Cell,Height=6*Cell;
inline Texture2D art{},mask{};
// The tapered breastplate narrows toward the belt. The row at the
// jewel has a 0.36-cell half width; stay inside its painted bevel.
constexpr float JewelY=.431f,JewelHeight=.45f,ChestRadius=.34f;
inline std::array<Rectangle,18> clips{};
inline std::vector<unsigned char> alpha;
// During the short dissolve the CPU pointer must follow the same worn
// islands of the armour as the fragment shader in varkhor_death_art.hpp.
// Work in atlas cells at the cursor only. No GPU readback or per-frame map.
inline float plateCoverage(float s,float t,float wear){
 if(wear<=0)return 1;
 if(wear>=1)return 0;
 const float x=s/Cell,y=t/Cell;
 const auto frac=[](float v){return v-std::floor(v);};
 const auto seed=[&](float a,float b){
  float u=frac(a*.1031f),v=frac(b*.1030f),w=frac(a*.0973f);
  const float h=u*(v+33.33f)+v*(w+33.33f)+w*(u+33.33f);
  u+=h;v+=h;w+=h;
  return Vector2{frac((u+v)*w),frac((u+w)*v)};
 };
 const float u=frac(x),v=frac(y);
 const float wx=25*u+.31f*std::sin(59*v+std::sin(27*u));
 const float wy=30*v+.31f*std::sin(72*u+std::sin(27*v));
 const float sx=.96f*wx-.27f*wy+std::floor(x)*5;
 const float sy=.27f*wx+.96f*wy+std::floor(y)*11;
 float best=4,next=4,plate=0;
 for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i){
  const Vector2 p=seed(std::floor(sx)+i,std::floor(sy)+j);
  const float dx=i+.14f+.72f*p.x-frac(sx),dy=j+.14f+.72f*p.y-frac(sy);
  const float d=dx*dx+dy*dy;
  if(d<best){next=best;best=d;plate=p.x;}
  else next=std::min(next,d);
 }
 const float grain=seed(std::floor(x*139),std::floor(y*139)).y;
 float resistance=.36f*plate+.09f*grain+.64f*(1-v);
 float threshold=1.28f*wear-.10f;
 if(int(y)==0||int(y)==3){
  const float dx=(u-.5f)*.80f,dy=(v-.5f)*.62f;
  resistance=.43f*plate+.10f*grain+.55f*enemy_death::window(std::sqrt(dx*dx+dy*dy),.06f,.37f);
  threshold+=.11f*std::sin(3.141593f*wear);
 }
 const float rim=resistance-threshold;
 const float front=(1-enemy_death::window(std::abs(rim),.035f,.16f))*enemy_death::window(wear,0,.14f);
 const float seam=(1-enemy_death::window(next-best,.018f,.095f))*front;
 return enemy_death::window(rim-.038f*seam,-.035f,.047f);
}
inline bool samplePlate(float x,float y,float wear,float opacity){
 if(x<0||y<0||x>=Width||y>=Height||opacity<=0)return false;
 const float a=alpha[int(y)*Width+int(x)]*opacity;
 return a>64&&a*plateCoverage(x,y,wear)>64;
}

inline void unload(){
 if(art.id)UnloadTexture(art);
 if(mask.id)UnloadTexture(mask);
 art={};mask={};alpha.clear();
}
inline void load(){
 if(art.id)return;
 Image source=LoadImage("assets/media/varkhor-bazalt/zbroja.png");
 if(!source.data)return;
 if(source.width!=1152||source.height!=1152){UnloadImage(source);return;}
 ImageFormat(&source,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 ImageResize(&source,Width,Width);
 Image sheet=GenImageColor(Width,Height,BLANK);
 auto* dst=static_cast<Color*>(sheet.data);
 const auto* src=static_cast<const Color*>(source.data);
 // As for the legacy rig, the row is the wear index in the death shader.
 constexpr int index[]={8,-1,-1,6,7,7,6,7,7,0,1,0,3,4,5,3,4,5};
 for(int i=0;i<18;i++){
  const int c=index[i];if(c<0)continue;
  const int x=i%3*Cell,y=i/3*Cell;
  int l=Cell,t=Cell,r=0,b=0;
  for(int j=1;j<Cell-1;j++)for(int k=1;k<Cell-1;k++){
   Color pixel=src[(c/3*Cell+j)*Width+c%3*Cell+k];
   // Split each greave at the flexible ankle. The toe can now swing
   // around the heel without mirroring the whole boot halfway through a turn.
   if(c==7){
    const float instep=enemy_death::window(k,102,124)*enemy_death::window(j,150,180);
    const float edge=enemy_death::window(k,128,150)*enemy_death::window(j,141,162);
    pixel.a=static_cast<unsigned char>(pixel.a*(i%3==2?instep:1-edge));
   }
   if(pixel.a<12)continue;
   dst[(y+j)*Width+x+k]=pixel;
   if(pixel.a>96){l=std::min(l,k);t=std::min(t,j);r=std::max(r,k);b=std::max(b,j);}
  }
  clips[i]={float(x+l-1),float(y+t-1),float(r-l+3),float(b-t+3)};
 }
 // Bind the jewel in material space once, before filtering the atlas.
 // Cell 11 keeps the plain plate for the back face.
 const auto& chest=clips[9];
 const float w=.416f*chest.width,h=JewelHeight*chest.height;
 ImageDraw(&sheet,source,{2*Cell,13,Cell,Cell-13},
           {chest.x+.5f*(chest.width-w),chest.y+JewelY*chest.height-h*.5f,w,h},WHITE);
 UnloadImage(source);
 auto upload=[&](){
  auto tex=LoadTextureFromImage(sheet);
  GenTextureMipmaps(&tex);SetTextureFilter(tex,TEXTURE_FILTER_TRILINEAR);
  return tex;
 };
 art=upload();
 alpha.resize(Width*Height);
 for(int i=0;i<Width*Height;i++){
  alpha[i]=dst[i].a;
  dst[i]={255,255,255,alpha[i]};
 }
 mask=upload();
 UnloadImage(sheet);
 if(!art.id||!mask.id)unload();
}
struct Tile {
 int id;Vector2 center;float w,h,turn,light,alpha;bool mirror;
};
// All offsets are measured on the same pair of axes through the breastplate.
// The roll is applied *after* projecting the articulated offsets to the ground.
inline Vector2 offset(Vector2 p,float x,float y,float angle){
 auto v=varkhor_punch::Arm::rotate({x,y},angle*DEG2RAD);
 return {p.x+v.x,p.y+v.y};
}
struct Torso {
 Vector2 center;
 float x,z,roll;
 float width()const{return 53-7*x*x;}
 Vector2 gem()const{
  // The emissive centre sits slightly above the centre of the gold setting.
  // Match the breastplate radius used by plateSurface, in atlas units.
  const float arc=ChestRadius*Cell/clips[9].width;
  return offset(center,width()*arc*x,51*(JewelY-.054f*JewelHeight-.5f),roll);
 }
 float gemExposure()const{return enemy_death::window(z,.02f,.55f);}
 Vector2 mount(float across,float along,float y)const{
  return offset(center,z*across+x*along,y+.38f*(z*along-x*across),roll);
 }
};
struct Cape {
 // These two columns and the second row pass through the brass clasps.
 static constexpr float u[]={0,.078125f,.15625f,.2421875f,.328125f,.4140625f,.5f,
                             .5859375f,.671875f,.7578125f,.84375f,.921875f,1};
 static constexpr float v[]={0,.05f,.24f,.46f,.72f,1};
 static constexpr int cols=int(std::size(u))-1,rows=int(std::size(v))-1;
 Vector2 nodes[rows+1][cols+1]{};
 bool nearSide[cols]{};
 float opacity=1;
 void bind(Torso body,float gust,float trail,float drop,const BrokenParts* broken){
  if(broken){
   opacity=(*broken)[0].visibility;
   if(opacity<=0)return;
   const auto& wear=(*broken)[3];
   body.center.x+=wear.offset.x;body.center.y+=wear.offset.y;body.roll+=wear.turn;
  }
  constexpr float arc=1.07f,pinAngle=.6875f*arc;
  const float width=15/std::sin(pinAngle),depth=12.1f/std::cos(pinAngle);
  for(int j=0;j<=cols;j++){
   const float t=(2*u[j]-1)*arc;
   const float lateral=width*std::sin(t),behind=-depth*std::cos(t);
   if(j<cols){
    const float m=(u[j]+u[j+1]-1)*arc;
    nearSide[j]=body.z*width*std::cos(m)+body.x*depth*std::sin(m)<0;
   }
   for(int r=0;r<=rows;r++){
    const float d=std::max(0.f,(v[r]-.05f)/.95f);
    const float free=d*d*(1.55f-.55f*d);
    nodes[r][j]=body.mount(lateral+gust*free,behind-trail*free,
                            -15+59*(v[r]-.05f)+drop*free);
   }
  }
 }
 // The color pass, shadow, outline and mouse hit test share these triangles.
 template<class F> bool visit(bool front,F triangle)const{
  if(opacity<=0)return false;
  struct Vertex {Vector2 p;float s,t;};
  const auto point=[&](int i,int j){return Vertex{nodes[i][j],u[j],v[i]};};
  for(int j=0;j<cols;j++){
   if(nearSide[j]!=front)continue;
   for(int r=0;r<rows;r++){
    const auto a=point(r,j),b=point(r+1,j),c=point(r+1,j+1),d=point(r,j+1);
    if(triangle(a,b,c)||triangle(a,c,d))return true;
   }
  }
  return false;
 }
 static float cross(Vector2 a,Vector2 b,Vector2 c){
  return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
 }
 bool contains(Vector2 p,float wear=0)const{
  const auto& rect=clips[0];
  const auto hit=[&](auto a,auto b,auto c){
   const float area=cross(a.p,b.p,c.p);
   if(std::abs(area)<.0001f)return false;
   const float x=cross(p,b.p,c.p)/area,y=cross(p,c.p,a.p)/area,z=1-x-y;
   if(x<0||y<0||z<0)return false;
   const float s=rect.x+rect.width*(x*a.s+y*b.s+z*c.s);
   const float t=rect.y+rect.height*(x*a.t+y*b.t+z*c.t);
   return samplePlate(s,t,wear,opacity);
  };
  return visit(false,hit)||visit(true,hit);
 }
 void paint(Texture2D tex,Color tint,float dx,float dy,bool front)const{
  if(opacity<=0)return;
  const auto& rect=clips[0];
  if(tex.id==art.id)tint.r=tint.g=tint.b=front?242:218;
  rlCheckRenderBatchLimit(rows*cols*8);
  rlSetTexture(tex.id);
  rlBegin(RL_QUADS);
  rlColor4ub(tint.r,tint.g,tint.b,static_cast<unsigned char>(tint.a*opacity));
  const auto emit=[&](auto a){
   rlTexCoord2f((rect.x+a.s*rect.width)/Width,(rect.y+a.t*rect.height)/Height);
   rlVertex2f(a.p.x+dx,a.p.y+dy);
  };
  visit(front,[&](auto a,auto b,auto c){
   if(cross(a.p,b.p,c.p)>0)std::swap(b,c);
   emit(a);emit(b);emit(c);emit(c);
   return false;
  });
  rlEnd();
  rlSetTexture(0);
 }
};
struct ArmPose {
 Vector2 shoulder,elbow,fist;
 float depth,cover;
};
struct Pose {
 std::array<Tile,26> tiles{};
 int count=0;
 const BrokenParts* broken=nullptr;
 Torso frame{};
 Cape cape{};
 ArmPose arms[2]{};
 int cloakLayer=0;
 void plate(int id,Vector2 p,float w,float h,float angle=0,float light=1,bool mirror=false){
  if(w<.05f||h<.05f)return;
  float opacity=1;
  if(broken){
   const auto& wear=(*broken)[id/3];
   if(wear.visibility<=0)return;
   p.x+=wear.offset.x;p.y+=wear.offset.y;angle+=wear.turn;opacity=wear.visibility;
  }
  tiles[count++]={id,p,w,h,angle,light,opacity,mirror};
 }
 bool contains(Vector2 p)const{
  for(int i=count-1;i>=0;i--){
   const auto& a=tiles[i];
   Vector2 q=varkhor_punch::Arm::rotate({p.x-a.center.x,p.y-a.center.y},-a.turn*DEG2RAD);
   float u=.5f+(a.mirror?-q.x:q.x)/a.w,v=.5f+q.y/a.h;
   if(u<0||u>=1||v<0||v>=1)continue;
   const auto& src=clips[a.id];
   const float wear=broken?(*broken)[a.id/3].wear:0.f;
   if(samplePlate(src.x+src.width*u,src.y+src.height*v,wear,a.alpha))return true;
  }
  return cape.contains(p,broken?(*broken)[0].wear:0.f);
 }
 Rectangle bounds(float scale,bool glow)const{
  Vector2 lo=frame.center,hi=lo;
  const auto include=[&](Vector2 p,float r){
   lo.x=std::min(lo.x,p.x-r);lo.y=std::min(lo.y,p.y-r);
   hi.x=std::max(hi.x,p.x+r);hi.y=std::max(hi.y,p.y+r);
  };
  for(int i=0;i<count;++i){
   const auto& t=tiles[i];
   include(t.center,.5f*std::sqrt(t.w*t.w+t.h*t.h));
  }
  for(const auto& row:cape.nodes)for(auto p:row)include(p,0);
  if(glow)include(frame.gem(),42.f);
  return {lo.x*scale,lo.y*scale,(hi.x-lo.x)*scale,(hi.y-lo.y)*scale};
 }
 void paint(Texture2D tex,Color tint,float dx=0,float dy=0)const{
  cape.paint(tex,tint,dx,dy,false);
  for(int i=0;i<=count;i++){
   if(i==cloakLayer)cape.paint(tex,tint,dx,dy,true);
   if(i==count)break;
   const auto& a=tiles[i];
   auto src=clips[a.id];if(a.mirror)src.width=-src.width;
   Color color=tint;
   if(tex.id==art.id){
    color.r=color.g=color.b=static_cast<unsigned char>(255*a.light);
   }
   color.a=static_cast<unsigned char>(tint.a*a.alpha);
   DrawTexturePro(tex,src,{a.center.x+dx,a.center.y+dy,a.w,a.h},{a.w*.5f,a.h*.5f},a.turn,color);
  }
 }
};
inline Pose pose(const AnimationState& state,float action,float special,const BrokenParts* broken,
                 std::optional<varkhor_punch::Target> target,float scale,bool silhouette=false){
 Pose out;out.broken=broken;
 const float angle=state.facingInitialized?state.facingAngle:int(state.direction)*PI/4;
 const auto facing=actorFacing(angle);
 const float x=facing.x,z=facing.y;
 const float f=std::clamp(state.phase,0.f,1.f)*120;
 const int fi=std::min(int(f),119);
 const float gait=state.motionInitialized?state.moveBlend:(state.moving?1.f:0.f);
 const bool strike=action>=0&&special<0,cast=special>=0;
 const float progress=std::clamp(cast?special:action,0.f,1.f);
 const float move=gait*(strike||cast?1-enemy_death::window(progress,0,.24f):1.f);
 const auto read=[&](float basalt_motion::Step::*field){
  const auto* a=&basalt_motion::walk[fi];
  return move*((a[0].*field)+(f-fi)*((a[1].*field)-(a[0].*field)));
 };
 using Step=basalt_motion::Step;
 const float sway=read(&Step::sway),twist=read(&Step::twist);
 const float breathing=std::sin(state.idleTime*2.7f)*(1-move);
 const auto key=cast?bossMotion(progress,varkhor_motion::eruption):
                  strike?bossMotion(progress,varkhor_motion::strike):varkhor_motion::Key{};
 const float beat=progress*60;
 const int frame=std::min(int(beat),59);
 const auto* tail=&basalt_motion::follow[frame];
 const float follow=strike?tail[0]+(tail[1]-tail[0])*(beat-frame):0;
 const int punch=strike?(target?target->arm:x<0?4:5):-1;
 const float turn=twist*2.3f+key.turn*(punch==4?-1.f:1.f)*(.62f+.38f*std::abs(x));
 const Vector2 chest={x*key.advance+1.6f*z*sway,-56+read(&Step::load)*1.55f+
                      key.drop+z*key.advance*.44f+.65f*breathing};
 const Torso pelvis{chest,x,z,turn};
 const float yaw=(read(&Step::yaw)-(punch==4?-1.f:1.f)*key.turn*1.65f)*DEG2RAD;
 const float tx=x*std::cos(yaw)+z*std::sin(yaw),tz=z*std::cos(yaw)-x*std::sin(yaw);
 const Torso torso{chest,tx,tz,turn};
 out.frame=torso;
 out.cape.bind(torso,2.6f*read(&Step::mantle),10+2*move+read(&Step::trail),2*follow,broken);
 auto leg=[&](int side){
  const int id=side<0?3:6;
  const float lift=side<0?read(&Step::liftL):read(&Step::liftR);
  // A planted foot retreats half the distance of a full stride.
  constexpr int boss=VolcanoBossType-VolcanoFirstType;
  const float travel=read(side<0?&Step::travelL:&Step::travelR);
  const float advance=travel*VolcanoStrides[boss]/(4*bodyScale(boss));
  const float root=side*11.8f;
  const float depth=-root*x;
  const float light=.87f-.11f*side*x;
  const Vector2 hip=pelvis.mount(root,0,18);
  const Vector2 foot={root*z+x*advance,-1+.43f*depth+ActorGroundSquash*z*advance-5.25f*lift};
  const Vector2 knee={(hip.x+foot.x)*.5f+x*(2+lift*4)+side*z,
                      foot.y-18+lift*2+key.drop*.28f};
  const float thigh=std::atan2(hip.x-knee.x,knee.y-hip.y)*RAD2DEG;
  const float shin=std::atan2(knee.x-foot.x,foot.y-knee.y)*RAD2DEG;
  const float toeX=x*.95f+side*z*.31f,toeZ=z*.95f-side*x*.31f;
  const auto toe=[&](){
   out.plate(id+2,{foot.x+5.6f*toeX,foot.y-3.1f+toeZ*2.6f-lift},
             12.5f,9.3f,-toeX*lift*12,light,side<0);
  };
  // Depth transitions redraw the same toe and arm over the armour.
  // A shadow or a hit test needs each physical piece just once. Keep
  // the plate's own visibility when the boss is turning into ash.
  const float toeFront=silhouette?0.f:enemy_death::window(toeZ,-.33f,.33f);
  if(toeFront<1)toe();
  out.plate(id+1,offset(foot,0,-11.6f,shin),12.8f,25,shin,light,side<0);
  if(toeFront>0){
   const int first=out.count;
   toe();
   if(out.count>first)out.tiles[first].alpha*=toeFront;
  }
  out.plate(id,{(hip.x+knee.x)*.5f,(hip.y+knee.y)*.5f},18.5f,27,thigh,light,side<0);
 };
 // Solve once in the turning chest frame, then only reorder for occlusion.
 for(int i=0;i<2;i++){
  const int side=i*2-1,slot=4+i;
  const bool active=punch==slot;
  const float k=active?key.lateralRaise:0.f;
  const float lift=cast?(side<0?key.left:-key.right):0.f;
  const float lateral=side*(22.5f-6.f*k*key.handReach*std::abs(tz));
  const float drive=k*key.shoulder;
  const float rise=-10-.09f*lift-k*.85f*key.shoulderLift;
  const auto shoulder=torso.mount(lateral,drive,rise);
  const float a=side*(4.8f+.20f*lift),b=-1.6f-side*read(&Step::upper);
  const float c=side*(1.85f+.25f*lift),d=6.4f-side*read(&Step::lower)+.16f*lift;
  const float drop=std::sqrt(std::max(0.f,16.2f*16.2f-a*a-b*b));
  const float fore=std::sqrt(std::max(0.f,21.f*21.f-c*c-d*d));
  Vector2 elbow=torso.mount(lateral+a,drive+b,rise+drop);
  Vector2 fist=torso.mount(lateral+a+c,drive+b+d,rise+drop+fore);
  if(k>0){
   const auto aim=target?Vector2{target->fromFeet.x/scale,target->fromFeet.y/scale}:
                         Vector2{x*53,-38+z*24};
   const auto local=varkhor_punch::Arm::rotate({aim.x-shoulder.x,aim.y-shoulder.y},-turn*DEG2RAD);
   const auto hit=varkhor_punch::followFist(slot,tx,tz,key.handReach,key.handLift,k,&local);
   const auto reach=[&](Vector2 rest,Vector2 goal){
    const auto p=offset(shoulder,goal.x-hit.joints.shoulder.x,goal.y-hit.joints.shoulder.y,turn);
    return Vector2{rest.x+k*(p.x-rest.x),rest.y+k*(p.y-rest.y)};
   };
   elbow=reach(elbow,hit.joints.elbow);
   fist=reach(fist,hit.joints.fist);
  }
  const float depth=-tx*side;
  const float exposure=enemy_death::window(depth+.44f*tz,-.33f,.34f);
  const float cover=silhouette?0.f:std::max(exposure,k*enemy_death::window(tz,.15f,.78f));
  out.arms[i]={shoulder,elbow,fist,depth,cover};
 }
 auto arm=[&](int side,bool foreground){
  const int first=out.count;
  const int i=side<0?0:1,id=(4+i)*3;
  const auto& [shoulder,elbow,fist,depth,cover]=out.arms[i];
  if((foreground&&cover<=0)||(!foreground&&cover>=1))return;
  const float light=.90f+.1f*depth;
  const float upper=std::atan2(shoulder.x-elbow.x,elbow.y-shoulder.y)*RAD2DEG;
  const float lower=std::atan2(elbow.x-fist.x,fist.y-elbow.y)*RAD2DEG;
  const float sleeve=std::hypot(elbow.x-shoulder.x,elbow.y-shoulder.y);
  const float glove=std::hypot(fist.x-elbow.x,fist.y-elbow.y);
  out.plate(id+1,offset(shoulder,0,sleeve*.5f,upper),15,sleeve+9,upper,light,side>0);
  out.plate(id,offset(shoulder,side*tz*1.35f,-2,turn),24,24,
            turn+13.f*std::sin((upper-turn)*DEG2RAD),light,side>0);
  out.plate(id+2,offset(elbow,0,glove*.57f,lower),15.5f,glove+9,lower,light,side>0);
  if(foreground)for(int j=first;j<out.count;j++)out.tiles[j].alpha*=cover;
 };
 const int far=tx<0?-1:1;
 leg(x<0?-1:1);leg(x<0?1:-1);
 arm(far,false);arm(-far,false);
 out.plate(9,chest,torso.width(),51,turn,.94f);
 out.cloakLayer=out.count;
 const auto neck=torso.mount(0,5,-27-.75f*read(&Step::nod)+follow*2);
 out.plate(10,neck,26-4*x*x,34,turn*.65f-2*x*follow,1-.21f*enemy_death::window(-z,-.12f,.84f));
 arm(far,true);arm(-far,true);
 return out;
}
inline bool draw(float x,float y,float size,const AnimationState& state,float action,float special,
                 Color outline,const Vector2* probe,bool shadow,bool flash,float opacity,
                 const BrokenParts* broken,std::optional<varkhor_punch::Target> target){
 const float scale=size*bodyScale(VolcanoBossType-VolcanoFirstType);
 if(scale<=0)return false;
 const auto rig=pose(state,action,special,broken,target,scale,shadow||probe!=nullptr);
 if(probe){
  const Vector2 p{(probe->x-x)/scale,(probe->y-y)/scale};
  if(!broken)return rig.contains(p);
  // A single grain at the exact cursor centre can be eroded even though
  // the resolved pixel is solid, or vice versa. Sample the same footprint.
  const float d=1.f/(3*scale);
  int hits=0,misses=0;
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
   if(rig.contains({p.x+d*i,p.y+d*j})){if(++hits>=3)return true;}
   else if(++misses>=7)return false;
  }
  return false;
 }
 rlPushMatrix();
 if(shadow){
  float m[]={1,0,0,0,-shadow_math::LightX,-shadow_math::LightY,0,0,0,0,1,0,shadow_math::LightX*y,(1+shadow_math::LightY)*y,0,1};
  rlMultMatrixf(m);
 }
 rlTranslatef(x,y,0);
 rlScalef(scale,scale,1);
 if(!shadow&&outline.a){
  const float edge=1.5f/scale;
  for(Vector2 delta:{Vector2{-edge,0},Vector2{edge,0},Vector2{0,-edge},Vector2{0,edge}})
   rig.paint(mask,outline,delta.x,delta.y);
 }
 const bool material=!shadow&&!broken&&varkhor_death_art::beginArmor(state);
 if(material||(!shadow&&broken)){
  const float axis=(clips[9].x+.5f*clips[9].width)/Cell;
  varkhor_death_art::bindTorso({rig.frame.x,rig.frame.z,axis,ChestRadius});
 }
 rig.paint(shadow?mask:art,Fade(WHITE,opacity));
 if(material)EndShaderMode();
 if(!shadow&&flash)rig.paint(mask,Fade(WHITE,.48f));
 // Render the charge in the same local transform as the gem (including hit lean).
 // Keep it off the reverse of the cloak when the boss turns away.
 const float charge=special*VarkhorEruptionGesture/VarkhorFirstFissure;
 if(!shadow&&!broken&&charge>=0&&charge<1&&rig.frame.gemExposure()>0){
  const float brightness=(.35f+.54f*charge)*rig.frame.gemExposure()*opacity;
  caldera_attack_art::draw(caldera_attack_art::Clip::Cinder,rig.frame.gem(),
                           {29+20*charge,21.6f+12*charge},rig.frame.roll-72,charge,brightness,{.64f,.5f});
 }
 rlPopMatrix();return false;
}
}
