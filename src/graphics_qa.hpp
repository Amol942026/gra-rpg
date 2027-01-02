#pragma once
#include "sprint_qa.hpp"
#include "fallen_qa.hpp"
#include <set>

struct LeechReviewStep {
 float phase=0.f,heading=0.f;
 ActorFacing point{};
 marsh_leech::Grip grip{};

 void step(int frame,int frames){
  const float angle=frame*(2.f*PI/frames);
  const float nextPhase=std::fmod(frame*(7.f/frames),1.f);
  const float nextHeading=std::atan2(ActorGroundSquash*std::sin(angle),std::cos(angle));
  const float radius=7.f*MarshLeechCrawlCycle/(2.f*PI);
  const ActorFacing next{radius*std::sin(angle),-ActorGroundSquash*radius*std::cos(angle)};
  marsh_leech::advance(grip,phase,nextPhase,heading,nextHeading,{next.x-point.x,next.y-point.y},true,4.f/frames);
  phase=nextPhase;heading=nextHeading;point=next;
 }

 marsh_leech::Spine spine()const{
  const auto axis=actorFacing(heading);
  return marsh_leech::follow(grip,phase,std::atan2(axis.y,axis.x));
 }

 ActorFacing anchor(ActorFacing local)const{
  return {point.x+grip.offset.x+local.x,point.y+grip.offset.y+local.y};
 }
};

inline AnimationState keeperFrontMotion(float phase,bool walking){
 AnimationState motion{};
 motion.direction=Direction::S;
 motion.facingInitialized=motion.motionInitialized=true;
 motion.facingAngle=motion.targetAngle=PI*.5f;
 motion.phase=phase;
 motion.moving=walking;
 motion.moveBlend=walking?1.f:0.f;
 return motion;
}

inline void stepKeeperSide(Enemy& actor,int screenSide,float dt,float pace=1.f){
 const float dx=screenSide*enemySpeed(BellKeeper)*pace*dt*.70710678f;
 const V movement{dx,-dx};
 actor.pos=actor.pos+movement;
 desert_motion::advance(actor.animation,movement.x,movement.y,dt,true,BellKeeperWalkCycle,
                        BellKeeperTurnRate,TurnPlane::Ground);
}

struct KeeperBellReading {float angle,hook,rim;};
inline KeeperBellReading keeperBellReading(const Enemy& actor){
 const auto pose=marsh_art::actorFrame(actor);
 const auto mesh=marsh_art::buildSurface(pose);
 const auto bell=marsh_art::keeper::bellPose(pose,mesh);
 const auto chest=marsh_art::keeper::pointOnBody(mesh,{102.f,bell.socket.y});
 const float hook=bell.anchor.x-chest.x;
 return {bell.fromFront,hook,hook+marsh_art::keeper::rotate({0.f,23.f},bell.angle).x};
}

template<class Check>
void verifyKeeperBellPaint(Check check,std::ostream& report){
 using namespace marsh_art;
 const auto target=LoadRenderTexture(224,208);
 if(!target.id){check(false,"keeper bell material test has a render target");return;}
 const Vector2 origin{112.f,176.f};
 const auto project=[&](Vector2 v){return Vector2{origin.x+v.x,origin.y+v.y};};
 const ActorFrame pose{3,32,clips::Walk,0,0,0,0,0};
 const auto mesh=buildSurface(pose);
 const auto capture=[&](bool showBell,Texture2D other={}){
  const auto bell=keeper::bellPose(pose,mesh);
  const auto anchor=project(bell.anchor);
  BeginTextureMode(target);ClearBackground(BLANK);
  beginInk(pose,0,{anchor.x,anchor.y,bell.angle,showBell?1.f:0.f},{bell.heading,1.f,bell.opening},
           bell.cloak);
  if(other.id)SetShaderValueTexture(bodyInk,inkBell,other);
  drawSurface(pose,mesh,WHITE,project);
  EndShaderMode();EndTextureMode();
  Image pixels=LoadImageFromTexture(target.texture);ImageFlipVertical(&pixels);
  return pixels;
 };
 const Image coat=capture(false),painted=capture(true),wrong=capture(true,keeper::footInk);
 const bool same=coat.data&&wrong.data&&
                 !std::memcmp(coat.data,wrong.data,GetPixelDataSize(coat.width,coat.height,coat.format));
 check(keeper::footInk.id&&same,"an unrelated texture bound to the bell sampler leaves no patch on the cloak");
 int visibleBronze=0,brightGold=0;
 if(coat.data&&painted.data){
  const auto bell=keeper::bellPose(pose,mesh);
  const auto anchor=project(bell.anchor);
  for(int y=int(anchor.y)-6;y<int(anchor.y)+36;y++)for(int x=int(anchor.x)-18;x<int(anchor.x)+18;x++){
   const Vector2 sample{x+.5f-origin.x,y+.5f-origin.y};
   if(keeper::bellAlpha(bell,sample)<.95f)continue;
   const auto before=GetImageColor(coat,x,y),after=GetImageColor(painted,x,y);
   const int difference=std::abs(int(after.r)-before.r)+std::abs(int(after.g)-before.g)+std::abs(int(after.b)-before.b);
   if(after.a>250&&difference>24)visibleBronze++;
   if(after.r>=158&&after.r>after.g+21&&after.g>after.b+20)brightGold++;
  }
 }
 report<<"Keeper front-facing bell pixels distinct from the cloak / bright gold: "<<visibleBronze<<" / "<<brightGold<<'\n';
 check(visibleBronze>115&&brightGold<=visibleBronze/12,
       "keeper's weathered shell stays readable over the cloak with restrained highlights");
 for(Image image:{coat,painted,wrong})UnloadImage(image);
 UnloadRenderTexture(target);
}

template<class Check>
void verifyKeeperGrassSeams(Check check,std::ostream& report){
 using namespace marsh_art::keeper;
 if(!shoulderGrass.id||shoulderGrass.height!=8*GrassSheetHeight){check(false,"keeper six-blade shoulder foliage atlas is loaded");return;}
 constexpr int pixels=GrassW*GrassH;
 int detached=0,weakStitches=0;
 int leastFreeTip=pixels;
 for(int facing=0;facing<2*PartViews;facing++)for(int layer:GrassCover){
  if(layer==3)continue;
  const auto alpha=[&](int sheet,int i){
   const int tile=sheet*2*PartViews+facing;
   return grassAlpha[(tile/GrassCols*GrassH+i/GrassW)*shoulderGrass.width+tile%GrassCols*GrassW+i%GrassW];
  };
  const int twig=grassStitch(layer);
  const int pin=int(GrassOrigin.y-7.5f)*GrassW+int(GrassOrigin.x+twig*5.5f);
  const int partner=layer==1?5:layer==5?1:layer==2?6:layer==6?2:layer==4?7:4;
  int freeTip=0;
  for(int i=25*GrassW;i<pixels;i++)freeTip+=alpha(layer,i)>=135&&int(alpha(layer,i))-alpha(partner,i)>80;
  leastFreeTip=std::min(leastFreeTip,freeTip);
  for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
   const int i=pin+dy*GrassW+dx;
   weakStitches+=std::min(alpha(layer,i),alpha(3,i))<150;
  }
  for(int opacity:{48,192}){
   std::array<bool,pixels> attached{};
   std::array<int,pixels> queue{};
   int visited=0,n=0;
   if(alpha(layer,pin)>=opacity){attached[pin]=true;queue[n++]=pin;}
   while(visited<n){
    const int at=queue[visited++],x=at%GrassW,y=at/GrassW;
    for(int row=std::max(0,y-1);row<=std::min(GrassH-1,y+1);row++)
     for(int col=std::max(0,x-1);col<=std::min(GrassW-1,x+1);col++){
      const int i=row*GrassW+col;
      if(!attached[i]&&alpha(layer,i)>=opacity){attached[i]=true;queue[n++]=i;}
     }
   }
   for(int i=0;i<pixels;i++)detached+=alpha(layer,i)>=opacity&&!attached[i];
  }
 }
 report<<"Keeper loose turf texels / weak collar stitches across both shoulders and all facings: "
       <<detached<<" / "<<weakStitches<<'\n';
 check(detached==0&&weakStitches==0,"each moving frond has one silhouette sewn into opaque collar pixels");
 report<<"Keeper smallest independently painted free blade tip: "<<leastFreeTip<<" texels\n";
 check(leastFreeTip>=12,"each of the six blades carries its own painted leaf tips in every direction");
}

template<class Check>
void verifyMarshFalls(Check check,std::ostream& report){
 using namespace marsh_art;
 float toadScale=0.f,leechDrop=100.f,wispDrop=100.f,wispSpread=100.f,kneeDrop=100.f;
 float endDrift=0.f,foreSpread=100.f,hindSpread=100.f,padDrift=0.f;
 int exposedPads=0,checkedPads=0;
 const auto span=[](Vector2 a,Vector2 b){return std::hypot(a.x-b.x,a.y-b.y);};
 for(int bearing=0;bearing<Facings;bearing+=4){
  ActorFrame frog{0,bearing,clips::Death,0,.2f,0.f,0.f,0.f};
  const auto standing=buildSurface(frog);
  frog.phase=1.f;
  for(int side:{-1,1}){
   frog.fallSide=side;
   const auto low=buildSurface(frog);
   for(int row=2;row<=7;row++)for(int col=3;col<=8;col++){
    const int i=row*Side+col,j=i+Side+1;
    toadScale=std::max(toadScale,std::abs(span(low.vertex[i],low.vertex[j])/span(standing.vertex[i],standing.vertex[j])-1.f));
   }
   if(toad::frontDorsal&&toad::hindDorsal){
    const float yaw=(bearing+frog.residual)*2.f*PI/Facings;
    const float c=std::cos(yaw),s=std::sin(yaw);
    if(std::abs(s)>.95f){
     auto rest=frog;rest.phase=0.f;
     auto settled=frog;settled.phase=.985f;
     const auto still=buildSurface(settled);
     const auto verifyPads=[&](const auto& legs,float& spread){
      const auto before=legs(rest,standing),after=legs(frog,low),quiet=legs(settled,still);
      const auto gap=[&](const auto& p){
       const auto a=p[0].sole,b=p[1].sole;
       return std::abs((a.x-b.x)*s-(a.y-b.y)*c/ActorGroundSquash);
      };
      spread=std::min(spread,gap(after)-gap(before));
      for(int i=0;i<2;i++){
       const auto& leg=after[i];
       padDrift=std::max(padDrift,span(quiet[i].sole,leg.sole));
       bool visible=false;
       for(float x:{-4.f,0.f,4.f})for(float y:{5.f,8.f,11.f}){
        const auto a=leg.palmAcross,b=leg.palmAlong,origin=leg.at[2];
        const Vector2 point{origin.x+x*a.x+y*b.x,origin.y+x*a.y+y*b.y};
        visible|=toad::coverage(leg,2,point)>.27f&&!hitBody(frog,low,point);
       }
       checkedPads++;
       exposedPads+=visible;
      }
     };
     verifyPads(toad::frontLegs,foreSpread);
     verifyPads(toad::legs,hindSpread);
    }
   }
  }
  if(leech::ready()){
   auto body=leech::pose(bearing+.2f,0.f,0.f);
   const auto live=body;
   leech::settle(body,bearing+.2f,1.f,1.f);
   for(int i=0;i<leech::Parts;i++)if(leech::parts[i].segment==marsh_leech::Rings)
    leechDrop=std::min(leechDrop,body[i].y-live[i].y);
  }
  ActorFrame wisp{2,bearing,clips::Death,0,.2f,0.f,0.f,0.f};
  const auto high=buildSurface(wisp);
  wisp.phase=1.f;
  const auto folded=buildSurface(wisp);
  wispDrop=std::min(wispDrop,folded.light.y-high.light.y);
  const int left=11*Side+3,right=11*Side+9;
  wispSpread=std::min(wispSpread,(folded.vertex[right].x-folded.vertex[left].x)-
                                (high.vertex[right].x-high.vertex[left].x));
  ActorFrame boss{3,bearing,clips::Death,0,0.f,0.f,0.f,0.f};
  const auto erect=buildSurface(boss);
  boss.phase=.25f;
  const auto knees=buildSurface(boss);
  kneeDrop=std::min(kneeDrop,keeper::pointOnBody(knees,{102.f,55.f},3).y-keeper::pointOnBody(erect,{102.f,55.f},3).y);
  for(auto pose:{frog,wisp,boss}){
   pose.phase=.985f;
   const auto settled=buildSurface(pose);
   pose.phase=1.f;
   const auto corpse=buildSurface(pose);
   for(int i=0;i<Vertices;i++)endDrift=std::max(endDrift,span(settled.vertex[i],corpse.vertex[i]));
  }
 }
 report<<"Marsh fall torso scale drift / leech mouth drop / wisp sink and spread / keeper knee drop: "
       <<toadScale<<" / "<<leechDrop<<" / "<<wispDrop<<" "<<wispSpread<<" / "<<kneeDrop<<'\n';
 check(toad::limbInk.id&&toad::frontInk.id&&toadScale<.001f,"toad falls with its original torso thickness and articulated paws");
 report<<"Toad lateral forepaw / hind paw gain, exposed settled pads, settled drift: "
       <<foreSpread<<" / "<<hindSpread<<" px, "<<exposedPads<<'/'<<checkedPads<<" / "<<padDrift<<" px\n";
 check(checkedPads>0&&foreSpread>15.f&&hindSpread>15.f&&exposedPads==checkedPads&&padDrift<.1f,
       "toad spreads both pairs past its torso and leaves the pads in place at contact");
 check(leech::ready()&&leechDrop>4.5f,"leech lowers the painted mouth toward the peat in every direction");
 check(wispDrop>24.f&&wispSpread>27.f,"wisp sinks onto the outward-splayed ends of its tendrils");
 check(kneeDrop>8.f,"keeper drops into its knees before tipping over");
 check(endDrift<.4f,"marsh fall poses are stable at the grounded corpse frame");
}

template<class Check>
void verifyKeeperFringe(Check check,std::ostream& report,std::vector<Color>& reference){
 using namespace marsh_art;
 const auto& paint=paintings[BellKeeper-PeatToad];
 int tested=0,least=turn::CellH[3],leaks=0;
 int crests=0,detached=0;
 for(int i=0;i<int(paint.pages.size());++i){
  char path[96];
  std::snprintf(path,sizeof(path),"assets/media/mokradla-obrot/views-3-%d.png",i);
  Image before=LoadImage(path),after=LoadImageFromTexture(paint.pages[i].texture);
  if(before.data&&after.data&&before.width==after.width&&before.height==after.height){
   ImageFormat(&before,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
   readBarkMeridians(paint,i,before,reference);
    // Measure the extra blades in the real atlas before registering the new
    // outline. Each visible tip needs an unbroken path down into the coat.
    for(const auto& r:paint.views)if(r.page==i&&r.w<=turn::CellW[3]){
     std::array<bool,turn::CellW[3]> below{};
     int tips=0;
     for(int row=46;row>=r.top;--row){
      std::array<bool,turn::CellW[3]> here{};
      for(int x=1;x<r.w-1;++x){
       const int u=r.x+x,v=r.y+row-r.top;
       const auto alpha=GetImageColor(after,u,v).a;
       here[x]=alpha>16&&(row==46||below[x-1]||below[x]||below[x+1]);
       if(row<=37&&alpha>=128&&!GetImageColor(before,u,v).a){
        ++tips;
        detached+=!here[x];
       }
      }
      below=here;
     }
     crests+=tips>0;
    }
   registerKeeperOutline(paint,i,before);
   for(const auto& r:paint.views)if(r.page==i){
    int rows=0;
    for(int y=0;y<r.h;++y){
     // Count separate lit strands with a darker gap, not just colour changes.
     int strands=0;
     bool gap=true;
     for(int x=0;x<r.w;++x){
      const auto a=GetImageColor(before,r.x+x,r.y+y),b=GetImageColor(after,r.x+x,r.y+y);
      const int row=r.top+y;
      if(a.a!=b.a||((row<FringeTop||row>=FringeTop+FringeRows+5)&&(a.r!=b.r||a.g!=b.g||a.b!=b.b)))++leaks;
      if(row<36||row>58||b.a<245)continue;
      if(b.g<65)gap=true;
      if(gap&&b.g>95&&b.g>a.g+12&&b.g>b.b+28){++strands;gap=false;}
     }
     if(strands>=4)++rows;
    }
    least=std::min(least,rows);++tested;
   }
  }
  if(before.data)UnloadImage(before);
  if(after.data)UnloadImage(after);
 }
 report<<"Keeper fringe views / minimum rows with distinct strands / silhouette or outside changes: "
       <<tested<<" / "<<least<<" / "<<leaks<<'\n';
 check(tested==ViewCount&&least>=5,"individual hanging moss fibres remain distinct throughout the keeper turn");
 check(tested==ViewCount&&leaks==0,"shoulder moss preserves every alpha edge and the rest of the keeper painting");
 report<<"Keeper views with raised tips / isolated tip pixels: "<<crests<<" / "<<detached<<'\n';
 check(crests==ViewCount&&detached==0,"keeper grass stands above the collar and stays rooted throughout the turn");
}

template<class Check>
void verifyKeeperOverlap(Check check,std::ostream& report){
 using namespace marsh_art;
 // Render the actual foremost sleeve pass on a transparent ground. Interior
 // pixels may be hidden or visible, never translucent over the entire arm.
 const auto target=LoadRenderTexture(128,144);
 if(!target.id){check(false,"keeper arm has a render target");return;}
 int samples=0,partial=0,exposed=0;
 for(int facing:{32,96})for(int sign:{-1,1})for(int step:{2,3,4,5}){
  const ActorFrame p{3,facing+sign*step,clips::Walk,0,.125f,.3f,.3f,1.f};
  const auto arms=keeper::sleeves(p,buildSurface(p));
  const auto& arm=arms.back();
  const auto project=[&](Vector2 v){return Vector2{64+v.x-arm.shoulder.x,30+v.y-arm.shoulder.y};};
  auto capture=[&](bool split){
   BeginTextureMode(target);ClearBackground(BLANK);native_world::beginSourceOver();
   beginPartInk(0,split?keeper::sleeveReveal(arm.depth,1.f,1.f):Vector4{},keeper::sleevePlane(arm,project));
   drawSleeve(arm,WHITE,project);EndShaderMode();EndBlendMode();EndTextureMode();
   return LoadImageFromTexture(target.texture);
  };
  const Image whole=capture(false),front=capture(true);
  if(whole.data&&front.data)for(int y=0;y<whole.height;++y)for(int x=0;x<whole.width;++x){
   if(GetImageColor(whole,x,y).a<254)continue;
   const auto alpha=GetImageColor(front,x,y).a;
   ++samples;partial+=alpha>4&&alpha<250;exposed+=alpha>=250;
  }
  if(whole.data)UnloadImage(whole);
  if(front.data)UnloadImage(front);
 }
 UnloadRenderTexture(target);
 report<<"Keeper turning arm, solid / seam / total: "<<exposed<<" / "<<partial<<" / "<<samples<<'\n';
 check(samples>3000&&exposed>samples/5&&exposed<4*samples/5&&partial*12<samples,
       "keeper sleeves pass the body with an opaque advancing edge");
}

template<class Check>
void verifyKeeperTurn(Check check,std::ostream& report){
 using namespace marsh_art;
 // Check against independent attachment data. A winding strip can remain
 // sharp and still slide over a shoulder, or briefly run backwards in profile.
 const auto& projection=marsh_keeper_turn::Projection;
 const float radius=projection[0],height=projection[1],limit=projection[2];
 float slip=0,rise=0,orbit=0,rateError=0,ripple=0,edgeRate=0;
 int attachments=0;
 bool ordered=true;
 for(int i=0;i<ViewCount;++i){
  const float heading=float(i)/ViewCount,bearing=heading*Facings;
  const int face=int(std::round(bearing));
  const ActorFrame p{BellKeeper-PeatToad,face%Facings,clips::Walk,0,bearing-face,0,0,0};
  const float across=std::cos(2*PI*heading);
  auto test=[&](Vector2 mount,float u,float y){
   const float angle=2*PI*(u-heading),x=(mount.x-turn::AnchorX[3])*mantleWidth(p);
   orbit=std::max(orbit,std::hypot(x-radius*std::sin(angle),mount.y-y+height*(1.f-std::cos(angle))));
   if(std::cos(angle)<=0||std::abs(std::sin(angle))>limit)return;
   const auto uv=coatUV(heading,x);
   slip=std::max(slip,std::abs(std::remainder(uv.x-u,1.f))*ViewCount);
   rise=std::max(rise,std::abs(mount.y+uv.y-y));
   ++attachments;
  };
  for(int side:{-1,1})
   test(keeper::sleeveSocket(p,side,across),(side>0?.5f:0.f)+side*marsh_keeper_turn::Shoulder,61.f);
  const auto hook=keeper::bellGuide(p);
  // Check the exposed hook itself. On the back the free bell tucks under
  // the hood, while the point sewn to the cloth continues around the arc.
  const Vector2 pin=keeper::mantleMount(p,0,{});
  test(std::sin(2*PI*heading)>=0.f?Vector2{hook.x,hook.y}:pin,.25f,50.f);
  for(int x=-40;x<=40;++x){
   const auto at=coatUV(heading,float(x)),prior=coatUV(heading-1.f/ViewCount,float(x));
   const float dx=at.x-coatUV(heading,x-1.f).x;
   const float scale=dx*2*PI*radius;
   ordered&=scale>.9998f&&scale<2.31f&&at.x>prior.x;
   rateError=std::max(rateError,std::abs((at.x-prior.x)*ViewCount-1.f));
   edgeRate=std::max(edgeRate,scale);
   ripple=std::max(ripple,std::abs(at.y-prior.y));
   if(std::abs(x)<radius*limit){
    const float angle=2*PI*(at.x-heading);
    orbit=std::max(orbit,std::hypot(x-radius*std::sin(angle),at.y-height*(1.f-std::cos(angle))));
   }
  }
 }
 report<<"Keeper orbit, phase error / ripple / attachment path error / outer rate: "
       <<rateError<<" / "<<ripple<<" / "<<orbit<<" / "<<edgeRate<<'\n';
 check(rateError<.0002f&&ripple<.0001f&&orbit<.005f,"keeper centre and both flanks follow a rigid turn including the hidden half");
 report<<"Keeper visible mounts / maximum slip in texels / rise error in pixels: "
       <<attachments<<" / "<<slip<<" / "<<rise<<'\n';
 check(attachments>500&&slip<.02f&&rise<.005f,"keeper moss stays pinned to both shoulders and the bell hanger");
 check(ordered&&edgeRate>2.f,"keeper edges turn away without folding or reversing across the seam");

 // Hold the stride still at eight phases and sweep the heading by one
 // displayed step. Match anatomical sides even when draw order swaps.
 float maxJointDelta=0,maxSwingError=0;
 for(int phase=0;phase<8;++phase){
  std::array<std::array<Vector2,6>,3> poses{};
  std::array<std::array<float,6>,ViewCount/2> path{};
  for(int i=-2;i<=ViewCount/2;++i){
   const float facing=float((2*i+ViewCount)%ViewCount)*Facings/ViewCount;
   const int b=int(std::round(facing));
   const ActorFrame p{3,b%Facings,clips::Walk,2*phase,facing-b,phase/8.f,phase/8.f,1.f};
   auto& current=poses[(i+2)%3];
   for(const auto& arm:keeper::sleeves(p,buildSurface(p))){
    const int k=arm.side>0?3:0;
    current[k]=arm.shoulder;current[k+1]=arm.elbow;current[k+2]=arm.cuff;
   }
   if(i<0)continue;
   for(int k=0;k<6;++k){
    const auto a=poses[i%3][k],b=poses[(i+1)%3][k],c=current[k];
    path[i%(ViewCount/2)][k]=b.x;
    maxJointDelta=std::max(maxJointDelta,std::hypot(a.x-2*b.x+c.x,a.y-2*b.y+c.y));
   }
  }
  // The midpoint of two projections 45 degrees away on a circular path
  // is cos(45) times the central projection. A smooth but weaving arm
  // can meet a per-frame speed bound and still fail this check.
  constexpr int length=ViewCount/2;
  for(int j=0;j<length;++j)for(int k=0;k<6;++k){
   const float mid=.5f*(path[(j+length/8)%length][k]+path[(j+7*length/8)%length][k]);
   maxSwingError=std::max(maxSwingError,std::abs(mid-.70710678f*path[j][k]));
  }
 }
 report<<"Keeper maximum change of joint displacement per turn step: "<<maxJointDelta<<'\n';
 report<<"Keeper largest arm arc deviation: "<<maxSwingError<<'\n';
 check(maxSwingError<.06f,"keeper forearms and both shoulders travel on a single projected arc");
 check(maxJointDelta<.07f,"keeper arms turn smoothly without following leaf edges at any stride phase");

 constexpr int cols=8,w=112,h=160,anchor=150;
 const auto target=LoadRenderTexture(cols*w,cols*h);
 if(!target.id){check(false,"keeper turn has a render target");return;}
 constexpr int steps[]{-2,-1,0,1,2,8};
 std::array<Image,std::size(steps)> frames{};
 for(std::size_t index=0;index<frames.size();++index){
  const int step=steps[index];
  BeginTextureMode(target);ClearBackground(BLANK);
  for(int n=0;n<cols*cols;++n){
   const float heading=float(n*Facings)/(cols*cols)+step*(float(Facings)/ViewCount);
   const int bearing=int(std::round(heading));
   const ActorFrame p{BellKeeper-PeatToad,(bearing+Facings)%Facings,clips::Walk,0,heading-bearing,0,0,0};
   auto project=[&](Vector2 v){return Vector2{(n%cols)*w+w/2+v.x,(n/cols)*h+anchor+v.y};};
   beginInk(p,0,{},{},{});
   drawSurface(p,buildSurface(p),WHITE,project);
   EndShaderMode();
  }
  EndTextureMode();
  frames[index]=LoadImageFromTexture(target.texture);
 }
 // Test the composite too. Smooth joints and a perfectly registered coat
 // can still hide a jump each time the sleeve changes its cut-out.
 constexpr int batch=cols*cols,interval=ViewCount/keeper::PartViews;
 static_assert(ViewCount%batch==0&&ViewCount%keeper::PartViews==0&&interval>1);
 std::array<std::array<float,2>,ViewCount> coverage{};
 std::array<std::array<float,2>,ViewCount> sleeveSpan{};
 std::array<int,2> shoulderGaps{},missedJoints{},jointSamples{};
 std::array<std::array<keeper::Sleeve,2>,batch> sleeves{};
 // A gradual bulge may pass the adjacent-frame test. Measure the complete
 // turn in three strips so that movement at one height cannot cancel another.
 constexpr int seams[]{40,47,53,59};
 std::array<std::array<float,3>,ViewCount> yoke{};
 bool complete=keeper::grassEdges.id&&inkGrassArc>=0&&inkWalkYoke>=0&&inkWalkMantle>=0;
 for(int base=0;complete&&base<ViewCount;base+=batch){
  BeginTextureMode(target);ClearBackground(BLANK);
  for(int n=0;n<batch;++n){
   const float yaw=float(base+n)/ViewCount,heading=yaw*Facings,phase=std::fmod(4*yaw,1.f);
   const int bearing=int(std::round(heading));
   const ActorFrame p{BellKeeper-PeatToad,bearing%Facings,clips::Walk,int(phase*clips::Frames),heading-bearing,phase,phase,1.f};
   const auto mesh=buildSurface(p);
   sleeves[n]=keeper::sleeves(p,mesh);
   drawLayers(p,mesh,WHITE,0,[&](Vector2 v){
    return Vector2{(n%cols)*w+w/2+v.x,(n/cols)*h+anchor+v.y};
   });
  }
  EndTextureMode();
  auto sheet=LoadImageFromTexture(target.texture);
  if(!sheet.data){complete=false;break;}
  for(int n=0;n<batch;++n){
   for(int y=seams[0];y<78;++y)for(int x=0;x<w;++x){
    const int row=cols*h-1-((n/cols)*h+anchor-turn::AnchorY[3]+y);
    // Alpha blending onto transparent black squares a single edge's alpha.
    const float alpha=GetImageColor(sheet,(n%cols)*w+x,row).a/255.f;
    const float opacity=std::sqrt(alpha);
    if(y>=46&&y<64)coverage[base+n][x>=w/2]+=opacity/18.f;
    if(y>=60)sleeveSpan[base+n][x>=w/2]+=opacity/18.f;
    if(y<seams[3])yoke[base+n][(y>=seams[1])+(y>=seams[2])]+=opacity;
   }
   // A narrow cut at the armpit can leave both joints covered while the
   // arm appears detached. Follow the actual link, not a fixed screen row.
   for(const auto& arm:sleeves[n]){
    const int side=arm.side>0;
    const Vector2 axis=Vector2Normalize(Vector2Subtract(arm.elbow,arm.shoulder));
    for(int along=4;along<=28;++along)for(int across=-4;across<=4;++across){
     const Vector2 at{arm.shoulder.x+along*axis.x+across*axis.y,
                      arm.shoulder.y+along*axis.y-across*axis.x};
     const int x=int(std::floor(at.x))+w/2,y=int(std::floor(at.y))+anchor;
     const bool inside=x>=0&&x<w&&y>=0&&y<h;
     ++jointSamples[side];
     if(!inside||GetImageColor(sheet,n%cols*w+x,cols*h-1-(n/cols*h+y)).a<64)++shoulderGaps[side];
     if(along>=12&&std::abs(across)==4){
      const auto local=keeper::grassLocal(arm,at);
      if(keeper::yokeCoverage(arm,local,keeper::ShoulderLayer::Wood)<.5f)++missedJoints[side];
     }
    }
   }
  }
  UnloadImage(sheet);
 }
 // The outline can stay steady while each sleeve drags a second copy of
 // the bark across the chest or back. Compare against the same moving
 // torso, including the bell on the front, at four phases of the stride.
 // Include both approaches from profile. The sleeve passes through
 // the front seam well before the central view of the chest.
 struct TurnArc {const char* name;float start,span;bool bell;};
 constexpr TurnArc arcs[]={{"rear",.59375f,.3125f,false},{"front",.09375f,.3125f,true},
                           {"right profile",0.f,.125f,true},{"left profile",.5f,-.125f,true}};
 auto turnSheet=[&](TurnArc arc,bool assembled,CoatView view=CoatView::Complete){
  BeginTextureMode(target);ClearBackground(BLANK);native_world::beginSourceOver();
  for(int n=0;n<batch;++n){
   const float yaw=arc.start+arc.span*(float(n)/(batch-1)),heading=yaw*Facings,phase=(n%4)*.25f;
   const int bearing=int(std::round(heading));
   const ActorFrame p{BellKeeper-PeatToad,bearing%Facings,clips::Walk,int(phase*clips::Frames),heading-bearing,phase,phase,1.f};
   auto project=[&](Vector2 v){return Vector2{(n%cols)*w+w/2+v.x,(n/cols)*h+anchor+v.y};};
   const auto mesh=buildSurface(p);
   if(assembled)drawLayers(p,mesh,WHITE,0,project,view);
   else{
    if(arc.bell){
     const auto metal=keeper::bellPose(p,mesh);
     const auto pin=project(metal.anchor);
     beginInk(p,0,{pin.x,pin.y,metal.angle,1.f},{metal.heading,1.f,metal.opening},metal.cloak);
    }else beginInk(p,0,{},{},{});
    drawSurface(p,mesh,WHITE,project);
    EndShaderMode();
   }
  }
  EndBlendMode();EndTextureMode();
  return LoadImageFromTexture(target.texture);
 };
 // Hold the arm still and release only the contact tracks. This separates
 // actual bark uncovered by a tuft from apparent motion caused by the elbow.
 const auto tuftSheet=[&](bool supported){
  BeginTextureMode(target);ClearBackground(BLANK);native_world::beginSourceOver();
  for(int n=0;n<batch;++n){
   const float phase=(n%2?0.f:.5f);
   const ActorFrame p{3,(n/2)*Facings/(batch/2),clips::Walk,int(phase*clips::Frames),0,phase,phase,1.f};
   const auto arms=keeper::sleeves(p,buildSurface(p));
   auto& arm=sleeves[n][0];
   arm=arms[arms[0].side!=(n%2?KeeperLeftHand:KeeperRightHand)];
   if(!supported)arm.tuftLift={};
   beginPartInk(0);
   drawSleeve(arm,WHITE,[&](Vector2 v){
    return Vector2{(n%cols)*w+w/2+(v.x-arm.shoulder.x),(n/cols)*h+40+(v.y-arm.shoulder.y)};
   });
   EndShaderMode();
  }
  EndBlendMode();EndTextureMode();
  return LoadImageFromTexture(target.texture);
 };
 const Image loose=tuftSheet(false),pressed=tuftSheet(true);
 std::array<int,2> cleared{},seated{};
 int outlineMisses=0;
 if(loose.data&&pressed.data)for(int n=0;n<batch;++n){
  const auto& arm=sleeves[n][0];
  for(int y=-10;y<28;++y)for(int x=-26;x<26;++x){
   const int col=n%cols*w+w/2+x,row=cols*h-1-(n/cols*h+40+y);
   const auto a=GetImageColor(loose,col,row),b=GetImageColor(pressed,col,row);
   if(b.a>240&&a.a>240&&a.g>a.r+3){
    cleared[n%2]+=b.r>b.g+12;
    seated[n%2]+=b.g>b.r+3;
   }
   if(b.a>240){
    const Vector2 v{arm.shoulder.x+x+.5f,arm.shoulder.y+y+.5f};
    outlineMisses+=keeper::coverage(arm,0,v)<.5f&&keeper::coverage(arm,1,v)<.5f;
   }
  }
 }
 if(loose.data)UnloadImage(loose);
 if(pressed.data)UnloadImage(pressed);
 report<<"Keeper outer tufts, lifted / still covering wood (right, left) / missed silhouette: "
       <<cleared[0]<<", "<<cleared[1]<<" / "<<seated[0]<<", "<<seated[1]<<" / "<<outlineMisses<<'\n';
 check(keeper::shoulderTufts.id&&std::min(cleared[0],cleared[1])>300&&std::min(seated[0],seated[1])>1000&&outlineMisses==0,
       "both shoulders raise their loose tufts while the attached moss stays solid and selectable");
 for(const auto& arc:arcs){
  const Image reference=turnSheet(arc,false),dressed=turnSheet(arc,true);
  // Neither the swinging bell nor the exposed arms belong to the width of
  // the coat. Keep all moving moss in the width test. Check pigment against
  // the complete character, and the full silhouette in the sweep above.
  const Image shoulders=turnSheet(arc,true,CoatView::MantleOnly);
  int tested=0,dragged=0;
  int mantleSamples=0,mantleLeaks=0;
  float narrow=w,wide=0,lowerMin=w,lowerMax=0;
  if(reference.data&&dressed.data&&shoulders.data)for(int n=0;n<batch;++n){
   float span=0,lower=0;
   // The centre can stay still while a second set of moving fibres cuts
   // through the lower shoulders. Check every opaque texel up to 45°
   // either side of the front and back, including both outer edges.
   const float yaw=arc.start+arc.span*(float(n)/(batch-1));
   const bool facing=std::abs(std::sin(2*PI*yaw))>=.7071f;
   for(int y=48;y<78;++y)for(int x=-w/2;x<w/2;++x){
    const int col=(n%cols)*w+w/2+x,row=cols*h-1-((n/cols)*h+anchor-turn::AnchorY[3]+y);
    const auto alpha=GetImageColor(shoulders,col,row).a;
    if(y>=60&&y<67)span+=alpha/(255.f*7.f);
    if(y>=68&&y<72)lower+=alpha/(255.f*4.f);
    const bool centre=y>=54&&y<70&&x>=-25&&x<25;
    if(!centre&&!facing)continue;
    const auto a=GetImageColor(reference,col,row),b=GetImageColor(dressed,col,row);
    const bool changed=b.a<250||std::max({std::abs(a.r-b.r),std::abs(a.g-b.g),std::abs(a.b-b.b)})>3;
    if(centre){++tested;dragged+=a.a<250||changed;}
    if(facing&&a.a==255){++mantleSamples;mantleLeaks+=changed;}
   }
   narrow=std::min(narrow,span);wide=std::max(wide,span);
   lowerMin=std::min(lowerMin,lower);lowerMax=std::max(lowerMax,lower);
  }
  if(reference.data)UnloadImage(reference);
  if(shoulders.data)UnloadImage(shoulders);
  if(dressed.data)UnloadImage(dressed);
  report<<"Keeper "<<arc.name<<", displaced / tested texels, width min / max: "<<dragged<<" / "<<tested<<", "<<narrow<<" / "<<wide<<'\n';
  report<<"Keeper "<<arc.name<<", below shoulders (rows 68-71), width min / max: "<<lowerMin<<" / "<<lowerMax<<'\n';
  if(arc.span>.25f){
   report<<"Keeper "<<arc.name<<", full shoulder band (rows 48-77), changed / opaque: "
         <<mantleLeaks<<" / "<<mantleSamples<<'\n';
   check(mantleSamples>80000&&mantleLeaks==0,arc.bell?
         "keeper chest stays intact between the bell and both moving sleeves":
         "keeper back remains continuous under both sleeves during turns");
  }
  check(tested==batch*50*16&&dragged==0&&narrow>60.f&&wide-narrow<2.f&&lowerMin>60.f&&lowerMax-lowerMin<3.f,
        arc.span<0.f?"keeper left profile keeps one continuous shoulder pattern while turning forward":
        arc.start==0.f?"keeper right profile keeps one continuous shoulder pattern while turning forward":
        arc.bell?"keeper sleeves leave the chest pattern and width stable through a walking turn":
                 "keeper sleeves leave the rear shoulder pattern and width stable through a walking turn");
 }
 UnloadRenderTexture(target);
 float ordinary=0,crossing=0,peak=0,sleevePeak=0;
 for(int i=0;i<ViewCount;++i)for(int side=0;side<2;++side){
  sleevePeak=std::max(sleevePeak,std::abs(sleeveSpan[i][side]-sleeveSpan[(i+ViewCount-1)%ViewCount][side]));
  const float delta=std::abs(coverage[i][side]-coverage[(i+ViewCount-1)%ViewCount][side]);
  peak=std::max(peak,delta);
  if(i%interval==interval/2)crossing+=delta;
  else ordinary+=delta;
 }
 ordinary/=2*(ViewCount-keeper::PartViews);
 crossing/=2*keeper::PartViews;
 report<<"Keeper walking shoulder edge, ordinary / view change / worst (px): "<<ordinary<<" / "<<crossing<<" / "<<peak<<'\n';
 check(complete&&ordinary>.02f&&crossing<1.4f*ordinary&&peak<.75f,"keeper shoulders turn through each moss view without silhouette jumps");
 report<<"Keeper outer arm and moss edge, worst step (px): "<<sleevePeak<<'\n';
 check(complete&&sleevePeak<.75f,"keeper outer arms stay continuous across the entire walking turn");
 for(int side=0;side<2;++side){
  report<<"Keeper "<<(side?"left":"right")<<" arm, gaps / samples / clipped by pointer mask: "
        <<shoulderGaps[side]<<" / "<<jointSamples[side]<<" / "<<missedJoints[side]<<'\n';
  check(complete&&jointSamples[side]==ViewCount*25*9&&!shoulderGaps[side]&&!missedJoints[side],
        side?"keeper left upper arm remains joined under the moss":"keeper right upper arm remains joined under the moss");
 }
 bool stable=complete;
 for(int band=0;band<3;++band){
  float lo=w,hi=0;
  for(const auto& section:yoke){
   const float span=section[band]/(seams[band+1]-seams[band]);
   lo=std::min(lo,span);hi=std::max(hi,span);
  }
  report<<"Keeper assembled collar rows "<<seams[band]<<"-"<<seams[band+1]-1<<", min / max width: "<<lo<<" / "<<hi<<'\n';
  stable&=lo>52.f&&hi-lo<4.f;
 }
 check(stable,"keeper shoulder roots and moving leaves keep one steady collar throughout a walking turn");
 const bool ready=std::all_of(frames.begin(),frames.end(),[](Image i){return i.data!=nullptr;});
 // A horizontal scrolling strip can pass a test for constant pixel drift.
 // Instead compare all six rendered poses with the projected material
 // including bilinear sampling along both axes and the light at the rim.
 Image paint=barkStrip.id?LoadImageFromTexture(barkStrip):Image{};
 auto tracks=[&](int first,int last){
  if(!ready||!paint.data)return false;
  double edge=0,pulse=0,error=0;
  int count=0,samples=0;
  float worst=0;
  const auto luma=[](Color c){return (2*c.r+5*c.g+c.b)/8.f;};
  for(int n=0;n<cols*cols;++n)for(int x=-30;x<30;++x){
   const int u=(n%cols)*w+w/2+x;
   const float px=x+.5f;
   const auto uv=coatUV(float(n)/(cols*cols),px);
   const float shade=1.f-(px<0?.21f:.35f)*std::min(1.f,uv.y/height);
   for(int y=first;y<last;++y){
    const int v=cols*h-1-((n/cols)*h+anchor-turn::AnchorY[3]+y);
    if(x>=-16&&x<15){
     const auto read=[&](int f,int dx=0){return luma(GetImageColor(frames[f],u+dx,v));};
     edge+=std::abs(read(1)-read(1,1));
     pulse+=std::abs(read(2)-.5f*(read(1)+read(3)));
     ++count;
    }
    for(int f=0;f<int(frames.size());++f){
     const Color c=GetImageColor(frames[f],u,v);
     if(c.a!=255)continue;
     // Sample the base and the two premultiplied loops independently,
     // inverting the projected arc on the CPU for each painted radius.
     const auto sample=[&](int layer,float rise){
      const auto coord=coatUV(float(n)/(cols*cols),px*radius/(radius+rise));
      const float col=coord.x*ViewCount+steps[f],row=coord.y*(height+.34f*rise)/height;
      const int i=int(std::floor(col)),k=(i+ViewCount)%ViewCount,j=int(row);
      auto line=[&](int r){
       const auto a=GetImageColor(paint,k,layer*turn::CellH[3]+y+r);
       const auto b=GetImageColor(paint,(k+1)%ViewCount,layer*turn::CellH[3]+y+r);
       return Vector2{Lerp(luma(a),luma(b),col-i),Lerp(a.a,b.a,col-i)/255.f};
      };
      return Vector2Lerp(line(j),line(j+1),row-j);
     };
     const auto wood=sample(0,0),lower=sample(2,3.4f),top=sample(3,8.f);
     const float expected=shade*(top.x+(1-top.y)*(lower.x+(1-lower.y)*wood.x));
     const float delta=std::abs(expected-luma(c));
     worst=std::max(worst,delta);error+=delta;++samples;
    }
   }
  }
  report<<"Keeper turn rows "<<first<<"-"<<last-1<<", contrast / midpoint error / samples / mean & worst pigment errors: "
        <<edge/count<<" / "<<pulse/count<<" / "<<samples<<" / "<<error/std::max(1,samples)<<" / "<<worst<<'\n';
  return samples>5*count&&worst<2.f&&error<.5*samples&&edge>25*count&&pulse<.12*edge;
 };
 check(tracks(40,56),"keeper moss keeps its fine strands registered and sharp through a turn");
 check(tracks(72,111),"keeper trunk retains detail without pulsing across consecutive bearings");
 if(paint.data)UnloadImage(paint);
 for(auto frame:frames)if(frame.data)UnloadImage(frame);
}

// Compare the uploaded paintings against the original cells. Several sheets
// store motion masks below the artwork, so an alpha-only check is insufficient.
inline bool keeperPaintDetail(Texture2D texture,const char* path,int cellWidth,int paintedRows,std::ostream& report){
 if(!texture.id)return false;
 Image src=LoadImage(path),gpu=LoadImageFromTexture(texture);
 bool intact=src.data&&gpu.data&&src.width==gpu.width&&src.height==gpu.height;
 double before=0,after=0;
 if(intact){
  ImageFormat(&src,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  ImageFormat(&gpu,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const auto* original=static_cast<const Color*>(src.data);
  const auto* uploaded=static_cast<const Color*>(gpu.data);
  auto edge=[](Color a,Color b){return std::abs(2*(a.r-b.r)+5*(a.g-b.g)+a.b-b.b);};
  for(int y=0;y<src.height;++y)for(int x=0;x<src.width;++x){
   int i=y*src.width+x;
   const auto a=original[i],b=uploaded[i];
   if(y>=paintedRows||a.a<255)intact&=ColorToInt(a)==ColorToInt(b);
   else{
    intact&=a.a==b.a;
    if(x%cellWidth&&original[i-1].a==255){
     before+=edge(a,original[i-1]);after+=edge(b,uploaded[i-1]);
    }
   }
  }
 }
 if(src.data)UnloadImage(src);
 if(gpu.data)UnloadImage(gpu);
 report<<"Keeper texture contrast ratio "<<path<<": "<<after/std::max(1.,before)<<'\n';
 return intact&&before>0&&after>before*1.02&&after<before*1.6;
}

template<class Check>
void verifyMarshActors(Check check,std::ostream& report,const fs::path& keeperPlates={}){
 {
  using namespace marsh_art;
  // Vary coverage alone across a wrap seam, then add a single light
  // fibre. Only the difference in pigment should trigger sharpening.
  {
   constexpr int w=32;
   std::array<Color,w*3> row{};
   for(int i=0;i<int(row.size());i++){
    const auto a=static_cast<unsigned char>(((i+1)%4)*64);
    row[i]={static_cast<unsigned char>(a/4),static_cast<unsigned char>(a/2),0,a};
   }
   const auto before=row;
   auto sharpen=[&]{keeper::fibres::sharpen<true>(row.data(),w,w,3,1.30f,keeper::fibres::Alpha::Premultiplied);};
   sharpen();
   const bool clean=std::memcmp(row.data(),before.data(),sizeof(row))==0;
   row[w].g=48;
   sharpen();
   bool bounded=true;
   for(int i=0;i<int(row.size());i++)
    bounded&=row[i].a==before[i].a&&std::max({row[i].r,row[i].g,row[i].b})<=row[i].a;
   check(clean&&bounded&&row[w].g>48,"keeper sharpens translucent fibres without tinting alpha edges");
  }
  check(keeperPaintDetail(keeper::skin,"assets/media/mokradla-obrot/keeper-arm-skin.png",
                          keeper::SleeveW,14*keeper::SleeveH,report),
        "keeper bark and fists gain detail without modifying the packed moss stencils");
  check(keeperPaintDetail(keeper::footInk,"assets/media/mokradla-obrot/keeper-feet.png",
                          keeper::FootW,keeper::footInk.height,report),
        "keeper foot paintings gain detail and retain their original edges");
  check(keeperPaintDetail(bellPaint.texture,"assets/media/mokradla-obrot/keeper-bell-turn.png",
                          BellTileW,bellPaint.texture.height,report),
        "keeper bell etching gains detail without outlines");
  std::vector<Color> reference(ViewCount*turn::CellH[3]);
  verifyKeeperFringe(check,report,reference);
  composeBark(reference,loadMantleFringe());
  const auto& paint=paintings[BellKeeper-PeatToad];
  bool grain=barkStrip.id&&barkStrip.width==ViewCount&&barkStrip.height==4*turn::CellH[3]&&inkCoatProjection>=0&&inkBark>=0&&inkBarkFrame>=0;
  bool attached=false;
  if(grain){
   auto strip=LoadImageFromTexture(barkStrip);
   grain=strip.data;
   if(grain){
    // Validate the pigments before filtering, then the entire texture on the GPU.
    // Every quarter-turn must retain both exposed bark and separate hanging tufts.
    Image moss=LoadImage(MossPath);
    if(moss.data&&moss.width==ViewCount&&moss.height==MossRows){
     attached=true;
     for(int q=0;q<4;++q){
      int tips=0,wood=0;
      for(int y=15;y<MossRows-11;++y)for(int x=q*ViewCount/4;x<(q+1)*ViewCount/4;++x){
       const Color leaf=GetImageColor(moss,x,y),actual=reference[(y+MossTop)*ViewCount+x];
       if(leaf.a==255){
        ++tips;
        attached&=std::abs(leaf.r-actual.r)<=1&&std::abs(leaf.g-actual.g)<=1&&std::abs(leaf.b-actual.b)<=1;
       }
       if(!leaf.a&&actual.a>245)++wood;
      }
      report<<"Keeper moss and exposed trunk, quadrant "<<q<<": "<<tips<<" / "<<wood<<'\n';
      attached&=tips>100&&wood>100;
     }
    }
    if(moss.data)UnloadImage(moss);
    const auto original=reference;
    bool covered=paintKeeperCoat(reference);
    int relief=0,green=0,fronds=0;
    for(int y=0;y<turn::CellH[3];++y)for(int x=0;x<ViewCount;++x){
     const int i=y*ViewCount+x;
     const auto old=original[i],now=reference[i];
     covered&=old.a==now.a;
     if(y<30||y>131)covered&=ColorToInt(old)==ColorToInt(now);
     if(x>=44&&x<212&&y>=48&&y<116&&ColorToInt(old)!=ColorToInt(now))
      fronds+=now.g>now.r+8;
     if(x>=300&&x<468&&y>=48&&y<116&&ColorToInt(old)!=ColorToInt(now)){
      relief+=now.r>now.g+20;green+=now.g>now.r+8;
     }
    }
    report<<"Keeper back, warm ridges / green leaves: "<<relief<<" / "<<green<<'\n';
    check(covered&&relief>500&&green>500,"keeper mossy back has warm wooden ridges and preserves the outline, crown and hem");
    check(fronds>900,"keeper ferns frame the bell on the front");
    const auto flat=reference;
    if(covered)lightKeeperMoss(reference);
    int tips=0,shadows=0;
    bool sameCoverage=true;
    for(std::size_t i=0;i<reference.size();++i){
     const auto old=flat[i],now=reference[i];
     sameCoverage&=old.a==now.a;
     const int y=int(i)/ViewCount;
     if(y<30||y>=132)sameCoverage&=ColorToInt(old)==ColorToInt(now);
     else{
      tips+=now.g>now.r+6&&now.g>old.g+20;
      shadows+=old.g>now.g+20;
     }
    }
    report<<"Keeper raised fibres, lit tips / contact shadows: "<<tips<<" / "<<shadows<<'\n';
    check(sameCoverage&&tips>500&&shadows>500,
          "keeper moss catches light and casts shadows without tinting the exposed wood");
    check(keeper::fibres::appendCurtains<ViewCount,turn::CellH[3]>(reference),
          "keeper loads the individual moss paintings");
    // Measure both loops at the facing meridian, before natural foreshortening.
    int tuftCount=0;
    float spanError=0,aspectError=0;
    auto measureTufts=[&](const auto& patches,bool outer){
     const float radius=marsh_keeper_turn::Projection[0]+keeper::fibres::MossRelief[outer];
     const float step=2.f*PI*radius/ViewCount;
     for(const auto& patch:patches){
      const float error=std::abs(patch.columns(ViewCount,outer)*step-patch.height());
      spanError=std::max(spanError,error);
      aspectError=std::max(aspectError,error/patch.height());
      ++tuftCount;
     }
    };
    measureTufts(keeper::fibres::undergrowth,false);
    measureTufts(keeper::fibres::canopy,true);
    report<<"Keeper tuft count / max span error (px) / max aspect error: "
          <<tuftCount<<" / "<<spanError<<" / "<<aspectError<<'\n';
    check(tuftCount>0&&spanError<.23f&&aspectError<.01f,
          "keeper square moss cutouts preserve proportions on both loops");
    filterBark(reference);
    constexpr int area=ViewCount*turn::CellH[3];
    int innerOnly=0,outerOnly=0,both=0,freeBark=0;
    bool premultiplied=true;
    for(int i=32*ViewCount;i<124*ViewCount;++i){
     const auto a=reference[2*area+i],b=reference[3*area+i];
     for(const auto c:{a,b})premultiplied&=std::max({c.r,c.g,c.b})<=c.a;
     innerOnly+=a.a>160&&b.a<64;
     outerOnly+=b.a>160&&a.a<64;
     both+=a.a>160&&b.a>160;
     freeBark+=a.a<64&&b.a<64;
    }
    report<<"Keeper moss, inner only / outer only / overlap / open: "
          <<innerOnly<<" / "<<outerOnly<<" / "<<both<<" / "<<freeBark<<'\n';
    check(premultiplied&&innerOnly>1000&&outerOnly>1000&&both>1000&&freeBark>1000,
          "keeper has overlapping but visibly separate tufts with clean transparent edges");
    check(strip.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8&&
          std::memcmp(strip.data,reference.data(),reference.size()*sizeof(Color))==0,
          "keeper GPU preserves the two coats and both moss loops through the wrap seam");
    for(int x=0;x<ViewCount;++x){
     int light=0,dark=765;
     for(int y=39;y<124;++y){
      const auto c=GetImageColor(strip,x,y);
      const int value=int(c.r)+c.g+c.b;
      light=std::max(light,value);dark=std::min(dark,value);
      const auto wood=GetImageColor(strip,x,y+turn::CellH[3]);
      grain&=c.a>245&&wood.a>245;
     }
     grain&=light-dark>40;
    }
    UnloadImage(strip);
   }
  }
  check(grain,"keeper has a continuous, fully painted strip of bark across all headings");
  check(attached,"separate moss clumps keep their pigments and leave visible bark on every side of the keeper");
  // Equal global spread can hide a swelling shoulder offset by a narrow
  // waist. Check both edges of each band in displayed units, including
  // the changing centre of the mantle as the camera sees the profile.
  constexpr int bands[][2]={{46,56},{56,70},{75,93},{95,115}};
  float bandMin[]={100,100,100,100},bandMax[4]{},drift[4]{};
  float low=100,high=0,skew=0;
  float gutter=100.f;
  for(int n=0;n<ViewCount&&n<int(paint.views.size());++n){
   const auto& view=paint.views[n];const auto& page=paint.pages[view.page];
   double ink=0,total=0,total2=0;
   for(int y=0;y<view.h;y++)for(int x=0;x<view.w;x++)
    if(page.alpha.at(view.x+x,view.y+y)>=128){ink++;total+=x;total2+=x*x;}
   ActorFrame pose{};pose.species=BellKeeper-PeatToad;pose.clip=clips::Walk;
   const float heading=float(n)*Facings/ViewCount;
   pose.bearing=int(std::round(heading))%Facings;pose.residual=heading-std::round(heading);
   pose.gaitPhase=std::fmod(heading*.03125f,1.f);pose.gaitWeight=1;
   const auto mesh=buildSurface(pose);
   const auto a=mesh.vertex[0],b=mesh.vertex[Divisions],c=mesh.vertex[Side*Divisions];
   const float sx=std::hypot(b.x-a.x,b.y-a.y)/turn::CellW[pose.species];
   const float sy=std::hypot(c.x-a.x,c.y-a.y)/turn::CellH[pose.species];
   const float width=ink?float(std::sqrt(total2/ink-total*total/(ink*ink)))*sx*mesh.paintWidth:0;
   for(int k=0;k<4;++k){
    float mass=0,moment=0,offset=0;
    for(int y=bands[k][0];y<bands[k][1];++y){
     const auto sample=[&](int x){return page.alpha.at(view.x+x,view.y+y-view.top);};
     // Keep the outside texel clear even for the tightest packed view.
     // A clipped edge can otherwise jump by a whole pixel at the next view.
     if(k<2)gutter=std::min(gutter,1.f-std::max(sample(1),sample(view.w-2))/255.f);
     for(int x=0;x<view.w;++x){
      const float a=sample(x)/255.f;
      mass+=a;moment+=a*(view.left+x+.5f-turn::AnchorX[3]);
     }
     offset+=marsh_keeper_stride::Profile[y-marsh_keeper_stride::FirstRow].forward;
    }
    const float h=bands[k][1]-bands[k][0];
    const float span=mass*mesh.paintWidth/h;
    bandMin[k]=std::min(bandMin[k],span);bandMax[k]=std::max(bandMax[k],span);
    const float expected=offset*std::cos(n*(2.f*PI/ViewCount))/h;
    drift[k]=std::max(drift[k],std::abs(moment*mesh.paintWidth/std::max(mass,1.f)-expected));
   }
   low=std::min(low,width);high=std::max(high,width);
   skew=std::max(skew,std::abs(sy-1));
  }
  report<<"Keeper shoulder minimum spare texel fraction: "<<gutter<<'\n';
  check(gutter>.04f,"keeper upper coat clears both atlas gutters for every direction");
  for(int k=0;k<4;++k){
   report<<"Keeper outline band "<<bands[k][0]<<" width and centre deviation: "<<bandMin[k]<<" / "<<bandMax[k]<<" / "<<drift[k]<<'\n';
   check(bandMax[k]-bandMin[k]<2.f&&drift[k]<.6f,"keeper silhouette keeps each shoulder and trunk band steady throughout yaw");
  }
  report<<"Keeper projected spread "<<low<<" to "<<high<<" px, vertical stretch "<<skew<<'\n';
  check(int(paint.views.size())==ViewCount&&low>15&&high/low<1.02f&&skew<.0001f,
        "keeper preserves painted trunk width and height throughout a full walking turn");
 }
 bool walk=true,attack=true,hurt=true,death=true,turn=true,still=true;
 for(int type=PeatToad;type<=BellKeeper;type++){
  const auto species=type-PeatToad;
  Enemy e{};e.type=type;e.alive=true;
  e.animation.moving=true;e.animation.moveBlend=1.f;e.animation.phase=.5f;
  auto frame=marsh_art::actorFrame(e);
  walk&=frame.species==species&&frame.clip==marsh_actor_frames::Walk&&frame.frame>0;
  e.windup=meleeWindup(type)*.5f;
  frame=marsh_art::actorFrame(e);
  attack&=frame.clip==marsh_actor_frames::Attack&&frame.frame>0;
  e.windup=0;e.flash=enemyHitRecovery(type)*.5f;
  frame=marsh_art::actorFrame(e);
  hurt&=frame.clip==marsh_actor_frames::Hurt&&frame.frame>0;
  e.alive=false;e.flash=0;
  const auto falling=marsh_art::actorFrame(e,.35f),resting=marsh_art::actorFrame(e,1.f);
  death&=falling.clip==marsh_actor_frames::Death&&resting.clip==falling.clip&&resting.frame>falling.frame;
  // Probe on both sides of the eastern wrap as well as between each pair of cels.
  for(int bearing=0;bearing<marsh_art::Facings;bearing++){
   const float angle=(bearing+.375f)*2*PI/marsh_art::Facings;
   const float projected=std::atan2(std::sin(angle)*ActorGroundSquash,std::cos(angle));
   e.alive=true;e.animation.facingInitialized=true;e.animation.facingAngle=projected;
   const auto pose=marsh_art::actorFrame(e);
   turn&=pose.bearing==bearing&&std::abs(pose.residual-.375f)<.001f;
   e.alive=false;e.deathMotion=e.animation;e.animation.facingAngle+=PI/2;
   const auto body=marsh_art::actorFrame(e,1.f);
   still&=body.bearing==pose.bearing&&std::abs(body.residual-pose.residual)<.001f&&body.frame==marsh_actor_frames::Frames-1;
  }
 }
 check(marsh_art::ready(),"all marsh directional paintings and deformation data are resident");
 if(marsh_art::ready()){
  verifyKeeperOverlap(check,report);
  verifyKeeperTurn(check,report);
  verifyMarshFalls(check,report);
  verifyKeeperBellPaint(check,report);
 }
 if(marsh_art::ready()&&marsh_art::leech::ready()){
  using namespace marsh_art;
  const auto rest=leech::pose(0.f,0.f,0.f);
  auto loaded=rest,striking=rest;
  leech::bite(loaded,0.f,.36f);
  leech::bite(striking,0.f,.50f);
  int mouth=0,tail=0;
  for(int i=0;i<leech::Parts;i++){
   if(leech::parts[i].segment==marsh_leech::Rings)mouth=i;
   if(leech::parts[i].segment==marsh_leech::Rings-1)tail=i;
  }
  check(rest[mouth].x-loaded[mouth].x>40.f&&striking[mouth].x-rest[mouth].x>17.f&&
        std::abs(loaded[tail].x-rest[tail].x)<.001f,
        "leech gathers its mouth toward a planted tail and extends past its resting reach");
  const auto rightArm=[](const auto& arms){
   return arms.front().side<0?arms.front():arms.back();
  };
  const auto profileArm=[&](int bearing,float phase,int hand=KeeperRightHand,int arc=0){
   ActorFrame p{3,bearing,clips::Attack,0,0.f,phase,0.f,0.f,{},true};
   p.punchSide=hand;p.punchArc=arc;
   const auto arms=keeper::sleeves(p,buildSurface(p));
   return arms[arms[0].side!=hand];
  };
  bool forward=true;
  for(int facing:{0,Facings/2})for(int i=24;i<=90;i++){
   const float sign=facing==0?1.f:-1.f;
   const auto arm=profileArm(facing,i/180.f,facing==0?KeeperRightHand:KeeperLeftHand);
   forward&=sign*(arm.elbow.x-arm.shoulder.x)>8.f;
  }
  const auto chamber=profileArm(0,melee_data::KeeperStrikeSwingStart),impact=profileArm(0,.50f);
  check(keeper::hasRaiseTrack,"keeper loads both Blender-guided links of the overhead strike");
  float stepInError=0.f,collarError=0.f;
  for(int view=0;view<Facings;view++)for(float step:{0.f,.25f,.5f,.75f}){
   ActorFrame p{3,view,clips::Walk,int(step*clips::Frames),0.f,step,step,1.f};
   const auto walking=keeper::sleeves(p,buildSurface(p));
   p.clip=clips::Attack;p.melee=true;p.frame=0;p.phase=0.f;
   p.stepInPhase=step;p.stepInWeight=1.f;
   for(const auto& from:walking){
    p.punchSide=from.side;
    const auto arms=keeper::sleeves(p,buildSurface(p));
    const auto& to=arms[arms[0].side!=from.side];
    const auto jump=[&](Vector2 a,Vector2 b){
     return std::hypot((a.x-from.shoulder.x)-(b.x-to.shoulder.x),
                       (a.y-from.shoulder.y)-(b.y-to.shoulder.y));
    };
    stepInError=std::max({stepInError,jump(from.elbow,to.elbow),jump(from.cuff,to.cuff),
                          Vector3Distance(from.tuftLift,to.tuftLift)});
    for(const auto& arm:arms){
     const auto& start=walking[walking[0].side!=arm.side];
     collarError=std::max({collarError,std::abs(arm.walkYoke.w-start.walkYoke.w),
                           Vector3Distance(start.tuftLift,arm.tuftLift),keeper::grassLift(arm)});
    }
   }
  }
  report<<"Keeper stride to punch, largest joint or tuft offset: "<<stepInError<<" px\n";
  check(stepInError<.01f,"either striking arm inherits its elbow, wrist and moss from the last step");
  check(collarError<.01f,"both shoulders retain their sleeve contour and tuft positions without a second fringe at punch onset");
  check(keeper::skin.id&&keeper::hasBarkMotion&&chamber.grip>4.99f&&impact.grip>4.99f&&
        profileArm(0,0.f).grip==0.f&&profileArm(0,1.f).grip==0.f,
        "keeper closes the hand before impact and opens it again on returning to rest");
  float largestPalmError=0.f;
  for(int facing=0;facing<Facings;facing+=2)for(int tick=0;tick<=64;tick++){
   const auto arm=profileArm(facing,tick/64.f);
   const auto rows=keeper::skinRows(arm);
   const auto wrist=rows[10].center,knuckle=rows[12].center;
   const float forearm=std::hypot(arm.cuff.x-arm.elbow.x,arm.cuff.y-arm.elbow.y);
   const float towardCamera=arm.grip/(keeper::GripSteps-1)*marsh_leech::ease((21.f-forearm)/15.f);
   const float expected=interpolate(std::min(11.f,.49f*forearm),7.8f,towardCamera);
   largestPalmError=std::max(largestPalmError,std::abs(std::hypot(knuckle.x-wrist.x,knuckle.y-wrist.y)-expected));
  }
  check(largestPalmError<.01f,"keeper wrist and knuckles stay registered as the elbow opens");
  float leastPunchGap=1000.f,leastTollOrder=1000.f;
  int closestView=0,closestTick=0;
  for(int bearing=0;bearing<Facings;bearing+=2){
   const float facing=std::sin((bearing+.125f)*(2.f*PI/Facings));
   if(std::abs(facing)<.32f)continue;
   for(bool melee:{false,true})for(int tick=0;tick<=64;tick++){
    const float phase=tick/64.f;
    ActorFrame p{3,bearing,clips::Attack,0,.125f,phase,0.f,0.f,{},melee};
    const auto arms=keeper::sleeves(p,buildSurface(p));
    const auto& left=arms[arms[0].side<0];
    const auto& right=arms[arms[0].side>0];
    const float x=left.cuff.x-right.cuff.x,y=left.cuff.y-right.cuff.y;
    if(melee){
     const float gap=std::hypot(x,y);
     if(gap<leastPunchGap){leastPunchGap=gap;closestView=bearing;closestTick=tick;}
    }else leastTollOrder=std::min(leastTollOrder,std::copysign(1.f,facing)*x);
   }
  }
  report<<"Keeper oblique punch wrist clearance / signed hand separation during toll: "
        <<leastPunchGap<<" / "<<leastTollOrder<<" px (closest at "<<closestView<<", "<<closestTick<<"/64)\n";
  check(leastPunchGap>12.f,"keeper's free hand stays outside the punching fist in oblique and axial views");
  check(leastTollOrder>16.f,"keeper opens both hands on their anatomical sides during the bell attack");
  check(forward&&chamber.cuff.y<-135.f&&
        impact.cuff.y>chamber.cuff.y+55.f&&impact.cuff.x>impact.shoulder.x+27.f,
        "keeper lifts the striking sleeve forward in both profiles and strikes down from above the hood");
  float behindHip=0.f,frontWrist=1000.f,frontElbow=1000.f;
  for(int hand:{KeeperLeftHand,KeeperRightHand})for(int view=0;view<Facings;view++){
   const float toward=-float(hand);
   if(toward*std::cos(view*2.f*PI/Facings)<.37f)continue;
   // Exercise the locked forward arc even after a turn or a save reload.
   const auto rest=profileArm(view,0.f,hand,1);
   const float hip=toward*(rest.cuff.x-rest.shoulder.x);
   for(int key=0;key<=26;key++){
    const auto arm=profileArm(view,keeper::RaiseEnd*key/48.f,hand,1);
    const float wrist=toward*(arm.cuff.x-arm.shoulder.x);
    behindHip=std::max(behindHip,hip-wrist);
    if(key>=18)frontWrist=std::min(frontWrist,wrist);
    if(key>=21)frontElbow=std::min(frontElbow,toward*(arm.elbow.x-arm.shoulder.x));
   }
  }
  report<<"Keeper side-on and oblique lift: backward travel from hip / forward wrist and elbow at chest: "
        <<behindHip<<" / "<<frontWrist<<" / "<<frontElbow<<" px\n";
  check(behindHip<2.f&&frontWrist>16.f&&frontElbow>5.f,
        "both hands rise from the hip in front of the chest without a backswing when facing the hero");
  float frontalWrist=1000.f,frontalElbow=1000.f;
  for(int hand:{KeeperRightHand,KeeperLeftHand})for(int view=30;view<=34;view++)
   for(int key=18;key<=34;key++){
    const auto arm=profileArm(view,keeper::RaiseEnd*key/48.f,hand);
    frontalWrist=std::min(frontalWrist,hand*(arm.cuff.x-arm.shoulder.x));
    frontalElbow=std::min(frontalElbow,hand*(arm.elbow.x-arm.shoulder.x));
   }
  report<<"Keeper frontal lift, least outward wrist and elbow clearance: "<<frontalWrist<<" / "<<frontalElbow<<" px\n";
  check(frontalWrist>15.f&&frontalElbow>2.f,"the frontal fist rises beside its own moss collar before coming above the brow");
  // Use real target bearings, not just the two axial views. Test the lift,
  // descent past the bell and the return separately from the contact pose.
  std::array<float,3> outsideElbow{1000,1000,1000},outsideFist=outsideElbow;
  float belowTarget=0.f;
  for(int hand:{KeeperRightHand,KeeperLeftHand})for(int view=0;view<Facings;view++){
   const float yaw=view*2.f*PI/Facings,c=std::cos(yaw),s=std::sin(yaw);
   if(s<.60f||hand*c>.001f)continue;
   const float depth=s*ActorGroundSquash;
   const int arc=keeperTargetLiftArc({c*.5f+depth,-c*.5f+depth},hand);
   for(float reach:{60.f,82.f})for(int step=0;step<180;step++){
    const float phase=keeperPlayback(step/180.f);
    int part=-1;
    if(phase>=.13f&&phase<=.37f)part=0;
    if(phase>=.485f&&phase<=.494f)part=1;
    if(phase>=.66f&&phase<=.85f)part=2;
    const bool landing=phase>=.494f&&phase<=.50f;
    if(part<0&&!landing)continue;
    ActorFrame p{3,view,clips::Attack,0,0.f,phase,0.f,0.f,{},true};
    p.punchSide=hand;p.punchArc=arc;p.punchAim={reach*c,reach*depth-68.f};
    const auto arms=keeper::sleeves(p,buildSurface(p));
    const auto& arm=arms[arms[0].side!=hand];
    if(landing)belowTarget=std::max(belowTarget,arm.cuff.y-p.punchAim.y);
    if(part<0)continue;
    outsideElbow[part]=std::min(outsideElbow[part],hand*(arm.elbow.x-arm.shoulder.x));
    outsideFist[part]=std::min(outsideFist[part],hand*(arm.cuff.x-arm.shoulder.x));
   }
  }
  for(int part=0;part<3;part++){
   report<<"Keeper outer elbow / fist, "<<(part==0?"lift":part==1?"descent":"return")<<": "
         <<outsideElbow[part]<<" / "<<outsideFist[part]<<" px\n";
   check(outsideElbow[part]>10.f&&outsideFist[part]>15.f,"both hands pass outside their own shoulder on the three-quarter arc");
  }
  report<<"Keeper maximum fist travel below the intended hit before contact: "<<belowTarget<<" px\n";
  check(belowTarget<.1f,"the outside blow comes down to the player without scooping back up from below");
  const auto elbowBend=[](const keeper::Sleeve& arm){
   const Vector2 upper{arm.elbow.x-arm.shoulder.x,arm.elbow.y-arm.shoulder.y};
   const Vector2 lower{arm.cuff.x-arm.elbow.x,arm.cuff.y-arm.elbow.y};
   return std::atan2(upper.x*lower.y-upper.y*lower.x,upper.x*lower.x+upper.y*lower.y)*180.f/PI;
  };
  float aimedFold=0.f,aimedStep=0.f,aimedLink=1000.f;
  for(int hand:{KeeperRightHand,KeeperLeftHand})for(bool headOn:{true,false}){
   const int view=headOn?32:(hand==KeeperRightHand?23:41);
   const float windupTicks=60.f*meleeWindup(BellKeeper);
   float previous=0.f;
   bool started=false;
   for(int tick=0;tick<=int(std::ceil(windupTicks));tick++){
    const float phase=keeperPlayback(std::min(.50f,.50f*tick/windupTicks));
    if(phase<melee_data::KeeperStrikeSwingStart)continue;
    ActorFrame p{3,view,clips::Attack,0,-hand*.32f,phase,0.f,0.f,{},true};
    p.punchSide=hand;p.punchArc=headOn?-1:1;
    p.punchAim={-hand*(headOn?.9f:27.f),headOn?-22.5f:-31.f};
    const auto both=keeper::sleeves(p,buildSurface(p));
    const auto& arm=both[both[0].side!=hand];
    const float bend=elbowBend(arm);
    aimedFold=std::max(aimedFold,std::abs(bend));
    if(started)aimedStep=std::max(aimedStep,std::abs(std::remainder(bend-previous,360.f)));
    aimedLink=std::min({aimedLink,std::hypot(arm.elbow.x-arm.shoulder.x,arm.elbow.y-arm.shoulder.y),
                         std::hypot(arm.cuff.x-arm.elbow.x,arm.cuff.y-arm.elbow.y)});
    previous=bend;started=true;
   }
  }
  report<<"Keeper player-aimed elbows, maximum bend / tick change / shortest link: "
        <<aimedFold<<" deg / "<<aimedStep<<" deg / "<<aimedLink<<" px\n";
  check(keeper::hasOutsideStroke&&aimedFold<60.f&&aimedStep<10.f&&aimedLink>11.f,
        "both aimed fists keep a linked, softly opening elbow throughout the frontal and diagonal blow");
  float largestLiftBend=0.f,largestLiftSwing=0.f;
  for(int bearing=0;bearing<Facings;bearing++)for(float residual:{0.f,.5f}){
   float previous=0.f;
   for(int key=0;key<=96;key++){
    const float phase=melee_data::KeeperStrikeSwingStart*key/96.f;
    const ActorFrame p{3,bearing,clips::Attack,0,residual,phase,0.f,0.f,{},true};
    const float bend=elbowBend(rightArm(keeper::sleeves(p,buildSurface(p))));
    largestLiftBend=std::max(largestLiftBend,std::abs(bend));
    if(key)largestLiftSwing=std::max(largestLiftSwing,std::abs(bend-previous));
    previous=bend;
   }
  }
  report<<"Keeper overhead lift maximum elbow fold / change between samples: "
        <<largestLiftBend<<" / "<<largestLiftSwing<<" degrees\n";
  check(largestLiftBend<95.f&&largestLiftSwing<12.f,
        "keeper lifts the fist on one linked elbow without folding back through the biceps in any bearing");
  float largestLiftViewStep=0.f;
  for(int arc:{-1,1})for(int key=0;key<=48;key++){
   const float phase=melee_data::KeeperStrikeSwingStart*key/48.f;
   auto previous=profileArm(Facings-1,phase,KeeperRightHand,arc);
   for(int bearing=0;bearing<Facings;bearing++){
    const auto arm=profileArm(bearing,phase,KeeperRightHand,arc);
    const float dx=(arm.cuff.x-arm.shoulder.x)-(previous.cuff.x-previous.shoulder.x);
    const float dy=(arm.cuff.y-arm.shoulder.y)-(previous.cuff.y-previous.shoulder.y);
    largestLiftViewStep=std::max(largestLiftViewStep,std::hypot(dx,dy));
    previous=arm;
   }
  }
  report<<"Keeper overhead fist maximum travel between adjacent bearings: "<<largestLiftViewStep<<" px\n";
  check(largestLiftViewStep<24.f,"keeper keeps the loaded fist continuous across the front and back foreshortened views");
  float largestImpactBend=0.f,minSwingLength=1000.f,largestWristError=0.f,profileBend=180.f;
  float maxReverseBend=0.f,maxElbowFold=0.f;
  for(int bearing=0;bearing<Facings;bearing++){
   const float yaw=bearing*(2.f*PI/Facings);
   const float raised=elbowBend(profileArm(bearing,melee_data::KeeperStrikeSwingStart));
   for(float phase:{.469f,.474f,.480f,.486f,.489f,.492f,.495f,.498f,.50f,.532f}){
    const auto arm=profileArm(bearing,phase);
    const Vector2 upper{arm.elbow.x-arm.shoulder.x,arm.elbow.y-arm.shoulder.y};
    const Vector2 lower{arm.cuff.x-arm.elbow.x,arm.cuff.y-arm.elbow.y};
    const float upperLength=std::hypot(upper.x,upper.y),lowerLength=std::hypot(lower.x,lower.y);
    const bool inProfile=std::abs(std::sin(yaw))<.44f;
    if(inProfile)minSwingLength=std::min({minSwingLength,upperLength,lowerLength});
    const float bend=elbowBend(arm);
    if(inProfile&&std::abs(raised)>7.f)maxReverseBend=std::max(maxReverseBend,-std::copysign(1.f,raised)*bend);
    if(inProfile)maxElbowFold=std::max(maxElbowFold,std::abs(bend)-std::abs(raised));
    if(phase<.50f)continue;
    largestImpactBend=std::max(largestImpactBend,std::abs(bend));
    if(bearing==0||bearing==64)profileBend=std::min(profileBend,std::abs(bend));
    const auto wrist=keeper::impactWrist(arm.width,std::cos(yaw),std::sin(yaw),-1);
    largestWristError=std::max(largestWristError,
       std::hypot(arm.cuff.x-arm.shoulder.x-wrist.x,arm.cuff.y-arm.shoulder.y-wrist.y));
   }
  }
  report<<"Keeper elbow at impact, minimum link through downswing, wrist target error: "
        <<largestImpactBend<<" degrees / "<<minSwingLength<<" px / "<<largestWristError<<" px\n";
  check(largestImpactBend<35.f&&largestWristError<.05f,
        "keeper arrives on the fist target with a shallow bend instead of a reversed forearm in every facing");
  report<<"Keeper downswing maximum reverse bend / additional fold: "
        <<maxReverseBend<<" / "<<maxElbowFold<<" degrees\n";
  check(maxReverseBend<1.f&&maxElbowFold<5.f&&minSwingLength>16.f,
        "keeper extends both links in profile without reversing the elbow through impact");
  bool crown=true,frontal=true,palmSolid=true;
  float apexOffset=0.f,foreheadClearance=1000.f;
  for(int bearing:{0,32,64,96}){
   const ActorFrame p{3,bearing,clips::Attack,0,0.f,melee_data::KeeperStrikeSwingStart,0.f,0.f,{},true};
   const auto shape=buildSurface(p);
   const auto arm=profileArm(bearing,p.phase);
   const auto hood=keeper::pointOnBody(shape,{float(turn::AnchorX[3]),float(viewRect(p).top)});
   foreheadClearance=std::min(foreheadClearance,hood.y-arm.cuff.y);
   if(bearing==32||bearing==96)apexOffset=std::max(apexOffset,std::abs(arm.cuff.x-hood.x));
   for(int sample=0;sample<=32;sample++){
    const auto moving=profileArm(bearing,interpolate(p.phase,.50f,sample/32.f));
    const auto rows=keeper::skinRows(moving);
    const auto wrist=rows[10].center,knuckle=rows[12].center;
    if(bearing==0||bearing==64)frontal&=(bearing==0?1.f:-1.f)*(moving.cuff.x-moving.shoulder.x)>12.f;
    else {
     // Keep the original inner limit. On the way down the fist now travels
     // beyond the elbow to clear the bell on the outside of its own shoulder.
     const float out=(bearing==32?-1.f:1.f)*(moving.cuff.x-moving.shoulder.x);
     frontal&=out> -33.f&&out<(bearing==32?52.f:33.f)&&std::abs(moving.elbow.x-moving.shoulder.x)<33.f;
     palmSolid&=std::hypot(wrist.x-knuckle.x,wrist.y-knuckle.y)>5.f;
    }
   }
  }
  crown=foreheadClearance>0.f&&apexOffset<15.f;
  report<<"Keeper overhead crown clearance / frontal offset: "<<foreheadClearance<<" / "<<apexOffset<<" px\n";
  check(keeper::hasFrontalStroke&&crown&&frontal&&palmSolid,
        "keeper chambers directly above the forehead and descends in front with solid knuckles");
  float shortestArm=1000.f,shortestLink=1000.f,fastestJoint=0.f;
  for(int hand:{KeeperRightHand,KeeperLeftHand})for(int view=0;view<Facings;view++){
   keeper::Sleeve previous{};
   for(int sample=0;sample<=64;sample++){
    ActorFrame p{3,view,clips::Attack,0,.5f,melee_data::KeeperStrikeSwingStart*sample/64.f,0.f,0.f,{},true};
    p.punchSide=hand;
    const auto both=keeper::sleeves(p,buildSurface(p));
    const auto& arm=both[both[0].side!=hand];
    const auto span=[](Vector2 a,Vector2 b){return std::hypot(a.x-b.x,a.y-b.y);};
    const float upper=span(arm.shoulder,arm.elbow),lower=span(arm.elbow,arm.cuff);
    shortestArm=std::min(shortestArm,upper+lower);
    shortestLink=std::min({shortestLink,upper,lower});
    if(sample)fastestJoint=std::max({fastestJoint,span(arm.elbow,previous.elbow),span(arm.cuff,previous.cuff)});
    previous=arm;
   }
  }
  report<<"Keeper either-hand lift, minimum combined and single link / largest joint step: "
        <<shortestArm<<" / "<<shortestLink<<" / "<<fastestJoint<<" px\n";
  check(shortestArm>43.f&&shortestLink>18.f&&fastestJoint<12.f,
        "both arms retain a readable projected length and rise smoothly at every half bearing");
  const float restingHeight=profileArm(0,0.f).shoulder.y;
  const float contactDrop=impact.shoulder.y-restingHeight;
  const float loadedDrop=profileArm(0,.56f).shoulder.y-restingHeight;
  const float lateDrop=profileArm(0,.66f).shoulder.y-restingHeight;
  float footSlip=0.f;
  for(int bearing:{0,7,32,64,72,96}){
   ActorFrame p{3,bearing,clips::Attack,0,0.f,0.f,0.f,0.f,{},true};
   const auto rest=marsh_art::supports(p);
   for(float phase:{.474f,.50f,.56f,.66f}){
    p.phase=phase;
    const auto planted=marsh_art::supports(p);
    for(int side=0;side<2;side++)
     footSlip=std::max(footSlip,std::hypot(planted[side].x-rest[side].x,planted[side].y-rest[side].y));
   }
  }
  report<<"Keeper loaded posture, side bend / shoulder drop at hit and hold / foot drift: "
        <<profileBend<<" / "<<contactDrop<<" / "<<loadedDrop<<" / "<<footSlip<<'\n';
  check(profileBend>10.f,"keeper stops its fist with a soft elbow in the profiles instead of locking the arm");
  check(contactDrop>8.f&&loadedDrop>contactDrop&&lateDrop>4.f&&lateDrop<loadedDrop&&footSlip<.05f,
        "keeper settles into its planted feet at contact and releases the shoulder load gradually");
  float coatScaleDrift=0.f,shinScaleDrift=0.f,plantedDrift=0.f;
  int rootedShins=0,checkedShins=0;
  const auto length=[](const Surface& mesh,int a,int b){
   return std::hypot(mesh.vertex[a].x-mesh.vertex[b].x,mesh.vertex[a].y-mesh.vertex[b].y);
  };
  for(int bearing=0;bearing<Facings;bearing++)for(float residual:{-.33f,.33f}){
   ActorFrame p{3,bearing,clips::Attack,0,residual,0.f,0.f,0.f,{},true};
   const auto rest=buildSurface(p);
   const auto planted=keeper::legs(p,rest);
   for(float phase:{.14f,.474f,.489f,.50f,.54f,.56f,.60f,.66f,.78f,.93f}){
    p.phase=phase;
    const auto lean=buildSurface(p);
    for(int row=0;row<Divisions;row++)for(int col=0;col<Divisions;col++){
     const int a=row*Side+col,b=a+1,c=a+Side,d=c+1;
     for(int to:{b,c,d})
      coatScaleDrift=std::max(coatScaleDrift,std::abs(length(lean,a,to)/length(rest,a,to)-1.f));
    }
    const auto legs=keeper::legs(p,lean);
    for(int i=0;i<2;i++){
     const auto& leg=legs[i];
     shinScaleDrift=std::max(shinScaleDrift,std::abs(leg.shinLength-planted[i].shinLength));
     plantedDrift=std::max(plantedDrift,std::hypot(leg.ground.x-planted[i].ground.x,leg.ground.y-planted[i].ground.y));
     const auto inset=keeper::rotate({0.f,-23.f*leg.shinLength},leg.shinAngle);
     const Vector2 seam{leg.ankle.x+inset.x,leg.ankle.y+inset.y};
     checkedShins++;
     rootedShins+=hitBody(p,lean,seam)&&keeper::coverage(leg,0,seam)>.5f;
    }
   }
  }
  report<<"Keeper whole coat scale drift / shin scale drift / planted foot drift: "
        <<coatScaleDrift<<" / "<<shinScaleDrift<<" / "<<plantedDrift<<'\n';
  check(coatScaleDrift<.001f,"keeper preserves paint proportions through the entire coat down to the hem");
  report<<"Keeper shins rooted under the rigid hem: "<<rootedShins<<" / "<<checkedShins<<'\n';
  check(shinScaleDrift<.001f&&plantedDrift<.05f&&rootedShins==checkedShins,
        "keeper keeps feet planted and rigid shins joined to the coat during the punch");
  int plantedRoots=0,rootSamples=0;
  for(int bearing=0;bearing<Facings;bearing+=2)for(int i=0;i<=48;i++){
   const ActorFrame p{3,bearing,clips::Attack,0,.27f,i/48.f,0.f,0.f,{},true};
   const auto mesh=buildSurface(p);
   const auto arm=rightArm(keeper::sleeves(p,mesh));
   const float across=std::cos((bearing+p.residual)*(2.f*PI/Facings));
   const ActorFrame neutral{3,bearing,clips::Walk,0,p.residual,0.f,0.f,0.f};
   const auto point=keeper::pointOnBody(mesh,keeper::sleeveSocket(neutral,-1,across));
   const bool fixed=std::hypot(arm.shoulder.x-point.x,arm.shoulder.y-point.y)<.01f;
   const bool joined=hitBody(p,mesh,arm.shoulder)&&keeper::coverage(arm,0,arm.shoulder)>.6f&&
                     keeper::coverage(arm,0,arm.elbow)>.6f&&keeper::coverage(arm,1,arm.elbow)>.6f;
   rootSamples++;
   plantedRoots+=fixed&&joined;
  }
  report<<"Keeper shoulder pinned to the mantle and linked through the elbow: "
        <<plantedRoots<<" / "<<rootSamples<<'\n';
  check(plantedRoots==rootSamples,"keeper keeps a fixed painted shoulder socket from the first to the last attack pose");
  float elbowStep=0.f,wristStep=0.f;
  for(int bearing=0;bearing<Facings;bearing++){
   auto previous=profileArm(bearing,0.f);
   const float windupTicks=60.f*meleeWindup(BellKeeper),recoveryTicks=60.f*meleeRecovery(BellKeeper);
   for(int tick=1;tick<=int(std::ceil(windupTicks+recoveryTicks));tick++){
    const float linear=tick<=windupTicks?.5f*tick/windupTicks:.5f+.5f*(tick-windupTicks)/recoveryTicks;
    const float phase=keeperPlayback(std::min(1.f,linear));
    const auto arm=profileArm(bearing,phase);
    elbowStep=std::max(elbowStep,std::hypot(arm.elbow.x-previous.elbow.x,arm.elbow.y-previous.elbow.y));
    wristStep=std::max(wristStep,std::hypot(arm.cuff.x-previous.cuff.x,arm.cuff.y-previous.cuff.y));
    previous=arm;
   }
  }
  report<<"Keeper widest per-tick elbow and wrist moves: "<<elbowStep<<" / "<<wristStep<<'\n';
  check(elbowStep<21.f&&wristStep<30.f,"keeper elbow and wrist follow a continuous arc through lift, contact and return");
  bool lowersAlongFlank=true,settlesAtRest=true;
  for(int bearing:{0,7,22,32,48,64,80,96,112,Facings-9}){
   const float yaw=bearing*(2.f*PI/Facings);
   const float side=keeper::strikeSide(std::cos(yaw),std::sin(yaw));
   const ActorFrame idle{3,bearing,clips::Walk,0,0.f,0.f,0.f,0.f};
   const auto rest=rightArm(keeper::sleeves(idle,buildSurface(idle)));
   const auto arm=profileArm(bearing,.990f);
   settlesAtRest&=std::hypot(arm.elbow.x-rest.elbow.x,arm.elbow.y-rest.elbow.y)<.3f&&
                  std::hypot(arm.cuff.x-rest.cuff.x,arm.cuff.y-rest.cuff.y)<.3f;
   if(std::abs(side)<.32f)continue;
   float previous=100.f;
   for(float phase:{.69f,.77f,.85f,.91f}){
    const auto moving=profileArm(bearing,phase);
    const float baseline=rest.elbow.x-rest.shoulder.x;
    const float distance=std::copysign(1.f,side)*(moving.elbow.x-moving.shoulder.x-baseline);
    lowersAlongFlank&=distance>2.f&&distance<previous&&moving.elbow.y-moving.shoulder.y>19.f;
    previous=distance;
   }
  }
  check(lowersAlongFlank,"keeper lowers the elbow on the striking side before bringing the arm in at the hip");
  check(settlesAtRest,"keeper shoulder, elbow and wrist reach the resting pose before the attack ends");
  float largestRecoveryElbow=0.f,largestRecoveryWrist=0.f;
  const float recoveryTicks=60.f*meleeRecovery(BellKeeper);
  for(int bearing=0;bearing<Facings;bearing++){
   auto previous=profileArm(bearing,.50f);
   for(int tick=1;tick<=int(std::ceil(recoveryTicks));tick++){
    const auto arm=profileArm(bearing,keeperPlayback(std::min(1.f,.50f+.50f*tick/recoveryTicks)));
    largestRecoveryElbow=std::max(largestRecoveryElbow,std::hypot(arm.elbow.x-previous.elbow.x,arm.elbow.y-previous.elbow.y));
    largestRecoveryWrist=std::max(largestRecoveryWrist,std::hypot(arm.cuff.x-previous.cuff.x,arm.cuff.y-previous.cuff.y));
    previous=arm;
   }
  }
  report<<"Keeper recovery per-tick maxima in all facings, elbow / wrist: "
        <<largestRecoveryElbow<<" / "<<largestRecoveryWrist<<'\n';
  check(largestRecoveryElbow<21.f&&largestRecoveryWrist<30.f,
        "keeper recovery arcs cannot flip the elbow or wrist between consecutive frames in any facing");
  Enemy keeper{};keeper.type=BellKeeper;
  keeper.windup=.104f*meleeWindup(keeper.type);
  const auto beforeImpact=actorFrame(keeper);
  keeper.windup=0.f;keeper.strike=meleeRecovery(keeper.type);
  const auto atImpact=actorFrame(keeper);
  check(beforeImpact.melee&&beforeImpact.phase>.490f&&beforeImpact.phase<.494f&&
        atImpact.melee&&std::abs(atImpact.phase-.50f)<.0001f&&meleeWindup(keeper.type)*.104f>.11f,
        "keeper's raised fist has over a tenth of a second to descend before damage is applied");
  {
   const auto target=LoadRenderTexture(248,272);
   const auto project=[](Vector2 v){return Vector2{124.f+v.x,238.f+v.y};};
   const auto same=[](Color a,Color b){
    return std::abs(int(a.r)-b.r)<=4&&std::abs(int(a.g)-b.g)<=4&&std::abs(int(a.b)-b.b)<=4;
   };
   const auto paintAt=[](Image image,Vector2 point){
    const float sx=point.x-.5f,sy=point.y-.5f;
    const int x=int(sx),y=int(sy);
    const auto a=GetImageColor(image,x,y),b=GetImageColor(image,x+1,y);
    const auto c=GetImageColor(image,x,y+1),d=GetImageColor(image,x+1,y+1);
    const auto sample=[&](float v,float w,float z,float u){
     return interpolate(interpolate(v,w,sx-x),interpolate(z,u,sx-x),sy-y);
    };
    const auto gray=[](Color ink){return .2126f*ink.r+.7152f*ink.g+.0722f*ink.b;};
    return Vector2{sample(gray(a),gray(b),gray(c),gray(d)),sample(a.a,b.a,c.a,d.a)};
   };
   const auto snapshot=[&](const auto& draw){
    BeginTextureMode(target);ClearBackground(BLANK);
    native_world::beginSourceOver();
    draw();
    EndBlendMode();EndTextureMode();
    Image image=LoadImageFromTexture(target.texture);ImageFlipVertical(&image);
    return image;
   };
   const auto savePlate=[&](Image image,const char* layer,int frame){
    // The world blend gives premultiplied RGB. PNG stores straight alpha.
    auto* pixels=static_cast<Color*>(image.data);
    for(int i=0;i<image.width*image.height;i++){
     auto& pixel=pixels[i];
     if(!pixel.a||pixel.a==255)continue;
     const auto straight=[&](int value){return std::min(255,(value*255+pixel.a/2)/pixel.a);};
     pixel.r=straight(pixel.r);pixel.g=straight(pixel.g);pixel.b=straight(pixel.b);
    }
    return ExportImage(image,(keeperPlates/layer/TextFormat("%03d.png",frame)).string().c_str());
   };
   if(!keeperPlates.empty()){
    fs::create_directories(keeperPlates/"tulow-i-dzwon");
    fs::create_directories(keeperPlates/"ramie");
   }
   bool attached=target.id!=0,visible=attached,saved=attached;
   bool matchedStart=attached,matchedEnd=attached,brushStaysLocal=attached;
   int startPixels=0,endPixels=0,liftingMoss=0,settlingMoss=0,uncoveredEdge=0,coveredEdge=0;
   std::array<int,2> dividedSleeve{};
   int visibleShoulder=0,shoulderSamples=0;
   int sewnRoot=0,coveredRoot=0;
   int sleevePixels=0,coatPixels=0,bronzePixels=0,sleeveHidden=0,coatHidden=0,bronzeHidden=0;
   int coatDetailSamples=0;
   float restDetail=0.f,contactDetail=0.f;
   const float windup=meleeWindup(BellKeeper),recovery=meleeRecovery(BellKeeper);
   const int samples=1+int(std::ceil(30.f*(windup+recovery)));
   const int contactFrame=int(std::ceil(30.f*windup));
   if(target.id)for(int bearing:{0,7,16,22,32,48,55,64,80,96,112,Facings-9})
    for(int frame=0;frame<samples;frame++){
     const float time=frame/30.f;
     const float linear=time<windup?.5f*time/windup:.5f+.5f*(time-windup)/recovery;
     const float phase=keeperPlayback(std::min(1.f,linear));
     const ActorFrame p{3,bearing,clips::Attack,0,0.f,phase,0.f,0.f,{},true};
     const auto mesh=buildSurface(p);
     const auto arm=rightArm(keeper::sleeves(p,mesh));
     if(phase>=.14f&&phase<=.56f)
      attached&=hitBody(p,mesh,arm.shoulder)&&keeper::coverage(arm,0,arm.shoulder)>.6f&&
                keeper::coverage(arm,0,arm.elbow)>.6f&&keeper::coverage(arm,1,arm.elbow)>.6f;
     const auto bell=keeper::bellPose(p,mesh);
     const auto lamp=project(bell.anchor);
     const auto lifting=keeperMantle(phase);
     const auto paintBody=[&](bool move){
      const float yaw=bearing*(2.f*PI/Facings),across=std::cos(yaw);
      const auto left=keeper::sleeveSocket(p,1,across),right=keeper::sleeveSocket(p,-1,across);
      auto leaves=keeper::gaitFoliage(p,keeper::sleeves(p,mesh),{across,std::sin(yaw)},project);
      if(!move){leaves.motion.x=leaves.motion.y=0.f;leaves.tips={};leaves.grassSide=0.f;}
      for(int pass:{-1,1}){
       beginInk(p,0,{lamp.x,lamp.y,bell.angle,1.f},{bell.heading,1.f,bell.opening},bell.cloak,
                pass,{left.x,left.y,right.x,right.y},leaves);
       drawSurface(p,mesh,WHITE,project);EndShaderMode();
      }
      if(move&&leaves.grassSide!=0.f)drawShoulderGrass(p,arm,WHITE,std::abs(leaves.grassSide),project);
     };
     Image sleeve=snapshot([&]{drawStrikeSleeve(arm,WHITE,0,project);});
     Image formed=snapshot([&]{drawLayers(p,mesh,WHITE,0,project);});
     Image body=snapshot([&]{paintBody(false);});
     if(frame==contactFrame){
      ActorFrame idle=p;idle.phase=0.f;
      const auto rest=buildSurface(idle);
      const auto coat=[&](const ActorFrame& pose,const Surface& shape){
       return snapshot([&]{
        beginInk(pose,0,{},{},{});
        drawSurface(pose,shape,WHITE,project);EndShaderMode();
       });
      };
      const Image before=coat(idle,rest),after=coat(p,mesh);
      for(float y=97.f;y<=132.f;y+=3.f)for(float x=52.f;x<=151.f;x+=3.f){
       const auto color=[&](Image image,const Surface& shape,Vector2 uv){
        return paintAt(image,project(keeper::pointOnBody(shape,uv)));
       };
       const auto a=color(before,rest,{x,y}),b=color(after,mesh,{x,y});
       for(Vector2 uv:{Vector2{x+3.f,y},Vector2{x,y+3.f}}){
        const auto c=color(before,rest,uv),d=color(after,mesh,uv);
        if(std::min({a.y,b.y,c.y,d.y})<250.f)continue;
        restDetail+=std::abs(a.x-c.x);
        contactDetail+=std::abs(b.x-d.x);
        coatDetailSamples++;
       }
      }
      UnloadImage(before);UnloadImage(after);
     }
     if(frame==0||frame==samples-1){
      auto& matches=frame==0?matchedStart:matchedEnd;
      auto& pixels=frame==0?startPixels:endPixels;
      ActorFrame idle=p;idle.clip=clips::Walk;idle.melee=false;idle.phase=0.f;
      const auto restingMesh=buildSurface(idle);
      Image rest=snapshot([&]{drawLayers(idle,restingMesh,WHITE,0,project);});
      for(int y=0;y<rest.height;y++)for(int x=0;x<rest.width;x++){
       const auto a=GetImageColor(rest,x,y),b=GetImageColor(formed,x,y);
       matches&=a.a==b.a&&same(a,b);
       pixels+=a.a>240;
      }
      UnloadImage(rest);
     }
     const bool settling=phase>.65f;
     if(bearing==7&&lifting.brush_moss>(settling?.48f:.85f)){
      auto& moved=settling?settlingMoss:liftingMoss;
      const auto root=project(arm.shoulder);
      Image swept=snapshot([&]{paintBody(true);});
      for(int y=0;y<swept.height;y++)for(int x=0;x<swept.width;x++){
       const auto a=GetImageColor(body,x,y),b=GetImageColor(swept,x,y);
       const float r=std::hypot(x+.5f-root.x,y+.5f-root.y);
       brushStaysLocal&=r<45.f||(a.a==b.a&&same(a,b));
       moved+=a.a>250&&b.a>250&&!same(a,b);
      }
      UnloadImage(swept);
     }
     const auto hand=project(arm.cuff);
     Image grass{},distal{};
     if(lifting.expose_sleeve>=1.f){
      grass=snapshot([&]{
       drawLayers(p,mesh,WHITE,0,project,CoatView::ShoulderYoke);
       if(keeper::shoulderGrass.id)drawShoulderGrass(p,arm,WHITE,keeper::grassLift(arm),project);
      });
      distal=snapshot([&]{drawStrikeSleeve(arm,WHITE,0,project,1.f,BarkSection::Swing);});
     }
     const auto grassInFront=[&](int x,int y){
      return grass.data&&GetImageColor(grass,x,y).a>1&&GetImageColor(distal,x,y).a<252;
     };
     if(phase>=.50f&&lifting.expose_sleeve>=1.f){
      Image beneath=snapshot([&]{drawLayers(p,mesh,WHITE,0,project,CoatView::UnderSleeve);});
      const auto shoulder=project(arm.shoulder);
      const float radius=melee_data::KeeperStrikeShoulderShade[1];
      const int pad=int(std::ceil(radius));
      for(int y=int(shoulder.y)-pad;y<=int(shoulder.y)+pad;y++)
       for(int x=int(shoulder.x)-pad;x<=int(shoulder.x)+pad;x++){
        if(std::hypot(x+.5f-shoulder.x,y+.5f-shoulder.y)>=radius)continue;
        const Vector2 at{x+.5f-124.f,y+.5f-238.f};
        if(keeper::coverage(arm,0,at)<.99f||GetImageColor(body,x,y).a<252)continue;
        const auto ink=GetImageColor(sleeve,x,y);
        const auto actual=GetImageColor(formed,x,y);
        if(ink.a<=2&&std::hypot(x+.5f-shoulder.x,y+.5f-shoulder.y)<7.f){
         const auto coat=GetImageColor(beneath,x,y);
         sewnRoot++;
         coveredRoot+=actual.a>=252&&same(actual,coat);
        }
        if(ink.a<252||grassInFront(x,y))continue;
        shoulderSamples++;
        visibleShoulder+=same(ink,actual);
       }
      UnloadImage(beneath);
     }
     int visibleHand=0;
     for(int y=0;y<sleeve.height;y++)for(int x=0;x<sleeve.width;x++){
      const auto ink=GetImageColor(sleeve,x,y);
      if(ink.a<252)continue;
      const auto actual=GetImageColor(formed,x,y);
      const bool kept=same(ink,actual);
      if(lifting.expose_sleeve<1.f){
       const auto coat=GetImageColor(body,x,y);
       if(lifting.expose_sleeve>.12f&&lifting.expose_sleeve<.85f&&
          coat.a>=252&&!kept&&!same(actual,coat))
        (settling?coveredEdge:uncoveredEdge)++;
       continue;
      }
      if(grassInFront(x,y))continue;
      sleevePixels++;sleeveHidden+=!kept;
      if(kept&&std::abs(x+.5f-hand.x)<5.f&&std::abs(y+.5f-hand.y)<5.f)visibleHand++;
      if(GetImageColor(body,x,y).a<252)continue;
      const Vector2 at{x+.5f-124.f,y+.5f-238.f};
      const float metal=visibleBellAlpha(p,mesh,bell,at);
      if(metal>.9f){
       bronzePixels++;bronzeHidden+=!kept;
      }else if(metal<.01f){
       coatPixels++;coatHidden+=!kept;
      }
     }
     if(bearing<=22&&phase>=(bearing<=7?.22f:.418f)&&phase<=.492f){
      if(visibleHand<8)report<<"Keeper overhead fist obscured at "<<bearing<<", "<<phase<<": "<<visibleHand<<'\n';
      visible&=visibleHand>=8;
     }
     if(bearing==7){
      Image top=snapshot([&]{
       if(lifting.expose_sleeve>0.f)drawStrikeSleeve(arm,WHITE,0,project,lifting.expose_sleeve);
      });
      if(lifting.expose_sleeve>.12f&&lifting.expose_sleeve<.85f){
       int visibleInk=0,hiddenInk=0;
       for(int y=0;y<top.height;y++)for(int x=0;x<top.width;x++){
        if(GetImageColor(sleeve,x,y).a<250)continue;
        const auto alpha=GetImageColor(top,x,y).a;
        visibleInk+=alpha>245;
        hiddenInk+=alpha<10;
       }
       dividedSleeve[settling]+=visibleInk>20&&hiddenInk>20;
      }
      if(!keeperPlates.empty()){
       Image under=snapshot([&]{drawLayers(p,mesh,WHITE,0,project,CoatView::UnderSleeve);});
       saved&=savePlate(under,"tulow-i-dzwon",frame);
       saved&=savePlate(top,"ramie",frame);
       UnloadImage(under);
      }
      UnloadImage(top);
     }
     if(grass.data){UnloadImage(grass);UnloadImage(distal);}
     UnloadImage(body);UnloadImage(sleeve);UnloadImage(formed);
    }
   // Stationary poses also match when both clips omit the walking yoke.
   // Check the *moving* handoff in the rendered sprite on both shoulders.
   int newFringe=0;
   if(target.id)for(int facing:{25,32,39,96})for(float step:{0.f,.5f}){
    ActorFrame p{3,facing,clips::Walk,int(step*clips::Frames),0.f,step,step,1.f};
    const auto mesh=buildSurface(p);
    const auto before=snapshot([&]{drawLayers(p,mesh,WHITE,0,project);});
    const auto sockets=keeper::sleeves(p,mesh);
    p.clip=clips::Attack;p.melee=true;p.frame=0;p.phase=0.f;
    p.stepInPhase=step;p.stepInWeight=1.f;
    for(int hand:{KeeperRightHand,KeeperLeftHand}){
     p.punchSide=hand;
     const auto raised=buildSurface(p);
     const auto after=snapshot([&]{drawLayers(p,raised,WHITE,0,project);});
     for(const auto& arm:sockets){
      const auto pivot=project(arm.shoulder);
      int added=0;
      for(int y=int(pivot.y)-16;y<=int(pivot.y)+10;y++)for(int x=int(pivot.x)-21;x<=int(pivot.x)+21;x++){
       const auto a=GetImageColor(before,x,y),b=GetImageColor(after,x,y);
       added+=a.a<80&&b.a>160&&b.g>b.r+6&&b.g>1.3f*b.b;
      }
      newFringe=std::max(newFringe,added);
     }
     UnloadImage(after);
    }
    UnloadImage(before);
   }
   report<<"Keeper largest new patch of moss above either shoulder on the first frame: "<<newFringe<<" px\n";
   check(target.id&&newFringe<=4,"stepping into a punch does not sprout a new layer of moss");
   int minKnuckles=1000,leastView=0,leastSide=0;
   float leastPhase=0.f;
   if(target.id)for(int hand:{KeeperRightHand,KeeperLeftHand})
    for(int view:{0,7,16,24,32,48,64,76,88,96,108,120}){
     for(int tick=0;tick<=18;tick++){
      ActorFrame p{3,view,clips::Attack,0,.5f,interpolate(.05f,melee_data::KeeperStrikeSwingStart,tick/18.f),0.f,0.f,{},true};
      p.punchSide=hand;
      const auto mesh=buildSurface(p);
      const auto both=keeper::sleeves(p,mesh);
      const auto& arm=both[both[0].side!=hand];
      const auto at=project(arm.cuff);
      Image isolate=snapshot([&]{drawStrikeSleeve(arm,WHITE,0,project);});
      Image actor=snapshot([&]{drawLayers(p,mesh,WHITE,0,project);});
      int kept=0;
      for(int y=int(at.y)-7;y<=int(at.y)+7;y++)for(int x=int(at.x)-7;x<=int(at.x)+7;x++){
       const auto ink=GetImageColor(isolate,x,y),shown=GetImageColor(actor,x,y);
       kept+=ink.a>245&&shown.a>245&&same(ink,shown);
      }
      if(kept<minKnuckles){minKnuckles=kept;leastView=view;leastSide=hand;leastPhase=p.phase;}
      UnloadImage(isolate);UnloadImage(actor);
     }
    }
   report<<"Keeper minimum visible knuckle pixels throughout either lift: "<<minKnuckles
         <<" at "<<leastView<<", "<<leastSide<<", "<<leastPhase<<'\n';
   check(target.id&&minKnuckles>=12,"both fists remain painted in front from the early lift through the overhead guard");
   // Follow the painted centre of each link across the actual opaque chest.
   // This reference uses the whole sleeve and its joints, independently of
   // where the renderer divides the arm between the collar and foreground.
   std::array<int,2> upperContact{},foreContact{},coveredContact{};
   float leastOutside=1000.f,wristError=0.f;
   if(target.id)for(int hand:{KeeperRightHand,KeeperLeftHand})for(bool frontal:{true,false}){
    const int view=frontal?32:(hand==KeeperRightHand?23:41);
    for(float phase:{.496f,.4985f,.50f,.524f,.559f,.592f}){
     ActorFrame p{3,view,clips::Attack,0,-hand*.32f,phase,0.f,0.f,{},true};
     p.punchSide=hand;p.punchArc=frontal?-1:1;
     p.punchAim={-hand*(frontal?.9f:36.f),frontal?-22.5f:-25.2f};
     const auto mesh=buildSurface(p);const auto both=keeper::sleeves(p,mesh);
     const auto& arm=both[both[0].side!=hand];
     const auto root=project(arm.shoulder),elbow=project(arm.elbow),fist=project(arm.cuff);
     const int side=hand==KeeperLeftHand;
     if(phase==.50f){
      const Vector2 span{fist.x-root.x,fist.y-root.y},aim{p.punchAim.x-arm.shoulder.x,p.punchAim.y-arm.shoulder.y};
      const float len=std::max(.01f,std::hypot(span.x,span.y)),cap=std::min(1.f,83.f/std::hypot(aim.x,aim.y));
      leastOutside=std::min(leastOutside,hand*((elbow.x-root.x)*span.y-(elbow.y-root.y)*span.x)/len);
      wristError=std::max(wristError,std::hypot(span.x-cap*aim.x,span.y-cap*aim.y));
     }
     const auto intact=snapshot([&]{drawStrikeSleeve(arm,WHITE,0,project);});
     const auto torso=snapshot([&]{beginInk(p,0,{},{},{});drawSurface(p,mesh,WHITE,project);EndShaderMode();});
     const auto beneath=snapshot([&]{drawLayers(p,mesh,WHITE,0,project,CoatView::WithoutStrikeGrass);});
     const auto turf=snapshot([&]{drawShoulderGrass(p,arm,WHITE,keeper::grassLift(arm),project);});
     const auto actor=snapshot([&]{drawLayers(p,mesh,WHITE,0,project);});
     const auto checkLink=[&](Vector2 a,Vector2 b,float start,float end,int& samples){
      const float dx=b.x-a.x,dy=b.y-a.y,length=std::max(.01f,std::hypot(dx,dy));
      for(int y=int(std::min(a.y,b.y))-3;y<=int(std::max(a.y,b.y))+3;y++)
       for(int x=int(std::min(a.x,b.x))-3;x<=int(std::max(a.x,b.x))+3;x++){
        const float u=x+.5f-a.x,v=y+.5f-a.y,along=(dx*u+dy*v)/(length*length);
        if(along<start||along>end||std::abs(dy*u-dx*v)>3.f*length)continue;
        const auto bark=GetImageColor(intact,x,y);
        if(bark.a<254||GetImageColor(torso,x,y).a<252)continue;
        samples++;
        const bool chestHidesArm=!same(bark,GetImageColor(beneath,x,y));
        const bool clearOfGrass=GetImageColor(turf,x,y).a<=1;
        coveredContact[side]+=chestHidesArm||(clearOfGrass&&!same(bark,GetImageColor(actor,x,y)));
       }
     };
     checkLink(root,elbow,.67f,.96f,upperContact[side]);
     checkLink(elbow,fist,.08f,.82f,foreContact[side]);
     for(auto im:{intact,torso,beneath,turf,actor})UnloadImage(im);
    }
   }
   report<<"Keeper player-aimed strike over chest, upper arm / forearm / hidden pixels (right, left): "
         <<upperContact[0]<<", "<<upperContact[1]<<" / "<<foreContact[0]<<", "<<foreContact[1]
         <<" / "<<coveredContact[0]<<", "<<coveredContact[1]<<'\n';
   check(target.id&&std::min(upperContact[0],upperContact[1])>100&&std::min(foreContact[0],foreContact[1])>100
         &&coveredContact[0]==0&&coveredContact[1]==0,
         "both striking elbows and forearms stay in front wherever they cross the opaque chest during contact");
   report<<"Keeper signed elbow clearance / maximum aimed cuff error at impact: "<<leastOutside<<" / "<<wristError<<" px\n";
   check(leastOutside>8.5f&&wristError<.03f,"both aimed fists reach the player with the elbow kept to its own side");
   // Compare the moving fringe with the same coat and paused moss. The crown
   // preserves its pigment away from the contact. At the arm, look for a
   // lifted rim covering bark above the resting outline.
   std::array<int,2> heldPixels{},pierced{},onBiceps{},throughPad{},crownPixels{},crownErrors{};
   std::array<int,2> rimOverSkin{},rimPierced{};
   if(target.id)for(int hand:{KeeperRightHand,KeeperLeftHand})for(bool frontal:{true,false}){
    const int view=frontal?32:(hand==KeeperRightHand?23:41);
    for(float phase:{.16f,.20f,.24f,.28f,.31f,.336f,.381f,.422f,.463f,.4933f,.496f,.50f,.524f,.559f,.606f}){
     ActorFrame p{3,view,clips::Attack,0,-hand*.32f,phase,0.f,0.f,{},true};
     p.punchSide=hand;p.punchArc=frontal?-1:1;
     p.punchAim={-hand*(frontal?.9f:36.f),frontal?-22.5f:-25.2f};
     const auto mesh=buildSurface(p);const auto both=keeper::sleeves(p,mesh);
     const auto& arm=both[both[0].side!=hand];auto hanging=arm;hanging.mossPressure=hanging.tipPressure=0.f;
     const auto base=snapshot([&]{drawShoulderGrass(p,hanging,WHITE,1.f,project);});
     const auto held=snapshot([&]{drawShoulderGrass(p,arm,WHITE,1.f,project);});
     const auto bark=snapshot([&]{drawStrikeSleeve(arm,WHITE,0,project);});
     const auto model=snapshot([&]{drawLayers(p,mesh,WHITE,0,project);});
     const auto root=project(arm.shoulder),elbow=project(arm.elbow),fist=project(arm.cuff);
     const auto contact=keeper::mossContact(arm);
     const Vector2 upper{elbow.x-root.x,elbow.y-root.y},fore{fist.x-elbow.x,fist.y-elbow.y};
     const float upperLength=std::max(.01f,std::hypot(upper.x,upper.y)),foreSquared=std::max(.01f,fore.x*fore.x+fore.y*fore.y);
     const int side=hand==KeeperLeftHand;
     for(int y=int(root.y)-52;y<int(root.y)+54;y++)for(int x=int(root.x)-55;x<int(root.x)+56;x++){
      const auto old=GetImageColor(base,x,y),moss=GetImageColor(held,x,y),skin=GetImageColor(bark,x,y);
      const auto local=keeper::grassLocal(arm,{x+.5f-124.f,y+.5f-238.f});
      const float raise=keeper::rimLift(contact.rim,local.x);
      if(local.y+keeper::GrassOrigin.y<18.5f&&old.a>=245&&raise<.01f){
       crownPixels[side]++;
       crownErrors[side]+=!same(old,moss);
      }
      if(moss.a<254||skin.a<253||same(moss,skin))continue;
      const float dx=x+.5f-root.x,dy=y+.5f-root.y;
      if(phase<.48f){
       if(raise>2.f&&local.y+keeper::GrassOrigin.y+raise<20.f&&old.a<120){
        rimOverSkin[side]++;
        rimPierced[side]+=!same(moss,GetImageColor(model,x,y));
       }
       // Include a new blade covering a patch previously held down by
       // another blade, as well as silhouette pixels newly laid over bark.
       if((old.a>=192&&same(old,moss))||std::hypot(dx,dy)<7.f||local.y+keeper::GrassOrigin.y<=20.f)continue;
       heldPixels[side]++;pierced[side]+=!same(moss,GetImageColor(model,x,y));
      }else{
       const float along=(dx*upper.x+dy*upper.y)/(upperLength*upperLength);
       if(along<.20f||along>.55f||std::abs(dx*upper.y-dy*upper.x)>5.f*upperLength)continue;
       const float ux=x+.5f-elbow.x,uy=y+.5f-elbow.y;
       const float nearest=std::clamp((ux*fore.x+uy*fore.y)/foreSquared,0.f,1.f);
       if(std::hypot(ux-nearest*fore.x,uy-nearest*fore.y)<11.f)continue;
       onBiceps[side]++;throughPad[side]+=!same(moss,GetImageColor(model,x,y));
      }
     }
     for(auto im:{base,held,bark,model})UnloadImage(im);
    }
   }
   report<<"Keeper untouched crown pixels (right, left) / moved pixels: "
         <<crownPixels[0]<<", "<<crownPixels[1]<<" / "<<crownErrors[0]<<", "<<crownErrors[1]<<'\n';
   check(target.id&&std::min(crownPixels[0],crownPixels[1])>300&&crownErrors[0]==0&&crownErrors[1]==0,
         "the unpressed part of the crown retains the original paint while the nearby edge rises");
   report<<"Keeper lifted rim over the visible upper sleeve (right, left) / pierced samples: "
         <<rimOverSkin[0]<<", "<<rimOverSkin[1]<<" / "<<rimPierced[0]<<", "<<rimPierced[1]<<'\n';
   check(target.id&&std::min(rimOverSkin[0],rimOverSkin[1])>25&&rimPierced[0]==0&&rimPierced[1]==0,
         "the visibly raised moss rim stays on top of the arm above its resting outline");
   report<<"Keeper newly covered skin under flexed leaves (right, left) / pierced samples: "
         <<heldPixels[0]<<", "<<heldPixels[1]<<" / "<<pierced[0]<<", "<<pierced[1]<<'\n';
   check(target.id&&std::min(heldPixels[0],heldPixels[1])>35&&pierced[0]==0&&pierced[1]==0,
         "painted leaf tips rise and stay above the sleeve where it pushes them aside");
   report<<"Keeper supported moss over descending biceps (right, left) / pierced samples: "<<onBiceps[0]<<", "<<onBiceps[1]
         <<" / "<<throughPad[0]<<", "<<throughPad[1]<<'\n';
   check(target.id&&std::min(onBiceps[0],onBiceps[1])>50&&throughPad[0]==0&&throughPad[1]==0,
         "both upper arms remain underneath the supported moss as the fist descends and reaches its target");
   // Read pixels from the assembled actor. The same opaque piece of bark must be
   // behind an actual grass blade, then become visible when that blade moves aside.
   std::array<int,2> covered{},revealed{},wrong{},contactCover{},contactOpen{};
   std::array<int,2> earlyCover{},elbowCover{},featherCover{};
   std::array<float,2> elbowLift{};
   int throughTurf=0;
   std::array<int,2> yokeSamples{},yokeEdgeSamples{},yokeLeaks{};
   std::array<int,2> bellUnderGrass{},bellRecoloured{};
   std::array<int,2> chestSamples{},chestCrossings{},chestLeaks{};
   const auto hem=keeper::shoulderHem.id?LoadImageFromTexture(keeper::shoulderHem):Image{};
   float stitchDrift=0.f,collarDrift=0.f;
   int grassEdgeChecks=0,grassEdgeErrors=0;
   if(target.id&&keeper::shoulderGrass.id)for(int hand:{KeeperLeftHand,KeeperRightHand})
    for(int view:{0,9,24,30,32,34,46,64,78,96,118})for(float phase:{.012f,.032f,.058f,.088f,.12f,.18f,.31f,.36f,.38f,.403f,.42f,.46f,.48f,.49f,.50f,.56f,.68f,.78f,.91f}){
     ActorFrame p{3,view,clips::Attack,0,.0f,phase,0.f,0.f,{},true};p.punchSide=hand;
     const auto mesh=buildSurface(p);const auto both=keeper::sleeves(p,mesh);
     const auto& arm=both[both[0].side!=hand];
     const float front=keeperMantle(phase).expose_sleeve;
     const float weight=keeper::grassLift(arm);
     Image assembled=snapshot([&]{drawLayers(p,mesh,WHITE,0,project);});
     const auto barkUnderGrass=[&](float exposure){
      drawStrikeSleeve(arm,WHITE,0,project,exposure,BarkSection::Shoulder);
      drawStrikeSleeve(arm,WHITE,0,project,exposure,BarkSection::AgainstGrass);
     };
     Image shoulder=snapshot([&]{barkUnderGrass(front);});
     Image forearm=snapshot([&]{drawStrikeSleeve(arm,WHITE,0,project,front,BarkSection::Swing);});
     Image open=snapshot([&]{drawShoulderGrass(p,arm,WHITE,weight,project);});
     auto relaxed=arm;relaxed.mossPressure=relaxed.tipPressure=0.f;
     Image closed=snapshot([&]{drawShoulderGrass(p,relaxed,WHITE,weight,project);});
     const auto socket=project(arm.shoulder);const int side=hand==KeeperLeftHand;
     if(hem.data&&weight==1.f&&std::abs(arm.outward)>.55f){
      constexpr float zoom=2.5f;
      const auto close=[&](Vector2 at){return Vector2{124.f+zoom*(at.x-arm.shoulder.x),136.f+zoom*(at.y-arm.shoulder.y)};};
      const auto binding=keeper::shoulderHem;keeper::shoulderHem={};
      const Image free=snapshot([&]{drawShoulderGrass(p,arm,WHITE,weight,close);});
      keeper::shoulderHem=binding;
      const Image folded=snapshot([&]{drawShoulderGrass(p,arm,WHITE,weight,close);});
      const Image resting=snapshot([&]{drawShoulderGrass(p,relaxed,WHITE,weight,close);});
      const Image chest=snapshot([&]{drawLayers(p,mesh,WHITE,0,close,CoatView::WithoutStrikeGrass);});
      const Image model=snapshot([&]{drawLayers(p,mesh,WHITE,0,close);});
      const float coatAngle=std::atan2(arm.coatAxis.y,arm.coatAxis.x);
      const int column=side*keeper::PartViews+arm.view;
      for(int y=34;y<231;y++)for(int x=22;x<229;x++){
       if(GetImageColor(resting,x,y).a>0)continue;
       const Vector2 offset{(x+.5f-124.f)/zoom,(y+.5f-136.f)/zoom};
       const Vector2 at{arm.shoulder.x+offset.x,arm.shoulder.y+offset.y};
       if(bodyCoverage(p,mesh,at)<.999f)continue;
       const auto delta=keeper::rotate(offset,-coatAngle);
       const auto local=Vector2{delta.x+keeper::GrassOrigin.x,delta.y+keeper::GrassOrigin.y};
       // Demand clearance on both sides of the filtered texel; inspect only the
       // stationary chest well inside the hem, clear of its translucent fringe.
       const auto limits=[&](float t,int d){return GetImageColor(hem,column,std::clamp(int(std::floor(t-.5f))+d,0,63));};
       const auto row0=limits(local.y,0),row1=limits(local.y,1);
       const float medial=arm.outward>0?std::min(row0.r,row1.r)*.25f-local.x:
                                           local.x-std::max(row0.g,row1.g)*.25f;
       const float above=std::min(limits(local.x,0).b,limits(local.x,1).b)*.25f-local.y;
       if(std::max(medial,above)<3.f)continue;
       chestSamples[side]++;
       chestCrossings[side]+=GetImageColor(free,x,y).a>=40;
       chestLeaks[side]+=GetImageColor(folded,x,y).a>1||!same(GetImageColor(model,x,y),GetImageColor(chest,x,y));
      }
      for(auto image:{free,folded,resting,chest,model})UnloadImage(image);
     }
     Image intact=snapshot([&]{barkUnderGrass(1.f);});
     if(weight>.5f&&(view==24||view==32||view==46)){
      const auto metal=keeper::bellPose(p,mesh);
      const auto lamp=project(metal.anchor);
      const auto original=snapshot([&]{
       beginInk(p,0,{lamp.x,lamp.y,metal.angle,1.f},{metal.heading,1.f,metal.opening},metal.cloak);
       drawSurface(p,mesh,WHITE,project);EndShaderMode();
      });
      for(int y=int(lamp.y)-5;y<=int(lamp.y)+35;y++)for(int x=int(lamp.x)-21;x<=int(lamp.x)+21;x++){
       const Vector2 at{x+.5f-124.f,y+.5f-238.f};
       if(keeper::bellAlpha(metal,at)<.999f||keeper::grassCoverage(arm,at)<.65f)continue;
       Vector2 cell{};bodyCoverage(p,mesh,at,&cell);
       if(keeper::bellInFront(metal,cell)<1.f)continue;
       if(GetImageColor(intact,x,y).a||GetImageColor(forearm,x,y).a)continue;
       const auto& other=both[both[0].side==hand];
       if(keeper::coverage(other,0,at)>.001f||keeper::coverage(other,1,at)>.001f)continue;
       bellUnderGrass[side]++;
       bellRecoloured[side]+=!same(GetImageColor(assembled,x,y),GetImageColor(original,x,y));
      }
      UnloadImage(original);
     }
     Image yoke=snapshot([&]{drawLayers(p,mesh,WHITE,0,project,CoatView::ShoulderYoke);});
     Image fringe=snapshot([&]{
      drawStrikeSleeve(arm,WHITE,0,project,front,BarkSection::Shoulder);
      drawLayers(p,mesh,WHITE,0,project,CoatView::ShoulderYoke);
      drawStrikeSleeve(arm,WHITE,0,project,front,BarkSection::AgainstGrass);
      drawShoulderGrass(p,arm,WHITE,weight,project);
     });
     if(view>=30&&view<=34&&front>=1.f)for(int arc:{-1,1}){
      // Resolve individual fibres even where a frontal arm exposes less than one
      // model texel. Cover both locked rails, including an attack restored from a save.
      auto strike=p;strike.punchArc=arc;
      const auto sleeves=keeper::sleeves(strike,mesh);
      const auto& active=sleeves[sleeves[0].side!=hand];
      const auto close=[&](Vector2 at){return Vector2{124.f+3.f*(at.x-active.shoulder.x),136.f+3.f*(at.y-active.shoulder.y)};};
      const auto coat=snapshot([&]{beginInk(strike,0,{},{},{});drawSurface(strike,mesh,WHITE,close);EndShaderMode();});
      const auto ridge=snapshot([&]{drawLayers(strike,mesh,WHITE,0,close,CoatView::ShoulderYoke);});
      const auto skin=snapshot([&]{drawStrikeSleeve(active,WHITE,0,close,front,BarkSection::Shoulder);});
      const auto foreground=snapshot([&]{
       drawStrikeSleeve(active,WHITE,0,close,front,BarkSection::AgainstGrass);
       drawShoulderGrass(strike,active,WHITE,weight,close);
       drawStrikeSleeve(active,WHITE,0,close,front,BarkSection::Swing);
      });
      const auto actor=snapshot([&]{drawLayers(strike,mesh,WHITE,0,close);});
      for(int y=25;y<112;y++)for(int x=55;x<=193;x++){
       const int alpha=GetImageColor(ridge,x,y).a;
       if(alpha<24||GetImageColor(foreground,x,y).a>1)continue;
       const auto original=GetImageColor(coat,x,y),bark=GetImageColor(skin,x,y);
       if(bark.a<254||original.a<254||same(bark,original))continue;
       const auto mix=[&](int a,int b){return static_cast<unsigned char>((a*(255-alpha)+b*alpha+127)/255);};
       const Color expected{mix(bark.r,original.r),mix(bark.g,original.g),mix(bark.b,original.b),255};
       (alpha>=254?yokeSamples:yokeEdgeSamples)[side]++;
       yokeLeaks[side]+=!same(GetImageColor(actor,x,y),expected);
      }
      for(auto image:{coat,ridge,skin,foreground,actor})UnloadImage(image);
     }
     auto low=arm;low.elbow={arm.shoulder.x,arm.shoulder.y+35.f};low.cuff={arm.shoulder.x,arm.shoulder.y+69.f};
     for(int layer:keeper::GrassCover){
      const auto card=keeper::grassCard(arm,layer);
      for(std::size_t row=0;row<keeper::GrassRows.size();row++){
       const float shift=std::hypot(card.ribs[row].x,card.ribs[row].y-keeper::GrassRows[row]);
       if(layer==3)collarDrift=std::max(collarDrift,shift);
       else if(keeper::GrassRows[row]<=20.f)stitchDrift=std::max(stitchDrift,shift);
      }
      if(layer!=3){
       const auto lowered=keeper::grassCard(low,layer);
       elbowLift[side]=std::max(elbowLift[side],std::hypot(card.ribs[6].x-lowered.ribs[6].x,card.ribs[6].y-lowered.ribs[6].y));
      }
     }
     if(phase==.50f){
      const auto shadow=snapshot([&]{drawLayers(p,mesh,WHITE,2,project);});
      const auto highlight=snapshot([&]{drawLayers(p,mesh,WHITE,1,project);});
      for(int y=int(socket.y)-31;y<int(socket.y)+32;y+=2)for(int x=int(socket.x)-41;x<int(socket.x)+42;x+=2){
       if(GetImageColor(open,x,y).a<254)continue;
       const Vector2 at{x+.5f-124.f,y+.5f-238.f};
       if(bodyCoverage(p,mesh,at)>.15f||keeper::coverage(arm,0,at)>.15f||keeper::coverage(arm,1,at)>.15f)continue;
       grassEdgeChecks++;
       grassEdgeErrors+=!hit(p,mesh,at)||GetImageColor(shadow,x,y).a<245||GetImageColor(highlight,x,y).a<245;
      }
      UnloadImage(shadow);UnloadImage(highlight);
     }
     for(int y=int(socket.y)-20;y<=int(socket.y)+25;y++)for(int x=int(socket.x)-23;x<=int(socket.x)+23;x++){
      const auto bark=GetImageColor(shoulder,x,y),blade=GetImageColor(open,x,y),old=GetImageColor(closed,x,y);
      if(GetImageColor(forearm,x,y).a>1)continue;
      const auto actual=GetImageColor(assembled,x,y);
      const auto solid=GetImageColor(intact,x,y);
      if(solid.a>=254&&blade.a>=254&&!same(blade,solid)){
       if(phase<=.12f)earlyCover[side]++;
       const auto elbow=project(arm.elbow);
       if(std::hypot(x+.5f-elbow.x,y+.5f-elbow.y)<14.f)elbowCover[side]++;
       throughTurf+=!same(actual,blade);
      }
      if(bark.a<254)continue;
      if(blade.a>=24&&blade.a<=230){
       featherCover[side]++;
       throughTurf+=!same(actual,GetImageColor(fringe,x,y));
      }
      if(blade.a>=254&&!same(blade,bark)){
       covered[side]++;contactCover[side]+=phase==.50f;wrong[side]+=!same(actual,blade);
      }
      if(blade.a<=1&&GetImageColor(yoke,x,y).a<=1&&old.a>=254&&!same(old,bark)){
       revealed[side]++;contactOpen[side]+=phase==.50f;wrong[side]+=!same(actual,bark);
      }
     }
     for(auto im:{assembled,shoulder,forearm,open,closed,intact,fringe,yoke})UnloadImage(im);
    }
   report<<"Keeper frontal ridge samples over solid bark / soft edges / wrong pixels (right, left): "
         <<yokeSamples[0]<<", "<<yokeSamples[1]<<" / "<<yokeEdgeSamples[0]<<", "<<yokeEdgeSamples[1]<<" / "
         <<yokeLeaks[0]<<", "<<yokeLeaks[1]<<'\n';
   if(hem.data)UnloadImage(hem);
   report<<"Keeper fixed chest samples / attempted crossings / leaked paint (right, left): "
         <<chestSamples[0]<<", "<<chestSamples[1]<<" / "<<chestCrossings[0]<<", "<<chestCrossings[1]
         <<" / "<<chestLeaks[0]<<", "<<chestLeaks[1]<<'\n';
   check(std::min(chestSamples[0],chestSamples[1])>100&&chestLeaks[0]==0&&chestLeaks[1]==0,
         "both shoulders protect the stationary chest while their loose ends fold aside");
   report<<"Keeper unobstructed bronze under moving moss (right, left), sampled / recoloured: "
         <<bellUnderGrass[0]<<", "<<bellUnderGrass[1]<<" / "<<bellRecoloured[0]<<", "<<bellRecoloured[1]<<'\n';
   check(std::min(bellUnderGrass[0],bellUnderGrass[1])>120&&bellRecoloured[0]==0&&bellRecoloured[1]==0,
         "moving shoulder moss leaves the exposed bronze intact on both attacks in the assembled actor");
   check(std::min(yokeSamples[0],yokeSamples[1])>25&&std::min(yokeEdgeSamples[0],yokeEdgeSamples[1])>25&&
         yokeLeaks[0]==0&&yokeLeaks[1]==0,
         "both frontal strikes keep the original sewn moss ridge in front of the rising upper arm");
   report<<"Keeper grass over shoulder / bark exposed by parted blades / wrong pigment (right, left): "
         <<covered[0]<<", "<<covered[1]<<" / "<<revealed[0]<<", "<<revealed[1]<<" / "<<wrong[0]<<", "<<wrong[1]<<'\n';
   check(covered[0]>100&&covered[1]>100&&wrong[0]==0&&wrong[1]==0,
         "both striking shoulders remain under every opaque blade that crosses the joint");
   check(revealed[0]>100&&revealed[1]>100&&wrong[0]==0&&wrong[1]==0,
         "parting and returning blades expose the actual bark on both striking shoulders");
   report<<"Keeper grass covering / revealing the joint at impact (right, left): "
         <<contactCover[0]<<", "<<contactCover[1]<<" / "<<contactOpen[0]<<", "<<contactOpen[1]<<'\n';
   check(contactCover[0]>20&&contactCover[1]>20&&contactOpen[0]>20&&contactOpen[1]>20,
         "both shoulders show painted grass and uncovered bark in the damage frame");
   report<<"Keeper turf samples at lift onset / over bent elbow / translucent rim (right, left); wrong pixels: "
         <<earlyCover[0]<<", "<<earlyCover[1]<<" / "<<elbowCover[0]<<", "<<elbowCover[1]<<" / "
         <<featherCover[0]<<", "<<featherCover[1]<<" / "<<throughTurf<<'\n';
   check(std::min(earlyCover[0],earlyCover[1])>100&&std::min(elbowCover[0],elbowCover[1])>25&&
         std::min(featherCover[0],featherCover[1])>100&&throughTurf==0,
         "both elbows stay behind solid and feathered grass from the beginning of the lift");
   report<<"Keeper largest leaf response to moving the elbow at a fixed phase: "
         <<elbowLift[0]<<" / "<<elbowLift[1]<<" px\n";
   check(std::min(elbowLift[0],elbowLift[1])>4.f,"projected elbow and wrist positions drive the individual leaf bends");
   report<<"Keeper grass pixels beyond the original body in hover and shadow: "
         <<grassEdgeChecks-grassEdgeErrors<<" / "<<grassEdgeChecks<<'\n';
   check(grassEdgeChecks>25&&grassEdgeErrors==0,"parted grass shares its silhouette with selection and shadows");
   verifyKeeperGrassSeams(check,report);
   float lengthError=0.f,uvError=0.f;
   for(int hand:{KeeperRightHand,KeeperLeftHand}){
    for(float phase:{.074f,.252f,.381f,.50f,.622f,.822f}){
     const auto arm=profileArm(32,phase,hand);
     for(int layer:keeper::GrassCover){
      if(layer==3)continue;
      const auto card=keeper::grassCard(arm,layer);
      const auto& spine=card.ribs;
      for(std::size_t row=1;row<spine.size();row++){
       const float h=keeper::GrassRows[row]-keeper::GrassRows[row-1];
       const float dx=spine[row].x-spine[row-1].x,dy=spine[row].y-spine[row-1].y;
       lengthError=std::max(lengthError,std::abs(std::hypot(dx,dy)-h));
       for(float x:{18.5f,32.f,46.5f}){
        const auto uv=keeper::grassUV(card,{x+spine[row-1].x+.6f*dx-keeper::GrassOrigin.x,
                                          spine[row-1].y+.6f*dy-keeper::GrassOrigin.y});
        uvError=std::max(uvError,std::hypot(uv.x-x,uv.y-(keeper::GrassRows[row-1]+.6f*h)));
       }
      }
     }
    }
   }
   report<<"Keeper fibre length / inverse pigment error: "<<lengthError<<" / "<<uvError<<" px\n";
   check(lengthError<.001f&&uvError<.001f,"posed moss keeps fibre length and picks the same texel as the visible strips");
   report<<"Keeper greatest drift at six frond stitches / whole crown: "<<stitchDrift<<" / "<<collarDrift<<" px\n";
   check(target.id&&stitchDrift<.001f&&collarDrift<.001f,"the six sewn roots and the entire crown stay fixed to the coat");
   // Watch the first contact and the release of each blade. A staggered whole
   // patch can pass a timing-only test, so require a quiet blade beside a
   // moving one and a bend within each blade with no drift below the stitch.
   float shortestOpening=1.f,shortestSettling=1.f;
   int leastLocalTicks=301;
   bool reachedAll=true;
   for(int hand:{KeeperRightHand,KeeperLeftHand})for(int view:{32,hand==KeeperRightHand?23:41}){
    std::array<int,6> first,last;first.fill(301);last.fill(-1);
    int localTicks=0;
    for(int tick=0;tick<=300;tick++){
     const auto arm=profileArm(view,tick/300.f,hand);
     const auto contact=keeper::mossContact(arm);
     int i=0,bent=0,quiet=0;
     for(int layer:keeper::GrassCover){
      if(layer==3)continue;
      const auto card=keeper::grassCard(arm,layer,contact);
      const float shift=std::hypot(card.ribs[6].x,card.ribs[6].y-keeper::GrassRows[6]);
      if(shift>3.f){first[i]=std::min(first[i],tick);last[i]=tick;bent++;}
      quiet+=shift<1.f;
      i++;
     }
     localTicks+=bent>0&&quiet>0;
    }
    const auto ends=std::minmax_element(first.begin(),first.end()),settled=std::minmax_element(last.begin(),last.end());
    reachedAll&=*ends.second<150&&*settled.first>=150;
    shortestOpening=std::min(shortestOpening,(*ends.second-*ends.first)/300.f);
    shortestSettling=std::min(shortestSettling,(*settled.second-*settled.first)/300.f);
    leastLocalTicks=std::min(leastLocalTicks,localTicks);
   }
   report<<"Keeper sequential contact / release and minimum samples with local bends: "
         <<shortestOpening<<" / "<<shortestSettling<<" / "<<leastLocalTicks<<'\n';
   check(reachedAll&&shortestOpening>.05f&&shortestSettling>.06f&&leastLocalTicks>=16,
         "locally bent tips stand next to quiet ones as the moss parts and settles on either shoulder");
   int outsideHand=0,visiblePalm=0;
   if(target.id&&keeper::skin.id)for(int hand:{KeeperLeftHand,KeeperRightHand})
    for(int view:{0,12,24,36,45,58})for(float grip:{0.f,.5f,1.8f,3.7f,5.f}){
     keeper::Sleeve arm{};
     arm.shoulder={0,-73};arm.elbow={0,-37};arm.cuff={0,0};arm.width=1.f;
     arm.continuousSkin=true;arm.side=hand;arm.view=view;arm.grip=grip;
     // Four screen pixels per texel expose the half-texel at the packed knuckle boundary.
     Image painted=snapshot([&]{drawStrikeSleeve(arm,WHITE,0,[](Vector2 v){return Vector2{124+4*v.x,120+4*v.y};});});
     for(int x=101;x<=147;x++){
      visiblePalm+=GetImageColor(painted,x,120).a>200;
      outsideHand+=GetImageColor(painted,x,178).a>1||GetImageColor(painted,x,179).a>1;
     }
     UnloadImage(painted);
    }
   report<<"Keeper visible palm samples / stray texels beyond packed knuckles: "<<visiblePalm<<" / "<<outsideHand<<'\n';
   check(visiblePalm>500&&outsideHand==0,"the free end of either fist cannot sample a strip of the neighbouring painting");
   if(target.id)UnloadRenderTexture(target);
   check(attached,"keeper keeps the sleeve rooted and both painted parts connected through the elbow");
   check(visible,"keeper shows the raised fist throughout the overhead guard in the near views");
   report<<"Keeper attack opening, resting pixels / displaced moss / intermediate overlap: "
         <<startPixels<<" / "<<liftingMoss<<" / "<<uncoveredEdge<<'\n';
   report<<"Keeper attack closing, resting pixels / displaced moss / intermediate overlap: "
         <<endPixels<<" / "<<settlingMoss<<" / "<<coveredEdge<<'\n';
   check(matchedStart&&startPixels>1000,"keeper's first attack frame preserves the idle shoulder and coat");
   check(brushStaysLocal&&liftingMoss>150&&settlingMoss>150,"keeper moves the moss locally while preserving coat coverage");
   report<<"Keeper distinct frames with opaque and covered parts of the same sleeve, opening / closing: "
         <<dividedSleeve[0]<<" / "<<dividedSleeve[1]<<'\n';
   check(uncoveredEdge>100&&dividedSleeve[0]>=2,"keeper reveals the sleeve progressively while the shoulder brushes the moss aside");
   check(coveredEdge>100&&dividedSleeve[1]>=2,"keeper gradually covers the returning sleeve as the moss settles");
   check(matchedEnd&&endPixels>1000,"keeper's last attack frame matches the idle shoulder and coat");
   const float coatContrast=contactDetail/std::max(restDetail,1.f);
   report<<"Keeper rendered lower coat contrast at contact / samples: "<<coatContrast<<" / "<<coatDetailSamples<<'\n';
   check(coatDetailSamples>1000&&coatContrast>.82f,"keeper's lower coat retains the contrast of the painted bark at contact");
   report<<"Keeper shoulder pixels above the torso before moss returns: "<<visibleShoulder<<" / "<<shoulderSamples<<'\n';
   report<<"Keeper pinned moss seam over the upper arm: "<<coveredRoot<<" / "<<sewnRoot<<'\n';
   check(sewnRoot>500&&coveredRoot==sewnRoot,"keeper leaves the stitched root of the shoulder underneath the actual painted mantle");
   check(shoulderSamples>100&&visibleShoulder==shoulderSamples,
         "keeper keeps exposed bark visible below the rooted moss before the mantle settles");
   report<<"Keeper strike pixels visible, entire sleeve / cloak overlap / bell overlap: "
         <<sleevePixels-sleeveHidden<<" / "<<sleevePixels<<", "
         <<coatPixels-coatHidden<<" / "<<coatPixels<<", "
         <<bronzePixels-bronzeHidden<<" / "<<bronzePixels<<'\n';
   check(sleevePixels>1000&&sleeveHidden==0,"keeper keeps the visible sleeve and fist ahead of the cloak");
   check(coatPixels>100&&coatHidden==0,"keeper cloak does not mask the raised or descending arm");
   check(bronzePixels>25&&bronzeHidden==0,"keeper bell sits behind the striking arm even when opaque pixels overlap");
   if(!keeperPlates.empty())check(saved,"exported the bell and striking arm as separate frames for Blender");
  }
 }
 bool artwork=true,selection=true;
 for(int s=0;s<4;s++){
  const auto& painting=marsh_art::paintings[s];
  const int count=int(painting.views.size());
  if(count!=marsh_art::ViewCount){artwork=selection=false;continue;}
  const int w=marsh_turn_frames::CellW[s],h=marsh_turn_frames::CellH[s];
  std::set<uint64_t> drawings;
  for(int i=0;i<int(painting.pages.size());i++){
   Image image=LoadImageFromTexture(painting.pages[i].texture);
   if(!image.data||image.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8){
    artwork=false;if(image.data)UnloadImage(image);continue;
   }
   const auto* rgba=static_cast<const Color*>(image.data);
   for(int j=0;j<count;j++){
    const auto& rect=painting.views[j];
    if(rect.page!=i)continue;
    uint64_t hash=1469598103934665603ull;
    int solid=0;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
     const int tx=x-rect.left,ty=y-rect.top;
     Color px{};
     if(tx>=0&&ty>=0&&tx<rect.w&&ty<rect.h){
      px=rgba[(rect.y+ty)*image.width+rect.x+tx];
      if(tx==0||ty==0||tx==rect.w-1||ty==rect.h-1)artwork&=px.a==0;
     }
     solid+=px.a>=64;
     const uint32_t visible=px.a>=32?(uint32_t(px.r)<<24|uint32_t(px.g)<<16|uint32_t(px.b)<<8|px.a):0;
     hash=(hash^visible)*1099511628211ull;
    }
    artwork&=solid>=100;
    drawings.insert(hash);
    // Points immediately on either side of the centre use the same exposure.
    for(const float fraction:{-.45f,.45f}){
     Enemy e{};e.type=PeatToad+s;e.alive=true;e.animation.facingInitialized=true;
     const float angle=(j+fraction)*2*PI/count;
     e.animation.facingAngle=std::atan2(std::sin(angle)*ActorGroundSquash,std::cos(angle));
     selection&=marsh_art::viewIndex(marsh_art::actorFrame(e))==j;
    }
   }
   UnloadImage(image);
  }
  artwork&=drawings.size()==count;
 }
 check(artwork,"each marsh creature has 512 distinct visible paintings with isolated atlas edges");
 check(selection,"body, picking and shadow select the same single exposure at all 512 headings");
 bool walkCels=true,leechOnGround=true;
 for(int s=0;s<4;s++){
  if(!marsh_art::needsWalkCels(s))continue;
  for(int bearing=0;bearing<marsh_art::Facings;bearing++)
   for(int step=0;step<marsh_art::WalkFrames;step++){
    const float phase=float(step)/marsh_art::WalkFrames;
    const marsh_art::ActorFrame pose{s,bearing,marsh_actor_frames::Walk,0,.2f,phase,phase,1.f};
    if(marsh_art::walkingIndex(pose)!=bearing*marsh_art::WalkFrames+step){walkCels=false;continue;}
    const auto& rect=marsh_art::viewRect(pose);
    const auto surface=marsh_art::buildSurface(pose);
    const auto& page=marsh_art::viewPainting(pose).pages[rect.page];
    int solid=0;
    for(int y=0;y<rect.h;y+=3)for(int x=0;x<rect.w;x+=3){
     // The actor, its shadow and the cursor all read this single composed cel.
     if(page.alpha.at(rect.x+x,rect.y+y)<192)continue;
     solid++;
     const Vector2 q{surface.bounds.x+rect.left+x+.5f,surface.bounds.y+rect.top+y+.5f};
     walkCels&=marsh_art::hit(pose,surface,q);
    }
    walkCels&=solid>=30;
    if(s==MarshLeech-PeatToad){
     const auto& feet=surface.feet;
     bool contact=false;
     for(const auto& foot:feet){
      if(foot.rx<=0.f)continue;
      for(float dx:{-1.f,0.f,1.f})for(float dy:{-1.f,0.f,1.f})
       contact|=marsh_art::hit(pose,surface,{foot.x+dx,foot.y+dy});
     }
     leechOnGround&=contact;
    }
   }
 }
 check(walkCels,"marsh walk cels agree with cursor coverage");
 bool held=true,rearHeld=true,tailFollows=true,cyclic=marsh_art::leech::ready(),visible=cyclic;
 LeechReviewStep walkPath;
 constexpr int crawlFrames=192;
 for(int i=0;i<=3*crawlFrames;i++){
  const auto prior=walkPath.spine();
  const auto previous=walkPath.anchor(prior.mouth),oldTail=walkPath.anchor(prior.rings.back().point);
  const float phase=walkPath.phase;
  walkPath.step(i,crawlFrames);
  if(i<=crawlFrames)continue;
  const auto spine=walkPath.spine();
  if(walkPath.phase>=phase){
   if(phase>=marsh_leech::FrontPlant){
    const auto now=walkPath.anchor(spine.mouth);
    held&=std::hypot(now.x-previous.x,now.y-previous.y)<.004f;
   }else if(walkPath.phase<marsh_leech::FrontPlant){
    const auto now=walkPath.anchor(spine.rings.back().point);
    rearHeld&=std::hypot(now.x-oldTail.x,now.y-oldTail.y)<.004f;
   }
  }
  const int sector=i%crawlFrames;
  if(i>=2*crawlFrames&&sector>=crawlFrames/2&&sector<=3*crawlFrames/4){
   const auto axis=actorFacing(walkPath.heading);
   const float yaw=std::atan2(axis.y,axis.x);
   const float lag=std::remainder(yaw-spine.rings.back().yaw,2.f*PI);
   const float step=std::remainder(spine.rings.back().yaw-prior.rings.back().yaw,2.f*PI);
   tailFollows&=lag>.60f&&lag<1.2f&&std::abs(step)<.075f;
  }
 }
 if(cyclic){
  using namespace marsh_art::leech;
  for(int bearing=0;bearing<Bearings;bearing+=4){
   const auto end=pose(bearing+.9999f,.99999f),begin=pose(bearing+1.f,0.f);
   for(int i=0;i<Parts;i++){
    cyclic&=std::hypot(end[i].x-begin[i].x,end[i].y-begin[i].y)<.01f;
    cyclic&=std::abs(std::hypot(end[i].c,end[i].s)-1.f)<.001f;
   }
   const auto shape=pose(bearing+.4f,.57f);
   visible&=hit(shape,{shape[9].x,shape[9].y});
   const float angle=(bearing+.4f)*2.f*PI/Bearings;
   const ActorFacing axis{std::cos(angle),std::sin(angle)};
   const auto front=marsh_leech::sucker(true,.57f,axis);
   const float scale=marsh_art::actorScale(Species);
   bool support=false;
   for(float dy:{-5.f,-3.f,-1.f,1.f})for(float dx:{-2.f,0.f,2.f})
    support|=hit(shape,{front.x/scale+dx,front.y/scale+dy});
   leechOnGround&=support;
  }
 }
 check(leechOnGround,"marsh leech keeps a visible front contact during the pull");
 check(held,"leech front sucker stays fixed on the ground during curved pulls");
 check(rearHeld,"leech rear sucker holds its own ground point during the reach");
 check(tailFollows,"leech tail follows the head smoothly from west to away from the camera");
 check(cyclic&&visible,"leech rigid painted layers join smoothly across phase and heading seams");
 bool smoothGait=true;
 for(int s:{0,3})for(int b=0;b<marsh_art::Facings;b+=4){
  constexpr float phase=.274f,delta=.012f;
  using namespace marsh_art;
  const auto at=[&](float x,float weight){return buildSurface(
   {s,b,marsh_actor_frames::Walk,0,.219f,x,x,weight});};
  auto left=at(phase-delta,1),mid=at(phase,1),right=at(phase+delta,1);
  auto end=at(.99999f,1),begin=at(0,1),rest=at(0,0),settling=at(phase,.00001f);
  float movement=0,seam=0,idle=0,error=0;
  for(int j=0;j<Vertices;j++){
   const auto a=left.vertex[j],m=mid.vertex[j],c=right.vertex[j];
   movement=std::max(movement,std::hypot(c.x-a.x,c.y-a.y));
   error=std::max(error,std::hypot(a.x+c.x-2*m.x,a.y+c.y-2*m.y));
   seam=std::max(seam,std::hypot(end.vertex[j].x-begin.vertex[j].x,end.vertex[j].y-begin.vertex[j].y));
   idle=std::max(idle,std::hypot(rest.vertex[j].x-settling.vertex[j].x,rest.vertex[j].y-settling.vertex[j].y));
  }
  smoothGait&=movement>.015f&&error<.02f&&seam<.02f&&idle<.01f;
 }
 check(smoothGait,"toad and keeper interpolate the stride, its loop and the transition to a planted stance");
 bool rigidCore=true;
 for(int s:{0,3})for(int b=0;b<marsh_art::Facings;b+=4)
  for(auto clip:{marsh_actor_frames::Walk,marsh_actor_frames::Attack,marsh_actor_frames::Hurt})
   for(float phase:{.13f,.32f,.55f,.81f}){
    using namespace marsh_art;
    const auto pose=buildSurface({s,b,clip,0,.31f,phase,.43f,.65f});
    const auto corner=pose.vertex[3*Side+5],right=pose.vertex[3*Side+7],bottom=pose.vertex[6*Side+5];
    const Vector2 across{right.x-corner.x,right.y-corner.y},down{bottom.x-corner.x,bottom.y-corner.y};
    const float width=2.f*turn::CellW[s]/Divisions,height=3.f*turn::CellH[s]/Divisions;
    const float tolerance=s==0?.20f:.001f;
    rigidCore&=std::abs(std::hypot(across.x,across.y)-width)<tolerance&&
               std::abs(std::hypot(down.x,down.y)-height)<tolerance&&
               std::abs(across.x*down.x+across.y*down.y)<tolerance*width;
   }
 check(rigidCore,"toad and keeper preserve torso width and height while the limbs move");
 {
  using namespace marsh_art;
  bool rigid=toad::limbInk.id&&toad::body.views.size()==ViewCount;
  bool joined=rigid;
  for(int b=0;b<Facings;b+=2)for(int k=0;k<16;k++){
   const float t=k/16.f;
   const ActorFrame p{0,b,clips::Walk,0,.25f,t,t,1.f};
   const auto mesh=buildSurface(p);
   if(!toad::articulated(p))continue;
   for(const auto& leg:toad::legs(p,mesh)){
    for(int part=0;part<2;part++){
     const auto a=leg.at[part],next=leg.at[part+1];
     rigid&=std::abs(std::hypot(next.x-a.x,next.y-a.y)-(part?toad::Shin:toad::Thigh))<.001f;
     joined&=toad::coverage(leg,part,next)>.20f&&toad::coverage(leg,part+1,next)>.20f;
    }
    joined&=hitBody(p,mesh,leg.at[0])&&hit(p,mesh,leg.at[2]);
   }
  }
  check(rigid&&std::abs(toad::keys[5][0].advance-toad::keys[5][1].advance)>1.f,
        "Ropucha animates the two hind legs independently at unit scale");
  check(joined,"Ropucha textured leg joints keep overlap and share the live cursor silhouette");
  bool toesDown=rigid,hindContact=rigid&&toad::hindDorsal,rearDigitsHidden=toad::hindDorsal;
  for(int b=0;b<Facings;b++){
   const float yaw=(b+.25f)*2*PI/Facings,c=std::cos(yaw),s=std::sin(yaw);
   std::array<float,2> last{};
   std::array<Vector2,2> planted{};
   std::array<int,2> samples{};
   for(int k=0;k<=64;k++){
    const float t=(k%64)/64.f;
    const ActorFrame p{0,b,clips::Walk,0,.25f,t,t,1.f};
    const auto legs=toad::legs(p,buildSurface(p));
    for(int i=0;i<2;i++){
     const auto& leg=legs[i];
     const float toe=leg.angle[2];
     toesDown&=k==0||std::abs(std::remainder(toe-last[i],2*PI))<.33f;
     if(toad::hindDorsal){
      const auto a=leg.palmAcross,h=leg.palmAlong;
      const float determinant=a.x*h.y-a.y*h.x;
      toesDown&=determinant>.30f;
      const auto ankle=leg.at[2];
      const Vector2 toeTip{ankle.x+13.f*h.x,ankle.y+13.f*h.y};
      if(s<-.98f){
       const Vector2 heel{ankle.x+4.f*h.x,ankle.y+4.f*h.y};
       rearDigitsHidden&=toad::coverage(leg,2,toeTip)==0.f&&toad::coverage(leg,2,heel)>.7f;
      }else if(s>-.90f)rearDigitsHidden&=toad::coverage(leg,2,toeTip)>.7f;
      if(leg.support>=.9999f){
       const float travel=(t<.5f?t:t-1.f)*PeatToadHopCycle/actorScale(0);
       const Vector2 world{leg.sole.x+travel*c,leg.sole.y+travel*s*ActorGroundSquash};
       if(samples[i]++==0)planted[i]=world;
       hindContact&=std::abs(determinant-ActorGroundSquash)<.002f&&
                    std::hypot(world.x-planted[i].x,world.y-planted[i].y)<.1f&&
                    toad::coverage(leg,2,leg.sole)>.7f;
       if(s<-.98f)hindContact&=c*h.x+s*h.y/ActorGroundSquash>.99f;
      }
     }else toesDown&=std::abs(toe)<1.35f;
     last[i]=toe;
    }
   }
   hindContact&=samples[0]>=20&&samples[1]>=20;
  }
  check(toesDown,"Ropucha hind toes follow the arc smoothly without flipping the soles forward");
  check(hindContact,"Ropucha rear feet stay flat and aligned with the direction of the hop");
  check(rearDigitsHidden,"Ropucha heel hides the hind toes only when the actor faces away");
  bool forepawsDown=toad::frontInk.id!=0,pawJoints=forepawsDown,forwardReach=forepawsDown;
  bool visibleSweep=forepawsDown,smoothForelegs=forepawsDown;
  bool plantedForepaws=forepawsDown;
  bool dorsalContact=toad::frontDorsal;
  if(toad::frontInk.id)
  for(int b=0;b<Facings;b++){
   const float yaw=b*2*PI/Facings,c=std::cos(yaw),s=std::sin(yaw);
   float tucked=0,extended=0,landing=0;
   float nearTuck=0,nearReach=0;
   int reachSamples=0;
   std::array<std::array<float,3>,2> previous{};
   std::array<Vector2,2> contact{};
   std::array<int,2> samples{};
   for(int k=0;k<=64;k++){
    const float t=(k%64)/64.f;
    const ActorFrame p{0,b,clips::Walk,0,0,t,t,1.f};
    const auto mesh=buildSurface(p);
    const auto front=toad::frontLegs(p,mesh);
    for(int side=0;side<2;side++){
     if(k>0)for(int part=0;part<3;part++)
      smoothForelegs&=std::abs(std::remainder(front[side].angle[part]-previous[side][part],2*PI))<.20f;
     previous[side]=front[side].angle;
     const auto& leg=front[side];
     if(leg.support>=.9999f){
      const float distance=(t<.5f?t+1.f:t)*PeatToadHopCycle/actorScale(0);
      const Vector2 world{leg.sole.x+distance*c,leg.sole.y+distance*s*ActorGroundSquash};
      if(samples[side]++==0)contact[side]=world;
      plantedForepaws&=std::hypot(world.x-contact[side].x,world.y-contact[side].y)<.10f&&
        toad::coverage(leg,2,leg.sole)>.7f;
      if(toad::frontDorsal){
       const Vector2 across{leg.palmAcross.x,leg.palmAcross.y/ActorGroundSquash};
       const Vector2 along{leg.palmAlong.x,leg.palmAlong.y/ActorGroundSquash};
       dorsalContact&=std::abs(across.x*along.y-across.y*along.x-1.f)<.002f&&
         std::abs(across.x*along.x+across.y*along.y)<.002f;
       if(s>0.f&&std::abs(c)<.16f)
        dorsalContact&=along.x*(leg.mirrorPalm?-1.f:1.f)>.15f&&along.y>0.f;
       if(c<-.95f)dorsalContact&=along.x<-.8f;
      }
     }
    }
    if(b==0||b==Facings/2){
     const auto& nearLeg=front.back();
     if(k==20)nearTuck=nearLeg.at[2].x*c;
     if(k==41)nearReach=nearLeg.at[2].x*c;
     if(toad::frontDorsal){
      if(nearLeg.support<.9999f&&(nearLeg.sole.x-nearLeg.at[0].x)*c>24.5f)reachSamples++;
     }else if((nearLeg.at[2].x-nearLeg.at[0].x)*c>17.f)reachSamples++;
    }
    for(const auto& leg:front){
     const auto [shoulder,elbow,wrist]=leg.at;
     const auto toe=keeper::rotate({0,1},leg.angle[2]);
     forepawsDown&=(toad::frontDorsal||toe.y>(leg.support>.9f?.035f:.065f))&&
       (std::abs(c)<.71f||toe.x*c>0.f);
     pawJoints&=std::abs(std::hypot(elbow.x-shoulder.x,elbow.y-shoulder.y)-toad::UpperArm)<.001f&&
                std::abs(std::hypot(wrist.x-elbow.x,wrist.y-elbow.y)-toad::Forearm)<.001f&&
                toad::coverage(leg,0,elbow)>.18f&&toad::coverage(leg,1,elbow)>.18f&&
                toad::coverage(leg,1,wrist)>.18f&&toad::coverage(leg,2,wrist)>.18f&&hit(p,mesh,wrist);
     const float span=std::hypot(wrist.x-shoulder.x,wrist.y-shoulder.y);
     if(k==20)tucked+=span;
     if(k==41)extended+=span;
     if(k==54)landing+=span;
    }
   }
   forwardReach&=extended>tucked+12&&extended>landing+3;
   if(b==0||b==Facings/2)visibleSweep&=nearReach-nearTuck>22.f&&reachSamples>=14;
   plantedForepaws&=samples[0]>=12&&samples[1]>=12;
  }
  check(forepawsDown,"Ropucha front paws turn with the body and point forward and down");
  check(pawJoints,"Ropucha front paw pieces overlap at rigid joints and match the cursor silhouette");
  check(forwardReach,"Ropucha folds both forelimbs in flight, reaches for the ground and flexes at contact");
  check(visibleSweep,"Ropucha shows a broad forepaw sweep and holds the reach before landing in both profiles");
  check(smoothForelegs,"Ropucha forelegs turn smoothly through extension and across the hop seam");
  check(plantedForepaws,"Ropucha forepaw pads stay flat and anchored on the ground through stance");
  check(dorsalContact,"Ropucha forepaw tops stay up with outward toes toward camera and forward toes heading left");
 }
 {
  using namespace marsh_art;
  const auto armAt=[](float phase){
   const ActorFrame p{3,32,clips::Walk,0,0,phase,phase,1.f};
   return keeper::sleeves(p,buildSurface(p));
  };
  const auto a=armAt(0.f)[0],b=armAt(.5f)[0];
  const float travel=std::hypot(a.cuff.x-b.cuff.x,a.cuff.y-b.cuff.y);
  check(keeper::ink.id&&travel>4.f&&std::abs(a.shoulder.x-b.shoulder.x)<.001f,
        "keeper flexes a separate sleeve independently of the chest at a fixed bearing");
  bool fixedLength=true,joined=true,grounded=true,shoulders=keeper::hasSockets,clearance=true;
  for(int b=0;b<Facings;b++)for(auto clip:{clips::Walk,clips::Attack,clips::Hurt,clips::Death})
   for(int frame=0;frame<32;frame++){
    const float t=float(frame)/31;
    const ActorFrame p{3,b,clip,0,.37f,t,t,clip==clips::Walk?1.f:0.f};
    const auto mesh=buildSurface(p);
    const float lateral=std::sin((p.bearing+p.residual)*(2.f*PI/Facings));
    for(const auto& arm:keeper::sleeves(p,mesh)){
     const float upper=std::hypot(arm.elbow.x-arm.shoulder.x,arm.elbow.y-arm.shoulder.y);
     const float lower=std::hypot(arm.cuff.x-arm.elbow.x,arm.cuff.y-arm.elbow.y);
     fixedLength&=std::abs(upper-std::hypot(3*arm.width,36.f))<.0001f&&
                  std::abs(lower-std::hypot(arm.width,37.f))<.0001f;
     joined&=keeper::coverage(arm,0,arm.elbow)>.6f&&keeper::coverage(arm,1,arm.elbow)>.6f&&
             hit(p,mesh,arm.elbow);
     for(Vector2 tap:{Vector2{0,0},Vector2{-4,0},Vector2{4,0},Vector2{0,-4},Vector2{0,4}}){
      const auto offset=keeper::rotate(tap,arm.upperAngle);
      const Vector2 attachment{arm.shoulder.x+offset.x,arm.shoulder.y+offset.y};
      shoulders&=hitBody(p,mesh,attachment)&&keeper::coverage(arm,0,attachment)>.60f;
     }
     if(clip==clips::Death&&frame==31)grounded&=arm.cuff.y<5.f;
     if(clip==clips::Walk&&std::abs(lateral)>=.76f){
      const float outward=arm.side*std::copysign(1.f,lateral);
      clearance&=(arm.elbow.x-arm.shoulder.x)*outward>10.f&&
                 (arm.cuff.x-arm.elbow.x)*outward>4.5f;
     }
    }
   }
  check(fixedLength,"keeper's upper arms and forearms retain their length through all actions and facings");
  check(joined,"keeper keeps paint and pointer coverage across the elbow joint");
  check(shoulders,"keeper sleeves overlap the opaque painted mantle at both shoulders in every pose");
  check(grounded,"keeper keeps sleeves above the ground at the end of the fall");
  check(clearance,"keeper elbows and cuffs keep an outward path in every stride on lateral and diagonal views");
  bool mossFollowsArm=true,armTiming=true;
  for(int bearing:{0,Facings/2})for(int side:{-1,1}){
   float furthest=-100.f,nearest=100.f,open=0.f,closed=1.f;
   int elbowPeak=0,wristPeak=0;
   float ahead=-100.f,behind=100.f;
   for(int frame=0;frame<64;frame++){
    const float phase=frame/64.f;
    const ActorFrame p{3,bearing,clips::Walk,0,0.f,phase,phase,1.f};
    const auto arms=keeper::sleeves(p,buildSurface(p));
    const auto& arm=arms[arms[0].side!=side];
    const float forward=(arm.elbow.x-arm.shoulder.x)*(bearing==0?1.f:-1.f);
    const float lower=(arm.cuff.x-arm.elbow.x)*(bearing==0?1.f:-1.f);
    if(forward>furthest){furthest=forward;open=arm.mossPressure;elbowPeak=frame;}
    if(forward<nearest){nearest=forward;closed=arm.mossPressure;}
    if(lower>ahead){ahead=lower;wristPeak=frame;}
    behind=std::min(behind,lower);
   }
   const int lag=(wristPeak-elbowPeak+64)%64;
   const float foot=keeper::stepAt(elbowPeak/64.f+(side>0?.5f:0.f)).advance;
   armTiming&=lag>=2&&lag<=7&&furthest-nearest>11.f&&ahead-behind>10.f&&foot<0.f;
   mossFollowsArm&=open>.90f&&closed<.06f;
  }
  check(armTiming,"keeper elbow leads the heavy wrist and swings opposite the foot on both sides");
  // Sample between the authored keys as well. A linear interpolation
  // can hit every pose while changing wrist speed abruptly at a key.
  float wristJump=0.f;
  for(int axis:{0,1}){
   float previous=0.f,current=0.f;
   for(int f=-2;f<256;++f){
    const auto links=keeper::swingAtStep(f/256.f,float(axis),float(1-axis));
    const float next=links.x+links.y;
    if(f>=0)wristJump=std::max(wristJump,std::abs(previous-2*current+next));
    previous=current;
    current=next;
   }
  }
  report<<"Keeper wrist maximum change of displacement per 1/256 step: "<<wristJump<<'\n';
  check(wristJump<.02f,"keeper wrist speed is continuous through the arm keys and the stride seam");
  check(mossFollowsArm,"keeper presses the moss tips at the forward reach of each upper arm and releases them on the backswing");
  check(keeper::sleeveDepth(-1.f)==0.f&&keeper::sleeveDepth(0.f)==0.f&&keeper::sleeveDepth(.32f)==1.f&&
        keeper::sleeveDepth(.10f)<keeper::sleeveDepth(.25f),
        "keeper changes walking sleeve depth gradually between the two solid layer positions");
  bool anatomicalSides=!keeper::cloakEdges.empty(),smoothProfile=true,connectedSleeve=true,depthSeam=true;
  for(int step=0;step<16;step++){
   const float phase=step/16.f;
   const ActorFrame closing{3,Facings-1,clips::Walk,0,0,phase,phase,1.f};
   std::array<Vector2,2> previous{};
   for(const auto& arm:keeper::sleeves(closing,buildSurface(closing)))previous[arm.side>0]=arm.cuff;
   for(int bearing=0;bearing<Facings;bearing++){
    const ActorFrame p{3,bearing,clips::Walk,0,0,phase,phase,1.f};
    const auto mesh=buildSurface(p);
    const float lateral=std::sin(bearing*(2.f*PI/Facings));
    const auto torso=keeper::pointOnBody(mesh,{102.f,110.f});
    for(const auto& arm:keeper::sleeves(p,mesh)){
     if(std::abs(lateral)>=.55f){
      const float outward=arm.side*std::copysign(1.f,lateral);
      anatomicalSides&=(arm.elbow.x-torso.x)*outward>3.f&&(arm.cuff.x-torso.x)*outward>8.f;
     }
     auto& last=previous[arm.side>0];
     smoothProfile&=std::hypot(arm.cuff.x-last.x,arm.cuff.y-last.y)<9.f;
     last=arm.cuff;
     if(arm.depth>=.78f){
      depthSeam&=keeper::sleeveDepth(arm.depth)==1.f;
      for(int part=0;part<2;part++){
       const auto start=part?arm.elbow:arm.shoulder,end=part?arm.cuff:arm.elbow;
       for(int i=part?0:4;i<=(part?8:10);i++){
        const float t=i*.1f;
        const Vector2 center{interpolate(start.x,end.x,t),interpolate(start.y,end.y,t)};
        int painted=0;
        for(int x=-4;x<=4;x++){
         const auto offset=keeper::rotate({float(x),0.f},part?arm.lowerAngle:arm.upperAngle);
         const Vector2 tap{center.x+offset.x,center.y+offset.y};
         painted+=keeper::coverage(arm,part,tap)>.6f;
        }
        connectedSleeve&=painted>=3;
       }
      }
     }
     if(arm.depth<=0.f)depthSeam&=keeper::sleeveReveal(arm.depth,1.f,1.f).x==0.f;
    }
   }
  }
  check(anatomicalSides,"keeper elbows and wrists follow their anatomical flanks through the oblique and axial views");
  check(smoothProfile,"keeper both wrists change continuously through both profiles and the loop seam");
  check(connectedSleeve,"keeper each near sleeve has connected painted upper and lower links across the stride");
  check(depthSeam,"keeper both sleeves emerge below the mantle and obey near and far occlusion");
  if(keeper::shoulderGrass.id){
   float previousSwing=0.f,swing=0.f,lift=0.f,step=0.f,stitch=0.f;
   // Follow each physical blade in sleeve space. Constant stride phase
   // must give constant lift even as the arm turns edge-on and back.
   std::array<std::array<std::array<float,8>,32>,2> atStart{};
   float yawLift=0.f,tipStep=0.f;
   for(int bearing=0;bearing<Facings;bearing+=4)for(int frame=0;frame<32;frame++){
    const float phase=frame/32.f;
    ActorFrame p{3,bearing,clips::Walk,0,.37f,phase,phase,1.f};
    const auto arms=keeper::sleeves(p,buildSurface(p));
    p.bearing=(p.bearing+1)%Facings;
    p.gaitPhase=p.phase=std::fmod(phase+1.f/64.f,1.f);
    const auto next=keeper::sleeves(p,buildSurface(p));
    for(const auto& arm:arms){
     const auto contact=keeper::mossContact(arm);
     auto former=arm;
     former.walkingHem=false;
     const auto key=keeper::sampleMossPress(std::max(arm.mossPressure,arm.tipPressure));
     former.canopyLift=key.lift;former.brushReach=key.brush;
     const auto swinging=keeper::mossContact(former);
     const auto& following=next[next[0].side!=arm.side];
     const auto after=keeper::mossContact(following);
     for(int col=0;col<int(contact.rim.size());col++){
      lift=std::max(lift,contact.rim[col]);
      step=std::max(step,std::abs(after.rim[col]-contact.rim[col]));
     }
     for(int layer:keeper::GrassCover){
      const auto tipAt=[&](const keeper::Sleeve& sleeve,const keeper::MossContact& c,int col){
       const float rise=keeper::mossLayerLift(sleeve,layer,c.rim[col]);
       return keeper::carryRim(sleeve,24.f,rise);
      };
      auto& base=atStart[arm.side>0][frame][layer];
      if(!bearing)base=tipAt(arm,contact,8);
      for(int col:{4,8,12}){
       const float here=tipAt(arm,contact,col);
       yawLift=std::max(yawLift,std::abs(here-base));
       tipStep=std::max(tipStep,std::abs(tipAt(following,after,col)-here));
      }
      const auto leaves=keeper::grassCard(arm,layer,contact),old=keeper::grassCard(former,layer,swinging);
      for(std::size_t row=0;row<leaves.ribs.size();row++){
       swing=std::max(swing,std::abs(leaves.ribs[row].x));
       previousSwing=std::max(previousSwing,std::abs(old.ribs[row].x));
       if(row>2)continue;
       const float y=leaves.ribs[row].y-keeper::GrassOrigin.y;
       const float rises=keeper::carryRim(arm,y,keeper::rimLift(contact.rim,leaves.ribs[row].x));
       stitch=std::max(stitch,std::hypot(leaves.ribs[row].x,leaves.ribs[row].y-keeper::GrassRows[row]-rises));
      }
     }
    }
   }
   report<<"Keeper walking moss maximum sideways travel before / after, rise / step / stitch motion: "
         <<previousSwing<<" / "<<swing<<", "<<lift<<" / "<<step<<" / "<<stitch<<" px\n";
   check(stitch<.001f&&swing<3.f&&swing<.40f*previousSwing&&lift>2.f&&lift<7.15f&&step<1.1f,
         "keeper's gait keeps the upper moss fixed and flexes just the lower tips with a continuous shoulder load");
   report<<"Keeper moss change on turn at fixed step / tip travel per 1/64 stride: "<<yawLift<<" / "<<tipStep<<" px\n";
   check(yawLift<.01f&&tipStep<.21f&&tipStep>.08f&&swing<1.f&&lift<3.f,
         "keeper moss follows the arm without a second lift at the side view");
  }
  {
   const auto target=LoadRenderTexture(224,208);
   const auto project=[](Vector2 v){return Vector2{112.f+v.x,176.f+v.y};};
   std::array<int,2> protectedPixels{},hemPixels{},clearCoatPixels{},coveredCoatPixels{},openAirPixels{};
   std::array<int,2> solidViews{},visibleForearms{};
   std::array<int,2> bicepsSamples{},bicepsCovered{};
   std::array<int,2> uncoveredSockets{},mossPigment{},edgeOnFlex{};
   std::array<int,2> rigidSamples{},rigidMatches{};
   std::array<int,2> bronzeSamples{},bronzeMatches{};
   std::array<int,2> mossOverBark{},piercedMoss{};
   int fixedRoots=0,shiftedRoots=0;
   bool clothIntact=target.id!=0;
   int biggestCoatDelta=0,biggestAirDelta=0,depthOrderErrors=0,biggestDepthDelta=0;
   if(clothIntact)for(int bearing=0;bearing<Facings;bearing+=2)for(float phase:{.08f,.24f,.36f,.53f,.72f,.89f}){
    const ActorFrame p{3,bearing,clips::Walk,0,.375f,phase,phase,1.f};
    const auto mesh=buildSurface(p);
    const auto arms=keeper::sleeves(p,mesh);
    const auto& arm=arms.back();
    const auto metal=keeper::bellPose(p,mesh);
    const auto lamp=project(metal.anchor),unit=project({metal.anchor.x+1.f,metal.anchor.y});
    const Vector4 bell{lamp.x,lamp.y,metal.angle,1.f};
    const Vector3 bellView{metal.heading,1.f/std::max(unit.x-lamp.x,.001f),metal.opening};
    BeginTextureMode(target);ClearBackground(BLANK);
    beginInk(p,0,bell,bellView,metal.cloak);
    drawSurface(p,mesh,WHITE,project);
    EndShaderMode();EndTextureMode();
    Image cloth=LoadImageFromTexture(target.texture);ImageFlipVertical(&cloth);
    if(metal.fromFront>42.f&&metal.fromFront<170.f){
     BeginTextureMode(target);ClearBackground(BLANK);
     beginInk(p,0,{}, {}, {});
     drawSurface(p,mesh,WHITE,project);
     EndShaderMode();EndTextureMode();
     Image plain=LoadImageFromTexture(target.texture);ImageFlipVertical(&plain);
     const bool right=metal.cloak.w>0.f;
     for(int y=int(lamp.y)-18;y<int(lamp.y)+43;y++)for(int x=int(lamp.x)-37;x<int(lamp.x)+38;x++){
      const auto base=GetImageColor(plain,x,y);
      const Vector2 delta{float(x)+.5f-lamp.x,float(y)+.5f-lamp.y};
      const auto local=keeper::rotate(delta,-metal.angle);
      if(std::abs(local.x)>=17.5f||local.y< -5.5f||local.y>=35.5f)continue;
      const Vector2 at{delta.x+metal.anchor.x,delta.y+metal.anchor.y};
      const float bronze=keeper::bellAlpha(metal,at);
      Vector2 cell{};
      if(bronze>.6f)bodyCoverage(p,mesh,at,&cell);
      const float inFront=keeper::bellInFront(metal,cell);
      const auto painted=GetImageColor(cloth,x,y);
      if(base.a==0&&inFront==0.f&&bronze>.94f){
       openAirPixels[right]++;
       biggestAirDelta=std::max(biggestAirDelta,std::abs(int(std::lround(bronze*bronze*255.f))-painted.a));
      }
      if(base.a==255){
       if(bronze<.001f)clearCoatPixels[right]++;
       else if(inFront==0.f&&bronze>.6f)coveredCoatPixels[right]++;
       else continue;
       biggestCoatDelta=std::max({biggestCoatDelta,std::abs(int(base.r)-painted.r),
                                      std::abs(int(base.g)-painted.g),std::abs(int(base.b)-painted.b),
                                      std::abs(int(base.a)-painted.a)});
      }
     }
     UnloadImage(plain);
    }
    BeginTextureMode(target);ClearBackground(BLANK);
    drawLayers(p,mesh,WHITE,0,project);
    EndTextureMode();
    Image assembled=LoadImageFromTexture(target.texture);ImageFlipVertical(&assembled);
    if(arm.depth>=marsh_keeper_shoulder::NearFull){
     // Reference with each sleeve drawn whole, once on its own side of the
     // coat. Sampling the arm in isolation also proves the forearm is opaque.
     const float yaw=(bearing+p.residual)*(2.f*PI/Facings),across=std::cos(yaw);
     const auto left=keeper::sleeveSocket(p,1,across),right=keeper::sleeveSocket(p,-1,across);
     const Vector4 mantle{left.x,left.y,right.x,right.y};
     const auto sleeve=[&](const keeper::Sleeve& worn){
      beginPartInk(0);drawSleeve(worn,WHITE,project);EndShaderMode();
     };
     const auto drawCovers=[&](Vector2 covers,bool relaxed){
      for(auto sleeve:arms){
       const float opacity=sleeve.side>0?covers.x:covers.y;
       if(opacity<=0.f)continue;
       if(relaxed){
        sleeve.mossPressure=sleeve.tipPressure=sleeve.canopyLift=sleeve.brushReach=0.f;
        sleeve.tuftLift={};
       }
       drawShoulderGrass(p,sleeve,WHITE,opacity,project,0,&metal);
      }
     };
     const auto compose=[&](FoliagePose foliage,bool relaxed=false){
      const auto coat=[&](int pass){
       beginInk(p,0,bell,bellView,metal.cloak,pass,mantle,foliage);
       drawSurface(p,mesh,WHITE,project);EndShaderMode();
      };
      BeginTextureMode(target);ClearBackground(BLANK);
      if(keeper::footInk.id)for(const auto& leg:keeper::legs(p,mesh)){
       beginPartInk(0);drawLeg(leg,WHITE,project);EndShaderMode();
      }
      sleeve(arms.front());coat(-1);sleeve(arm);coat(1);
      drawCovers(foliage.covers,relaxed);
      EndTextureMode();
      Image frame=LoadImageFromTexture(target.texture);ImageFlipVertical(&frame);
      return frame;
     };
     const auto foliage=keeper::gaitFoliage(p,arms,{across,std::sin(yaw)},project);
     Image reference=compose(foliage);
     const int bytes=GetPixelDataSize(assembled.width,assembled.height,assembled.format);
     int largest=0;
     if(reference.data&&assembled.data){
      const auto* expected=static_cast<const unsigned char*>(reference.data);
      const auto* actual=static_cast<const unsigned char*>(assembled.data);
      if(std::memcmp(expected,actual,bytes))
       for(int i=0;i<bytes;i++)largest=std::max(largest,std::abs(int(expected[i])-actual[i]));
     }else largest=255;
     biggestDepthDelta=std::max(biggestDepthDelta,largest);
     if(largest<=1)
      solidViews[arm.side>0]++;
     else{
      depthOrderErrors++;
      report<<"Keeper sleeve depth mismatch at bearing "<<bearing<<" and phase "<<phase<<": "<<largest<<'\n';
     }
     UnloadImage(reference);
     // On opaque torso pixels in front of the painted mantle, the bell
     // should retain its original colour after adding both moving leaves.
     for(int y=int(lamp.y)-9;y<=int(lamp.y)+39;y+=2)for(int x=int(lamp.x)-29;x<=int(lamp.x)+29;x+=2){
      const Vector2 at{x+.5f-112.f,y+.5f-176.f};
      if(keeper::bellAlpha(metal,at)<.999f)continue;
      Vector2 cell{};
      if(bodyCoverage(p,mesh,at,&cell)<.99f||keeper::bellInFront(metal,cell)!=1.f)continue;
      const Color expected=GetImageColor(cloth,x,y),actual=GetImageColor(assembled,x,y);
      if(expected.a!=255)continue;
      const bool side=arm.side>0;
      bronzeSamples[side]++;
      bronzeMatches[side]+=actual.a==255&&std::abs(int(expected.r)-actual.r)<=2&&
                           std::abs(int(expected.g)-actual.g)<=2&&std::abs(int(expected.b)-actual.b)<=2;
     }
     const bool edgeOn=std::abs(arm.side*std::sin(yaw)-across*marsh_keeper_shoulder::FoliageHinge[3])<.13f;
     if(arm.depth>.83f||edgeOn){
      auto restingFoliage=foliage;
      restingFoliage.motion.x=restingFoliage.motion.y=0.f;
      restingFoliage.tips={};
      Image closed=compose(restingFoliage,true),stationary=compose({});
      const auto fallback=keeper::gaitFoliage(p,arms,{across,std::sin(yaw)},project,false);
      Image unlayered=compose(fallback);
      BeginTextureMode(target);ClearBackground(BLANK);
      sleeve(arm);
      EndTextureMode();
      Image exposed=LoadImageFromTexture(target.texture);ImageFlipVertical(&exposed);
      const auto isolatedMoss=[&](bool relaxed){
       BeginTextureMode(target);ClearBackground(BLANK);
       drawCovers(foliage.covers,relaxed);
       EndTextureMode();
       Image sample=LoadImageFromTexture(target.texture);ImageFlipVertical(&sample);
       return sample;
      };
      Image moss=isolatedMoss(false),closedMoss=isolatedMoss(true);
      const auto difference=[](Color a,Color b){
       return std::max({std::abs(int(a.r)-b.r),std::abs(int(a.g)-b.g),std::abs(int(a.b)-b.b)});
      };
      const auto socketUV=arm.side>0?left:right;
      const auto root=project(arm.shoulder),farRoot=project(arms.front().shoulder);
      const auto axis=keeper::sleeveAxis(arm);
      // The reference has the same moving arm and a resting hem. Measure
      // the hem itself as well as exposed bark wherever the coat permits it.
      for(int y=int(root.y)-16;y<=int(root.y)+29;y++)for(int x=int(root.x)-20;x<=int(root.x)+20;x++){
       const Color expected=GetImageColor(exposed,x,y),original=GetImageColor(cloth,x,y);
       const Color resting=GetImageColor(closed,x,y),actual=GetImageColor(assembled,x,y);
       const Color leaf=GetImageColor(moss,x,y);
       if(leaf.a==255&&expected.a>=246&&difference(leaf,expected)>9){
        mossOverBark[arm.side>0]++;
        piercedMoss[arm.side>0]+=difference(leaf,actual)>2;
       }
       if(original.a!=255||resting.a!=255||actual.a!=255)continue;
       if(y<std::min(root.y,farRoot.y)-7.f&&std::abs(x-root.x)<4.f){
        fixedRoots++;
        shiftedRoots+=difference(resting,actual)>1;
       }
       // The shorter bend often reveals only part of a texel through a
       // feathered leaf. Verify that real moss coverage retreats and the
       // assembled colour gets closer to the opaque bark underneath.
       const int opening=int(GetImageColor(closedMoss,x,y).a)-leaf.a;
       if(opening>=18&&difference(resting,actual)>7){
        if(edgeOn)edgeOnFlex[arm.side>0]++;
        if(expected.a>=246&&difference(expected,resting)-difference(expected,actual)>5)
         uncoveredSockets[arm.side>0]++;
       }
       if(expected.a<16&&difference(resting,actual)>9)mossPigment[arm.side>0]++;
      }
      for(float y:{11.f,13.f,15.f,17.f,19.f,20.f})for(float x:{-9.f,-6.f,-3.f,0.f,3.f,6.f,9.f}){
       if(y>19.f&&std::abs(x)>6.f)continue;
       const auto at=keeper::pointOnBody(mesh,{socketUV.x+x,socketUV.y+y});
       const float row=16.f+(at.x-arm.shoulder.x)*axis.x+(at.y-arm.shoulder.y)*axis.y;
       if(row<keeper::sleeveCloakEdge(arm.depth)+keeper::SleeveSeamFeather||
          keeper::coverage(arm,0,at)<.75f)continue;
       const auto pixel=project(at);
       const auto expected=GetImageColor(cloth,int(pixel.x),int(pixel.y));
       if(expected.a!=255)continue;
       const auto actual=GetImageColor(stationary,int(pixel.x),int(pixel.y));
       protectedPixels[arm.side>0]++;
       if(y>=19.f)hemPixels[arm.side>0]++;
       clothIntact&=difference(expected,actual)<=1&&actual.a==255;
      }
      const auto& hinge=marsh_keeper_shoulder::FoliageHinge;
      const float pressure=arm.side>0?fallback.motion.x:fallback.motion.y;
      const float outward=std::clamp(arm.side*foliage.view.y-across*hinge[3],-1.f,1.f);
      if(pressure>.20f)for(int twig:{-1,1}){
       const auto& rect=viewRect(p);
       const auto& tex=viewPainting(p).pages[rect.page].texture;
       const Vector2 uv{rect.x-rect.left+socketUV.x,rect.y-rect.top+socketUV.y};
       const auto& sprigs=marsh_keeper_shoulder::FoliageSprigs;
       const Vector2 pivot{-outward*hinge[0]-twig*sprigs[0],hinge[1]};
       const float lag=arm.side>0?fallback.tips.x:fallback.tips.y;
       const auto trunkAxis=Vector2Subtract(mesh.vertex[1],mesh.vertex[0]);
       const float roll=std::atan2(trunkAxis.y,trunkAxis.x);
       const float angle=roll-(twig<0?pressure:lag)*(outward*hinge[2]+twig*sprigs[1]);
       const auto spun=keeper::rotate(pivot,angle),base=keeper::rotate(pivot,roll);
       const Vector2 position{root.x+base.x-spun.x,root.y+base.y-spun.y};
       // Compare interior leaf texels with a regular rigid DrawTexturePro
       // card sampled from the same paint, independently of the coat mesh.
       BeginTextureMode(target);ClearBackground(BLANK);
       const float half=12.f/mesh.paintWidth;
       beginInk(p,0,{},{},{});
       DrawTexturePro(tex,{uv.x-half,uv.y+6.f,2*half,16.f},{position.x,position.y,24.f,16.f},
                     {12.f,-6.f},angle*(180.f/PI),WHITE);
       EndShaderMode();
       EndTextureMode();
       Image card=LoadImageFromTexture(target.texture);ImageFlipVertical(&card);
       for(float y:{14.f,16.f,18.f})for(float distance:{7.f,8.f,9.f}){
        const float x=twig*distance;
        const auto tip=keeper::rotate({x,y},angle);
        const int px=int(position.x+tip.x),py=int(position.y+tip.y);
        const Vector2 otherPivot{-outward*hinge[0]+twig*sprigs[0],hinge[1]};
        const auto other=keeper::rotate({px+.5f-root.x-otherPivot.x,py+.5f-root.y-otherPivot.y},
                                        (twig<0?lag:pressure)*(outward*hinge[2]-twig*sprigs[1]));
        if(twig*(other.x+otherPivot.x+.16f*(other.y+otherPivot.y-16.f))<3.f)continue;
        Vector2 cell{};
        const Vector2 at{px+.5f-112.f,py+.5f-176.f};
        if(bodyCoverage(p,mesh,at,&cell)<.99f||cell.y<socketUV.y+11.5f||
           visibleBellAlpha(p,mesh,metal,at)>.02f)continue;
        const Color expected=GetImageColor(card,px,py),actual=GetImageColor(unlayered,px,py);
        if(expected.a!=255||actual.a!=255)continue;
        rigidSamples[arm.side>0]++;
        rigidMatches[arm.side>0]+=difference(expected,actual)<=2;
       }
       UnloadImage(card);
      }
      // The centre of the near upper arm below the loose tips must stay
      // visible even where the torso is opaque. Test the final composite,
      // not just the joint positions or the isolated leaf cut-out.
      const auto elbow=project(arm.elbow);
      const auto along=Vector2Normalize(Vector2Subtract(elbow,root));
      for(float d:{26.f,28.f,30.f})for(float offset:{-3.f,0.f,3.f}){
       const int x=int(root.x+along.x*d+along.y*offset);
       const int y=int(root.y+along.y*d-along.x*offset);
       const Color expected=GetImageColor(exposed,x,y);
       if(expected.a!=255||GetImageColor(cloth,x,y).a!=255)continue;
       if(visibleBellAlpha(p,mesh,metal,{x+.5f-112.f,y+.5f-176.f})>.001f)continue;
       const Color actual=GetImageColor(assembled,x,y);
       ++bicepsSamples[arm.side>0];
       bicepsCovered[arm.side>0]+=actual.a!=255||difference(expected,actual)>2;
      }
      for(float t:{.33f,.49f,.65f,.79f}){
       const auto at=project({interpolate(arm.elbow.x,arm.cuff.x,t),interpolate(arm.elbow.y,arm.cuff.y,t)});
       for(int y=int(at.y)-2;y<=int(at.y)+2;y++)for(int x=int(at.x)-4;x<=int(at.x)+4;x++){
        const Color expected=GetImageColor(exposed,x,y),original=GetImageColor(cloth,x,y);
        const Color actual=GetImageColor(assembled,x,y);
        if(original.a==255&&expected.a>=246&&actual.a>=246&&difference(expected,actual)<=5&&
           difference(original,actual)>10)
         visibleForearms[arm.side>0]++;
       }
      }
      UnloadImage(exposed);UnloadImage(closed);UnloadImage(stationary);
      UnloadImage(moss);UnloadImage(closedMoss);UnloadImage(unlayered);
     }
    }
    UnloadImage(assembled);UnloadImage(cloth);
   }
   UnloadRenderTexture(target);
   report<<"Keeper solid sleeve layers (right, left) / wrong depth order: "
         <<solidViews[0]<<", "<<solidViews[1]<<" / "<<depthOrderErrors
         <<", max RGBA difference: "<<biggestDepthDelta<<'\n';
   report<<"Keeper opaque forearm samples over the near flank (right, left): "
         <<visibleForearms[0]<<", "<<visibleForearms[1]<<'\n';
   report<<"Keeper shoulder pixels uncovered / leaf pigment moved / fixed seam (right, left): "
         <<uncoveredSockets[0]<<", "<<uncoveredSockets[1]<<" / "<<mossPigment[0]<<", "<<mossPigment[1]
         <<" / "<<fixedRoots-shiftedRoots<<" of "<<fixedRoots<<'\n';
   report<<"Keeper rigid leaf texels compared to a flat rotated card (right, left): "
         <<rigidMatches[0]<<" of "<<rigidSamples[0]<<", "<<rigidMatches[1]<<" of "<<rigidSamples[1]<<'\n';
   report<<"Keeper visible bell preserves its bronze (right, left): "
         <<bronzeMatches[0]<<" of "<<bronzeSamples[0]<<", "<<bronzeMatches[1]<<" of "<<bronzeSamples[1]<<'\n';
   check(rigidSamples[0]>35&&rigidSamples[1]>35&&rigidMatches[0]==rigidSamples[0]&&rigidMatches[1]==rigidSamples[1],
         "keeper leaf details match the original paint under a rigid rotation and translation");
   check(bronzeSamples[0]>200&&bronzeSamples[1]>200&&bronzeMatches==bronzeSamples,
         "keeper the visible bell stays in front of the shoulder paint with full bronze colour");
   check(uncoveredSockets[0]>10&&uncoveredSockets[1]>10&&mossPigment[0]>50&&mossPigment[1]>50,
         "keeper both hems flex over the swinging sleeves and reveal bark on their exposed edge");
   report<<"Keeper moving hem pixels looking along the foliage hinge, right / left: "
         <<edgeOnFlex[0]<<" / "<<edgeOnFlex[1]<<'\n';
   check(edgeOnFlex[0]>10&&edgeOnFlex[1]>10,
         "keeper both leafy hems flex when seen end-on, including where the intact coat hides the shoulder");
   check(fixedRoots>150&&shiftedRoots==0,"keeper the top of each leaf hem remains sewn to the moving torso");
   check(solidViews[0]>40&&solidViews[1]>40&&depthOrderErrors==0,
         "keeper near and far sleeves match the solid depth order under the mantle throughout the turn");
   report<<"Keeper solid walking moss pixels over bark (right, left) / pierced: "
         <<mossOverBark[0]<<", "<<mossOverBark[1]<<" / "<<piercedMoss[0]<<", "<<piercedMoss[1]<<'\n';
   check(mossOverBark[0]>150&&mossOverBark[1]>150&&piercedMoss[0]==0&&piercedMoss[1]==0,
         "each moving shoulder stays below the solid portions of the lifted moss");
   report<<"Keeper upper arm covered below the fringe, right / left: "
         <<bicepsCovered[0]<<" of "<<bicepsSamples[0]<<" / "<<bicepsCovered[1]<<" of "<<bicepsSamples[1]<<'\n';
   check(bicepsSamples[0]>100&&bicepsSamples[1]>100&&bicepsCovered[0]==0&&bicepsCovered[1]==0,
         "keeper near upper arms remain solid below the moss on both approaches from profile");
   check(visibleForearms[0]>40&&visibleForearms[1]>40,
         "keeper keeps each visible forearm solid over its flank in profile");
   report<<"Keeper protected mantle pixels, right and left: "<<protectedPixels[0]<<", "<<protectedPixels[1]<<'\n';
   report<<"Keeper protected lower mantle hem, right and left: "<<hemPixels[0]<<", "<<hemPixels[1]<<'\n';
   check(clothIntact&&hemPixels[0]>30&&hemPixels[1]>30,
         "keeper upper sleeve cannot paint over the shoulder cloth or its hem in a composited turn");
   report<<"Keeper opaque coat samples beside and under the covered bell, left and right: "
         <<clearCoatPixels[0]<<", "<<clearCoatPixels[1]<<" / "<<coveredCoatPixels[0]<<", "<<coveredCoatPixels[1]
         <<", largest RGBA difference: "<<biggestCoatDelta<<'\n';
   check(clearCoatPixels[0]>50&&clearCoatPixels[1]>50&&coveredCoatPixels[0]>50&&coveredCoatPixels[1]>50&&
         biggestCoatDelta<=1,"keeper bell occlusion preserves the original shoulder colors on both sides of the turn");
   report<<"Keeper bronze beside the actual cloak silhouette, left and right: "<<openAirPixels[0]<<", "
         <<openAirPixels[1]<<", largest opacity difference: "<<biggestAirDelta<<'\n';
   check(openAirPixels[0]>0&&openAirPixels[1]>0&&biggestAirDelta<=4,
         "keeper bronze behind the shoulder remains solid beyond the painted coat edge on both sides");
  }
  int open=0;
  for(int bearing:{32,96})for(int step=0;step<8;step++){
   const float t=step/8.f;
   const ActorFrame p{3,bearing,clips::Walk,0,0,t,t,1.f};
   const auto mesh=buildSurface(p);
   for(const auto& arm:keeper::sleeves(p,mesh)){
    const Vector2 mid{interpolate(arm.elbow.x,arm.cuff.x,.61f),
                      interpolate(arm.elbow.y,arm.cuff.y,.61f)};
    if(keeper::coverage(arm,1,mid)<.5f||hitBody(p,mesh,mid))continue;
    const float inward=mid.x<0?1.f:-1.f;
    int gap=0;
    for(int x=1;x<=33;x++){
     const Vector2 tap{mid.x+x*inward,mid.y};
     if(hitBody(p,mesh,tap)){
      open+=gap>=3;
      break;
     }
     if(keeper::coverage(arm,0,tap)>.18f||keeper::coverage(arm,1,tap)>.18f)gap=0;
     else gap++;
    }
   }
  }
  check(open>=24,"keeper leaves visible space between the forearms and the moving mantle from front and back");
  bool planted=keeper::footInk.id&&keeper::stepAt(.08f).lift<.01f&&keeper::stepAt(.78f).lift>8.f;
  bool connected=true;
  constexpr float distance=83.f*turn::RestHeight[3]/(175.f*.92f);
  for(int frame=0;frame<64;frame++){
   const float t=frame/64.f;
   const auto step=keeper::stepAt(t),other=keeper::stepAt(t+.5f);
   planted&=std::min(step.lift,other.lift)<.01f;
   if(t<=.58f)planted&=std::abs(step.advance-distance*(.30f-t))<.002f;
   for(int b=0;b<Facings;b+=4){
    const ActorFrame p{3,b,clips::Walk,0,.22f,t,t,1.f};
    const auto mesh=buildSurface(p);
    for(const auto& leg:keeper::legs(p,mesh)){
     connected&=keeper::coverage(leg,0,leg.ankle)>.55f&&
                keeper::coverage(leg,1,leg.ankle)>.55f&&hit(p,mesh,leg.ankle);
    }
   }
  }
  check(planted,"keeper's opposing steps leave one sole planted and match its travelled distance");
  check(connected,"keeper's shin and foot retain their common painted ankle across the stride");
  const auto extent=[](Texture2D tex,const std::vector<unsigned char>& alpha,int w,int h,
                       int view,int side,bool foot){
   const auto origin=keeper::partOrigin(tex,w,h,view,side,1);
   const float cx=w*.5f,cy=foot?40.f:52.f;
   Vector2 total{};float weight=0.f;
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    const float dx=x-cx,dy=y-cy;
    if(foot?std::hypot(dx,dy/.70f)<=5.f:y<=87)continue;
    const float a=alpha[(origin[1]+y)*tex.width+origin[0]+x];
    weight+=a;total.x+=dx*a;total.y+=dy*a;
   }
   return Vector2{total.x/std::max(1.f,weight),total.y/std::max(1.f,weight)};
  };
  bool turned=keeper::footInk.width==2*keeper::FootW*keeper::PartColumns&&
              keeper::ink.width==2*keeper::SleeveW*keeper::PartColumns;
  bool rearHeels=turned,neutralHands=turned;
  if(turned)for(int side:{-1,1}){
   const auto projectedFoot=[&](int view){return extent(keeper::footInk,keeper::footAlpha,
      keeper::FootW,keeper::FootH,view,side,true);};
   turned&=projectedFoot(0).x>3.f&&projectedFoot(16).y>3.f&&projectedFoot(32).x<-3.f;
   int span[keeper::PartViews]{};
   for(int view=0;view<keeper::PartViews;view++){
    const auto at=keeper::partOrigin(keeper::ink,keeper::SleeveW,keeper::SleeveH,view,side,1);
    const auto rowWidth=[&](int y){
     int opaque=0;
     for(int x=0;x<keeper::SleeveW;x++)opaque+=keeper::alpha[(at[1]+y)*keeper::ink.width+at[0]+x]>=150;
     return opaque;
    };
    for(int y=84;y<=93;y++)span[view]=std::max(span[view],rowWidth(y));
    neutralHands&=rowWidth(80)>=5&&span[view]>=7&&span[view]<=20;
   }
   neutralHands&=std::min(span[0],span[32])>=std::max(span[16],span[48])+3;
   for(int view=46;view<=50;view++){
    const auto at=keeper::partOrigin(keeper::footInk,keeper::FootW,keeper::FootH,view,side,1);
    const auto alpha=[&](int x,int y){return keeper::footAlpha[(at[1]+y)*keeper::footInk.width+at[0]+x];};
    rearHeels&=alpha(20,40)>155&&alpha(20,43)>155;
    for(int y=0;y<keeper::FootH;y++)for(int x=0;x<keeper::FootW;x++)
     if(y<33||x<12||x>28)rearHeels&=alpha(x,y)<65;
   }
  }
  for(int b=0;b<Facings;b++){
   const ActorFrame p{3,b,clips::Walk,0,.27f,.31f,.31f,1.f};
   const auto mesh=buildSurface(p);
   const auto arms=keeper::sleeves(p,mesh);
   const auto legs=keeper::legs(p,mesh);
   const auto view=keeper::partView(p);
   for(int i=0;i<2;i++)turned&=arms[i].view==view&&legs[i].view==view;
   if(b==96)for(const auto& leg:legs)
    rearHeels&=std::abs(leg.ground.y-leg.ankle.y-leg.clearance-3.f)<.01f;
  }
  check(turned,"keeper's hands and visible forefeet turn with the painted body and share its selected facing");
  check(neutralHands,"keeper neutral hands keep a connected wrist and turn from knuckles to their narrow edge");
  check(rearHeels,"keeper's rear heel occludes the toe silhouette and carries the painted ground contact");
 }
 {
  using namespace marsh_art;
  const auto distance=[](Vector2 a,Vector2 b){return std::hypot(a.x-b.x,a.y-b.y);};
  const auto bellAt=[](int heading,float residual,clips::Clip clip,float phase,float weight){
   const ActorFrame pose{3,heading,clip,0,residual,phase,phase,weight};
   return keeper::bellPose(pose,buildSurface(pose));
  };
  bool attached=true,seams=true,turned=true,paintedEdge=true;
  float frontTravel=0.f,pinCoverage=1.f,walkSway=0.f;
  const auto rest=bellAt(32,0,clips::Walk,0,0);
  for(int heading=0;heading<Facings;heading++){
   const float yaw=heading*(2.f*PI/Facings);
   const auto vertical=keeper::projectBell(std::cos(yaw),std::sin(yaw),0.f,0.f);
   turned&=std::abs(std::remainder(vertical.heading-float(heading)/Facings,1.f))<.00001f;
   for(auto clip:{clips::Walk,clips::Attack,clips::Hurt,clips::Death})for(int key=0;key<16;key++){
    const float phase=key/16.f;
    const float weight=clip==clips::Walk?1.f:0.f;
    const ActorFrame pose{3,heading,clip,0,.27f,phase,phase,weight};
    const auto mesh=buildSurface(pose);
    const auto bell=keeper::bellPose(pose,mesh);
    attached&=distance(bell.anchor,keeper::pointOnBody(mesh,bell.socket))<.0001f&&std::isfinite(bell.angle);
    if(bell.fromFront<80.f)pinCoverage=std::min(pinCoverage,registeredAlpha(pose,bell.socket.x,bell.socket.y));
    turned&=std::isfinite(bell.heading)&&std::isfinite(bell.sight);
    if(clip==clips::Walk){
     if(heading==32)frontTravel=std::max(frontTravel,distance(rest.anchor,bell.anchor));
     auto quiet=pose;
     quiet.gaitWeight=0.f;
     const auto hanging=keeper::bellPose(quiet,mesh);
     paintedEdge&=bell.cloak.x==hanging.cloak.x&&bell.cloak.y==hanging.cloak.y&&bell.cloak.z==hanging.cloak.z;
     const float sway=keeper::rotate({0.f,23.f},bell.angle).x-keeper::rotate({0.f,23.f},hanging.angle).x;
     walkSway=std::max(walkSway,std::abs(sway));
    }
    if(clip==clips::Death)continue; // The locked body heading selects one fall side.
    const auto before=bellAt(heading,.4999f,clip,phase,weight);
    const auto after=bellAt((heading+1)%Facings,-.4999f,clip,phase,weight);
    seams&=distance(before.anchor,after.anchor)<.01f&&std::abs(before.angle-after.angle)<.002f&&
           std::abs(std::remainder(before.heading-after.heading,1.f))<.00001f&&
           std::abs(before.fromFront-after.fromFront)<.001f&&std::abs(before.opening-after.opening)<.001f;
   }
   const auto before=bellAt(heading,.13f,clips::Walk,.9999f,1.f);
   const auto after=bellAt(heading,.13f,clips::Walk,.0001f,1.f);
   seams&=distance(before.anchor,after.anchor)<.03f&&std::abs(before.angle-after.angle)<.003f;
  }
  const auto rear=bellAt(96,0,clips::Walk,.4f,1.f);
  const auto cast=bellAt(32,0,clips::Attack,.48f,0.f);
  const auto farCast=bellAt(96,0,clips::Attack,.48f,0.f);
  const keeper::BellPose leftProfile=bellAt(0,0,clips::Walk,0.f,0.f),rightProfile=bellAt(64,0,clips::Walk,0.f,0.f);
  const auto leftCast=bellAt(0,0,clips::Attack,.48f,0.f);
  const float castTurn=360.f*std::abs(std::remainder(leftCast.heading-leftProfile.heading,1.f));
  const auto left=keeper::bellTilt(clips::Walk,.35f),right=keeper::bellTilt(clips::Walk,.85f);
  const auto lift=keeper::bellTilt(clips::Attack,.52f);
  check(turnedBell()&&bellPaint.texture.id&&!bellPaint.alpha.empty()&&turned&&keeper::hasBellMotion&&
        left.x-right.x>.06f&&lift.x>.40f&&castTurn>12.f,
        "keeper bell projects the Blender swing and turning torso into a shared directional view");
  const auto lipWidth=[](const keeper::BellPose& bell){
   int width=0;
   for(int y=19;y<=34;y++){
    int solid=0;
    for(int x=-17;x<=17;x++){
     const auto offset=keeper::rotate({x+.5f,y+.5f},bell.angle);
     solid+=keeper::bellAlpha(bell,{bell.anchor.x+offset.x,bell.anchor.y+offset.y})>=.94f;
    }
    width=std::max(width,solid);
   }
   return width;
  };
  const int faceWidth=lipWidth(rest),leftWidth=lipWidth(leftProfile),rightWidth=lipWidth(rightProfile);
  report<<"Keeper bell solid width front / left / right: "<<faceWidth<<" / "<<leftWidth<<" / "<<rightWidth
        <<" logical pixels; view change lifting from the left: "<<castTurn<<" degrees\n";
  check(faceWidth>=24&&std::min(leftWidth,rightWidth)>=.59f*faceWidth&&
        std::max(leftWidth,rightWidth)<=.77f*faceWidth,
        "keeper bell lip foreshortens on both sides around the same fixed hanger");
  report<<"Keeper bell sight at rest, at the front cast and from its rear: "
        <<rest.sight<<" / "<<cast.sight<<" / "<<farCast.sight<<'\n';
  check(rest.sight<-.12f&&cast.sight>.17f&&farCast.sight<-.64f&&cast.opening-rest.opening>.24f&&
        leftProfile.angle<-.15f&&leftProfile.angle>-.34f&&rightProfile.angle>.15f&&rightProfile.angle<.34f,
        "the chest tilts the bell in opposite screen directions and the cast reveals its hollow only toward the viewer");
  const auto mark=[](const keeper::BellPose& bell){
   const auto offset=keeper::rotate({0.f,12.f},bell.angle);
   return Vector2{bell.anchor.x+offset.x,bell.anchor.y+offset.y};
  };
  const ActorFrame rearPose{3,96,clips::Walk,0,0,.4f,.4f,1.f};
  check(keeper::bellAlpha(rest,mark(rest))>.75f&&keeper::bellInFront(rest,rest.socket)==1.f&&
        visibleBellAlpha(rearPose,buildSurface(rearPose),rear,mark(rear))<.001f,
        "keeper bell bronze participates in the cursor silhouette and is covered at the rear");
  check(attached&&frontTravel>.6f&&rear.fromFront==180.f,
        "keeper bell hanger follows the posed torso in every gait, cast and fall and hides from behind");
  report<<"Keeper collar opacity under hanger: "<<pinCoverage<<"; independent gait sway at the rim: "<<walkSway<<'\n';
  check(pinCoverage>.72f&&walkSway>.30f&&walkSway<1.75f&&paintedEdge,
        "bell follows the painted collar and the mantle edge stays fixed in the paint as the rim swings");
  check(seams,"keeper bell pose and cloak occlusion remain continuous through facing and gait seams");
  bool steadyFront=true;
  float firstHookTravel=0.f,firstRimTravel=0.f,largestHookStep=0.f;
  for(int side:{-1,1})for(float phase:{-1.f,.02f,.18f,.36f,.50f,.68f,.91f}){
   const float gait=std::max(0.f,phase),weight=phase<0.f?0.f:1.f;
   float previous=0.f,neutralRim=0.f;
   for(int angle=0;angle<=70;angle++){
    const float coordinate=(90.f-side*angle)*Facings/360.f;
    const int bearing=int(std::lround(coordinate));
    const ActorFrame pose{3,bearing,clips::Walk,0,coordinate-bearing,gait,gait,weight};
    const auto mesh=buildSurface(pose);
    const auto bell=keeper::bellPose(pose,mesh);
    const auto chest=keeper::pointOnBody(mesh,{102.f,bell.socket.y});
    const float hook=side*(bell.anchor.x-chest.x);
    const float rim=hook+side*keeper::rotate({0.f,23.f},bell.angle).x;
    steadyFront&=bodyCoverage(pose,mesh,bell.anchor)>.88f;
    if(angle==0)neutralRim=rim;
    else{
     const float step=hook-previous;
     steadyFront&=step>0.f;
     largestHookStep=std::max(largestHookStep,step);
    }
    if(angle==15){
     firstHookTravel=std::max(firstHookTravel,hook);
     firstRimTravel=std::max(firstRimTravel,rim-neutralRim);
    }
    previous=hook;
   }
  }
  report<<"Keeper bell first 15 degrees relative to chest, hook and rim: "<<firstHookTravel<<" / "<<firstRimTravel
        <<" logical pixels; largest hook step per degree: "<<largestHookStep<<'\n';
  check(steadyFront&&firstHookTravel<8.f&&firstRimTravel<10.f&&largestHookStep<.58f,
        "keeper bell hook follows the collar through a continuous initial turn in either direction");
  float maxBacktrack=0.f;
  bool completesTurn=true;
  int starts=0;
  for(int side:{-1,1})for(float pace:{1.f,PatrolSpeedFactor})for(bool walking:{false,true})
   for(int phase=0;phase<32;phase++){
    Enemy actor{};
    actor.type=BellKeeper;
    actor.animation=keeperFrontMotion(phase/32.f,walking);
    float furthest=side*keeperBellReading(actor).hook;
    for(int tick=0;tick<60;tick++){
     stepKeeperSide(actor,side,1.f/60.f,pace);
     const auto sample=keeperBellReading(actor);
     if(sample.angle>65.f)break;
     const float hook=side*sample.hook;
     furthest=std::max(furthest,hook);
     maxBacktrack=std::max(maxBacktrack,furthest-hook);
    }
    completesTurn&=keeperBellReading(actor).angle>65.f;
    starts++;
   }
  report<<"Keeper starts from camera to lateral walk: "<<starts<<", largest reverse hook travel: "<<maxBacktrack
        <<" logical pixels\n";
  check(completesTurn&&maxBacktrack<.10f,"keeper bell attachment follows the first step into a lateral walk");
  bool progressive=true;
  float minWalkTurn=180.f,maxWalkTurn=0.f,largestWalkStep=0.f,largestCastStep=0.f;
  for(int sideSign:{-1,1})for(float phase:{0.f,.18f,.36f,.48f,.53f,.68f,.92f}){
   int startsCovering=-1,finishesCovering=-1;
   float previous=1.f;
   const bool cast=phase==.48f||phase==.53f;
   for(int step=0;step<=48;step++){
    const int fromProfile=16-step;
    const int bearing=((sideSign>0?fromProfile:Facings/2-fromProfile)+Facings)%Facings;
    const ActorFrame pose{3,bearing,cast?clips::Attack:clips::Walk,0,0,phase,phase,cast||phase==0.f?0.f:1.f};
    const auto mesh=buildSurface(pose);
    const auto bell=keeper::bellPose(pose,mesh);
    float coverage=0.f,uncoveredArea=0.f;
    int opaque=0,clear=0,hidden=0;
    for(int y=-4;y<=34;y++)for(int x=-17;x<=17;x++){
     const auto offset=keeper::rotate({x+.5f,y+.5f},bell.angle);
     const Vector2 point{bell.anchor.x+offset.x,bell.anchor.y+offset.y};
     const float original=keeper::bellAlpha(bell,point);
     if(original<=0.f)continue;
     const float visible=visibleBellAlpha(pose,mesh,bell,point);
     uncoveredArea+=original;
     coverage+=visible;
     if(original<.94f)continue;
     opaque++;
     clear+=visible>=.91f;
     hidden+=visible<=.04f;
    }
    const float fraction=coverage/std::max(1.f,uncoveredArea);
    const float delta=std::abs(fraction-previous);
    auto& largestStep=cast?largestCastStep:largestWalkStep;
    largestStep=std::max(largestStep,delta);
    progressive&=opaque>=275&&clear+hidden>=opaque*.86f&&delta<(cast?.125f:.11f)&&fraction<=previous+.012f;
    if(startsCovering<0&&fraction<.90f)startsCovering=step;
    if(finishesCovering<0&&fraction<.10f)finishesCovering=step;
    if(step==0)progressive&=fraction>.98f;
    if(step==10)progressive&=fraction>.83f;
    if(step==32)progressive&=fraction<.015f;
    if(step==48)progressive&=coverage<.001f&&hidden==opaque;
    previous=fraction;
   }
   const float degrees=(finishesCovering-startsCovering)*360.f/Facings;
   progressive&=startsCovering>0&&degrees>=(cast?25.f:33.f);
   if(!cast){minWalkTurn=std::min(minWalkTurn,degrees);maxWalkTurn=std::max(maxWalkTurn,degrees);}
  }
  report<<"Keeper bell's 90% to 10% visible arc at rest and in gait: "<<minWalkTurn<<" to "<<maxWalkTurn
        <<" degrees; largest single step in gait and at cast: "<<100*largestWalkStep<<" / "<<100*largestCastStep
        <<" percentage points\n";
  check(progressive,"painted cloak gradually covers the solid bronze on both sides while idle, walking or casting");
 }
 {
  using namespace marsh_art;
  constexpr int width=224,height=164,anchor=122;
  const auto target=LoadRenderTexture(width,height);
  float ratio=1.f,bellyDrift=0.f;
  bool contained=target.id!=0,bellyPainted=true;
  auto bounds=[&](Enemy& e,float fall){
   BeginTextureMode(target);ClearBackground(BLANK);
   actor(e,width*.5f,anchor,BLANK,nullptr,false,1.f/actorScale(0),fall);
   EndTextureMode();
   Image rendered=LoadImageFromTexture(target.texture);
   int lo=height,hi=-1;
   if(rendered.data){
    ImageFlipVertical(&rendered);
    const auto* pixels=static_cast<const Color*>(rendered.data);
    for(int y=0;y<height;y++)for(int x=0;x<width;x++)if(pixels[y*width+x].a>120){
     lo=std::min(lo,y);hi=std::max(hi,y);contained&=x>0&&x<width-1&&y>0&&y<height-1;
    }
    if(fall==1.f){
     // Spread paws change the lowest row of the painted silhouette. The belly
     // registered to the peat is the contact point of the settled torso.
     const auto belly=surface(actorFrame(e,fall)).toadBelly;
     bellyDrift=std::max(bellyDrift,std::abs(belly.y-toad::RestingBellyY));
     const int x=int(width*.5f+belly.x),y=int(anchor+belly.y);
     bool painted=false;
     if(x>=2&&x<width-2&&y>=2&&y<height-2)
      for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++)
       painted|=pixels[(y+dy)*width+x+dx].a>120;
     bellyPainted&=painted;
    }
    UnloadImage(rendered);
   }
   contained&=hi>=lo;
   return hi-lo+1;
  };
  for(int bearing=0;bearing<Facings;bearing+=8){
   Enemy frog{};frog.type=PeatToad;frog.abilityCd=60.f;
   frog.deathMotion.facingInitialized=frog.deathMotion.motionInitialized=true;
   const float yaw=bearing*2.f*PI/Facings;
   frog.deathMotion.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
   const auto entry=bounds(frog,0.f),rest=bounds(frog,1.f);
   ratio=std::min(ratio,float(rest)/std::max(1,entry));
  }
  UnloadRenderTexture(target);
  report<<"Settled toad's minimum height fraction and belly contact error: "<<ratio<<" / "<<bellyDrift<<" px\n";
  check(contained&&bellyPainted&&ratio>.76f&&bellyDrift<.01f,
        "in sixteen render views the toad's corpse keeps its curved back and its belly touches the peat");
 }
 check(turn,"marsh creatures follow continuous headings through all 128 cels including the wrap to east");
 check(still,"marsh corpses retain their continuous heading through the final pose");
 check(walk,"each marsh creature advances its walking clip");
 check(attack,"each marsh creature selects attack poses during its windup");
 check(hurt,"each marsh creature selects recoil poses after taking damage");
 check(death,"each marsh creature reaches the final pose of its death clip");
 Enemy keeper{};keeper.type=BellKeeper;
 const auto& toll=enemyAbilityProfile(BellKeeper);
 keeper.abilityAge=.1f*toll.windup;
 const auto lift=marsh_art::actorFrame(keeper);
 keeper.abilityAge=toll.windup;
 const auto ring=marsh_art::actorFrame(keeper);
 keeper.abilityAge=toll.duration()-.01f;
 const auto lower=marsh_art::actorFrame(keeper);
 check(lift.clip==marsh_actor_frames::Attack&&ring.clip==lift.clip&&lower.clip==lift.clip&&
       lift.frame<ring.frame&&ring.frame<lower.frame,"the keeper swings the bell through the release of its wave");
}

template<class Check>
void verifyJackalTurn(Check check,std::ostream& report){
 namespace jackal=volcano_actors::jackal_blender;
 const bool ready=jackal::ready()&&!volcano_actors::jackal_rig::ready();
 check(ready,"jackal uses baked Blender frames in the game renderer");
 if(!ready)return;
 Enemy e{135,DuneJackalType,{20,20},{20,20},100,100};
 auto& a=e.animation;
 a.facingInitialized=a.motionInitialized=true;
 bool facings=true,walk=true,padded=true,feet=true,actions=true;
 int sampled=0;
 for(int i=0;i<jackal::Facings;i++){
  const float yaw=i*2*PI/jackal::Facings;
  a.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
  a.moveBlend=0;
  const auto standing=jackal::select(e,-1);
  facings&=standing.facing==i&&standing.index==jackal::Walk;
  a.moveBlend=1;
  for(int p=0;p<jackal::Walk;p++){
   a.phase=float(p)/jackal::Walk;
   const auto frame=jackal::select(e,-1);
   const auto& page=jackal::pages[frame.facing/jackal::PerPage];
   const auto rect=jackal::tile(frame);
   facings&=frame.facing==i&&frame.index==p;
   int top=jackal::Height,bottom=-1,filled=0;
   for(int y=0;y<jackal::Height;y++)for(int x=0;x<jackal::Width;x++){
    const auto alpha=page.alpha.at(int(rect.x)+x,int(rect.y)+y);
    if(alpha<128)continue;
    padded&=x>0&&x<jackal::Width-1&&y>0&&y<jackal::Height-1;
    top=std::min(top,y);bottom=std::max(bottom,y);filled++;
   }
   walk&=filled>=650;
   feet&=top<47&&bottom>=jackal::AnchorY-8&&bottom<jackal::AnchorY+22;
   ++sampled;
  }
  e.windup=.25f*meleeWindup(e.type);
  const auto bite=jackal::select(e,-1);
  e.windup=0;
  actions&=bite.facing==i&&bite.index>jackal::Walk&&bite.index<=jackal::Walk+jackal::Attack;
  e.deathMotion=a;
  for(int side:{-1,1}){
   e.deathDirection={float(side),float(-side)};
   const auto down=jackal::select(e,1);
   const int first=jackal::Walk+1+jackal::Attack+(side>0?jackal::Fall:0);
   actions&=down.facing==i&&down.index==first+jackal::Fall-1;
  }
 }
 a.moveBlend=1;a.phase=1;
 check(facings,"jackal holds the walk phase while using all baked headings");
 check(jackal::select(e,-1).index==0,"jackal walk wraps back to the first frame");
 check(walk,"all jackal walking frames contain a full painted silhouette");
 check(padded,"jackal silhouette stays inside the padded atlas cells");
 check(feet,"jackal walk stays registered to its common ground anchor");
 check(actions,"jackal bite and both falls select baked Blender frames");
 report<<"Jackal sampled walking frames: "<<sampled<<'\n';
}

inline Image marshReviewImage(RenderTexture2D target,Camera2D camera={{0,0},{0,0},0,1}){
 BeginTextureMode(target);ClearBackground(Ink);BeginMode2D(camera);
 native_world::beginOpaqueFrame();drawWorld();native_world::finishOpaqueBackground();actor_art::finishShadowFrame();
 EndMode2D();EndTextureMode();
 Image image=LoadImageFromTexture(target.texture);
 ImageFlipVertical(&image);
 return image;
}

inline bool captureMarshRig(const fs::path& output,bool leechReview=false,bool shadowsReview=false){
 game=Game(12593);
 game.activateField(WorldLocation::Swamp);
 welcome=paused=help=false;intro={};towerStory={};
 game.player=marsh::Ferry+V{5,3};
 game.messageTime=0;
 mouse={-9900,-9900};hovered={};
 prepareCanvas(1.f);
 game.props.erase(std::remove_if(game.props.begin(),game.props.end(),[leechReview,shadowsReview](const Prop& prop){
  const auto at=screen(prop.pos);
  return at.x>(leechReview||shadowsReview?145:303)&&at.x<(shadowsReview?925:805)&&at.y>196&&at.y<675;
 }),game.props.end());
 constexpr const char* names[]={"review","kontrola-skret","kontrola-krok","atak","podparcie-przod","podparcie-tyl",
                                "pelzanie-pijawki","cienie-mokradel"};
 constexpr int leechPass=std::size(names)-2,shadowPass=leechPass+1;
 const int first=shadowsReview?shadowPass:leechReview?leechPass:0;
 const int last=shadowsReview||leechReview?first+1:leechPass;
 const Vector2 centers[]={{386,451},{664,469}};
 if(!marsh_art::ready())return false;
 auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const double start=GetTime();
 bool passed=true;
 for(int pass=first;pass<last&&passed;pass++){
  fs::create_directories(output/names[pass]);
  const bool shadows=pass==shadowPass;
  const bool hasLeech=pass==leechPass||shadows;
  const bool orbiting=pass==0||hasLeech;
  const int frames=orbiting?192:60;
  const bool casting=pass==3;
  const bool fixedHop=pass==2||pass==4||pass==5;
  LeechReviewStep crawl;
  if(hasLeech)for(int i=0;i<frames*2;i++)crawl.step(i,frames);
  for(int frame=0;frame<frames&&passed;frame++){
   game.enemies.clear();
   game.time=1.28f;
   for(int i=0;i<(pass==leechPass?1:2);i++){
    const bool crawling=hasLeech&&i==0,wisp=shadows&&i==1;
    const float orbit=frame*2*PI/frames;
    const float direction=i?PI*.5f:pass==2?PI:pass==5?PI*1.5f:PI*.5f;
    const float yaw=casting?1.28f:fixedHop?direction:orbit+i*PI;
    const float cycle=crawling?MarshLeechCrawlCycle:wisp?35.f:i?BellKeeperWalkCycle:PeatToadHopCycle;
    const float radius=crawling?7.f*cycle/(2*PI):wisp?9.f*cycle/(2*PI):i?53.f:56.f;
    Vector2 at=centers[i];
    if(crawling)at.x-=40.f;
    if(wisp)at.x+=54.f;
    if(orbiting){at.x+=radius*std::sin(yaw);at.y-=radius*std::cos(yaw)*ActorGroundSquash;}
    if(fixedHop&&i==0){
     const float travel=PeatToadHopCycle*(float(frame)/frames-.5f);
     at.x+=travel*std::cos(yaw);at.y+=travel*std::sin(yaw)*ActorGroundSquash;
    }
    const V point=toWorld(at);
    Enemy actor{500+i,crawling?MarshLeech:wisp?MarshLight:i?BellKeeper:PeatToad,point,point,100,100};
    auto& motion=actor.animation;
    motion.facingInitialized=motion.motionInitialized=true;
    motion.moving=!casting;
    motion.phase=pass==1?.24f:fixedHop?float(frame)/frames:std::fmod(orbit*radius/cycle,1.f);
    motion.moveBlend=casting?0.f:1.f;
    motion.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
    if(crawling){
     crawl.step(frame+frames*2,frames);
     motion.phase=crawl.phase;
     motion.facingAngle=crawl.heading;
     actor.crawlGrip=crawl.grip;
    }
    if(casting&&i)actor.abilityAge=enemyAbilityProfile(BellKeeper).duration()*frame/frames;
    game.enemies.push_back(actor);
   }
   prepareLiveWorld();
   Image image=marshReviewImage(target);
   ImageCrop(&image,shadows?Rectangle{164,238,735,296}:hasLeech?Rectangle{170,262,340,279}:Rectangle{242,262,586,279});
   passed=ExportImage(image,(output/names[pass]/TextFormat("%03d.png",frame)).string().c_str());
   UnloadImage(image);
  }
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

inline void prepareMarshBestiary(bool clearForeground=true){
 game=Game(12593);
 game.activateField(WorldLocation::Swamp);
 welcome=paused=help=false;intro={};towerStory={};
 game.player=marsh::Ferry+V{5,3};
 game.messageTime=0;
 game.time=1.28f;
 game.enemies.clear();
 mouse={-9900,-9900};hovered={};
 prepareCanvas(1.f);
 if(clearForeground)game.props.erase(std::remove_if(game.props.begin(),game.props.end(),[](const Prop& prop){
  const auto at=screen(prop.pos);
  return at.x>120&&at.x<930&&at.y>224&&at.y<748;
 }),game.props.end());
}

inline bool captureMarshLandmarkReview(const fs::path& output){
 prepareMarshBestiary(false);
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const auto start=GetTime();
 struct View{int type;V approach;const char* file;};
 constexpr View views[]={{MarshCausewayLantern,{2.1f,-.25f},"Latarnia-groblowa.png"},
                         {MarshSluice,{.1f,-2.65f},"Stary-upust.png"}};
 bool passed=marsh_art::landmarks.id!=0;
 for(const auto& view:views){
  const auto prop=std::find_if(game.props.begin(),game.props.end(),[&](const Prop& p){return p.type==view.type;});
  if(prop==game.props.end()){passed=false;continue;}
  bool found=false;
  for(V offset:{view.approach,view.approach+V{1,0},view.approach+V{0,-1},V{-2.8f,0}}){
   const auto at=prop->pos+offset;
   if(!game.walkable(at))continue;
   game.player=at;
   found=true;
   break;
  }
  if(!found){passed=false;continue;}
  game.facing=normalized(prop->pos-game.player);
  game.animation.face(game.facing.x,game.facing.y);
  prepareLiveWorld();
  const auto at=screen(prop->pos);
  auto frame=marshReviewImage(target);
  ImageCrop(&frame,{at.x-214,at.y-198,536,343});
  passed&=frame.data&&frame.width==536&&frame.height==343&&ExportImage(frame,(output/view.file).string().c_str());
  UnloadImage(frame);
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

inline bool verifyRootCastMoss(std::ostream& report){
 using namespace marsh_art;
 if(!keeper::shoulderGrass.id||!keeper::skin.id)return false;
 int resting=0,earlyLift=0,engaged=0,settled=0,maxDelay=0,staggered=0,lastOverhang=0;
 float riseStep=0.f,fallStep=0.f,overhang=0.f;
 for(int bearing=0;bearing<Facings;bearing++){
  std::array<int,2> firstTouch{-1,-1},firstLift{-1,-1};
  std::array<int,2> lastTouch{-1,-1};
  std::array<float,2> freeLift{};
  std::array<keeper::MossRim,2> previous{},crest{};
  std::array<std::array<int,keeper::RimColumns.size()>,2> lastRaised{};
  for(int step=0;step<=200;step++){
   ActorFrame pose{3,bearing,clips::Attack,0,0.f,step*.005f,0.f,0.f};
   pose.rootCast=true;
   for(const auto& arm:keeper::sleeves(pose,buildSurface(pose))){
    const int side=arm.side>0;
    const auto rim=keeper::mossContact(arm).rim;
    if(keeper::castHemDepth(arm)>0.f){
     if(firstTouch[side]<0)firstTouch[side]=step;
     lastTouch[side]=step;
     freeLift[side]=0.f;
    }else if(firstTouch[side]<0){
     resting++;
     earlyLift+=arm.coverBlend>0.f||arm.canopyLift>0.f||arm.brushReach>0.f;
    }else{
     freeLift[side]=std::max(freeLift[side],*std::max_element(rim.begin(),rim.end()));
    }
    for(std::size_t col=0;col<rim.size();col++){
     const float travel=rim[col]-previous[side][col];
     riseStep=std::max(riseStep,travel);
     fallStep=std::max(fallStep,-travel);
     crest[side][col]=std::max(crest[side][col],rim[col]);
     if(rim[col]>1.f)lastRaised[side][col]=step;
    }
    previous[side]=rim;
    if(firstLift[side]<0&&arm.canopyLift>.025f)firstLift[side]=step;
   }
  }
  for(int side=0;side<2;side++){
   if(firstTouch[side]>0&&firstLift[side]>=firstTouch[side]){
    engaged++;
    maxDelay=std::max(maxDelay,firstLift[side]-firstTouch[side]);
   }
   settled+=*std::max_element(previous[side].begin(),previous[side].end())==0.f;
   overhang=std::max(overhang,freeLift[side]);
   lastOverhang=std::max(lastOverhang,*std::max_element(lastRaised[side].begin(),lastRaised[side].end())-lastTouch[side]);
   int firstStrip=201,lastStrip=0;
   for(std::size_t col=0;col<crest[side].size();col++)if(crest[side][col]>8.f){
    firstStrip=std::min(firstStrip,lastRaised[side][col]);
    lastStrip=std::max(lastStrip,lastRaised[side][col]);
   }
   staggered+=firstStrip<lastStrip;
  }
 }
 report<<"Keeper roots moss timing rest samples / early lifts / shoulders engaged / max delay: "
       <<resting<<" / "<<earlyLift<<" / "<<engaged<<" / "<<maxDelay*.005f<<" cast phase\n";
 report<<"Keeper roots moss easing rise / fall per .005 phase / settled: "
       <<riseStep<<" / "<<fallStep<<" px / "<<settled<<" shoulders\n";
 report<<"Keeper roots moss landing staggered shoulders / free lift / time above one pixel: "
       <<staggered<<" / "<<overhang<<" px / "<<lastOverhang*.005f<<" cast phase\n";
 const auto target=LoadRenderTexture(248,272);
 if(!target.id)return false;
 const auto project=[](Vector2 p){return Vector2{124.f+p.x,233.f+p.y};};
 const auto capture=[&](const auto& draw){
  BeginTextureMode(target);ClearBackground(BLANK);native_world::beginSourceOver();
  draw();EndBlendMode();EndTextureMode();
  auto image=LoadImageFromTexture(target.texture);ImageFlipVertical(&image);
  return image;
 };
 std::array<int,2> covered{},lifted{},pierced{},underCollar{},collarLeaks{},freeHands{};
 std::array<float,2> oldRise{},newRise{};
 bool pinned=true;
 for(int bearing:{0,15,32,49,64,80,96,112})
  for(float phase:{.20f,.25f,.31f,.37f,.43f,.48f,.53f,.61f,.72f}){
   ActorFrame pose{3,bearing,clips::Attack,0,0.f,phase,0.f,0.f};
   pose.rootCast=true;
   const auto mesh=buildSurface(pose);
   const auto arms=keeper::sleeves(pose,mesh);
   const auto lamp=keeper::bellPose(pose,mesh);
   const auto old=rootsGesture(phase);
   const float load=old.weight*marsh_leech::ease((old.upper-.70f)/1.30f);
   auto previous=arms;
   for(auto& arm:previous){
    arm.castingHem=false;
    arm.castSeat=0.f;
    arm.coverBlend=marsh_leech::ease(load/.65f);
    arm.mossPressure=arm.tipPressure=load;
    const auto key=keeper::sampleMossPress(load);
    arm.canopyLift=key.lift;arm.brushReach=key.brush;
   }
   const auto moss=[&](const auto& sleeves){
    return capture([&]{
     for(const auto& arm:sleeves)if(arm.coverBlend>0.f)
      drawShoulderGrass(pose,arm,WHITE,arm.coverBlend,project,0,&lamp);
    });
   };
   const auto front=moss(arms),oldFront=moss(previous);
   const auto full=capture([&]{drawLayers(pose,mesh,WHITE,0,project);});
   const auto coat=capture([&]{drawLayers(pose,mesh,WHITE,0,project,CoatView::WithoutSleeves);});
   for(std::size_t n=0;n<arms.size();n++){
    const auto& arm=arms[n];
    const int side=arm.side>0;
    const auto raised=keeper::mossContact(arm),former=keeper::mossContact(previous[n]);
    oldRise[side]=std::max(oldRise[side],*std::max_element(former.rim.begin(),former.rim.end()));
    newRise[side]=std::max(newRise[side],*std::max_element(raised.rim.begin(),raised.rim.end()));
    for(float amount:raised.rim)pinned&=keeper::carryRim(arm,-24.f,amount)==0.f;
    const auto bark=capture([&]{beginPartInk(0);drawBarkArm(arm,WHITE,project);EndShaderMode();});
    const auto center=project(arm.shoulder);
    const auto difference=[](Color a,Color b){
     return std::max({std::abs(int(a.r)-b.r),std::abs(int(a.g)-b.g),std::abs(int(a.b)-b.b)});
    };
    const Vector2 upper{arm.elbow.x-arm.shoulder.x,arm.elbow.y-arm.shoulder.y};
    const float lengthSquared=upper.x*upper.x+upper.y*upper.y;
    for(int y=int(center.y)-37;y<int(center.y)+20;y++)
     for(int x=int(center.x)-32;x<int(center.x)+32;x++){
      const auto leaves=GetImageColor(front,x,y),skin=GetImageColor(bark,x,y);
      const auto assembled=GetImageColor(full,x,y),mantle=GetImageColor(coat,x,y);
      const float along=((x+.5f-center.x)*upper.x+(y+.5f-center.y)*upper.y)/lengthSquared;
      // Check the places where the moving moss has openings. At the sewn
      // end, the original opaque collar must still be in front of the bark.
      if(arm.depth>=0.f&&arm.castSeat>=.999f&&along>-.05f&&along<.45f&&leaves.a<195&&
         mantle.a==255&&skin.a>=235&&difference(skin,mantle)>13){
       underCollar[side]++;
       collarLeaks[side]+=difference(assembled,mantle)>3;
      }
      if(leaves.a!=255||skin.a<225)continue;
      if(difference(leaves,skin)<12)continue;
      covered[side]++;
      pierced[side]+=difference(leaves,assembled)>3;
      lifted[side]+=y+.5f<center.y-2.f&&GetImageColor(oldFront,x,y).a<120;
     }
    if(arm.shoulder.y-arm.cuff.y>12.f){
     const auto hand=project(arm.cuff);
     for(int y=int(hand.y)-9;y<=int(hand.y)+9;y++)for(int x=int(hand.x)-9;x<=int(hand.x)+9;x++){
      const auto ink=GetImageColor(bark,x,y),base=GetImageColor(coat,x,y),actual=GetImageColor(full,x,y);
      freeHands[side]+=ink.a>=235&&actual.a>=235&&difference(actual,ink)<=3&&
                       (base.a<20||difference(ink,base)>13);
     }
    }
    UnloadImage(bark);
   }
   for(auto image:{front,oldFront,full,coat})UnloadImage(image);
  }
 UnloadRenderTexture(target);
 report<<"Keeper roots moss lift before / after (right, left): "<<oldRise[0]<<", "<<oldRise[1]
       <<" / "<<newRise[0]<<", "<<newRise[1]<<" px\n";
 report<<"Keeper roots moss above sleeve (right, left) / newly covered / pierced: "
       <<covered[0]<<", "<<covered[1]<<" / "<<lifted[0]<<", "<<lifted[1]<<" / "<<pierced[0]<<", "<<pierced[1]<<'\n';
 report<<"Keeper roots sewn bark samples (right, left) / leaks / free hand samples: "
       <<underCollar[0]<<", "<<underCollar[1]<<" / "<<collarLeaks[0]<<", "<<collarLeaks[1]<<" / "
       <<freeHands[0]<<", "<<freeHands[1]<<'\n';
 return resting>0&&earlyLift==0&&engaged==2*Facings&&maxDelay<=13&&settled==2*Facings&&riseStep<6.f&&fallStep<6.f&&
        staggered>=2*Facings-4&&overhang<3.f&&lastOverhang<=5&&
        pinned&&std::min(newRise[0],newRise[1])>34.f&&std::max(oldRise[0],oldRise[1])<8.f&&
        std::min(covered[0],covered[1])>150&&std::min(lifted[0],lifted[1])>15&&pierced[0]==0&&pierced[1]==0&&
        std::min(underCollar[0],underCollar[1])>100&&collarLeaks[0]==0&&collarLeaks[1]==0&&
        std::min(freeHands[0],freeHands[1])>100;
}

inline bool captureMarshRoots(const fs::path& output){
 using namespace marsh_art;
 if(!marsh_art::ready()||!marsh_roots_art::atlas.id)return false;
 prepareMarshBestiary();
 game.level=100;game.hp=game.maxHp();game.mana=game.maxMana();
 const V toward=normalized(V{1.f,.32f}),base=game.player;
 const float health=enemyInfo(BellKeeper).health;
 V boss{},heroAt{};bool found=false;
 for(int ring=0;ring<=13&&!found;ring++)for(int y=-ring;y<=ring&&!found;y++)for(int x=-ring;x<=ring&&!found;x++){
  const V at=base+V{float(x),float(y)},aim=at+toward*3.35f;
  if(!game.walkable(aim)||!game.enemyPositionClear(at,enemyInfo(BellKeeper).radius)||
     !game.clearEnemySegment(at,aim,enemyInfo(BellKeeper).radius))continue;
  boss=at;heroAt=aim;found=true;
 }
 if(!found)return false;
 game.player=heroAt;game.facing=toward*-1.f;game.animation.face(game.facing.x,game.facing.y);
 prepareLiveWorld();
 const auto heroScreen=screen(heroAt),bossScreen=screen(boss);
 const Vector2 center{(heroScreen.x+bossScreen.x)*.5f,(heroScreen.y+bossScreen.y)*.5f-75.f};
 constexpr float width=314,heightPixels=376,zoom=1.12f;
 const Rectangle crop{center.x-width*.5f,center.y-heightPixels*.5f,width,heightPixels};
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 Enemy keeper{510,BellKeeper,boss,boss,health,health};
 keeper.abilityCd=enemyAbilityProfile(BellKeeper).cooldown;
 keeper.keeperRootsCd=.12f;keeper.animation.faceAim(toward.x,toward.y,true);
 game.enemies.assign(1,keeper);
 int warning=-1,bound=-1,release=-1,attackFrames=0;
 std::array<float,2> restWrist{};
 float handLift=0.f,leastGap=1000.f,aboveShoulders=0.f,handMargin=heightPixels;
 bool passed=true;
 constexpr float tick=1.f/60.f;
 const auto begin=GetTime();
 std::ofstream trace(output/"wiezy.tsv");
 trace<<"tick\twarning\tbound\troot_time\thero_x\thero_y\tattack\thand_lift\tabove_shoulders"
      <<"\tleft_contact\tright_contact\tleft_moss\tright_moss\tleft_rim\tright_rim\n";
 for(int frame=0;frame<262&&passed;frame++){
  auto& caster=game.enemies.front();
  const bool attempt=game.rootBound();
  const V previous=game.player;
  game.sounds.clear();
  game.update(tick,attempt?toward:V{},attempt,true);
  const bool casting=caster.keeperRootsCasting;
  const bool held=game.rootBound();
  if(warning<0&&casting)warning=frame;
  if(bound<0&&held)bound=frame;
  if(bound>=0&&!held&&release<0)release=frame;
  if(held&&attempt){
   passed&=distance(previous,game.player)<.001f&&game.swing==0&&!game.attack(toward)&&!game.startRoll(toward);
   attackFrames++;
  }
  float height=0.f,raised=0.f;
  std::array<float,2> contact{},moss{},rim{};
  if(casting){
   const auto pose=actorFrame(caster);
   const auto arms=marsh_art::keeper::sleeves(pose,buildSurface(pose));
   if(frame==warning)restWrist={arms[0].cuff.y,arms[1].cuff.y};
   height=std::min(restWrist[0]-arms[0].cuff.y,restWrist[1]-arms[1].cuff.y);
   raised=std::min(arms[0].shoulder.y-arms[0].cuff.y,arms[1].shoulder.y-arms[1].cuff.y);
   aboveShoulders=std::max(aboveShoulders,raised);
   handLift=std::max(handLift,height);
   leastGap=std::min(leastGap,std::hypot(arms[0].cuff.x-arms[1].cuff.x,arms[0].cuff.y-arms[1].cuff.y));
   const auto at=screen(caster.pos);
   const float scale=actorScale(pose.species);
   for(const auto& arm:arms){
    const int side=arm.side==KeeperRightHand;
    contact[side]=marsh_art::keeper::castHemDepth(arm);
    moss[side]=arm.canopyLift;
    const auto edge=marsh_art::keeper::mossContact(arm).rim;
    rim[side]=*std::max_element(edge.begin(),edge.end());
    const float x=zoom*(at.x+arm.cuff.x*scale-center.x),y=zoom*(at.y+arm.cuff.y*scale-center.y);
    handMargin=std::min({handMargin,width*.5f-std::abs(x),heightPixels*.5f-std::abs(y)});
   }
  }
  trace<<frame<<'\t'<<casting<<'\t'<<held<<'\t'<<game.marshRootsRemaining<<'\t'
       <<game.player.x<<'\t'<<game.player.y<<'\t'<<game.swing<<'\t'<<height<<'\t'<<raised<<'\t'
       <<contact[0]<<'\t'<<contact[1]<<'\t'<<moss[0]<<'\t'<<moss[1]<<'\t'<<rim[0]<<'\t'<<rim[1]<<'\n';
  game.messageTime=0;
  prepareLiveWorld();
  auto image=marshReviewImage(target,{center,center,0,zoom});
  ImageCrop(&image,crop);
  passed&=image.data&&image.width==width&&image.height==heightPixels&&
           ExportImage(image,(output/TextFormat("%03d.png",frame)).string().c_str());
  UnloadImage(image);
 }
 const V before=game.player;
 game.update(tick,toward,false);
 const bool releasedMove=distance(before,game.player)>.005f;
 std::ofstream(output/"events.tsv")<<warning<<'\t'<<bound<<'\t'<<release<<'\t'<<attackFrames<<'\t'
                                   <<handLift<<'\t'<<leastGap<<'\t'<<releasedMove<<'\t'<<aboveShoulders<<'\t'<<handMargin<<'\n';
 std::ofstream(output/"review-seconds.txt")<<GetTime()-begin;
 UnloadRenderTexture(target);
 return passed&&warning>=0&&bound-warning>=53&&release-bound>=131&&attackFrames>=130&&
        aboveShoulders>32.f&&leastGap>8.f&&handMargin>13.f&&releasedMove;
}

inline bool captureMarshKeeperReview(const fs::path& output){
 prepareMarshBestiary();
 if(!marsh_art::ready())return false;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const auto folder=output/"dzwonnik";
 fs::create_directories(folder);
 const auto& toll=enemyAbilityProfile(BellKeeper);
 // A fixed camera shows subpixel travel without an integer crop following
 // the actor. Preserve the existing close-up and its frame numbering.
 const auto* review=std::getenv("EMBERFALL_MARSH_KEEPER_REVIEW");
 const bool fixedOrbit=review&&std::strcmp(review,"orbit")==0;
 const int Fps=fixedOrbit?60:30,Orbit=fixedOrbit?256:128,Strides=3;
 const int castFrames=int(std::ceil(toll.duration()*Fps));
 const Vector2 center{737,610};
 const float radius=Strides*BellKeeperWalkCycle/(2.f*PI);
 const auto start=GetTime();
 double renderSeconds=0;
 const auto capture=[&](const Enemy& actor,Rectangle crop){
  const double before=GetTime();
  game.enemies.assign(1,actor);
  prepareLiveWorld();
  Image image=marshReviewImage(target);
  renderSeconds+=GetTime()-before;
  ImageCrop(&image,crop);
  return image;
 };
 const auto take=[&](Vector2 position,float yaw,int walkFrame,bool walking,float castAge){
  const V point=toWorld(position);
  const float health=enemyInfo(BellKeeper).health;
  Enemy actor{510,BellKeeper,point,point,health,health};
  auto& motion=actor.animation;
  motion.facingInitialized=motion.motionInitialized=true;
  motion.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
  motion.phase=float((walkFrame*Strides)%Orbit)/Orbit;
  motion.moving=walking;
  motion.moveBlend=walking?1.f:0.f;
  actor.abilityAge=castAge;
  if(fixedOrbit&&walking)return capture(actor,{center.x-120,center.y-190,240,240});
  const auto at=screen(point);
  return capture(actor,{at.x-108,at.y-182,216,220});
 };
 Image first{};
 bool passed=true;
 for(int sample=0;sample<=Orbit+castFrames&&passed;sample++){
  const bool walking=sample<=Orbit,closing=sample==Orbit;
  const int f=walking?sample:sample-1;
  const int walkFrame=walking?f%Orbit:0;
  const float turn=float(walkFrame)/Orbit;
  // Turn toward the right shoulder first, at full stride through the loop seam.
  const float yaw=.74f-2.f*PI*turn;
  const Vector2 position{center.x-radius*std::sin(yaw),center.y+radius*std::cos(yaw)*ActorGroundSquash};
  Image image=take(position,yaw,walkFrame,walking,walking?-1.f:(f-Orbit+.5f)/Fps);
  if(closing){
   std::ofstream(output/"keeper-orbit-seconds.txt")<<renderSeconds<<'\n';
   passed=first.data&&image.data&&first.width==image.width&&first.height==image.height&&
          first.format==image.format&&!std::memcmp(first.data,image.data,GetPixelDataSize(image.width,image.height,image.format));
   std::ofstream(output/"keeper-loop-closure.txt")<<(passed?"PASS: first and virtual closing frames match pixel for pixel\n":
                                                        "FAIL: virtual closing frame differs from first\n");
  }else{
   if(f==0)first=ImageCopy(image);
   passed=ExportImage(image,(folder/TextFormat("%03d.png",f)).string().c_str());
  }
  UnloadImage(image);
 }
 if(first.data)UnloadImage(first);
 const auto still=output/"dzwonnik-still";
 fs::create_directories(still);
 for(int side:{1,-1})for(int angle=0;angle<=180&&passed;angle+=9){
  Image image=take(center,(90-side*angle)*PI/180.f,0,false,-1.f);
  passed=ExportImage(image,(still/TextFormat("%s-%03d.png",side>0?"right":"left",angle)).string().c_str());
  UnloadImage(image);
 }
 const auto left=output/"dzwonnik-skret-w-lewo";
 fs::create_directories(left);
 std::ofstream trace(left/"tor.tsv");
 trace<<"frame\tangle\thook_x\trim_x\n";
 const V origin=toWorld(center);
 const float health=enemyInfo(BellKeeper).health;
 Enemy actor{510,BellKeeper,origin,origin,health,health};
 actor.animation=keeperFrontMotion(9.f/32.f,false);
 for(int frame=0;frame<77&&passed;frame++){
  if(frame>=12)stepKeeperSide(actor,-1,1.f/60.f);
  const auto reading=keeperBellReading(actor);
  trace<<frame<<'\t'<<reading.angle<<'\t'<<reading.hook<<'\t'<<reading.rim<<'\n';
  Image image=capture(actor,{center.x-151,center.y-176,222,190});
  passed=ExportImage(image,(left/TextFormat("%03d.png",frame)).string().c_str());
  UnloadImage(image);
 }
 if(passed){
  game=Game(12593);game.activateField(WorldLocation::Swamp);
  game.player=marsh::Guardian+V{2.4f,1.15f};game.time=1.28f;game.messageTime=0;
  const auto found=std::find_if(game.enemies.begin(),game.enemies.end(),[](const Enemy& e){return e.type==BellKeeper;});
  passed=found!=game.enemies.end();
  if(passed){
   auto& placed=*found;
   placed.animation=keeperFrontMotion(0.f,false);
   prepareCanvas(1.2f);
   const auto at=screen(placed.pos);
   const auto pose=marsh_art::actorFrame(placed);
   const auto bell=marsh_art::keeper::bellPose(pose,marsh_art::buildSurface(pose));
   const auto local=marsh_art::keeper::rotate({0.f,14.f},bell.angle);
   const float scale=marsh_art::actorScale(pose.species);
   for(bool outline:{false,true}){
    mouse=outline?Vector2{at.x+(bell.anchor.x+local.x)*scale,at.y+(bell.anchor.y+local.y)*scale}:Vector2{-9900,-9900};
    renderScene();
    passed&=(hovered.kind==HoverKind::Enemy&&hovered.index==placed.id)==outline;
    const auto path=output/(outline?"Dzwonnica-pod-kursorem.png":"Dzwonnica.png");
    saveTexture(canvas,path.string());
    passed&=fs::exists(path);
   }
  }
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

inline bool captureMarshMelee(const fs::path& output){
 if(!marsh_art::ready()||!marsh_art::leech::ready())return false;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const auto contactTarget=LoadRenderTexture(248,272);
 if(!contactTarget.id){UnloadRenderTexture(target);return false;}
 int shortSleeveSamples=0,shortSleeveLeaks=0;
 std::ofstream events(output/"melee-events.tsv");
 std::ofstream path(output/"keeper-rail.tsv");
 path<<"take\ttick\tphase\thand\tshoulder_x\tshoulder_y\telbow_x\telbow_y\tfist_x\tfist_y\n";
 const auto begin=GetTime();
 constexpr float tick=1.f/60.f;
 constexpr int ReviewTicks=184;
 struct Take {int type;V bearing;const char* name;};
 constexpr Take takes[]={{MarshLeech,{.96f,-.44f},"pijawka"},
                        {BellKeeper,{.96f,-.44f},"dzwonnik"},
                        {BellKeeper,{.80f,.30f},"dzwonnik-skos"},
                        {BellKeeper,{-.94f,.37f},"dzwonnik-drugi-bok"},
                        {BellKeeper,{-.88f,-.47f},"dzwonnik-od-tylu"},
                        {BellKeeper,{1.f,.97f},"dzwonnik-przod-prawa"},
                        {BellKeeper,{.97f,1.f},"dzwonnik-przod-lewa"}};
 bool passed=true;
 for(const auto& take:takes){
  const int type=take.type;
  const bool rearView=std::string_view(take.name)=="dzwonnik-od-tylu";
  const bool headOn=std::string_view(take.name).find("dzwonnik-przod-")==0;
  const bool shoulderReview=std::getenv("EMBERFALL_MARSH_SHOULDER_REVIEW")&&
           (headOn||std::string_view(take.name)=="dzwonnik-skos"||std::string_view(take.name)=="dzwonnik-drugi-bok");
  const int stride=type==BellKeeper?1:2;
  const V direction=normalized(take.bearing);
  prepareMarshBestiary();
  game.level=100;game.hp=game.maxHp();
  const float distanceToHero=type==MarshLeech?3.17f:2.70f;
  const float radius=enemyInfo(type).radius;
  const V base=game.player;
  V start{},hero{};
  bool found=false;
  for(int ring=0;ring<=14&&!found;ring++)for(int y=-ring;y<=ring&&!found;y++)for(int x=-ring;x<=ring&&!found;x++){
   const V at=base+V{float(x),float(y)};
   const V aim=at+direction*distanceToHero;
   if(!game.walkable(aim)||!game.enemyPositionClear(at,radius)||!game.clearEnemySegment(at,aim,radius))continue;
   start=at;hero=aim;found=true;
  }
  if(!found){passed=false;break;}
  game.player=hero;game.facing=direction*-1.f;
  game.animation.face(game.facing.x,game.facing.y);
  const V anchor=start+(hero-start)*.52f;
  const auto folder=output/take.name;
  fs::create_directories(folder);
  if(shoulderReview)fs::create_directories(output/"bark"/take.name);
  const float hp=enemyInfo(type).health;
  Enemy foe{510,type,start,start,hp,hp};
  foe.abilityCd=60.f;
  foe.animation.faceAim(direction.x,direction.y,true);
  game.enemies.assign(1,foe);
  auto& e=game.enemies.front();
  int wind=-1,hit=-1;
  int locked=0;
  bool handStayed=true;
  int frontLiftSamples=0;
  bool clearsCollar=true;
  float stepHandX=0.f,backwardFromStep=0.f;
  const int expectedHand=hero.x-start.x-(hero.y-start.y)<0.f?KeeperLeftHand:KeeperRightHand;
  const bool outsideLift=keeperTargetLiftArc(direction,expectedHand)<0;
  float approach=0.f,wait=0.f,burst=0.f;
  Vector2 fistDelta{};
  for(int frame=0;frame<ReviewTicks/stride&&passed;frame++){
   for(int sub=0;sub<stride;sub++){
    const auto before=e.pos;
    const float preparation=e.windup;
    const float health=game.hp;
    game.sounds.clear();game.update(tick,{},false);
    game.effects.clear();game.messageTime=0.f;
    const int step=stride*frame+sub;
    if(wind<0&&e.windup>0.f){
     wind=step;
     if(type==BellKeeper){
      locked=e.keeperPunchSide;
      auto crossing=game;
      crossing.player=crossing.enemies.front().pos-direction*.9f;
      crossing.update(tick,{},false);
      handStayed&=crossing.enemies.front().keeperPunchSide==locked&&crossing.enemies.front().keeperPunchArc==e.keeperPunchArc;
      const auto crossingPose=marsh_art::actorFrame(crossing.enemies.front());
      handStayed&=crossingPose.punchArc==e.keeperPunchArc&&crossingPose.punchSide==locked;
     }
    }
    if(type==BellKeeper&&wind>=0&&(e.windup>0.f||e.strike>0.f)){
     handStayed&=e.keeperPunchSide==locked;
     auto struck=e;struck.flash=.08f;
     const auto raised=marsh_art::actorFrame(struck);
     handStayed&=raised.melee&&raised.punchSide==locked;
     const auto joints=marsh_art::keeper::sleeves(raised,marsh_art::buildSurface(raised));
     const auto& arm=joints[joints[0].side!=locked];
     const float forward=-locked*(arm.cuff.x-arm.shoulder.x);
     if(step==wind)stepHandX=forward;
     if(raised.phase<=.25f)backwardFromStep=std::max(backwardFromStep,stepHandX-forward);
     if(outsideLift&&raised.phase>=.16f&&raised.phase<=.33f){
      // Horizontal motion is lateral on the outer arc, including oblique lifts.
      frontLiftSamples++;
      clearsCollar&=locked*(arm.cuff.x-arm.shoulder.x)>18.f&&locked*(arm.elbow.x-arm.shoulder.x)>3.f;
     }
     path<<take.name<<'\t'<<step<<'\t'<<raised.phase<<'\t'<<locked<<'\t'
         <<arm.shoulder.x<<'\t'<<arm.shoulder.y<<'\t'<<arm.elbow.x<<'\t'<<arm.elbow.y<<'\t'
         <<arm.cuff.x<<'\t'<<arm.cuff.y<<'\n';
    }
    if(hit<0&&game.hp<health){
     hit=step;
     if(type==BellKeeper){
      const auto pose=marsh_art::actorFrame(e);
      const auto mesh=marsh_art::buildSurface(pose);
      const auto body=screen(e.pos),target=screen(game.player);
      const float scale=marsh_art::actorScale(pose.species);
      for(const auto& arm:marsh_art::keeper::sleeves(pose,mesh))if(arm.side==e.keeperPunchSide)
       fistDelta={body.x+arm.cuff.x*scale-target.x,body.y+arm.cuff.y*scale-(target.y-73.f)};
     }
    }
    const float travel=distance(before,e.pos);
    if(wind<0)approach+=travel;
    else if(type==MarshLeech&&preparation>0.f){
     if(e.windup>marsh_leech::BiteBurst)wait+=travel;
     else burst+=travel;
    }
    if(e.strike>0.f)e.attack=60.f;
   }
   if(rearView&&e.strike>0.f){
    using namespace marsh_art;
    const auto pose=actorFrame(e);
    const auto mesh=buildSurface(pose);
    const auto arms=keeper::sleeves(pose,mesh);
    const auto& arm=arms[arms[0].side!=locked];
    if(pose.phase<=.60f&&sleeveWrap(arm)>=.999f){
     const auto project=[](Vector2 p){return Vector2{124.f+p.x,238.f+p.y};};
     const auto snap=[&](const auto& draw){
      BeginTextureMode(contactTarget);ClearBackground(BLANK);native_world::beginSourceOver();
      draw();EndBlendMode();EndTextureMode();
      auto im=LoadImageFromTexture(contactTarget.texture);ImageFlipVertical(&im);return im;
     };
     auto onTop=arm;onTop.striking=false;
     const auto grass=snap([&]{drawShoulderGrass(pose,arm,WHITE,keeper::grassLift(arm),project);});
     const auto palm=snap([&]{drawStrikeSleeve(onTop,WHITE,0,project,1.f,BarkSection::Swing);});
     const auto full=snap([&]{drawLayers(pose,mesh,WHITE,0,project);});
     const auto root=project(arm.shoulder);
     const auto colorDistance=[](Color a,Color b){
      return std::max({std::abs(int(a.r)-b.r),std::abs(int(a.g)-b.g),std::abs(int(a.b)-b.b)});
     };
     for(int y=int(root.y)-24;y<=int(root.y)+24;y++)for(int x=int(root.x)-24;x<=int(root.x)+24;x++){
      if(std::hypot(x+.5f-root.x,y+.5f-root.y)>=24.f)continue;
      const auto leaf=GetImageColor(grass,x,y),skin=GetImageColor(palm,x,y);
      if(leaf.a!=255||skin.a<180||colorDistance(leaf,skin)<=10)continue;
      shortSleeveSamples++;
      shortSleeveLeaks+=colorDistance(leaf,GetImageColor(full,x,y))>5;
     }
     for(auto im:{grass,palm,full})UnloadImage(im);
    }
   }
   prepareLiveWorld();
   Image image=marshReviewImage(target);
   const auto pos=screen(anchor);
   ImageCrop(&image,{pos.x-173,pos.y-226,346,287});
   passed=image.data&&image.width==346&&image.height==287&&
          ExportImage(image,(folder/TextFormat("%03d.png",frame)).string().c_str());
   UnloadImage(image);
   if(shoulderReview&&passed&&frame>=41&&frame<=143){
    // Include the area ahead of the fist both in overhead guard and at contact.
    const Vector2 center{pos.x+(headOn?5.f*expectedHand:expectedHand==KeeperRightHand?3.f:-26.f),
                         pos.y-(headOn?113.f:121.f)};
    const int width=headOn?248:232,height=headOn?260:264;
    const float zoom=headOn?1.35f:1.5f;
    auto detail=marshReviewImage(target,{center,center,0,zoom});
    ImageCrop(&detail,{center.x-width*.5f,center.y-height*.5f,float(width),float(height)});
    passed=detail.data&&detail.width==width&&detail.height==height&&
           ExportImage(detail,(output/"bark"/take.name/TextFormat("%03d.png",frame)).string().c_str());
    if(headOn&&(e.windup>0.f||e.strike>0.f)){
     const auto p=marsh_art::actorFrame(e);
     const auto arms=marsh_art::keeper::sleeves(p,marsh_art::buildSurface(p));
     const auto& fist=arms[arms[0].side!=expectedHand].cuff;
     const auto feet=screen(e.pos);
     const float scale=marsh_art::actorScale(p.species);
     passed&=zoom*std::abs(feet.x+scale*fist.x-center.x)<width*.5f-9.f&&
             zoom*std::abs(feet.y+scale*fist.y-center.y)<height*.5f-9.f;
    }
    UnloadImage(detail);
   }
  }
  events<<type<<'\t'<<wind<<'\t'<<hit<<'\t'<<approach<<'\t'<<wait<<'\t'<<burst<<'\t'<<take.name<<'\n';
  if(type==BellKeeper){
   std::ofstream hands(output/"keeper-hands.tsv",std::ios::app);
   hands<<take.name<<'\t'<<locked<<'\t'<<handStayed<<'\t'<<fistDelta.x<<'\t'<<fistDelta.y<<'\n';
   const bool lift=outsideLift?(frontLiftSamples>8&&clearsCollar):backwardFromStep<3.f;
   passed&=locked==expectedHand&&handStayed&&lift&&std::hypot(fistDelta.x,fistDelta.y)<15.f;
  }
  passed&=wind>=0&&hit>wind&&approach>.35f&&e.abilityCasts==0;
  if(type==MarshLeech)passed&=wait<.03f&&burst>.30f&&burst<.65f;
  else if(take.name==std::string_view("dzwonnik")){
   std::ofstream(output/"keeper-contact.txt")<<fistDelta.x<<'\t'<<fistDelta.y<<'\n';
   const float elapsed=(hit-wind)*tick;
   passed&=std::abs(fistDelta.x)<22.f&&std::abs(fistDelta.y)<22.f&&
           std::abs(elapsed-meleeWindup(type))<=tick+.0001f;
  }
  if(!passed)break;
 }
 std::ofstream(output/"keeper-wrap.tsv")<<shortSleeveSamples<<'\t'<<shortSleeveLeaks<<'\n';
 std::ofstream(output/"review-seconds.txt")<<GetTime()-begin;
 UnloadRenderTexture(contactTarget);
 UnloadRenderTexture(target);
 return passed&&shortSleeveSamples>100&&shortSleeveLeaks==0;
}

inline bool checkLeechShadowOnMarshGround(std::ostream& report){
 prepareMarshBestiary();
 const Vector2 anchor{375,453};
 const V position=toWorld(anchor);
 Enemy leech{510,MarshLeech,position,position,100,100};
 auto& motion=leech.animation;
 motion.motionInitialized=motion.facingInitialized=true;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 int minimum=WorldW*H;
 for(int view=0;view<8;view++)for(bool walking:{false,true}){
  motion.phase=.51f;
  motion.moving=walking;motion.moveBlend=walking?1.f:0.f;
  const float yaw=view*PI*.25f;
  motion.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
  prepareLiveWorld();
  game.enemies.push_back(leech);
  const auto bare=marshReviewImage(target);
  prepareLiveWorld();
  const auto cast=marshReviewImage(target);
  game.enemies.clear();
  const auto* lit=static_cast<const Color*>(bare.data);
  const auto* shade=static_cast<const Color*>(cast.data);
  int pixels=0;
  if(lit&&shade)for(int y=414;y<488;y++)for(int x=285;x<465;x++){
   const int i=y*WorldW+x;
   pixels+=int(lit[i].r)+lit[i].g+lit[i].b-int(shade[i].r)-shade[i].g-shade[i].b>=18;
  }
  minimum=std::min(pixels,minimum);
  UnloadImage(bare);UnloadImage(cast);
 }
 UnloadRenderTexture(target);
 report<<"Leech shadow visible beside the composited body: at least "<<minimum<<" darkened ground pixels\n";
 return minimum>=80;
}

enum class MarshBestiaryView { Full, Falls, ToadFall };

inline bool captureMarshBestiary(const fs::path& output,MarshBestiaryView kind=MarshBestiaryView::Full){
 prepareMarshBestiary();
 if(!marsh_art::ready())return false;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const bool toadOnly=kind==MarshBestiaryView::ToadFall;
 const bool fallsOnly=kind!=MarshBestiaryView::Full;
 const auto framesPath=output/(toadOnly?"upadek-ropuchy":fallsOnly?"upadki-mokradel":"bestiariusz-mokradel");
 fs::create_directories(framesPath);
 const int fps=toadOnly?48:24,orbitFrames=4*fps,hold=toadOnly?11:9;
 constexpr int Attack=34,Death=36,FallFrames=65;
 constexpr Vector2 centers[]={{318,386},{713,386},{318,624},{713,624}};
 constexpr float toadYaw[]={PI*.5f-.22f,.15f,PI*.5f+.63f,-PI*.5f};
 constexpr float cycle[]={PeatToadHopCycle,MarshLeechCrawlCycle,35.f,83.f};
 constexpr int steps[]={4,7,7,3};
 LeechReviewStep crawl;
 for(int frame=0;frame<2*orbitFrames;frame++)crawl.step(frame,orbitFrames);
 const auto start=GetTime();
 bool passed=true;
 for(int frame=0;frame<(fallsOnly?FallFrames:orbitFrames+Attack+Death)&&passed;frame++){
  game.enemies.clear();
  const bool walking=!fallsOnly&&frame<orbitFrames,dying=frame>=(fallsOnly?hold:orbitFrames+Attack);
  const float orbit=walking?frame*2.f*PI/orbitFrames:2.f*PI;
  const float time=float(frame-orbitFrames)/fps;
  if(walking)crawl.step(frame+2*orbitFrames,orbitFrames);
  for(int i=0;i<int(std::size(centers));i++){
   const int type=toadOnly?PeatToad:PeatToad+i;
   const float yaw=orbit+.38f;
   const float pathAngle=toadOnly?toadYaw[i]:type==MarshLeech?orbit:yaw;
   const float radius=toadOnly?0.f:steps[i]*cycle[i]/(2.f*PI);
   const V point=toWorld({centers[i].x+radius*std::sin(pathAngle),
                         centers[i].y-radius*std::cos(pathAngle)*ActorGroundSquash});
   const float health=enemyInfo(type).health;
   Enemy actor{510+i,type,point,point,health,health};
   auto& motion=actor.animation;
   motion.facingInitialized=motion.motionInitialized=true;
   motion.moving=walking;motion.moveBlend=walking?1.f:0.f;
   motion.phase=std::fmod(orbit*steps[i]/(2.f*PI),1.f);
   motion.facingAngle=std::atan2(std::sin(pathAngle)*ActorGroundSquash,std::cos(pathAngle));
   if(walking&&type==MarshLeech){
    motion.phase=crawl.phase;motion.facingAngle=crawl.heading;actor.crawlGrip=crawl.grip;
   }
   if(dying){
    actor.alive=false;actor.hp=0;
    actor.deathMotion=motion;actor.deathDirection={.35f,-.65f};
    actor.deathElapsed=float(frame-(fallsOnly?hold:orbitFrames+Attack))/fps;
    if(actor.deathElapsed>=enemy_death::endTime(type))actor.deathElapsed=-1;
   }else if(!walking&&!fallsOnly){
    const float windup=meleeWindup(type),recovery=meleeRecovery(type);
    const float contact=meleeWindup(BellKeeper)+.04f;
    actor.windup=time>=contact-windup&&time<contact?contact-time:0.f;
    actor.strike=time>=contact?std::max(0.f,contact+recovery-time):0.f;
   }
   game.enemies.push_back(actor);
  }
  prepareLiveWorld();
  Image image=marshReviewImage(target);
  ImageCrop(&image,{218,209,627,475});
  passed=ExportImage(image,(framesPath/TextFormat("%03d.png",frame)).string().c_str());
  UnloadImage(image);
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

template<class Check>
void verifyMarshRoad(Check check,std::ostream& report){
 const auto texture=marsh_art::roadDetail;
 const auto soil=marsh_art::peat;
 check(soil.id&&soil.width==1024&&soil.height==1024&&soil.mipmaps==11,
       "painted marsh peat loads at native resolution with its full mip chain");
 check(texture.id&&texture.width==1024&&texture.height==1024&&texture.mipmaps==11,
       "the marsh causeway material loads with its full mip chain");
 if(!marsh_art::floorReady||!texture.id)return;
 const Game saved=game;
 const float scale=renderScale;
 prepareCanvas(1);
 game.activateField(WorldLocation::Swamp);game.player=marsh::Ferry;game.time=1.28f;
 const auto origin=screenFlat({0,0});
 const auto target=LoadRenderTexture(WorldW,H);
 const auto ground=[&]{
  BeginTextureMode(target);marsh_art::ground();EndTextureMode();
  Image pixels=LoadImageFromTexture(target.texture);ImageFlipVertical(&pixels);return pixels;
 };
 const Image trail=ground();
 marsh_art::roadDetail={};
 const Image fallback=ground();
 marsh_art::roadDetail=texture;
 int onTrail=0,painted=0,outside=0;
 const auto* a=static_cast<const Color*>(trail.data);
 const auto* b=static_cast<const Color*>(fallback.data);
 if(a&&b)for(int y=15;y<H-15;y+=4)for(int x=15;x<WorldW-15;x+=4){
  const float u=(x+.5f-origin.x)/80.f,v=(y+.5f-origin.y)/40.f;
  const float dist=marsh::road({u+v,v-u});
  const int i=y*WorldW+x;
  const int delta=std::max({std::abs(int(a[i].r)-b[i].r),std::abs(int(a[i].g)-b[i].g),std::abs(int(a[i].b)-b[i].b)});
  if(dist<.77f){onTrail++;painted+=delta>3;}
  if(dist>3.32f)outside+=delta>0;
 }
 report<<"Marsh causeway material pixels / tested pixels, changes beyond the verge: "
       <<painted<<'/'<<onTrail<<", "<<outside<<'\n';
 check(onTrail>240&&painted>.60f*onTrail&&outside==0,
       "painted silt and gravel affect the road and taper out into the surrounding peat");
 UnloadImage(trail);UnloadImage(fallback);UnloadRenderTexture(target);
 game=saved;prepareCanvas(scale);
}

inline Image sampleMarshGround(RenderTexture2D target,float time,bool mist){
 game.time=time;
 BeginTextureMode(target);marsh_art::ground(mist);EndTextureMode();
 Image image=LoadImageFromTexture(target.texture);
 ImageFlipVertical(&image);
 return image;
}

template<class Check>
void verifyMarshLanternLight(Check check,std::ostream& report){
 const bool ready=marsh_art::floorReady&&marsh_art::lampCountLoc>=0&&marsh_art::lampsLoc>=0;
 check(ready,"marsh terrain receives the visible lantern positions");
 if(!ready)return;
 const auto target=LoadRenderTexture(WorldW,H);
 check(target.id!=0,"lantern lighting can be sampled at native resolution");
 if(!target.id)return;
 const Game saved=game;
 const float oldScale=renderScale;
 prepareCanvas(1.f);
 game=Game(12593);game.activateField(WorldLocation::Swamp);
 const auto fixture=std::find_if(game.props.begin(),game.props.end(),
                                [](const Prop& p){return p.type==MarshCausewayLantern;});
 check(fixture!=game.props.end(),"the marsh has a placed causeway lantern");
 if(fixture==game.props.end()){
  UnloadRenderTexture(target);game=saved;prepareCanvas(oldScale);return;
 }
 const Prop lantern=*fixture;
 game.player=lantern.pos+V{2.1f,-.25f};
 const Vector3 center=marsh_art::lanternGroundLight(lantern);
 const Vector2 origin=screenFlat({0,0});
 constexpr float time=1.28f;
 const Image lit=sampleMarshGround(target,time,false);
 game.props.erase(fixture);
 const Image unlit=sampleMarshGround(target,time,false);
 game.player=game.player+V{1.f,-.5f};
 const Vector2 moved=screenFlat({0,0});
 const int dx=int(moved.x-origin.x),dy=int(moved.y-origin.y);
 const Image pannedUnlit=sampleMarshGround(target,time,false);
 game.props.push_back(lantern);
 const Image pannedLit=sampleMarshGround(target,time,false);
 const auto pixel=[](Image pixels,int x,int y){return static_cast<const Color*>(pixels.data)[y*WorldW+x];};
 int inner=0,warm=0,innerRed=0,outer=0,outerRed=0,spill=0,pan=0,panErrors=0;
 const auto pole=marsh_art::LanternPoleOffset;
 const float poleDistance=std::hypot(pole.x,pole.y);
 int umbraSamples=0,penumbraSamples=0,openSamples=0;
 float umbraGain=0,penumbraGain=0,openGain=0;
 if(lit.data&&unlit.data&&pannedLit.data&&pannedUnlit.data){
  for(int y=0;y<H;y+=2)for(int x=0;x<WorldW;x+=2){
   const auto before=pixel(unlit,x,y),after=pixel(lit,x,y);
   const int red=int(after.r)-before.r,green=int(after.g)-before.g,blue=int(after.b)-before.b;
   const float u=(x+.5f-center.x)/center.z,v=2.f*(y+.5f-center.y)/center.z;
   const float radius2=u*u+v*v;
   if(radius2<.15f){++inner;innerRed+=red;warm+=red>=18&&red>green&&green>blue;}
   if(radius2>.52f&&radius2<.76f){++outer;outerRed+=red;}
   if(radius2>1.01f)spill+=red!=0||green!=0||blue!=0;
   const float along=(u*pole.x+v*pole.y)/poleDistance;
   const float across=std::abs(u*pole.y-v*pole.x)/poleDistance;
   if(std::abs(along)>.37f&&std::abs(along)<.65f){
    const float relativeGain=float(red)/std::max(32,int(before.r));
    if(along>0.f&&across<.018f){++umbraSamples;umbraGain+=relativeGain;}
    if(along>0.f&&across>.056f&&across<.079f){++penumbraSamples;penumbraGain+=relativeGain;}
    if(along<0.f&&across<.018f){++openSamples;openGain+=relativeGain;}
   }
   if(red>3&&x+dx>=0&&x+dx<WorldW&&y+dy>=0&&y+dy<H){
    const int shifted=int(pixel(pannedLit,x+dx,y+dy).r)-pixel(pannedUnlit,x+dx,y+dy).r;
    ++pan;panErrors+=std::abs(shifted-red)>1;
   }
  }
 }
 report<<"Lantern warm / inner samples, mean inner / outer red gain, outside changes, pan mismatches / samples: "
       <<warm<<'/'<<inner<<", "<<float(innerRed)/std::max(1,inner)<<'/'<<float(outerRed)/std::max(1,outer)
       <<", "<<spill<<", "<<panErrors<<'/'<<pan<<'\n';
 check(inner>250&&warm>.87f*inner,"the hanging lantern warms the material directly beneath its glass");
 check(outer>250&&outerRed>0&&outerRed*inner<.5f*innerRed*outer&&spill==0,
       "lantern light fades into the unlit ground outside its footprint");
 const float umbra=umbraGain/std::max(1,umbraSamples),penumbra=penumbraGain/std::max(1,penumbraSamples);
 const float open=openGain/std::max(1,openSamples);
 report<<"Lantern post normalized light in shade, penumbra and open ground: "<<umbra<<", "<<penumbra<<", "<<open<<'\n';
 check(umbraSamples>15&&penumbraSamples>15&&openSamples>15&&umbra<.8f*penumbra&&penumbra<.9f*open,
       "the post blocks direct light and its penumbra retains a soft amber bounce");
 check(pan>800&&panErrors<.004f*pan,"lantern light stays attached to the prop as the camera moves");
 for(Image image:{lit,unlit,pannedLit,pannedUnlit})if(image.data)UnloadImage(image);
 UnloadRenderTexture(target);game=saved;prepareCanvas(oldScale);
}

template<class Check>
void verifyMarshLanternReceivers(Check check,std::ostream& report,const fs::path& preview={}){
 const bool ready=marsh_art::floorReady&&marsh_lantern::receiver.id&&
                  marsh_art::receiverPassLoc>=0&&marsh_art::receiverBaseLoc>=0;
 check(ready,"the lantern shader has a native-resolution sprite pass");
 if(!ready)return;
 const auto target=LoadRenderTexture(WorldW,H);
 check(target.id!=0,"lantern receivers can be sampled from the live world renderer");
 if(!target.id)return;
 const Game saved=game;
 const float oldScale=renderScale;
 prepareMarshBestiary(false);
 const auto found=std::find_if(game.props.begin(),game.props.end(),
                               [](const Prop& p){return p.type==MarshCausewayLantern;});
 if(found==game.props.end()){
  check(false,"the sprite test has a causeway lantern");
  UnloadRenderTexture(target);game=saved;prepareCanvas(oldScale);return;
 }
 const V lamp=found->pos;
 game.player=lamp+V{1.8f,-.45f};
 if(!game.walkable(game.player))game.player=lamp+V{2.1f,-.25f};
 game.facing=normalized(lamp-game.player);
 game.animation.face(game.facing.x,game.facing.y);
 const V frog=lamp+V{1.1f,.2f},trap=lamp+V{-.63f,.44f};
 game.enemies.push_back({FirstSummonedEnemyId,PeatToad,frog,frog,100,100});
 game.enemies.back().animation.face(1,.7f);
 game.props.push_back({trap,MarshFishTrap,.8f});

 const auto render=[&](bool withReceivers){
  const int uniform=marsh_art::receiverPassLoc;
  if(!withReceivers)marsh_art::receiverPassLoc=-1;
  prepareLiveWorld();
  Image pixels=marshReviewImage(target);
  marsh_art::receiverPassLoc=uniform;
  return pixels;
 };
 // The ground, all subjects, and the camera are identical between each pair.
 const auto warmPixels=[](Image off,Image on,Rectangle area){
  if(!off.data||!on.data)return 0;
  const auto* before=static_cast<const Color*>(off.data);
  const auto* after=static_cast<const Color*>(on.data);
  int count=0;
  for(int y=int(area.y);y<area.y+area.height;++y)for(int x=int(area.x);x<area.x+area.width;++x){
   const auto a=after[y*WorldW+x],b=before[y*WorldW+x];
   const int red=int(a.r)-b.r,blue=int(a.b)-b.b;
   count+=red>=5&&red>blue+2;
  }
  return count;
 };
 const auto unlit=render(false);
 const auto start=GetTime();
 auto lit=render(true);
 const auto hero=screen(game.player),animal=screen(frog),basket=screen(trap),fixture=screen(lamp);
 const int heroGain=warmPixels(unlit,lit,{hero.x-17,hero.y-72,34,52});
 const int frogGain=warmPixels(unlit,lit,{animal.x-20,animal.y-28,40,26});
 const int propGain=warmPixels(unlit,lit,{basket.x-22,basket.y-31,44,32});
 check(heroGain>55,"light falls on the hero and equipped model below the lantern");
 check(frogGain>28,"light falls on the enemy below the lantern");
 check(propGain>28,"light falls on the scenery below the lantern");
 if(!preview.empty()){
  ImageCrop(&lit,{fixture.x-125,fixture.y-152,360,262});
  check(lit.data&&ExportImage(lit,(preview/"Latarnia-oswietla-postacie.png").string().c_str()),
        "exported illuminated hero, enemy and scenery from the live renderer");
  std::ofstream(preview/"review-seconds.txt")<<GetTime()-start;
 }
 UnloadImage(unlit);UnloadImage(lit);

 game.player=lamp+V{4.f,-1.7f};
 const auto outside=screen(game.player);
 const auto outsideUnlit=render(false),outsideLit=render(true);
 const int distantGain=warmPixels(outsideUnlit,outsideLit,{outside.x-17,outside.y-72,34,52});
 check(outsideLit.data&&outsideUnlit.data&&distantGain==0,
       "the hero retains the scene's natural colors after leaving the lantern radius");
 report<<"Lantern receiver warm pixels (hero, enemy, scenery, outside): "
       <<heroGain<<", "<<frogGain<<", "<<propGain<<", "<<distantGain<<'\n';
 UnloadImage(outsideUnlit);UnloadImage(outsideLit);
 UnloadRenderTexture(target);game=saved;prepareCanvas(oldScale);
}

template<class Check>
void verifyMarshWater(Check check,std::ostream& report){
 const auto& texture=marsh_art::waterDetail;
 check(texture.id&&texture.width==512&&texture.height==512&&texture.mipmaps>1,
       "marsh uses the seamless water material and its mipmaps");
 if(!marsh_art::floorReady||!texture.id)return;
 const auto savedGame=game;
 const float oldScale=renderScale;
 prepareCanvas(1);
 game=Game{};game.activateField(WorldLocation::Swamp);game.player={24.5f,97.5f};
 const auto target=LoadRenderTexture(WorldW,H);
 const auto sample=[&](float time){return sampleMarshGround(target,time,false);};
 constexpr float beginning=.5f;
 const auto origin=screenFlat({0,0});
 constexpr float next=beginning+.83f;
 const Image still=sample(beginning),later=sample(next),
              wrapped=sample(beginning+marsh_water_data::Period);
 constexpr auto& keys=marsh_water_data::Breaker;
 float withoutFoam[std::size(keys)][4];
 for(std::size_t i=0;i<std::size(keys);i++){
  std::copy_n(keys[i],3,withoutFoam[i]);
  withoutFoam[i][3]=0.f;
 }
 SetShaderValueV(marsh_art::floorShader,marsh_art::breakerLoc,withoutFoam,SHADER_UNIFORM_VEC4,int(std::size(keys)));
 const Image calmStart=sample(beginning),calmLater=sample(next);
 SetShaderValueV(marsh_art::floorShader,marsh_art::breakerLoc,keys,SHADER_UNIFORM_VEC4,int(std::size(keys)));
 game.player=game.player+V{1.f,-.5f};
 const auto movedOrigin=screenFlat({0,0});
 const Image moved=sample(beginning);
 const int dx=int(movedOrigin.x-origin.x),dy=int(movedOrigin.y-origin.y);
 const auto rgbDelta=[](Color a,Color b){
  return std::max({std::abs(int(a.r)-b.r),std::abs(int(a.g)-b.g),std::abs(int(a.b)-b.b)});
 };
 const auto at=[](Image image,int x,int y){return static_cast<const Color*>(image.data)[y*WorldW+x];};
 int deepPixels=0,animated=0,loopDelta=0,shiftSamples=0,shiftErrors=0;
 int foamPixels=0,foamChanges=0,outsideFoam=0;
 for(int y=64;y<H-64;y+=4)for(int x=72;x<WorldW-72;x+=4){
  const float u=(x+.5f-origin.x)/80.f,v=(y+.5f-origin.y)/40.f;
  const float shore=marsh::shore({u+v,v-u});
  const Color before=at(still,x,y),after=at(later,x,y);
  const bool foamAtStart=rgbDelta(before,at(calmStart,x,y))>=14;
  const bool foamAtEnd=rgbDelta(after,at(calmLater,x,y))>=14;
  foamPixels+=foamAtStart||foamAtEnd;
  foamChanges+=foamAtStart!=foamAtEnd;
  outsideFoam+=(shore>=1.2f||shore<=-3.6f)&&(foamAtStart||foamAtEnd);
  loopDelta=std::max(loopDelta,rgbDelta(before,at(wrapped,x,y)));
  if(shore<.7f){
   shiftSamples++;
   shiftErrors+=rgbDelta(before,at(moved,x+dx,y+dy))>2;
  }
  if(shore>-2.f)continue;
  deepPixels++;
  animated+=rgbDelta(before,after)>=3;
 }
 report<<"Marsh water changing pixels / tested pixels, loop difference, shifted samples: "
       <<animated<<'/'<<deepPixels<<", "<<loopDelta<<", "<<shiftErrors<<'\n';
 check(deepPixels>1000&&animated>.27f*deepPixels,"visible waves and fine ripples animate in the played world");
 check(loopDelta<=1,"the water returns to its first pose with no seam at the loop");
 check(shiftErrors<.004f*shiftSamples,"moving the camera leaves the wave pattern at the same world location");
 report<<"Shore foam visible samples, changed samples, outside shallow water: "
       <<foamPixels<<", "<<foamChanges<<", "<<outsideFoam<<'\n';
 check(foamPixels>=16&&foamChanges>=12&&outsideFoam==0,
       "short patches of foam appear and dissipate along the bank on the actual GPU surface");
 const int peak=int(std::max_element(std::begin(keys),std::end(keys),[](const auto& a,const auto& b){
  return a[3]<b[3];
 })-std::begin(keys));
 bool washCoherent=peak>=16&&peak<=22&&keys[peak][3]>.70f&&keys[0][1]==0.f&&keys[30][1]==0.f&&
                   keys[0][3]==0.f&&keys[30][3]==0.f&&keys[30][2]>keys[peak][2]+.5f;
 for(int i=1;i<=30;i++){
  washCoherent&=keys[i][0]<=keys[i-1][0]+.0001f;
  if(i<=peak&&keys[i][3]>.07f)washCoherent&=std::abs(keys[i][0]-keys[i][2])<.17f;
  if(i>peak)washCoherent&=keys[i][2]>=keys[i-1][2]&&keys[i][3]<=keys[i-1][3];
 }
 check(washCoherent,"shore foam begins at the arriving crest and recedes into the shallows as it fades");
 for(Image image:{still,later,wrapped,moved,calmStart,calmLater})UnloadImage(image);
 UnloadRenderTexture(target);game=savedGame;prepareCanvas(oldScale);
}

template<class Check>
void verifyMarshMist(Check check,std::ostream& report){
 const auto& banks=marsh_art::mistBanks;
 check(banks.id&&banks.width==768&&banks.height==224&&banks.mipmaps>1,"both painted mist banks are loaded in a single mipmapped texture");
 if(!marsh_art::floorReady||!banks.id)return;
 const auto savedGame=game;
 const float oldScale=renderScale;
 prepareCanvas(1.f);
 game=Game{};game.activateField(WorldLocation::Swamp);game.player=marsh::Pools[0].center-V{5.8f,6.2f};
 const auto target=LoadRenderTexture(WorldW,H);
 constexpr float start=.40f,later=1.96f;
 const auto liftedSource=[](float time){
  return marsh_art::sampleMotion(marsh_mist_data::Motion,marsh_mist_data::Period,time).z/40.f;
 };
 const float stillLift=liftedSource(start),laterLift=liftedSource(later);
 const auto origin=screenFlat({0,0});
 const Image still=sampleMarshGround(target,start,true),clear=sampleMarshGround(target,start,false);
 const Image drifting=sampleMarshGround(target,later,true),clearLater=sampleMarshGround(target,later,false);
 const Image loop=sampleMarshGround(target,start+marsh_mist_data::Period,true);
 game.player=game.player+V{1.f,-.5f};
 const auto movedOrigin=screenFlat({0,0});
 const int dx=int(movedOrigin.x-origin.x),dy=int(movedOrigin.y-origin.y);
 const Image shifted=sampleMarshGround(target,start,true),shiftedClear=sampleMarshGround(target,start,false);
 const auto green=[](Image pixels,int x,int y){return int(static_cast<const Color*>(pixels.data)[y*WorldW+x].g);};
 int deep=0,dense=0,animated=0,dry=0,landTint=0,peak=0,seam=0,registrations=0,shiftErrors=0;
 int aboveBank=0,clearPockets=0;
 int smoothSamples=0,hardEdges=0;
 float peakOpacityStep=0.f;
 if(still.data&&clear.data&&drifting.data&&clearLater.data&&loop.data&&shifted.data&&shiftedClear.data){
  for(int y=64;y<H-64;y+=4)for(int x=72;x<WorldW-72;x+=4){
   const float u=(x+.5f-origin.x)/80.f,v=(y+.5f-origin.y)/40.f;
   const V tile{u+v,v-u};
   const auto at=green(still,x,y);
   const int vapor=at-green(clear,x,y);
   const int next=green(drifting,x,y)-green(clearLater,x,y);
   const float shore=marsh::shore(tile);
   peak=std::max({peak,vapor,next});
   seam=std::max(seam,std::abs(at-green(loop,x,y)));
   if(shore>=3.15f){++dry;landTint+=vapor!=0||next!=0;}
   if(shore>=.20f){
    const bool lifted=(vapor>=12&&marsh::shore(tile+V{stillLift,stillLift})<-.55f)||
                      (next>=12&&marsh::shore(tile+V{laterLift,laterLift})<-.55f);
    aboveBank+=lifted;
   }
   if(shore>-2.4f)continue;
   ++deep;
   dense+=std::min(vapor,next)>=45;
   clearPockets+=std::max(vapor,next)<=25;
   animated+=std::abs(vapor-next)>=4;
   if(shore<-3.75f){
    constexpr float tint=255.f*marsh_art::MistColor.y;
    const auto smooth=[&](Image fog,Image base,int strength){
     const float range=tint-green(base,x,y);
     if(range<90.f)return;
     for(const auto& [nx,ny]:{std::pair{x+1,y},std::pair{x,y+1}}){
      const float adjacentRange=tint-green(base,nx,ny);
      if(adjacentRange<90.f)continue;
      // Infer opacity from the tint blend, so wave contrast is not a mist edge.
      const int adjacent=green(fog,nx,ny)-green(base,nx,ny);
      const float step=std::abs(adjacent/adjacentRange-strength/range);
      ++smoothSamples;
      peakOpacityStep=std::max(peakOpacityStep,step);
      // Allow the smooth field's steepest slope plus 8-bit framebuffer rounding.
      hardEdges+=step>.085f;
     }
    };
    smooth(still,clear,vapor);
    smooth(drifting,clearLater,next);
   }
   if(vapor>=4){
    ++registrations;
    const int moved=green(shifted,x+dx,y+dy)-green(shiftedClear,x+dx,y+dy);
    shiftErrors+=std::abs(vapor-moved)>2;
   }
  }
 }
 report<<"Marsh mist dense / deep, changing, peak, raised fringe, dry differences / tested, seam, camera mismatches / tested: "
       <<dense<<'/'<<deep<<", "<<animated<<", "<<peak<<", "<<aboveBank<<", "<<landTint<<'/'<<dry<<", "
       <<seam<<", "<<shiftErrors<<'/'<<registrations<<'\n';
 report<<"Deep water visible through openings in both wind phases: "<<clearPockets<<'/'<<deep<<'\n';
 check(deep>1000&&dense>.12f*deep&&dense<.75f*deep&&clearPockets>.075f*deep&&peak>=85&&peak<=170,
       "bright mist banks and open water coexist over the deep lake across both wind phases");
 check(aboveBank>=30&&dry>1000&&landTint==0,
       "raised mist projects past the waterline and fades before reaching the dry interior");
 check(animated>.11f*deep&&seam<=1,"the mist drifts independently of ripples and wraps without a seam");
 check(registrations>300&&shiftErrors<.004f*registrations,"marsh mist stays at the same world location when the camera moves");
 report<<"Marsh mist one-pixel discontinuities / tested, peak opacity step: "
       <<hardEdges<<'/'<<smoothSamples<<", "<<peakOpacityStep<<'\n';
 check(smoothSamples>1000&&hardEdges==0,"drifting wisps have no hard seams between noise cells");
 for(Image image:{still,clear,drifting,clearLater,loop,shifted,shiftedClear})UnloadImage(image);
 // Reference locations lie in distinct bodies of water separated by the raised roads.
 constexpr V lakes[]={{51,73},{118,61},{26,85},{16,22},{85,97},{91,36},{113,122}};
 constexpr V ponds[]={{116,98},{41,129},{122,25},{41,110},{48,119},{22,125},{94,84},{83,76}};
 int foggy=0,clearSites=0;
 const auto measure=[&](V site,bool lake){
  game.player=site;const auto center=screenFlat(site);
  int sampled=0,changed=0;
  for(float t:{start,later}){
   Image fog=sampleMarshGround(target,t,true),base=sampleMarshGround(target,t,false);
   if(fog.data&&base.data)for(int yy=-16;yy<=16;yy+=2)for(int xx=-32;xx<=32;xx+=2){
    const int x=int(center.x)+xx,y=int(center.y)+yy;
    ++sampled;changed+=std::abs(green(fog,x,y)-green(base,x,y))>(lake?10:0);
   }
   UnloadImage(fog);UnloadImage(base);
  }
  return sampled>100&&(lake?changed>sampled/7:changed==0);
 };
 for(V site:lakes)foggy+=measure(site,true);
 for(V site:ponds)clearSites+=measure(site,false);
 report<<"Large lakes with moving banks: "<<foggy<<'/'<<std::size(lakes)
       <<"; small pools clear in both phases: "<<clearSites<<'/'<<std::size(ponds)<<'\n';
 check(foggy==int(std::size(lakes)),"all seven connected large lakes retain their mist");
 check(clearSites==int(std::size(ponds)),"small ponds and the small basins across causeways render exactly like water without mist");
 UnloadRenderTexture(target);game=savedGame;prepareCanvas(oldScale);
}

inline bool captureMarshRoad(const fs::path& output){
 game=Game(12593);game.activateField(WorldLocation::Swamp);
 welcome=paused=help=false;intro={};towerStory={};game.messageTime=0;
 mouse={-9900,-9900};hovered={};game.time=1.28f;prepareCanvas(1);
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const double start=GetTime();
 bool passed=true;
 const std::pair<const char*,V> places[]={
  {"Przystan",marsh::Ferry+V{4.5f,2.5f}},
  {"Grobla",marsh::Arrival+V{2.3f,-1.7f}},
  {"Torfowe-Laki",marsh::Peat+V{2,-3.5f}}
 };
 for(const auto& [name,position]:places){
  game.player=position;
  prepareLiveWorld();
  Image shot=marshReviewImage(target);
  if(!shot.data){passed=false;break;}
  passed&=ExportImage(shot,(output/(std::string(name)+".png")).string().c_str());
  UnloadImage(shot);
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

inline bool captureMarshTreasure(const fs::path& output){
 game=Game(12593);game.activateField(WorldLocation::Swamp);
 welcome=paused=help=false;intro={};towerStory={};game.time=1.28f;prepareCanvas(1);
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const double start=GetTime();
 bool passed=true;
 for(const int id:{MarshFerryChestId,MarshMillChestId}){
  game.closeCorpse();game.messageTime=0;mouse={-9900,-9900};hovered={};
  const auto& chest=game.chests[id];
  game.player=chest.pos+V{1.5f,0};
  prepareLiveWorld();
  const auto anchor=screen(chest.pos);
  const auto capture=[&](const char* state){
   Image image=marshReviewImage(target);
   if(!image.data)return false;
   ImageCrop(&image,{anchor.x-143,anchor.y-123,320,204});
   const auto path=output/(std::to_string(id)+"-"+state+".png");
   const bool exported=ExportImage(image,path.string().c_str());
   UnloadImage(image);
   return exported;
  };
  passed&=game.walkable(game.player)&&treasure_art::realm(chest)==3&&treasure_art::frame(chest)==0;
  passed&=capture("closed");
  for(float y=anchor.y-50;y<anchor.y;y+=5){
   const auto hit=pickWorld({anchor.x,y});
   if(hit.kind!=HoverKind::Chest||hit.index!=id)continue;
   mouse={anchor.x,y};break;
  }
  passed&=rightClickWorldOrInventory()&&game.openedChest==id&&treasure_art::frame(chest)==1;
  mouse={-9900,-9900};hovered={};
  passed&=capture("open");
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

inline bool captureMarshFountains(const fs::path& output){
 game=Game(12593);game.activateField(WorldLocation::Swamp);
 welcome=paused=help=false;intro={};towerStory={};prepareCanvas(1);
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const double start=GetTime();
 const auto masonry=fountain_art::marshMasonry;
 bool passed=masonry.id&&masonry.width==2*fountain_art::CellWidth&&masonry.height==2*fountain_art::CellHeight;
 for(int id=0;id<FountainCount;id++){
  game.time=1.28f;game.messageTime=0;mouse={-9900,-9900};hovered={};
  game.player=game.fountains()[id]+V{1.6f,0};
  game.hp=17;game.mana=6;
  prepareLiveWorld();
  const auto anchor=screen(game.fountains()[id]);
  const auto capture=[&](const char* state){
   Image image=marshReviewImage(target);
   if(!image.data)return false;
   ImageCrop(&image,{anchor.x-151,anchor.y-172,320,228});
   const auto path=output/(std::to_string(id)+"-"+state+".png");
   const bool exported=ExportImage(image,path.string().c_str());
   UnloadImage(image);
   return exported;
  };
  passed&=capture("full");
  game.time+=.23f;
  passed&=capture("moving");
  for(float y=anchor.y-105;y<anchor.y;y+=5){
   const auto hit=pickWorld({anchor.x,y});
   if(hit.kind!=HoverKind::Fountain||hit.index!=id)continue;
   mouse={anchor.x,y};break;
  }
  passed&=rightClickWorldOrInventory()&&game.fountainSpent(id)&&game.fountainDraining(id)>0;
  passed&=(id==0?game.mana==game.maxMana():game.hp==game.maxHp());
  mouse={-9900,-9900};game.messageTime=0;
  for(int frame=0;frame<21;frame++)game.update(.05f,{},false);
  passed&=game.fountainDraining(id)==0;
  prepareLiveWorld();
  passed&=capture("dry");
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

inline bool captureMarshWater(const fs::path& output){
 prepareMarshBestiary();
 const auto porch=marsh::FishingHuts[1].pos;
 game.player=porch+V{1.5f,1.5f};
 if(!game.walkable(game.player))game.player=porch+marsh::HutPorch;
 game.animation.direction=Direction::NE;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 constexpr int Fps=20,FrameCount=int(marsh_water_data::Period*Fps+.5f);
 const double start=GetTime();
 bool passed=true;
 const std::pair<const char*,V> places[]={{"tafla",game.player},{"rozlewisko",{39.5f,103.5f}}};
 for(const auto& [name,position]:places){
  game.player=position;
  const auto frames=output/name;
  fs::create_directories(frames);
  for(int f=0;f<FrameCount&&passed;f++){
   game.time=float(f)/Fps;
   prepareLiveWorld();
   Image image=marshReviewImage(target);
   if(!image.data){passed=false;break;}
   ImageCrop(&image,{242,26,796,632});
   passed=ExportImage(image,(frames/TextFormat("%03d.png",f)).string().c_str());
   UnloadImage(image);
  }
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

inline bool captureMarshMist(const fs::path& output){
 prepareMarshBestiary(false);
 const auto hut=marsh::FishingHuts[1].pos;
 game.player=hut+marsh::HutPorch;
 game.animation.direction=Direction::NE;
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 constexpr int Fps=20,FrameCount=int(marsh_mist_data::Period*Fps+.5f);
 const auto frames=output/"mist-frames";
 fs::create_directories(frames);
 const double start=GetTime();
 bool passed=true;
 for(int f=0;f<FrameCount&&passed;f++){
  game.time=float(f)/Fps;
  prepareLiveWorld();
  Image image=marshReviewImage(target);
  if(!image.data){passed=false;break;}
  ImageCrop(&image,{304,16,744,566});
  passed=ExportImage(image,(frames/TextFormat("%03d.png",f)).string().c_str());
  UnloadImage(image);
 }
 std::ofstream(output/"review-seconds.txt")<<GetTime()-start;
 UnloadRenderTexture(target);
 return passed;
}

#include "marsh_ducks_qa.hpp"
#include "marsh_wind_qa.hpp"

inline bool runMarshMistQA(const char* review){
 const fs::path output=review&&*review?fs::path(review):fs::path("qa-v21");
 fs::create_directories(output);
 std::ofstream report(output/"mist-tests.txt");bool passed=true;
 auto check=[&](bool ok,const char* label){report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';passed&=ok;};
 check(!audioSystem.available&&IsWindowHidden(),"lake review runs in a hidden window with audio disabled");
 check(marsh_art::floorReady,"marsh terrain shader is active");
 verifyMarshMist(check,report);
 verifyMarshWind(check,report);
 verifyMarshLanternLight(check,report);
 const bool receiverReview=review&&*review&&std::getenv("EMBERFALL_MARSH_RECEIVER_REVIEW");
 verifyMarshLanternReceivers(check,report,receiverReview?output:fs::path{});
 if(review&&*review&&!receiverReview){
  if(std::getenv("EMBERFALL_MARSH_WIND_REVIEW"))check(captureMarshWind(output),"exported marsh wind from the playable world");
  else if(std::getenv("EMBERFALL_MARSH_LANDMARK_REVIEW"))check(captureMarshLandmarkReview(output),"exported the lit causeway from the playable world");
  else check(captureMarshMist(output),"exported the complete mist loop from the game scene");
 }
 return passed;
}

inline bool runKeeperQA(const char* review){
 const fs::path out=review&&*review?fs::path(review):fs::path("qa-local")/"dzwonnik";
 fs::create_directories(out);
 std::ofstream report(out/"keeper-tests.txt");
 int checks=0,failures=0;
 const auto check=[&](bool ok,const char* label){
  ++checks;failures+=!ok;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();
 };
 check(IsWindowHidden()&&!audioSystem.available,"silent hidden actor test");
 verifyMarshActors(check,report);
 check(verifyRootCastMoss(report),"both raised sleeves and the moving tips have the same contact surface");
 const Game saved=game;
 const float oldScale=renderScale;
 prepareMarshBestiary(false);
 const auto target=LoadRenderTexture(WorldW,H);
 game.player=marsh::Guardian+V{2.8f,-2.4f};
 const V at=marsh::Guardian;
 game.enemies={game.makeEnemy(1220,BellKeeper,at)};
 auto& e=game.enemies.front();
 bool exported=target.id!=0;
 const double started=GetTime();
 if(review&&*review)fs::create_directories(out/"ruch");
 // Project each heading through the gameplay renderer, with exactly
 // the same camera, lighting and vegetation as in the actual level.
 for(int i=0;i<96&&exported;++i){
  const float a=2*PI*i/96;
  const V old=e.pos;
  e.pos=at+V{std::sin(a)+std::cos(a)-1,std::sin(a)-std::cos(a)+1}*.64f;
  const V delta=e.pos-old;
  e.animation.advance(delta.x,delta.y,1.f/30,false,false);
  e.animation.facingInitialized=true;
  e.animation.facingAngle=e.animation.targetAngle=std::atan2(ActorGroundSquash*std::cos(a),-std::sin(a));
  e.animation.direction=directionAtScreenAngle(e.animation.facingAngle);
  game.time+=1.f/30;
  if((!review||!*review)&&i%24)continue;
  prepareLiveWorld();
  const Vector2 p=screen(e.pos);
  Image shot=marshReviewImage(target);
  ImageCrop(&shot,{std::round(p.x)-122,std::round(p.y)-221,244,251});
  if(!(i%24))exported=ExportImage(shot,(out/TextFormat("dzwonnik-%d.png",i/24)).string().c_str());
  if(review&&*review)exported&=ExportImage(shot,(out/"ruch"/TextFormat("%03d.png",i)).string().c_str());
  UnloadImage(shot);
 }
 if(target.id)UnloadRenderTexture(target);
 report<<"Keeper gameplay render seconds: "<<GetTime()-started<<'\n';
 check(exported,"render keeper moss in four directions during a walk");
 game=saved;prepareCanvas(oldScale);prepareLiveWorld();
 report<<"Checks: "<<checks<<" Failures: "<<failures<<'\n';
 return failures==0;
}

bool runGraphicsQA(const char* marshReview=nullptr){
 fs::create_directories("qa-v21");std::ofstream report("qa-v21/graphics-tests.txt");int checks=0,failures=0;
 auto check=[&](bool ok,const char* label){checks++;failures+=!ok;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();};
 check(marsh_art::floorReady,"marsh terrain shader compiles and binds shoreline, peat, map size and time on this GPU");
 verifyMarshRoad(check,report);
 verifyMarshWater(check,report);
 verifyMarshMist(check,report);
 verifyMarshWind(check,report);
 verifyMarshLanternLight(check,report);
 verifyMarshLanternReceivers(check,report);
 check(marsh_art::scenery.id&&marsh_art::scenery.width==1800&&marsh_art::scenery.height==1380&&
       propArt[MarshFishingHut].texture.width==720&&propArt[MarshFishingHut].texture.height==920&&
       std::any_of(propMasks[MarshFishingHut].begin(),propMasks[MarshFishingHut].end(),[](auto pixel){return pixel>=160;}),
       "fishing hut has its high-resolution scenery cell and a selectable silhouette");
 check(!audioSystem.available,"graphics diagnostic opens no audio device");
 verifySprintArt(check);
 verifyFallenArt(check);
 const fs::path keeperPlates=marshReview&&*marshReview&&std::getenv("EMBERFALL_MARSH_MELEE_REVIEW")?
                            fs::path(marshReview)/"warstwy-dzwonnika":fs::path{};
 verifyMarshActors(check,report,keeperPlates);
 check(verifyRootCastMoss(report),"both raised sleeves stay behind the moss they lift in the roots cast");
 verifyJackalTurn(check,report);
 {
  const double started=GetTime();
  int count=0;
  bool intact=true;
  const auto texture=inventory_icons::weaponAtlas.texture;
  Image atlas=LoadImageFromTexture(texture);
  ImageFlipVertical(&atlas);
  const int tile=inventory_icons::WeaponCell,columns=inventory_icons::WeaponColumns;
  std::array<std::vector<std::vector<unsigned char>>,ItemKindCount> masks;
  for(int i=1;i<ItemKindCount;i++){
   const Kind kind=Kind(i),shape=archetype(kind);
   const int slot=inventory_icons::weaponCell(kind);
   if(slot<0)continue;
   count++;
   if(shape==Kind::Axe)intact&=actor_art::hero_weapon_art::axeFaces[i].count==8;
   if(shape==Kind::Spear)intact&=actor_art::hero_weapon_art::spearFaces[i].count==5;
   if(shape==Kind::Sword||shape==Kind::Dagger)intact&=actor_art::hero_weapon_art::bladeFaces[i].count==7;
   const int x=slot%columns*tile,y=slot/columns*tile;
   std::vector<unsigned char> mask;
   int visible=0,border=0;
   for(int v=0;v<tile;v++)for(int u=0;u<tile;u++){
    const bool solid=GetImageColor(atlas,x+u,y+v).a>140;
    visible+=solid;border+=solid&&(u<2||v<2||u>=tile-2||v>=tile-2);
    mask.push_back(solid);
   }
   intact&=visible>160&&border==0;
   auto& seen=masks[int(shape)];
   intact&=std::find(seen.begin(),seen.end(),mask)==seen.end();
   seen.push_back(std::move(mask));
  }
  report<<"Shared weapon silhouettes: "<<count<<'\n';
  check(texture.id&&count==WeaponKindCount&&intact,"every weapon uses its distinct, complete shared silhouette in the inventory and on the hero");
  ExportImage(atlas,"qa-v21/weapon-icons.png");UnloadImage(atlas);
  report<<"Weapon icon render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  RenderTexture2D sheet=LoadRenderTexture(1120,584);
  BeginTextureMode(sheet);ClearBackground(Ink);
  const std::array<Kind,3> weapons={Kind::Dagger,Kind::Axe,Kind::Spear};
  const char* labels[]={"SZTYLET","TOPÓR","WŁÓCZNIA"};
  for(int row=0;row<3;row++){
   center(labels[row],63,103+row*185.f,15,Gold);
   for(int pose=0;pose<5;pose++)for(int angle=0;angle<2;angle++){
    AnimationState state{};state.direction=angle?Direction::N:Direction::S;
    state.moving=state.motionInitialized=true;state.phase=.16f;state.moveBlend=1;
    state.swordStow=state.runBlend=pose*.25f;
    const float x=176+pose*187.f+angle*83,y=147+row*185.f;
    actor_art::draw(0,x,y,1.22f,state,0,false,angle!=0,weapons[row]);
   }
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/weapon-stow.png");UnloadRenderTexture(sheet);
  sheet=LoadRenderTexture(1400,650);
  BeginTextureMode(sheet);ClearBackground(Ink);
  const std::array<Kind,6> fittings={Kind::Axe,Kind::OathAxe,Kind::BasaltCleaver,Kind::Spear,Kind::BriarSpear,Kind::DawnSpear};
  for(int i=0;i<int(fittings.size());i++){
   const Kind kind=fittings[i];
   const float x=(i%3)*462.f,y=(i/3)*320.f;
   inventory_icons::draw(item(kind),x+63,y+155,2.f,1);
   for(int view=0;view<2;view++){
    AnimationState state{};
    state.moving=state.motionInitialized=true;state.phase=.27f;
    state.direction=view?Direction::E:Direction::N;
    state.swordStow=state.runBlend=state.moveBlend=1;
    actor_art::draw(0,x+181+view*148,y+271,2.65f,state,0,false,false,kind);
   }
   center(itemName(item(kind)),x+230,y+291,15,Gold);
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/weapon-back-fit.png");UnloadRenderTexture(sheet);
  report<<"Weapon pose render and export: "<<GetTime()-started<<" s\n";
  for(Kind kind:weapons){
   bool contact=true,stored=true,feet=true,flat=true;
   for(int gait=0;gait<12;gait++)for(int frame=0;frame<=36;frame++){
    const float phase=frame/36.f;
    auto natural=hero_motion::evaluate(gait/12.f,1,phase,1);
    auto pose=natural;
    float slide=0;
    if(kind==Kind::Spear)slide=spear_motion::apply(pose,kind,-1,1,0);
    else hero_weapon_motion::carry(pose,kind);
    auto mount=weapon_stow::apply(pose,natural,kind,phase,slide);
    using namespace hero_motion;
    if(phase<.5f)contact&=length(mount.grip-pose.world[data::HandR].p)<.02f;
    if(phase>=.66f){
     const int anchor=kind==Kind::Dagger?data::Pelvis:data::Spine;
     stored&=length(mount.grip-pose.point(anchor,weapon_stow::socket(kind)))<.02f;
     stored&=length(mount.axis-pose.vector(anchor,weapon_stow::storedAxis(kind)))<.02f;
     if(kind==Kind::Dagger)stored&=mount.daggerVisible<.125f;
     else{
      const Vec side=pose.vector(data::Spine,{1,0,0});
      const Vec forward=pose.vector(data::Spine,{0,1,0});
      const auto dot=[](Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;};
      flat&=std::abs(dot(mount.axis,forward))<.015f&&std::abs(dot(mount.across,forward))<.015f;
      if(kind==Kind::Axe)flat&=dot(mount.across,side)<-.98f;
     }
    }
    for(int foot:{data::FootL,data::FootR})feet&=length(pose.world[foot].p-natural.world[foot].p)<.01f;
   }
   check(contact&&stored&&feet,"weapon follows the grip and then its mount while gait keeps both feet independent");
   if(kind!=Kind::Dagger)check(flat,"back-stowed weapon follows the plane of the torso and the axe blade points left from the rear");
   Game test;test.enemies.clear();test.props.clear();test.equipment[0]=item(kind);test.player={20,20};
   for(int f=0;f<44;f++)test.update(1.f/60,{1,0},false,true);
   const bool stowed=test.animation.swordStow==1;
   test.update(1.f/60,{1,0},false,false);const bool begins=test.animation.swordStow<1&&test.animation.swordStow>.9f;
   for(int f=0;f<44;f++)test.update(1.f/60,{1,0},false,false);
   check(stowed&&begins&&test.animation.swordStow==0,"running stows the weapon and walking reverses the gesture");
   test.animation.swordStow=1;
   check(test.attack()&&test.animation.swordStow==0,"combat draws the equipped melee weapon immediately");
  }
 }
 {
  const double started=GetTime();
  using namespace hero_motion;
  for(Kind weapon:{Kind::Sword,Kind::Axe,Kind::Dagger,Kind::None}){
   bool contact=true,continuous=true,stored=true,limbs=true;
   float maxJump=0,minNormalDot=1;
   for(int gait=0;gait<12;gait++){
    hero_motion::Transform previous{};
    for(int frame=0;frame<=36;frame++){
     const float phase=frame/36.f;
     auto pose=evaluate(gait/12.f,1,phase,.3f);
     const Pose untwisted=pose;
     if(weapon==Kind::Sword)hero_sheath::apply(pose,phase);
     const Pose natural=pose;
     const auto mount=shield_stow::apply(pose,weapon,phase,12.3f,true,weapon==Kind::Sword?&untwisted:nullptr);
     const Vec wrist=pose.world[data::HandL].p,elbow=pose.world[data::ForearmL].p;
     if(phase<=.625f)contact&=length(mount.p-wrist-rotate(mount.q,shield_stow::HeldOffset))<.025f;
     if(phase>=.75f)stored&=length(mount.p-pose.point(data::Spine,shield_stow::socket(weapon,12.3f)))<.025f;
     limbs&=std::abs(length(wrist-elbow)-13)<.025f&&
            std::abs(length(elbow-pose.world[data::UpperArmL].p)-13)<.025f&&
            length(natural.world[data::FootL].p-pose.world[data::FootL].p)<.025f&&
            length(natural.world[data::HandR].p-pose.world[data::HandR].p)<.025f;
     if(frame>0){
      maxJump=std::max(maxJump,length(mount.p-previous.p));
      const auto a=rotate(previous.q,{0,1,0}),b=rotate(mount.q,{0,1,0});
      minNormalDot=std::min(minNormalDot,a.x*b.x+a.y*b.y+a.z*b.z);
     }
     previous=mount;
    }
   }
   continuous=maxJump<7.f&&minNormalDot>.84f;
   report<<"Shield weapon "<<int(weapon)<<": maximum step "<<maxJump<<", minimum facing dot "<<minNormalDot<<'\n';
   check(continuous&&contact&&stored&&limbs,
         "shield stays on the solved left hand during a continuous arc and seats on the spine before release");
  }
  auto sheet=render_targets::colorOnly(1728,620);
  BeginTextureMode(sheet);ClearBackground(Ink);
  for(int stage=0;stage<=8;stage++)for(int view=0;view<2;view++){
   AnimationState state;
   state.direction=view?Direction::NW:Direction::SE;
   state.moving=state.motionInitialized=true;state.phase=.2f;state.moveBlend=1;
   state.swordStow=state.runBlend=stage/8.f;
   actor_art::draw(0,96+stage*192.f,270+view*284.f,2.4f,state,0,false,true,Kind::Sword);
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/shield-stow.png");UnloadRenderTexture(sheet);
  report<<"Shield motion render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  auto sheet=LoadRenderTexture(1200,796);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("TARCZE I HEŁMY TRZECH KRAIN",28,21,24,Gold);
  center("Przód",419,55,15,Muted);center("Profil",656,55,15,Muted);
  center("Bieg od tyłu",927,55,15,Muted);
  constexpr Kind shields[]={Kind::IronwoodRoundshield,Kind::SunwheelShield,Kind::ObsidianRoundshield};
  constexpr Kind helmets[]={Kind::RivetedGreathelm,Kind::SunwardHelm,Kind::AshenVisor};
  bool atlasAvailable=true;
  for(int realm=0;realm<3;realm++){
   const float y=91+realm*225.f;
   DrawLine(28,int(y),1172,int(y),Line);
   const auto shield=item(shields[realm]),helmet=item(helmets[realm]);
   atlasAvailable&=inventory_icons::draw(shield,62,y+62,1.7f,1);
   atlasAvailable&=inventory_icons::draw(helmet,62,y+145,1.7f,1);
   txt(itemName(shield),103,y+51,15,Text);txt(itemName(helmet),103,y+134,15,Text);
   const std::array<Item,6> gear{item(Kind::Sword),helmet,shield,item(Kind::Armor),item(Kind::Boots),Item{}};
   for(int view=0;view<3;view++){
    AnimationState pose{};
    pose.direction=view==0?Direction::S:view==1?Direction::E:Direction::N;
    if(view==2){pose.moving=pose.motionInitialized=true;pose.phase=.19f;pose.runBlend=pose.swordStow=pose.moveBlend=1;}
    actor_art::draw(0,419+view*247.f,y+190,2.05f,pose,0,false,false,Kind::Sword,false,BLANK,nullptr,-1,-1,-1,3,false,&gear);
   }
  }
  EndTextureMode();
  check(atlasAvailable,"all six new protective items are available through the live inventory atlas");
  saveTexture(sheet,"qa-v21/protective-gear.png");UnloadRenderTexture(sheet);

  sheet=LoadRenderTexture(1110,405);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("KAPTURY WĘDROWCA",26,19,24,Gold);
  constexpr Kind looks[]={Kind::None,Kind::WebCowl,Kind::SlimeCowl,Kind::WolfHood,Kind::BanditHelm};
  for(int column=0;column<5;column++){
   const int x=column*216+24;
   const Kind kind=looks[column];
   center(column==0?"Bez kaptura":itemName(item(kind)),x+99,61,15,Text);
   const std::array<Item,6> gear{Item{},kind==Kind::None?Item{}:item(kind),Item{},item(Kind::Armor),Item{},Item{}};
   for(int view=0;view<3;view++){
    const int y=92+104*view;
    BeginScissorMode(x,y,198,95);
    AnimationState pose{};pose.direction=view==0?Direction::S:view==1?Direction::E:Direction::N;
    actor_art::draw(0,x+99.f,y+276.f,3.15f,pose,0,false,false,Kind::None,false,BLANK,nullptr,-1,-1,-1,3,false,&gear);
    EndScissorMode();
   }
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/hood-profiles.png");UnloadRenderTexture(sheet);

  sheet=LoadRenderTexture(1420,486);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("HEŁMY OTWARTE",24,18,24,Gold);
  bool openIcons=true;
  for(int column=0;column<int(OpenHelmetKinds.size());column++){
   const int x=column*199+14;
   const auto helmet=item(OpenHelmetKinds[column]);
   openIcons&=inventory_icons::draw(helmet,x+97.f,83,1.4f,1);
   center(itemName(helmet),x+97.f,120,13,Text);
   const std::array<Item,6> gear{Item{},helmet,Item{},item(Kind::Armor),Item{},Item{}};
   for(int view=0;view<3;view++){
    const int y=145+111*view;
    BeginScissorMode(x,y,193,100);
    AnimationState pose{};pose.direction=view==0?Direction::S:view==1?Direction::E:Direction::N;
    actor_art::draw(0,x+97.f,y+276.f,3.15f,pose,0,false,false,Kind::None,false,BLANK,nullptr,-1,-1,-1,3,false,&gear);
    EndScissorMode();
   }
  }
  EndTextureMode();
  check(openIcons,"all seven open helmets use their worn design in the live inventory atlas");
  saveTexture(sheet,"qa-v21/open-helmets.png");UnloadRenderTexture(sheet);
  Image iconAtlas=LoadImageFromTexture(inventory_icons::gearAtlas.texture);
  if(iconAtlas.data){
   ImageFlipVertical(&iconAtlas);
   const auto* colors=static_cast<const Color*>(iconAtlas.data);
   constexpr int cell=inventory_icons::Cell;
   for(int index=0;index<inventory_icons::GearCells;index++){
    int x0=index%inventory_icons::GearColumns*cell,y0=index/inventory_icons::GearColumns*cell;
    int painted=0,edge=0;
    for(int y=0;y<cell;y++)for(int x=0;x<cell;x++){
     const int alpha=colors[(y0+y)*iconAtlas.width+x0+x].a;
     painted+=alpha>30;
     edge+=alpha>0&&(x<4||y<4||x>=cell-4||y>=cell-4);
    }
    check(painted>90&&edge==0,"a shared gear icon has complete art and transparent padding");
   }
   UnloadImage(iconAtlas);
  }
  report<<"Protective gear render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  auto sheet=LoadRenderTexture(1200,966);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("WŁÓCZNIE WĘDROWCA",24,18,24,Gold);
  const char* columns[]={"Chód", "Pchnięcie", "Bieg z bronią na plecach"};
  for(int i=0;i<3;i++)center(columns[i],400+i*268.f,52,15,Muted);
  for(int row=0;row<SpearCount;row++){
   const auto spear=item(Kind(FirstSpear+row));
   const float y=79+row*176.f;
   DrawLine(24,int(y),1175,int(y),Line);
   icon(spear,65,y+81,1.6f);
   txt(itemName(spear),116,y+76,15,Text);
   const std::array<Item,6> gear{spear,Item{},Item{},item(Kind::Armor),item(Kind::Boots),Item{}};
   for(int view=0;view<3;view++){
    AnimationState pose{};pose.direction=view==2?Direction::NW:Direction::E;
    pose.moving=pose.motionInitialized=view!=1;pose.phase=.29f;pose.moveBlend=pose.moving?1.f:0.f;
    if(view==2)pose.runBlend=pose.swordStow=1;
    const float swing=view==1?float(SpearImpactFrame)/SpearFrames:-1.f;
    actor_art::draw(0,400+view*268.f,y+155,1.64f,pose,0,false,false,Kind::Spear,false,BLANK,nullptr,-1,swing,-1,3,false,&gear);
   }
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/spear-proportions.png");UnloadRenderTexture(sheet);
  report<<"Spear proportions render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  const auto& power=powerAttack(PowerStyle::Spear);
  auto sheet=LoadRenderTexture(1100,435);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("PUNKT TRAFIENIA WŁÓCZNI",24,16,24,Gold);
  const char* labels[]={"Zwykły atak", "Mocny atak po przytrzymaniu LPM"};
  Game sample;
  for(bool charged:{false,true}){
   const float progress=charged?power.contact/power.duration:float(SpearImpactFrame)/SpearFrames;
   const auto style=charged?PowerStyle::Spear:PowerStyle::Count;
   const float y=charged?396.f:221.f;
   txt(labels[int(charged)],24,y-141,15,Text);
   bool allTipsMatch=true;
   for(int id=FirstSpear;id<FirstSpear+SpearCount;id++)for(int dir=0;dir<8;dir++){
    sample.equipment[0]=item(Kind(id));
    sample.animation.direction=Direction(dir);
    sample.animation.facingInitialized=true;
    sample.animation.facingAngle=dir*PI/4;
    sample.animation.idleTime=.6f;
    const Vector2 feet{320.f+(id-FirstSpear)*159.f,y};
    const auto contact=sample.spearContact(charged);
    const Vector2 tip=power_fx::spearPoint(feet,contact,1);
    const auto draw=[&](const Vector2* probe){
     return actor_art::draw(0,feet.x,feet.y,1,sample.animation,std::sin(progress*PI),false,false,Kind::Spear,false,
         BLANK,probe,-1,progress,-1,3,false,&sample.equipment,-1,-1,0,-1,style,progress);
    };
    // The point lies on an edge that the strict triangle hit test can exclude.
    // Check nearby subpixel points in several directions for foreshortened tips.
    bool onSpear=draw(&tip);
    for(float radius:{.6f,1.2f,1.8f})for(int step=0;step<16&&!onSpear;step++){
     const float angle=step*PI/8;
     const Vector2 samplePoint{tip.x+radius*std::cos(angle),tip.y+radius*std::sin(angle)};
     onSpear=draw(&samplePoint);
    }
    allTipsMatch&=onSpear;
    if(!onSpear)report<<"Spear tip at "<<tip.x<<','<<tip.y<<", item "<<id<<", facing "<<dir<<", charged "<<charged<<'\n';
    if(dir==int(Direction::E)){
     draw(nullptr);
     DrawCircleLines(int(tip.x),int(tip.y),6,Green);
     DrawCircleV(tip,1.5f,Green);
    }
   }
   check(allTipsMatch,"ordinary and charged world hit endpoints lie on the drawn blade tips of all five spear profiles");
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/spear-contact.png");UnloadRenderTexture(sheet);
  report<<"Spear contact render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  auto sheet=LoadRenderTexture(1510,762);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("BESTIE WIELKIEJ KNIEI",24,16,24,Gold);
  const char* captions[]={"Wilk · chód", "Wilk · ugryzienie", "Dzik · chód", "Dzik · atak kłami", "Dzik · szarża"};
  for(int row=0;row<5;row++){
   const bool wolf=row<2;
   const int type=wolf?1:BoarType;
   const float y=61+row*137.f;
   DrawLine(22,int(y),1488,int(y),Line);
   txt(captions[row],24,y+58,16,Text);
   for(int frame=0;frame<8;frame++){
    const float f=(frame+.15f)/8;
    Enemy enemy{50,type,{},{},enemyInfo(type).health,enemyInfo(type).health};
    auto& pose=enemy.animation;pose.direction=Direction::SE;
    pose.idleTime=f;pose.phase=f;pose.motionInitialized=true;
    if(row==0||row==2){pose.moving=true;pose.moveBlend=1;}
    if(row==1||row==3){
     const float windup=meleeWindup(type),recovery=meleeRecovery(type),now=f*(windup+recovery);
     if(now<windup)enemy.windup=windup-now;else enemy.strike=windup+recovery-now;
    }
    if(row==4){
     const float now=f*(BoarChargeWindup+BoarChargeDuration+BoarChargeRecovery);
     if(now<BoarChargeWindup)enemy.boarWindup=BoarChargeWindup-now;
     else if(now<BoarChargeWindup+BoarChargeDuration){
      enemy.boarRush=BoarChargeWindup+BoarChargeDuration-now;pose.moving=true;pose.moveBlend=1;pose.runBlend=1;
     }else enemy.boarRecovery=BoarChargeWindup+BoarChargeDuration+BoarChargeRecovery-now;
    }
    BeginMode2D({{235+frame*170.f,y+118},{0,0},0,1.55f});
    actor_art::drawEnemy(enemy,0,0);
    EndMode2D();
   }
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/forest-beasts.png");UnloadRenderTexture(sheet);
  report<<"Forest beasts render and export: "<<GetTime()-started<<" s\n";
 }
 {
  const double started=GetTime();
  auto sheet=LoadRenderTexture(1600,674);
  BeginTextureMode(sheet);ClearBackground(Ink);
  txt("CHÓD WILKA I DZIKA",24,16,24,Gold);
  const char* captions[]={"Wilk · profil", "Wilk · trzy czwarte", "Dzik · profil", "Dzik · trzy czwarte"};
  for(int row=0;row<4;row++){
   const int type=row<2?1:BoarType;
   const float y=62+row*149.f;
   DrawLine(22,int(y),1578,int(y),Line);
   txt(captions[row],24,y+61,15,Text);
   Enemy enemy{51,type,{},{},enemyInfo(type).health,enemyInfo(type).health};
   auto& pose=enemy.animation;
   pose.direction=row%2?Direction::SE:Direction::E;
   pose.moving=pose.motionInitialized=true;
   pose.moveBlend=1;
   for(int frame=0;frame<8;frame++){
    pose.phase=frame/8.f;
    const Vector2 anchor{240+frame*181.f,y+125};
    ellipse(anchor.x,anchor.y+3,72,11,Card);
    BeginMode2D({anchor,{0,0},0,1.7f});
    actor_art::drawEnemy(enemy,0,0);
    EndMode2D();
   }
  }
  EndTextureMode();saveTexture(sheet,"qa-v21/forest-gait.png");UnloadRenderTexture(sheet);
  report<<"Forest gait render and export: "<<GetTime()-started<<" s\n";
 }
 {
  RenderTexture2D target=LoadRenderTexture(384,330);
  const auto verifyOutline=[&](auto draw,const char* label){
   auto sample=[&](Color color){
    BeginTextureMode(target);ClearBackground(BLANK);draw(color);EndTextureMode();
    return LoadImageFromTexture(target.texture);
   };
   Image normal=sample(BLANK),marked=sample(Gold);
   const auto* a=static_cast<const Color*>(normal.data);
   const auto* b=static_cast<const Color*>(marked.data);
   int rim=0,body=0,recolored=0;
   for(int i=0;i<normal.width*normal.height;i++){
    rim+=a[i].a<12&&b[i].a>80;
    if(a[i].a>249){body++;recolored+=std::abs(a[i].r-b[i].r)+std::abs(a[i].g-b[i].g)+std::abs(a[i].b-b[i].b)>8;}
   }
   report<<"Outline "<<label<<": rim="<<rim<<"; unchanged body="<<body-recolored<<"/"<<body<<'\n';
   check(rim>35&&body>200&&recolored<body*.04f,label);
   UnloadImage(normal);UnloadImage(marked);
  };
  for(int type=0;type<EnemyTypeCount;type++){
   Enemy e{800+type,type,{},{},100,100};e.animation.direction=Direction::SW;e.animation.moving=true;e.animation.phase=.29f;
   verifyOutline([&](Color c){actor_art::drawEnemy(e,192,267,c);},"enemy outline hugs the animated silhouette");
  }
  for(auto realm:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp})for(int state=0;state<3;state++){
   TreasureChest chest{};chest.location=realm;chest.opened=state>0;if(state==1)chest.loot[0]=item(Kind::Gold);
   verifyOutline([&](Color c){treasure_art::draw(chest,{192,179},c);},"chest outline uses the lid and contents of its current state");
  }
  UnloadRenderTexture(target);
 }
 RenderTexture2D sample=LoadRenderTexture(240,260);
 auto verify=[&](int species,int dir,float roll,float strike){
  AnimationState pose;pose.direction=static_cast<Direction>(dir);pose.moving=roll<0;pose.phase=.17f;pose.idleTime=.7f;
  float attack=strike<0?0:std::sin(strike*PI);
  BeginTextureMode(sample);ClearBackground(BLANK);
  actor_art::draw(species,120,215,1,pose,attack,species==0,species==0,Kind::Sword,false,BLANK,nullptr,roll,strike);EndTextureMode();
  Image im=LoadImageFromTexture(sample.texture);ImageFlipVertical(&im);Color* pixels=LoadImageColors(im);
  int opaque=0,clipped=0,interior=0,mismatch=0,outside=0;
  const auto visible=species?liveEnemyBounds(game.makeEnemy(1,species-1,{}),{120,215}):Rectangle{};
  for(int y=0;y<260;y++)for(int x=0;x<240;x++)if(pixels[y*240+x].a>230){
   opaque++;clipped+=x<2||y<2||x>=238||y>=258;
   if(species&&!CheckCollisionPointRec({x+.5f,y+.5f},visible))++outside;
  }
  if(species)check(!outside,"camera and cursor bounds include every opaque pixel of the moving enemy");
  for(int y=6;y<254;y+=7)for(int x=6;x<234;x+=7){
   bool solid=true,empty=true;for(int dy:{-3,0,3})for(int dx:{-3,0,3}){int alpha=pixels[(y+dy)*240+x+dx].a;solid&=alpha>230;empty&=alpha<8;}
   if(!solid&&!empty)continue;Vector2 point{float(x)+.5f,float(y)+.5f};
   bool hit=actor_art::draw(species,120,215,1,pose,attack,species==0,species==0,Kind::Sword,false,BLANK,&point,roll,strike);
   interior+=solid;mismatch+=solid?!hit:hit;
  }
  // Thin wolf legs and branch silhouettes can fall between the wide probes.
  // Sample the GPU's opaque interior at pixel centers and avoid its AA fringe.
  if(interior<=2)for(int y=2;y<258&&interior<12;y++)for(int x=2;x<238&&interior<12;x++){
   bool solid=true;for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)solid&=pixels[(y+dy)*240+x+dx].a>230;
   if(!solid)continue;Vector2 point{x+.5f,y+.5f};
   bool hit=actor_art::draw(species,120,215,1,pose,attack,species==0,species==0,Kind::Sword,false,BLANK,&point,roll,strike);
   interior++;mismatch+=!hit;
  }
  report<<"Species="<<species<<"; direction="<<dir<<"; roll="<<roll<<"; strike="<<strike<<"; opaque="<<opaque<<"; interior="<<interior<<"; mismatch="<<mismatch<<'\n';
  check(opaque>130&&clipped==0,"detailed actor pose has a complete visible silhouette without clipped parts");
  check(interior>2&&mismatch==0,"GPU-rasterized body interior and empty space match pointer geometry");
  UnloadImageColors(pixels);UnloadImage(im);
 };
 for(int species=0;species<=EnemyTypeCount;species++)for(int d=0;d<8;d++)verify(species,d,-1,-1);
 for(int d=0;d<8;d++){verify(0,d,-1,.5f);verify(0,d,.2f,-1);verify(0,d,.65f,-1);}
 UnloadRenderTexture(sample);
 RenderTexture2D sheet=LoadRenderTexture(1300,(EnemyTypeCount+1)*190+100);BeginTextureMode(sheet);ClearBackground(Ink);
 txt("SZCZEGÓŁOWE SYLWETKI — OSIEM KIERUNKÓW",24,16,24,Gold);
 const char* directions[]={"E","SE","S","SW","W","NW","N","NE"};
 for(int d=0;d<8;d++)center(directions[d],220+d*140.f,56,14,Text);
 for(int species=0;species<=EnemyTypeCount;species++){
  txt(species==0?"Wędrowiec":enemyInfo(species-1).name,16,110+species*190,14,Muted);
  for(int d=0;d<8;d++){AnimationState pose;pose.direction=static_cast<Direction>(d);pose.moving=true;pose.phase=.17f;pose.idleTime=.7f;
   actor_art::draw(species,220+d*140.f,230+species*190,1,pose,0,species==0,species==0);}
 }
 EndTextureMode();saveTexture(sheet,"qa-v21/all-actors-8-directions.png");UnloadRenderTexture(sheet);
 fs::create_directories("qa-v24/hero");
 RenderTexture2D heroSheet=LoadRenderTexture(1680,1310);BeginTextureMode(heroSheet);ClearBackground(Ink);
 txt("WĘDROWIEC — NOWA SYLWETKA I ANIMACJE",24,18,25,Gold);
 const char* poses[]={"KAPTUR","CHÓD","MIECZ / TARCZA","ŁUK","UNIK"};
 for(int d=0;d<8;d++)center(directions[d],240+d*195.f,67,14,Text);
 for(int row=0;row<5;row++){
  txt(poses[row],18,146+row*240,14,Muted);
  for(int d=0;d<8;d++){
   AnimationState state;state.direction=static_cast<Direction>(d);state.idleTime=.7f;state.moving=row==1;state.phase=.17f;
   float x=240+d*195.f,y=286+row*240;ellipse(x,y+2,49,17,rgb(23,34,36));
   actor_art::draw(0,x,y,1.9f,state,row==2?1:0,row==2,row==2||row==4,row==3?Kind::Bow:Kind::Sword,
                   false,BLANK,nullptr,row==4?.45f:-1,row==2?.5f:-1,row==3?.85f:-1);
  }
 }
 EndTextureMode();saveTexture(heroSheet,"qa-v24/hero/poses-8-directions.png");UnloadRenderTexture(heroSheet);
 for(int type=0;type<PropTypeCount;type++){
  Image im=LoadImageFromTexture(propArt[type].texture);Color* pixels=LoadImageColors(im);int opaque=0,clipped=0;
  for(int y=0;y<im.height;y++)for(int x=0;x<im.width;x++)if(pixels[y*im.width+x].a>230){opaque++;clipped+=x<2||x>=im.width-2||y<2||y>=im.height-2;}
  check(opaque>250&&clipped==0,"baked foliage, stone and ruin detail fits its full texture and pointer mask");
  UnloadImageColors(pixels);UnloadImage(im);
 }
 const double sceneryStart=GetTime();
 refreshDisplayLayout();
 {
  Image bank=terrain_surface::flatImage(terrain.texture);ImageFlipVertical(&bank);
  const float kx=float(bank.width)/TerrainWidth,ky=float(bank.height)/TerrainHeight;
  auto sample=[&](V p){
   const int x=int((TerrainOriginX+(p.x-p.y)*40)*kx),y=int((90+(p.x+p.y)*20)*ky);
   return GetImageColor(bank,x,y);
  };
  auto alpha=[&](V p){return sample(p).a;};
  game=Game{};
  auto cliff=render_targets::colorOnly(int(std::round(WorldW*renderScale)),int(std::round(H*renderScale)));
  const auto renderCliff=[&](V position){
   game.player=position;
   BeginTextureMode(cliff);ClearBackground(BLANK);BeginMode2D({{0,0},{0,0},0,renderScale});
   forest_cliff::draw();
   EndMode2D();EndTextureMode();
   Image view=LoadImageFromTexture(cliff.texture);ImageFlipVertical(&view);
   return view;
  };
  check(forest_cliff::rock.id&&IsShaderValid(forest_cliff::material)&&forest_cliff::material.id!=rlGetShaderIdDefault(),
        "forest escarpment loads the layered stone material");
  for(int side=0;side<4;side++){
   int dry=0,exterior=0,wide=0,narrow=0;
   bool collisionAligned=true;
   for(int i=8;i<MapSize-8;i++){
    const auto edge=forest_shore::walkEdgePoint(float(i),side,.20f);
    collisionAligned&=game.walkable(edge)&&!game.walkable(forest_shore::walkEdgePoint(float(i),side,-.20f));
    dry+=alpha(edge)>=243;
    exterior+=alpha(forest_shore::walkEdgePoint(float(i),side,-1.25f))<32;
    const float overhang=forest_shore::cliffRim(float(i),side);
    wide+=overhang>.36f;narrow+=overhang<.22f;
   }
   check(collisionAligned&&dry==MapSize-16&&exterior==MapSize-16&&wide>12&&narrow>12,
         "forest paths meet the irregular cliff rim without an invisible margin or detached ground");
   for(float corner:{MapWalkMin,MapWalkMax}){
    const int adjacent=(side%2==0?1:0)+(corner==MapWalkMin?0:2);
    const float alongAdjacent=side<2?MapWalkMin:MapWalkMax;
    bool joined=true;
    for(size_t row=0;row<forest_cliff::Drop.size();row++){
     const auto a=forest_cliff::vertex(corner,side,row).position,b=forest_cliff::vertex(alongAdjacent,adjacent,row).position;
     joined&=std::abs(a.x-b.x)<.01f&&std::abs(a.y-b.y)<.01f;
    }
    check(joined,"forest cliff terraces join continuously at the corner");
   }
   const auto beyondRim=[&](int x,int y,Vector2 origin){
    const float u=((x+.5f)/renderScale-origin.x)/40,v=((y+.5f)/renderScale-origin.y)/20;
    const float axis=(side%2==0?v+u:v-u)*.5f;
    return side<2?axis<MapWalkMin-1.5f:axis>MapWalkMax+1.5f;
   };
   if(side<2){
    Image exposed=renderCliff(forest_shore::walkEdgePoint(81,side,2.f));
    const auto origin=screenFlat({0,0});
    int exteriorSamples=0,rockSamples=0;
    for(int y=12;y<exposed.height;y+=12)for(int x=12;x<exposed.width;x+=12)if(beyondRim(x,y,origin)){
     ++exteriorSamples;rockSamples+=GetImageColor(exposed,x,y).a>30;
    }
    check(exteriorSamples>100&&rockSamples*100<exteriorSamples*3,
          "upper forest rim opens directly onto the valley without an exposed rock shelf");
    UnloadImage(exposed);
   }else for(float inset:{.25f,8.5f}){
    Image exposed=renderCliff(forest_shore::walkEdgePoint(81,side,inset));
    const auto origin=screenFlat({0,0});
    int exteriorSamples=0,rockSamples=0;
    const int bottom=exposed.height-1;
    for(int x=3;x<exposed.width-3;x+=3)if(beyondRim(x,bottom,origin)){
     ++exteriorSamples;rockSamples+=GetImageColor(exposed,x,bottom).a>245;
    }
    report<<"Lower forest edge "<<side<<", camera inset "<<inset<<": bottom rock pixels "<<rockSamples<<" / "<<exteriorSamples<<'\n';
    check(exteriorSamples>40&&rockSamples*100>=exteriorSamples*98,
          "lower forest cliff remains opaque at the actual bottom row of the viewport");
    UnloadImage(exposed);
   }
  }
  UnloadRenderTexture(cliff);
  UnloadImage(bank);
 }
 {
  check(forest_tree_art::litter.id&&forest_tree_art::litter.width==512&&forest_tree_art::litter.height==384,
        "three ground cover strips for the spruce, birch and oak are resident");
  for(int type:{0,4,5}){
   Image source=LoadImage(forest_tree_art::files[forest_tree_art::slot(type)]);
   Image baked=LoadImageFromTexture(propArt[type].texture);
   bool same=baked.data&&source.data&&source.width==baked.width&&source.height==baked.height;
   long long moss=0,wood=0;int roots=0;
   if(same){
    ImageFlipVertical(&baked);
    Color* a=LoadImageColors(source);Color* b=LoadImageColors(baked);
    for(int i=0;i<source.width*source.height;++i){
     same&=a[i].a==b[i].a;
     if(i/source.width>=600&&a[i].a>=240){
      wood+=int(a[i].r)-a[i].g;
      moss+=int(b[i].r)-b[i].g;
      ++roots;
     }
    }
    UnloadImageColors(a);UnloadImageColors(b);
   }
   report<<"Tree "<<type<<" root samples and red minus green before/after: "<<roots<<", "
         <<wood/float(std::max(roots,1))<<", "<<moss/float(std::max(roots,1))<<'\n';
   check(same&&roots>1000&&moss<wood&&moss<0,
         "green ground cover softens the roots without changing any leaf or bark alpha sample");
   if(source.data)UnloadImage(source);
   if(baked.data)UnloadImage(baked);
  }
  Image source=LoadImage(forest_tree_art::files[2]);
  Image baked=LoadImageFromTexture(propArt[5].texture);ImageFlipVertical(&baked);
  Color* original=LoadImageColors(source);Color* shaded=LoadImageColors(baked);
  int foliage=0,preserved=0;long long before=0,after=0,greenOverRed=0;
  if(original&&shaded&&source.width==baked.width&&source.height==baked.height)
   for(int i=0;i<source.width*source.height;i++){
    const auto& a=original[i];const auto& b=shaded[i];
    if(a.a<235||int(a.g)-a.b<30||int(a.g)-a.r<-8)continue;
    foliage++;preserved+=b.a==a.a;before+=a.g;after+=b.g;greenOverRed+=int(b.g)-b.r;
   }
  check(foliage>1500&&preserved==foliage&&after*100<before*85&&greenOverRed>foliage*7,
        "forest foliage is darker green and retains its opaque silhouette");
  if(original)UnloadImageColors(original);if(shaded)UnloadImageColors(shaded);
  UnloadImage(source);UnloadImage(baked);
 }
 {
  auto sample=render_targets::colorOnly(820,560);
  game=Game{};game.player={25,25};game.time=.65f;
  for(const auto& [type,height]:{std::pair{0,220},std::pair{4,220},std::pair{5,220},
                                std::pair{7,100},std::pair{8,66},std::pair{12,300}}){
   const Prop prop{toWorld({350,480}),type,1};
   const Vector2 base=screen(prop.pos);
   BeginTextureMode(sample);ClearBackground(BLANK);
   drawPropTexture(prop,propArt[type].texture,false,WHITE);
   EndTextureMode();
   Image im=LoadImageFromTexture(sample.texture);ImageFlipVertical(&im);
   const auto* pixels=static_cast<const Color*>(im.data);
   int high=im.height,selected=0,mismatches=0,compared=0;
   for(int y=5;y<im.height-5;y+=2)for(int x=5;x<im.width-5;x+=2){
    const auto pixel=pixels[y*im.width+x];
    if(pixel.a>245)high=std::min(high,y);
    if(pixel.a>245||pixel.a==0){
     const bool hit=propContains(prop,{x+.5f,y+.5f});
     mismatches+=hit!=(pixel.a>245);compared++;
     selected+=hit;
    }
   }
   const int forestSlot=forest_tree_art::slot(type);
   const bool baked=forestSlot>=0?forest_tree_art::baked[forestSlot]:
                                  desert_plant_art::baked[desert_plant_art::slot(type)];
   check(baked&&propArt[type].texture.width==540&&propArt[type].texture.height==690&&base.y-high>=height,
         "detailed trees and cacti render at the expected height above their roots");
   check(selected>(type==7||type==8?300:800)&&mismatches<compared*.007f&&propContains(prop,{base.x,base.y-3}),
         "enlarged canopy remains selectable through its real wind-deformed pixels and rooted at the ground");
   const float support=std::max(210.f,208*propArtSize(prop));
   check(propVisible(prop,{base.x,H+support-1})&&!propVisible(prop,{base.x,H+support+1}),
         "scenery visibility accounts for the scaled sprite at the viewport edge");
   if(type==7||type==8)check(base.y-high<=(type==7?125:95),
                             "cactus height remains comparable to the hero");
   UnloadImage(im);
  }
  actor_art::finishShadowFrame();
  const Vector2 feet{350,480};
  actor_art::Silhouette silhouette;
  BeginTextureMode(sample);ClearBackground(BLANK);hero(feet.x,feet.y,1,false,&silhouette);EndTextureMode();
  const Vector2 treeBase{feet.x,feet.y+34},beside{feet.x+140,feet.y+20};
  const Prop tree{toWorld(treeBase),0,1};
  check(silhouette.ready&&propOpacity(tree,treeBase,feet,true,silhouette)<.5f,
        "opaque foreground branches and trunk covering the drawn hero lower tree opacity");
  check(propOpacity(tree,beside,feet,true,silhouette)==1&&propOpacity(tree,treeBase,feet,false,silhouette)==1,
        "transparent pixels near the hero and scenery painted behind the hero stay opaque");
  UnloadRenderTexture(sample);
 }
 check(terrain_paint::ready[true]&&terrain_paint::ready[false]&&volcano_art::roadBakeValid,
       "all three realms bake their painted trails into the height-mapped terrain");
 check(forest_water::valley.id&&desert_art::desertPanorama.id&&desert_art::paintedRidge.id&&
       volcano_art::abyssDistance.width==1672&&volcano_art::abyssCliff.width==1536,
       "painted panoramas and regional edge materials load before rendering");
 check(desert_art::oasis_water::ready()&&volcano_art::lavaClock>=0&&volcano_art::lava.width==640,
       "oasis and lava render with their live material shaders and painted lava texture");
 for(bool volcanic:{false,true}){
  game=Game{};game.activateField(volcanic?WorldLocation::Volcano:WorldLocation::Desert);
  game.player=volcanic?V{25,48}:DesertOasis+V{2.8f,0};
  auto surface=render_targets::colorOnly(WorldW,H);
  auto sampleFluid=[&](float t){
   game.time=t;BeginTextureMode(surface);ClearBackground(BLANK);
   if(volcanic)volcano_art::flow(false);else desert_art::oasis_water::draw();
   EndTextureMode();return LoadImageFromTexture(surface.texture);
  };
  Image first=sampleFluid(.2f),second=sampleFluid(1.8f);
  const auto* a=static_cast<const Color*>(first.data);
  const auto* b=static_cast<const Color*>(second.data);
  int changed=0,covered=0;
  for(int i=0;i<first.width*first.height;i++)if(a[i].a>230){
   covered++;
   changed+=std::abs(int(a[i].r)-b[i].r)+std::abs(int(a[i].g)-b[i].g)+std::abs(int(a[i].b)-b[i].b)>8;
  }
  report<<(volcanic?"Lava":"Oasis")<<" motion pixels: "<<changed<<" / "<<covered<<'\n';
  check(covered>10000&&changed>650,"isolated fluid changes visibly with time");
  if(!volcanic){
   const Vector2 p=screen(DesertOasis);
   check(GetImageColor(first,int(p.x),H-1-int(p.y)).a>240&&GetImageColor(first,int(p.x+140),H-1-int(p.y+69)).a==0,
         "oasis shader keeps its irregular wet shore inside a transparent margin");
  }
  UnloadImage(first);UnloadImage(second);UnloadRenderTexture(surface);
  game.time=1.3f;game.messageTime=0;welcome=paused=help=false;mouse={0,0};renderScene();
  saveTexture(canvas,volcanic?"qa-v21/lava-flow-painted.png":"qa-v21/oasis-water.png");
 }
 for(bool forest:{true,false}){
  Image routes=terrain_paint::routeMask(forest);
  const auto coverage=[&](V p){return GetImageColor(routes,int(p.x*terrain_paint::Samples),int(p.y*terrain_paint::Samples)).r;};
  const V junction=forest?V{39,84}:V{21,20};
  const V openGround=forest?V{27,27}:V{9,35};
  check(coverage(junction)>235&&coverage(openGround)==0,"route paint reaches its junction and leaves open ground distinct");
  UnloadImage(routes);
 }
 for(const auto& realm:{std::pair{WorldLocation::Forest,"forest"},std::pair{WorldLocation::Desert,"desert"},std::pair{WorldLocation::Volcano,"caldera"}}){
  game=Game{};game.activateField(realm.first);welcome=paused=help=false;
  game.player=game.inVolcano()?VolcanoArrival:game.inDesert()?DesertArrival:ForestArrival;
  game.messageTime=0;mouse={0,0};renderScene();saveTexture(canvas,TextFormat("qa-v21/scenery-%s.png",realm.second));
  if(realm.first==WorldLocation::Forest){
   game.player={2,82};renderScene();saveTexture(canvas,"qa-v21/forest-grove-shore.png");
   game.player={MapWalkMax-2.f,81};renderScene();saveTexture(canvas,"qa-v21/forest-cliff-foreground.png");
   game.player={81,MapWalkMax-2.f};renderScene();saveTexture(canvas,"qa-v21/forest-cliff-foreground-opposite.png");
  }
  game.player=game.inVolcano()?V{25,48}:game.inDesert()?V{21,20}:ForestRitualApproach;
  if(realm.first==WorldLocation::Forest){
   const auto& chest=game.chests[ForestCircleChestId];
   const auto center=screen(ForestRitualCircle),anchor=screen(chest.pos);
   check(center.x==anchor.x&&center.y==anchor.y&&game.walkable(game.player)&&game.chestReachable(chest.id),
         "forest chest is centered in the ritual circle and reachable from the field arrival");
  }
  renderScene();saveTexture(canvas,TextFormat("qa-v21/trail-%s.png",realm.second));
  if(game.hasFountains()){
   const bool volcanic=game.inVolcano();
   const auto& water=volcanic?fountain_art::volcanoAtlas:fountain_art::atlas;
   check(water[0].id&&water[1].id&&water[0].width==1024&&water[0].height==960,"regional fountains provide complete fill and drain animations");
   const V gate=volcanic?VolcanoPortal:DesertPortal;
   const auto gateProp=std::find_if(game.props.begin(),game.props.end(),[&](const Prop& p){return p.type==13&&distance(p.pos,gate)<.01f;});
   check(volcano_art::gateFrame().id&&gateProp!=game.props.end()&&IsShaderValid(volcano_art::portalClip),"regional portal loads its frame and the aperture shader");
   if(gateProp!=game.props.end()){
    game.player=gate+V{1.35f,1.35f};const Vector2 p=screen(gate);
    check(propContains(*gateProp,{p.x,p.y-93})&&!propContains(*gateProp,{p.x+86,p.y-172}),"portal accepts the magical opening and rejects the transparent corner");
    renderScene();saveTexture(canvas,TextFormat("qa-v21/gate-%s.png",realm.second));
   }
   game.player=game.fountains()[0]+V{1.5f,1.5f};
   renderScene();saveTexture(canvas,TextFormat("qa-v21/fountain-%s.png",realm.second));
  }
 }
 report<<"Scenery render and export: "<<GetTime()-sceneryStart<<" s\n";
 for(int k=1;k<ItemKindCount;k++){
  RenderTexture2D itemSample=LoadRenderTexture(64,64);BeginTextureMode(itemSample);ClearBackground(BLANK);icon(item(static_cast<Kind>(k),1),32,32);EndTextureMode();
  Image im=LoadImageFromTexture(itemSample.texture);Color* pixels=LoadImageColors(im);int opaque=0,clipped=0;
  for(int y=0;y<64;y++)for(int x=0;x<64;x++)if(pixels[y*64+x].a>230){opaque++;clipped+=x<2||x>=62||y<2||y>=62;}
  if(opaque<=25||clipped!=0)report<<"Item "<<k<<": opaque="<<opaque<<"; clipped="<<clipped<<'\n';
  check(opaque>25&&clipped==0,"detailed item icon is visible and fits inside backpack bounds");
  UnloadImageColors(pixels);UnloadImage(im);UnloadRenderTexture(itemSample);
 }
 check(checkLeechShadowOnMarshGround(report),"leech shadow remains visibly darker than marsh ground beside the rendered body");
 if(marshReview&&*marshReview){
  const fs::path output(marshReview);
  using Capture=bool(*)(const fs::path&);
  struct Review {const char* flag;const char* folder;Capture capture;};
  const Review reviews[]={{"EMBERFALL_MARSH_ROOTS_REVIEW","roots",captureMarshRoots},
                          {"EMBERFALL_MARSH_ROAD_REVIEW","ground",captureMarshRoad},
                          {"EMBERFALL_MARSH_MIST_REVIEW","mist",captureMarshMist},
                          {"EMBERFALL_MARSH_LANDMARK_REVIEW","landmarks",captureMarshLandmarkReview},
                          {"EMBERFALL_MARSH_KEEPER_REVIEW","walk",captureMarshKeeperReview},
                          {"EMBERFALL_MARSH_MELEE_REVIEW","melee",captureMarshMelee}};
  const auto selected=std::count_if(std::begin(reviews),std::end(reviews),[](const Review& r){return std::getenv(r.flag);});
  bool captured=true;
  for(const auto& r:reviews)if(std::getenv(r.flag)){
   const auto directory=selected>1?output/r.folder:output;
   fs::create_directories(directory);
   captured=r.capture(directory)&&captured;
  }
  if(!selected)captured=std::getenv("EMBERFALL_MARSH_FOUNTAIN_REVIEW")?captureMarshFountains(output):
   std::getenv("EMBERFALL_MARSH_TREASURE_REVIEW")?captureMarshTreasure(output):
   std::getenv("EMBERFALL_MARSH_WATER_REVIEW")?captureMarshWater(output):
   std::getenv("EMBERFALL_MARSH_TOAD_FALL_REVIEW")?captureMarshBestiary(output,MarshBestiaryView::ToadFall):
   std::getenv("EMBERFALL_MARSH_FALL_REVIEW")?captureMarshBestiary(output,MarshBestiaryView::Falls):
   std::getenv("EMBERFALL_MARSH_BESTIARY")?captureMarshBestiary(output):
   captureMarshRig(output,std::getenv("EMBERFALL_MARSH_LEECH_REVIEW")!=nullptr,
                          std::getenv("EMBERFALL_MARSH_SHADOW_REVIEW")!=nullptr);
  check(captured,"captured marsh review directly in the world renderer");
 }
 game=Game{};welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=false;mouse={0,0};dragging={};refreshDisplayLayout();
 game.messageTime=0;renderScene();BeginDrawing();presentCanvas();Image actual=presentedImage();ExportImage(actual,"qa-v21/detailed-forest.png");ExportImage(actual,"qa-v24/hero/forest.png");UnloadImage(actual);EndDrawing();finishFramePacing();
 report<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';return failures==0;
}
