#pragma once
#include "caldera_details_qa.hpp"

inline bool runBordersAndMagmaQA(const char* review){
 const fs::path out=review&&*review?fs::path(review):fs::path("qa-borders-and-magma");
 fs::create_directories(out);
 std::ofstream log(out/"tests.txt");
 bool passed=true;
 const auto check=[&](bool ok,const char* label){
  log<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';passed&=ok;log.flush();
 };
 check(IsWindowHidden()&&!audioSystem.available,"the game runs hidden and silent");
 const Game saved=game;
 const float oldScale=renderScale;
 prepareCanvas(1.f);intro={};towerStory={};welcome=paused=help=false;
 mouse={-9000,-9000};hovered={};
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const auto imageOf=[&](auto draw){
  BeginTextureMode(target);ClearBackground(BLANK);draw();EndTextureMode();
  Image pixels=LoadImageFromTexture(target.texture);
  if(pixels.data)ImageFlipVertical(&pixels);
  return pixels;
 };
 const auto difference=[](Color a,Color b){
  return std::abs(int(a.r)-b.r)+std::abs(int(a.g)-b.g)+std::abs(int(a.b)-b.b);
 };
 const auto photo=[&](const char* name,Rectangle crop){
  const double began=GetTime();
  prepareLiveWorld();Image frame=marshReviewImage(target);
  if(!frame.data)return false;
  ImageCrop(&frame,crop);
  const bool written=ExportImage(frame,(out/name).string().c_str());UnloadImage(frame);
  log<<"Render "<<name<<" seconds: "<<GetTime()-began<<'\n';
  return written;
 };

 // White fill and rim isolate the rounded edge's subpixel coverage.
 Image frameAA=imageOf([]{minimap_marker::frame({10,10,180,155},13,WHITE,WHITE);});
 int smoothCorners=0;
 if(frameAA.data){
  for(int sy:{-1,1})for(int sx:{-1,1}){
   int partial=0;
   for(int y=0;y<13;y++)for(int x=0;x<13;x++){
    const auto c=GetImageColor(frameAA,sx<0?10+x:189-x,sy<0?10+y:164-y);
    partial+=c.r>2&&c.r<253;
   }
   smoothCorners+=partial>=9;
  }
  UnloadImage(frameAA);
 }
 check(smoothCorners==4,"all minimap corners have partial edge coverage");
 game=Game(12593);game.activateField(WorldLocation::Desert);game.messageTime=0;
 constexpr float low=MapWalkMin+.55f,high=MapWalkMax-.55f;
 int overpainted=0,remaining=0,rockPixels=0,sides=0;
 for(V view:{V{70,low},V{low,70},V{71,high},V{high,71}}){
  game.player=view;
  const auto rockLayer=[&](bool covered){
   BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
   desert_art::drawFoothills();
   if(covered)desert_art::drawOutsideGround(true);
   EndBlendMode();
  };
  Image rock=imageOf([&]{rockLayer(false);}),old=imageOf([&]{rockLayer(true);});
  Image current=imageOf([&]{desert_art::drawBackdrop();});
  int before=0,after=0,solid=0;
  if(rock.data&&old.data&&current.data){
   const auto* isolated=static_cast<const Color*>(rock.data);
   const auto* previously=static_cast<const Color*>(old.data);
   const auto* now=static_cast<const Color*>(current.data);
   for(int y=2;y<H-2;y+=2)for(int x=2;x<WorldW-2;x+=2){
    const int idx=y*WorldW+x;
    if(isolated[idx].a!=255)continue;
    ++solid;
    before+=difference(isolated[idx],previously[idx])>12;
    after+=difference(isolated[idx],now[idx])>8;
   }
  }
  sides+=solid>1000&&after<solid*.012f;
  overpainted+=before;remaining+=after;rockPixels+=solid;
  for(auto image:{rock,old,current})if(image.data)UnloadImage(image);
 }
 log<<"Desert inspectable rock pixels: "<<rockPixels<<"; obscured by sand before / after: "<<overpainted<<'/'<<remaining<<"; sides: "<<sides<<"/4\n";
 check(sides==4&&overpainted>1000,"the inner mountain faces stay opaque in front of the sand apron on all four sides");
 game.player={70,low};game.time=2.2f;
 prepareLiveWorld();
 Image border=imageOf([]{desert_art::drawFoothillBoundary(false);});
 Image contact=imageOf([]{desert_art::drawFoothillBoundary();});
 Image playfield=marshReviewImage(target);
 int onWalkable=0,paintedToe=0,fullyVisible=0,shadedSand=0;
 if(border.data&&contact.data&&playfield.data){
  const auto* toe=static_cast<const Color*>(border.data);
  const auto* shadow=static_cast<const Color*>(contact.data);
  const auto* pixels=static_cast<const Color*>(playfield.data);
  const auto world=screenFlat({0,0});
  for(int y=1;y<H-1;y+=2)for(int x=1;x<WorldW-1;x+=2){
   const int index=y*WorldW+x;
   const Color rock=toe[index];
   shadedSand+=rock.a==0&&shadow[index].a>12&&shadow[index].a<190;
   if(rock.a==0)continue;
   const V tile{(x+.5f-world.x)/80+(y+.5f-world.y)/40,(world.x-x-.5f)/80+(y+.5f-world.y)/40};
   onWalkable+=tile.x>MapWalkMin+.15f&&tile.y>MapWalkMin+.15f&&tile.x<MapWalkMax-.15f&&tile.y<MapWalkMax-.15f;
   // The top and bottom screen gradients shade the entire world for the HUD.
   if(rock.a!=255||y<170||y>=680)continue;
   ++paintedToe;fullyVisible+=difference(rock,pixels[y*WorldW+x])<16;
  }
 }
 if(border.data)UnloadImage(border);
 if(contact.data)UnloadImage(contact);
 if(playfield.data)UnloadImage(playfield);
 log<<"Opaque foothill toe visible after the sand and weather: "<<fullyVisible<<'/'<<paintedToe<<"; intruding on terrain: "<<onWalkable<<'\n';
 check(paintedToe>2000&&fullyVisible>paintedToe*.90f&&onWalkable==0,
       "rock feet stay solid in the actual game render while respecting the walkable boundary");
 log<<"Contact shadow samples on sand: "<<shadedSand<<'\n';
 check(shadedSand>200,"the contact shadow falls onto the sand beyond the opaque rock silhouette");
 if(review&&*review)check(photo("Granica-Morza-Piaskow.png",{84,105,860,550}),"capture the corrected mountain boundary from gameplay");
 if(review&&*review){
  game.player={low,low};
  check(photo("Przejscie-w-narozniku.png",{84,123,860,490}),"capture the bend where two ranges meet");
 }

 const auto testArrow=[&](int angleIndex,Vector2 anchor,float mapSquash){
  const float angle=angleIndex*2*PI/16.f;
  game.animation.facingInitialized=true;game.animation.facingAngle=angle;
  game.animation.direction=directionAtScreenAngle(angle+PI*.5f);
  const Vector2 projected{std::cos(angle),std::sin(angle)*mapSquash*2};
  const float length=std::hypot(projected.x,projected.y);
  const Vector2 expected{projected.x/length,projected.y/length};
  Image frame=imageOf([]{minimap();});
  if(!frame.data)return false;
  const auto* pixels=static_cast<const Color*>(frame.data);
  int head=0,body=0,underHead=0,underBody=0,behind=0;
  for(int y=int(anchor.y)-10;y<=int(anchor.y)+10;++y)for(int x=int(anchor.x)-10;x<=int(anchor.x)+10;++x){
   const Color pixel=pixels[y*WorldW+x];
   const float dx=x+.5f-anchor.x,dy=y+.5f-anchor.y;
   const float forward=dx*expected.x+dy*expected.y;
   const float lateral=std::abs(-dx*expected.y+dy*expected.x);
   const bool ink=difference(pixel,rgb(255,235,174))<38;
   // Probe the interior of the arrowhead, beyond the narrow coverage band.
   const float wing=(6.2f-forward)*4.f/10.5f;
   if(lateral<wing-.39f&&forward>3.1f&&forward<5.55f){++underHead;head+=ink;}
   if(lateral<wing-.52f&&forward>-1.4f&&forward<=3.1f){++underBody;body+=ink;}
   behind+=ink&&forward<-4.6f&&lateral<.70f;
  }
  UnloadImage(frame);
  // The head is small enough that one of two probes can land on the
  // antialiased edge. The body and absence of ink behind it disambiguate it.
  const bool directionCorrect=head>0&&head*2>=underHead&&underBody>=9&&body==underBody&&behind==0;
  if(!directionCorrect)
   log<<"Arrow interior at "<<angleIndex<<": head "<<head<<'/'<<underHead<<" body "<<body<<'/'<<underBody<<" behind "<<behind<<'\n';
  return directionCorrect;
 };
 int headings=0;
 game.player={69,53};
 for(int i=0;i<16;++i)headings+=testArrow(i,fieldMinimapPoint(minimapRect(),game.player),48.f/78.f);
 if(review&&*review){
  game.animation.facingAngle=-PI*.75f;
  Image map=imageOf([]{minimap();});
  if(map.data){ImageCrop(&map,minimapRect());ExportImage(map,(out/"Strzalka-na-minimapie.png").string().c_str());UnloadImage(map);}
 }
 game.location=WorldLocation::MageTower;game.player={12,12};game.towerFloor=0;
 const Vector2 center{minimapRect().x+90,minimapRect().y+87};
 for(int i=0;i<16;i+=2)headings+=testArrow(i,center,.5f);
 log<<"Minimap arrow raster headings: "<<headings<<"/24\n";
 check(headings==24,"the rendered arrow follows the visible facing angle on field and tower maps");
 int narrowEdges=0;
 const auto markerTarget=LoadRenderTexture(40,40);
 if(markerTarget.id)for(float scale:{.78f,1.f,1.34f})for(int i=0;i<16;++i){
  const float angle=(i+.23f)*2*PI/16.f;
  const Vector2 anchor{14.35f,14.65f};
  BeginTextureMode(markerTarget);ClearBackground(BLANK);
  BeginMode2D({{0,0},{0,0},0,scale});
  minimap_marker::draw(anchor,{std::cos(angle),std::sin(angle)});
  EndMode2D();EndTextureMode();
  Image marker=LoadImageFromTexture(markerTarget.texture);
  if(!marker.data)continue;
  ImageFlipVertical(&marker);
  const auto* pixels=static_cast<const Color*>(marker.data);
  int opaque=0,edges=0,beyond=0;
  for(int y=0;y<40;++y)for(int x=0;x<40;++x){
   const auto alpha=pixels[y*40+x].a;
   opaque+=alpha==255;edges+=alpha>10&&alpha<245;
   beyond+=alpha>10&&std::hypot((x+.5f)/scale-anchor.x,(y+.5f)/scale-anchor.y)>7.98f;
  }
  UnloadImage(marker);
  narrowEdges+=opaque>=10&&edges>=7&&beyond==0;
 }
 if(markerTarget.id)UnloadRenderTexture(markerTarget);
 log<<"Compact minimap silhouettes with antialiased edges: "<<narrowEdges<<"/48\n";
 check(narrowEdges==48,"the compact arrow keeps both a solid center and a single softened edge across HUD scales");

 game=Game(12593);game.activateField(WorldLocation::Volcano);game.messageTime=0;
 check(volcano_art::bridgeBlend.id&&volcano_art::bridgeBlend.id!=rlGetShaderIdDefault(),"stone vaults and bridge transitions use the arch material");
 // Read both dry contours and the submerged join on bends of each river.
 // The floor is below the land, so the top of the foreground shelf must be
 // measured in the projected channel, not on the terrain above it.
 for(int river=0;river<2;river++){
  int samples=0,partial[2]{},gaps=0;
  for(float y:{14.f,41.f,67.f}){
   game.player={lavaCenter(river,y)-4.f,y};
   auto layer=imageOf([]{
    native_world::beginOpaqueFrame();volcano_art::flow(false);native_world::finishOpaqueBackground();
   });
   if(!layer.data){check(false,"read channel coverage");continue;}
   for(int step=-16;step<=16;step++){
    const float v=y+step/16.f,x=lavaCenter(river,v);
    auto base=screen({x-LavaHalfWidth,v}),lip=screen({x+LavaHalfWidth,v});
    base.y+=VolcanoRiverDepth;lip.y+=VolcanoRiverDepth;
    for(int side=0;side<2;side++){
     const Vector2 ray=side?Vector2{base.x-lip.x,base.y-lip.y}:Vector2{28,14+VolcanoRiverDepth};
     const Vector2 begin=side?lip:Vector2{base.x-ray.x,base.y-ray.y};
     const int span=int(std::hypot(ray.x,ray.y));
     for(int d=0;d<=span;d++){
      const float t=float(d)/span;
      const int a=GetImageColor(layer,int(begin.x+t*ray.x),int(begin.y+t*ray.y)).a;
      partial[side]+=a>5&&a<250;
      gaps+=d>=17&&a<250;
     }
    }
    samples++;
   }
   UnloadImage(layer);
  }
  log<<"Channel "<<river<<" sections "<<samples<<" translucent samples "<<partial[0]<<" "<<partial[1]<<" gaps "<<gaps<<'\n';
  check(samples==99&&!gaps&&partial[0]>0&&partial[1]>0&&partial[0]<3*samples&&partial[1]<3*samples,
        "both basalt edges are narrow and the lava meets the foot of the wall without gaps");
 }
 using namespace caldera_magma;
 std::array<std::array<int,10>,2> sections{};
 int within=0,airBurnouts=0,synchronized=0;
 for(const auto& vent:vents){
  const auto p=vent.source;
  const float relative=(p.y-volcano_art::BoundaryLow)/(volcano_art::BoundaryHigh-volcano_art::BoundaryLow);
  ++sections[vent.river][std::clamp(int(relative*10),0,9)];
  within+=relative>=0&&relative<=1&&std::abs(p.x-lavaCenter(vent.river,p.y))<1.6f&&awayFromDeck(vent.river,p.y);
  const float start=vent.period-vent.start;
  const auto launch=sample(vent,start+vent.seconds*.15f);
  const auto apex=sample(vent,start+vent.seconds*.57f);
  const auto burnout=sample(vent,start+vent.seconds*.985f);
  airBurnouts+=apex.rise>launch.rise&&burnout.rise>45&&burnout.width<apex.width*.27f&&burnout.opacity<.13f;
  const auto risingCore=sample(vent,start+.055f);
  const auto crest=sampleSplash(risingCore.age*vent.seconds);
  const auto wideningCore=sample(vent,start+.19f);
  const auto widening=sampleSplash(wideningCore.age*vent.seconds);
  const auto afterSplash=sample(vent,start+.35f);
  synchronized+=risingCore.rise>3&&crest.y>.8f&&crest.w>.85f&&widening.x>crest.x+.28f&&
               widening.y<crest.y&&sampleSplash(afterSplash.age*vent.seconds).w==0&&afterSplash.opacity>.80f;
 }
 int activeSections=0,dense=0,sparse=100;
 for(const auto& river:sections)for(int count:river){activeSections+=count>0;sparse=std::min(sparse,count);dense=std::max(dense,count);}
 log<<"Magma vents: "<<vents.size()<<"; river sections: "<<activeSections<<"/20; sparse to dense: "<<sparse<<" to "<<dense
    <<"; burnout above lava: "<<airBurnouts<<'\n';
 check(atlas.id&&atlas.width==336&&atlas.height==112&&within==int(vents.size())&&activeSections==20&&dense>sparse+1,
       "varied magma vents cover both channels from end to end and leave bridge decks clear");
 check(!vents.empty()&&airBurnouts==int(vents.size()),"every hot droplet shrinks and burns out above the lava");
 log<<"Synchronized lava splashes: "<<synchronized<<'/'<<vents.size()<<'\n';
 check(!vents.empty()&&synchronized==int(vents.size()),"surface splashes rise on launch, spread, then close while the magma core is still in the air");
 if(!vents.empty()){
  const auto nearBridge=[](const Vent& a){return std::abs(a.source.y-46.f)+a.river*60.f;};
  const auto& vent=*std::min_element(vents.begin(),vents.end(),[&](const Vent& a,const Vent& b){return nearBridge(a)<nearBridge(b);});
  game.player={vent.source.x-6.1f,vent.source.y+3.1f};
  const float start=vent.period-vent.start;
  game.time=start+vent.seconds*.48f;
  prepareLiveWorld();
  Image with=marshReviewImage(target);
  const auto asset=atlas;atlas={};
  Image plain=marshReviewImage(target);
  atlas=asset;
  int magmaPixels=0;
  if(with.data&&plain.data){
   const auto* before=static_cast<const Color*>(plain.data);
   const auto* after=static_cast<const Color*>(with.data);
   for(int i=0;i<WorldW*H;++i)magmaPixels+=difference(before[i],after[i])>36&&after[i].r>after[i].b+50;
  }
  log<<"Visible magma pixels from gameplay: "<<magmaPixels<<'\n';
  check(magmaPixels>35,"the gameplay renderer shows the painted hot cores above the canyon");
  if(with.data)UnloadImage(with);
  if(plain.data)UnloadImage(plain);
  game.time=start+.058f;
  const Vector2 splashAt=launchPoint(vent,screenFlat({0,0}));
  const auto crest=sampleSplash(.058f);
  Image burst=imageOf([&]{drawSurfaceSplash(vent,splashAt,crest);});
  Image lava=marshReviewImage(target);
  atlas={};Image clean=marshReviewImage(target);atlas=asset;
  int splashPixels=0,visibleSplash=0;
  if(burst.data&&lava.data&&clean.data){
   const auto* stamp=static_cast<const Color*>(burst.data);
   const auto* painted=static_cast<const Color*>(lava.data);
   const auto* base=static_cast<const Color*>(clean.data);
   for(int i=0;i<WorldW*H;++i)if(stamp[i].a>88){
    ++splashPixels;
    visibleSplash+=difference(painted[i],base[i])>36&&painted[i].r>painted[i].b+54;
   }
  }
  log<<"Surface splash pixels from gameplay: "<<visibleSplash<<'/'<<splashPixels<<'\n';
  check(splashPixels>80&&visibleSplash>24,"the colored launch splash reaches the actual river render and is distinct from the rising scoria");
  if(burst.data)UnloadImage(burst);
  if(lava.data)UnloadImage(lava);
  if(clean.data)UnloadImage(clean);
  if(review&&*review){
   int bestRiver=0,bestSection=0;
   for(int river=0;river<2;++river)for(int section=0;section<10;++section)
    if(sections[river][section]>sections[bestRiver][bestSection]){bestRiver=river;bestSection=section;}
   const float center=volcano_art::BoundaryLow+(bestSection+.5f)*(volcano_art::BoundaryHigh-volcano_art::BoundaryLow)/10.f;
   const auto atDensity=[&](const Vent& a){return std::abs(a.source.y-center)+std::abs(a.river-bestRiver)*180.f;};
   const auto& hot=*std::min_element(vents.begin(),vents.end(),[&](const Vent& a,const Vent& b){return atDensity(a)<atDensity(b);});
   game.player={hot.source.x-4.9f,hot.source.y+3.1f};
   const float clipStart=hot.period-hot.start;
   fs::create_directories(out/"magma-frames");
   const auto anchor=launchPoint(hot,screenFlat({0,0}));
   constexpr int width=460,height=288;
   const Rectangle region{std::clamp(anchor.x-width*.5f,0.f,float(WorldW-width)),
                          std::clamp(anchor.y-181.f,0.f,float(H-height)),width,height};
   const double began=GetTime();
   bool written=true;
   for(int frame=0;frame<78&&written;++frame){
    game.time=clipStart+frame/60.f;
    prepareLiveWorld();auto capture=marshReviewImage(target);
    if(!capture.data){written=false;break;}
    ImageCrop(&capture,region);
    written=ExportImage(capture,(out/"magma-frames"/TextFormat("%03d.png",frame)).string().c_str());UnloadImage(capture);
   }
   log<<"Magma render seconds: "<<GetTime()-began<<'\n';
   check(written,"export the gameplay spray and airborne burnouts");
  }
 }

 calderaDetailsQA(out,target,log,check);
 game.activateField(WorldLocation::Swamp);game.player={32.5f,98.5f};game.time=1.6f;game.messageTime=0;
 const Vector2 origin=screenFlat({0,0});
 Image flat=imageOf([]{marsh_art::ground(false,false);});
 Image relief=imageOf([]{marsh_art::ground(false,true);});
 int grass=0,deeper=0,water=0,waterChanges=0,path=0,pathChanges=0;
 if(flat.data&&relief.data){
  const auto* old=static_cast<const Color*>(flat.data);
  const auto* paint=static_cast<const Color*>(relief.data);
  for(int y=3;y<H-3;y+=3)for(int x=3;x<WorldW-3;x+=3){
   const V point{(x-origin.x)/80+(y-origin.y)/40,(origin.x-x)/80+(y-origin.y)/40};
   const float shore=marsh::shore(point),road=marsh::road(point);
   const int delta=difference(old[y*WorldW+x],paint[y*WorldW+x]);
   if(shore>2.65f&&road>2.55f){++grass;deeper+=delta>12;}
   if(shore<-2.55f){++water;waterChanges+=delta>0;}
   if(shore>1.75f&&road<.65f){++path;pathChanges+=delta>0;}
  }
  if(review&&*review){
   const Rectangle region{106,194,780,490};
   ImageCrop(&flat,region);ImageCrop(&relief,region);
   ExportImage(flat,(out/"Runo-przed.png").string().c_str());
   ExportImage(relief,(out/"Runo-po.png").string().c_str());
  }
 }
 if(flat.data)UnloadImage(flat);
 if(relief.data)UnloadImage(relief);
 log<<"Painted ground pixels: "<<deeper<<'/'<<grass<<"; lake changes: "<<waterChanges<<'/'<<water
    <<"; causeway core changes: "<<pathChanges<<'/'<<path<<'\n';
 check(marsh_art::peatReliefReady&&deeper>1500&&deeper>grass*.36f,"raised grass and moss add painted detail to the dry marsh terrain");
 check(water>1000&&path>100&&waterChanges==0&&pathChanges==0,"deep water and the centre of causeways retain their original material");
 if(review&&*review)check(photo("Runo-na-Mokradlach.png",{90,194,830,500}),"capture the detailed marsh floor in the game");
 // Verify the live marker raster, including the other fountain after a use.
 // Move away before reading the pixels so the hero arrow cannot hide a source.
 game=Game(12593);
 for(auto realm:{WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp}){
  game.activateField(realm);
  for(int used=0;used<=FountainCount;used++){
   game.player=game.inMarsh()?marsh::Arrival:game.inVolcano()?VolcanoArrival:DesertArrival;
   Image map=imageOf([]{minimap();});
   bool visible=map.data;
   for(int id=0;map.data&&id<FountainCount;id++){
    const auto p=fieldMinimapPoint(minimapRect(),game.fountains()[id]);
    const auto tint=id<used?Muted:id==0?Blue:rgb(238,123,123);
    const auto actual=GetImageColor(map,int(p.x),int(p.y));
    if(difference(actual,tint)>8){
     visible=false;
     log<<"Fountain marker mismatch realm "<<int(realm)<<" id "<<id<<" uses "<<used<<'\n';
    }
   }
   if(map.data)UnloadImage(map);
   check(visible,"mana and health markers reflect independent single uses on the active map");
   if(used<FountainCount){
    game.player=game.fountains()[used]+V{1.6f,0};
    game.hp=game.mana=1;
    check(game.useFountain(used),"the minimap scenario activates an unused fountain");
   }
  }
 }
 UnloadRenderTexture(target);
 game=saved;prepareCanvas(oldScale);
 return passed;
}
