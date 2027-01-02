#pragma once

inline bool runTowerSceneryQA(const char* review){
 const fs::path out=review&&*review?fs::path(review):fs::path("qa-tower-scenery");
 fs::create_directories(out);
 std::ofstream log(out/"tests.txt");
 bool passed=true;
 const auto check=[&](bool ok,const char* label){log<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';passed&=ok;log.flush();};
 check(IsWindowHidden()&&!audioSystem.available,"the game is hidden and the audio device stays closed");
 const Game saved=game;
 const float oldScale=renderScale;
 prepareCanvas(1.f);intro={};towerStory={};clearStoryMenus();welcome=paused=help=false;
 mouse={-9000,-9000};hovered={};
 const auto target=LoadRenderTexture(WorldW,H);
 if(!target.id)return false;
 const auto isolated=[&](auto draw){
  BeginTextureMode(target);ClearBackground(BLANK);
  native_world::beginOpaqueFrame();draw();native_world::finishOpaqueBackground();EndTextureMode();
  Image pixels=LoadImageFromTexture(target.texture);
  if(pixels.data)ImageFlipVertical(&pixels);
  return pixels;
 };
 const auto delta=[](Color a,Color b){return std::abs(int(a.r)-b.r)+std::abs(int(a.g)-b.g)+std::abs(int(a.b)-b.b);};
 const auto pixel=[](Image a,int x,int y){return static_cast<const Color*>(a.data)[y*a.width+x];};
 const auto save=[&](Image frame,Rectangle crop,const fs::path& path){
  if(!frame.data)return false;
  ImageCrop(&frame,crop);
  const bool written=ExportImage(frame,path.string().c_str());UnloadImage(frame);return written;
 };

 check(tower_balcony::effectsLoc>=0&&tower_balcony::riverLoc>=0&&
       tower_balcony::effects.width==1024&&tower_balcony::effects.height==768&&tower_balcony::valley.width==1354&&
       tower_balcony::kit.width==1254&&tower_balcony::stone.width==736,
       "the new sky plate and the painted effects are loaded by the real balcony draw path");
 float lastWidth=0;
 for(int k=0;k<=24;k++){
  const auto reveal=tower_balcony::viewProgress(towerBalconyPoint(2.85f+.34f*k));
  const auto box=tower_balcony::valleyWindow(reveal);
  check(box.width>lastWidth&&box.x>=0&&box.y>=0&&box.x+box.width<=tower_balcony::valley.width+.01f&&
        box.y+box.height<=tower_balcony::valley.height+.01f,"the rightward balcony walk continuously opens the valley");
  lastWidth=box.width;
 }
 bool solid=true;
 for(auto& object:towerFurnishings(0))if(object.type==3){
  for(int n=0;n<=40;n++){
   const V foot=object.pos+V{-1.36f,.035f}+V{2.39f,-.70f}*(n/40.f);
   solid&=!towerWalkable(foot,0)&&!towerWalkable(foot+V{.28f,.95f}*.94f,0);
  }
 }
 check(solid,"both posts and the full hearth front stay solid between contact samples");
 Image firstView=isolated([]{tower_balcony::panorama(.85f,false);});
 Image laterView=isolated([]{tower_balcony::panorama(3.42f,false);});
 int clouds=0,river=0,terrain=0,bridge=0,mist=0;
 if(firstView.data&&laterView.data){
  for(int y=12;y<H-9;y+=2)for(int x=5;x<WorldW-5;x+=2){
   const auto error=delta(pixel(firstView,x,y),pixel(laterView,x,y));
   if(y<130&&x>30)clouds+=error>11;
   if(y>=525&&x>407&&x<731)river+=error>6;
   if((y>174&&y<278)||(y>494&&x<310))terrain+=error!=0;
   if(y>305&&y<446&&x>360&&x<651)mist+=error>5;
   if(x>490&&x<530&&y>636&&y<645)bridge+=error!=0;
  }
 }
 for(auto frame:{firstView,laterView})if(frame.data)UnloadImage(frame);
 log<<"Changed cloud and water samples: "<<clouds<<", "<<river<<"; static terrain and bridge changes: "<<terrain<<", "<<bridge<<'\n';
 check(mist>800,"the fog drifts below the ridgeline");
 check(clouds>2200&&terrain==0,"clouds cross the sky without moving the mountains or valley walls");
 check(river>450&&bridge==0,"downstream reflections flow around the bend and stop at the old bridge silhouette");
 Image currentMap=LoadImageFromTexture(tower_balcony::effects);
 if(currentMap.data){
  const auto leftBend=pixel(currentMap,8+(744-420),164+(751-608));
  const auto rightBend=pixel(currentMap,8+(735-420),164+(715-608));
  const auto distance=pixel(currentMap,8+(722-420),164+(665-608));
  const auto foreground=pixel(currentMap,8+(710-420),164+(998-608));
  check(leftBend.a>100&&rightBend.a>100&&leftBend.b<110&&rightBend.b>135&&
        distance.a>100&&foreground.a>100&&distance.g<foreground.g,
        "the river flow field follows both bends with travel progressing toward the foreground");
  UnloadImage(currentMap);
 }else check(false,"read back the river flow field");
 const auto flight=[&](float time){
  Image frame=isolated([&]{tower_balcony::birds(time);});
  int count=0,xsum=0;
  if(frame.data){
   for(int y=160;y<360;++y)for(int x=15;x<WorldW-15;++x)if(pixel(frame,x,y).a>70){++count;xsum+=x;}
   UnloadImage(frame);
  }
  return Vector2{float(count),count?float(xsum)/count:0};
 };
 const auto birdStart=flight(.8f),birdEnd=flight(2.5f);
 log<<"Flock pixels at two instants: "<<birdStart.x<<", "<<birdEnd.x<<"; horizontal travel: "<<birdEnd.y-birdStart.y<<'\n';
 check(birdStart.x>65&&birdEnd.x>65&&birdEnd.y>birdStart.y+70.f,"banking silhouettes cross the valley with independently sampled wingbeats");

 const auto film=[&](const char* name,Rectangle crop,float first,int frames,float fps){
  const auto folder=out/name;fs::create_directories(folder);
  const double began=GetTime();bool complete=true;
  for(int i=0;i<frames&&complete;++i){
   game.time=first+i/fps;prepareLiveWorld();
   complete=save(marshReviewImage(target),crop,folder/TextFormat("%03d.png",i));
  }
  log<<"Render "<<name<<" seconds: "<<GetTime()-began<<'\n';
  return complete;
 };
 game=Game(12593);game.enterMageTower();game.messageTime=0;
 game.towerFloor=TowerBalconyFloor;game.player=towerBalconyPoint(10.7f,.18f);
 game.time=2.3f;prepareLiveWorld();renderScene();saveTexture(canvas,(out/"taras.png").string());
 if(review&&*review)check(film("dolina-klatki",{0,0,1050,855},.85f,78,26.f),"export the animated valley from the actual balcony in all three moving layers");

 game.towerFloor=0;game.player={12,12};game.time=.32f;game.messageTime=0;
 check(tower_hearth::ready(),"the hearth render uses the painted fire atlas and dedicated flame shader");
 const Vector2 testHearth{410,365};
 const auto aperture=tower_hearth::ApertureSlot;
 const auto fireRect=tower_hearth::flameBounds(testHearth);
 Image fuelMask=LoadImageFromTexture(tower_hearth::fuel);
 int spill=0,inner=0,stone=0;bool maskTest=fuelMask.data;
 for(float time:{.19f,1.02f,2.1f,3.54f}){
  Image frame=isolated([&]{tower_hearth::draw(testHearth,time);});
  maskTest&=frame.data!=nullptr;
  if(maskTest){
   for(int y=0;y<frame.height;++y)for(int x=0;x<frame.width;++x){
    if(pixel(frame,x,y).a<=3)continue;
    const int u=x-int(fireRect.x),v=y-int(fireRect.y);
    if(u<0||v<0||u>=int(fireRect.width)||v>=int(fireRect.height)){++spill;continue;}
    const int col=int(aperture.x)+2*u,row=int(aperture.y)+2*v;
    const int coverage=pixel(fuelMask,col,row).a+pixel(fuelMask,col+1,row).a+
                       pixel(fuelMask,col,row+1).a+pixel(fuelMask,col+1,row+1).a;
    if(!coverage)++spill;else ++inner;
    const float dx=x+.5f-testHearth.x+5;
    const float edge=-86+std::max(-.26f*dx,.72f*dx)+.015f*dx*dx;
    if(y+.5f-testHearth.y<edge||std::abs(dx)>33)++stone;
   }
  }
  if(frame.data)UnloadImage(frame);
 }
 if(fuelMask.data)UnloadImage(fuelMask);
 log<<"Fire coverage inside and outside the opening: "<<inner<<", "<<spill<<'\n';
 check(maskTest&&inner>1300&&spill==0,"all flames, logs, wall reflections and sparks stay within the traced stone opening");
 check(stone==0,"the flame tips and sparks clear the lower pointed stone arch");
 const auto hearth=screen(towerFurnishings(0)[6].pos);
 prepareLiveWorld();Image flameA=marshReviewImage(target);
 game.time=1.07f;prepareLiveWorld();Image flameB=marshReviewImage(target);
 int fireChanged=0,hot=0,strongMidFlame=0;
 if(flameA.data&&flameB.data)for(int yy=-102;yy<-11;++yy)for(int xx=-43;xx<36;++xx){
  const Color a=pixel(flameA,int(hearth.x)+xx,int(hearth.y)+yy);
  const Color b=pixel(flameB,int(hearth.x)+xx,int(hearth.y)+yy);
  const bool heated=std::max(int(a.r)-a.b,int(b.r)-b.b)>74;
  hot+=heated;fireChanged+=heated&&delta(a,b)>30;
  if(yy>=-73&&yy<-38&&a.r>157&&int(a.r)-a.b>106&&a.r>1.12f*a.g)++strongMidFlame;
 }
 for(auto frame:{flameA,flameB})if(frame.data)UnloadImage(frame);
 log<<"Hearth warm pixels and changed flame pixels: "<<hot<<", "<<fireChanged<<'\n';
 check(hot>150&&fireChanged>110,"real gameplay shows continuous changing flame lobes inside the stone hearth");
 log<<"Bright flame pixels across the middle of the hearth: "<<strongMidFlame<<'\n';
 check(strongMidFlame>580,"a broad bank of burning wood sustains flames across the middle of the opening");
 if(review&&*review)check(film("kominek-klatki",{hearth.x-112,hearth.y-192,237,226},.32f,78,26.f),
                          "export the wood, moving tongues and sparks from gameplay");

 const auto mage=screen(MagePosition);
 check(eldrin_art::paint.id&&eldrin_art::paint.height==416&&eldrin_art::paint.mipmaps>1,
       "Eldrin uses the painted high-density RGBA sprite and filtered mipmaps");
 // Exercise the same texture, pose and draw entry point as the gameplay models at source scale.
 const auto idleFrame=[&](bool trader,float time){return isolated([&]{
  if(trader)tower_furniture::drawSprite(tower_furniture::MerchantSprite,{576,720},2,WHITE,false,time);
  else eldrin_art::draw({445,578},1.f/eldrin_art::Scale,time,0,false);
 });};
 const auto changedRegion=[&](Image a,Image b,int left,int top,int right,int bottom){
  if(!a.data||!b.data)return -1;
  int changed=0;
  for(int y=top;y<bottom;++y)for(int x=left;x<right;++x){
   const auto before=pixel(a,x+320,y+180),after=pixel(b,x+320,y+180);
   changed+=delta(before,after)+std::abs(int(before.a)-after.a)>20;
  }
  return changed;
 };
 for(bool trader:{false,true}){
  const auto& rig=tower_idle_data::Eldrin;
  const float period=trader?miron_idle::Period:rig.period;
  const int samples=trader?miron_idle::Samples:rig.count;
  if(trader){
   float error=0;
   for(int f=0;f<samples;++f){
    const auto joints=miron_idle::pose(f/36.f);
    auto compare=[&](Vector2 a,Vector2 b){error=std::max(error,std::hypot(a.x-b.x,a.y-b.y));};
    for(const auto& j:joints){
     const Vector2 test{j.pivot.x+27,j.pivot.y-36};
     const auto end=j.forward(test);
     compare(j.inverse(end),test);
     error=std::max(error,std::abs(std::hypot(end.x-j.position.x,end.y-j.position.y)-45.f));
    }
    compare(joints[miron_idle::Coin].position,joints[miron_idle::Upper].forward(joints[miron_idle::Coin].pivot));
    compare(joints[miron_idle::Upper].position,joints[miron_idle::Coat].forward(joints[miron_idle::Upper].pivot));
    compare(joints[miron_idle::Head].position,joints[miron_idle::Coat].forward(joints[miron_idle::Head].pivot));
    compare(joints[miron_idle::BookSleeve].position,joints[miron_idle::BookSleeve].pivot);
   }
   check(miron_idle::sheet.id&&error<.001f,"Miron's cutouts retain their lengths, neck, shoulder, elbow and ledger contacts over the entire loop");
  }
  const float beat=period/(trader?13.2f:15.f);
  Image neutral=idleFrame(trader,0),inhale=idleFrame(trader,1.55f*beat);
  Image turn=idleFrame(trader,7.2f*beat),gesture=idleFrame(trader,(trader?7.4f:3.95f)*beat);
  Image loop=idleFrame(trader,period);
  if(trader){
   int probes=0,misses=0;
   const auto probe=[&](Image frame,float t){
    if(!frame.data)return;
    for(int y=265;y<571;y+=2)for(int x=160;x<347;x+=2){
     bool solid=true,empty=true;
     for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
      const int a=pixel(frame,320+x+dx,180+y+dy).a;
      solid&=a>=248;empty&=a<5;
     }
     if(!solid&&!empty)continue;
     const bool hit=miron_idle::contains({x+.5f,y+.5f},t);
     ++probes;misses+=solid!=hit;
    }
   };
   probe(neutral,0);probe(turn,7.2f*beat);probe(gesture,7.4f*beat);
   log<<"Trader silhouette mismatches / probes: "<<misses<<" / "<<probes<<'\n';
   check(probes>20000&&misses==0,"picking follows the actual painted trader through the raised-hand gesture");
  }
  const int chest=trader?changedRegion(neutral,inhale,210,337,295,382):changedRegion(neutral,inhale,115,147,189,194);
  const int face=trader?changedRegion(neutral,turn,230,282,281,331):changedRegion(neutral,turn,101,68,161,134);
  const int hand=trader?changedRegion(neutral,gesture,225,391,274,420):changedRegion(neutral,gesture,88,176,145,212);
  const int fixed=trader?changedRegion(neutral,gesture,179,456,319,565):
                changedRegion(neutral,gesture,45,240,65,355)+changedRegion(neutral,gesture,70,379,179,405);
  const int seam=trader?changedRegion(neutral,loop,162,261,342,579):changedRegion(neutral,loop,0,0,256,416);
  log<<(trader?"Miron":"Eldrin")<<" changed chest, face, gesture, fixed props and loop pixels: "
     <<chest<<", "<<face<<", "<<hand<<", "<<fixed<<", "<<seam<<'\n';
  check(chest>100&&face>100&&hand>60,trader?
        "Miron breathes, turns his head and lifts the coin hand in the runtime painting":
        "Eldrin breathes, glances and gestures with his free hand");
  check(fixed==0&&seam==0,trader?"the counter remains planted and Miron's loop closes exactly":
                                  "the staff and both boots stay planted and Eldrin's loop closes exactly");
  check(std::abs((samples-1)/period-36.f)<.001f,"both painted idle cycles play back at the authored 36 samples per second");
  const auto span=[&](int x,int y,bool horizontal){
   const auto col=std::find(rig.x,rig.x+rig.cols,x),row=std::find(rig.y,rig.y+rig.rows,y);
   if(!trader&&(col==rig.x+rig.cols||row==rig.y+rig.rows))return 0.f;
   const int i=int(row-rig.y)*rig.cols+int(col-rig.x);
   float low=10000,high=-10000;
   for(int f=0;f<samples-1;++f){
    const float clock=period*f/(samples-1);
    const auto part=y==301?miron_idle::Head:y==354?miron_idle::Coat:miron_idle::Coin;
    const auto p=trader?miron_idle::pose(clock)[part].forward({float(x),float(y)}):tower_idle::pose(rig,clock).points[i];
    const float v=horizontal?p.x:p.y;low=std::min(low,v);high=std::max(high,v);
   }
   return (high-low)*(trader?.5f:eldrin_art::Scale);
  };
  const float glance=trader?span(252,301,true):span(139,77,true);
  const float breath=trader?span(252,354,false):span(139,171,false);
  const float accent=trader?span(264,401,false):span(121,197,false);
  log<<(trader?"Miron":"Eldrin")<<" gameplay travel in pixels (gaze, chest, hand): "
     <<glance<<", "<<breath<<", "<<accent<<'\n';
  if(trader)check(glance>6&&breath>3.5f&&accent>6.f,"Miron's features visibly travel several pixels at normal gameplay size");
  else check(glance>.8f&&glance<2&&breath>.8f&&breath<2&&accent>.8f&&accent<2&&span(91,395,false)==0,
             "Eldrin keeps small deliberate movements and grounded feet even in close-up");
  for(auto image:{neutral,inhale,turn,gesture,loop})if(image.data)UnloadImage(image);
 }
 const Vector2 testMage{430,320};
 {
  const auto& hall=tower_idle_data::HallEldrin;
  auto travel=[&](int x,int y,bool horizontal){
   const int i=int(std::find(hall.x,hall.x+hall.cols,x)-hall.x)+
       hall.cols*int(std::find(hall.y,hall.y+hall.rows,y)-hall.y);
   float lo=1000,hi=-1000;
   for(int f=0;f<hall.count-1;++f){
    const auto p=tower_idle::pose(hall,f/36.f).points[i];
    const float v=horizontal?p.x:p.y;
    lo=std::min(lo,v);hi=std::max(hi,v);
   }
   return (hi-lo)*eldrin_art::Scale*eldrin_art::WorldSize;
  };
  check(travel(139,77,true)>2&&travel(139,171,false)>2&&travel(121,197,false)>2,
        "Eldrin gestures by several pixels at the actual hall scale");
  check(travel(91,395,false)==0&&travel(42,197,true)==0,"hall gesture fixes boots and staff in place");
 }
 Image contact=isolated([&]{eldrin_art::drawContact(testMage,1.f);});
 int bearing=0;
 if(contact.data&&!eldrin_art::opacity.empty()){
  for(auto art:eldrin_art::Contacts){
   const auto at=eldrin_art::contactPoint(testMage,1.f,art);
   const auto core=eldrin_art::opacity[(int(art.y)-2)*eldrin_art::paint.width+int(art.x)];
   if(core>=128&&std::abs(at.y-testMage.y)<3.f&&pixel(contact,int(at.x),int(at.y)).a>110)++bearing;
  }
 }
 if(contact.data)UnloadImage(contact);
 log<<"Eldrin contact points aligned with the sprite and the floor: "<<bearing<<'\n';
 check(bearing==3,"each sole and the staff tip touch their own floor shadow");
 int picked=0,transparent=0;
 for(int y=-112;y<-17;y+=3)for(int x=-46;x<32;x+=3){
  const Vector2 p{mage.x+x,mage.y+y};
  const auto hit=pickWorld(p);
  picked+=hit.kind==HoverKind::Mage;
  transparent+=!eldrin_art::contains(mage,p,game.time)&&hit.kind==HoverKind::Mage;
 }
 log<<"Eldrin clickable silhouette points: "<<picked<<"; outside his painted mask: "<<transparent<<'\n';
 check(picked>165&&transparent==0&&game.mageReachable(),"the actual Eldrin silhouette, staff and normal conversation range retain picking");
 game.time=1.6f;prepareLiveWorld();
 if(review&&*review)check(save(marshReviewImage(target),{mage.x-81,mage.y-148,183,187},out/"Eldrin-w-wiezy.png"),
                          "export the new Eldrin from the playable arrival hall");
 if(review&&*review)check(film("Eldrin-klatki",{mage.x-55,mage.y-139,115,151},0,int(std::lround(20*tower_idle_data::Eldrin.period)),20),
                          "capture the entire Eldrin idle from the playable room");
 if(review&&*review){
  const V visitor=game.player;game.player=MagePosition+V{-3,3};game.time=1.72f;renderScene();
  Image labeled=LoadImageFromTexture(canvas.texture);if(labeled.data)ImageFlipVertical(&labeled);
  const auto actor=screen(MagePosition);
  check(save(labeled,{actor.x-88,actor.y-171,180,197},out/"Eldrin-podpis.png"),
        "capture the mentor and his raised nameplate in the arrival hall");
  game.player=visitor;
 }
 check(talkToMage()&&towerStory.active(),"Eldrin still opens the native dialogue");
 towerStory={};
 if(review&&*review){
  game.towerFloor=MerchantFloor;game.player=MerchantPosition+V{-2.8f,1.3f};
  prepareLiveWorld();const auto stall=screen(MerchantPosition);
  check(save(marshReviewImage(target),{stall.x-87,stall.y-173,184,215},out/"Miron-w-pracowni.png"),
        "export the painted trader, his ledger and grounded stall from the alchemy floor");
  check(film("Miron-klatki",{stall.x-58,stall.y-145,118,169},0,int(std::lround(20*miron_idle::Period)),20),
        "capture the entire Miron idle at his trading counter");
  game.player=MerchantPosition+V{-3,3};prepareLiveWorld();renderScene();
  Image labeled=LoadImageFromTexture(canvas.texture);if(labeled.data)ImageFlipVertical(&labeled);
  const auto actor=screen(MerchantPosition);
  check(save(labeled,{actor.x-91,actor.y-207,184,233},out/"Miron-podpis.png"),
        "capture Miron with the actual two-line nameplate clear of the body");
 }

 Image trees=LoadImage(marsh_art::SceneryPath);
 int livingPixels=0,oldMatte=0,cacheAlphaErrors=-1,coldRim=0,softPixels=0;
 if(trees.data){
  ImageFormat(&trees,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const auto box=marsh_art::SceneryCells[0];
  for(int y=int(box.y);y<box.y+box.height;++y)for(int x=int(box.x);x<box.x+box.width;++x){
   const auto paint=pixel(trees,x,y);
   if(paint.a<=24)continue;
   ++livingPixels;
   oldMatte+=paint.b>std::min(.64f*paint.g+4,.79f*paint.r+4);
  }
  marsh_art::seatScenery(trees,0,1);
  Image cached=LoadImageFromTexture(propArt[MarshPropStart].texture);
  if(cached.data&&cached.width==int(box.width)&&cached.height==int(box.height)){
   cacheAlphaErrors=0;
   ImageFlipVertical(&cached);
   for(int y=0;y<cached.height;++y)for(int x=0;x<cached.width;++x){
    const auto source=pixel(trees,int(box.x)+x,int(box.y)+y);
    const auto baked=pixel(cached,x,y);
    cacheAlphaErrors+=std::abs(int(source.a)-baked.a)>1;
    if(source.a>20&&source.a<250){++softPixels;coldRim+=baked.b>.64f*baked.g+3;}
   }
  }else cacheAlphaErrors=-1;
  if(cached.data)UnloadImage(cached);
  UnloadImage(trees);
 }
 log<<"Visible samples from the retouched willow and cool contamination: "<<livingPixels<<", "<<oldMatte<<'\n';
 check(livingPixels>46000&&oldMatte==0,"no cool matte survives in the painted willow, including opaque highlights and cutout holes");
 log<<"Willow translucent pixels and mismatched or cold cached pixels: "<<softPixels<<", "<<cacheAlphaErrors<<", "<<coldRim<<'\n';
 check(softPixels>500&&cacheAlphaErrors==0&&coldRim==0,"the cached willow preserves soft edges without blue halos");
 game.activateField(WorldLocation::Swamp);game.time=2.1f;game.messageTime=0;
 if(review&&*review){
  for(V water:{V{51,73},V{116,98}}){
   V bank=water;
   for(int step=1;step<24&&marsh::shore(bank)<.6f;++step)bank=water+V{float(step),0};
   game.player=bank;prepareLiveWorld();
   auto p=screenFlat(water);
   const float x=std::clamp(p.x-190.f,0.f,float(WorldW-380)),y=std::clamp(p.y-120.f,0.f,float(H-240));
   check(save(marshReviewImage(target),{x,y,380,240},out/(water.x<80?"Jezioro-z-mgla.png":"Jeziorko-bez-mgly.png")),
         "capture a playable marsh water surface from the bank");
  }
 }
 const Prop* willow=nullptr;
 for(const auto& prop:game.props)if(prop.type==MarshPropStart&&(!willow||distance(prop.pos,marsh::Arrival)<distance(willow->pos,marsh::Arrival)))
  willow=&prop;
 if(review&&*review&&willow){
  game.player=willow->pos+V{1.8f,1.4f};prepareLiveWorld();
  const Vector2 root=screen(willow->pos);
  check(save(marshReviewImage(target),{root.x-151,root.y-264,311,312},out/"Wierzba-na-Mokradlach.png"),
        "export the repaired willow against live marsh ground");
 }
 if(willow){
  game.player=willow->pos+V{1.8f,1.4f};prepareLiveWorld();
  int affected=0,cool=0;
  for(float zoom:{.82f,1.f,1.36f}){
   Image border=isolated([&]{
    const auto root=screen(willow->pos);
    BeginMode2D({root,root,0,zoom});
    drawPropTexture(*willow,propArt[MarshPropStart].texture,false,WHITE);
    EndMode2D();
   });
   if(!border.data)continue;
   for(int y=0;y<border.height;++y)for(int x=0;x<border.width;++x){
    const auto sample=pixel(border,x,y);
    if(sample.a<32)continue;
    ++affected;cool+=sample.b>std::min(.69f*sample.g+4,.83f*sample.r+4);
   }
   UnloadImage(border);
  }
  log<<"Willow premultiplied samples and remaining cool edges at three scales: "<<affected<<", "<<cool<<'\n';
  check(affected>25000&&cool==0,"the live willow blends cleanly at three scales without a blue or gray edge");
 }
 UnloadRenderTexture(target);game=saved;prepareCanvas(oldScale);
 return passed;
}
