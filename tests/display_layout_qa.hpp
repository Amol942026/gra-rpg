#pragma once
using LayoutButtonCallback=void (*)(GLFWwindow*,int,int,int);
extern "C" LayoutButtonCallback glfwSetMouseButtonCallback(GLFWwindow*,LayoutButtonCallback);
// Exercise the full frame without rescaling a 16:10 screenshot. No monitor mode
// changes or cursor warps, including on machines smaller than the test cases.
template<class Check,class Start>
void displayLayoutChecks(const fs::path& out,Check check,Start start){
 const auto centerOf=[](Rectangle r){return Vector2{r.x+r.width*.5f,r.y+r.height*.5f};};
 const auto finish=reinterpret_cast<void(*)()>(glfwGetProcAddress("glFinish"));
 std::ofstream timing(out/"display-ms.tsv");
 timing<<"width\theight\tscene\tcompleted_ms\n";
 auto frame=[&](const std::string& tag){
  renderScene();finish();
  const double begin=GetTime();renderScene();finish();
  timing<<canvas.texture.width<<'\t'<<canvas.texture.height<<'\t'<<tag<<'\t'<<(GetTime()-begin)*1000<<'\n';
  Image im=LoadImageFromTexture(canvas.texture);ImageFlipVertical(&im);
  check(im.data&&im.width==displayLayout.width&&im.height==displayLayout.height,"native frame "+tag);
  if(!im.data)return;
  auto lit=[&](int x,int y){const auto c=GetImageColor(im,x,y);return c.r+c.g+c.b>8;};
  int left=0,right=0,top=0,bottom=0;
  for(int y=0;y<im.height;++y){left+=lit(0,y);right+=lit(im.width-1,y);}
  for(int x=0;x<im.width;++x){top+=lit(x,0);bottom+=lit(x,im.height-1);}
  check(std::min(left,right)>im.height*.97&&std::min(top,bottom)>im.width*.97,"all edges filled "+tag);
  check(ExportImage(im,(out/(tag+".png")).string().c_str()),"export "+tag);
  UnloadImage(im);
 };
 struct Size {int x,y;};
 for(auto size:{Size{1920,1080},Size{1366,768},Size{2560,1080},Size{1280,960},Size{1440,900}}){
  start();graphicsQuality.select({});nativeWorldRendering=false;
  prepareDisplay(size.x,size.y);
  const std::string tag=std::to_string(size.x)+"x"+std::to_string(size.y);
  const float zoom=std::min(float(size.x)/1440,float(size.y)/900);
  check(renderScale==zoom&&WorldW>=1050&&WorldH>=900&&canvas.texture.width==size.x&&canvas.texture.height==size.y,"uniform fit "+tag);
  for(float dpi:{1.f,1.25f,1.5f,2.f}){
   viewport={0,0,size.x/dpi,size.y/dpi};
   auto point=[&](Vector2 p){return pointerToGame({p.x*zoom/dpi,p.y*zoom/dpi});};
   const auto option=centerOf(menuRowRect(2));
   mouse=point({option.x+panelOrigin().x,option.y+panelOrigin().y});
   {PanelPointer local(mouse);check(inside(menuRowRect(2)),"centered menu hit "+tag);}
   welcome=false;
   bool bag=true;
   for(int i=0;i<BagSize;i++){
    mouse=point(centerOf(bagRect(i)));const auto slot=hoverSlot();
    bag&=slot.place==Place::Bag&&slot.index==i;
   }
   check(bag&&bagRect(BagSize-1).x>WorldW&&bagRect(BagSize-1).x+57<size.x/zoom,"all backpack hits at right "+tag);
   check(!worldPointerAllowed(point(centerOf(minimapRect())))&&!worldPointerAllowed(point(centerOf(actionRect(1))))&&
         !worldPointerAllowed(point(centerOf(equipRect(0))))&&worldPointerAllowed(point({5,400}))&&
         worldPointerAllowed(point({WorldW-5.f,400})),"HUD excludes clicks while outer world remains playable "+tag);
   const V tile=game.player+V{2,-2};
   check(distance(tile,toWorld(point(screen(tile))))<.06f,"terrain projection and aiming "+tag);
   welcome=true;
  }
  viewport={0,0,float(size.x),float(size.y)};mouse={};
  if(size.x==1920||size.x==2560)frame("title-"+tag);
  welcome=false;
  const auto hero=screen(game.player);
  check(std::abs(hero.x-WorldW*.5f)<1&&std::abs(hero.y-WorldH*.5f+22)<1,"camera center "+tag);
  frame("forest-"+tag);
  graphicsQuality.select({graphics::Mode::High,true});graphicsQuality.scaleStep=3;
  renderScene();
  check(lastWorldScale>0&&lastWorldScale<renderScale&&std::abs(worldCanvas.texture.width-WorldW*lastWorldScale)<1.01f&&
        std::abs(worldCanvas.texture.height-WorldH*lastWorldScale)<1.01f,"uniform low resolution world "+tag);
  graphicsQuality.select({});
 }
 // A real drop at the marsh bank used to fail when the centre of its
 // screen pixel fell on blocked ground. Use the actual drag handlers.
 start();prepareDisplay(1440,900);welcome=false;
 game.activateField(WorldLocation::Swamp);
 game.player={60.27464294f,26.12509537f};
 const V bank{60.27464294f,24.89509583f};
 mouse=screen(bank);
 check(game.canDropAt(bank)&&!game.canDropAt(toWorld(mouse)),"marsh bank partially covers the clicked pixel");
 game.bag[19]=item(Kind::Mana);
 const int dropId=game.nextGround;
 beginDrag({Place::Bag,19});finishDrag();
 const bool dropped=game.bag[19].empty()&&!game.ground.empty()&&game.ground.back().id==dropId;
 check(dropped,"dragging a potion onto exposed ground at the bank succeeds");
 if(dropped){
  const auto at=game.ground.back().pos;
  const auto shown=screen(at);
  check(game.canDropAt(at)&&shown.x==mouse.x&&shown.y==mouse.y&&game.transfer({Place::Ground,dropId},{Place::Bag,19}),
        "bank drop stays under the cursor and can be retrieved");
 }
 mouse=screen(game.player+V{2.8f,0});beginDrag({Place::Bag,19});finishDrag();
 check(game.bag[19].kind==Kind::Mana&&game.nextGround==dropId+1,"the corrected pointer cannot extend pickup range");
 start();prepareDisplay(1920,1080);welcome=false;
 intro.phase=IntroPhase::Dialogue;intro.revealed=true;intro.line=1;
 frame("dialogue-wide");intro={};
 for(auto area:{WorldLocation::Desert,WorldLocation::Volcano,WorldLocation::Swamp,WorldLocation::Ridge}){
  game.activateField(area);
  if(game.inDesert())game.player=DesertOasis+V{0,-4};
  if(game.inVolcano())game.player={32,44};
  if(game.inMarsh())game.player={32.5f,98.5f};
  if(game.inRidge())game.player=ridge::BridgeA;
  frame(game.inDesert()?"desert-wide":game.inVolcano()?"caldera-wide":game.inMarsh()?"swamp-wide":"bridge-west");
 }
 game.player=ridge::BridgeB;frame("bridge-east");
 const V forward=normalized(ridge::BridgeB-ridge::BridgeA);
 game.player=ridge::BridgeA-forward*1.95f;frame("approach-west");
 for(const auto& post:ridge::bridgePosts()){
  const Vector2 a=screen(ridge::BridgeA),b=screen(ridge::BridgeB),q=screen(post.center);
  const float u=(post.x-ridge::BridgePostX)/ridge::BridgePostSpan;
  check(std::abs(q.x-(a.x+(b.x-a.x)*u))<1.6f&&std::abs(q.y-(a.y+(b.y-a.y)*u+(post.footRow-ridge::BridgeDeckRow)*ridge::BridgeArtHeight))<1.6f&&
        !game.walkable(post.center),"physical post coincides with the painted footing");
 }
 game.enterMageTower();game.towerFloor=4;frame("tower-wide");
 openStats();frame("stats-wide");check(pausedWorldCache.ready,"frozen frame fits wide view");
 start();welcome=false;openPauseMenu();frame("pause-wide");
 // Exercise the final GPU copy and raylib event callbacks on a real wide
 // framebuffer. These callbacks affect only the hidden process.
 const int oldWidth=GetScreenWidth(),oldHeight=GetScreenHeight();
 start();SetWindowSize(1600,900);PollInputEvents();refreshDisplayLayout();
 check(presentationViewport.x==0&&presentationViewport.y==0&&presentationViewport.width==GetRenderWidth()&&
       presentationViewport.height==GetRenderHeight()&&WorldW>BaseWorldW,"wide native framebuffer without margins");
 renderScene();BeginDrawing();presentCanvas();
 Image presented=presentedImage();
 const auto lit=[&](int x){
  const auto color=GetImageColor(presented,x,presented.height/2);
  return color.r+color.g+color.b>8;
 };
 check(presented.data&&lit(0)&&lit(presented.width-1),"actual left and right backbuffer pixels are painted");
 UnloadImage(presented);EndDrawing();
 auto* window=glfwGetCurrentContext();
 const auto move=glfwSetCursorPosCallback(window,nullptr);glfwSetCursorPosCallback(window,move);
 const auto button=glfwSetMouseButtonCallback(window,nullptr);glfwSetMouseButtonCallback(window,button);
 const auto focus=glfwSetWindowFocusCallback(window,nullptr);glfwSetWindowFocusCallback(window,focus);
 check(move&&button&&focus,"input callbacks available");
 if(move&&button&&focus){
  auto press=[&](Vector2 p){
   move(window,p.x*renderScale*GetScreenWidth()/GetRenderWidth(),p.y*renderScale*GetScreenHeight()/GetRenderHeight());
   refreshDisplayLayout();focus(window,1);button(window,0,1,0);input(.016f);
   button(window,0,0,0);PollInputEvents();
  };
  auto menuClick=[&]{
   const auto options=menuRowRect(2);
   press({options.x+options.width-10+panelOrigin().x,options.y+options.height*.5f+panelOrigin().y});
  };
  menuClick();
  check(welcome&&menuPage==MenuPage::Options,"wide title options use presented right edge");
  start();welcome=false;openPauseMenu();menuClick();
  check(paused&&menuPage==MenuPage::Options,"wide pause options use presented right edge");
  start();welcome=false;press(centerOf(statsButton()));
  check(statsOpen,"wide gameplay routes a click to character statistics");
  double x,y;glfwGetCursorPos(window,&x,&y);move(window,x,y);
 }
 start();SetWindowSize(oldWidth,oldHeight);PollInputEvents();refreshDisplayLayout();
 check(IsWindowHidden()&&!audioSystem.available,"aspect checks stayed hidden and silent");
}
