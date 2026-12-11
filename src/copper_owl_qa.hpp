#pragma once
template<class Check>
inline void checkOwlTorsoFlight(Check check,std::ostream& log){
 using namespace ridge_art;
 using namespace copper_owl_motion;
 bool seamless=true;
 for(auto member:{&Pose::stroke,&Pose::wrist,&Pose::sweep,&Pose::fold,&Pose::pitch,&Pose::grip,
                  &Pose::height,&Pose::bank,&Pose::leftLeg,&Pose::rightLeg,&Pose::toes,&Pose::surge,&Pose::neck,&Pose::tail,
                  &Pose::leftSway,&Pose::rightSway}){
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
 check(seamless,"both wingbeats and the glide join at the same pose and real-time speed on every articulated channel");
 const int start=WingBands+4;
 float minArea=1,maxGap=0,minWingWidth=1000,headLo=180,headHi=-180,chestLo=180,chestHi=-180;
 int chestPeak=0,tailPeak=0;float steepestChest=-180,steepestTail=-180;
 auto dist=[](Vector2 a,Vector2 b){return std::hypot(a.x-b.x,a.y-b.y);};
 for(int dir=0;dir<96;++dir){
  const float yaw=dir*(2*PI/96);
  for(const Clip* flight:{&Beat,&Glide})for(int f=0;f<=60;++f)for(float bank:{-14.f,0.f,14.f}){
   auto pose=(*flight)[f];pose.bank+=bank;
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
   if(dir==24&&flight==&Beat&&bank==0){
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
   }
  }
 }
 log<<"FlightMesh Gap "<<maxGap<<" MinimumOrientedArea "<<minArea<<" ChestArc "<<chestHi-chestLo
    <<" FaceArc "<<headHi-headLo<<" TailDelaySamples "<<tailPeak-chestPeak<<" MinimumWingWidth "<<minWingWidth<<'\n';
 check(maxGap<.001f&&minArea>.09f,"the head, breast and tail stay joined without a flipped panel in 96 headings and both banks");
 check(chestHi-chestLo>16&&headHi-headLo<7&&tailPeak-chestPeak>=3&&tailPeak-chestPeak<=12,
       "the rendered chest pitches, the gaze stays steady and the tail follows the breast");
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
 auto straight=[&](float yaw){
  BeginTextureMode(turnTarget);ClearBackground(BLANK);
  paintOwl(owlDrawing({copper_owl_motion::Beat[10],yaw,0,0}),150,108,1,BLANK);
  EndTextureMode();return LoadImageFromTexture(turnTarget.texture);
 };
 for(float seam:{0.f,PI}){
  Image a=straight(seam-.0001f),b=straight(seam+.0001f);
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
 UnloadRenderTexture(turnTarget);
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
  bool inward=true;
  for(float turn:{-.8f,.8f}){
   motion.turnLean=turn;
   auto bank=[&](float a){motion.facingAngle=a;return owlLivePose(bird,motion,0,0).bank;};
   inward&=bank(PI*.5f)*turn<-7&&bank(-PI*.5f)*turn>7&&std::abs(bank(0))<.01f;
  }
  check(inward,"the owl leans into either turn from the front and back and keeps a clean side profile");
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
       lift>9&&lift<14&&drive>7&&glide[23].stroke<15,
       "the power stroke lifts the breast and drives it forward into open-winged gliding");
 const auto leftPeak=std::max_element(clip.begin(),clip.end(),[](auto a,auto b){return a.leftLeg<b.leftLeg;});
 const auto rightPeak=std::max_element(clip.begin(),clip.end(),[](auto a,auto b){return a.rightLeg<b.rightLeg;});
 check(leftPeak->leftLeg-clip[23].leftLeg>25&&rightPeak->rightLeg-clip[23].rightLeg>19&&
       rightPeak-leftPeak>=4&&rightPeak-leftPeak<=10&&clip[23].toes-clip[44].toes>12,
       "the two dangling legs and the toes follow the wingbeat with separate timing");
 constexpr int toeRow=600+OwlKnuckleRow;
 {
  float lo=100,hi=-100,glideSpan=0;
  for(const auto* flight:{&clip,&glide})for(const auto pose:*flight){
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
  const auto hit=owlDrawing({copper_owl_motion::Dive.back(),yaw,0,0});
  bool touched=false;float early=-999,late=-999;
  for(int i=0;i<hit.count;++i){
   const auto& part=hit.parts[i];const auto& cut=*part.cut;
   if(cut.body||cut.y!=toeRow)continue;
   for(auto uv:cut.hull){
    early=std::max(early,owlPoint(lead.parts[i],uv).y-lead.anchorY);
    late=std::max(late,owlPoint(part,uv).y-hit.anchorY);
   }
   for(int y=0;y<cut.h;y+=2)for(int x=0;x<cut.w;x+=2){
    if(owlPartMask[(cut.y+y)*owlParts.width+cut.x+x]<128)continue;
    const auto at=owlPoint(part,{(x+.5f)/cut.w,(y+.5f)/cut.h});
    const float h=hit.anchorY-at.y;
    touched|=std::abs(at.x)<18&&h>=42&&h<=84;
   }
  }
  drop=std::min(drop,late-early);aimed+=touched;
 }
 log<<"OverheadStrike Directions "<<aimed<<" MinimumVerticalClawTravel "<<drop<<'\n';
 check(aimed==96&&drop>27,"in all 96 directions the painted claws descend into the hero's upper body at impact");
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
 source.id=FirstSummonedEnemyId;
 const float finalBank=std::abs(owlState(source).pose.bank);
 check(settled(source)&&finalBank>45&&finalBank<60,"the summoned owl settles on one flank with a partial roll and holds the grounded pose");
 auto lying=owlDrawing(owlState(source));float gap=999;
 for(int i=0;i<lying.count;++i)if(lying.parts[i].cut->body)
  for(auto uv:lying.parts[i].cut->hull)gap=std::min(gap,lying.anchorY-owlPoint(lying.parts[i],uv).y);
 check(gap<1.f&&gap>=-.01f,"the weight of the fallen owl rests on its breast rather than its outer primaries");
 float maxBreastGap=0;
 for(float side:{-1.f,1.f})for(int dir=0;dir<16;++dir){
  auto p=copper_owl_motion::Fall.back();p.bank*=side;
  const auto d=owlDrawing({p,dir*PI/8,1,1});float breast=-999;
  for(int i=0;i<d.count;++i){
   const auto& part=d.parts[i];const auto& cut=*part.cut;if(!cut.body)continue;
   for(int y=cut.h*.26f;y<cut.h*.67f;y+=2)for(int x=0;x<cut.w;x+=2){
    if(owlMask[(cut.y+y)*owl.width+cut.x+x]<128)continue;
    breast=std::max(breast,owlPoint(part,{(x+.5f)/cut.w,(y+.5f)/cut.h}).y);
   }
  }
  maxBreastGap=std::max(maxBreastGap,d.anchorY-breast);
 }
 log<<"RestingBreast MaximumGap "<<maxBreastGap<<'\n';
 check(maxBreastGap<5.5f,"the feathered flank settles against the snow on either side, away from the narrow tail tip");
 source.deathElapsed=.49f*enemy_death::duration(CopperOwl)*source.fallTimeScale();
 source.deathDirection={1,-1};const float rightFall=owlState(source).pose.bank;
 source.deathDirection={-1,1};const float leftFall=owlState(source).pose.bank;
 const float midFall=std::abs(leftFall);
 source.id=5008;source.deathElapsed=.36f*enemy_death::duration(CopperOwl);
 check(leftFall*rightFall<0&&midFall>22&&midFall<37&&std::abs(owlState(source).pose.bank)>24,
       "the mortal fall tips gradually on either side and the campaign guardian also lists before recovering");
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
 game.enemies={actor};game.player=ridge::Arrival;
 game.messageTime=0;mouse={-1900,-1900};hovered={};game.effects.clear();
 auto& bird=game.enemies.front();bool exported=true,framed=true;int frames=0;
 auto frame=[&](V anchor,float above){
  prepareLiveWorld();Image shot=marshReviewImage(target);if(!shot.data){exported=false;return;}
  const auto at=screen(anchor);
  const int w=394,h=368;
  const auto drawing=owlDrawing(owlState(bird));
  float crown=10000;
  for(int i=0;i<drawing.count;++i)for(auto uv:drawing.parts[i].cut->hull)
   crown=std::min(crown,owlPoint(drawing.parts[i],uv).y);
  crown+=screen(bird.pos).y-drawing.anchorY;
  const int x=std::clamp(int(std::round(at.x-w*.5f)),0,shot.width-w);
  const int top=std::min(int(std::round(at.y-above)),int(std::floor(crown))-11);
  const int y=std::clamp(top,0,shot.height-h);
  framed&=crown-y>=10&&(distance(game.player,bird.pos)>7||screen(game.player).y-y<h-6);
  ImageCrop(&shot,{float(x),float(y),float(w),float(h)});
  exported=ExportImage(shot,(out/"lot"/TextFormat("%03d.png",frames++)).string().c_str())&&exported;
  UnloadImage(shot);
 };
 float travel=0,turn=0;
 constexpr int patrolFrames=168;
 const auto patrolStart=std::chrono::steady_clock::now();
 for(int n=0;n<patrolFrames;n++){
  for(int sub=0;sub<2;sub++){
   const float a=std::max(0.f,(n*2+sub)/60.f-.68f)*1.45f;
   bird.behavior=EnemyBehavior::Patrol;bird.patrolGoalActive=true;
   bird.patrolGoal=bird.pos+V{std::cos(a),std::sin(a)}*1.15f;
   const auto before=bird.pos;const float angle=owlYaw(bird.animation);
   game.update(1.f/60,{},false);
   travel+=distance(before,bird.pos);
   turn+=std::remainder(owlYaw(bird.animation)-angle,2*PI);
  }
  frame(centerPoint,242);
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
 UnloadRenderTexture(target);
 const double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
 log<<"OwlFrames "<<frames<<" OwlRenderSeconds "<<seconds<<" PatrolFrames "<<patrolFrames<<" PatrolRenderSeconds "<<patrolSeconds
    <<" PatrolTravel "<<travel<<" PatrolTurn "<<turn<<'\n';
 check(exported&&frames==patrolFrames+147,"captured the complete owl sequence from the gameplay renderer");
 check(framed,"the raised wing tips and the hero fit the combat preview at the top and bottom of the dive");
}
