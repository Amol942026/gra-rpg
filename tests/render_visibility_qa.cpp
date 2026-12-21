// Run from dist/qa-local with a private copy of the game assets.
// Arguments: --no-audio --background-test <new report directory> [--timings]
// Readback is confined to the image checks. Timings wait once for a complete
// game image and exclude both the swap interval and disk I/O.
#define main emberfallGameMain
#include "../src/main.cpp"
#undef main
#include <iostream>

// Independent reference for the startup optimization. Compare the uploaded
// textures, not just the intermediate CPU buffers. Atlas borders never join.
static bool checkOutlines(){
 size_t pixels=0,errors=0;
 int textures=0;
 auto check=[&](Texture2D texture,const auto& alpha,int w,int h,int radius,int seed,int inner,
                int inset=0,int extra=0,int ink=255){
  if(!texture.id||w<=0||h<=0||texture.width%w||texture.height%h||
     alpha.size()!=size_t(texture.width*texture.height)){++errors;return;}
  Image captured=LoadImageFromTexture(texture);
  if(!captured.data){++errors;return;}
  Color* actual=LoadImageColors(captured);
  if(!actual){UnloadImage(captured);++errors;return;}
  const size_t before=errors;
  for(int row=0;row<texture.height;row+=h)for(int col=0;col<texture.width;col+=w){
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    const int n=(row+y)*texture.width+col+x;
    bool edge=false;
    if(x>=inset&&y>=inset&&x<w-inset&&y<h-inset&&alpha[n]<inner)
     for(int dy=-radius;dy<=radius&&!edge;dy++)for(int dx=-radius;dx<=radius;dx++){
      if(dx*dx+dy*dy<=radius*radius+extra&&x+dx>=0&&x+dx<w&&y+dy>=0&&y+dy<h&&
         alpha[n+dy*texture.width+dx]>=seed){edge=true;break;}
     }
    if(actual[n].a!=(edge?ink:0)||(edge&&(actual[n].r!=255||actual[n].g!=255||actual[n].b!=255)))++errors;
   }
  }
  if(before!=errors)std::cerr<<"Rim texture "<<texture.id<<" ("<<w<<'x'<<h<<") mismatches "<<errors-before<<'\n';
  pixels+=alpha.size();++textures;
  UnloadImageColors(actual);UnloadImage(captured);
 };
 for(int i=0;i<PropTypeCount;++i){
  const Texture2D edge=propOutlines[i];
  check(edge,propMasks[i],edge.width,edge.height,int(3*edge.width/(180*propArtScale(i))),1,1,0,1);
 }
 for(const auto& part:tower_furniture::sprites)check(part.outline,part.mask,part.w,part.h,4,1,1,4);
 for(int i=0;i<2;++i)check(tower_stairs::outlines[i],tower_stairs::masks[i],tower_stairs::ArtWidth,tower_stairs::ArtHeight,4,1,1,4);
 check(treasure_art::outline,treasure_art::alpha,treasure_art::Cell,treasure_art::Cell,5,97,97);
 check(treasure_art::hingeOutline,treasure_art::hingeAlpha,treasure_art::Tile,treasure_art::Tile,2,97,97);
 check(shrine_art::outline,shrine_art::alpha,shrine_art::Cell,shrine_art::Height,4,97,97);
 auto bodies=[&](const auto& sprites){
  for(const auto& family:sprites)for(const auto& sprite:family){
   Image image=LoadImageFromTexture(sprite.body);
   if(!image.data){++errors;continue;}
   ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
   std::vector<unsigned char> alpha(image.width*image.height);
   for(size_t n=0;n<alpha.size();++n)alpha[n]=static_cast<const Color*>(image.data)[n].a;
   check(sprite.edge,alpha,image.width,image.height,3,160,128,0,0,220);
   UnloadImage(image);
  }
 };
 bodies(fallen_art::sprites);bodies(fallen_art::otherFlank);
 std::cout<<"Rims: textures="<<textures<<" pixels="<<pixels<<" errors="<<errors<<'\n'<<std::flush;
 return errors==0;
}

