#pragma once

inline bool verifySquirrelFilteredEdges(std::ostream& report){
 using namespace forest_squirrels;
 constexpr float sizes[]={.65f,.82f,1.f,1.25f,1.58f,2.f};
 constexpr int headings=8,spacing=88,rows=int(std::size(sizes));
 const auto target=LoadRenderTexture(headings*spacing,rows*spacing);
 if(!target.id)return false;
 BeginTextureMode(target);
 ClearBackground(BLANK);
 native_world::beginOpaqueFrame();
 for(int row=0;row<rows;++row)for(int col=0;col<headings;++col){
  const float angle=col*2*PI/headings+.051f*row;
  const Squirrel animal{{},{std::cos(angle),std::sin(angle)},sizes[row],(3*row+col)/float(Frames)};
  drawSprite(animal,{col*spacing+44.37f,row*spacing+63.21f});
 }
 native_world::finishOpaqueBackground();
 EndTextureMode();
 const auto pixels=LoadImageFromTexture(target.texture);
 int partial=0,escaped=0,bright=0;
 if(pixels.data){
  const auto* rgba=static_cast<const Color*>(pixels.data);
  for(int i=0;i<pixels.width*pixels.height;++i){
   const auto c=rgba[i];
   if(c.a==0)escaped+=c.r||c.g||c.b;
   if(c.a<12||c.a>243)continue;
   ++partial;
   // Dividing by coverage recovers the filtered edge's underlying color.
   // Values outside the fur palette signal color from a transparent gutter.
   bright+=c.r>.67f*c.a+2.f||c.g>.56f*c.a+2.f||c.b>.49f*c.a+2.f;
  }
  UnloadImage(pixels);
 }
 UnloadRenderTexture(target);
 report<<"GPU edge samples at six scales, color outside coverage, and pale fringe samples: "
       <<partial<<", "<<escaped<<", "<<bright<<'\n';
 return partial>300&&escaped==0&&bright==0;
}

inline bool verifySquirrelCanopyMask(std::ostream& report){
 using namespace forest_squirrels;
 const auto target=LoadRenderTexture(112,96);
 if(!target.id)return false;
 const Prop spruce{game.player,0,1.f};
 const auto root=screen(spruce.pos);
 const float size=propArtSize(spruce);
 const Squirrel animal{{},{1,-1},1.f,0,&spruce};
 const auto coverage=[&](Vector2 point,float cover){
  const Vector2 at{root.x+(point.x-90.f+treeShift(spruce,point.y,game.time))*size,
                   root.y+(point.y-208.f)*size};
  BeginTextureMode(target);
  ClearBackground(BLANK);
  BeginMode2D({{56,64},at,0,1});
  native_world::beginOpaqueFrame();
  drawSprite(animal,at,cover);
  native_world::finishOpaqueBackground();
  EndMode2D();
  EndTextureMode();
  const auto image=LoadImageFromTexture(target.texture);
  int total=0;
  if(image.data){
   const auto* pixels=static_cast<const Color*>(image.data);
   for(int i=0;i<image.width*image.height;++i)total+=pixels[i].a;
   UnloadImage(image);
  }
  return total;
 };
 // Both probes are inside the texture rectangle. Only the probe in the
 // foliage may change when the mask is enabled.
 const int unmasked=coverage({90,115},0.f);
 const int foliage=coverage({90,115},1.f);
 const int air=coverage({26,187},1.f);
 UnloadRenderTexture(target);
 report<<"Fur coverage without masking, in foliage, and beside the trunk: "<<unmasked<<", "<<foliage<<", "<<air<<'\n';
 return unmasked>0&&foliage<unmasked*.55f&&air>=unmasked*.97f;
}

