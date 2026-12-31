#pragma once
#include "tower_balcony_art.hpp"
#include "dawn_paint.hpp"
Color towerAccent(int floor){const Color colors[]={Gold,rgb(157,183,214),rgb(137,207,143),rgb(184,139,248),rgb(118,189,247)};return colors[std::clamp(floor,0,4)];}
std::array<RenderTexture2D,TowerFloorCount> towerFloorArt{};
Texture2D towerWall{};
constexpr float TowerWallLeft=-409,TowerWallTop=-510;
constexpr float TowerWallWidth=554,TowerWallHeight=480;
float towerWallFoot(float x){
 float u=x/(TowerRadius*56.5685f);
 return 4-TowerRadius*28.2843f*std::sqrt(std::max(0.f,1-u*u));
}
bool drawTowerWall(Vector2 center,bool balcony){
 if(!towerWall.id)return false;
 const float width=balcony?TowerWallWidth:-TowerWallLeft;
 const float sourceWidth=towerWall.width*width/TowerWallWidth;
 const float sourceHeight=float(towerWall.height);
 const float top=center.y+TowerWallTop;
 DrawTexturePro(towerWall,{0,0,sourceWidth,sourceHeight},
                {center.x+TowerWallLeft,top,width,TowerWallHeight},{},0,WHITE);
 if(!balcony){
  // The opposite half follows the same curved floor and ends in the same pilaster.
  DrawTexturePro(towerWall,{0,0,-sourceWidth,sourceHeight},
                 {center.x,top,width,TowerWallHeight},{},0,WHITE);
 }
 return true;
}
// Both runners use the eight-point rose from the stained glass.
// All inlays are generated once on the same plane as the flagstones.
void towerRug(Vector2 c,int floor,Color silk){
 const auto cloth=floor==0?rgb(95,44,41):rgb(43,54,78);
 diamond(c.x,c.y+2,180,90,Fade(rgb(27,22,32),.58f));
 diamond(c.x,c.y,178,89,cloth);
 const auto point=[&](float a,float r){
  return Vector2{c.x+std::cos(a)*r,c.y+std::sin(a)*r*.5f};
 };
 for(float r:{173.f,167.f,149.f,145.f}){
  for(int i=0;i<4;i++)DrawLineEx(point(i*PI/2,r),point((i+1)*PI/2,r),1,Fade(silk,r==167.f?.69f:.35f));
 }
 for(int i=0;i<4;i++){
  const auto a=point(i*PI/2,158),b=point((i+1)*PI/2,158);
  for(int j=0;j<12;j++){
   const float f=j/12.f;
   diamond(a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f,4.2f,2.1f,Fade(silk,j%3?.38f:.7f));
  }
  const auto pin=point(i*PI/2,111);
  diamond(pin.x,pin.y,12,6,Fade(silk,.34f));
  diamond(pin.x,pin.y,8,4,cloth);
  diamond(pin.x,pin.y,4,2,Fade(silk,.71f));
 }
 for(int i=0;i<8;i++){
  const float a=i*PI/4;
  const auto tip=point(a,i%2?66.f:94.f);
  const auto flank=point(a+PI/8,31);
  DrawTriangle(c,flank,tip,Fade(silk,.29f));
  DrawTriangle(c,tip,point(a-PI/8,31),Fade(silk,.13f));
  DrawLineEx(tip,flank,1,Fade(silk,.52f));
  DrawLineEx(tip,point(a-PI/8,31),1,Fade(silk,.52f));
 }
 for(float r:{25.f,39.f,54.f,58.f})ellipseOutline(c.x,c.y,r,r*.5f,Fade(silk,.36f));
 diamond(c.x,c.y,17,8.5f,Fade(silk,.67f));
 diamond(c.x,c.y,12,6,cloth);
 diamond(c.x,c.y,7,3.5f,Fade(silk,.78f));
}
void drawTowerGround(Vector2 c,int floor){
 float rx=TowerRadius*56.5685f,ry=TowerRadius*28.2843f;Color accent=towerAccent(floor);
 ellipse(c.x,c.y+24,rx+17,ry+15,rgb(12,12,25));ellipse(c.x,c.y+13,rx+10,ry+8,rgb(55,45,72));
 ellipse(c.x,c.y,rx+8,ry+4,shade(accent,.7f));ellipse(c.x,c.y,rx,ry,rgb(70,64,87));
 const Color tones[]={rgb(89,71,69),rgb(62,73,88),rgb(59,82,70),rgb(67,55,92),rgb(50,69,93)};
 for(int x=5;x<=19;x++)for(int y=5;y<=19;y++){
  if(distance({float(x),float(y)},TowerCenter)>TowerRadius-.75f)continue;
  float px=c.x+(x-y)*40,py=c.y+(x+y-24)*20;unsigned h=Game::hash(x,y);
  diamond(px,py,39.5f,19.7f,shade(tones[floor],.91f+(h%20)*.01f));line(px-38,py,px,py-19,Fade(accent,.13f));
 }
 for(int ring=0;ring<3;ring++)ellipseOutline(c.x,c.y,rx-12-ring*6,ry-6-ring*3,Fade(accent,.35f-ring*.07f));
 if(floor==0||floor==1){
  towerRug(c,floor,accent);
 }else if(floor==2){
  ellipseOutline(c.x,c.y,90,45,Fade(accent,.4f));for(int i=0;i<6;i++){float a=i*PI/3;diamond(c.x+std::cos(a)*79,c.y+std::sin(a)*40,7,10,Fade(accent,.5f));}
 }else{
  ellipseOutline(c.x,c.y,126,63,Fade(accent,.6f));ellipseOutline(c.x,c.y,113,56,Fade(accent,.3f));
  for(int i=0;i<16;i++){float a=i*PI/8;intro_art::star(c.x+std::cos(a)*115,c.y+std::sin(a)*57,3,accent);if(i%2==0)line(c.x+std::cos(a)*103,c.y+std::sin(a)*51,c.x+std::cos(a+PI*.5f)*103,c.y+std::sin(a+PI*.5f)*51,Fade(accent,.14f));}
 }
}
void makeTowerRoomArt(){
 tower_balcony::load();
 dawn_finale::loadPaint();
 towerWall=LoadTexture("assets/sprites/tower-observatory-wall.png");
 if(towerWall.id)SetTextureFilter(towerWall,TEXTURE_FILTER_BILINEAR);
 for(int i=0;i<TowerFloorCount;i++){
  towerFloorArt[i]=render_targets::colorOnly(1024,600);BeginTextureMode(towerFloorArt[i]);
  ClearBackground(BLANK);drawTowerGround({512,300},i);EndTextureMode();
  SetTextureFilter(towerFloorArt[i].texture,TEXTURE_FILTER_BILINEAR);
 }
}
void unloadTowerRoomArt(){
 tower_balcony::unload();
 dawn_finale::unloadPaint();
 if(towerWall.id)UnloadTexture(towerWall);
 towerWall={};
 for(auto& target:towerFloorArt)if(target.id)UnloadRenderTexture(target);
}
void drawTowerStairs(int direction){
 Vector2 p=screen(towerStairBase(direction));bool hover=hovered.kind==HoverKind::TowerStair&&hovered.index==direction;
 tower_stairs::draw(direction,p,hover);
}
