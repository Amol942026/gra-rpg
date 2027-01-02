#pragma once
// Included in regional_enemy_art. The 192 bearings are individual poses, not
// interpolated copies of adjacent silhouettes. Hands and feet share their yaw.
namespace sporekin {
constexpr int Turns=192,Across=14,Pitch=144,Size=140,Sheet=Across*Pitch;
constexpr const char* Path="assets/media/obrot-zarodnika/zarodnik.png";
inline Atlas rig;
inline void load(Image image){
 if(!image.data)return;
 if(image.width==Sheet&&image.height==Sheet){
  ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  rig.art=LoadTextureFromImage(image);
  const auto* pixels=static_cast<Color*>(image.data);
  rig.alpha.resize(Sheet*Sheet);
  for(int n=0;n<Sheet*Sheet;n++)rig.alpha[n]=pixels[n].a;
  rig.silhouette=sprite_outline::uploadWhite(rig.alpha,Sheet,Sheet);
  SetTextureFilter(rig.art,TEXTURE_FILTER_BILINEAR);
  SetTextureFilter(rig.silhouette,TEXTURE_FILTER_BILINEAR);
 }
 UnloadImage(image);
}

struct Pose {
 struct Piece { int cell; Vector2 center; float width,height,angle,light,alpha; };
 Piece pieces[8];
 int count=0;
 void add(int cell,Vector2 p,float width,float height,float angle,float light=1,float alpha=1){
  if(alpha>0)pieces[count++]={cell,p,width,height,angle,light,alpha};
 }
 explicit Pose(const Enemy& e){
  const auto& a=e.animation;
  const auto facing=actorFacing(a.facingInitialized?a.facingAngle:int(a.direction)*PI/4);
  const float x=facing.x,z=facing.y;
  const int cell=(Turns+int(std::lround(std::atan2(x,z)*Turns/(2*PI))))%Turns;
  const float t=a.phase*2*PI,move=a.motionInitialized?a.moveBlend:float(a.moving);
  const float step=std::sin(t)*move,lift=std::cos(t)*move;
  const float idle=std::sin(5.28f*a.idleTime)*(1-move);
  // Key 34 is the damage event. Scale the anticipation and follow-through
  // separately so a timer adjustment cannot move the contact off the beat.
  const float cast=e.windup>0?34*std::clamp(1-e.windup/meleeWindup(e.type),0.f,1.f):
                   e.strike>0?34+18*std::clamp(1-e.strike/meleeRecovery(e.type),0.f,1.f):0;
  auto sample=[&](int channel){
   const int f=std::min(51,int(cast));
   const auto& keys=charmer_motion::Strike;
   return keys[f][channel]+(keys[f+1][channel]-keys[f][channel])*(cast-f);
  };
  const float ready=sample(0),raised=sample(1),hit=sample(2),weight=sample(3);
  const float hurt=e.flash>0&&cast==0?std::sin(PI*std::clamp(e.flash/EnemyHitRecovery,0.f,1.f)):0;
  const float reach=19*hit-7*ready-4*hurt;
  const float tilt=(2.8f*z*step+x*(22*hit-13*ready-10*hurt));
  const float sn=std::sin(tilt*DEG2RAD),cs=std::cos(tilt*DEG2RAD);
  const Vector2 p{1.35f*z*step+x*reach,-55+1.35f*idle+1.85f*std::cos(2*t)*move+
                             4*ready+6*weight-4*raised+2*hurt+ActorGroundSquash*z*reach};
  auto mount=[&](float lateral,float depth,float down){
   const float u=lateral*z+depth*x,v=down+ActorGroundSquash*(depth*z-lateral*x);
   return Vector2{p.x+u*cs-v*sn,p.y+v*cs+u*sn};
  };
  auto leg=[&](float side){
   const float stride=side*10*step+(side>0?8.f:-1.f)*hit;
   const float up=6*std::max(0.f,side*lift);
   const float depth=stride*z-side*11*x;
   const Vector2 foot{side*11*z+x*stride,-16.5f+ActorGroundSquash*depth-up};
   add(Turns+1,foot,-side*23,33,side*(8*step-4*z)-x*up,depth<0?.85f:1.f);
  };
  auto arm=[&](float side,bool foreground){
   // Pivot at the painted shoulder. The forearm swings about the same
   // joint on the far side. Only occlusion changes as it passes the trunk.
   // Both roots follow the cap. The claws open on the lift, then sweep
   // together towards the hero. A profile still shows two separate hands.
   const float lateral=side*(22+4*raised-3*hit);
   const float forward=9+13*hit-4*ready;
   const float depth=forward*z-lateral*x;
   const float near=enemy_death::window(depth,-7.f,6.f);
   if(foreground?near<=0:near>=1)return;
   const Vector2 pivot=mount(lateral,forward,2-6*raised-weight*3);
   const float walking=side*(4*idle+18*x*step)*(1-std::max(ready,hit));
   const float pull=-(x*118+side*z*88)*raised;
   const float drive=(side*z*54-x*73)*hit;
   const float angle=side*(31-35*z)+walking+pull+drive+tilt*(1-hit);
   const float c=std::cos(angle*DEG2RAD),s=std::sin(angle*DEG2RAD);
   const Vector2 center{pivot.x+side*9*c-15*s,pivot.y+side*9*s+15*c};
   add(Turns,center,-side*33,44,angle,.83f+.17f*near,foreground?near:1.f);
  };
  const float far=x>=0?1.f:-1.f;
  leg(far);leg(-far);
  arm(far,false);arm(-far,false);
  add(cell,p,71,71,tilt);
  const float spores=enemy_death::window(21*z-6*x,1,13);
  add(Turns+2,mount(6,21,6),19,17,tilt+12*x,1,spores);
  arm(far,true);arm(-far,true);
 }
 int alpha(Vector2 q)const{
  float transmission=1;
  for(int n=0;n<count;n++){
   const auto& part=pieces[n];
   const float c=std::cos(part.angle*DEG2RAD),s=std::sin(part.angle*DEG2RAD);
   const float x=q.x-part.center.x,y=q.y-part.center.y;
   const int u=int(std::floor((.5f+(x*c+y*s)/part.width)*Size));
   const int v=int(std::floor((.5f+(y*c-x*s)/part.height)*Size));
   if(u<0||v<0||u>=Size||v>=Size)continue;
   const int at=(part.cell/Across*Pitch+2+v)*Sheet+part.cell%Across*Pitch+2+u;
   transmission*=1-rig.alpha[at]*part.alpha/255;
  }
  return int(std::round(255*(1-transmission)));
 }
 void paint(float x,float y,float scale,Color outline,float opacity)const{
  auto pass=[&](bool rim,float dx,float dy){
   for(int n=0;n<count;n++){
    const auto& part=pieces[n];
    const Rectangle src{float(part.cell%Across*Pitch+2),float(part.cell/Across*Pitch+2),
                        part.width<0?-float(Size):float(Size),float(Size)};
    const Rectangle dest{x+dx+part.center.x*scale,y+dy+part.center.y*scale,std::abs(part.width)*scale,part.height*scale};
    Color color=rim?outline:shade(WHITE,part.light);
    color.a=static_cast<unsigned char>(color.a*part.alpha*opacity);
    DrawTexturePro(rim?rig.silhouette:rig.art,src,dest,{dest.width*.5f,dest.height*.5f},part.angle,color);
   }
  };
  if(outline.a&&rig.silhouette.id){pass(true,-1.5f,0);pass(true,1.5f,0);pass(true,0,1.5f);pass(true,0,-1.5f);}
  pass(false,0,0);
 }
};
}
