// Run from dist/qa-local with a private copy of the game assets.
// Arguments: --no-audio --background-test <new report directory> [--timings]
// Readback is confined to the image checks. Timings wait once for a complete
// game image and exclude both the swap interval and disk I/O.
#define main emberfallGameMain
#include "../src/main.cpp"
#undef main
#include <iostream>

// The last row/column of a compact coverage map may be a partial tile.
// Verify every sample before using it for pointer hits or contact geometry.
static bool checkCoverageMask(){
 CoverageMask mask;
 for(int k=0;k<64;++k){
  const int width=1+k,height=1+(k*19)%57;
  std::vector<Color> source(width*height);
  for(int y=0;y<height;y++)for(int x=0;x<width;x++)
   source[y*width+x].a=x<17?0:x<34?255:static_cast<unsigned char>(117*x+43*y);
  mask.load(source.data(),width,height);
  if(mask.empty())return false;
  for(int y=0;y<height;y++)for(int x=0;x<width;x++)
   if(mask.at(x,y)!=source[y*width+x].a)return false;
 }
 mask.load(nullptr,0,0);
 return mask.empty();
}

// Independent reference for the startup optimization. Compare the uploaded
// textures, not just the intermediate CPU buffers. Atlas borders never join.
static bool checkOutlines(){
 size_t pixels=0,errors=0;
 int textures=0;
 auto sample=[](Texture2D tex)->Image{
  // Reading R8 back directly bypasses the swizzle. Exercise real shader
  // sampling with blending disabled to check even zero-alpha texels.
  auto sampled=render_targets::colorOnly(tex.width,tex.height);
  if(!sampled.id)return {};
  BeginTextureMode(sampled);
  ClearBackground(BLANK);
  rlDisableColorBlend();
  DrawTexture(tex,0,0,WHITE);
  rlDrawRenderBatchActive();
  rlEnableColorBlend();
  EndTextureMode();
  Image mask=LoadImageFromTexture(sampled.texture);
  UnloadRenderTexture(sampled);
  if(mask.data)ImageFlipVertical(&mask);
  return mask;
 };
 auto check=[&](Texture2D texture,const auto& alpha,int w,int h,int radius,int seed,int inner,
                int inset=0,int extra=0,int ink=255){
  if(!texture.id||(texture.format!=PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA&&
     texture.format!=PIXELFORMAT_UNCOMPRESSED_GRAYSCALE)||w<=0||h<=0||texture.width%w||texture.height%h||
     alpha.size()!=size_t(texture.width*texture.height)){++errors;return;}
  Image captured=sample(texture);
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
    const int gray=edge?255:0;
    if(actual[n].a!=(edge?ink:0)||actual[n].r!=gray||actual[n].g!=gray||actual[n].b!=gray)++errors;
   }
  }
  if(before!=errors)std::cerr<<"Rim texture "<<texture.id<<" ("<<w<<'x'<<h<<") mismatches "<<errors-before<<'\n';
  pixels+=alpha.size();++textures;
  UnloadImageColors(actual);UnloadImage(captured);
 };
 size_t movingBytes=0;
 for(int i=0;i<PropTypeCount;++i){
  const Texture2D edge=propOutlines[i];
  Image source=LoadImageFromTexture(propArt[i].texture);
  if(!source.data){++errors;continue;}
  ImageFlipVertical(&source);
  Color* rgba=LoadImageColors(source);
  const size_t count=size_t(source.width)*source.height;
  if(!rgba||count!=propMasks[i].size()||source.width!=edge.width||source.height!=edge.height)++errors;
  else for(size_t n=0;n<count;++n)errors+=rgba[n].a!=propMasks[i][n];
  if(tree_wind::moves(i))movingBytes+=count;
  if(rgba)UnloadImageColors(rgba);
  UnloadImage(source);
  check(edge,propMasks[i],edge.width,edge.height,int(3*edge.width/(180*propArtScale(i))),160,160,0,1);
 }
 std::cout<<"Moving plant alpha bytes shared="<<movingBytes<<'\n';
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
 // A filled silhouette must keep its white RGB even in transparent
 // texels. The bilinear transition would darken if either channel changed.
 auto filled=[&](const auto& atlas){
  const auto tex=atlas.silhouette;
  if(!tex.id||(tex.format!=PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA&&tex.format!=PIXELFORMAT_UNCOMPRESSED_GRAYSCALE)||
     atlas.alpha.size()!=size_t(tex.width)*tex.height){++errors;return;}
  Image mask=sample(tex);
  if(!mask.data){++errors;return;}
  Color* actual=LoadImageColors(mask);
  if(!actual){UnloadImage(mask);++errors;return;}
  const auto before=errors;
  for(size_t n=0;n<atlas.alpha.size();++n){
   const auto c=actual[n];
   if(c.r!=255||c.g!=255||c.b!=255||c.a!=atlas.alpha[n])++errors;
  }
  if(errors!=before)std::cerr<<"Silhouette "<<tex.id<<" mismatches "<<errors-before<<'\n';
  ++textures;pixels+=atlas.alpha.size();
  UnloadImageColors(actual);UnloadImage(mask);
 };
 volcano_actors::loadBaseSheets(true);
 regional_enemy_art::loadBaseSheets(true);
 for(const auto& atlas:volcano_actors::atlases)filled(atlas);
 for(const auto& atlas:regional_enemy_art::atlases)filled(atlas);
 filled(regional_enemy_art::duneEyeFall);filled(regional_enemy_art::sporekinBack);
 filled(regional_enemy_art::cinderhornBack);filled(regional_enemy_art::cinderhornRest);
 for(const auto& atlas:regional_enemy_art::sporekinFalls)filled(atlas);
 for(const auto& atlas:regional_enemy_art::cinderhornWalk)filled(atlas);
 for(const auto& atlas:regional_enemy_art::cinderhornRush)filled(atlas);
 for(const auto& atlas:regional_enemy_art::cinderhornChargePose)filled(atlas);
 std::cout<<"Rims: textures="<<textures<<" pixels="<<pixels<<" errors="<<errors<<'\n'<<std::flush;
 return errors==0;
}