// Sample the shipped bell atlas through the in-game shader. Row changes
// are sensitive to driver rounding when the column count is not a power of two.
static bool checkBellAtlas(){
 using namespace marsh_art;
 const auto layout=bellLayout();
 const auto atlas=bellPaint.texture;
 const int frames=layout.facings*layout.openings;
 if(!ready()||!atlas.id||!layout.columns||!frames||!bodyInk.id)return false;
 const auto target=LoadRenderTexture(atlas.width,atlas.height);
 Image transparent=GenImageColor(1,1,BLANK);
 const auto blank=LoadTextureFromImage(transparent);
 UnloadImage(transparent);
 if(!target.id||!blank.id){if(target.id)UnloadRenderTexture(target);if(blank.id)UnloadTexture(blank);return false;}
 const ActorFrame pose{3,32,clips::Walk,0,0,0,0,0};
 BeginTextureMode(target);ClearBackground(BLANK);
 native_world::beginSourceOver();
 for(int i=0;i<frames;++i){
  const float x=float(i%layout.columns*BellTileW),y=float(i/layout.columns*BellTileH);
  const float heading=float(i/layout.openings)/layout.facings;
  const float lift=float(i%layout.openings)/std::max(1,layout.openings-1);
  beginInk(pose,0,{x+36,y+12,0,1},{heading,.5f,lift},{-10000,-10000,-10000,1});
  DrawTexturePro(blank,{0,0,1,1},{x,y,BellTileW,BellTileH},{},0,WHITE);
  EndShaderMode();
 }
 EndBlendMode();EndTextureMode();
 Image captured=LoadImageFromTexture(target.texture),paint=LoadImageFromTexture(atlas);
 UnloadRenderTexture(target);UnloadTexture(blank);
 if(!captured.data||!paint.data){if(captured.data)UnloadImage(captured);if(paint.data)UnloadImage(paint);return false;}
 ImageFlipVertical(&captured);ImageFormat(&captured,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 ImageFormat(&paint,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 auto pixels=static_cast<Color*>(captured.data),original=static_cast<Color*>(paint.data);
 int mismatched=0,maxDelta=0;
 for(int i=0;i<frames;++i){
  int delta=0;
  for(int y=0;y<BellTileH;y++)for(int x=0;x<BellTileW;x++){
   const int n=(i/layout.columns*BellTileH+y)*atlas.width+i%layout.columns*BellTileW+x;
   const Color a=original[n],b=pixels[n];
   const auto error=[&](int c,int d){return std::abs((c*a.a+127)/255-d);};
   delta=std::max({delta,std::abs(int(a.a)-b.a),error(a.r,b.r),error(a.g,b.g),error(a.b,b.b)});
  }
  if(delta>2){
   if(mismatched<12)std::cerr<<"Bell tile "<<i<<" delta="<<delta<<'\n';
   ++mismatched;
  }
  maxDelta=std::max(maxDelta,delta);
 }
 UnloadImage(captured);UnloadImage(paint);
 std::cout<<"Bell: frames="<<frames<<" failures="<<mismatched<<" maxDelta="<<maxDelta<<"\n"<<std::flush;
 return mismatched==0;
}

// An isolated caster touching one side of the shadow target must never
// darken pixels along the opposite side during the blur.
static bool checkShadowEdges(){
 using namespace world_shadows;
 if(!ready||!mask.id||!softMask.id)return false;
 const int w=mask.texture.width,h=mask.texture.height;
 int leaked=0,visible=0;
 for(int side=0;side<4;++side){
  BeginTextureMode(mask);ClearBackground(BLANK);
  if(side<2)DrawRectangle(side?0:w-6,h/4,6,h/2,WHITE);
  else DrawRectangle(w/4,side==2?0:h-6,w/2,6,WHITE);
  EndTextureMode();soften();
  auto img=LoadImageFromTexture(softMask.texture);
  if(!img.data)return false;
  ImageFlipVertical(&img);ImageFormat(&img,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  int onEdge=0;
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   if(!static_cast<Color*>(img.data)[y*w+x].a)continue;
   const bool sameEdge=side==0?x>w/2:side==1?x<w/2:side==2?y<h/2:y>h/2;
   if(sameEdge)++onEdge;else ++leaked;
  }
  visible+=onEdge>20;
  UnloadImage(img);
 }
 std::cout<<"Shadow edges: visible="<<visible<<" leaked="<<leaked<<"\n";
 return visible==4&&!leaked;
}

int main(int argc,char** argv){
 if((argc!=4&&argc!=5)||(argc==5&&std::string(argv[4])!="--timings")||std::string(argv[1])!="--no-audio"||std::string(argv[2])!="--background-test")return 3;
 const auto output=fs::absolute(argv[3]);
 fs::current_path(fs::absolute(argv[0]).parent_path());
 if(fs::exists(output)||!fs::is_directory("assets"))return 4;
 fs::create_directories(output);
 menuSaveRoot=output/"saves";
 SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_WINDOW_ALWAYS_RUN|FLAG_WINDOW_RESIZABLE);
 sync_present::useOpenGL();InitWindow(W,H,"Emberfall renderer QA --no-audio");
 if(!IsWindowReady()||!IsWindowHidden())return 5;
 SetExitKey(KEY_NULL);
 audioSystem.init(false,false);
 makeArt();fallen_art::init();desert_art::make();sand_prison::make();initHoverArt();
 makeSkillArt();makeTowerRoomArt();tower_stairs::make();tower_furniture::make();
 dialogue_portraits::load();enemy_death_fx::init();prepareCanvas(1);
 if(audioSystem.available)return 6;
 const bool outlinesOK=checkOutlines();
 const bool bellOK=checkBellAtlas();
 const auto finish=reinterpret_cast<void(*)()>(glfwGetProcAddress("glFinish"));
 if(!finish)return 7;
 using L=WorldLocation;
 struct View{const char* name;L realm;V point;};
 const View scenes[]={{"rim",L::Forest,ForestArrival},{"coast",L::Forest,{8,25}},{"grove",L::Forest,{39,39}},
  {"arrival",L::Desert,DesertArrival},{"dunes",L::Desert,{35,2}},{"oasis",L::Desert,DesertOasis},
  {"lava",L::Volcano,VolcanoArrival},{"lake",L::Swamp,{32.5f,98.5f}},{"peak",L::Ridge,ridge::Arrival},{"tower",L::MageTower,TowerArrival}};
 welcome=paused=false;intro={};towerStory={};clearTransientUi();mouse={0,0};
 std::ofstream checks(output/"checks.tsv");
 if(!checks)return 12;
 checks<<"realm\twidth\theight\tscale\tx\ty\tchanged\tmax_delta\tsignificant\n";

 if(!terrain_surface::batch.active)return 11;
 auto select=[](bool opt){
  terrain_surface::batch.active=opt;
  actor_art::creaturePreparation.enabled=opt;
  backdrop_visibility::enabled=opt;
  desert_art::backdropReady=false;
  invalidatePausedWorld();
 };
 auto change=[](L realm){
  game=Game{};if(realm==L::MageTower)game.enterMageTower();else game.activateField(realm);
  game.messageTime=0;
 };
 int pairs=0,failures=0;
 auto compare=[&](V at){
  game.player=at;game.time=2.3f+pairs*.019f;
  auto frame=[&](bool opt){
   select(opt);renderScene();
   return LoadImageFromTexture(canvas.texture);
  };
  Image original=frame(false),optimized=frame(true);
  if(!original.data||!optimized.data||original.width!=optimized.width||original.height!=optimized.height||
     original.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8||optimized.format!=original.format||native_world::drawingWorld){
   std::cerr<<"Invalid render state or readback for pair "<<pairs<<'\n';
   if(original.data)UnloadImage(original);
   if(optimized.data)UnloadImage(optimized);
   ++failures;return;
  }
  auto a=static_cast<unsigned char*>(original.data),b=static_cast<unsigned char*>(optimized.data);
  int delta=0,changed=0,significant=0;
  if(std::memcmp(a,b,size_t(original.width)*original.height*4)!=0)
   for(int i=0;i<original.width*original.height*4;i+=4){
    int d=0;
    for(int j=0;j<4;++j)d=std::max(d,std::abs(int(a[i+j])-int(b[i+j])));
    changed+=d>0;significant+=d>1;delta=std::max(delta,d);
   }
  checks<<int(game.location)<<'\t'<<original.width<<'\t'<<original.height<<'\t'<<lastWorldScale<<'\t'<<at.x<<'\t'<<at.y<<'\t'<<changed<<'\t'<<delta<<'\t'<<significant<<'\n';
  if(changed){
   if(failures<3){
    ImageFlipVertical(&original);ImageFlipVertical(&optimized);
    ExportImage(original,(output/("before-"+std::to_string(pairs)+".png")).string().c_str());ExportImage(optimized,(output/("after-"+std::to_string(pairs)+".png")).string().c_str());
   }
   failures++;
  }
  ++pairs;
  UnloadImage(original);UnloadImage(optimized);
 };
 const V views[]={ForestArrival,{2,2},{2,62},{35,2},{19,132},{140,44},{140,140},{71,141},{8,25},{20,5},{39,39},{71,71},{95,117},{119,133},{121,11}};
 for(L realm:{L::Forest,L::Desert,L::Volcano,L::Swamp,L::Ridge,L::MageTower}){
  change(realm);
  for(auto size:{std::pair{1440,900},std::pair{2400,1350},std::pair{1537,929},
                 std::pair{2160,900},std::pair{1200,900}}){
   prepareDisplay(size.first,size.second);
   graphicsQuality.select({graphics::Mode::Ultra,true});
   for(int step:{0,3}){
    graphicsQuality.scaleStep=step;
    if(realm==L::Ridge){compare(ridge::Arrival);compare(ridge::Arena);}
    else if(realm==L::Swamp){compare(marsh::Arrival);compare({32.5f,98.5f});}
    else if(realm==L::MageTower){compare(TowerArrival);}
    else for(auto p:views)compare(p);
    checks.flush();
   }
  }
  std::cout<<"Realm "<<int(realm)<<" pairs="<<pairs<<" differences="<<failures<<'\n'<<std::flush;
 }
 // Force multiple ground batches with a very wide camera and a small target.
 prepareDisplay(4096,400);
 graphicsQuality.select({});
 for(L realm:{L::Forest,L::Desert,L::Volcano}){
  change(realm);compare({71,71});
 }
 // A changing crowd exceeds the initial queue reserve. Alternate small
 // and large groups to exercise storage reuse and single-thread fallback.
 prepareDisplay(1440,900);
 change(L::Forest);game.player={39,39};
 for(int step=0;step<24;step++){
  game.enemies.clear();
  for(int i=0;i<(step%3==0?36:step%3==1?1:12);++i){
   const V pos=game.player+V{float(i%6-3)*1.6f,float(i/6-3)*1.6f};
   auto enemy=game.makeEnemy(3000+i,(i+step)%LegacyEnemyTypeCount,pos);
   enemy.animation.direction=Direction((i+step)%8);
   enemy.animation.phase=(step+1)/25.f;enemy.animation.moving=true;
   enemy.animation.idleTime=step/20.f;
   game.enemies.push_back(enemy);
  }
  mouse=screen(game.enemies.front().pos);mouse.y-=24;
  compare({39,39});
 }
 mouse={0,0};
 // The rounded origin is identical for these two adjacent window widths.
 // A valid stationary backdrop must be reused, but not after the resize.
 change(L::Desert);game.player={2,2};select(true);
 prepareDisplay(1441,900);renderScene();
 const unsigned builds=desert_art::backdropBuilds;
 const auto origin=screenFlat({0,0});
 renderScene();
 if(!desert_art::backdropDrawn||desert_art::backdropBuilds!=builds)return 13;
 prepareDisplay(1442,900);renderScene();
 if(screenFlat({0,0}).x!=origin.x||desert_art::backdropBuilds!=builds+1||
    desert_art::mountainBackdrop.texture.width!=WorldW)return 14;
 std::cout<<"Stationary and resized desert backdrops OK. Pairs="<<pairs<<" differences="<<failures<<'\n'<<std::flush;
 if(!IsWindowHidden()||audioSystem.available||audioSystem.playedEffects)return 8;
 if(pairs!=527||failures||!outlinesOK||!bellOK||!checks||!checkShadowEdges())return 2;
 if(argc==4)return 0;
 std::ofstream costs(output/"costs.tsv");
 costs<<"scene\twidth\theight\tpass\topt\tframe\tcpu_ms\tcomplete_ms\n";
 graphicsQuality.select({});
 // ABBA order limits drift from GPU clock changes. Both paths use the
 // same live poses, textures, animation times and original quality preset.
 for(auto size:{std::pair{2400,1350},std::pair{1440,900}}){
  prepareDisplay(size.first,size.second);
  for(auto& scene:scenes){
   for(int pass=0;pass<4;pass++){
    bool opt=pass==1||pass==2;
    select(opt);
    change(scene.realm);
    for(int s=-8;s<40;s++){
     game.time=11+(s+9)/60.f;
     float t=(s+9)*.037f;
     V p=scene.point+V{std::sin(t)*.7f,std::cos(t)*.7f};
     game.animation.advance(p.x-game.player.x,p.y-game.player.y,1.f/60,true);game.player=p;
     for(auto& e:game.enemies)e.animation.advance(.01f,.005f,1.f/60);
     finish();
     const double t0=GetTime();
     renderScene();
     const double cpu=GetTime()-t0;
     finish();
     const double total=GetTime()-t0;
     if(s>=0)costs<<scene.name<<'\t'<<size.first<<'\t'<<size.second<<'\t'<<pass<<'\t'<<opt<<'\t'<<s<<'\t'<<cpu*1000<<'\t'<<total*1000<<'\n';
    }
    costs.flush();
   }
   std::cout<<scene.name<<' '<<size.first<<'\n'<<std::flush;
  }
 }
 if(!IsWindowHidden()||audioSystem.available||audioSystem.playedEffects)return 8;
 std::cout<<"Silent, hidden. Pairs="<<pairs<<" differences="<<failures<<'\n';
 return costs?0:12;
}
