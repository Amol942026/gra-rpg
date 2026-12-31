#pragma once
bool runShadowQA(){
 fs::create_directories("qa-v40");std::ofstream report("qa-v40/shadow-tests.txt");int checks=0,failures=0;
 auto check=[&](bool ok,const char* label){checks++;failures+=!ok;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();};
 Game saved=game;auto oldIntro=intro;auto oldStory=towerStory;bool oldWelcome=welcome;welcome=false;intro={};towerStory={};
 refreshDisplayLayout();world_shadows::init();check(!audioSystem.available,"shadow QA never opens the audio device");
 check(IsShaderValid(world_shadows::maskShader)&&IsShaderValid(world_shadows::softShader),"silhouette and soft-edge shaders are valid");
 // Room for the wide snow refuge, its footing and full light projection.
 constexpr int Width=800,Height=300;
 int speciesUnderTest=-1,headingUnderTest=-1,propUnderTest=-1;
 RenderTexture2D sample=LoadRenderTexture(Width,Height);
 auto begin=[&]{
  actor_art::beginShadowFrame();BeginTextureMode(sample);ClearBackground(BLANK);
  // Billboard projection inverts the winding. Use the same state as prepare().
  BeginShaderMode(world_shadows::maskShader);world_shadows::beginMaskBlend();rlDisableBackfaceCulling();
 };
 auto end=[&]{
  rlDrawRenderBatchActive();rlEnableBackfaceCulling();EndBlendMode();EndShaderMode();EndTextureMode();actor_art::endShadowPreparation();
  Image image=LoadImageFromTexture(sample.texture);ImageFlipVertical(&image);return image;
 };
 // Keep a hard reference for the fully covered texels. The shaded
 // fringe itself has fractional coverage, including near 255.
 Shader hardCore=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
 in vec2 fragTexCoord;
 in vec4 fragColor;
 uniform sampler2D texture0;
 out vec4 finalColor;
 void main(){
  if(texture(texture0,fragTexCoord).a<.86)discard;
  finalColor=vec4(fragColor.a);
 }
 )GLSL");
 check(IsShaderValid(hardCore)&&hardCore.id!=rlGetShaderIdDefault(),"independent opaque shadow reference is ready");
 auto valid=[&](Image im,auto cast){
  begin();BeginShaderMode(hardCore);cast();Image reference=end();
  const auto* pixels=static_cast<const Color*>(im.data);
  const auto* core=static_cast<const Color*>(reference.data);
  int solid=0,clipped=0,inside=0,seams=0,bad=0;
  for(int y=0;y<im.height;y++)for(int x=0;x<im.width;x++){
   const int i=y*im.width+x;
   const auto& c=pixels[i];
   if(c.a>200){solid++;clipped+=x<2||y<2||x>=im.width-2||y>=im.height-2;}
   if(core[i].a>200){inside++;seams+=core[i].a!=255||c.a!=255;}
   bad+=c.r!=c.a||c.g!=c.a||c.b!=c.a;
  }
  if(solid<=65||clipped||!inside||seams||bad)
   report<<"Actor "<<speciesUnderTest<<" direction "<<headingUnderTest<<" prop "<<propUnderTest<<" solid "<<solid
         <<" clipped "<<clipped<<" inside "<<inside<<" seams "<<seams<<" invalid "<<bad<<'\n';
  check(solid>65&&clipped==0,"projected silhouette is present and is not clipped");
  check(inside>0&&seams==0&&bad==0,"every fully covered texel stays opaque and overlapping mesh faces leave no seams");
  UnloadImage(reference);
 };
 {
  // Composite a calibrated edge twice through the actual union blend.
  // A repeated caster must neither darken the fringe nor erase the core.
  std::array<Color,256> gradient{};
  for(int i=0;i<256;i++)gradient[i]={255,255,255,static_cast<unsigned char>(i)};
  Image line{gradient.data(),256,1,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
  auto texture=LoadTextureFromImage(line);
  begin();
  for(int y=0;y<2;y++)for(int pass=0;pass<=y;pass++)DrawTexture(texture,16,12+y,WHITE);
  Image test=end();UnloadTexture(texture);
  bool coverage=true,identical=true;
  int peak=0,previous=0;
  for(int i=0;i<256;++i){
   const auto a=GetImageColor(test,i+16,12),b=GetImageColor(test,i+16,13);
   const int expected=int(std::lround(255*enemy_death::window(i/255.f,.38f,.86f)));
   coverage&=a.a>=previous&&std::abs(a.a-expected)<=1;
   identical&=a.a==b.a&&b.r==b.a&&b.g==b.a&&b.b==b.a;
   peak=std::max(peak,a.a-previous);previous=a.a;
  }
  check(coverage&&peak<=4,"a one-unit change of sampled alpha cannot toggle an entire shadow texel");
  check(identical,"a repeated caster preserves the coverage at every point of the penumbra");
  UnloadImage(test);
 }
 // Camera-hidden faces must still cast: check a box against an analytic ground projection.
 begin();actor_art::Rig box(100,90,1,Direction::E);box.box({0,0,45},{18,14,20},WHITE);box.drawShadow();Image prism=end();
 Color* pix=LoadImageColors(prism);auto expected=box.groundProject({0,0,45});
 check(pix[int(expected.y)*Width+int(expected.x)].a==255,"a physical box covers its analytically projected centre");UnloadImageColors(pix);UnloadImage(prism);
 check(world_shadows::footprintReady(),"soft marsh footprint shader and its inputs are available");
 for(int species:{MarshLeech,MarshLight}){
  Enemy enemy{500,species,{0,0},{0,0},100,100};
  enemy.animation.moving=enemy.animation.motionInitialized=true;
  enemy.animation.moveBlend=1.f;
  enemy.animation.phase=.43f;
  enemy.animation.direction=Direction::NW;
  float minMass=1e9f,maxMass=0.f,firstX=0.f,firstY=0.f,error=0.f;
  for(int i=0;i<=16;i++){
   const float x=i*.125f,y=i*.09f;
   begin();BeginMode2D({{0,0},{0,0},0,.5f});
   world_shadows::marshActorShadow(enemy,{170+x,116+y});
   EndMode2D();Image image=end();
   const auto* alpha=static_cast<const Color*>(image.data);
   float mass=0.f,cx=0.f,cy=0.f;
   for(int row=30;row<90;row++)for(int col=35;col<135;col++){
    const float a=alpha[row*Width+col].a;
    mass+=a;cx+=a*col;cy+=a*row;
   }
   UnloadImage(image);
   cx/=std::max(1.f,mass);cy/=std::max(1.f,mass);
   if(i==0){firstX=cx;firstY=cy;}
   error=std::max(error,std::hypot(cx-firstX-.5f*x,cy-firstY-.5f*y));
   minMass=std::min(minMass,mass);maxMass=std::max(maxMass,mass);
  }
  report<<"Soft marsh footprint "<<species<<": area drift="<<(maxMass-minMass)/std::max(1.f,maxMass)
        <<", peak centroid error="<<error<<'\n';
  check(minMass>500.f&&minMass>.972f*maxMass&&error<.1f,
        species==MarshLeech?"leech soft shadow stays stable across subpixel movement":
        "reed wisp soft shadow stays stable across subpixel movement");
 }
 {
  using namespace marsh_art;
  Enemy frog{501,PeatToad,{0,0},{0,0},0,100};
  frog.alive=false;
  frog.deathMotion.facingInitialized=true;
  constexpr Vector2 base{170.f,116.f};
  const float scale=actorScale(0);
  int bellyAlpha=255,pawAlpha=255;
  bool onBody=true;
  for(int heading=0;heading<16;heading++)for(int side:{-1,1}){
   const float yaw=heading*PI/8.f;
   frog.deathMotion.facingAngle=std::atan2(std::sin(yaw)*ActorGroundSquash,std::cos(yaw));
   frog.deathDirection={float(side),0.f};
   const auto pose=actorFrame(frog,fallPhase(frog));
   const auto& mesh=surface(pose);
   onBody&=std::abs(mesh.toadBelly.y-toad::RestingBellyY)<.01f&&hitBody(pose,mesh,mesh.toadBelly);
   begin();BeginMode2D({{0,0},{0,0},0,.5f});
   world_shadows::marshActorShadow(frog,base);
   EndMode2D();Image image=end();
   const auto alphaAt=[&](Vector2 p){
    const int x=int((base.x+p.x*scale)*.5f),y=int((base.y+p.y*scale)*.5f);
    return int(static_cast<const Color*>(image.data)[y*Width+x].a);
   };
   bellyAlpha=std::min(bellyAlpha,alphaAt({mesh.toadBelly.x,mesh.toadBelly.y+3.f}));
   for(const auto& legs:{toad::legs(pose,mesh),toad::frontLegs(pose,mesh)})
    for(const auto& leg:legs)pawAlpha=std::min(pawAlpha,alphaAt(leg.sole));
   UnloadImage(image);
  }
  report<<"Toad minimum contact mask below belly / at paw: "<<bellyAlpha<<" / "<<pawAlpha<<" of 255\n";
  check(onBody&&bellyAlpha>=160&&pawAlpha>=160,
        "settled toad's shadow meets the painted belly and all four paw pads in both falls and every tested facing");
 }
 {
  using namespace marsh_art;
  const auto of=[](int b,float residual,float phase){
   return world_shadows::wispShadowFootprint({MarshLight-PeatToad,b,clips::Walk,0,residual,phase,phase,1.f});
  };
  const auto a=of(127,.4999f,.99999f),b=of(0,-.4999f,.00001f);
  bool seam=true;
  for(int i=0;i<3;i++)seam&=std::hypot(a[i].x-b[i].x,a[i].y-b[i].y)<.01f;
  check(seam,"reed wisp projected shadow crosses the facing and motion seams continuously");
 }
 {
  using marsh_art::clips::Foot;
  const std::array<Foot,2> before{{{-.16f,-10.f,8.f},{.16f,10.f,8.f}}},
                           together{{{0.f,-10.f,8.f},{0.f,10.f,8.f}}},
                           after{{{-.16f,10.f,8.f},{.16f,-10.f,8.f}}};
  bool stable=true;
  for(float x:{-42.f,-22.f,0.f,22.f,42.f}){
   const float at=world_shadows::keeperShadowGround(x,together);
   stable&=std::abs(at)<.001f&&
           std::abs(world_shadows::keeperShadowGround(x,before)-world_shadows::keeperShadowGround(x,after))<.001f;
  }
  check(stable,"keeper shadow ground height remains continuous when its projected feet cross");
 }
 for(int species=0;species<=EnemyTypeCount;species++)for(int d=0;d<8;d++){
  speciesUnderTest=species;headingUnderTest=d;
  AnimationState state;state.direction=Direction(d);state.moving=true;state.phase=.17f;
  auto cast=[&]{
   auto draw=[&]{actor_art::draw(species,135,85,1,state,0,species==0,species==0);};
   // The ridge uses projected sprite meshes, like the marsh. Submitting
   // these meshes upright would put their heads above the test buffer.
   const int type=species-1;
   if(regionalEnemy(type)||marshEnemy(type)||ridgeResident(type)||type==CopperOwl)
    world_shadows::billboard(85,draw);
   else draw();
  };
  begin();shadow_geometry::beginBatch(world_shadows::maskShader);cast();shadow_geometry::flushBatch();Image im=end();valid(im,cast);
  actor_art::shadowCull=false;begin();cast();Image full=end();actor_art::shadowCull=true;
  Color* a=LoadImageColors(im),*b=LoadImageColors(full);int difference=0;
  for(int i=0;i<im.width*im.height;i++)difference+=(a[i].a>200)!=(b[i].a>200);
  check(difference<=5,"GPU batch and optimized light-facing geometry retain the complete physical shadow silhouette");
  UnloadImageColors(a);UnloadImageColors(b);UnloadImage(full);UnloadImage(im);
 }actor_art::finishShadowFrame();
 // A turn may draw a translucent copy of a toe or gauntlet above the
 // torso. The shadow must cover the same plates without those extra passes.
 {
  bool once=true,match=true,sawLayer=false;
  for(int n=0;n<128;n++)for(int clip=0;clip<3;clip++){
   AnimationState state;
   state.facingInitialized=state.moving=true;
   state.facingAngle=n*(2.f*PI/128);
   state.phase=(n%32)/32.f;
   const float hit=clip==1?state.phase:-1.f,cast=clip==2?state.phase:-1.f;
   const auto coat=volcano_actors::basalt::pose(state,hit,cast,nullptr,{},1);
   const auto mask=volcano_actors::basalt::pose(state,hit,cast,nullptr,{},1,true);
   sawLayer|=coat.count>mask.count;
   std::array<int,18> ids{};
   for(int i=0;i<mask.count;i++){
    const auto& t=mask.tiles[i];
    once&=++ids[t.id]==1&&t.alpha==1;
   }
   for(int i=0;i<coat.count;i++){
    const auto& t=coat.tiles[i];
    const auto same=[&](const auto& m){
     return m.id==t.id&&m.center.x==t.center.x&&m.center.y==t.center.y&&
            m.turn==t.turn&&m.w==t.w&&m.h==t.h&&m.mirror==t.mirror;
    };
    match&=std::any_of(mask.tiles.begin(),mask.tiles.begin()+mask.count,same);
   }
  }
  check(once&&sawLayer,"Varkhor casts each plate only once, including intermediate toe and arm depths");
  check(match,"Varkhor's shadow and picking geometry follow his painted plates in walks, punches and eruptions");
 }
 // Real attack and movement poses must alter the shadow, not only its position.
 auto actorImage=[&](Kind weapon,float phase,float strike,float roll,float charge){
  AnimationState state;state.direction=Direction::SE;state.moving=true;state.phase=phase;state.runBlend=1;
  begin();actor_art::draw(0,135,85,1,state,strike>=0?std::sin(strike*PI):0,true,true,weapon,false,BLANK,nullptr,roll,strike,charge,20);return end();
 };
 Image idle=actorImage(Kind::Sword,0,-1,-1,-1);
 auto differs=[&](Image a,Image b){Color* p=LoadImageColors(a),*q=LoadImageColors(b);int n=0;for(int i=0;i<a.width*a.height;i++)n+=(p[i].a>200)!=(q[i].a>200);UnloadImageColors(p);UnloadImageColors(q);return n;};
 for(auto mode:std::array<std::array<float,3>,3>{{{.25f,-1,-1},{.12f,.45f,-1},{.15f,-1,.34f}}}){
  Image frame=actorImage(Kind::Sword,mode[0],mode[1],mode[2],-1);check(differs(idle,frame)>35,"run, sword swing and roll change the projected physical silhouette");UnloadImage(frame);
 }
 Image bow=actorImage(Kind::Bow,.17f,-1,-1,.9f);check(differs(idle,bow)>70,"bow and quiver are included in the shadow");UnloadImage(bow);UnloadImage(idle);actor_art::finishShadowFrame();
 game=Game(47);game.props.clear();game.enemies.clear();game.forage.clear();game.ground.clear();game.player={25,25};
 for(int type=0;type<PropTypeCount;type++){
  speciesUnderTest=headingUnderTest=-1;propUnderTest=type;
  Prop prop{toWorld({type==RidgeRefuge?280.f:propArtScale(type)>1?185.f:120.f,85}),type,1};
  const auto cast=[&]{world_shadows::prop(prop);};
  begin();cast();Image im=end();valid(im,cast);
  Image source{};
  if(type==13&&volcano_art::gateFrame().id)source=LoadImageFromTexture(volcano_art::gateFrame());
  else if(volcanoSceneryProp(type)){
   source=LoadImageFromTexture(volcano_art::propTexture(prop));
   ImageCrop(&source,volcano_art::source(prop));
  }else{
   source=LoadImageFromTexture(propArt[type].texture);ImageFlipVertical(&source);
  }
  Color* art=LoadImageColors(source),*shadow=LoadImageColors(im);int compared=0,matched=0;
  const float size=propArtSize(prop);
  for(int y=4;y<source.height-4;y+=11)for(int x=4;x<source.width-4;x+=11)if(art[y*source.width+x].a>240){
   float sy=(y+.5f)*230/source.height,sx=(x+.5f)*180/source.width;
   Vector2 base=screen(prop.pos);float bend=tree_wind::moves(type)?treeShift(prop,sy,game.time):0;
   const float foot=propFootRow(type);
   Vector2 q=world_shadows::projected({base.x+(sx-90+bend)*size,base.y+(sy-foot)*size},base.y);
   const int support=ridge_art::supportIndex(type);
   if(support>=0||(type>=MarshPropStart&&type<RidgePropStart)){
    const auto& profile=support>=0?ridge_art::supports[support]:marsh_footprints::profiles[type-MarshPropStart];
    auto point=marsh_footprints::castPoint(profile,sx,sy);
    q={base.x+(point.x-90)*size,base.y+(point.y-foot)*size};
   }
   if(type==ForestDecorationStart){
    auto point=marsh_footprints::castPoint(caldera_tree_fit::logProfile,sx,sy);
    q={base.x+(point.x-90)*size,base.y+(point.y-foot)*size};
   }else if(support<0&&caldera_tree_fit::supports(type))q=caldera_tree_fit::mount(prop,base).castPoint(sx,sy);
   bool found=false;
   if(q.x<2||q.x>=Width-2||q.y<2||q.y>=Height-2)continue;
   for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++)found|=shadow[(int(q.y)+dy)*Width+int(q.x)+dx].a>150;
   compared++;matched+=found;
  }
  if(compared<=8||matched<compared*.98f)report<<"Prop "<<type<<" matched "<<matched<<" of "<<compared<<'\n';
  check(compared>8&&matched>=compared*.98f,"object shadow follows the actual alpha silhouette and matching wind deformation");
  UnloadImageColors(art);UnloadImageColors(shadow);UnloadImage(source);UnloadImage(im);
 }
 {
  Image contact=LoadImageFromTexture(marsh_art::contacts);
  for(int id=0;id<int(std::size(marsh_footprints::profiles));id++){
   const auto& profile=marsh_footprints::profiles[id];bool meets=contact.data!=nullptr;
   for(int i=0;i<profile.count&&meets;i++){
    const auto& foot=profile.feet[i];const auto q=marsh_footprints::castPoint(profile,foot.x,foot.y);
    const int x=int((id%marsh_art::ContactColumns*marsh_art::ContactWidth+foot.x-marsh_art::ContactLeft)*marsh_art::ContactDensity);
    const int y=int((id/marsh_art::ContactColumns*marsh_art::ContactHeight+foot.y-marsh_art::ContactTop)*marsh_art::ContactDensity);
    meets=q.x==foot.x&&q.y==foot.y&&GetImageColor(contact,x,y).a>=170;
   }
   check(meets,"marsh contact and cast shadow meet at every painted bearing point");
  }
  if(contact.data)UnloadImage(contact);
 }
 for(int frame=0;frame<treasure_art::States;frame++){
  const int id=frame?marsh_footprints::OpenChest:marsh_footprints::ClosedChest;
  constexpr Vector2 base{170,130};
  const auto cast=[&]{world_shadows::marshSprite(id,treasure_art::atlas,{float(frame*256),768,256,256},
                            {-38,25,256,256},base,treasure_art::Scale);};
  begin();cast();Image im=end();valid(im,cast);
  bool touches=true;const auto& p=marsh_footprints::profiles[id];
  for(int i=0;i<p.count;i++){
   const int x=int(base.x+(p.feet[i].x-90)*treasure_art::Scale);
   const int y=int(base.y+(p.feet[i].y-208)*treasure_art::Scale);
   bool ink=false;
   for(int dy=-3;dy<=2;dy++)for(int dx=-2;dx<=2;dx++)ink|=GetImageColor(im,x+dx,y+dy).a>200;
   touches&=ink;
  }
  check(touches,"real marsh chest shadow meets its base in the closed, open and emptied frames");
  UnloadImage(im);
 }
 if(hardCore.id&&hardCore.id!=rlGetShaderIdDefault())UnloadShader(hardCore);
 Prop windTree{toWorld({120,85}),4,1};game.time=0;begin();world_shadows::prop(windTree);Image first=end();
 game.time=2.5f;begin();world_shadows::prop(windTree);Image second=end();
 check(differs(first,second)>35,"tree shadow sways with its canopy on the same wind field");UnloadImage(first);UnloadImage(second);
 for(const auto& sample:{std::pair{4,45.f},std::pair{2,150.f},std::pair{ForestDecorationStart+1,157.f},
                         std::pair{12,45.f},std::pair{DesertDecorationStart+2,154.f}}){
  Prop plant{{22.5f,19.25f},sample.first,1};
  float lo=0,hi=0;
  for(int frame=0;frame<=60;frame++){
   const float time=frame*.12f,shift=treeShift(plant,sample.second,time);
   lo=std::min(lo,shift);hi=std::max(hi,shift);
  }
  check(tree_wind::moves(plant.type)&&hi-lo>4&&treeShift(plant,208,2)==0,
        "trees and low plants have readable sway and a fixed root");
 }
 check(!tree_wind::moves(1)&&!tree_wind::moves(3)&&!tree_wind::moves(VolcanoDecorationStart+1),
       "wind leaves rocks, ruins and charred trunks fixed");
 Arrow flying{};flying.pos=toWorld({135,85});flying.velocity={6,0};
 begin();world_shadows::arrow(flying);Image arrowShadow=end();
 Color* arrowPixels=LoadImageColors(arrowShadow);
 // The projected shaft is narrower than one pixel. At fractional display
 // scales screen(toWorld(p)) also snaps to a different sampling phase.
 // Check coverage along the projected axis, including both ends.
 const Vector2 anchor=screen(flying.pos);
 const auto impact=shadow_math::ground(anchor.x,anchor.y,flying.heightAt());
 const float flightLength=std::hypot(40.f,20.f);
 const float span=hero_quiver::ArrowLength*flightLength/std::hypot(40.f,20.f/ActorGroundSquash);
 int headPixels=0,tailPixels=0,shaftPixels=0,strayPixels=0;
 unsigned shaftBands=0;
 for(int y=0;y<Height;y++)for(int x=0;x<Width;x++)if(arrowPixels[y*Width+x].a>200){
  const float dx=impact.x-(x+.5f),dy=impact.y-(y+.5f);
  const float back=(40*dx+20*dy)/flightLength,side=std::abs(20*dx-40*dy)/flightLength;
  if(back<-.5f||back>span+1||side>2.5f)strayPixels++;
  else if(back<4)headPixels++;
  else if(back>span-7)tailPixels++;
  else if(side<.65f){shaftPixels++;shaftBands|=1u<<(back<10?0:back<16?1:2);}
 }
 report<<"Arrow shadow at "<<anchor.x<<","<<anchor.y<<" head/shaft/tail/outside "
       <<headPixels<<"/"<<shaftPixels<<"/"<<tailPixels<<"/"<<strayPixels<<'\n';
 check(headPixels>0&&tailPixels>2&&shaftPixels>=6&&shaftBands==7&&strayPixels==0,
       "flying arrow casts its shaft, head and feathers from its physical height");
 UnloadImageColors(arrowPixels);UnloadImage(arrowShadow);
 // Static mesh shadows are already prepared; no mesh work is needed in combat.
 for(int type=0;type<tower_furniture::ObjectCount;type++){
  check(tower_furniture::groundShadows[type].art.id!=0,"each physical tower furnishing has a baked geometry shadow");
 }
 for(int direction:{1,-1})check(tower_stairs::groundShadows[tower_stairs::index(direction)].art.id!=0,"both stairs have geometry shadows for masonry above the floor");
 for(int type=0;type<LegacyEnemyTypeCount;type++)for(int d=0;d<8;d++)check(fallen_art::sprites[type][d].ground.art.id!=0,"each legacy fallen body has a cached physical shadow in all eight directions");
 // Test the real frame order, masks and reuse at different display scales.
 for(bool desert:{false,true}){
  game=Game(49);if(desert)game.activateField(WorldLocation::Desert);game.messageTime=0;game.hp=game.maxHp();
  world_shadows::prepare();check(world_shadows::ready&&world_shadows::visibleCasters>2,"a real forest or desert frame prepares visible shadow casters");
  check(world_shadows::preparedActors>0,"animated meshes are prepared once for both shadow and body passes");
  size_t count=actor_art::frameRigs.size();Vector2 p=screen(game.player);
  BeginTextureMode(sample);ClearBackground(BLANK);hero(p.x,p.y,1);EndTextureMode();
  check(actor_art::frameRigs.size()==count,"drawing the body reuses the existing mesh without preparing a second copy");actor_art::finishShadowFrame();
  prepareCanvas(1);renderScene();saveTexture(canvas,desert?"qa-v40/desert-shadows.png":"qa-v40/forest-shadows.png");
 }
 game.enterMageTower();game.dawnQuest=DawnQuest::AtTower;game.messageTime=0;
 for(int floor=0;floor<TowerFloorCount;floor++){
  game.towerFloor=floor;game.player=TowerCenter;prepareCanvas(1);renderScene();
  check(world_shadows::ready&&world_shadows::visibleCasters>4,"all five tower floors include furniture, stairs and player shadows");
  saveTexture(canvas,TextFormat("qa-v40/tower-%d-shadows.png",floor+1));
 }
 // A shadow must not continue into the void outside the tower's floor.
 world_shadows::prepare();BeginTextureMode(world_shadows::mask);ClearBackground(WHITE);EndTextureMode();world_shadows::soften();
 RenderTexture2D receiverTest=LoadRenderTexture(WorldW,H);BeginTextureMode(receiverTest);ClearBackground(BLANK);world_shadows::draw();EndTextureMode();
 Image receiver=LoadImageFromTexture(receiverTest.texture);ImageFlipVertical(&receiver);Color* receiverPixels=LoadImageColors(receiver);
 Vector2 c=screen(TowerCenter);int outside=std::min(WorldW-1,int(c.x+TowerRadius*56.5685f+25));
 check(receiverPixels[int(c.y)*WorldW+outside].a==0,"tower shadow cannot fall on empty space outside the floor");
 check(receiverPixels[int(c.y)*WorldW+int(c.x)].a>30&&receiverPixels[int(c.y)*WorldW+int(c.x)].a<100,"overlapping silhouettes are composed once with restrained opacity");
 UnloadImageColors(receiverPixels);UnloadImage(receiver);
 BeginTextureMode(receiverTest);ClearBackground(WHITE);world_shadows::draw();EndTextureMode();
 receiver=LoadImageFromTexture(receiverTest.texture);ImageFlipVertical(&receiver);receiverPixels=LoadImageColors(receiver);
 Color floorPixel=receiverPixels[int(c.y)*WorldW+int(c.x)];
 check(floorPixel.a==255&&floorPixel.r>170&&floorPixel.r<200,"shadow darkens an opaque receiver without changing its opacity");
 UnloadImageColors(receiverPixels);UnloadImage(receiver);UnloadRenderTexture(receiverTest);actor_art::finishShadowFrame();
 startIntro();intro.phase=IntroPhase::Dialogue;intro.time=1;prepareCanvas(1);renderScene();
 check(world_shadows::chamberFrame&&world_shadows::preparedActors==1,"story chamber renders the hero, mentor and pillars through the same shadow pass");
 saveTexture(canvas,"qa-v40/intro-shadows.png");
 intro.phase=IntroPhase::Charging;intro.age=IntroSequence::ChargeTime*.5f;world_shadows::prepare(true);
 Vector2 foot=actor_art::frameRigs.front().second.groundProject({0,0,0});
 check(std::abs(foot.x-(510+shadow_math::LightX*12))<.01f&&std::abs(foot.y-(532+shadow_math::LightY*12))<.01f,"levitating hero keeps the shadow on the floor while its physical height changes");
 actor_art::finishShadowFrame();
 game=saved;intro=oldIntro;towerStory=oldStory;welcome=oldWelcome;actor_art::finishShadowFrame();UnloadRenderTexture(sample);
 report<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';return failures==0;
}
