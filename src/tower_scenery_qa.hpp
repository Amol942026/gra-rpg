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

 check(tower_balcony::effectsLoc>=0&&tower_balcony::effects.width==1024&&tower_balcony::valley.width==1050,
       "the new sky plate and the painted effects are loaded by the real balcony draw path");
 Image firstView=isolated([]{tower_balcony::panorama(.85f,false);});
 Image laterView=isolated([]{tower_balcony::panorama(3.42f,false);});
 int clouds=0,river=0,terrain=0,bridge=0;
 if(firstView.data&&laterView.data){
  for(int y=12;y<H-9;y+=2)for(int x=5;x<WorldW-5;x+=2){
   const auto error=delta(pixel(firstView,x,y),pixel(laterView,x,y));
   if(y<130&&x>30)clouds+=error>11;
   if(y>=525&&x>407&&x<731)river+=error>6;
   if((y>174&&y<480)||(y>493&&x<350))terrain+=error!=0;
   if(x>512&&x<551&&std::abs(y-(663.f+.23f*(x-509)))<3.f)bridge+=error!=0;
  }
 }
 for(auto frame:{firstView,laterView})if(frame.data)UnloadImage(frame);
 log<<"Changed cloud and water samples: "<<clouds<<", "<<river<<"; static terrain and bridge changes: "<<terrain<<", "<<bridge<<'\n';
 check(clouds>2200&&terrain==0,"clouds cross the sky without moving the mountains or valley walls");
 check(river>450&&bridge==0,"downstream reflections flow around the bend and stop at the old bridge silhouette");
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
 if(review&&*review)check(film("dolina-klatki",{0,0,1050,855},.85f,78,26.f),"export the animated valley from the actual balcony in all three moving layers");

 game.towerFloor=0;game.player={12,12};game.time=.32f;game.messageTime=0;
 check(tower_hearth::ready()&&tower_hearth::fuel.width==576,"the hearth render uses the painted fire atlas and dedicated flame shader");
 const auto hearth=screen(towerFurnishings(0)[6].pos);
 prepareLiveWorld();Image flameA=marshReviewImage(target);
 game.time=1.07f;prepareLiveWorld();Image flameB=marshReviewImage(target);
 int fireChanged=0,hot=0;
 if(flameA.data&&flameB.data)for(int yy=-102;yy<-11;++yy)for(int xx=-43;xx<36;++xx){
  const Color a=pixel(flameA,int(hearth.x)+xx,int(hearth.y)+yy);
  const Color b=pixel(flameB,int(hearth.x)+xx,int(hearth.y)+yy);
  const bool heated=std::max(int(a.r)-a.b,int(b.r)-b.b)>74;
  hot+=heated;fireChanged+=heated&&delta(a,b)>30;
 }
 for(auto frame:{flameA,flameB})if(frame.data)UnloadImage(frame);
 log<<"Hearth warm pixels and changed flame pixels: "<<hot<<", "<<fireChanged<<'\n';
 check(hot>150&&fireChanged>110,"real gameplay shows continuous changing flame lobes inside the stone hearth");
 if(review&&*review)check(film("kominek-klatki",{hearth.x-112,hearth.y-192,237,226},.32f,78,26.f),
                          "export the wood, moving tongues and sparks from gameplay");

 const auto mage=screen(MagePosition);
 check(eldrin_art::paint.id&&eldrin_art::paint.height==416&&eldrin_art::paint.mipmaps>1,
       "Eldrin uses the painted high-density RGBA sprite and filtered mipmaps");
 int picked=0,transparent=0;
 for(int y=-112;y<-17;y+=3)for(int x=-46;x<32;x+=3){
  const Vector2 p{mage.x+x,mage.y+y};
  const auto hit=pickWorld(p);
  picked+=hit.kind==HoverKind::Mage;
  transparent+=!eldrin_art::contains(mage,p)&&hit.kind==HoverKind::Mage;
 }
 log<<"Eldrin clickable silhouette points: "<<picked<<"; outside his painted mask: "<<transparent<<'\n';
 check(picked>165&&transparent==0&&game.mageReachable(),"the actual Eldrin silhouette, staff and normal conversation range retain picking");
 game.time=1.6f;prepareLiveWorld();
 if(review&&*review)check(save(marshReviewImage(target),{mage.x-81,mage.y-148,183,187},out/"Eldrin-w-wiezy.png"),
                          "export the new Eldrin from the playable arrival hall");
 check(talkToMage()&&towerStory.active(),"Eldrin still opens the native dialogue");
 towerStory={};

 Image trees=LoadImage(marsh_art::SceneryPath);
 int cooled=0,opacityChanges=0;
 if(trees.data){
  ImageFormat(&trees,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const auto box=marsh_art::SceneryCells[0];
  Image before=ImageCopy(trees);
  marsh_art::cleanWillowEdge(trees);
  for(int y=int(box.y);y<box.y+box.height;++y)for(int x=int(box.x);x<box.x+box.width;++x){
   const auto original=pixel(before,x,y),retouch=pixel(trees,x,y);
   opacityChanges+=original.a!=retouch.a;
   cooled+=original.a>20&&original.b>retouch.b+4;
  }
  UnloadImage(before);UnloadImage(trees);
 }
 log<<"Willow visible fringe pixels corrected: "<<cooled<<"; altered alpha pixels: "<<opacityChanges<<'\n';
 check(cooled>400&&opacityChanges==0,"the willow loses the cool matte without cutting branches or narrowing the canopy");
 game.activateField(WorldLocation::Swamp);game.time=2.1f;game.messageTime=0;
 const Prop* willow=nullptr;
 for(const auto& prop:game.props)if(prop.type==MarshPropStart&&(!willow||distance(prop.pos,marsh::Arrival)<distance(willow->pos,marsh::Arrival)))
  willow=&prop;
 if(review&&*review&&willow){
  game.player=willow->pos+V{1.8f,1.4f};prepareLiveWorld();
  const Vector2 root=screen(willow->pos);
  check(save(marshReviewImage(target),{root.x-151,root.y-264,311,312},out/"Wierzba-na-Mokradlach.png"),
        "export the repaired willow against live marsh ground");
 }
 UnloadRenderTexture(target);game=saved;prepareCanvas(oldScale);
 return passed;
}
