#pragma once

// Opt-in companion to the hidden combat checks. Test the actual renderers,
// including outlines, hit reactions, the death handoff and transparent margins.
inline bool runActorEdgeQA(const fs::path& output){
 fs::create_directories(output/"actors-before");fs::create_directories(output/"actors-after");
 std::ofstream log(output/"actor-aa-tests.txt");
 int checks=0,failures=0;
 auto check=[&](bool ok,const char* label){
  ++checks;failures+=!ok;log<<(ok?"PASS: ":"FAIL: ")<<label<<std::endl;
 };
 const auto coverage=actor_art::edgeCoverage;
 check(coverage.id&&actor_art::actorResolve.id&&!audioSystem.available&&IsWindowState(FLAG_WINDOW_HIDDEN),
       "hidden silent actor test with coverage shader");
 game=Game(12593);game.player={15,15};game.enemies.clear();game.props.clear();game.forage.clear();game.messageTime=0;
 welcome=paused=help=false;intro={};towerStory={};mouse={-100,-100};
 prepareCanvas(1.f);actor_art::finishShadowFrame();
 const auto target=LoadRenderTexture(528,520);
 if(!target.id)return false;
 auto walk=[](Enemy& e,float angle,float phase){
  auto& a=e.animation;
  a.facingInitialized=a.motionInitialized=a.moving=true;
  a.direction=directionAtScreenAngle(angle);a.targetAngle=a.facingAngle=angle;
  a.moveBlend=1;a.phase=phase;a.idleTime=phase*2;
 };
 double energy[2]{};
 // At a smaller display scale this rig uses a 4x sample grid, at larger
 // scales a 2x grid. Both must smooth the moving outline without cropping.
 constexpr float armorScales[]={.8f,4.f/3,1.5f};
 constexpr int standard=EnemyTypeCount+3;
 for(int group=0;group<standard+int(std::size(armorScales));group++){
  const int extra=group-standard;
  const int type=extra<0?group:VolcanoBossType;
  const char* name=type<EnemyTypeCount?enemyInfo(type).name:
                   type==EnemyTypeCount?"Eldrin":type==EnemyTypeCount+1?"Miron":"Prologue";
  double jumps[2]{},maxDrift=0;
  bool intact=true;
  int differences=0;
  std::vector<unsigned char> last[2];
  if(extra>=0)log<<"Varkhor edge scale "<<armorScales[extra]<<'\n';
  for(int pose=0;pose<(extra<0?16:5);pose++){
   const bool slide=pose<=4;
   const int facing=extra>=0?(3+2*extra):slide?1:(pose-5)%8;
   const float zoom=extra>=0?armorScales[extra]:pose==13?1.5f:pose==14?2.4f:1.f;
   const float clock=slide?.8f:pose*.43f;
   const float x=(263.25f+(slide?.25f*pose:0.f))/zoom,y=376.625f/zoom;
   const Color outline=pose==11?Gold:BLANK;
   Enemy e{FirstSummonedEnemyId+type,type,{16,14},{16,14},100,100};
   if(type<EnemyTypeCount){
    walk(e,facing*PI/4+.13f,slide?.35f:std::fmod(pose*.177f,1.f));
    if(pose>=5&&pose<=9)e.strike=(pose-4)*.17f*meleeRecovery(type);
    if(pose==10){e.flash=.83f*enemyHitRecovery(type);e.hitDirection={1,-1};}
    if(type==CopperOwl&&pose==12){e.owlFlight=ridge::Flight::Above;e.owlClock=.32f;}
    if(pose==15){game.beginEnemyDeath(e,0);e.alive=false;e.deathElapsed=e.contactTime()*.67f;}
   }
   Color* pixels[2]{};
   for(int mode=0;mode<2;mode++){
    actor_art::edgeCoverage=mode?coverage:RenderTexture2D{};
    BeginTextureMode(target);ClearBackground(BLANK);BeginMode2D({{0,0},{0,0},0,zoom});
    native_world::beginOpaqueFrame();
    if(type==EnemyTypeCount)eldrin_art::draw({x,y},1,clock,0);
    else if(type==EnemyTypeCount+1) tower_furniture::drawSprite(tower_furniture::MerchantSprite,{x,y},1,WHITE,outline.a!=0,clock);
    else if(type==EnemyTypeCount+2)drawStoryMage(x,y,1,clock,.5f);
    else if(e.alive)actor_art::drawEnemy(e,x,y,outline);
    else corpseArt(e,x,y,outline);
    native_world::finishOpaqueBackground();EndMode2D();EndTextureMode();
    Image im=LoadImageFromTexture(target.texture);
    if(im.data){pixels[mode]=LoadImageColors(im);UnloadImage(im);}
   }
   if(!pixels[0]||!pixels[1])intact=false;
   else{
    double area[2]{};
    int changed=0,missing=0;
    const int count=target.texture.width*target.texture.height;
    if(!pose)for(auto& alpha:last)alpha.resize(count);
    for(int i=0;i<count;i++){
     const int a=pixels[0][i].a,b=pixels[1][i].a;
     area[0]+=a;area[1]+=b;
     changed+=std::abs(a-b)>2;
     if(slide){
      for(int k=0;k<2;k++){
       int alpha=pixels[k][i].a,delta=alpha-last[k][i];
       if(pose)jumps[k]+=delta*delta;
       last[k][i]=static_cast<unsigned char>(alpha);
      }
     }
     // Single-pixel gaps are expected on an unfiltered subpixel feature.
     // A fully missing neighborhood indicates clipping or a lost layer.
     if(a>155&&b<10){
      bool found=false;
      for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
       const int j=i+dy*target.texture.width+dx;
       if(j>=0&&j<count&&pixels[1][j].a>10)found=true;
      }
      missing+=!found;
     }
    }
    const double drift=std::abs(area[1]-area[0])/std::max(1.,area[0]);
    maxDrift=std::max(maxDrift,drift);
    if(area[0]<10000||drift>.06||missing>2){
     log<<"  pose "<<pose<<" areas "<<area[0]<<" "<<area[1]<<" missing "<<missing<<'\n';
     intact=false;
    }
    differences+=changed;
   }
   for(auto p:pixels)if(p)UnloadImageColors(p);
  }
  for(int k=0;k<2;k++)energy[k]+=jumps[k];
  log<<type<<" "<<name<<" area drift "<<maxDrift<<" changed "<<differences
     <<" squared step ratio "<<jumps[1]/std::max(1.,jumps[0])<<'\n';
  check(intact&&differences>50&&jumps[1]<jumps[0],name);
 }
 UnloadRenderTexture(target);
 actor_art::edgeCoverage=coverage;
 log<<"All squared step ratio "<<energy[1]/std::max(1.,energy[0])<<'\n';
 check(energy[1]<energy[0],"lower edge variation across subpixel motion");
 // Translating the camera by whole pixels must only clip the image. Compare
 // both visible halves to the same pose rendered fully inside the viewport.
 const auto crossing=LoadRenderTexture(768,768);
 auto stableEdge=[&](int type,float zoom){
  if(!crossing.id)return false;
  Enemy e{FirstSummonedEnemyId+type,type,{16,14},{16,14},100,100};
  walk(e,5.f*PI/4+.13f,.35f);
  auto capture=[&](float shift){
   BeginTextureMode(crossing);ClearBackground(BLANK);
   BeginMode2D({{shift,0},{0,0},0,zoom});
   native_world::beginOpaqueFrame();
   actor_art::drawEnemy(e,384.25f/zoom,555.375f/zoom,Gold);
   native_world::finishOpaqueBackground();EndMode2D();EndTextureMode();
   return LoadImageFromTexture(crossing.texture);
  };
  auto full=capture(0);
  bool ok=full.data&&full.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
  for(int dx:{-384,384}){
   if(!ok)break;
   auto part=capture(float(dx));
   int visible=0,changed=0;
   if(part.data&&part.format==full.format){
    const auto* src=static_cast<const Color*>(full.data);
    const auto* dst=static_cast<const Color*>(part.data);
    for(int y=0;y<768;y++)for(int x=std::max(0,-dx);x<std::min(768,768-dx);x++){
     const int n=768*y+x;
     const auto a=src[n],b=dst[n+dx];
     visible+=a.a>32;
     changed+=std::max({std::abs(a.a-b.a),std::abs(a.r-b.r),std::abs(a.g-b.g),std::abs(a.b-b.b)})>6;
    }
   }
   if(part.data)UnloadImage(part);
   log<<"Camera edge "<<type<<" zoom "<<zoom<<" shift "<<dx<<" visible "<<visible<<" changed "<<changed<<'\n';
   ok=visible>100&&changed<=std::max(12,visible/1000);
  }
  if(full.data)UnloadImage(full);
  return ok;
 };
 check(stableEdge(EmberDrakeType,4.f/3),"drake keeps edge detail as it crosses the viewport");
 check(stableEdge(FireImpType,1.5f),"imp keeps its outline as it crosses the viewport");
 check(stableEdge(VolcanoBossType,2.f),"Varkhor keeps the same coverage on high DPI displays");
 if(crossing.id)UnloadRenderTexture(crossing);
 // Eight live enemies in one game scene. Alternate order to distribute the
 // terrain-cache work fairly, and wait on the GPU before stopping the timer.
 constexpr int types[]={6,2,1,3,4,5,7,0};
 for(int i=0;i<8;i++){
  const int type=types[i];const float hp=enemyInfo(type).health;
  game.enemies.push_back({100+i,type,game.player,game.player,hp,hp});
 }
 double seconds[2]{},completed[2]{};
 const auto finish=reinterpret_cast<void(*)()>(glfwGetProcAddress("glFinish"));
 bool saved=true;
 for(int frame=-2;frame<60;frame++){
  game.time=(frame+2)/30.f;
  for(int i=0;i<8;i++){
   auto& e=game.enemies[i];
   const float a=frame*PI/30.f+i*.6f;
   const Vector2 center=i<2?Vector2{232.f+114*i,478.f}:Vector2{606.f+(i%3)*137.f,i<5?337.f:583.f};
   e.pos=e.home=toWorld({center.x+23*std::sin(a),center.y-11.5f*std::cos(a)});
   walk(e,std::atan2(.5f*std::sin(a),std::cos(a)),std::fmod(game.time*1.5f,1.f));
  }
  for(int pass=0;pass<2;pass++){
   const int mode=pass^(frame&1);
   actor_art::edgeCoverage=mode?coverage:RenderTexture2D{};
   const double start=GetTime();renderScene();
   if(finish){
    rlDrawRenderBatchActive();finish();
    if(frame>=0)completed[mode]+=GetTime()-start;
   }
   Image im=LoadImageFromTexture(canvas.texture);
   if(frame>=0)seconds[mode]+=GetTime()-start;
   if(!im.data){saved=false;continue;}
   if(frame>=0){
    ImageFlipVertical(&im);ImageCrop(&im,{160,350,256,166});
    saved&=ExportImage(im,(output/(mode?"actors-after":"actors-before")/TextFormat("%03d.png",frame)).string().c_str());
   }
   UnloadImage(im);
  }
 }
 actor_art::edgeCoverage=coverage;
 log<<"GameplayFrames 60 BeforeSeconds "<<seconds[0]<<" AfterSeconds "<<seconds[1]<<'\n';
 if(finish)log<<"CompletedGpuFrames 60 BeforeSeconds "<<completed[0]<<" AfterSeconds "<<completed[1]<<'\n';
 check(saved,"walking and turning in the gameplay renderer");
 log<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';
 hero_portrait::ready=false;game=Game{};refreshDisplayLayout();
 return failures==0;
}