// The cursor samples logical cells. The GPU uses individually cropped
// sprites. Compare both against the authored page, including its gutters.
static bool checkJackalFrames(){
 namespace jackal=volcano_actors::jackal_blender;
 if(!jackal::ready()||!jackal::turn::ready())return false;
 size_t pixels=0,frames=0,errors=0,bytes=0;
 for(int pageNumber=0;pageNumber<int(jackal::pages.size());++pageNumber){
  const auto& page=jackal::pages[pageNumber];
  char path[96];
  std::snprintf(path,sizeof(path),"assets/desert/jackal-blender/jackal-%02d.png",pageNumber);
  Image original=LoadImage(path),packed=LoadImageFromTexture(page.texture);
  if(original.data)ImageFormat(&original,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const bool valid=original.data&&packed.data&&original.width==jackal::SheetWidth&&original.height==jackal::SheetHeight&&
      packed.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8&&!page.alpha.empty()&&
      packed.width<=jackal::SheetWidth&&packed.height<=jackal::SheetHeight;
  if(valid){
   const auto* src=static_cast<const Color*>(original.data);
   const auto* dst=static_cast<const Color*>(packed.data);
   bytes+=size_t(packed.width)*packed.height*sizeof(Color);
   for(int cell=0;cell<jackal::Rows*jackal::Columns;++cell){
    const jackal::Frame f{pageNumber*jackal::PerPage+cell/jackal::Frames,cell%jackal::Frames};
    const auto& region=jackal::region(f);
    const auto cut=region.window();
    const auto uv=region.full();
    const int left=cell%jackal::Columns*(jackal::Width+jackal::Pad)+1;
    const int top=cell/jackal::Columns*(jackal::Height+jackal::Pad)+1;
    const auto cellTile=jackal::tile(f);
    errors+=left!=cellTile.x||top!=cellTile.y;
    ++frames;
    for(int y=-1;y<=jackal::Height;++y)for(int x=-1;x<=jackal::Width;++x){
     const auto a=src[(top+y)*original.width+left+x];
     ++pixels;
     errors+=page.alpha.at(left+x,top+y)!=a.a;
     if(x<cut.x-1||x>cut.z||y<cut.y-1||y>cut.w){
      errors+=a.a!=0;
      continue;
     }
     const int u=int(uv.x)+x,v=int(uv.y)+y;
     if(u<0||u>=packed.width||v<0||v>=packed.height){++errors;continue;}
     const auto b=dst[v*packed.width+u];
     errors+=a.a!=b.a||a.r!=b.r||a.g!=b.g||a.b!=b.b;
    }
   }
  }
  if(packed.data)UnloadImage(packed);
  if(original.data)UnloadImage(original);
  if(!valid)return false;
 }
 std::cout<<"Jackal frames="<<frames<<" texels="<<pixels<<" texture bytes="<<bytes<<" differences="<<errors<<'\n';
 return frames==jackal::Facings*jackal::Frames&&!errors;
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
 const bool masksOK=checkCoverageMask();
 const bool jackalOK=checkJackalFrames();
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
 if(pairs!=527||failures||!masksOK||!jackalOK||!outlinesOK||!bellOK||!checks||!checkShadowEdges())return 2;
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
