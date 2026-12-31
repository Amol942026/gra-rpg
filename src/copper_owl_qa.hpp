#pragma once
template<class Check>
inline void checkOwlTorsoFlight(Check check,std::ostream& log){
 using namespace ridge_art;
 using namespace copper_owl_motion;
 bool seamless=true;
 for(auto member:{&Pose::stroke,&Pose::wrist,&Pose::sweep,&Pose::fold,&Pose::pitch,&Pose::grip,
                  &Pose::height,&Pose::bank,&Pose::leftLeg,&Pose::rightLeg,&Pose::toes,&Pose::surge,&Pose::neck,&Pose::tail,
                  &Pose::leftSway,&Pose::rightSway,&Pose::chestTilt,&Pose::headNod,&Pose::headReach,&Pose::headLift}){
  const float stop=Beat.back().*member;
  for(const Clip* flight:{&Beat,&Glide}){
   const float seconds=flight==&Beat?BeatSeconds:GlideSeconds;
   const auto& samples=*flight;
   const float rate=(Beat[1].*member-Beat.front().*member)*60/BeatSeconds;
   seamless&=std::abs(samples[0].*member-stop)<.001f&&std::abs(samples[60].*member-stop)<.001f;
   seamless&=std::abs((samples[1].*member-samples[0].*member)*60/seconds-rate)<.08f;
   seamless&=std::abs((samples[60].*member-samples[59].*member)*60/seconds-rate)<.08f;
  }
 }
 const auto gesture=[](Pose p){return std::array{p.chestTilt,p.headNod,p.headReach,p.headLift};};
 check(seamless,"both wingbeats and the glide join at the same pose and real-time speed on every articulated channel");
 check(gesture(Rise.back())==gesture(High.front())&&gesture(High.back())==gesture(Dive.front())&&
       gesture(Dive.back())==gesture(Recover.front())&&gesture(Recover.back())==gesture(Beat.front()),
       "chest and head motion carry continuously from climb through dive and recovery");
 const int start=WingBands+4;
 float minArea=1,maxGap=0,minWingWidth=1000,headLo=180,headHi=-180,chestLo=180,chestHi=-180;
 int chestPeak=0,tailPeak=0;float steepestChest=-180,steepestTail=-180,breastStretch=0,frontNod=0;
 auto dist=[](Vector2 a,Vector2 b){return std::hypot(a.x-b.x,a.y-b.y);};
 for(int dir=0;dir<96;++dir){
  const float yaw=dir*(2*PI/96);
  const float steeringBank=14*std::cos(yaw);
  const std::array<std::pair<float,float>,5> banks={{{-14.f,0},{0,0},{14.f,0},{-steeringBank,-1},{steeringBank,1}}};
  for(const Clip* flight:{&Beat,&Glide})for(int f=0;f<=60;++f)for(auto [bank,look]:banks){
   auto pose=(*flight)[f];pose.bank+=bank;pose.lookAside=look;
   const auto d=owlDrawing({pose,yaw,0,0});
   for(int first:{0,d.count-WingBands}){
    float area=0,span=0;
    for(int j=0;j<WingBands;++j){
     const auto& q=d.parts[first+j].xy;
     area+=.5f*(std::abs(owlCross(q[0],q[1],q[2]))+std::abs(owlCross(q[0],q[2],q[3])));
     span+=.5f*std::hypot(q[1].x+q[2].x-q[0].x-q[3].x,q[1].y+q[2].y-q[0].y-q[3].y);
    }
    minWingWidth=std::min(minWingWidth,area/std::max(1.f,span));
   }
   for(int r=0;r<OwlBodyBands;++r)for(int c=0;c<2;++c){
    const int i=start+2*r+c;const auto& patch=d.parts[i];const auto& q=patch.xy;
    const float sign=std::sin(std::remainder(yaw,2*PI))<0?-1.f:1.f;
    const float native=36.5f*(BodyRows[r+1]-BodyRows[r])*110/224;
    minArea=std::min(minArea,sign*owlCross(q[0],q[1],q[2])/native);
    minArea=std::min(minArea,sign*owlCross(q[0],q[2],q[3])/native);
    if(c==0){
     const auto& other=d.parts[i+1].xy;
     maxGap=std::max({maxGap,dist(q[1],other[0]),dist(q[2],other[3])});
    }
    if(r+1<OwlBodyBands){
     const auto& below=d.parts[i+2].xy;
     maxGap=std::max({maxGap,dist(q[2],below[1]),dist(q[3],below[0])});
    }
   }
   if(dir==0&&flight==&Beat&&bank==0&&look==0){
    auto still=pose;still.headLift=still.headReach=still.headNod=0;
    const auto fixed=owlDrawing({still,yaw,0,0});
    frontNod=std::max(frontNod,std::abs(d.parts[start].xy[1].y-fixed.parts[start].xy[1].y));
   }
   if(dir==24&&flight==&Beat&&bank==0&&look==0){
    auto axis=[&](int row){
     const int r=int(std::find(BodyRows.begin(),BodyRows.end(),row)-BodyRows.begin());
     const auto& q=d.parts[start+2*r].xy;
     return std::atan2(q[1].x-q[2].x,q[2].y-q[1].y)*RAD2DEG;
    };
    const float head=axis(0),chest=axis(NeckEnd),tail=axis(TailEnd);
    headLo=std::min(headLo,head);headHi=std::max(headHi,head);
    chestLo=std::min(chestLo,chest);chestHi=std::max(chestHi,chest);
    if(chest>steepestChest){steepestChest=chest;chestPeak=f;}
    if(tail>steepestTail){steepestTail=tail;tailPeak=f;}
    auto still=pose;still.chestTilt=0;
    const auto fixed=owlDrawing({still,yaw,0,0});
    const int base=start+2*int(std::find(BodyRows.begin(),BodyRows.end(),NeckEnd)-BodyRows.begin());
    const auto& a=d.parts[base].xy;const auto& b=fixed.parts[base].xy;
    breastStretch=std::max(breastStretch,std::abs(dist(a[1],a[2])-dist(b[1],b[2])));
   }
  }
 }
 const int breast=start+2*int(std::find(BodyRows.begin(),BodyRows.end(),NeckEnd)-BodyRows.begin());
 float minBreastLift=1000,minSideDrive=1000;
 for(int facing=0;facing<4;++facing){
  float left=1000,right=-1000,top=1000,bottom=-1000;
  for(const auto& pose:Beat){
   const auto d=owlDrawing({pose,facing*PI*.5f,0,0});
   const auto point=owlPoint(d.parts[breast],{1,.5f});
   left=std::min(left,point.x);right=std::max(right,point.x);
   top=std::min(top,point.y-d.anchorY);bottom=std::max(bottom,point.y-d.anchorY);
  }
  minBreastLift=std::min(minBreastLift,bottom-top);
  if(facing%2)minSideDrive=std::min(minSideDrive,right-left);
 }
 log<<"FlightMesh Gap "<<maxGap<<" MinimumOrientedArea "<<minArea<<" ChestArc "<<chestHi-chestLo
    <<" FaceArc "<<headHi-headLo<<" FrontNodPixels "<<frontNod<<" BreastStretch "<<breastStretch
    <<" TailDelaySamples "<<tailPeak-chestPeak<<" MinimumWingWidth "<<minWingWidth
    <<" ChestLiftPixels "<<minBreastLift<<" ChestDrivePixels "<<minSideDrive<<'\n';
 check(maxGap<.001f&&minArea>.09f,"the head, breast and tail stay joined without a flipped panel in 96 headings and both banks");
 check(chestHi-chestLo>36&&chestHi-chestLo<44&&headHi-headLo>16&&headHi-headLo<36&&
       frontNod>4.f&&frontNod<9.f&&breastStretch<.001f&&tailPeak-chestPeak>=4&&tailPeak-chestPeak<=15,
       "the breast rises as a rigid piece, the head leads and nods independently, and the tail follows a little later");
 check(minBreastLift>24&&minBreastLift<38&&minSideDrive>22&&minSideDrive<37,
       "the real breast vertices rise in front and rear views and surge forward in both profiles");
 check(minWingWidth>4,"the primaries twist away from the coverts and the entire wing never reduces to a hairline");
}