inline bool runForestSquirrelsQA(const char* review){
 using namespace forest_squirrels;
 const fs::path out=review&&*review?fs::path(review):fs::path("qa-local/squirrels");
 fs::create_directories(out);
 std::ofstream report(out/"squirrel-tests.txt");
 bool passed=true;
 auto check=[&](bool ok,const char* message){report<<(ok?"PASS: ":"FAIL: ")<<message<<'\n';passed&=ok;};
 check(!audioSystem.available&&IsWindowHidden(),"wildlife graphics diagnostic is hidden and silent");
 check(atlas.id&&atlas.width==AtlasW&&atlas.height==AtlasH&&atlas.mipmaps>1,
       "the forest loads all directional poses with padded mipmaps");
 if(!atlas.id)return false;
 check(canopyMask.shader.id&&canopyMask.origin>=0&&canopyMask.texture>=0&&canopyMask.cover>=0&&canopyMask.bends>=0,
       "the canopy mask is available to the squirrel renderer");
 check(verifySquirrelFilteredEdges(report),"filtered squirrel edges stay inside the fur palette at six scales");
 check(verifySquirrelCanopyMask(report),"foliage masks the sprite while transparent pixels leave it intact");
 const Game saved=game;
 const float scale=renderScale;
 prepareCanvas(1.f);
 welcome=paused=help=false;intro={};towerStory={};hovered={};mouse={-1000,-1000};

 int minimum=1000,maximum=0,pairs=0,steps=0,minimumSectors=SectorCount;
 float farthestSite=0;
 const char* farthestSiteId="";
 bool land=true,distinct=true,connected=true,canopyRest=true,leaps=true;
 // Also cover a sparse entrance and a long crossing at the Fern Pass.
 for(unsigned seed:{12593u,42u,9997u,2415085441u,2767441629u}){
  game=Game(seed);
  const auto candidates=makeRuns(game);
  minimum=std::min(minimum,int(candidates.size()));maximum=std::max(maximum,int(candidates.size()));
  std::array<bool,SectorCount> occupied{};
  for(const auto& route:candidates){
   ++pairs;
   occupied[sector(midpoint(route))]=true;
   for(const auto& tree:{route.treeA,route.treeB}){
    connected&=std::any_of(game.props.begin(),game.props.end(),
                 [&](const Prop& p){return p.type==tree.type&&forestCanopy(p.type)&&distance(tree.pos,p.pos)<.001f;});
   }
   connected&=distance(route.treeA.pos,route.start)<.9f&&distance(route.treeB.pos,route.end)<.9f&&
              distance(route.treeA.pos,route.treeB.pos)>2.7f;
   // The sampled animation can skip the exact frame the feet touch down.
   land&=game.walkable(route.start)&&game.walkable(route.end);
   steps+=2;
   const float clock=period(route)-route.offset;
   for(bool second:{false,true}){
    const float arrive=clock+(second?route.waitA+route.seconds:0.f),wait=second?route.waitB:route.waitA;
    const V root=second?route.end:route.start;
    const auto& tree=second?route.treeB:route.treeA;
    const auto climbing=sample(route,arrive+ClimbSeconds*.54f);
    const auto resting=sample(route,arrive+(ClimbSeconds+wait-LeapSeconds)*.5f);
    const auto jumping=sample(route,arrive+wait-LeapSeconds*.53f);
    canopyRest&=wait-ClimbSeconds-LeapSeconds>=2.34f&&resting.tree==&tree&&
                resting.pose.opacity==0&&resting.pose.shadow==0;
    leaps&=climbing.tree==&tree&&climbing.pose.height>.38f&&climbing.pose.opacity>.9f&&
           jumping.tree==&tree&&jumping.pose.height>.40f&&jumping.pose.opacity>.8f&&
           distance(sample(route,arrive+.015f).position,root)<.01f&&
           distance(sample(route,arrive+wait+.01f).position,root)<.01f;
   }
   V previous=sample(route,clock).position;
   const float step=period(route)/240.f;
   for(int f=1;f<=240;++f){
    const auto now=sample(route,clock+step*f);
    if(!now.tree){land&=game.walkable(now.position);++steps;}
    distinct&=distance(previous,now.position)<.02f+6.f*step;
    previous=now.position;
   }
  }
  minimumSectors=std::min(minimumSectors,int(std::count(occupied.begin(),occupied.end(),true)));
  for(const auto& site:FieldSites){
   if(site.realm!=WorldLocation::Forest)continue;
   const V anchor=routeAnchor(site);
   float nearest=MapSize;
   for(const auto& route:candidates)nearest=std::min(nearest,distance(anchor,midpoint(route)));
   if(nearest>farthestSite){farthestSite=nearest;farthestSiteId=site.id;}
  }
 }
 report<<"Routes per seed (min / max), total root pairs, walkable samples: "<<minimum<<" / "<<maximum<<", "<<pairs<<", "<<steps<<'\n';
 report<<"Occupied sectors in the sparsest layout and farthest named site: "
       <<minimumSectors<<'/'<<SectorCount<<", "<<farthestSite<<" ("<<farthestSiteId<<")\n";
 check(minimumSectors>=SectorCount-1,"tree-to-tree runs reach the interior and outskirts of the forest on different saves");
 check(farthestSite<=12.f,"every named forest location has a tree-to-tree run nearby");
 check(connected&&pairs>0,"every run starts and stops alongside two existing trunks");
 check(land&&steps>0,"all runs and landings clear tree roots, scenery, shrines and chests");
 check(distinct,"ground paths connect the two jumps without a horizontal snap");
 check(canopyRest&&pairs>0,"every squirrel rests fully hidden at both trunks");
 check(leaps&&pairs>0,"every route climbs both trunks and lands before running to the next");

 game=Game(12593);game.messageTime=0;
 const auto candidates=makeRuns(game);
 int fractional=0,motionSamples=0,maxDirectionStep=0;
 constexpr int headings=2*(Views-1);
 float maxTurn=0;
 const auto origin=screenFlat({0,0});
 for(const auto& route:candidates){
  const float begin=period(route)-route.offset;
  auto previous=sample(route,begin);
  for(int f=1;f<=int(std::ceil(period(route)*60.f));++f){
   const auto at=sample(route,begin+f/60.f);
   if(previous.pose.opacity>.02f&&at.pose.opacity>.02f){
    const auto a=normalized(previous.heading),b=normalized(at.heading);
    maxTurn=std::max(maxTurn,std::acos(std::clamp(a.x*b.x+a.y*b.y,-1.f,1.f)));
    const int direct=std::abs(headingFrame(at.heading)-headingFrame(previous.heading));
    maxDirectionStep=std::max(maxDirectionStep,std::min(direct,headings-direct));
    if(!at.tree&&distance(previous.position,at.position)>.0005f){
     const auto pixel=project(at.position,origin);
     fractional+=std::abs(pixel.x-std::round(pixel.x))>.06f||std::abs(pixel.y-std::round(pixel.y))>.06f;
     ++motionSamples;
    }
   }
   previous=at;
  }
 }
 report<<"Subpixel samples / running samples and steepest turn step at 60 Hz: "
       <<fractional<<'/'<<motionSamples<<", "<<maxTurn*180.f/PI<<" degrees\n";
 check(motionSamples>100&&fractional>.90f*motionSamples&&maxTurn<.16f,
       "running feet advance in subpixels and heading stays continuous while visible");
 report<<"Baked headings and largest heading step in a 60 Hz simulation: "<<headings<<", "<<maxDirectionStep<<'\n';
 check(maxDirectionStep<=2,"turns traverse successive painted headings including the mirror seam");
 check(std::none_of(game.enemies.begin(),game.enemies.end(),[](const Enemy& enemy){return enemy.type>=EnemyTypeCount;}),
       "squirrels add no combat actors");
 game.activateField(WorldLocation::Desert);
 check(makeRuns(game).empty(),"wildlife is restricted to the forest");
 game.activateField(WorldLocation::Forest);
 game.enemies.clear(); // Keep local wildlife in view during the capture.
 forgetScenery();
 {
  // Reproduce a title-screen restart without depending on allocator reuse.
  std::vector<DrawObject> objects;
  appendVisible(objects);
  auto& site=game.shrines[Game::SpeedGift][regionIndex(WorldLocation::Forest)];
  const auto old=site;
  if(!routes.empty())site.pos=point(routes.front(),.5f);
  objects.clear();appendVisible(objects);
  bool clear=!routes.empty();
  for(const auto& route:routes)for(int step=0;step<=24;step++)
   clear&=!game.shrineBlocks(point(route,step/24.f),HeroBodyRadius);
  check(clear,"changing only the shrine positions invalidates cached paths after a restart");
  site=old;forgetScenery();
 }
 const auto target=LoadRenderTexture(WorldW,H);
 check(target.id!=0,"world capture target created");
 if(!target.id||candidates.empty()){
  if(target.id)UnloadRenderTexture(target);
  game=saved;forgetScenery();prepareCanvas(scale);return false;
 }
 const auto render=[&](Camera2D camera={{0,0},{0,0},0,1}){
  prepareLiveWorld();return marshReviewImage(target,camera);
 };
 const auto changedPixels=[&](const Squirrel& animal,int* pale=nullptr){
  const Vector2 at=place(animal,screenFlat({0,0})).base;
  const auto painted=render();
  const auto packed=atlas;atlas={};
  const auto plain=render();
  atlas=packed;
  int pixels=0;
  if(painted.data&&plain.data){
   const auto* on=static_cast<const Color*>(painted.data);
   const auto* off=static_cast<const Color*>(plain.data);
   for(int y=std::max(0,int(at.y)-43);y<std::min(H,int(at.y)+9);++y)
    for(int x=std::max(0,int(at.x)-27);x<std::min(WorldW,int(at.x)+28);++x){
     const int i=y*WorldW+x;
     pixels+=int(on[i].r)-off[i].r>=13&&on[i].r>on[i].b+18;
     if(pale&&on[i].r>=165&&on[i].g>=156&&on[i].b>=145&&
        int(on[i].r)+on[i].g+on[i].b>int(off[i].r)+off[i].g+off[i].b+6)++*pale;
    }
  }
  if(painted.data)UnloadImage(painted);
  if(plain.data)UnloadImage(plain);
  return pixels;
 };
 struct RouteView{V player{};float time=0;int samples=0,pixels=0;};
 std::array<RouteView,4> views{};
 for(const auto& route:candidates){
  const V center=midpoint(route);
  auto& best=views[(center.x>=MapSize*.5f?1:0)+(center.y>=MapSize*.5f?2:0)];
  if(best.samples==3&&best.pixels>=250)continue;
  const V middle=point(route,.5f);
  game.player=middle;
  for(V offset:{V{5,4},V{4,5},V{4.4f,3.8f}}){
   if(game.walkable(middle+offset)){game.player=middle+offset;break;}
  }
  RouteView view{game.player};
  for(float phase:{.18f,.48f,.80f}){
   game.time=period(route)-route.offset+route.waitA+route.seconds*phase;
   const int pixels=changedPixels(sample(route,game.time));
   view.pixels+=pixels;
   if(pixels>=45){++view.samples;view.time=game.time;}
  }
  if(view.samples>best.samples||(view.samples==best.samples&&view.pixels>best.pixels))best=view;
 }
 report<<"Visible pixels and samples in each quarter of the forest:";
 for(const auto& view:views)report<<' '<<view.pixels<<" ("<<view.samples<<"/3)";
 report<<'\n';
 check(std::all_of(views.begin(),views.end(),[](const RouteView& view){return view.samples>=2;}),
       "running squirrels are visible in all four quarters in the real forest renderer");
 const V entryBend=routeAnchor(FieldSites[0]);
 game.player=entryBend;
 const auto entryRun=std::min_element(candidates.begin(),candidates.end(),[&](const Run& a,const Run& b){
  return distance(midpoint(a),entryBend)<distance(midpoint(b),entryBend);
 });
 int entryPixels=0;
 for(float phase:{.18f,.48f,.80f}){
  game.time=period(*entryRun)-entryRun->offset+entryRun->waitA+entryRun->seconds*phase;
  entryPixels=std::max(entryPixels,changedPixels(sample(*entryRun,game.time)));
 }
 report<<"Visible russet pixels at the first trail bend: "<<entryPixels<<'\n';
 check(entryPixels>=45,"a squirrel can be seen from the first bend in the forest trail");
 if(views.front().samples>0){
  game.player=views.front().player;game.time=views.front().time;
  const auto ordered=worldDrawOrder(true);
  const auto interactive=worldDrawOrder();
  const auto wildlife=[](const DrawObject& object){return object.type==DrawType;};
  check(std::any_of(ordered.begin(),ordered.end(),wildlife)&&std::none_of(interactive.begin(),interactive.end(),wildlife),
        "wildlife is depth-sorted with scenery and ignored by mouse interaction");
  if(review&&*review){
   constexpr int fps=32,width=344,height=194;
   struct CycleView{
    const Run* route=nullptr;
    V player{};
    float arrival=0,departure=0,nextArrival=0;
    Rectangle crop{};
    Camera2D camera{};
    int up=0,down=0,run=0,next=0;
   };
   CycleView best{};
   int bestVisibility=0,mostLeafPixels=0;
   bool readable=false;
   for(const auto& route:candidates){
    const V middle=point(route,.5f);
    game.player=middle;
    for(V delta:{V{5,4},V{4,5},V{4.4f,3.8f}}){
     if(game.walkable(middle+delta)){game.player=middle+delta;break;}
    }
    for(bool second:{false,true}){
     CycleView view{};
     view.route=&route;view.player=game.player;
     const float wait=second?route.waitB:route.waitA;
     view.arrival=2*period(route)-route.offset+(second?route.waitA+route.seconds:0.f);
     view.departure=view.arrival+wait-LeapSeconds;
     view.nextArrival=view.arrival+wait+route.seconds;
     const auto first=screen(second?route.treeB.pos:route.treeA.pos);
     const auto last=screen(second?route.treeA.pos:route.treeB.pos);
     Vector2 lo{std::min(first.x,last.x),std::min(first.y,last.y)};
     Vector2 hi{std::max(first.x,last.x),std::max(first.y,last.y)};
     const auto cameraOrigin=screenFlat({0,0});
     for(float time:{view.arrival+ClimbSeconds,view.departure+LeapSeconds*.55f,
                     view.departure+LeapSeconds+route.seconds*.5f,view.nextArrival+ClimbSeconds}){
      game.time=time;
      const auto at=place(sample(route,time),cameraOrigin).base;
      lo.x=std::min(lo.x,at.x);lo.y=std::min(lo.y,at.y);
      hi.x=std::max(hi.x,at.x);hi.y=std::max(hi.y,at.y);
     }
     const Vector2 focus{(lo.x+hi.x)*.5f,(lo.y+hi.y)*.5f-9};
     const float zoom=std::min({1.34f,(width-63.f)/std::max(1.f,hi.x-lo.x),
                               (height-49.f)/std::max(1.f,hi.y-lo.y)});
     view.crop={std::floor(focus.x-width*.5f),std::floor(focus.y-height*.5f),width,height};
     view.camera={focus,focus,0,zoom};
     if(zoom<.88f||view.crop.x<0||view.crop.y<0||view.crop.x+width>WorldW||view.crop.y+height>H)continue;

     const auto visibility=[&](float start,float duration){
      int pixels=0;
      for(float part:{.36f,.59f}){
       game.time=start+duration*part;
       pixels=std::max(pixels,changedPixels(sample(route,game.time)));
      }
      return pixels;
     };
     view.up=visibility(view.arrival,ClimbSeconds);
     view.down=visibility(view.departure,LeapSeconds);
     view.next=visibility(view.nextArrival,ClimbSeconds);
     game.time=view.departure+LeapSeconds+route.seconds*.48f;
     view.run=changedPixels(sample(route,game.time));
     const int clarity=std::min({view.up,view.down,view.run,view.next});
     if(clarity>bestVisibility){bestVisibility=clarity;best=view;}
     if(clarity<40)continue;
     for(float progress:{.83f,.90f}){
      game.time=view.arrival+ClimbSeconds*progress;
      const auto at=sample(route,game.time);
      const int covered=changedPixels(at);
      const auto shader=canopyMask.shader;
      canopyMask.shader={};
      const int unmasked=changedPixels(at);
      canopyMask.shader=shader;
      mostLeafPixels=std::max(mostLeafPixels,unmasked-covered);
     }
     if(bestVisibility>=85&&mostLeafPixels>=12){readable=true;break;}
    }
    if(readable)break;
   }
   report<<"Visible russet pixels in climb, leap, run and next climb: "<<best.up<<", "<<best.down<<", "<<best.run<<", "<<best.next<<'\n';
   report<<"Maximum visible pixels occluded by wind-aligned canopy: "<<mostLeafPixels<<'\n';
   check(best.route&&bestVisibility>=40,"the rendered squirrel climbs, leaps out, and climbs the next trunk");
   check(mostLeafPixels>=12,"actual tree alpha occludes the fur as the squirrel reaches the canopy");
   if(best.route){
    game.player=best.player;
    game.time=(best.arrival+ClimbSeconds+best.departure)*.5f;
    const int hidden=changedPixels(sample(*best.route,game.time));
    check(hidden==0,"the resting squirrel leaves no pixels or shadow under the canopy");
    game.time=best.departure+LeapSeconds+best.route->seconds*.48f;
    const auto running=sample(*best.route,game.time);
    const auto at=screen(running.position);
    mouse={at.x,at.y-13.f};hovered=pickWorld(mouse);
    int pale=0;
    const int underPointer=changedPixels(running,&pale);
    report<<"Russet pixels and pale rim samples under the pointer: "<<underPointer<<", "<<pale<<'\n';
    check(underPointer>=30&&pale==0,"pointer hover adds no pale edge to the squirrel in the forest");
    hovered={};mouse={-1000,-1000};

    const float begin=best.arrival-.28f,end=best.nextArrival+ClimbSeconds+.22f;
    const int count=int(std::ceil((end-begin)*fps));
    const auto frames=out/"squirrel-frames";
    fs::create_directories(frames);
    const double start=GetTime();
    bool written=true;
    for(int f=0;f<count&&written;++f){
     game.time=begin+f/float(fps);
     auto frame=render(best.camera);
     if(!frame.data){written=false;break;}
     ImageCrop(&frame,best.crop);
     written=ExportImage(frame,(frames/TextFormat("%03d.png",f)).string().c_str());
     UnloadImage(frame);
    }
    std::ofstream(out/"render-seconds.txt")<<GetTime()-start;
    report<<"Captured frames: "<<count<<" at "<<fps<<" Hz\n";
    report<<"Preview seconds from climb to leaf cover, leap, run and next climb: "
          <<best.arrival-begin<<", "<<best.arrival+ClimbSeconds-begin<<", "
          <<best.departure-begin<<", "<<best.departure+LeapSeconds-begin<<", "<<best.nextArrival-begin<<'\n';
    check(written,"exported the entire tree visit from the forest renderer");
   }
  }
 }
 UnloadRenderTexture(target);game=saved;forgetScenery();prepareCanvas(scale);
 return passed;
}
