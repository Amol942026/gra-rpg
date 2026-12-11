#pragma once
// The coat has four openings. Each leg starts on its exact painted perimeter.
inline constexpr auto highlandLegOpenings=[]{
 std::array<std::array<unsigned,24>,2> masks{};
 for(int i=0;i<4;i++){
  const auto site=highland_joints::Sites[i];
  for(int row=site.row;row<site.row+10;row++)for(int col=site.sector;col<site.sector+3;col++)
   masks[i/2][row]|=(1u<<col)|(1u<<(23-col));
 }
 return masks;
}();

struct HighlandDrawing : Drawing {
 PinFrame body,headFrame;
 float walk=0,drive=0,load=0,volley=0,volleyLoad=0;
 static float cycle(float t){return t-std::floor(t);}
 static float ease(float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);}
 HighlandDrawing(Mesh& dst,const Pose& pose):Drawing(dst,pose){
  const bool cat=p.kind==2;
  const float special=std::max(0.f,p.special);
  const float brace=ease(special/.19f)*ease((1-special)/.17f)*p.carry;
  drive=track(cat?highland_gait::LynxDrive:highland_gait::HedgeDrive,p.strikePhase)*p.carry;
  load=track(cat?highland_gait::LynxLoad:highland_gait::HedgeLoad,p.strikePhase)*p.carry;
  volley=cat?0:track(highland_gait::VolleyDrive,special)*p.carry;
  volleyLoad=cat?0:track(highland_gait::VolleyLoad,special)*p.carry;
  walk=p.gait*(1-brace)*(1-std::max(.82f*load,.78f*std::abs(drive)));
  const auto& ride=cat?highland_gait::LynxRide:highland_gait::HedgeRide;
  const float hindPhase=cat?highland_gait::LynxHindPhase:highland_gait::HedgeHindPhase;
  const float front=walk*(cat?3.7f:1.95f)*track(ride,cycle(2*p.phase));
  const float rear=walk*(cat?3.1f:1.6f)*track(ride,cycle(2*(p.phase+hindPhase)));
  const float transfer=walk*std::sin(2*PI*(p.phase+.06f));
  const float breath=p.breath*(1-p.gait)*(1-brace)*(1-load);
  const float leap=cat?track(highland_motion::PounceLift,special)*28*p.carry:0;
  const float pitch=std::atan2(front-rear,cat?58.f:42.f)-.052f*load-.064f*drive+.064f*volley+
                    (cat?track(highland_gait::LeapPitch,special)*p.carry:0);
  const float roll=transfer*(cat?.030f:.022f)+p.turn*walk*(cat?.037f:.028f);
  const Pin pivot{0,0,cat?45.f:23.f};
  const float heave=(front+rear)*.5f-(cat?4.8f:3.2f)*load-3.1f*volleyLoad+leap+breath*(cat?.72f:.54f);
  body=PinFrame::around(pivot,{(cat?6.5f:4.4f)*drive+2.7f*volley,transfer*(cat?1.18f:.80f),pivot.h+heave},pitch,roll);
  const Pin neck{cat?24.f:19.f,0,cat?55.f:24.f};
  Pin base=body.apply(neck);
  base.f+=(cat?2.4f:1.6f)*drive-1.6f*volleyLoad;
  base.h+=.48f*breath;
  const float nod=walk*(cat?.037f:.045f)*track(ride,cycle(2*p.phase-.16f))-.088f*drive-.043f*load-.065f*volleyLoad+.045f*p.hurt;
  headFrame=PinFrame::around(neck,base,.43f*pitch+nod,.48f*roll,p.turn*(cat?.12f:.084f)*walk);
  // Lift now belongs to the mounted body. A planted pad receives none of it.
  bob=0;
 }
 static int coatIndex(highland_joints::Site site,int side,int row,int col){
  return (site.row+row)*25+(side>0?site.sector+col:24-site.sector-col);
 }
 static Pin jointLine(Pin hip,Pin knee,Pin ankle,Pin paw,float v){
  const auto line=[&](float t){
   if(t<.46f)return lerpPin(hip,knee,t/.46f);
   if(t<.82f)return lerpPin(knee,ankle,(t-.46f)/.36f);
   return lerpPin(ankle,paw,(t-.82f)/.18f);
  };
  // Round the changes of tangent through the knee and hock while retaining
  // the planted paw and the existing reach of the pounce.
  const float knot=v<.65f?.46f:.82f, half=v<.65f?.075f:.055f;
  if(std::abs(v-knot)>=half)return line(v);
  const float w=(v-knot+half)/(2*half);
  const auto pin=v<.65f?knee:ankle;
  return lerpPin(lerpPin(line(knot-half),pin,w),lerpPin(pin,line(knot+half),w),w);
 }
 struct LegPose {Pin hip,knee,ankle,paw;float roll;};
 LegPose legPose(bool rear,int side)const{
  const bool cat=p.kind==2;
  const float t=cycle(p.phase+(side<0?.5f:0)+(rear?(cat?highland_gait::LynxHindPhase:highland_gait::HedgeHindPhase):0));
  const float stride=cat?LynxStridePixels/.87f:HedgeStridePixels/.85f;
  const float travel=track(cat?highland_gait::LynxTravel:highland_gait::HedgeTravel,t)*stride*walk;
  const float forward=travel*p.travelFore*(1-.11f*side*p.turn);
  const float swing=track(cat?highland_gait::LynxLift:highland_gait::HedgeLift,t)*walk;
  const float padRoll=track(cat?highland_gait::LynxRoll:highland_gait::HedgeRoll,t)*walk;
  const float f=cat?(rear?-31.f:27.f):(rear?-22.f:20.f);
  const float s=side*(cat?11.2f:12.5f);
  const float base=cat?(rear?45.f:49.f):23.f;
  const float lateral=travel*p.travelSide,limit=cat?8.f:6.f;
  const float sideStep=lateral/std::sqrt(1+(lateral/limit)*(lateral/limit));
  const float special=std::max(0.f,p.special);
  const float air=cat?track(rear?highland_gait::LeapHindHeight:highland_gait::LeapForeHeight,special)*p.carry:0;
  const float lead=rear?0.f:(side>0?1.f:.32f);
  const Pin hip=body.apply({f+forward*(rear?.046f:.095f),s-side*(cat?1.1f:1.6f),base});
  Pin paw{f+(rear?-2.f:3.f)+forward+(cat?(rear?-15.f:24.f)*reach:0.f)+lead*drive*(cat?8.f:3.2f),
          s+sideStep,2+swing*(cat?(rear?13.8f:11.8f):(rear?6.6f:5.7f))+air+lead*load*(cat?6.8f:2.2f)};
  // A fixed hock or pastern rises from the pad. When the paw is far ahead,
  // let the hock rotate towards the hip before solving the two upper links.
  const float upper=cat?(rear?21.6f:22.9f):(rear?12.4f:11.6f);
  const float lower=cat?(rear?22.6f:23.7f):(rear?12.9f:12.2f);
  const float distal=cat?(rear?15.7f:10.7f):(rear?7.2f:5.4f);
  float angle=(rear?-.61f:-.13f)+.53f*padRoll-.92f*forward/stride-.15f*swing;
  const float hf=hip.f-paw.f,hh=hip.h-paw.h,r=std::max(.01f,std::hypot(hf,hh));
  const float available=upper+lower-.70f;
  if(std::hypot(hf-distal*std::sin(angle),hh-distal*std::cos(angle))>available){
   const float aim=std::atan2(hf,hh);
   const float limitAngle=std::acos(std::clamp((r*r+distal*distal-available*available)/(2*r*distal),-1.f,1.f));
   angle=aim+std::clamp(std::remainder(angle-aim,2*PI),-limitAngle,limitAngle);
  }
  Pin ankle{paw.f+distal*std::sin(angle),paw.s-.16f*sideStep,paw.h+distal*std::cos(angle)};
  const float df=ankle.f-hip.f,dh=ankle.h-hip.h,d=std::max(.01f,std::hypot(df,dh));
  const float along=(d*d+upper*upper-lower*lower)/(2*d);
  const float bend=(rear?1.f:-1.f)*std::sqrt(std::max(0.f,upper*upper-along*along));
  Pin knee{hip.f+(df*along-dh*bend)/d,hip.s+.48f*(ankle.s-hip.s),hip.h+(dh*along+df*bend)/d};
  if(p.fall>0){
   const float fold=track(rear?highland_motion::HindYield:highland_motion::ForeYield,p.fall)*(side==p.flank?1.08f:.80f);
   const float settle=1-p.carry;
   knee=lerpPin(knee,{f+(rear?9.f:-3.f)+(rear?7.f:-7.f)*fold,s+side*2*fold,base*.57f+6*fold},settle);
   ankle=lerpPin(ankle,{f+(rear?-6.f:0.f)-6*fold,s+side*4*fold,base*.18f+13*fold},settle);
   paw=lerpPin(paw,{f+(rear?-2.f:3.f)-8*fold,s+side*7*fold,2+(cat?18:9)*fold},settle);
  }
  return {hip,knee,ankle,paw,padRoll};
 }
 void limb(int coat,bool cat,bool rear,int side){
  const auto [hip,knee,ankle,paw,padRoll]=legPose(rear,side);
  const int siteId=(cat?0:2)+int(rear);
  const auto site=highland_joints::Sites[siteId];
  const Part skin=Part(int(LynxLeftFore)+siteId*2+(side<0));
  const auto& width=cat?(rear?highland_joints::LynxHaunch:highland_joints::LynxShoulder):
                         (rear?highland_joints::HedgeHaunch:highland_joints::HedgeShoulder);
  const auto legAt=[&](float v){return jointLine(hip,knee,ankle,paw,v);};
  constexpr int points=int(std::size(highland_joints::Rim));
  constexpr float rows[]={0,.045f,.095f,.16f,.24f,.32f,.40f,.48f,.57f,.68f,.77f,.82f,.89f,1};
  const int start=int(mesh.vertices.size());
  for(int j=0;j<int(std::size(rows));j++){
   const float v=rows[j],follow=track(highland_joints::Follow,v),radius=track(width,v);
   const auto at=legAt(v),a=legAt(std::max(0.f,v-.012f)),b=legAt(std::min(1.f,v+.012f));
   const float df=b.f-a.f,ds=b.s-a.s,dh=b.h-a.h;
   const float len=std::max(.0001f,std::hypot(df,dh)),full=std::max(.0001f,std::hypot(len,ds));
   const Pin axial{-dh/len,0,df/len},lateral{-df*ds/(len*full),len/full,-dh*ds/(len*full)};
   for(const auto& ring:highland_joints::Rim){
    const auto& rim=mesh.vertices[coat+coatIndex(site,side,ring.row,ring.sector)];
    Point joint{rim.xy,rim.depth};
    float light=rim.light;
    if(j){
     const float x=radius*ring.fore,y=side*radius*(.72f+.13f*follow)*ring.out;
     const auto leg=project({at.f+axial.f*x+lateral.f*y,at.s+lateral.s*y,at.h+axial.h*x+lateral.h*y});
     const auto& inward=mesh.vertices[coat+coatIndex(site,side,ring.innerRow,ring.innerSector)];
     const float tangent=std::min(1.f,v/.13f)*(ring.sector==ring.innerSector?.86f:.36f);
     joint.xy.x+=(inward.xy.x-rim.xy.x)*tangent;joint.xy.y+=(inward.xy.y-rim.xy.y)*tangent;
     joint.depth+=(inward.depth-rim.depth)*tangent;
     joint.xy.x+=(leg.xy.x-joint.xy.x)*follow;joint.xy.y+=(leg.xy.y-joint.xy.y)*follow;
     joint.depth+=(leg.depth-joint.depth)*follow;
     const float legLight=.86f+.075f*side*cy+.055f*(axial.h*ring.fore+lateral.h*side*ring.out);
     light+=(legLight-light)*follow;
    }
    mesh.add(skin,joint,ring.u,v,light);
   }
   if(j)for(int i=0;i<points-1;i++){
    const int n=start+(j-1)*points+i;mesh.quad(n,n+1,n+1+points,n+points);
   }
  }
  const float footLength=cat?9.f:5.f,angle=padRoll*(cat?.61f:.45f);
  const float soleC=std::cos(angle),soleS=std::sin(angle);
  ribbon(cat?Paw:HedgeFoot,7,[&](float v){
   const float run=v*soleC+(soleS>0?1-soleC:0);
   const float rise=std::max(0.f,soleS)*(1-v)+std::max(0.f,-soleS)*v;
   return Pin{paw.f-2+footLength*run,paw.s,paw.h+.9f+std::sin(PI*v)+footLength*rise};
  },
         [&](float v){return .5f+(cat?3.5f:2.f)*std::sin(PI*v);},.88f+.05f*side*cy);
 }
 void panel(Part part,Pin a,Pin b,Pin c,Pin d,float shade){
  const int n=mesh.add(part,project(a),0,1,shade);
  mesh.add(part,project(b),1,1,shade);mesh.add(part,project(c),1,0,shade);mesh.add(part,project(d),0,0,shade);
  mesh.quad(n,n+1,n+2,n+3);
 }
 void ears(bool cat,float f,float crown){
  for(int side:{-1,1}){
   const float s=side*(cat?8.f:8.5f);
   const Pin a{f+3,s-side*(cat?5.f:4.f),crown-5},b{f-2,s+side*(cat?6.f:5.f),crown-3};
   const float flick=(cat?.079f:.056f)*walk*std::sin(2*PI*(p.phase-.11f+side*.04f))+.10f*load-.09f*drive-.10f*volleyLoad;
   const float df=cat?-5.f:-2.f,dh=cat?9.7f:6.f;
   const Pin tip{f+df*std::cos(flick)-dh*std::sin(flick),s+side*(cat?5.8f:3.f),crown-2+df*std::sin(flick)+dh*std::cos(flick)};
   const Pin outer{a.f-(cat?8.f:4.f),a.s,a.h-1};
   panel(cat?Ear:EarLeather,a,b,tip,tip,.98f);
   panel(cat?CatLeg:DarkFur,outer,tip,tip,b,.82f);
   panel(cat?CatLeg:DarkFur,a,tip,tip,outer,.87f);
   if(cat)ribbon(EarTip,5,[&](float v){return Pin{tip.f-v*1.6f,tip.s+side*v*.9f,tip.h-1+v*4.4f};},
                 [](float v){return .25f+1.3f*(1-v);},.78f);
  }
 }
 void lynx(){
  const float lag=track(highland_motion::NeckLag,p.fall);
  const float head=39+2*reach,top=74-4*p.hurt-7*lag+1.6f*reach;
  const int coat=int(mesh.vertices.size());
  mount=&body;
  volume(LynxBody,{-3,0,65},85,16,37,ridge_shapes::LynxBody,false,&highlandLegOpenings[0]);
  mount=nullptr;
  for(int side:{-1,1}){limb(coat,true,true,side);limb(coat,true,false,side);}
  mount=&body;
  volume(Cheek,{24,0,69-2*lag},30,13,31,nullptr);
  mount=&headFrame;
  volume(LynxHead,{head,0,top},35,14.4f,27,ridge_shapes::LynxHead);
  for(int side:{-1,1}){
   const Pin jaw{head+2,side*10.f,top-12+bob};
   ribbon(Cheek,8,[&](float t){return Pin{jaw.f-6*t,jaw.s+side*(4*t+2*std::sin(t*PI)),jaw.h-13*t};},
          [](float t){return .28f+4.8f*(1-t);},.93f);
  }
  ribbon(EarTip,5,[&](float t){return Pin{head+15+2.1f*std::sin(PI*t),2.6f-5.2f*t,top-17.5f+bob};},
         [](float t){return .3f+1.35f*std::sin(PI*t);},.84f);
  ears(true,head-3,top+bob);
  mount=&body;
  ribbon(Tail,12,[&](float t){
   const float wave=2*PI*(p.phase-.22f*t);
   return Pin{-33-21*t,(walk*(4.4f*std::sin(wave)-6.3f*p.turn)+7*p.flank*p.bank)*t,
              51-7*t+7*t*t+(2.9f*walk*std::sin(wave-.65f)+2.7f*(drive-reach))*t*t};
  },
       [](float t){return .30f+4.0f*std::sin(PI*(.1f+.89f*t));},.93f);
  mount=nullptr;
 }
 void blade(int row,int column){
  const float f=-29+row*11.6f,lat=column/3.f;
  const float rim=std::sqrt(std::max(0.f,1.f-lat*lat));
  const float rowShape=std::sin((row+.6f)*PI/6.2f);
  const float length=(19+5*rowShape)*(1-.19f*std::abs(lat));
  const float height=(6+length*.30f)*(.35f+.65f*rim);
  const Pin root{f,lat*(16+3*rowShape),24+rim*(10+5*rowShape)};
  const Pin tip{f-length*.92f,root.s+lat*9,
                root.h+height-5*(row==0)+1.4f*std::sin((row*7+column)*2.f)};
  const float width=4.5f+1.2f*rowShape;
  const auto mid=lerpPin(root,tip,.44f);
  const Pin left{mid.f-1.6f,mid.s-width*(.38f+.62f*rim),mid.h+lat*width*.85f};
  const Pin right{mid.f+1.6f,mid.s+width*(.38f+.62f*rim),mid.h-lat*width*.85f};
  const Pin ridge{mid.f+.6f,mid.s+lat,mid.h+2.3f};
  const int vein=(row*5+(column+3)*7)%11;
  const Part mineral=vein<6?Quartz:vein<9?SmokyQuartz:CopperQuartz;
  const float angle=(.43f+.13f*rowShape)*bristle+(.035f+.022f*rim)*walk*std::sin(2*PI*(2*p.phase-.044f*row))-.065f*volley;
  const float c=std::cos(angle),s=std::sin(angle);
  const auto tilt=[&](Pin b){
   const float df=b.f-root.f,dh=b.h-root.h;
   return Pin{root.f+c*df+s*dh,b.s,root.h-s*df+c*dh};
  };
  // Both planes share the painted vein at their actual ridge, from root to tip.
  const auto facet=[&](Pin b,float bu,Pin d,float du,float shade){
   const int n=mesh.add(mineral,project(root),.5f,1.f,shade);
   mesh.add(mineral,project(tilt(b)),bu,.56f,shade);
   mesh.add(mineral,project(tilt(tip)),.5f,0.f,shade);
   mesh.add(mineral,project(tilt(d)),du,.56f,shade);
   mesh.quad(n,n+1,n+2,n+3);
  };
  facet(left,0.f,ridge,.5f,.96f+.06f*rim);
  facet(ridge,.5f,right,1.f,.77f+.10f*rim);
 }
 void hedgehog(){
  const float lag=track(highland_motion::NeckLag,p.fall);
  const float head=30-3*bristle,top=34-2.8f*p.hurt-3*lag;
  const int coat=int(mesh.vertices.size());
  mount=&body;
  volume(HedgeBody,{-2,0,40},72,20,31,ridge_shapes::HedgeBody,false,&highlandLegOpenings[1]);
  mount=nullptr;
  for(int side:{-1,1}){limb(coat,false,true,side);limb(coat,false,false,side);}
  mount=&headFrame;
  volume(HedgeHead,{head,0,top},33,12,22,ridge_shapes::HedgeHead);
  ears(false,head-8,top+bob);
  mount=&body;
  for(int row=0;row<5;++row)for(int col=-3;col<=3;++col)blade(row,col);
  mount=nullptr;
 }
 void build(){if(p.kind==2)lynx();else hedgehog();}
};
