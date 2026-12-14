#pragma once
#include <cstring>

// Optional part of the hidden combat diagnostic. Keep simulation and artwork
// identical for each pair, including the rig prepared by the shadow pass.
bool runHeroEdgeQA(const fs::path& output){
 fs::create_directories(output/"before");
 fs::create_directories(output/"after");
 std::ofstream report(output/"hero-aa.txt");
 int failures=0;
 auto check=[&](bool ok,const char* label){
  report<<(ok?"PASS: ":"FAIL: ")<<label<<std::endl;
  failures+=!ok;
 };
 const auto coverage=actor_art::edgeCoverage;
 check(!audioSystem.available&&IsWindowState(FLAG_WINDOW_HIDDEN),"silent hidden gameplay");
 check(coverage.id&&actor_art::actorResolve.id,"supersampling target and reconstruction shader ready");
 game=Game(12593);game.player={15,15};game.enemies.clear();game.props.clear();game.forage.clear();game.messageTime=0;
 welcome=paused=help=false;intro={};towerStory={};mouse={-100,-100};
 prepareCanvas(1.f);
 // Slide the very same pose by one device pixel in eighths. A binary
 // silhouette flips in one step. A filtered one accumulates smaller changes.
 const auto target=LoadRenderTexture(448,400);
 game.equipment[2]=item(Kind::Shield);
 game.animation.face(1,.15f);
 for(float zoom:{.8f,1.f,1.2f,1.5f,2.4f}){
  auto renderPose=[&](int sub){
   BeginTextureMode(target);ClearBackground(BLANK);
   BeginMode2D({{0,0},{0,0},0,zoom});
   native_world::beginOpaqueFrame();
   actor_art::drawPlayer(game,(224+sub*.125f)/zoom,305/zoom);
   native_world::finishOpaqueBackground();EndMode2D();EndTextureMode();
   return LoadImageFromTexture(target.texture);
  };
  if(coverage.id&&zoom==1.f){
   auto withScratch=[&](Color color){
    BeginTextureMode(coverage);ClearBackground(color);EndTextureMode();
    return renderPose(0);
   };
   const Image clean=withScratch(BLANK),dirty=withScratch(MAGENTA);
   check(clean.data&&dirty.data&&!std::memcmp(clean.data,dirty.data,GetPixelDataSize(clean.width,clean.height,clean.format)),
         "previous contents of the scratch texture cannot tint the silhouette or its margins");
   UnloadImage(clean);UnloadImage(dirty);
  }
  double mass[2]{},energy[2]{};
  int partial[2]{};
  for(int mode=0;mode<2;mode++){
   actor_art::edgeCoverage=mode?coverage:RenderTexture2D{};
   std::vector<unsigned char> last(target.texture.width*target.texture.height);
   for(int sub=0;sub<=8;sub++){
    Image frame=renderPose(sub);
    if(!frame.data){actor_art::edgeCoverage=coverage;UnloadRenderTexture(target);return false;}
    const auto* pixels=static_cast<const Color*>(frame.data);
    for(size_t i=0;i<last.size();++i){
     const int a=pixels[i].a,d=a-last[i];
     mass[mode]+=a;partial[mode]+=a>4&&a<251;
     if(sub)energy[mode]+=d*d;
     last[i]=a;
    }
    UnloadImage(frame);
   }
  }
  report<<"Scale "<<zoom<<" alpha mass "<<mass[0]<<" -> "<<mass[1]<<" partial "<<partial[0]<<" -> "<<partial[1]
        <<" squared step ratio "<<energy[1]/std::max(1.,energy[0])<<'\n';
  check(mass[0]>100000&&std::abs(mass[1]-mass[0])<.05*mass[0],"silhouette retains area");
  check(partial[1]>partial[0]&&energy[1]<.8*energy[0],"subpixel movement reduces abrupt edge changes");
 }
 UnloadRenderTexture(target);
 game.equipment[2]={};game.animation={};
 // Exercise live movement, drawing and stowing the sword, and a turn.
 bool saved=true;int changed=0,frames=0;
 double seconds[2]{};
 for(int tick=0;tick<120;tick++){
  game.update(1.f/60,tick<8?V{}:tick<76?V{1,0}:V{0,1},false,tick>=38&&tick<96);
  if(tick%2)continue;
  Image pair[2]{};
  for(int pass=0;pass<2;pass++){
   const int mode=pass^(frames&1);
   actor_art::edgeCoverage=mode?coverage:RenderTexture2D{};
   const double start=GetTime();
   renderScene();
   auto& frame=pair[mode];
   frame=LoadImageFromTexture(canvas.texture);
   seconds[mode]+=GetTime()-start;
   if(!frame.data){saved=false;break;}
   ImageFlipVertical(&frame);
   const auto at=screen(game.player);
   ImageCrop(&frame,{at.x-84,at.y-122,168,150});
   saved&=ExportImage(frame,(output/(mode?"after":"before")/TextFormat("%03d.png",frames)).string().c_str());
  }
  if(saved){
   int different=0;
   const auto *a=static_cast<const Color*>(pair[0].data),*b=static_cast<const Color*>(pair[1].data);
   for(int i=0;i<168*150;i++)different+=std::abs(int(a[i].r)-b[i].r)+std::abs(int(a[i].g)-b[i].g)+std::abs(int(a[i].b)-b[i].b)>9;
   changed+=different>150;
  }
  for(auto im:pair)if(im.data)UnloadImage(im);
  if(!saved)break;
  ++frames;
 }
 actor_art::edgeCoverage=coverage;
 report<<"GameplayFrames "<<frames<<" BeforeSeconds "<<seconds[0]<<" AfterSeconds "<<seconds[1]<<'\n';
 check(saved&&frames==60&&changed==frames,"filtered hero visible throughout walking, running and turning");
 hero_portrait::ready=false;
 game=Game{};refreshDisplayLayout();
 return failures==0;
}