template<class Check>
inline void checkCopperOwl(const Game& baseline,const fs::path& out,bool capture,Check check,std::ostream& log){
 using namespace ridge_art;
 game=baseline;
 Enemy source=game.enemies.back();
 const bool atlasReady=owl.id&&owlParts.id&&owlBodies.back().w==144;
 check(atlasReady,"registered copper owl body, feather and talon atlases loaded");
 if(!atlasReady)return;
 std::array<int,49> areas{};
 for(int i=0;i<=OwlHalfTurns;++i){
  const auto& c=owlBodies[i];
  for(int y=0;y<c.h;y++)for(int x=0;x<c.w;x++)areas[i]+=owlMask[(c.y+y)*owl.width+c.x+x]>77;
 }
 bool registered=true;
 for(int i=1;i<=OwlHalfTurns;i++)registered&=std::abs(areas[i]-areas[i-1])<.045f*areas[i-1];
 check(registered&&areas[0]>9000&&areas.back()>9000,"96 headings retain registered body size all the way around");
 const auto turnTarget=LoadRenderTexture(300,240);
 auto rendered=[&](const OwlDrawing& drawing){
  BeginTextureMode(turnTarget);ClearBackground(BLANK);
  paintOwl(drawing,150,108,1,BLANK);
  EndTextureMode();return LoadImageFromTexture(turnTarget.texture);
 };
 for(float seam:{0.f,PI}){
  Image a=rendered(owlDrawing({copper_owl_motion::Beat[10],seam-.0001f,0,0}));
  Image b=rendered(owlDrawing({copper_owl_motion::Beat[10],seam+.0001f,0,0}));
  bool continuous=a.data&&b.data;int visible=0,changed=0,silhouette=0;
  if(continuous){
   auto x=LoadImageColors(a),y=LoadImageColors(b);
   for(int i=0;i<a.width*a.height;++i){
    if(std::max(x[i].a,y[i].a)<80)continue;
    ++visible;silhouette+=(x[i].a>127)!=(y[i].a>127);
    changed+=std::max({std::abs(int(x[i].r)-y[i].r),std::abs(int(x[i].g)-y[i].g),std::abs(int(x[i].b)-y[i].b)})>55;
   }
   continuous=visible>1600&&silhouette<visible*.011&&changed<visible*.04;
   UnloadImageColors(x);UnloadImageColors(y);
  }
  if(a.data)UnloadImage(a);if(b.data)UnloadImage(b);
  log<<"TurnSeam "<<seam<<" Visible "<<visible<<" Silhouette "<<silhouette<<" Colour "<<changed<<'\n';
  check(continuous,"front or rear heading crosses the mirror seam without a silhouette or texture jump");
 }
 {
  // A full double stroke and glide, including the wrap back to a power stroke.
  float jerk=0,lo=1000,hi=0;
  for(int n=0;n<192;++n){
   const auto before=owlCruise(((n+191)%192)/192.f);
   const auto pose=owlCruise(n/192.f);
   const auto after=owlCruise(((n+1)%192)/192.f);
   jerk=std::max(jerk,std::abs(after.height-2*pose.height+before.height));
   lo=std::min(lo,pose.height);hi=std::max(hi,pose.height);
  }
  log<<"Cruise lift "<<hi-lo<<", peak vertical second difference over 192 samples "<<jerk<<'\n';
  check(jerk<.6f&&hi-lo>34&&hi-lo<40,"a continuous double stroke retains its lift without a jolt at the glide or loop seam");
 }
 const auto& clip=copper_owl_motion::Beat;
 check(std::abs(clip.front().stroke-clip.back().stroke)<.001f&&clip[17].stroke>45&&clip[38].stroke<-20,
       "the articulated wingbeat loops with a delayed wrist");
 const auto& glide=copper_owl_motion::Glide;
 checkOwlTorsoFlight(check,log);
 {
  auto bird=source;
  bird.owlFlight=ridge::Flight::Watch;bird.owlWhistled=false;bird.flash=0;
  auto& motion=bird.animation;
  motion.facingInitialized=true;
  bool inward=true,looksIntoTurn=true;
  for(float turn:{-.8f,.8f}){
   motion.turnLean=turn;
   auto bank=[&](float a){motion.facingAngle=a;return owlLivePose(bird,motion,0,0).bank;};
   inward&=bank(PI*.5f)*turn<-7&&bank(-PI*.5f)*turn>7&&std::abs(bank(0))<.01f;
   motion.facingAngle=PI*.5f;
   auto gaze=owlLivePose(bird,motion,0,0),neutral=gaze;neutral.lookAside=0;
   const auto face=owlDrawing({gaze,0,0,0}),still=owlDrawing({neutral,0,0,0});
   const int head=WingBands+4;
   const float lead=face.parts[head].xy[1].x-still.parts[head].xy[1].x;
   looksIntoTurn&=lead*turn< -3.8f&&std::abs(lead)<8;
  }
  check(inward,"the owl leans into either turn from the front and back and keeps a clean side profile");
  check(looksIntoTurn,"the painted head looks into both turns smoothly using the current steering rate");
  bool selectable=true;
  for(int dir=0;dir<16;++dir){
   motion.facingAngle=dir*PI/8;motion.idleTime=dir*.13f;
   const auto d=owlDrawing(owlState(bird));
   const auto bar=enemyHealthBar(bird,{0,0});
   Vector2 brow{0,10000};
   for(int i=0;i<d.count;++i){
    const auto& patch=d.parts[i];const auto& cut=*patch.cut;
    if(!cut.body||cut.y%224>=63)continue;
    for(int y=1;y<cut.h;y+=4)for(int x=1;x<cut.w;x+=4){
     if(owlMask[(cut.y+y)*owl.width+cut.x+x]<180)continue;
     const auto at=owlPoint(patch,{(x+.5f)/cut.w,(y+.5f)/cut.h});
     if(at.y<brow.y)brow=at;
    }
   }
   const float clearance=brow.y-d.anchorY-(bar.y+bar.height);
   selectable&=brow.y<200&&clearance>=5&&clearance<22&&owlProbe(d,brow);
  }
  check(selectable,"the painted face remains selectable and its health bar stays above the crown while the breast pitches");
 }
 const float lift=clip[44].height-clip[23].height,drive=clip[42].surge-clip[22].surge;
 check(std::abs(glide.front().pitch-clip.back().pitch)<.001f&&std::abs(glide.back().leftLeg-clip.front().leftLeg)<.001f&&
       lift>35&&lift<43&&drive>15&&glide[23].stroke<15,
       "the power stroke lifts the breast and drives it forward into open-winged gliding");
 const auto leftPeak=std::max_element(clip.begin(),clip.end(),[](auto a,auto b){return a.leftLeg<b.leftLeg;});
 const auto rightPeak=std::max_element(clip.begin(),clip.end(),[](auto a,auto b){return a.rightLeg<b.rightLeg;});
 check(leftPeak->leftLeg-clip[23].leftLeg>25&&rightPeak->rightLeg-clip[23].rightLeg>19&&
       rightPeak-leftPeak>=4&&rightPeak-leftPeak<=10&&clip[23].toes-clip[44].toes>12,
       "the two dangling legs and the toes follow the wingbeat with separate timing");
 constexpr int toeRow=600+OwlKnuckleRow;
 {
  auto neutral=clip.front();
  neutral.leftLeg=neutral.rightLeg=neutral.leftSway=neutral.rightSway=neutral.toes=neutral.grip=0;
  const auto d=owlDrawing({neutral,0,0,0});
  bool compact=true;int claws=0;float shankLength=0,toeLength=0,paintedWidth=0;
  for(int i=1;i<d.count;++i){
   const auto& toes=d.parts[i];if(toes.cut->body||toes.cut->y!=toeRow)continue;
   const auto& shin=d.parts[i-1];
   const auto ankle=owlPoint(shin,{.5f,16.f/OwlKnuckleRow});
   const auto knuckle=owlPoint(shin,{.5f,1}),tip=owlPoint(toes,{.5f,1});
   const auto edge=owlPoint(shin,{0,1}),other=owlPoint(shin,{1,1});
   const float shank=std::hypot(knuckle.x-ankle.x,knuckle.y-ankle.y);
   const float digits=std::hypot(tip.x-knuckle.x,tip.y-knuckle.y);
   const float width=std::hypot(other.x-edge.x,other.y-edge.y);
   shankLength=std::max(shankLength,shank);toeLength=std::max(toeLength,digits);
   paintedWidth=std::max(paintedWidth,width);
   compact&=shank>15.1f&&shank<15.5f&&digits>25.5f&&digits<26.0f&&width>31&&width<31.6f;
   ++claws;
  }
  log<<"CompactFeet ShankPixels "<<shankLength<<" ToePixels "<<toeLength<<" PaintWidth "<<paintedWidth<<'\n';
  check(compact&&claws==2,"both visible shanks are shorter while the articulated toes retain their reach and shape");
 }
 {
  float lo=100,hi=-100,glideSpan=0;
  for(const auto* flight:{&clip,&glide})for(const auto& pose:*flight){
   auto fixed=pose;fixed.leftSway=fixed.rightSway=0;
   const auto moving=owlDrawing({pose,0,0,0}),still=owlDrawing({fixed,0,0,0});
   for(int i=0;i<moving.count;i++)if(!moving.parts[i].cut->body&&moving.parts[i].cut->y==toeRow){
    const float dx=owlPoint(moving.parts[i],{.5f,.86f}).x-owlPoint(still.parts[i],{.5f,.86f}).x;
    if(flight==&clip){lo=std::min(lo,dx);hi=std::max(hi,dx);}else glideSpan=std::max(glideSpan,std::abs(dx));
   }
  }
  log<<"TalonLateralPixels "<<lo<<" "<<hi<<" GlideMax "<<glideSpan<<'\n';
  check(lo< -3&&hi>3&&hi-lo<18&&glideSpan<hi*.70f&&glideSpan>.7f&&
        copper_owl_motion::Dive.back().leftSway==0&&copper_owl_motion::Release.back().rightSway==0&&copper_owl_motion::Fall.back().leftSway==0,
        "talons sway visibly in front view, settle in gliding flight and line up at impact and landing");
 }
 float minClearance=1000,minBelowTail=1000,maxJointGap=0;
 for(int dir=0;dir<16;++dir)for(int f=0;f<=60;f+=3){
  const auto d=owlDrawing({clip[f],dir*PI/8,0,0});
  float tail=-999,feet=-999;
  for(int i=0;i<d.count;++i){
   const auto& part=d.parts[i];
   if(part.cut->body)for(auto uv:part.cut->hull)tail=std::max(tail,owlPoint(part,uv).y);
   if(!part.cut->body&&part.cut->y==toeRow){
    for(auto uv:part.cut->hull)feet=std::max(feet,owlPoint(part,uv).y);
    for(float u:{0.f,1.f}){
     const auto a=owlPoint(d.parts[i-1],{u,1}),b=owlPoint(part,{u,0});
     maxJointGap=std::max(maxJointGap,std::hypot(a.x-b.x,a.y-b.y));
    }
   }
  }
  minClearance=std::min(minClearance,d.anchorY-feet);minBelowTail=std::min(minBelowTail,feet-tail);
 }
 log<<"DanglingFeet GroundClearance "<<minClearance<<" BelowTail "<<minBelowTail<<" JointGap "<<maxJointGap<<'\n';
 check(minClearance>3&&minBelowTail>4&&maxJointGap<.001f,"in all sixteen sampled views the feet clear the snow, show beneath the tail and meet at the knuckles");
 source.owlFlight=ridge::Flight::Dive;source.owlClock=.32f*ridge::Dive;
 auto approach=owlState(source).pose;source.owlClock=.93f*ridge::Dive;auto strike=owlState(source).pose;
 check(approach.fold>strike.fold+.3f&&strike.grip>.98f&&approach.height>strike.height+65,"wings tuck during the dive and the talons extend before contact");
 int aimed=0;float drop=1000;
 for(int dir=0;dir<96;++dir){
  const float yaw=dir*(2*PI/96);
  const auto lead=owlDrawing({copper_owl_motion::Dive[42],yaw,0,0});
  source.owlClock=ridge::Dive;
  auto state=owlState(source);state.yaw=yaw;
  const auto hit=owlDrawing(state);
  bool touched=false;float early=-999,late=-999;
  for(int i=0;i<hit.count;++i){
   const auto& part=hit.parts[i];const auto& cut=*part.cut;
   if(cut.body||cut.y!=toeRow)continue;
   for(auto uv:cut.hull){
    early=std::max(early,owlPoint(lead.parts[i],uv).y-lead.anchorY);
    late=std::max(late,owlPoint(part,uv).y-hit.anchorY);
   }
   for(int y=0;y<cut.h;y++)for(int x=0;x<cut.w;x++){
    if(owlPartMask[(cut.y+y)*owlParts.width+cut.x+x]<128)continue;
    const auto at=owlPoint(part,{(x+.5f)/cut.w,(y+.5f)/cut.h});
    const float h=hit.anchorY-at.y;
    touched|=std::abs(at.x)<32&&h>=-2&&h<=4;
   }
  }
  if(!touched||std::abs(late)>=.1f)log<<"Missing contact "<<dir<<" clearance "<<-late<<'\n';
  drop=std::min(drop,late-early);aimed+=touched&&std::abs(late)<.1f;
 }
 log<<"OverheadStrike Directions "<<aimed<<" MinimumVerticalClawTravel "<<drop<<'\n';
 check(aimed==96&&drop>27,"in all 96 directions the painted claws touch the ground at impact");
 source.owlFlight=ridge::Flight::Watch;source.flash=.76f*enemyHitRecovery(CopperOwl);
 source.hitDirection={1,-1};const auto right=owlState(source).pose;
 source.hitDirection={-1,1};const auto left=owlState(source).pose;source.flash=0;
 check(right.bank-left.bank>28&&std::abs(left.pitch-owlState(source).pose.pitch)>12,
       "a nonlethal hit recoils through the chest and asymmetric wing on the struck side");
 source.alive=false;source.deathElapsed=enemy_death::duration(CopperOwl);source.deathMotion=source.animation;
 source.owlFrom=source.pos;source.owlTarget=ridge::Roost;
 const auto settled=[&](Enemy bird){
  const auto final=owlDrawing(owlState(bird));bird.deathElapsed=-1;
  const auto still=owlDrawing(owlState(bird));
  float error=std::abs(final.anchorY-still.anchorY),bottom=-999;
  for(int i=0;i<still.count;i++)for(auto uv:still.parts[i].cut->hull){
   const auto a=owlPoint(final.parts[i],uv),b=owlPoint(still.parts[i],uv);
   error=std::max(error,std::hypot(a.x-b.x,a.y-b.y));
   bottom=std::max(bottom,b.y-still.anchorY);
  }
  return error<.002f&&std::abs(bottom)<.02f;
 };
 check(settled(source)&&owlState(source).pose.fold>.98f,"the campaign owl perches on the exact silhouette of the final landing frame");
 const auto& fall=copper_owl_motion::Fall;
 bool opensGradually=true;
 for(size_t i=1;i<fall.size();++i){
  const float tip=fall[i].backTilt-fall[i-1].backTilt,opening=fall[i].wingSpread-fall[i-1].wingSpread;
  opensGradually&=tip>=0&&tip<.07f&&opening>=0&&opening<.08f;
 }
 check(opensGradually&&fall[29].backTilt>.38f&&fall[29].backTilt<.65f&&fall[29].wingSpread>.42f,
       "the back tilts and both wings open progressively before contact");
 float minWingReach=1000,minTailAdvance=1000,minAngle=180,maxAngle=0;
 float minDepth=1000,minCurve=1000,maxTailGap=0;
 float minShankRise=1000,minFootSpacing=1000,maxToeGap=0;
 float maxHipShift=0,maxShinError=0,maxDigitError=0,maxShinLean=0,minClawClearance=1000;
 bool feetAttached=true;
 bool breastUp=true,unfolded=true;
 for(float side:{-1.f,1.f})for(int dir=0;dir<96;++dir){
  const float yaw=dir*(2*PI/96),fx=std::sin(yaw),fy=std::cos(yaw);
  const auto d=owlDrawing({fall.back(),yaw,1,side});
  const auto& body=d.parts[WingBands+4];
  const auto head=owlPoint(body,{.5f,0}),tail=owlPoint(body,{.5f,1});
  const float ahead=(tail.x-head.x)*fx+(tail.y-head.y)/ActorGroundSquash*fy;
  minTailAdvance=std::min(minTailAdvance,ahead);
  // The dorsal layer records the ground axis. Measure the bright upper
  // surface independently, using matching rows of the two painted layers.
  const int chest=WingBands+5;
  breastUp&=body.cut==&owlBodies.back()&&d.parts[chest].cut==&owlBreastPanels[0][0][0]&&
            d.count==chest+2*OwlBodyBands+WingBands&&std::abs(d.anchorY-7.f)<.001f;
  auto liftAt=[&](int row){
   const auto lower=owlPoint(body,{.5f,copper_owl_motion::BodyRows[row]/224.f});
   return lower.y-owlPoint(d.parts[chest+2*row],{1,0}).y;
  };
  minDepth=std::min(minDepth,liftAt(6));
  minCurve=std::min(minCurve,liftAt(6)-liftAt(2));
  maxTailGap=std::max(maxTailGap,std::abs(liftAt(11)));
  for(int i=chest;i<d.count-WingBands;++i){
   const auto& q=d.parts[i].xy;
   const float sign=std::sin(std::remainder(yaw,2*PI))<0?-1.f:1.f;
   unfolded&=sign*owlCross(q[0],q[1],q[2])>0&&sign*owlCross(q[0],q[2],q[3])>0;
  }
  OwlDrawing plumage;
  for(int i=0;i<d.count;++i)if(d.parts[i].cut->body)plumage.parts[plumage.count++]=d.parts[i];
  std::array<Vector2,2> hips,knuckles,digits;
  for(int leg=0;leg<2;++leg){
   const auto& shin=d.parts[WingBands+2*leg];
   const auto& toes=d.parts[WingBands+2*leg+1];
   const float ankle=owlAnkleX[shin.cut->x/40];
   const auto hip=owlPoint(shin,{ankle/40,float(OwlAnkleRow)/OwlKnuckleRow});
   hips[leg]=hip;
   digits[leg]=owlPoint(toes,{.5f,.5f});
   feetAttached&=owlProbe(plumage,hip);
   // Measure the centre of the painted joint, not the top of a transparent card.
   float mass=0,moment=0;
   for(int x=0;x<toes.cut->w;++x){
    const float alpha=owlPartMask[(toes.cut->y-2)*owlParts.width+toes.cut->x+x];
    mass+=alpha;moment+=alpha*(x+.5f);
   }
   feetAttached&=mass>0;
   knuckles[leg]=owlPoint(shin,{moment/(std::max(1.f,mass)*shin.cut->w),1});
   const float rise=hip.y-knuckles[leg].y;
   minShankRise=std::min(minShankRise,rise);
   maxShinLean=std::max(maxShinLean,std::atan2(std::abs(knuckles[leg].x-hip.x),rise)*RAD2DEG);
   for(float u:{0.f,1.f}){
    const auto a=owlPoint(shin,{u,1}),b=owlPoint(toes,{u,0});
    maxToeGap=std::max(maxToeGap,std::hypot(a.x-b.x,a.y-b.y));
   }
  }
  minFootSpacing=std::min(minFootSpacing,std::hypot(knuckles[0].x-knuckles[1].x,knuckles[0].y-knuckles[1].y));
  const float nearWing=std::sin(std::remainder(yaw,2*PI))<=0?1.f:-1.f;
  const Vector2 spine{tail.x-head.x,tail.y-head.y};
  // Measure along the body axis. In profile the far hip sits higher on screen.
  const Vector2 span{hips[1].x-hips[0].x,hips[1].y-hips[0].y};
  maxHipShift=std::max(maxHipShift,std::abs(span.x*spine.x+span.y*spine.y)/std::hypot(spine.x,spine.y));
  auto skew=[&](const auto& pair){
   return std::hypot(pair[1].x-pair[0].x-span.x,pair[1].y-pair[0].y-span.y);
  };
  maxShinError=std::max(maxShinError,skew(knuckles));
  maxDigitError=std::max(maxDigitError,skew(digits));
  if(std::abs(fx)<.001f){
   // Use painted tips rather than the transparent corners of the toe cards.
   float left=-1000,right=1000;
   for(int leg=0;leg<2;++leg){
    const auto& toes=d.parts[WingBands+2*leg+1];
    for(auto uv:toes.cut->hull){
     const float x=owlPoint(toes,uv).x;
     if(hips[leg].x<0)left=std::max(left,x);
     else right=std::min(right,x);
    }
   }
   minClawClearance=std::min(minClawClearance,right-left);
  }
  for(auto [first,flank]:std::array<std::pair<int,float>,2>{{{0,-nearWing},{d.count-WingBands,nearWing}}}){
   // Measure the actual painted tip, from the wing socket, in screen space.
   const auto root=owlPoint(d.parts[first+WingBands-1],{1-(1-.936f)*WingBands,25.f/55});
   float extent=0,angle=0;
   for(int i=first;i<first+WingBands;++i)for(auto uv:d.parts[i].cut->hull){
    const auto point=owlPoint(d.parts[i],uv);
    const float x=point.x-root.x,y=point.y-root.y,length=std::hypot(x,y);
    if(length<=extent)continue;
    extent=length;
    angle=std::atan2(flank*(x*spine.y-y*spine.x),x*spine.x+y*spine.y)*RAD2DEG;
   }
   minWingReach=std::min(minWingReach,extent);
   minAngle=std::min(minAngle,angle);maxAngle=std::max(maxAngle,angle);
  }
 }
 log<<"OwlBackFall MinimumWingReach "<<minWingReach<<" MinimumTailAdvance "<<minTailAdvance
    <<" MinAngle "<<minAngle<<" MaxAngle "<<maxAngle<<'\n';
 check(breastUp&&minTailAdvance>96&&minWingReach>81,
       "the resting owl shows its breast with its head back and both wings outstretched at every heading");
 check(minAngle>44&&maxAngle<46,"both painted wingtips lie at 45 degrees from the resting spine in all 96 headings");
 log<<"OwlRest MinDepth "<<minDepth<<" MinCrown "<<minCurve<<" MaxTailGap "<<maxTailGap<<'\n';
 check(unfolded&&minDepth>10&&minCurve>2&&maxTailGap<3,
       "the supine breast rises above the nape, the tail settles and no feather panel folds over");
 log<<"OwlRaisedFeet Rise "<<minShankRise<<" Spacing "<<minFootSpacing<<" JointGap "<<maxToeGap<<'\n';
 check(feetAttached&&minShankRise>14&&minFootSpacing>16&&maxToeGap<.001f,
       "both shanks stand clear of the belly with attached roots and joined toes in 96 headings");
 log<<"OwlPairedFeet HipShift "<<maxHipShift<<" ShinSkew "<<maxShinError
    <<" ToeSkew "<<maxDigitError<<" MaxLean "<<maxShinLean<<'\n';
 check(maxHipShift<.01f&&maxShinError<.01f&&maxDigitError<.01f&&maxShinLean<13.f,
       "both feet rise parallel from a shared hip line and curl together at all 96 headings");
 log<<"OwlClawClearance "<<minClawClearance<<'\n';
 check(minClawClearance>2&&minClawClearance<10,"the inner talons stay separate when viewed from head or tail");
 int minBodyDepth=turnTarget.texture.height;
 int minVisibleClawPixels=turnTarget.texture.width*turnTarget.texture.height;
 for(float side:{-1.f,1.f})for(int dir=0;dir<24;++dir){
  const auto d=owlDrawing({fall.back(),dir*(2*PI/24),1,side});
  if(dir==6||dir==18){
   // Isolate the chest so neither wing, either talon nor the ground shadow
   // can artificially increase the height of its painted profile.
   OwlDrawing torso;
   for(int i=0;i<d.count;++i)if(d.parts[i].cut->body)torso.parts[torso.count++]=d.parts[i];
   Image profile=rendered(torso);
   int depth=0;
   if(profile.data){
    for(int y=0;y<profile.height;++y)depth+=GetImageColor(profile,profile.width/2,y).a>=160;
    UnloadImage(profile);
   }
   minBodyDepth=std::min(minBodyDepth,depth);
  }
  Image rest=rendered(d);
  Color* visible=rest.data?LoadImageColors(rest):nullptr;
  for(int first:{WingBands,WingBands+2}){
   auto hidden=d;
   // A lifted toe may be silhouetted against the snow even behind the body.
   // Remove just this foot in both passes when checking its actual visibility.
   hidden.parts[first].xy={};hidden.parts[first+1].xy={};
   Image covered=rendered(hidden);
   Color* breast=covered.data?LoadImageColors(covered):nullptr;
   int exposed=0;
   if(visible&&breast)for(int i=0;i<rest.width*rest.height;++i){
    const auto a=visible[i],b=breast[i];
    if(a.a<175)continue;
    exposed+=b.a<175||std::max({std::abs(int(a.r)-b.r),std::abs(int(a.g)-b.g),std::abs(int(a.b)-b.b)})>18;
   }
   minVisibleClawPixels=std::min(minVisibleClawPixels,exposed);
   if(breast)UnloadImageColors(breast);
   if(covered.data)UnloadImage(covered);
  }
  if(visible)UnloadImageColors(visible);
  if(rest.data)UnloadImage(rest);
 }
 UnloadRenderTexture(turnTarget);
 log<<"OwlRest ProfilePixels "<<minBodyDepth<<'\n';
 check(minBodyDepth>=54,"the feathered torso alone has a full side profile in both directions");
 log<<"OwlBackFall MinimumVisiblePixelsPerFoot "<<minVisibleClawPixels<<'\n';
 check(minVisibleClawPixels>=48,"both feet remain visible over the breast after landing at every sampled heading");
 bool toesUncover=false,shinsUncover=false,progressive=true;
 float lastShin=1,lastToe=1;
 for(const auto& pose:fall){
  const auto d=owlDrawing({pose,0,0,1});
  const float shin=d.parts[WingBands].exposedFrom,toe=d.parts[WingBands+1].exposedFrom;
  progressive&=toe<=lastToe&&shin<=lastShin&&shin>0;
  toesUncover|=toe>0&&toe<1&&shin==1;
  shinsUncover|=toe==0&&shin<1;
  lastShin=shin;lastToe=toe;
 }
 check(progressive&&toesUncover&&shinsUncover,"the toes emerge first and the upper shins stay under the feathers throughout the fall");
 source.id=FirstSummonedEnemyId;source.deathDirection={1,-1};
 {
  Game trial=baseline;
  trial.enemies={source};trial.sounds.clear();
  auto& replica=trial.enemies.front();
  replica.owlTarget=replica.owlFrom;
  replica.deathElapsed=0;
  int landedAt=0,soundedAt=0;
  for(int tick=1;tick<=60;++tick){
   trial.advanceEnemyDeaths(1.f/60);
   if(!landedAt&&replica.corpseGrounded())landedAt=tick;
   if(!soundedAt&&!trial.sounds.empty())soundedAt=tick;
  }
  log<<"OwlFallSeconds "<<replica.contactTime()<<" ContactTick "<<landedAt<<" CueTick "<<soundedAt<<'\n';
  check(landedAt==30&&soundedAt==landedAt&&trial.sounds.size()==1&&trial.sounds.front().cue==enemyFallCue(CopperOwl),
        "the summoned owl touches snow and sounds its single landing cue half a second after the last hit");
 }
 source.deathElapsed=source.contactTime();
 const auto onSnow=owlDrawing(owlState(source));source.deathElapsed=-1;
 const auto still=owlDrawing(owlState(source));
 bool locked=onSnow.count==still.count&&onSnow.anchorY==still.anchorY;
 for(int i=0;locked&&i<still.count;++i){
  locked&=onSnow.parts[i].cut==still.parts[i].cut&&
          onSnow.parts[i].exposedFrom==still.parts[i].exposedFrom;
  for(int j=0;j<4;++j)
   locked&=onSnow.parts[i].xy[j].x==still.parts[i].xy[j].x&&onSnow.parts[i].xy[j].y==still.parts[i].xy[j].y;
 }
 check(locked,"the back and both wingtips stay exactly where they touch down");
 game.ridgeLight.arena=2;game.player=ridge::Arena+V{2,-1};
 auto& guardian=game.enemies.back();guardian.owlFlight=ridge::Flight::Dive;
 guardian.owlClock=ridge::Dive-.01f;guardian.owlFrom=guardian.pos;guardian.owlTarget=game.player;
 const float beforeContact=game.hp;game.updateRidgeOwl(guardian,.02f,false);
 check(game.hp<beforeContact&&guardian.owlFlight==ridge::Flight::Watch,"the talon contact deals real damage in the campaign");
 auto diveTest=[&](V offset,bool dodge){
  Game trial=baseline;auto& actor=trial.enemies.back();actor.id=FirstSummonedEnemyId;
  actor.owlFrom=actor.pos;actor.owlTarget=actor.pos+V{4.f,-2.f};trial.player=actor.owlTarget+offset;
  actor.owlFlight=ridge::Flight::Dive;actor.owlClock=0;actor.owlWhistled=true;
  const float hp=trial.hp;trial.updateRidgeOwl(actor,.70f*ridge::Dive,dodge);
  const bool overhead=distance(actor.pos,actor.owlTarget)<.08f&&trial.hp==hp&&owlState(actor).pose.height>115;
  trial.updateRidgeOwl(actor,.31f*ridge::Dive,dodge);
  return overhead&&actor.owlFlight==ridge::Flight::Watch&&((trial.hp<hp)==(!dodge&&length(offset)<.01f));
 };
 check(diveTest({},false)&&diveTest({.83f,.83f},false)&&diveTest({},true),
       "the owl reaches the space overhead before dropping, and stepping past the claws or rolling avoids damage");
 // Check the actual angle consumed by the body, not only the AI's yaw.
 for(int i=0;i<8;i++){
  auto bird=baseline.enemies.back();
  const float a=i*PI/4;
  bird.owlFrom=bird.pos;bird.owlTarget=bird.pos+V{4*std::cos(a),4*std::sin(a)};
  bird.owlFlight=ridge::Flight::Dive;
  const auto course=ridge::projection(bird.owlTarget)-ridge::projection(bird.owlFrom);
  const V projected{course.x,course.y+copper_owl_motion::Dive.front().height};
  bool aligned=true;
  for(int j=0;j<=16;++j){
   bird.owlClock=j*ridge::Dive/16;bird.pos=bird.owlTarget+(bird.owlFrom-bird.owlTarget)*ridge::diveRemaining(j/16.f);
   const float angle=owlState(bird).yaw;
   const V face=normalized(V{std::sin(angle),ActorGroundSquash*std::cos(angle)});
   aligned&=distance(face,normalized(projected))<.001f;
  }
  check(aligned,"head, chest and claws face the projected strike including the last vertical drop");
 }
 auto vertical=baseline;auto& over=vertical.enemies.back();over.id=FirstSummonedEnemyId;
 over.owlTarget=over.owlFrom=vertical.player=over.pos;over.owlFlight=ridge::Flight::Dive;over.owlClock=ridge::Dive-.01f;
 const float beforeVertical=vertical.hp;vertical.updateRidgeOwl(over,.02f,false);
 check(vertical.hp<beforeVertical,"a second strike directly above a stationary target also reaches with the claws");
 auto loading=baseline;auto& resumed=loading.enemies.back();resumed.id=FirstSummonedEnemyId;
 resumed.owlFrom=resumed.pos;resumed.owlTarget=resumed.pos+V{4,-2};resumed.owlFlight=ridge::Flight::Dive;
 resumed.owlClock=ridge::Dive*.42f;resumed.pos=resumed.owlFrom+(resumed.owlTarget-resumed.owlFrom)*.42f;
 const V savedPosition=resumed.pos;loading.updateRidgeOwl(resumed,.0001f,false);
 check(distance(resumed.pos,savedPosition)<.01f,"resuming a save from a linear dive preserves the first position on the new approach");
 if(!capture)return;

 const auto start=std::chrono::steady_clock::now();
 fs::create_directories(out/"lot");const auto target=LoadRenderTexture(WorldW,H);
 game=baseline;game.developerSession=true;game.level=100;game.hp=float(game.maxHp());game.ridgeLight.arena=2;
 const V centerPoint{110,35};
 Enemy actor=game.enemies.back();actor.id=FirstSummonedEnemyId;actor.home=actor.pos=centerPoint;
 actor.animation.faceAim(1,1,true);actor.animation.facingAngle=actor.animation.targetAngle;
 game.enemies={actor};game.player=ridge::Arrival;
 game.messageTime=0;mouse={-1900,-1900};hovered={};game.effects.clear();
 auto& bird=game.enemies.front();bool exported=true,framed=true;int frames=0;
 int liveGlints=0,fallGlints=0,shadowSamples=0,shadowPeak=0;
 std::ofstream bounds(out/"lot"/"obrys.tsv");
 const auto cropOrigin=[](float preferred,float first,float last,int extent,int limit){
  const int low=std::max(0,int(std::ceil(last+8))-extent);
  const int high=std::min(limit-extent,int(std::floor(first-8)));
  const int origin=int(std::round(preferred));
  return low<=high?std::clamp(origin,low,high):std::clamp(origin,0,limit-extent);
 };
 auto frame=[&](V anchor,float above,bool patrol=false){
  // Keep the hero out of detection range during the simulation. The renderer
  // follows the hero's position, so move the viewpoint only for the capture.
  const V player=game.player;
  if(patrol)game.player=centerPoint+V{3.8f,-3.8f};
  // Include the same combat overlay as gameplay, without HUD labels.
  prepareLiveWorld();BeginTextureMode(target);ClearBackground(Ink);
  native_world::beginOpaqueFrame();drawWorld();native_world::finishOpaqueBackground();actor_art::finishShadowFrame();
  drawImpactBursts();EndTextureMode();
  Image shot=LoadImageFromTexture(target.texture);ImageFlipVertical(&shot);
  if(!shot.data){game.player=player;exported=false;return;}
  const auto at=screen(anchor);
  const int w=416,h=368;
  const auto drawing=owlDrawing(owlState(bird));
  const auto base=screen(bird.pos);
  for(const auto& hit:game.combatImpacts)if(hit.owlId==bird.id&&hit.life>EnemyImpactLife-.05f){
   const auto c=GetImageColor(shot,int(base.x+drawing.breast.x),int(base.y-drawing.anchorY+drawing.breast.y));
   if(owlProbe(drawing,drawing.breast)&&c.r>230&&c.g>210&&c.b>165){
    if(bird.alive)++liveGlints;else ++fallGlints;
   }
  }
  if(bird.dying()&&bird.deathElapsed>=.15f&&bird.deathElapsed<.24f){
   const auto c=GetImageColor(shot,int(base.x),int(base.y));
   shadowPeak=std::max(shadowPeak,int(std::min({c.r,c.g,c.b})));++shadowSamples;
  }
  float left=10000,right=-10000,top=10000,bottom=-10000;
  for(int i=0;i<drawing.count;++i)for(auto uv:drawing.parts[i].cut->hull){
   auto p=owlPoint(drawing.parts[i],uv);
   p.x+=base.x;p.y+=base.y-drawing.anchorY;
   left=std::min(left,p.x);right=std::max(right,p.x);
   top=std::min(top,p.y);bottom=std::max(bottom,p.y);
  }
  const auto hero=screen(game.player);
  const int x=cropOrigin(at.x-w*.5f,patrol?left:std::min(left,hero.x-34),
                         patrol?right:std::max(right,hero.x+34),w,shot.width);
  const int y=cropOrigin(at.y-above,patrol?top:std::min(top,hero.y-100),
                         patrol?bottom:std::max(bottom,hero.y+6),h,shot.height);
  framed&=left>=x+7&&right<=x+w-7&&top>=y+7&&bottom<=y+h-7&&
           (patrol||(hero.x>=x+25&&hero.x<=x+w-25&&hero.y>=y+92&&hero.y<=y+h-5));
  bounds<<frames<<'\t'<<left-x<<'\t'<<top-y<<'\t'<<right-x<<'\t'<<bottom-y<<'\t'
        <<(patrol?-1.f:hero.x-x)<<'\t'<<(patrol?-1.f:hero.y-y)<<'\n';
  game.player=player;
  ImageCrop(&shot,{float(x),float(y),float(w),float(h)});
  exported=ExportImage(shot,(out/"lot"/TextFormat("%03d.png",frames++)).string().c_str())&&exported;
  UnloadImage(shot);
 };
 float travel=0,turn=0;
 constexpr int patrolFrames=192;
 const auto patrolStart=std::chrono::steady_clock::now();
 for(int n=0;n<patrolFrames;n++){
  for(int sub=0;sub<2;sub++){
   const float a=PI*.25f+std::max(0.f,(n*2+sub)/60.f-1.48f)*1.45f;
   bird.behavior=EnemyBehavior::Patrol;bird.patrolGoalActive=true;
   bird.patrolGoal=bird.pos+V{std::cos(a),std::sin(a)}*1.15f;
   const auto before=bird.pos;const float angle=owlYaw(bird.animation);
   game.update(1.f/60,{},false);
   travel+=distance(before,bird.pos);
   turn+=std::remainder(owlYaw(bird.animation)-angle,2*PI);
  }
  frame(centerPoint,242,true);
 }
 const double patrolSeconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-patrolStart).count();
 check(travel>1.8f&&std::abs(turn)>5.8f,"the patrol moves and banks through a full turn using game locomotion");
 const V startPos=bird.pos;
 game.player=startPos+V{2.25f,-1.05f};
 V focus=(startPos+game.player)*.5f;
 bird.owlCooldown=0;
 bool tookHit=false,killed=false,landed=false,damageDealt=false;
 for(int n=0;n<147;n++){
  if(n==75){
   const float hp=bird.hp;game.attack(bird.pos-game.player);tookHit=bird.hp<hp&&bird.alive;
  }
  if(n==94){
   bird.hp=1;game.attack(bird.pos-game.player);
   killed=bird.dying()&&bird.loot[QuestLootSlot].empty();
  }
  for(int sub=0;sub<2;++sub){
   const V step=n>=61&&n<75&&distance(game.player,bird.pos)<1.50f?V{.7071f,-.7071f}:V{};
   game.update(1.f/60,step,false);
   damageDealt|=game.heroHitReactionRemaining>0;
  }
  landed|=killed&&!bird.dying();
  focus=focus+((bird.pos+game.player)*.5f-focus)*.08f;
  frame(focus,211.f+.69f*std::max(0.f,owlState(bird).pose.height));
 }
 check(damageDealt,"the developer hero visibly reacts at the owl's contact");
 check(tookHit,"a normal sword swing reaches the flinch animation");
 check(killed&&landed,"a second sword swing reaches the fallen and resting poses");
 log<<"OwlSwordGlints Live "<<liveGlints<<" Falling "<<fallGlints<<" ShadowSamples "<<shadowSamples<<" Peak "<<shadowPeak<<'\n';
 check(liveGlints==1&&fallGlints==1,"both sword glints land on opaque breast feathers, including the killing hit");
 check(shadowSamples>=2&&shadowPeak<185,"the first contact shadow does not flash white below the falling owl");
 const double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
 const auto viewsStart=std::chrono::steady_clock::now();
 fs::create_directories(out/"lapy");
 const auto savedPose=bird.animation;
 const auto savedPlayer=game.player;
 game.player=bird.pos+V{2.6f,-2.6f};
 int views=0;
 for(int view=0;view<8;++view){
  bird.animation.facingInitialized=true;
  bird.animation.facingAngle=view*PI/4;
  prepareLiveWorld();Image shot=marshReviewImage(target);
  if(!shot.data)continue;
  const auto base=screen(bird.pos);
  ImageCrop(&shot,{base.x-99,base.y-103,198,198});
  views+=ExportImage(shot,(out/"lapy"/TextFormat("%02d.png",view)).string().c_str());
  UnloadImage(shot);
 }
 bird.animation=savedPose;game.player=savedPlayer;
 UnloadRenderTexture(target);
 log<<"OwlRestViews "<<views<<" Seconds "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-viewsStart).count()<<'\n';
 check(views==8,"captured the raised feet in eight resting views on snow");
 log<<"OwlFrames "<<frames<<" OwlRenderSeconds "<<seconds<<" PatrolFrames "<<patrolFrames<<" PatrolRenderSeconds "<<patrolSeconds
    <<" PatrolTravel "<<travel<<" PatrolTurn "<<turn<<'\n';
 check(exported&&frames==patrolFrames+147,"captured the complete owl sequence from the gameplay renderer");
 check(framed&&bounds.good(),"the entire owl fits the patrol and combat crops, with the hero visible throughout the fight");
}
