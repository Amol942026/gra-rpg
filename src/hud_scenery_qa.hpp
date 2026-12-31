#pragma once
// Opt-in captures for the live renderer. The caller requires background and silent mode.
bool reviewHudScenery(const fs::path& out){
 fs::create_directories(out/"turn");
 std::ofstream log(out/"scenery.txt");
 bool passed=true;
 const auto check=[&](bool ok,const char* note){log<<(ok?"PASS ":"FAIL ")<<note<<std::endl;passed&=ok;};
 welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=false;
 mouse={0,0};nearbyPage=0;dragging={};
 const auto shot=[&](const char* name){renderScene();saveTexture(canvas,(out/name).string());};
 check(developerStart(game,developerDestination("tower-5"),true),"tower destination");
 game.player=towerBalconyPoint(10.3f);game.messageTime=0;game.time=2.8f;
 prepareCanvas(1.f);shot("observatory.png");
 check(observatory_deck::layers[0].id&&observatory_deck::layers[1].id,"both new terrace layers");
 check(journalRect().x<20&&journalRect().x+journalRect().width<skillActionRect(0).x&&
  actionRect(4).x+actionRect(4).width<WorldW,"journal, shortcuts and sidebar are separate");
 game=Game{};game.activateField(WorldLocation::Desert);game.dawnQuest=DawnQuest::AtTower;
 game.collectedFragments=1;game.messageTime=0;
 int inspected=0,slopes=0,errors=0;
 float steepest=-1;
 for(const auto& prop:game.props){
  const auto foot=desert_support::foot(prop.type);
  if(!foot.rx)continue;
  const auto s=propArtSize(prop);
  const auto seat=desert_support::seat(prop,foot,s);
  const auto base=desert_support::mount(prop,screen(prop.pos));
  const auto center=screenFlat(prop.pos);
  const float h=desert_support::elevation(prop.pos+V{foot.x*s/80,-foot.x*s/80});
  const float gap=base.y+(foot.row-208)*s-(center.y-h);
  errors+=!std::isfinite(gap)||gap<-.01f||gap>5.01f;
  inspected++;slopes+=std::abs(seat.slope)>.025f;
  if(std::abs(seat.slope)>steepest){steepest=std::abs(seat.slope);game.player=prop.pos+V{2,-2};}
 }
 log<<"Desert props "<<inspected<<", slopes "<<slopes<<", bad contacts "<<errors<<std::endl;
 check(inspected>0&&slopes>0&&!errors,"all calibrated bases touch the triangulated terrain");
 shot("desert-hill.png");
 // Exercise both field projections, fractional motion, a second instance
 // batch, and removal in the same frame that an enemy stops being alive.
 const Rectangle map=minimapRect();
 const auto miniTarget=LoadRenderTexture(int(map.width),int(map.height));
 check(miniTarget.id&&minimap_marker::dots.vao,"batched enemy marker shader is available");
 const auto mapImage=[&](bool markersOnly=false){
  BeginTextureMode(miniTarget);ClearBackground(BLANK);
  BeginMode2D({{0,0},{map.x,map.y},0,1});
  if(markersOnly)drawEnemyMarkers(map);else minimap();
  EndMode2D();EndTextureMode();
  auto image=LoadImageFromTexture(miniTarget.texture);ImageFlipVertical(&image);return image;
 };
 float maxError=0;
 int tracked=0,removed=0,landmarks=0,distinct=0;
 for(auto realm:{WorldLocation::Forest,WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge}){
  game=Game{};game.activateField(realm);
  game.player=game.inRidge()?ridge::Arrival:game.inMarsh()?marsh::Arrival:
              game.inVolcano()?VolcanoArrival:game.inDesert()?DesertArrival:ForestArrival;
  if(!miniTarget.id)break;
  Image actual=mapImage();
  passed&=ExportImage(actual,(out/("map-"+std::to_string(int(realm))+".png")).string().c_str());UnloadImage(actual);
  // Put a red dot directly under every waypoint. Isolate the two relevant
  // layers so that a chest, portal or the player's arrow cannot mask it.
  game.enemies.clear();
  for(const auto& site:FieldSites)if(site.realm==realm)
   game.enemies.push_back(game.makeEnemy(1,1,site.position));
  BeginTextureMode(miniTarget);ClearBackground(BLANK);
  BeginMode2D({{0,0},{map.x,map.y},0,1});
  drawEnemyMarkers(map);drawFieldSiteMarkers(map,realm);
  EndMode2D();EndTextureMode();
  Image crowded=LoadImageFromTexture(miniTarget.texture);ImageFlipVertical(&crowded);
  for(const auto& site:FieldSites)if(site.realm==realm){
   auto p=fieldMinimapPoint(map,site.position);
   int yellow=0,red=0;
   for(int y=int(p.y-map.y)-3;y<=int(p.y-map.y)+3;++y)
    for(int x=int(p.x-map.x)-3;x<=int(p.x-map.x)+3;++x){
     const auto c=GetImageColor(crowded,x,y);
     yellow+=c.r>240&&c.g>210&&c.b<185;
     red+=c.r>190&&c.g<100;
    }
   ++landmarks;distinct+=yellow>=22&&red==0;
  }
  UnloadImage(crowded);
  game.enemies.assign(minimap_marker::BatchSize,game.makeEnemy(1,1,{30,30}));
  game.enemies.push_back(game.makeEnemy(900,1,{70,66}));
  auto& trackedEnemy=game.enemies.back();
  for(int i=0;i<=24;i++){
   trackedEnemy.pos={68+.27f*i,65-.16f*i};trackedEnemy.alive=i<24;
   const Vector2 p=fieldMinimapPoint(map,trackedEnemy.pos);
   Image image=mapImage(true);
   if(!image.data){passed=false;break;}
   float cx=0,cy=0,weight=0;
   for(int y=int(p.y-map.y)-3;y<=int(p.y-map.y)+3;++y)
    for(int x=int(p.x-map.x)-3;x<=int(p.x-map.x)+3;++x){
     const auto pixel=GetImageColor(image,x,y);
     if(pixel.r>205&&pixel.g<105&&pixel.b<100){cx+=map.x+x+.5f;cy+=map.y+y+.5f;weight++;}
    }
   UnloadImage(image);
   if(!trackedEnemy.alive)removed+=weight==0;
   else if(weight>=4){
    maxError=std::max(maxError,std::hypot(cx/weight-p.x,cy/weight-p.y));
    tracked++;
   }
  }
 }
 // Check a real chase as well. Isolate the layer so the player arrow
 // cannot obscure the red dot as the enemy approaches melee range.
 if(miniTarget.id){
  game=Game{};game.props.clear();game.enemies.clear();game.player={17.4f,12.6f};
  const V start{15,15};
  game.enemies.push_back(game.makeEnemy(1,1,start));
  int samples=0;float error=0;
  for(int n=0;n<36;n++){
   game.update(1.f/60,{},false);
   const auto position=game.enemies.front().pos;
   const auto p=fieldMinimapPoint(map,position);
   Image frame=mapImage(true);
   if(!frame.data)break;
   float x=0,y=0,total=0;
   for(int row=0;row<frame.height;row++)for(int col=0;col<frame.width;col++){
    const auto pixel=GetImageColor(frame,col,row);
    const float weight=std::max(0,int(pixel.r)-51);
    x+=(col+.5f)*weight;y+=(row+.5f)*weight;total+=weight;
   }
   UnloadImage(frame);
   if(total>0){
    ++samples;
    error=std::max(error,std::hypot(x/total+map.x-p.x,y/total+map.y-p.y));
   }
  }
  const float distanceMoved=distance(start,game.enemies.front().pos);
  log<<"Chase samples "<<samples<<" travel "<<distanceMoved<<" max error "<<error<<" px"<<std::endl;
  check(samples==36&&distanceMoved>.5f&&error<.4f,"red dot follows the current AI step during a chase");
  UnloadRenderTexture(miniTarget);
 }
 log<<"Tracked "<<tracked<<"/120. Max red centre error "<<maxError<<" px. Removed "<<removed<<"/5"<<std::endl;
 log<<"Visible locations above enemies "<<distinct<<"/"<<landmarks<<std::endl;
 check(distinct==landmarks&&distinct>0,"yellow landmark cores cover coincident red dots in all five realms");
 check(tracked==120&&maxError<.7f&&removed==5,"living enemies move with the scene and leave no stale dots");
 check(fountain_liquid::ready(),"refraction shader and liquid pigments loaded");
 for(auto realm:{WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp}){
  game=Game{};game.activateField(realm);game.enemies.clear();
  for(int i=0;i<FountainCount;i++){
   const std::string key="source-"+std::to_string(int(realm))+"-"+std::to_string(i);
   const V pos=game.fountains()[i];
   game.player=pos+V{1.45f,-1.45f};game.hp=17;game.mana=3;
   game.messageTime=0;mouse={0,0};nearbyPage=0;
   game.time=.23f;renderScene();
   const Vector2 base=fountain_art::anchor(i);
   const auto capture=[&](const char* state){
    Image im=LoadImageFromTexture(canvas.texture);if(!im.data){passed=false;return;}
    ImageFlipVertical(&im);
    ImageCrop(&im,{std::round(base.x)-136,std::round(base.y)-142,272,216});
    passed&=ExportImage(im,(out/(key+state+".png")).string().c_str());UnloadImage(im);
   };
   capture("-full");
   game.time+=.21f;renderScene();capture("-moving");
   const auto seat=fountain_art::support(i);
   log<<key<<" drop "<<seat.drop<<" grade "<<seat.grade<<std::endl;
   bool grounded=true;
   for(int n=0;n<12;n++){
    float a=PI*n/6,x=fountain_art::RadiusX*std::cos(a),y=fountain_art::RadiusY*std::sin(a);
    float h=terrain_surface::supportHeight(realm,pos+V{(x+2*y)/80,(2*y-x)/80});
    grounded&=base.y+1.f>=screenFlat(pos).y-h;
   }
   check(grounded,"whole stone foot contacts the terrain");
   mouse={base.x,base.y-17};
   const auto hit=pickWorld(mouse);
   check(hit.kind==HoverKind::Fountain&&hit.index==i,"visible bowl matches target");
   const bool used=i?rightClickWorldOrInventory():clickWorldOrInventory();
   check(used&&game.fountainSpent(i)&&game.fountainDraining(i)>0&&
        (i?game.hp==game.maxHp():game.mana==game.maxMana()),"click restores stat and starts draining");
   mouse={0,0};
   for(int tick=0;tick<2;tick++){
    for(int n=0;n<32;n++)game.update(FountainDrainDuration/60,{},false);
    renderScene();capture(tick==0?"-drain":"-dry");
    const auto now=fountain_art::anchor(i);
    check(std::abs(now.y-base.y)<.1f&&std::abs(now.x-base.x)<.1f&&
       ((game.fountainDraining(i)>0)==(tick==0)),"foundation stays registered as water drains");
   }
  }
 }
 // A normal run only checks the six full, draining and empty bowls above.
 // A film run captures both materials in the real world, with fixed time
 // steps and a nonzero starting phase so a reset on use is visible.
 if(const char* film=std::getenv("EMBERFALL_SPRING_REVIEW")){
  const auto complete=reinterpret_cast<void(*)()>(glfwGetProcAddress("glFinish"));
  if(!complete)return false;
  std::vector<double> times;
  for(int id=0;id<2;id++){
   game=Game{};game.activateField(WorldLocation::Desert);game.enemies.clear();
   const fs::path dir=fs::path(film)/(id?"blood":"water");
   fs::create_directories(dir);
   game.player=game.fountains()[id]+V{1.45f,-1.45f};
   game.mana=3;game.hp=17;game.messageTime=0;mouse={0,0};
   for(int f=-10;f<258;f++){
    if(f==180)check(game.useFountain(id),"drain from a moving frame");
    if(f>180)game.update(1.f/60,{},false);
    game.time=(f+14)/60.f;
    const auto start=GetTime();renderScene();complete();
    if(f<0)continue;
    times.push_back((GetTime()-start)*1000);
    Image im=LoadImageFromTexture(canvas.texture);if(!im.data)return false;
    const auto p=fountain_art::anchor(id);
    const int left=int(std::round(p.x))-76,top=int(std::round(p.y))-118;
    ImageCrop(&im,{float(left),float(im.height-top-166),152,166});
    ImageFlipVertical(&im);
    passed&=ExportImage(im,(dir/TextFormat("%03d.png",f)).string().c_str());UnloadImage(im);
   }
   check(game.fountainSpent(id)&&game.fountainDraining(id)==0,"end of spring capture is dry");
  }
  std::sort(times.begin(),times.end());
  log<<"Spring frame completion ms at "<<canvas.texture.width<<"x"<<canvas.texture.height
     <<" p50 "<<times[times.size()/2]<<" p95 "<<times[times.size()*95/100]<<" worst "<<times.back()<<std::endl;
 }
 game=Game{};mouse={0,0};
 check(developerStart(game,developerDestination("volcano-boss"),true),"caldera destination");
 game.player=VolcanoBossHome+V{-5,1};game.messageTime=0;game.time=2;
 auto* boss=game.findEnemy(VolcanoBossId);
 if(!boss)return false;
 check(volcano_actors::varkhorTorso.id!=0,"directional plates loaded");
 std::array<bool,160> views{};
 auto finish=reinterpret_cast<void(*)()>(glfwGetProcAddress("glFinish"));
 check(finish!=nullptr,"GPU fence for completed frame times");
 float largest=0,socketError=0,maxTravel=0;std::vector<double> elapsed;
 std::array<Vector2,2> previous{};
 constexpr int frames=160;
 auto path=[](int n){
  const float a=2*AnimationPi*float(n)/frames;
  // Five complete strides. One full turn wraps back to the same contact.
  const float stride=VolcanoStrides[VolcanoBossType-VolcanoFirstType];
  const float chordPixels=5.f*stride/frames;
  const float radius=chordPixels/(2.f*std::sin(AnimationPi/frames)*80.f);
  const float x=-std::cos(a)*radius,y=std::sin(a)*radius*2*ActorGroundSquash;
  return VolcanoBossHome+V{x+y,y-x};
 };
 for(int i=-64;i<frames;i++){
  const auto next=path(i);
  if(!(distance(next,VolcanoBossHome)<1.f)){
   check(false,"preview orbit stays on the boss platform");return false;
  }
  const float prev=boss->animation.facingAngle;
  Game::advanceVolcanoAnimation(*boss,next-path(i-1),1.f/60,true);
  boss->pos=next;game.time+=1.f/60;
  const auto d=actorFacing(boss->animation.facingAngle);
  if(i>=0){
   const auto before=actorFacing(prev);
   largest=std::max(largest,std::abs(std::atan2(d.x*before.y-d.y*before.x,d.x*before.x+d.y*before.y)));
   views[volcano_actors::basalt_walk::frame(d)]=true;
   using namespace volcano_actors;
   const basalt_walk::Step pose(d,boss->animation);
   const auto chest=pose.plate(3,boss->animation);
   for(int arm:{4,5}){
    const auto joint=basalt_walk::socket(d,arm);
    const auto limb=pose.arm(arm,chest,joint,0,-1,{},nullptr);
    const Vector2 anchor{limb.pivot.x+limb.shift.x,limb.pivot.y+limb.shift.y};
    const Vector2 delta{anchor.x-chest.pivot.x-chest.shift.x,anchor.y-chest.pivot.y-chest.shift.y};
    const auto local=varkhor_punch::Arm::rotate(delta,-chest.angle*DEG2RAD);
    socketError=std::max(socketError,std::hypot(local.x/chest.scaleX-joint.x,local.y/chest.scaleY-joint.y));
    auto& last=previous[arm-4];
    if(i)maxTravel=std::max(maxTravel,std::hypot(anchor.x-last.x,anchor.y-last.y));
    last=anchor;
   }
  }
  const double start=GetTime();renderScene();if(finish)finish();
  if(i<0)continue;
  elapsed.push_back(1000*(GetTime()-start));
  Image im=LoadImageFromTexture(canvas.texture);if(!im.data)return false;
  ImageFlipVertical(&im);const auto center=screen(boss->pos);
  const Rectangle crop{std::round(center.x)-132,std::round(center.y)-212,264,248};
  if(crop.x<0||crop.y<0||crop.x+crop.width>im.width||crop.y+crop.height>im.height){
   UnloadImage(im);check(false,"actor crop inside the gameplay canvas");return false;
  }
  ImageCrop(&im,crop);
  passed&=ExportImage(im,(out/"turn"/TextFormat("frame-%03i.png",i)).string().c_str());UnloadImage(im);
 }
 const int seen=int(std::count(views.begin(),views.end(),true));
 log<<"Max shoulder registration error "<<socketError<<", travel "<<maxTravel<<std::endl;
 check(socketError<.001f&&maxTravel<4.f,"both shoulders stay on the rotating breastplate for the full walking cycle");
 log<<"Views "<<seen<<"/160. Largest turn "<<largest*RAD2DEG<<" deg"<<std::endl;
 check(seen>=155&&largest<.05f,"turn follows movement without jumping through a direction");
 std::sort(elapsed.begin(),elapsed.end());
 log<<"Frame completion ms at "<<canvas.texture.width<<"x"<<canvas.texture.height
    <<" p50 "<<elapsed[frames/2]<<" p95 "<<elapsed[frames*95/100]<<" worst "<<elapsed.back()<<std::endl;
 // Inspect the strike from both sides with the live aiming and layered arm.
 for(int direction:{-1,1}){
  const V toHero{1.29f*direction,-1.29f*direction};
  boss->pos=VolcanoBossHome;game.player=boss->pos+toHero;boss->animation={};
  boss->animation.faceAim(toHero.x,toHero.y,true);boss->varkhorPunch={game.player,direction<0?4:5};
  boss->strike=meleeRecovery(boss->type);
  check(std::abs(boss->volcanoAction()-.45f)<.001f,"Varkhor reaches contact during the melee hit");
  shot(direction<0?"strike-left.png":"strike-right.png");
 }
 if(std::getenv("EMBERFALL_CONTACT_REVIEW")){
  const auto capture=[&](const char* clip,int n,V anchor,int w,int h,int up){
   if(n==0)fs::create_directories(out/clip);
   renderScene();
   const auto at=screen(anchor);
   Image im=LoadImageFromTexture(canvas.texture);
   const float top=std::round(at.y)-up,left=std::round(at.x)-w/2;
   if(!im.data||top<0||left<0||top+h>im.height||left+w>im.width){
    if(im.data)UnloadImage(im);
    check(false,"capture stays inside canvas");return;
   }
   ImageCrop(&im,{left,im.height-top-h,float(w),float(h)});ImageFlipVertical(&im);
   passed&=ExportImage(im,(out/clip/TextFormat("%03d.png",n)).string().c_str());UnloadImage(im);
  };
  game=Game{};game.enemies.clear();game.props.clear();game.player={20,20};
  game.equipment[0]=item(Kind::Spear);game.messageTime=0;
  const V east=normalized(V{1,-1});
  game.animation.faceAim(east.x,east.y,true);
  check(game.attack(east),"normal spear attack in scene");
  for(int i=0;i<=SpearFrames;++i){
   if(i)game.update(1.f/60,{},false);
   if(i==SpearImpactFrame)log<<"Spear reach "<<length(game.spearContact(false).ray)<<std::endl;
   capture("spear",i,game.player+east*.74f,244,170,139);
  }
  game=Game{};game.activateField(WorldLocation::Ridge);game.ridgeLight={true,true,true};
  game.enemies.clear();game.messageTime=0;game.player=ridge::Roost+east*1.95f;
  game.enemies.push_back(game.makeEnemy(1220,CopperOwl,ridge::Roost-east*3.1f));
  auto& owl=game.enemies.back();
  owl.owlFrom=owl.pos;owl.owlTarget=ridge::Roost;owl.owlFlight=ridge::Flight::Dive;owl.owlWhistled=true;
  owl.animation.faceAim(east.x,east.y,true);owl.behavior=EnemyBehavior::Chase;
  float lowest=1000;int seenMarks=0;
  for(int i=0;i<66;++i){
   game.update(1.f/60,{},false);
   if(!game.talonGouges.empty()){
    ++seenMarks;
    const auto model=ridge_art::owlDrawing(ridge_art::owlState(owl));
    const float ground=(ridge_art::talonPoint(model,0).y+ridge_art::talonPoint(model,1).y)*.5f;
    lowest=std::min(lowest,model.anchorY-ground);
   }
   capture("talons",i,ridge::Roost,366,336,270);
  }
  log<<"Talon miss depth "<<lowest<<" px, effect frames "<<seenMarks<<std::endl;
  check(lowest>=-2.1f&&lowest<=0&&seenMarks>34&&game.talonGouges.empty(),"missed talons reach ground, rise and leave no lingering debris");
  game=Game{};game.enemies.clear();game.props.clear();game.player={20,20};game.messageTime=0;
  const V landing=game.player;
  for(int side:{-1,1})game.enemies.push_back(game.makeEnemy(30+side,1,landing+east*(side*1.08f)));
  for(auto& actor:game.enemies)actor.windup=.5f;
  game.boulders.push_back({{17,17},landing,{18.8f,18.8f},.3f,.5f,97,70,BoulderDamage,13});
  for(int i=0;i<53;++i){
   game.update(1.f/60,{},false);
   game.effects.clear(); // Keep floating numbers out of the recoil clip.
   capture("shock",i,landing,332,276,174);
   if(i==36)check(game.knockedBack()&&distance(game.enemies[0].pos,game.enemies[1].pos)>3.4f,
                  "hero and both nearby creatures recoil from a single landing");
  }
 }
 game=Game{};refreshDisplayLayout();return passed;
}
