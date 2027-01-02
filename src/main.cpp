#include "raylib.h"
#include "rlgl.h"
#include <cstdint>
#include "render_targets.hpp"
#include "native_world.hpp"
#include "minimap_marker.hpp"
#include "game.hpp"
#include "play_clock.hpp"
#include "story_context.hpp"
#include "inventory_click.hpp"
#include "intro_story.hpp"
#include "tower_story.hpp"
#ifndef EMBERFALL_PLAYER_BUILD
#include "developer_mode.hpp"
#endif
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <numeric>
#include <sstream>
#include "typography.hpp"
#include "startup_log.hpp"
#include "startup_shaders.hpp"
#include "screenshot_writer.hpp"
#include "audio.hpp"
#include "game_cursor.hpp"
using namespace ember;
#ifdef EMBERFALL_PLAYER_BUILD
constexpr bool PlayerBuild=true;
#else
constexpr bool PlayerBuild=false;
#endif
namespace fs=std::filesystem;
#include "display_layout.hpp"
const Color Ink{15,23,25,255},Panel{20,29,31,255},Card{27,38,40,255},Line{52,65,63,255},Gold{224,192,128,255},Text{239,241,230,255},Muted{175,195,188,255},Green{105,176,136,255},Blue{104,167,202,255};
Typography typography;float renderScale=1;RenderTexture2D canvas{},terrain,worldCanvas{};Texture2D minimapTerrain{};std::array<RenderTexture2D,PropTypeCount> propArt;Game game;
PlayClock playClock;
constexpr int TerrainWidth=MapSize*80+200,TerrainHeight=MapSize*40+300,TerrainOriginX=TerrainWidth/2;
// Keep the enlarged maps within an 8192 texture limit and near the old cache
// budget. Geometry, hit tests and UVs retain full world coordinates.
// Keep the expanded cache inside the 8192px limit of the integrated GPU class.
constexpr float TerrainBakeScale=.69f;
constexpr int TerrainCacheWidth=int(TerrainWidth*TerrainBakeScale),TerrainCacheHeight=int(TerrainHeight*TerrainBakeScale);
AudioSystem audioSystem;
IntroSequence intro;
TowerSequence towerStory;
#include "performance.hpp"
#include "graphics_quality.hpp"
#include "render_timer.hpp"
graphics::Controller graphicsQuality;
bool developerActive=false,developerMenuOpen=false,nativeWorldRendering=false;int developerSelection=0;std::string developerError;
void drawDeveloperUi();
namespace scarab_wave_art { inline void load(); inline void unload(); }
void drawDeveloperSummonHud();
bool developerSummonHudHit(Vector2 point);
bool clickDeveloperSummonHud();
Vector2 mouse{};Slot dragging{};bool paused=false,help=false,welcome=true;int nearbyPage=0,corpsePage=0,corpsePageOwner=-1;float scale=1;Rectangle viewport{};
InventoryClicks inventoryClicks;
bool weaponWheelOpen=false;
void invalidatePausedWorld();
bool statsOpen=false,spellBookOpen=false,spellLessonOpen=false;std::string spellBookNotice;Attributes statDraft{};int draftForLevel=-1;
 bool skillsOpen=false;SkillRanks skillDraft{};int skillDraftLevel=-1,quickPickerSlot=-1;
 void openSkills();bool clickSkills();bool confirmSkills();void drawSkillsMenu();
Color rgb(int r,int g,int b,int a=255){return{(unsigned char)r,(unsigned char)g,(unsigned char)b,(unsigned char)a};}
Color shade(Color c,float s){return rgb(std::clamp(int(c.r*s),0,255),std::clamp(int(c.g*s),0,255),std::clamp(int(c.b*s),0,255),c.a);}
void rect(float x,float y,float w,float h,Color c){DrawRectangleRec({x,y,w,h},c);}
void line(float x,float y,float x2,float y2,Color c,float width=1){DrawLineEx({x,y},{x2,y2},width,c);}
void ellipse(float x,float y,float rx,float ry,Color c){rlPushMatrix();rlTranslatef(x,y,0);DrawEllipse(0,0,rx,ry,c);rlPopMatrix();}
void ellipseOutline(float x,float y,float rx,float ry,Color c){rlPushMatrix();rlTranslatef(x,y,0);DrawEllipseLines(0,0,rx,ry,c);rlPopMatrix();}
void poly(std::initializer_list<Vector2> points,Color c){const Vector2* v=points.begin(); // raylib triangles are counterclockwise in screen space
 for(size_t i=1;i+1<points.size();i++){Vector2 a=v[0],b=v[i],d=v[i+1];float cross=(b.x-a.x)*(d.y-a.y)-(b.y-a.y)*(d.x-a.x);if(cross>0)std::swap(b,d);DrawTriangle(a,b,d,c);}}
void diamond(float x,float y,float rx,float ry,Color c){poly({{x,y-ry},{x+rx,y},{x,y+ry},{x-rx,y}},c);}
float fontSize(float size,bool title){return title?size:std::max(15.f,size);}
void txt(std::string s,float x,float y,float size,Color c=Text,bool title=false){typography.draw(s,x,y,fontSize(size,title),c,title);}
float textWidth(std::string s,float size,bool title=false){return typography.width(s,fontSize(size,title),title);}
void clip(float x,float y,float w,float h){BeginScissorMode(int(std::round(x*renderScale)),int(std::round(y*renderScale)),int(std::round(w*renderScale)),int(std::round(h*renderScale)));}
void center(std::string s,float x,float y,float size,Color c=Text,bool title=false){txt(s,x-textWidth(s,size,title)/2,y,size,c,title);}
bool inside(Rectangle r){return CheckCollisionPointRec(mouse,r);}
// A one-unit stroke can miss every pixel centre at 720p. Cover at
// least one physical pixel while keeping the control and hit box fixed.
void uiFrameBorder(Rectangle r,float width,Color color){
 DrawRectangleLinesEx(r,std::max(width,1.f/renderScale),color);
}
void panel(Rectangle r,Color c=Panel){DrawRectangleRec(r,c);uiFrameBorder(r,1,Line);}
Color rarity(Rarity r){switch(r){case Rarity::Common:return WHITE;case Rarity::Rare:return rgb(88,170,255);case Rarity::VeryRare:return rgb(255,220,76);case Rarity::ExtremelyRare:return rgb(194,112,255);}return WHITE;}
Color rarity(Item value){return rarity(itemRarity(value));}
Vector2 cameraPixels(){
 // All projections during a pass share the exact same camera. Inputs also
 // cover teleports, edits in developer mode and a change of render target.
 static V previous{};
 static WorldLocation realm=WorldLocation::Forest;
 static float factor=-1;
 static Vector2 result{};
 if(factor==renderScale&&realm==game.location&&previous.x==game.player.x&&previous.y==game.player.y)return result;
 previous=game.player;realm=game.location;factor=renderScale;
 // Ease the framing up the last terrace on approach. The full span of an
 // airborne guardian fits above the hero without tracking individual flaps.
 double lift=terrain_height::pixels(game.location,game.player)*.35;
 if(game.inRidge()){
  const V offset=game.player-ridge::Arena;
  lift+=150*(1-ridge::stairBlend(100,484,ridge::dot(offset,offset)));
 }
 return result={float(std::round((double(game.player.x)-game.player.y)*40*renderScale)),
         float(std::round(((double(game.player.x)+game.player.y)*20-lift)*renderScale))};
}
bool flatGroundProjection=false;
Vector2 screenFlat(V p){
 Vector2 camera=cameraPixels();return {float((std::round(WorldW*.5*renderScale)+std::round((double(p.x)-p.y)*40*renderScale)-camera.x)/renderScale),
 float((std::round(double(cameraRow())*renderScale)+std::round((double(p.x)+p.y)*20*renderScale)-camera.y)/renderScale)};
}
Vector2 screen(V p){
 // Quantize anchors in physical pixels before subtracting the camera. Static
 // geometry keeps exactly the same sampling phase as the camera moves.
 Vector2 camera=cameraPixels();
 return {float((std::round(WorldW*.5*renderScale)+std::round((double(p.x)-p.y)*40*renderScale)-camera.x)/renderScale),
         float((std::round(double(cameraRow())*renderScale)+std::round(((double(p.x)+p.y)*20-(flatGroundProjection?0:terrain_height::pixels(game.location,p)))*renderScale)-camera.y)/renderScale)};
}
Vector2 fractionalActorAnchor(V pos,Vector2 snapped){
 // Keep static scenery pixel-aligned, while a moving animal and its shadow
 // share the continuous remainder of their world anchor at the native scale.
 const double x=(double(pos.x)-pos.y)*40*renderScale;
 const double y=((double(pos.x)+pos.y)*20-(flatGroundProjection?0:terrain_height::pixels(game.location,pos)))*renderScale;
 return {snapped.x+float((x-std::round(x))/renderScale),snapped.y+float((y-std::round(y))/renderScale)};
}
// Living actors move between pixel centers. Keep the same fractional anchor
// for the colored silhouette, pointer test and ground projection.
Vector2 livingEnemyScreen(const Enemy& e){return fractionalActorAnchor(e.pos,screen(e.pos));}
#include "combat_markers.hpp"
V toWorld(Vector2 p){
 Vector2 camera=cameraPixels();
 double x=(double(p.x)*renderScale-std::round(WorldW*.5*renderScale)+camera.x)/(40*renderScale),
        y=(double(p.y)*renderScale-std::round(double(cameraRow())*renderScale)+camera.y)/(20*renderScale);
 if(game.inRidge()&&!flatGroundProjection){
  const double k=terrain_height::PixelsPerUnit/20.;
  y=(y+k*(.023*x+3.623))/(1+.012*k);
  const V base{float((x+y)*.5),float((y-x)*.5)};
  const bool stairs=base.x>=27&&base.x<=65&&base.y>=62&&base.y<=106;
  const bool bridge=base.x>=52&&base.x<=74&&base.y>=60&&base.y<=80;
  if(stairs||bridge){
   double lo=y-(bridge?ridge::BridgeSag/20.:0.),hi=y+(stairs?ridge::stairRise(1)/20.+.2:0.);
   for(int i=0;i<15;i++){
    const double m=(lo+hi)*.5;
    const V at{float((x+m)*.5),float((m-x)*.5)};
    if((m-y)*(20+.012*terrain_height::PixelsPerUnit)<ridge::surfaceLift(at))lo=m;else hi=m;
   }
   y=(lo+hi)*.5;
  }
  return {float((x+y)*.5),float((y-x)*.5)};
 }
 // A monotone ray/height-field intersection replaces the flat inverse. This
 // keeps aiming, tile hover and item placement on the raised surface.
 double low=y,high=y+terrain_height::MaxPixels/20+1;
 if(!flatGroundProjection&&!game.inTower())for(int i=0;i<23;i++){
  double middle=(low+high)*.5;V at{float((x+middle)/2),float((middle-x)/2)};
  if(middle-terrain_height::pixels(game.location,at)/20<y)low=middle;else high=middle;
 }
 else high=low;
 y=(low+high)*.5;return {float((x+y)/2),float((y-x)/2)};
}
// The cursor can straddle the bank and the pickup radius. If its centre
// misses, find a legal point in the same rendered pixel, only on release.
V dropPositionAt(Vector2 pointer){
 // Decode the release at the camera that drew the ground. Leave that
 // view before testing range and obstacles against the live player.
 V center;
 { PlayClock::View view(playClock,game,PlayClock::Pass::Pointer);center=toWorld(pointer); }
 if(game.canDropAt(center))return center;
 const Vector2 pixel=screen(center);
 const float edge=.5f/renderScale;
 const V corners[]={toWorld({pixel.x-edge,pixel.y-edge}),toWorld({pixel.x+edge,pixel.y-edge}),
                    toWorld({pixel.x+edge,pixel.y+edge}),toWorld({pixel.x-edge,pixel.y+edge})};
 // Clip against the same circle as canDropAt. Shrinking it can discard
 // the only accessible sliver of a pixel tangent to the drop range.
 constexpr float radius=Game::DropRange;
 for(int side=0;side<4;side++){
  const V a=corners[side],b=corners[(side+1)%4];
  const float first=segmentCircle(a,b-a,game.player,radius);
  const float last=1-segmentCircle(b,a-b,game.player,radius);
  if(first>last)continue;
  for(int n=0;n<=16;n++){
   V at=a+(b-a)*(first+(last-first)*(n/16.f));
   // A clipped endpoint may round to the outside of the circle. Search
   // inward along this edge before skipping a narrow gap by an obstacle.
   if((n==0||n==16)&&distance(at,game.player)>radius){
    V inside=a+(b-a)*((first+last)*.5f);
    for(int k=0;k<12;k++){
     const V mid=(at+inside)*.5f;
     if(distance(mid,game.player)<=radius)inside=mid;else at=mid;
    }
    at=inside;
   }
   if(!game.canDropAt(at))continue;
   // Refine toward the cursor. Reproject to check the curved terrain.
   V blocked=center;
   for(int i=0;i<16;i++){
    const V mid=(blocked+at)*.5f;
    if((mid.x==at.x&&mid.y==at.y)||(mid.x==blocked.x&&mid.y==blocked.y))break;
    if(game.canDropAt(mid))at=mid;else blocked=mid;
   }
   const auto projected=screen(at);
   if(projected.x==pixel.x&&projected.y==pixel.y)return at;
  }
 }
 return center;
}
#include "bag_scroll.hpp"
constexpr float ProfileRise=57.f;
Rectangle portraitRect(){return {extraWidth()+1080,68-ProfileRise,63,68};}
Rectangle equipRect(int i){return{extraWidth()+1080.f+(i%3)*109,211.f+(i/3)*50,98,44};}
std::vector<int> nearby(){std::vector<int> a;for(auto&g:game.ground)if(game.groundVisible(g)&&!g.value.empty()&&distance(g.pos,game.player)<=2.5f)a.push_back(g.id);return a;}
constexpr int LootWidth=57,LootHeight=44;
Rectangle lootRect(int i){return{extraWidth()+1080.f+(i%5)*65,620,LootWidth,LootHeight};}
// Keep the original slot IDs for drags, double clicks and saves. Only
// remove fully empty rows from the list of pages the player can select.
struct CorpseRows {
 std::array<int,(CorpseLootSize+4)/5> first{};
 int count=0;
};
CorpseRows corpseRows(){
 CorpseRows rows;
 if(const auto* body=game.findCorpse(game.openedCorpse)){
  for(int start=0;start<CorpseLootSize;start+=5){
   for(int i=start;i<std::min(start+5,CorpseLootSize);++i)if(!body->loot[i].empty()){
    rows.first[rows.count++]=start;break;
   }
  }
 }
 rows.count=std::max(1,rows.count);
 return rows;
}
int corpsePages(){return corpseRows().count;}
CorpseRows syncCorpsePage(){
 if(corpsePageOwner!=game.openedCorpse){corpsePageOwner=game.openedCorpse;corpsePage=0;}
 auto rows=corpseRows();
 corpsePage=std::clamp(corpsePage,0,rows.count-1);
 return rows;
}
Rectangle lootPageRect(){return {extraWidth()+1286,668,117,25};}
float lootPageMid(){
 const auto r=lootPageRect();
 return r.x+r.width*.5f;
}
Rectangle corpseCloseRect(){return{extraWidth()+1375,590,27,25};}
Rectangle takeAllLootRect(){return{extraWidth()+1080,668,154,27};}
constexpr float JournalPadding=21.f;
Rectangle journalRect(){return {16,WorldH-147.f,314,131};}
float actionBarLeft(){
 const auto journal=journalRect();
 constexpr float span=225+4*72+65;
 return (journal.x+journal.width+WorldW-span)*.5f;
}
Rectangle skillActionRect(int i){return {actionBarLeft()+i*72,WorldH-101.f,65,63};}
constexpr float ProgressionButtonsY=312.f;
Rectangle skillsButton(){return {extraWidth()+1080,ProgressionButtonsY,146,29};}
Rectangle actionRect(int i){return{actionBarLeft()+225+i*72,WorldH-101.f,65,63};}
constexpr float NoticeFont=19;
struct NoticeLayout { Rectangle box;std::vector<std::string> lines; };
NoticeLayout noticeLayout(){
 const float limit=std::min(884.f,WorldW-72.f);
 NoticeLayout out{};
 float width=0;
 for(size_t start=0;start<game.message.size();){
  size_t end=game.message.size();
  while(textWidth(game.message.substr(start,end-start),NoticeFont)>limit){
   auto space=game.message.rfind(' ',end-1);
   if(space==std::string::npos||space<=start)break;
   end=space;
  }
  out.lines.push_back(game.message.substr(start,end-start));
  width=std::max(width,textWidth(out.lines.back(),NoticeFont));
  start=end+1;
 }
 width+=36;
 const float height=14+24.f*out.lines.size();
 out.box={(WorldW-width)*.5f,journalRect().y-10-height,width,height};
 return out;
}
Rectangle messageRect(){return noticeLayout().box;}
#include "audio_ui.hpp"
#include "display_ui.hpp"
constexpr float MinimapRadius=13.f;
Rectangle minimapRect(){return {WorldW-198.f,16,180,155};}
bool overMinimap(Vector2 p){
 const Rectangle r=minimapRect();
 if(!CheckCollisionPointRec(p,r))return false;
 const float dx=p.x-std::clamp(p.x,r.x+MinimapRadius,r.x+r.width-MinimapRadius);
 const float dy=p.y-std::clamp(p.y,r.y+MinimapRadius,r.y+r.height-MinimapRadius);
 return dx*dx+dy*dy<=MinimapRadius*MinimapRadius;
}
struct MinimapPan {
 bool held=false,moved=false,manual=false;
 int trackingZoom=0;
 V tracked{};
 Vector2 press{},previous{},offset{};
 WorldLocation realm=WorldLocation::Forest;
 int floor=0;
 V player{};
 bool current()const{return realm==game.location&&floor==game.towerFloor;}
} minimapPan;
int weaponWheelHit(Vector2 point);
enum class HoverKind { None, Enemy, Prop, Ground, Corpse, Forage, Mage, TowerObject, TowerStair, Chest, Fountain, Shrine };
struct WorldHover { bool tileValid=false; V tile{}; HoverKind kind=HoverKind::None; int index=-1; };
struct NearbyEntry {Slot slot{};WorldHover target{};};
std::vector<NearbyEntry> nearbyEntries(){
 // Keep the order and page count the player saw, including while rolling.
 // Transfers still check reach against the completed simulation tick.
 PlayClock::View view(playClock,game,PlayClock::Pass::Pointer);
 std::vector<NearbyEntry> entries;
 for(int id:nearby())entries.push_back({{Place::Ground,id},{}});
 if(game.inTower())return entries;
 for(const auto& plant:game.forage)if(!plant.value.empty()&&distance(plant.pos,game.player)<=2.5f)
  entries.push_back({{Place::Forage,plant.id},{}});
 for(const auto& chest:game.chests)if(chest.location==game.location&&distance(chest.pos,game.player)<=ChestUseRange)
  entries.push_back({{},{false,chest.pos,HoverKind::Chest,chest.id}});
 // One stable slot per creature. A killing blow changes the card in place.
 for(const auto& enemy:game.enemies)if(distance(enemy.pos,game.player)<=2.5f)
  entries.push_back({{},{false,enemy.pos,enemy.alive?HoverKind::Enemy:HoverKind::Corpse,enemy.id}});
 return entries;
}
int nearbyPages(size_t count){return std::max(1,(int(count)+4)/5);}
void changeLootPage(int delta){
 if(game.openedChest>=0)return;
 const bool body=game.openedCorpse>=0;
 const int pages=body?syncCorpsePage().count:nearbyPages(nearbyEntries().size());
 int& page=body?corpsePage:nearbyPage;
 const int next=std::clamp(std::clamp(page,0,pages-1)+delta,0,pages-1);
 if(next!=page)inventoryClicks.clear();
 page=next;
}
NearbyEntry nearbyUnderPointer(){
 if(game.openedCorpse>=0||game.openedChest>=0||!inside({extraWidth()+1080,620,317,44}))return {};
 const auto entries=nearbyEntries();
 const int first=5*std::clamp(nearbyPage,0,nearbyPages(entries.size())-1);
 for(int i=0;i<5&&first+i<int(entries.size());i++)if(inside(lootRect(i)))return entries[first+i];
 return {};
}
struct DrawObject { float depth; int type,index; };
constexpr int MarshRootPatchDrawType=17;
constexpr int ShardBoltDrawType=24;
WorldHover hovered{};
WorldHover pickWorld(Vector2 point);
bool centeredPanelOpen();
bool inventoryInputAllowed();
bool gameplayInputAllowed();
bool worldPointerAllowed(Vector2 point);
bool talkToMage();
WorldHover nearestTowerTarget();
bool useTowerTarget(WorldHover hit);bool nearestTowerInteraction();bool towerPanelInput(float dt);void drawTowerPanel();void closeTowerPanel();
bool towerPanelOpen=false;int towerPanelObject=-1,towerPage=0;
void openMerchantSelection();bool clickMerchantPanel(double now=GetTime());void drawMerchantPanel();
Slot worldItemSlot(const WorldHover& hit){
 if(hit.kind==HoverKind::Ground)return{Place::Ground,hit.index};
 if(hit.kind==HoverKind::Forage)return{Place::Forage,hit.index};
 return {};
}
Slot hoverSlot(WorldHover* picked=nullptr){
 if(weaponWheelOpen){int sector=weaponWheelHit(mouse);if(sector>=0)return game.weaponSource(sector);}
 for(int i=0;i<BagSize;i++)if(inside(bagRect(i)))return{Place::Bag,bagIndex(i)};for(int i=0;i<EquipSize;i++)if(inside(equipRect(i)))return{Place::Equip,i};
 if(game.findChest(game.openedChest)){for(int i=0;i<ChestLootSize;i++)if(inside(lootRect(i)))return{Place::Chest,i,game.openedChest};}
 else if(game.findCorpse(game.openedCorpse)){
  const auto rows=syncCorpsePage();
  for(int i=0;i<5;i++)if(inside(lootRect(i)))return{Place::Corpse,rows.first[corpsePage]+i,game.openedCorpse};
 }
 else if(auto entry=nearbyUnderPointer();entry.slot.place!=Place::None)return entry.slot;
 const WorldHover hit=pickWorld(mouse);
 if(picked)*picked=hit;
 return worldItemSlot(hit);
}
void icon(Item,float,float,float,float,bool);
#include "stack_picker.hpp"
void beginDrag(Slot s){Item* p=game.get(s);if(!p||p->empty())return;game.cancelBow();if(game.reachable(s))dragging=s;else game.say("Podejdź bliżej, aby podnieść przedmiot.");}
bool stowingGear(Slot dest){return dragging.place==Place::Equip&&dest.place==Place::Bag;}
void finishDrag(){
 if(dragging.place==Place::None)return;
 if(weaponWheelOpen&&weaponWheelHit(mouse)>=0){game.bindWeapon(dragging,weaponWheelHit(mouse));dragging={};return;}
 Slot dest=hoverSlot();
 if(dest.place!=dragging.place||dest.index!=dragging.index||dest.owner!=dragging.owner)inventoryClicks.clear();
 if(dest.place!=Place::None){
  // Dropping worn gear anywhere in the pack means "take it off".
  // Keep explicit swaps for bag-to-gear and bag-to-bag drags.
  if(stack_picker::request(dragging,dest)){dragging={};return;}
  // Dragging a weapon over a pile must not silently pick up the whole
  // pile in exchange. Leave the two items separately retrievable.
  if(dest.place==Place::Ground&&(dragging.place==Place::Bag||dragging.place==Place::Equip)){
   if(const auto* pile=game.get(dest);pile&&pile->count>1&&stackable(pile->kind)){
    if(game.reachable(dest)){
     const auto at=std::find_if(game.ground.begin(),game.ground.end(),[&](const Ground& g){return g.id==dest.index;});
     if(at!=game.ground.end())game.drop(dragging,at->pos);
    }else game.say("Podejdź bliżej, aby odłożyć przedmiot.");
    dragging={};return;
   }
  }
  const bool moved=stowingGear(dest)?game.quickTransfer(dragging):game.transfer(dragging,dest);
  if(moved&&weaponWheelOpen)invalidatePausedWorld();
 }else if(worldPointerAllowed(mouse)){
  if(dragging.place==Place::Corpse||dragging.place==Place::Forage||dragging.place==Place::Chest)game.say("Przeciągnij łup do plecaka.");
  else{
   const V position=dropPositionAt(mouse);
   if(!stack_picker::request(dragging,{},position))game.drop(dragging,position);
  }
 }
 dragging={};
}
#include "equipment_art.hpp"
#include "spell_art.hpp"
void icon(Item i,float x,float y,float s=1,float alpha=1,bool rarityMark=true){
 auto C=[alpha](Color c){return Fade(c,alpha*c.a/255.f);};Color edge=C(rgb(12,19,22)),steel=C(rgb(172,195,192)),light=C(rgb(226,233,210)),wood=C(rgb(121,80,46)),gold=C(Gold),tint=C(rarity(i));
 auto R=[&](float a,float b,float w,float h,Color c){rect(x+a*s,y+b*s,w*s,h*s,c);};
 auto L=[&](float a,float b,float d,float e,Color c,float w){line(x+a*s,y+b*s,x+d*s,y+e*s,c,w*s);};
 auto P=[&](std::initializer_list<Vector2> vs,Color c){std::vector<Vector2> p;for(auto v:vs)p.push_back({x+v.x*s,y+v.y*s});for(size_t j=1;j+1<p.size();j++){Vector2 a=p[0],b=p[j],d=p[j+1];if((b.x-a.x)*(d.y-a.y)-(b.y-a.y)*(d.x-a.x)>0)std::swap(b,d);DrawTriangle(a,b,d,c);}};
 if(i.empty())return;
 if(inventory_icons::draw(i,x,y,s,alpha,renderScale)){
  if(rarityMark&&itemRarity(i)!=Rarity::Common&&!specialArrow(i.kind))DrawCircleV({x+18*s,y-17*s},2.5f*s,tint);
  return;
 }
 auto gearLook=gearAppearance(i);
 if(gearLook.present()){
  wood=C(equipment_art::color(gearLook.paint.secondary));steel=C(equipment_art::color(gearLook.paint.primary));gold=C(equipment_art::color(gearLook.paint.trim));
 }
 if(itemRarity(i)!=Rarity::Common)ellipse(x,y+1*s,18*s,18*s,C(Fade(tint,.09f)));
 switch(archetype(i.kind)){
 case Kind::ScorpionSting:P({{-12,14},{-5,11},{-8,3},{-7,-8},{2,-17},{10,-15},{3,-8},{0,2},{4,10},{-4,16}},C(rgb(203,147,71)));L(-6,4,-5,-7,light,1.3f);P({{3,-12},{16,-7},{6,-19}},C(rgb(89,58,37)));break;
 case Kind::ScarabShell:ellipse(x,y,15*s,18*s,C(rgb(53,113,113)));ellipse(x-4*s,y-3*s,9*s,14*s,C(rgb(79,155,143)));L(0,-16,0,17,gold,2);for(int n=0;n<4;n++){L(-12,-10+n*6,0,-7+n*6,gold,.8f);L(0,-7+n*6,12,-10+n*6,gold,.8f);}break;
 case Kind::CobraScale:P({{0,-20},{13,-9},{15,4},{0,19},{-15,4},{-13,-9}},C(rgb(202,157,76)));P({{0,-18},{0,14},{-12,2},{-10,-8}},C(rgb(237,200,119)));for(int n=0;n<4;n++){L(-9,-8+n*6,0,-3+n*6,wood,.8f);L(0,-3+n*6,9,-8+n*6,wood,.8f);}break;
 case Kind::SandEssence:ellipse(x,y,15*s,15*s,C(rgb(228,181,95,60)));P({{-8,16},{-13,5},{-3,-3},{-7,-16},{5,-9},{11,0},{6,11}},C(rgb(220,167,81)));L(-6,8,7,-2,light,2);L(-9,3,1,-6,gold,1);for(int n=0;n<5;n++)ellipse(x+(n*7%23-11)*s,y+(n*11%31-15)*s,1.5f*s,1.3f*s,light);break;
 case Kind::Sword:L(-11,15,13,-15,edge,8);L(-9,12,12,-14,steel,5);L(-9,12,12,-14,light,1);L(-13,5,-1,15,gold,4);L(-14,18,-8,11,wood,4);break;
 case Kind::Axe:L(-12,17,11,-15,edge,7);L(-12,17,11,-15,wood,4);P({{0,-13},{10,-19},{20,-9},{11,-1},{4,-5}},steel);L(10,-18,19,-9,light,2);break;
 case Kind::Helmet:P({{-16,6},{-14,-9},{0,-18},{14,-9},{16,6},{7,16},{-7,16}},edge);P({{-13,5},{-11,-8},{0,-14},{11,-8},{13,5},{6,12},{-6,12}},steel);P({{0,-14},{11,-8},{13,5},{6,12},{0,10}},shade(steel,.65f));R(-12,0,24,5,edge);R(-2,-14,4,29,gold);break;
 case Kind::Armor:P({{-10,-16},{-23,-7},{-15,4},{-10,0},{-11,18},{11,18},{10,0},{15,4},{23,-7},{10,-16},{5,-10},{-5,-10}},edge);P({{-9,-13},{-19,-6},{-14,0},{-8,-4},{-8,15},{8,15},{8,-4},{14,0},{19,-6},{9,-13},{4,-7},{-4,-7}},steel);R(-9,7,18,4,wood);R(-2,6,5,6,gold);L(-5,-5,-5,5,steel,2);break;
 case Kind::Shield:P({{-17,-14},{0,-18},{17,-14},{15,6},{0,20},{-15,6}},edge);P({{-13,-11},{0,-14},{13,-11},{11,4},{0,15},{-11,4}},gold);P({{-10,-8},{0,-11},{10,-8},{8,3},{0,11},{-8,3}},steel);L(0,-11,0,11,steel,3);L(-9,-2,9,-2,steel,3);break;
 case Kind::Boots:R(-15,-14,11,24,edge);R(2,-12,11,24,edge);R(-17,6,16,10,edge);R(0,8,17,10,edge);R(-12,-11,7,21,steel);R(5,-9,7,21,steel);R(-14,8,12,5,steel);R(3,10,12,5,steel);L(-12,-5,-5,-5,gold,2);L(5,-3,12,-3,gold,2);break;
 case Kind::Ring:DrawRing({x,y+2*s},9*s,14*s,0,360,32,gold);diamond(x,y-11*s,7*s,9*s,C(equipment_art::color(gearLook.paint.accent)));break;
 case Kind::Health:case Kind::Mana:{Color liquid=C(i.kind==Kind::Health?rgb(195,71,83):rgb(69,134,197));R(-7,-20,14,7,edge);R(-5,-19,10,6,wood);R(-6,-13,12,10,steel);ellipse(x,y+5*s,14*s,17*s,edge);ellipse(x,y+5*s,11*s,14*s,C(rgb(144,181,182)));ellipse(x,y+8*s,9*s,10*s,liquid);R(-9,0,3,9,light);L(-4,-9,3,-9,light,2);break;}
 case Kind::Crystal:P({{0,-21},{12,-6},{8,14},{-1,21},{-12,5},{-9,-13}},C(rgb(66,142,156)));P({{0,-21},{2,-4},{-1,21},{-12,5},{-9,-13}},C(rgb(137,224,212)));L(0,-18,8,-6,light,2);break;
 case Kind::DawnHeart:{
  // Five joined facets and the two rings of Eldrin's seal.
  ellipse(x,y,18*s,18*s,C(rgb(91,48,18)));
  for(float radius:{16.f,19.f})ellipseOutline(x,y,radius*s,radius*s,gold);
  for(int n=0;n<5;++n){
   const float a=n*2*PI/5-PI*.5f;
   const auto at=[&](float d,float w){return Vector2{d*std::cos(a)-w*std::sin(a),d*std::sin(a)+w*std::cos(a)};};
   const auto top=at(21,0),left=at(8,-6),right=at(8,6),heart=at(1,0);
   P({top,left,heart},C(rgb(255,230,123)));P({top,heart,right},C(rgb(222,120,28)));
   L(heart.x,heart.y,top.x,top.y,C(rgb(255,252,205)),1.45f);
  }
  ellipse(x,y,4*s,4*s,C(rgb(255,254,214)));break;
 }
 case Kind::DawnShard:
  ellipse(x,y,20*s,20*s,C(rgb(225,177,87,30)));DrawRing({x,y},15*s,17*s,20,315,32,gold);
  P({{-2,-21},{12,-8},{8,12},{-1,20},{-13,4},{-9,-13}},C(rgb(221,156,62)));
  P({{-2,-21},{1,-4},{-1,20},{-13,4},{-9,-13}},C(rgb(255,230,140)));
  P({{1,-4},{12,-8},{8,12},{-1,20}},C(rgb(252,194,84)));L(-2,-18,1,-4,light,1.5f);L(-6,-7,5,3,light,1.1f);L(5,3,-2,9,light,1.1f);break;
 case Kind::Gold:ellipse(x-5*s,y+8*s,12*s,6*s,wood);ellipse(x-5*s,y+4*s,12*s,6*s,gold);ellipse(x+6*s,y-2*s,11*s,6*s,wood);ellipse(x+6*s,y-5*s,11*s,6*s,gold);L(3,-5,9,-5,light,2);break;
 case Kind::WolfFang:case Kind::BoarTusk:P({{-9,-17},{5,-13},{10,-2},{6,12},{-5,21},{0,5},{-2,-6}},light);L(-8,-14,-2,-7,wood,3);L(5,-8,5,7,steel,1);if(i.kind==Kind::BoarTusk)L(-4,17,10,4,light,4);break;
 case Kind::WolfFur:case Kind::BoarHide:{Color fur=C(i.kind==Kind::WolfFur?rgb(153,165,157):rgb(139,100,66));P({{-16,-14},{-5,-18},{6,-14},{18,-18},{14,-4},{20,8},{10,17},{-4,13},{-16,20},{-19,6},{-13,-3}},fur);for(int n=0;n<6;n++)L(-11+n*5,-9,-15+n*5,9,shade(fur,.7f),2);break;}
 case Kind::SpiderSilk:ellipse(x,y,16*s,18*s,steel);ellipse(x,y,12*s,15*s,light);for(int n=0;n<6;n++)L(-11,-10+n*4,11,-14+n*5,steel,1);L(7,12,17,19,light,2);break;
 case Kind::VenomSac:ellipse(x,y+2*s,12*s,16*s,C(rgb(76,123,67)));ellipse(x,y+4*s,8*s,11*s,C(rgb(151,195,82)));L(-8,-16,8,-16,wood,4);L(-4,-13,-5,6,light,2);break;
 case Kind::BoneShard:L(-9,12,9,-12,edge,10);L(-9,12,9,-12,light,6);for(float a:{-1.f,1.f}){ellipse(x+(9*a-3)*s,y+(-12*a-2)*s,4*s,4*s,light);ellipse(x+(9*a+3)*s,y+(-12*a+2)*s,4*s,4*s,light);}break;
 case Kind::SlimeGel:ellipse(x,y+6*s,16*s,11*s,C(rgb(68,112,65)));ellipse(x-3*s,y,11*s,14*s,C(rgb(123,174,99)));ellipse(x-6*s,y-5*s,3*s,6*s,light);break;
 case Kind::AncientBark:P({{-14,-16},{4,-19},{17,-10},{12,17},{-5,20},{-18,9}},wood);for(int n=0;n<4;n++)L(-10+n*6,-13,-13+n*6,14,shade(wood,.62f),3);L(-8,-13,-4,11,gold,1);break;
 case Kind::ForestEssence:DrawRing({x,y},13*s,16*s,0,360,24,C(Green));P({{0,-21},{10,-6},{5,15},{0,21},{-7,11},{-10,-4}},C(rgb(145,206,115)));L(0,-13,0,12,light,2);break;
 case Kind::BanditBadge:P({{-13,-15},{13,-15},{16,5},{0,19},{-16,5}},wood);P({{-9,-11},{9,-11},{11,3},{0,13},{-11,3}},gold);L(-5,7,5,-6,edge,3);L(-5,-6,5,7,edge,3);break;
 case Kind::RuneStone:P({{-13,-14},{0,-20},{15,-7},{11,16},{-3,20},{-16,7}},steel);L(-5,12,-5,-9,C(Blue),3);L(-5,-9,7,-3,C(Blue),3);L(7,-3,-5,4,C(Blue),3);break;
 case Kind::Dagger:L(-9,14,8,-10,edge,7);P({{4,-7},{16,-19},{10,-2}},steel);L(7,-9,15,-17,light,2);L(-9,12,-3,3,wood,4);L(-9,0,4,10,gold,3);break;
 case Kind::Spear:L(-15,17,11,-12,wood,3);P({{6,-8},{12,-20},{18,-22},{14,-13},{10,-7}},steel);L(8,-9,14,-18,light,1);L(5,-7,10,-3,gold,2);break;
 case Kind::Cloak:P({{-9,-15},{8,-15},{13,-3},{20,18},{0,13},{-20,18},{-13,-4}},steel);P({{-8,-14},{0,-20},{9,-14},{7,-6},{-6,-6}},wood);L(-2,-2,-2,12,edge,2);ellipse(x,y-7*s,3*s,3*s,gold);break;
 case Kind::Bow:{
  Vector2 previous{x-9*s,y-22*s};for(int n=1;n<=14;n++){float t=n/14.f;Vector2 next{x+(-9+24*std::sin(t*PI))*s,y+(-22+44*t)*s};DrawLineEx(previous,next,4*s,steel);DrawLineEx({previous.x-s,previous.y},{next.x-s,next.y},s,gold);previous=next;}
  L(-9,-22,-9,22,light,1);L(-9,0,23,-5,wood,2);P({{23,-5},{16,-8},{18,-1}},steel);R(8,-2,3,4,gold);break;}
 case Kind::Arrow:for(int n=0;n<3;n++){float dx=(n-1)*6;L(-8+dx,16,7+dx,-15,wood,2);P({{7+dx,-19},{12+dx,-10},{4+dx,-12}},steel);L(-8+dx,16,-13+dx,11,light,2);L(-8+dx,16,-4+dx,19,light,2);}break;
 case Kind::Mushroom:
  ellipse(x,y+10*s,9*s,10*s,C(rgb(221,201,156)));
  P({{-5,1},{5,1},{8,17},{-7,17}},C(rgb(229,211,167)));L(-3,5,-2,14,wood,.8f);L(3,7,4,15,gold,.7f);
  ellipse(x,y-1*s,19*s,8*s,C(rgb(83,50,28)));
  P({{-19,-2},{-16,-11},{-8,-17},{3,-19},{13,-14},{19,-5},{20,0},{12,3},{-10,3}},C(rgb(142,82,39)));
  ellipse(x-4*s,y-9*s,11*s,6*s,C(rgb(183,119,60)));L(-13,-8,-8,-12,C(rgb(222,161,88)),1.4f);
  ellipse(x+10*s,y-3*s,2*s,s,C(rgb(111,60,29)));break;
 case Kind::Amulet:DrawRing({x,y-3*s},12*s,14*s,200,520,24,gold);P({{0,-6},{10,4},{5,17},{-5,17},{-10,4}},gold);diamond(x,y+6*s,6*s,9*s,C(equipment_art::color(gearLook.paint.accent)));L(-3,1,-2,9,light,2);break;
 default:break;
 }
 if(beastGear(i.kind)){
  int shape=gearSlot(i.kind);float a=shape==0?-2.f:0.f,b=shape==0?2.f:-2.f;
  diamond(x+a*s,y+b*s,2.8f*s,4*s,tint);L(a-5,b-5,a+5,b+5,C(Fade(light,.7f)),.7f);
 }
 // Material-specific fine details stay legible at the actual backpack scale.
 switch(archetype(i.kind)){
 case Kind::Sword:case Kind::Dagger:L(-6,9,9,-10,light,1);L(-11,13,-8,15,gold,1);ellipse(x-12*s,y+16*s,2*s,2*s,gold);break;
 case Kind::Axe:L(11,-16,17,-10,light,1);L(-8,10,-5,13,gold,1);L(-4,5,-1,8,gold,1);break;
 case Kind::Helmet:L(-9,-7,-6,-10,light,1);L(6,7,8,4,gold,1);R(-8,7,2,2,gold);break;
 case Kind::Armor:for(float side:{-1.f,1.f}){L(side*6,-3,side*6,5,light,1);ellipse(x+side*12*s,y-5*s,2*s,2*s,gold);}L(-5,12,5,12,light,1);break;
 case Kind::Shield:for(float side:{-1.f,1.f}){L(side*8,-6,side*6,3,light,1);ellipse(x+side*9*s,y-7*s,1.3f*s,1.3f*s,steel);}ellipse(x,y-2*s,3*s,3*s,gold);ellipse(x-s,y-3*s,s,s,light);break;
 case Kind::Boots:L(-12,-1,-5,0,light,1);L(5,1,12,2,light,1);L(-11,2,-6,4,gold,1);L(6,4,11,6,gold,1);break;
 case Kind::Health:case Kind::Mana:ellipse(x+4*s,y+7*s,2*s,2*s,C(rgb(238,226,189,145)));ellipse(x-2*s,y+12*s,s,s,light);L(-4,-16,4,-16,gold,1);L(4,-5,8,0,light,1);break;
 case Kind::Gold:ellipseOutline(x-5*s,y+4*s,8*s,3*s,light);ellipseOutline(x+6*s,y-5*s,7*s,3*s,light);L(5,-7,5,-3,wood,1);break;
 case Kind::Ring:case Kind::Amulet:ellipse(x-9*s,y+2*s,1.6f*s,2.5f*s,light);L(-1,-11,2,-8,light,1);break;
 case Kind::WolfFang:case Kind::BoarTusk:L(-5,-10,-1,-5,gold,1);L(-4,-6,0,-2,wood,1);L(1,3,-2,13,C(rgb(253,242,198)),1.4f);break;
 case Kind::WolfFur:case Kind::BoarHide:for(int n=0;n<8;n++){float a=-12+n*3.3f;L(a,-5,a+1,4,light,.7f);L(a+2,6,a,10,wood,.6f);}break;
 case Kind::SpiderSilk:L(-8,-7,7,-9,light,1);L(-10,1,10,2,light,1);break;
 case Kind::VenomSac:ellipse(x+2*s,y+7*s,2*s,3*s,C(rgb(191,219,122)));L(-5,-17,4,-15,gold,1);break;
 case Kind::BoneShard:L(-4,5,4,-6,steel,.8f);L(1,-5,6,-10,wood,.7f);break;
 case Kind::SlimeGel:ellipse(x+6*s,y+5*s,2*s,3*s,C(rgb(176,216,121)));ellipse(x-1*s,y+8*s,s,s,light);break;
 case Kind::AncientBark:L(-4,-5,1,-2,edge,1);L(1,-2,2,9,edge,1);L(4,-10,11,-6,gold,.8f);break;
 case Kind::ForestEssence:L(-4,3,4,-4,light,1);ellipse(x-12*s,y-11*s,s,s,light);ellipse(x+13*s,y+12*s,s,s,light);break;
 case Kind::BanditBadge:R(-7,-9,2,2,light);R(5,-9,2,2,light);L(-4,9,0,12,light,1);break;
 case Kind::RuneStone:L(-9,-7,-10,5,light,1);L(7,10,9,1,edge,1);R(-6,-10,2,2,light);break;
 case Kind::Cloak:L(-8,2,-13,14,light,1);L(8,2,13,14,steel,1);L(-5,-9,5,-9,gold,1);break;
 default:break;
 }
 if(gearLook.present()&&beastGear(i.kind))equipment_art::iconInlay(i,x+9*s,y+9*s,13*s,alpha);
 if(rarityMark&&itemRarity(i)!=Rarity::Common){DrawCircleV({x+18*s,y-17*s},2.5f*s,tint);}
}
#include "ornament_art.hpp"
#include "wheel_art.hpp"
#include "ground_support.hpp"
#include "ground_items.hpp"
#include "scenery_art.hpp"
#include "caldera_tree_fit.hpp"
#include "forest_shore.hpp"
#include "terrain_surface.hpp"
#include "terrain_paint.hpp"
#include "backdrop_visibility.hpp"
#include "forest_cliff.hpp"
#include "prop_coverage.hpp"
#include "terrain_masks.hpp"
#include "desert_art.hpp"
#include "caldera_attack_art.hpp"
#include "caldera_magma.hpp"
#include "volcano_art.hpp"
#include "hud_gauges.hpp"
#include "marsh_art.hpp"
#include "ridge_art.hpp"
#include "ridge_owl_art.hpp"
#include "owl_storm_art.hpp"
#include "marsh_ducks.hpp"
#include "marsh_pond_life.hpp"
#include "marsh_roots_art.hpp"
#include "actor_art.hpp"
#include "marsh_lantern_receiver.hpp"
#include "forest_squirrels.hpp"
#include "desert_tumbleweeds.hpp"
#include "weapon_icon_bake.hpp"
#include "gear_icon_bake.hpp"
#include "guardian_art.hpp"
#include "sand_prison_art.hpp"
#include "intro_art.hpp"
#include "eldrin_art.hpp"
#include "charmer_art.hpp"
#include "dialogue_portraits.hpp"
#include "menu_scene.hpp"
#include "treasure_art.hpp"
#include "fountain_art.hpp"
#include "speed_shrine_art.hpp"
#include "wind_post.hpp"
void hero(float x,float y,float s,bool portrait=false,actor_art::Silhouette* fallbackSilhouette=nullptr);
void monster(Enemy&e,float x,float y);
namespace tree_wind {inline void init();}
namespace forest_water {inline void init();}
namespace world_shadows {inline void init();}
#include "power_fx.hpp"
#include "arrow_impact_art.hpp"
Texture2D wildMushrooms{};
std::vector<unsigned char> wildMushroomAlpha;
Rectangle wildMushroomBounds(Vector2 p){return {p.x-28,p.y-35,56,45};}
bool wildMushroomContains(Vector2 base,Vector2 p){
 const auto r=wildMushroomBounds(base);
 if(wildMushroomAlpha.empty())return CheckCollisionPointRec(p,{base.x-15,base.y-27,30,30});
 if(!CheckCollisionPointRec(p,r))return false;
 const int x=int((p.x-r.x)*2),y=int((p.y-r.y)*2);
 return x>=0&&x<112&&y>=0&&y<90&&wildMushroomAlpha[y*112+x]>=128;
}
void makeArt(){
 auto ridgePixels=terrain_masks::prepare(ridge_art::buildMasks);
 auto marshPixels=terrain_masks::prepare(marsh_art::buildMasks);
 power_fx::load();
 arrow_impact_art::load();
 inventory_icons::load();
 spell_art::load();
 Image plants=LoadImage("assets/sprites/wild-mushrooms.png");
 if(plants.data&&plants.width==112&&plants.height==90){
  wildMushrooms=LoadTextureFromImage(plants);SetTextureFilter(wildMushrooms,TEXTURE_FILTER_BILINEAR);
  Color* pixels=LoadImageColors(plants);wildMushroomAlpha.resize(112*90);
  for(size_t i=0;i<wildMushroomAlpha.size();i++)wildMushroomAlpha[i]=pixels[i].a;
  UnloadImageColors(pixels);
 }
 if(plants.data)UnloadImage(plants);
 tree_wind::init();forest_water::init();wind_post::load();minimap_marker::load();ornament_art::load();wheel_art::load();hud_gauges::load();
 world_shadows::init();
 hero_paint::load();eldrin_art::load();charmer_art::load();creature_paint::load();actor_art::prepareCreatureBatch();actor_art::initEdgeCoverage();menu_scene::load();
 inventory_icons::bakeWeapons();
 inventory_icons::bakeGear();
 ground_items::measure();
 forest_bush_art::load();forest_tree_art::load();desert_plant_art::load();guardian_art::load();
 ridge_art::load(ridgePixels);marsh_art::load();marsh_art::prepareFloor(marshPixels);wind_post::prepareMist();marsh_lantern::load();marsh_ducks::load();marsh_roots_art::load();forest_squirrels::load();
 marsh_pond_life::load();
 desert_tumbleweeds::load();
 treasure_art::make();fountain_art::load();shrine_art::load();volcano_art::make();volcano_actors::load();regional_enemy_art::load();caldera_attack_art::load();scarab_wave_art::load();
 caldera_magma::load(volcano_art::BoundaryLow,volcano_art::BoundaryHigh);
 terrain=render_targets::colorOnly(TerrainCacheWidth,TerrainCacheHeight);BeginTextureMode(terrain);ClearBackground(BLANK);BeginMode2D({{0,0},{0,0},0,TerrainBakeScale});
 const bool paintedForest=terrain_paint::bake(true);
 if(paintedForest){
  forest_shore::bakeRimGrass();
 }else{
  for(int sum=2;sum<=2*(MapSize-2);sum++)for(int x=1;x<MapSize-1;x++){
   const int y=sum-x;
   if(y>=1&&y<MapSize-1)detailedGroundTile(x,y,TerrainOriginX+(x-y)*40,90+(x+y)*20);
  }
 }
 // A broken ritual circle in the northern courtyard.
 float cx=TerrainOriginX+(21-5)*40,cy=90+(21+5)*20;DrawEllipseLines(int(cx),int(cy),91,45,rgb(159,154,111));DrawEllipseLines(int(cx),int(cy),77,38,rgb(141,140,103));
 for(int i=0;i<12;i++){float a=i*PI/6,xx=cx+std::cos(a)*84,yy=cy+std::sin(a)*42;diamond(xx,yy,3,2,rgb(193,182,131));
  line(xx-3,yy-5,xx+2,yy+3,rgb(173,170,125),1.2f);line(xx-2,yy,xx+4,yy-2,rgb(173,170,125),1.2f);}
 // A second, larger landmark gives the deep forest a recognizable destination.
 cx=TerrainOriginX+(ForestRitualCircle.x-ForestRitualCircle.y)*40;
 cy=90+(ForestRitualCircle.x+ForestRitualCircle.y)*20;
 for(int ring=0;ring<3;ring++)ellipseOutline(cx,cy,164-ring*17,82-ring*8.5f,rgb(147-ring*10,151-ring*9,109-ring*6));
 for(int i=0;i<16;i++){
  float a=i*PI/8,xx=cx+std::cos(a)*152,yy=cy+std::sin(a)*76;
  diamond(xx,yy,3,5,rgb(189,184,129));line(xx-5,yy-6,xx+5,yy+6,rgb(134,151,128),1.2f);
 }
 EndMode2D();EndTextureMode();
 SetTextureFilter(terrain.texture,TEXTURE_FILTER_BILINEAR);
 terrain_surface::prepare(WorldLocation::Forest,terrain);
 forest_cliff::init();
 // Roads never change during a run; baking their minimap avoids thousands of
 // path-distance calculations and tiny draw calls every frame on the larger map.
 minimapTerrain=terrain_masks::Field.bake([](V p){return forestPath(p)?rgb(126,132,100):rgb(61,87,69);});
 // Trees and the forest shrub have their own sources. The shared atlas adds
 // surface paint to the other forest and desert props at their cache sizes.
 const Texture2D sceneryPaint=FileExists("assets/sprites/forest-desert-props.png")
     ?LoadTexture("assets/sprites/forest-desert-props.png"):Texture2D{};
 const bool paintedScenery=sceneryPaint.id&&sceneryPaint.width==1440&&sceneryPaint.height==1380;
 const Texture2D decorationPaint=LoadTexture("assets/media/realm-decorations-20261114/realm-decorations.png");
 const bool paintedDecorations=decorationPaint.id&&decorationPaint.width==1800&&decorationPaint.height==1380;
 const Texture2D volcanoLandmarkPaint=LoadTexture("assets/media/caldera-landmarks-20261117/caldera-landmarks.png");
 const bool paintedLandmarks=volcanoLandmarkPaint.id&&volcanoLandmarkPaint.width==VolcanoLandmarkCount*360&&volcanoLandmarkPaint.height==460;
 const Shader forestPalette=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform int treeKind;
uniform sampler2D litter;
out vec4 finalColor;
void main(){
 vec4 c=texture(texture0,fragTexCoord)*fragColor;
 float leaf=smoothstep(.018,.09,c.g-c.b)*smoothstep(-.155,-.026,c.g-c.r);
 vec3 shaded=c.rgb*vec3(.49,.69,.67)+vec3(.005,.024,.013);
 vec3 paint=mix(c.rgb,shaded,leaf*.96);
 if(treeKind>0){
  // Keep the sunlit edges, cool the copper cast of the oak and let moss
  // replace the last few pixels of exposed wood. Never change coverage.
  vec2 p=fragTexCoord*vec2(180.,230.)-vec2(90.,208.);
  bool oak=treeKind==3;
  float foot=smoothstep(-47.,1.,p.y);
  float ivory=treeKind==2?smoothstep(.25,.55,min(c.r,c.b)):0.;
  float light=dot(paint,vec3(.28,.6,.12));
  vec3 bark=paint*vec3(oak?.775:.834,.947,.96)+vec3(.009,.013,.024);
  vec3 green=mix(paint,vec3(light)*vec3(.88,1.,.75),.19);
  green=green*vec3(.91,.922,.975)+vec3(.009,.014,.025);
  paint=mix(mix(bark,paint,ivory*.75),green,leaf);
  paint=mix(paint,vec3(.157,.195,.116)+light*vec3(.21,.23,.198),foot*.52);
  float width=oak?126.:96.;
  vec2 uv=vec2(p.x+(oak?4.:0.),p.y+3.)/vec2(width,width*.25)+.5;
  if(uv.x>0.&&uv.x<1.&&uv.y>0.&&uv.y<1.){
   vec4 soil=texture(litter,vec2(uv.x,(3.-float(treeKind)+uv.y)/3.));
   float blend=smoothstep(.03,.81,uv.y)*soil.a;
   paint=mix(paint,soil.rgb*vec3(.93,1.,.97),blend*.94);
  }
 }
 finalColor=vec4(paint,c.a);
}
)GLSL");
 const bool paletteReady=IsShaderValid(forestPalette)&&forestPalette.id!=rlGetShaderIdDefault();
 const int treeLoc=paletteReady?GetShaderLocation(forestPalette,"treeKind"):-1;
 const int litterLoc=paletteReady?GetShaderLocation(forestPalette,"litter"):-1;
 constexpr std::array<int,LegacyPropTypeCount> scenerySlots={-1,0,-1,1,-1,-1,2,3,4,5,6,7,8,9};
 for(int i=0;i<PropTypeCount;i++){
  const int slot=i<LegacyPropTypeCount?scenerySlots[i]:-1;
  const bool desertPlant=desert_plant_art::available(i);
  const bool highResolution=forest_tree_art::slot(i)>=0||desertPlant;
  const int density=i==MarshFishingHut||i==RidgeRefuge||i==RidgeDome?4:highResolution?3:(i>=ForestPropTypeCount||i==2||(paintedScenery&&slot>=0))?2:1;
  const int width=180*density,height=230*density;
  // These are flat sprite caches. Keep alpha for outlines and picking.
  propArt[i]=render_targets::colorOnly(width,height);
  BeginTextureMode(propArt[i]);
  ClearBackground(BLANK);
  const int decoration=i>=ForestDecorationStart&&i<VolcanoLandmarkStart?i-ForestDecorationStart:-1;
  const bool landmark=volcanoLandmark(i)&&paintedLandmarks;
  const bool forestColour=paletteReady&&(i<ForestPropTypeCount||(i>=ForestDecorationStart&&i<DesertDecorationStart));
  const int treeSlot=forest_tree_art::slot(i);
  if(forestColour){
   BeginShaderMode(forestPalette);
   const int kind=forest_tree_art::litter.id?treeSlot+1:0;
   SetShaderValue(forestPalette,treeLoc,&kind,SHADER_UNIFORM_INT);
  }
  if(i>=RidgePropStart)ridge_art::prop(i,width,height);
  else if(i>=MarshPropStart){
   // Keep the willow's real alpha when caching its premultiplied leaf edges.
   if(i==MarshPropStart)native_world::beginSourceOver();
   marsh_art::prop(i-MarshPropStart,width,height);
   if(i==MarshPropStart)EndBlendMode();
  }
  else if(desertPlant){
   desert_plant_art::draw(i,width,height);
  }else if(landmark||(paintedScenery&&slot>=0)||(paintedDecorations&&decoration>=0)){
   // The painted cells already contain the cache's edge coverage.
   rlSetBlendFactors(RL_ONE,RL_ZERO,RL_FUNC_ADD);
   BeginBlendMode(BLEND_CUSTOM);
   if(landmark)DrawTextureRec(volcanoLandmarkPaint,{float((i-VolcanoLandmarkStart)*360),0,float(width),float(height)},{0,0},WHITE);
   else if(decoration>=0)DrawTextureRec(decorationPaint,{float(decoration%DecorationsPerRealm*360),
    float(decoration/DecorationsPerRealm*460),float(width),float(height)},{0,0},WHITE);
   else DrawTextureRec(sceneryPaint,{float(slot%4*360),float(slot/4*460),float(width),float(height)},{0,0},WHITE);
   EndBlendMode();
  }else{
   BeginMode2D({{0,0},{0,0},0,float(density)});
   if(treeSlot>=0&&!forest_tree_art::draw(i,90,208,1,forestPalette,litterLoc)){
    if(i==0)tree(90,208,1);
    else deciduousTree(90,208,1,i==4);
   }
   if(i==1)rock(90,208,1);
   if(i==2)bush(90,208,1);
   if(i==3)column(90,208,1);
   if(i==6)mushrooms(90,208,1);
   if(volcanoSceneryProp(i))volcano_art::prop(i,90,208);
   else if(volcanoLandmark(i))volcano_art::prop(14,90,208);
   else if(i>=ForestPropTypeCount&&i<LegacyPropTypeCount)desert_art::prop(i,90,208);
   EndMode2D();
  }
  if(forestColour)EndShaderMode();
  EndTextureMode();
 }
 if(paletteReady)UnloadShader(forestPalette);
 if(sceneryPaint.id)UnloadTexture(sceneryPaint);
 if(decorationPaint.id)UnloadTexture(decorationPaint);
 if(volcanoLandmarkPaint.id)UnloadTexture(volcanoLandmarkPaint);
 forest_bush_art::unload();forest_tree_art::unload();desert_plant_art::unload();
 for(auto& art:propArt)SetTextureFilter(art.texture,TEXTURE_FILTER_BILINEAR);
 fs::create_directories("assets/generated");
 if(!FileExists("assets/generated/terrain-v21.png")){Image im=terrain_surface::flatImage(terrain.texture);ImageFlipVertical(&im);ExportImage(im,"assets/generated/terrain-v21.png");UnloadImage(im);}
 for(int i=0;i<ForestPropTypeCount;i++){const char* path=TextFormat("assets/generated/prop-v21-%d.png",i);if(!FileExists(path)){Image im=LoadImageFromTexture(propArt[i].texture);ImageFlipVertical(&im);ExportImage(im,path);UnloadImage(im);}}
 if(!FileExists("assets/generated/items-v38.png")){RenderTexture2D icons=LoadRenderTexture(832,64*((ItemKindCount-1+12)/13));BeginTextureMode(icons);ClearBackground(BLANK);for(int i=1;i<ItemKindCount;i++)icon(item(static_cast<Kind>(i)),((i-1)%13)*64.f+32,((i-1)/13)*64.f+32);EndTextureMode();Image im=LoadImageFromTexture(icons.texture);ImageFlipVertical(&im);ExportImage(im,"assets/generated/items-v38.png");UnloadImage(im);UnloadRenderTexture(icons);}
 if(!FileExists("assets/generated/characters-v21.png")){RenderTexture2D actors=LoadRenderTexture((EnemyTypeCount+1)*144,170);BeginTextureMode(actors);ClearBackground(BLANK);hero(72,153,1);for(int i=0;i<EnemyTypeCount;i++){Enemy e{i,i,{},{},100,100};monster(e,216.f+i*144,153);}EndTextureMode();Image im=LoadImageFromTexture(actors.texture);ImageFlipVertical(&im);ExportImage(im,"assets/generated/characters-v21.png");UnloadImage(im);UnloadRenderTexture(actors);}
}
#include "actor_view.hpp"
#include "portrait_cache.hpp"
#include "corpse_art.hpp"
#include "environment.hpp"
#include "tower_stairs_art.hpp"
#include "merchant_art.hpp"
#include "tower_furniture_art.hpp"
#include "treasure_ui.hpp"
#include "nearby_portraits.hpp"
#include "world_hover.hpp"
#include "magic_art.hpp"
#include "advanced_magic_art.hpp"
#include "bow_art.hpp"
#include "combat_feedback.hpp"
#include "ground_shadows.hpp"
#include "tower_world.hpp"
#include "map_labels.hpp"
#include "enemy_ability_art.hpp"
#include "enemy_death_fx.hpp"
Color worldClearColor(){
 return game.inTower()?Ink:game.inVolcano()?rgb(43,33,48):game.inDesert()?rgb(163,121,74):rgb(22,44,47);
}
void drawWorldSurface(bool cleared){
 if(!cleared)ClearBackground(worldClearColor());
 if(game.inRidge())ridge_art::ground();
 else if(game.inMarsh()){marsh_art::ground(true,true,true);marsh_pond_life::drawSurface();marsh_ducks::draw();}
 else if(game.inVolcano())backdrop_visibility::behindLand(volcano_art::solidBasalt,[]{volcano_art::backdrop();});
 else if(game.inDesert())desert_art::drawCachedBackdrop();
 else backdrop_visibility::behindLand(terrain_paint::ready[true],[](bool masked){
  // The rock faces are opaque. With a depth mask they can reject hidden
  // water fragments between the turf (-.25) and the far plane (-1).
  const bool earlyCliff=masked&&forest_water::valley.id;
  if(earlyCliff){
   rlEnableDepthMask();forest_cliff::draw(true);rlDrawRenderBatchActive();rlDisableDepthMask();
  }
  forest_water::draw();forest_water::drawRaisedCrests();
  if(!earlyCliff)forest_cliff::draw();
 });
 if(game.inDesert())BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 if(!game.inRidge()&&!game.inMarsh())terrain_surface::draw(game.inVolcano()?volcano_art::terrain.texture:game.inDesert()?desert_art::terrain.texture:terrain.texture);
 if(game.inVolcano())volcano_art::drawFaults();
 if(game.inDesert()){
  desert_art::drawSunDial();
  native_world::endBlendMode();desert_art::oasis_water::draw();desert_art::atmosphere();
  if(desert_art::backdropDrawn)desert_art::drawFoothillBoundary();
 }
 if(game.inVolcano())volcano_art::flow();
}
void drawWorldBackground(bool cleared=false){
 if(game.inTower()){
  drawTowerBackground();
  performance.end(RenderStage::Water,true);
  return;
 }
 drawWorldSurface(cleared);
 if(game.location==WorldLocation::Forest)for(int i=0;i<32*graphicsQuality.detail().particlePercent/100;i++){float x=std::fmod(i*167.3f+game.time*(3+i%3),float(WorldW)),y=std::fmod(i*92.7f+std::sin(game.time*.6f+i)*13,740.f)+90;DrawCircle(int(x),int(y),i%3==0?2:1,Fade(Gold,.15f+.2f*std::sin(game.time+i)));}
 desert_tumbleweeds::prepareVisible();
 if(game.inRidge())ridge_art::routes();
 performance.end(RenderStage::Water,true);
}
void drawWorld(bool backgroundReady=false){
 clip(0,0,WorldW,WorldH);
 if(!backgroundReady)drawWorldBackground();
 world_shadows::draw();
 if(backgroundReady)native_world::submitLayer();
 if(game.inTower()){drawTowerForeground();return;}
 const WorldView viewBounds;
 // The contact pass precedes the sorted actors, so a nearby player never
 // gets a dark patch painted over their feet by a deeper piece of scenery.
 for(int i=0;i<Game::ShrineCount;i++)if(const auto* shrine=game.shrine(i))
  ground_support::contact(shrine->pos,screen(shrine->pos),49,18,176);
 if(game.hasFountains())for(V pos:game.fountains()){
  const auto p=screen(pos);
  ground_support::contact(pos,p,68,31,190);
  ground_support::contact(pos,p,57,25,196);
 }
 if(game.location==WorldLocation::Forest||game.inDesert()||game.inVolcano()){
  for(const auto& chest:game.chests)if(chest.location==game.location)
   ground_support::contact(chest.pos,screen(chest.pos),49,22,187);
  for(const auto& prop:game.props){
   if(!viewBounds.prop(prop))continue;
   if(game.inVolcano()&&prop.type!=13){volcano_art::drawPropContact(prop);continue;}
   const auto at=screen(prop.pos);const float size=propArtSize(prop);
   const int type=prop.type;
   const bool tree=forest_tree_art::slot(type)>=0;
   if(tree)forest_tree_art::ground(type,prop.pos,at,size,Game::hash(int(prop.pos.x*10),int(prop.pos.y*10)));
   if(type==ForestDecorationStart){caldera_tree_fit::logContact(prop,at);continue;}
   if(type==ForestDecorationStart+2){
    const auto arch=caldera_tree_fit::mount(prop,at);
    for(float foot:{52.f,131.f}){
     const auto p=arch.vertex(foot,arch.foot.y);
     const float side=(foot-90)*size/80;
     ground_support::contact(prop.pos+V{side,-side},p,33*size,13*size,175);
    }
    continue;
   }
   const float width=tree?36.f:type==13?60.f:type==12?23.f:tree_wind::moves(type)?27.f:type==6?30.f:51.f;
   ground_support::contact(prop.pos,at,width*size,width*.42f*size,tree?161:174);
  }
 }
 if(game.inRidge()){
  for(const auto& prop:game.props){
   if(!viewBounds.prop(prop))continue;
   const int slot=prop.type==RidgeRefuge?0:prop.type==RidgeJuniper?1:prop.type==RidgeMeridian?2:-1;
   if(slot>=0)ridge_art::contact(slot,prop.pos,screen(prop.pos),propArtSize(prop));
   const int natural=ridge_art::supportIndex(prop.type);
   if(natural>=0&&ridge_art::ridgeContacts.id){
    const auto at=screen(prop.pos);const float size=propArtSize(prop);
    if(at.x+90*size>=0&&at.x-90*size<WorldW&&at.y+35*size>=0&&at.y-28*size<WorldH)
     ground_support::decal(prop.pos,at,ridge_art::ridgeContacts,{float(natural*360),0,360,128},
                    {at.x-90*size,at.y-28*size,180*size,64*size},WHITE);
   }
  }
  for(const auto& chest:game.chests)if(chest.location==game.location)
   ridge_art::contact(3,chest.pos,screen(chest.pos),2*treasure_art::Scale);
 }
 if(game.inRidge()||game.developerSession){ridge_art::owlWarnings();ridge_art::owlStorms(false);}
 desert_tumbleweeds::drawShadows();
 if(game.inMarsh()){
  for(const auto& prop:game.props)if(viewBounds.prop(prop)){
   if(prop.type>=MarshPropStart)marsh_art::drawContact(prop.type-MarshPropStart,prop.pos,propArtSize(prop));
   else if(prop.type==13)marsh_art::drawContact(marsh_footprints::Portal,prop.pos,prop.size);
  }
  for(const auto& chest:game.chests)if(chest.location==game.location)
   marsh_art::drawContact(treasure_art::frame(chest)?marsh_footprints::OpenChest:marsh_footprints::ClosedChest,chest.pos,treasure_art::Scale);
 }
 if(!game.talonImpacts.empty())ridge_art::talonDebris(false);
 Vector2 pp=screen(game.player);terrain_surface::ring(game.player,.44f,Fade(Gold,.7f));
 guardian_art::ground();if(game.inVolcano()||game.developerSession||!game.fissures.empty())volcano_art::groundAttacks();
 enemy_ability_art::ground();
 if(game.marshRootsRemaining>0){
  const float elapsed=MarshRootsHold+MarshRootsFade-game.marshRootsRemaining;
  marsh_roots_art::soil(game.marshRootsAnchor,elapsed,std::min(1.f,game.marshRootsRemaining/MarshRootsFade));
 }
 marsh_lantern::beginScene();
 for(const auto& plant:game.forage){
  if(plant.value.empty()||!viewBounds.nearPoint(plant.pos,45,45,45))continue;Vector2 p=screen(plant.pos);if(p.x<-40||p.x>WorldW+40||p.y<0||p.y>WorldH)continue;
  if(hovered.kind==HoverKind::Forage&&hovered.index==plant.id){ellipseOutline(p.x,p.y,18,9,Gold);diamond(p.x,p.y,18,9,Fade(Gold,.17f));}
  if(dragging.place!=Place::Forage||dragging.index!=plant.id){
   if(wildMushrooms.id){
    const auto bounds=wildMushroomBounds(p);
    marsh_lantern::draw(p,bounds,[&]{DrawTexturePro(wildMushrooms,{0,0,112,90},bounds,{},0,WHITE);});
   }
   else icon(plant.value,p.x,p.y-12,.68f);
  }
 }
 for(const auto& g:game.ground){
  if(!game.groundVisible(g)||g.value.empty())continue;
  const auto p=screen(g.pos);
  if(p.x<-110||p.x>WorldW+110||p.y<-36||p.y>WorldH+110)continue;
  ground_items::highlight(g,p);
  if(dragging.place==Place::Ground&&dragging.index==g.id&&g.value.count<2)continue;
  const auto at=ground_items::place(g,p);
  if(at.depth==1)ground_support::contact(g.pos,p,at.foot.width,at.foot.width*.47f,196);
  const float pad=std::max(16.f,at.foot.extent*.65f);
  marsh_lantern::draw(p,{at.center.x-pad,at.center.y-pad,2*pad,2*pad},[&]{ground_items::draw(g,at);});
 }
 advanced_magic_art::ground();
 auto objects=worldDrawOrder(true);
 actor_art::Silhouette heroSilhouette;
 bool heroDrawn=false;
 plant_filter::Batch foliage;
 const Rectangle viewportBounds{-2,-2,float(WorldW)+4,float(WorldH)+4};
 for(auto obj:objects){
  // Skip fully hidden objects before ending a plant batch. Use the same
  // footprint as the painted chest, including the lid and the front edge.
  if(obj.type==9){
   const auto& chest=game.chests[obj.index];
   const auto p=screen(chest.pos);
   const auto area=treasure_art::bounds(chest,p);
   if(!CheckCollisionRecs(viewportBounds,area))continue;
   foliage.finish();
   marsh_lantern::draw(p,area,[&]{drawTreasureChest(chest,p);});
   continue;
  }
  if(obj.type==12){
   const auto p=screen(game.fountains()[obj.index]);
   const Rectangle area{p.x-65,p.y-150,130,210};
   if(!CheckCollisionRecs(viewportBounds,area))continue;
   foliage.finish();
   marsh_lantern::draw(p,area,[&]{fountain_art::draw(obj.index);});
   continue;
  }
  if(obj.type==1){
   auto& e=game.enemies[obj.index];
   const Vector2 p=livingEnemyScreen(e);
   // A charge telegraph can reach well beyond the creature's silhouette.
   if(e.boarWindup<=0&&!CheckCollisionRecs(viewportBounds,liveEnemyBounds(e,p)))continue;
   foliage.finish();monster(e,p.x,p.y);continue;
  }
  if(obj.type!=0)foliage.finish();
  if(obj.type==0){
  const auto& prop=game.props[obj.index];
  const Vector2 base=screen(prop.pos);
  if(!propVisible(prop,base))continue;
  const float opacity=propOpacity(prop,base,pp,heroDrawn,heroSilhouette);
  const bool outline=hovered.kind==HoverKind::Prop&&hovered.index==obj.index;
  if(outline||!tree_wind::moves(prop.type))foliage.finish();
  if(outline)
   drawPropTexture(prop,propOutlines[prop.type],true,Fade(Gold,opacity));
   if(prop.type==RidgeDome&&opacity<1.f&&ridge_art::domeEllipse>=0){
    const auto a=heroSilhouette.point(heroSilhouette.left,heroSilhouette.top);
    const auto b=heroSilhouette.point(heroSilhouette.right,heroSilhouette.bottom);
    const Vector4 opening{(a.x+b.x)*.5f,(a.y+b.y)*.5f,(b.x-a.x)*.58f+13.f,(b.y-a.y)*.58f+10.f};
    BeginShaderMode(ridge_art::domeReveal);
    SetShaderValue(ridge_art::domeReveal,ridge_art::domeEllipse,&opening,SHADER_UNIFORM_VEC4);
    drawPropTexture(prop,propArt[prop.type].texture,false,WHITE);
    EndShaderMode();continue;
   }
  const auto paint=[&]{drawPropTexture(prop,propArt[prop.type].texture,false,Fade(WHITE,opacity),
                                      marsh_lantern::receiving?nullptr:&foliage);};
  if(prop.type==RidgeMirror||prop.type==MarshCausewayLantern)paint();
  else{
   const float size=propArtSize(prop);
   marsh_lantern::draw(base,{base.x-103*size,base.y-209*size,206*size,233*size},paint);
  }
 }
  else if(obj.type==ridge_art::PorchDrawType)ridge_art::paintPorchWall(obj.index);
  else if(obj.type==ridge_art::BridgePostDrawType)ridge_art::paintBridgePost(obj.index);
  else if(obj.type==4){
   const auto& e=game.enemies[obj.index];const auto q=screen(e.pos);
   const CorpseSupport support(e,q);
   const auto bounds=support.bounds(fallenEnemyBounds(e,q));
   const Rectangle view{-12,-12,WorldW+24,WorldH+24};
   if(!CheckCollisionRecs(bounds,view)){
    if(e.dying()&&e.type==StoneGuardianType){
     const auto anchor=corpseDrawPoint(e,q);
     if(CheckCollisionRecs(enemy_death_fx::guardianSmokeBounds(anchor),view))enemy_death_fx::draw(e,anchor);
    }
    continue;
   }
   marsh_lantern::draw(q,bounds,[&]{
    support.draw(e,hovered.kind==HoverKind::Corpse&&hovered.index==e.id?Gold:game.openedCorpse==e.id?Green:BLANK);
   });
   if(e.dying())enemy_death_fx::draw(e,corpseDrawPoint(e,q));
  }
  else if(obj.type==3)drawFireball(game.fireballs[obj.index]);
  else if(obj.type==5)drawArrow(game.arrows[obj.index]);
  else if(obj.type==shrine_art::DrawType){
   const auto* shrine=game.shrine(obj.index);
   const auto p=screen(shrine->pos);
   const auto area=shrine_art::bounds(p);
   const float opacity=heroDrawn?occluderOpacity(area,pp,heroSilhouette,[](float){return true;},
       [&](Vector2 point){return shrine_art::contains(obj.index,p,point);}):1.f;
   shrine_art::activation(obj.index,p,shrine->pulseLeft,opacity,false);
   marsh_lantern::draw(p,area,[&]{shrine_art::draw(obj.index,p,opacity);});
   shrine_art::activation(obj.index,p,shrine->pulseLeft,opacity,true);
  }
  else if(obj.type==14)volcano_art::bolt(game.cinders[obj.index]);
  else if(obj.type==15)enemy_ability_art::glob(game.venomGlobs[obj.index]);
  else if(obj.type==ShardBoltDrawType)enemy_ability_art::shard(game.shardBolts[obj.index]);
  else if(obj.type==16)desert_art::duneFootDust(game.duneDust[obj.index]);
  else if(obj.type==forest_squirrels::DrawType)forest_squirrels::draw(obj.index);
  else if(obj.type==desert_tumbleweeds::DrawType)desert_tumbleweeds::draw(obj.index);
  else if(obj.type==marsh_pond_life::DrawType)marsh_pond_life::drawFrog(obj.index);
  else if(obj.type==10)guardian_art::projectile(game.boulders[obj.index]);
  else if(obj.type==11)guardian_art::fragment(game.boulderImpacts[obj.index/guardian_break::Pieces],obj.index%guardian_break::Pieces);
  else if(obj.type==MarshRootPatchDrawType){
   if(obj.index<0)marsh_roots_art::patch(game.marshRootsAnchor,marsh_roots_art::bindingFrame(game.marshRootsRemaining));
   else{
    const auto& caster=game.enemies[obj.index];
    marsh_roots_art::patch(caster.keeperRootsTarget,marsh_roots_art::castFrame(caster.abilityAge-MarshRoots.windup));
   }
  }else if(!game.dead()||int(game.time*5)%2==0){
   const int roots=game.rootBound()?marsh_roots_art::bindingFrame(game.marshRootsRemaining):0;
   sand_prison::drawMound(pp,false);
   marsh_roots_art::strands(pp,roots,false);
   advanced_magic_art::aura(pp,false);
   shrine_art::gifts(pp,false);
   hero(pp.x,pp.y,1,false,&heroSilhouette);heroDrawn=true;
   shrine_art::gifts(pp,true);
   advanced_magic_art::aura(pp,true);
   marsh_roots_art::strands(pp,roots,true);
   sand_prison::drawMound(pp,true);
  }
 }
 foliage.finish();
 marsh_lantern::endScene();
 if(game.inVolcano()||game.developerSession)enemy_ability_art::air();
 if(game.inRidge()||game.developerSession)ridge_art::owlStorms(true);
 if(!game.talonImpacts.empty())ridge_art::talonDebris(true);
 if(!game.fissures.empty())volcano_art::eruptionPlumes();
 // Sunlight crosses the complete depth-sorted scene, including the walkers.
 if(game.inRidge())for(int i=0;i<3;i++)ridge_art::ray(i);
 // Composite the regional wind over the world. Combat flashes and HUD follow.
 wind_post::draw();
 power_fx::world(game);
 power_fx::weaponSkill(game);
 for(const auto& flash:game.pierceFlashes){Vector2 p=screen(flash.pos);float age=1-flash.life/.26f;ellipseOutline(p.x,p.y-35,8+age*22,5+age*12,Fade(rgb(137,226,245),1-age));}
 for(const auto& blast:game.explosions)drawExplosion(blast);
 advanced_magic_art::rain();
 drawHealingAura();
 DrawRectangleGradientV(0,0,WorldW,170,game.inDesert()?rgb(52,34,24,215):rgb(9,20,23,238),game.inDesert()?rgb(52,34,24,0):rgb(9,20,23,0));DrawRectangleGradientV(0,WorldH-220,WorldW,220,game.inDesert()?rgb(52,34,24,0):rgb(9,20,23,0),game.inDesert()?rgb(52,34,24,230):rgb(9,20,23,250));
 if(game.hurt>0)rect(0,0,WorldW,WorldH,Fade(rgb(154,47,40),game.hurt*.3f));
 power_fx::chargeBar(game,pp);
 enemy_ability_art::castNames();
 EndScissorMode();
}
void bar(float x,float y,float w,float h,float value,float max,Color c){rect(x,y,w,h,rgb(9,19,21));rect(x+1,y+1,(w-2)*std::clamp(value/max,0.f,1.f),h-2,c);line(x+1,y+1,x+std::max(1.f,(w-2)*std::clamp(value/max,0.f,1.f)),y+1,shade(c,1.2f));}
#include "inspection_hud.hpp"
#include "progression_ui.hpp"
#include "input_actions.hpp"
#include "weapon_wheel_ui.hpp"
#include "skills_ui.hpp"
void drawLootPages(int page,int count){
 if(count<=1)return;
 panel(lootPageRect(),Panel);
 center(TextFormat("<  %d / %d  >",page+1,count),lootPageMid(),674,14,Gold);
}

float slotCountX(Rectangle r,const std::string& count){
 // Monety bossa mogą przekroczyć dwucyfrowy limit stosu w plecaku.
 const float inset=count.size()>2?std::max(20.f,textWidth(count,12)+4):20.f;
 return r.x+r.width-inset;
}

void slotDraw(Slot s,Rectangle r,std::string label=""){
 Item* p=game.get(s);bool hot=inventoryInputAllowed()&&inside(r);Color border=hot?Gold:Line;bool same=dragging.place==s.place&&dragging.index==s.index&&dragging.owner==s.owner;Color bg=Card;
 if(dragging.place!=Place::None&&hot&&!same)
 {
  const auto* source=game.get(dragging);
  const bool pickup=source&&dragging.place==Place::Ground&&stackable(source->kind)&&(s.place==Place::Bag||s.place==Place::Equip);
  const bool fits=pickup?game.stackRoom(*source)>0:game.planTransfer(dragging,stowingGear(s)?game.stowTarget():s).allowed();
  border=fits?Green:rgb(186,83,76);
 }
 DrawRectangleRec(r,bg);uiFrameBorder(r,1,border);
 // Keep the bevel in the same quad batch as the slot. Align the
 // one-pixel strips to the original centre lines, including the overlap.
 const Color bevel=Fade(border,.6f);
 rect(r.x+4,r.y+3.5f,8,1,bevel);
 rect(r.x+3.5f,r.y+4,1,8,bevel);
 const bool held=same&&(!p||!stackable(p->kind)||p->count<2);
 if(p&&!p->empty()&&!held&&s.place==Place::Bag&&isAmmo(p->kind)&&game.activeAmmo().kind==p->kind){
  line(r.x+5,r.y+8,r.x+8,r.y+11,Gold,2);line(r.x+8,r.y+11,r.x+14,r.y+5,Gold,2);
 }
 if(p&&!p->empty()&&!held){
  rect(r.x+1,r.y+r.height-3,r.width-2,2,Fade(rarity(*p),.85f));
  icon(*p,r.x+r.width*.5f,r.y+r.height*.48f,.78f);
  if(p->count>1){
   const auto count=std::to_string(p->count);
   txt(count,slotCountX(r,count),r.y+r.height-18,12,Text);
  }
 }
 else if(!label.empty())center(label,r.x+r.width/2,r.y+r.height/2-7,11,Muted);
 if(s.place==Place::Equip&&s.index==2&&p&&!p->empty()&&!same){
  if(game.guarding())uiFrameBorder(r,2,Gold);
  if(p->shieldWear>0){
   const float fraction=float(shieldDurability(*p))/shieldCapacity(p->kind);
   const float h=r.height-14;
   rect(r.x+r.width-9,r.y+6,3,h,Ink);
   rect(r.x+r.width-9,r.y+6+h*(1-fraction),3,h*fraction,fraction<=.2f?rgb(231,104,75):Gold);
  }
 }
}
// One transform for terrain, icons, tooltips and DEV double-clicks. The
// player stays centred until the viewport reaches an edge of the chart.
int minimapZoom=1;
void zoomMinimap(float wheel){
 if(wheel==0||minimapPan.held||!overMinimap(mouse)||!gameplayInputAllowed()||dragging.place!=Place::None)return;
 minimapPan={};
 minimapZoom=std::clamp(minimapZoom+(wheel>0?1:-1),1,3);
 waypointClicks.site=nullptr;
}
constexpr Vector2 FieldChartSize{180,112},TowerChartSize{180,100};
Vector2 followOffset(Vector2 extent,Vector2 hero){
 auto axis=[](float focus,float span){return -std::clamp(minimapZoom*focus-span*.5f,0.f,span*(minimapZoom-1));};
 return {axis(hero.x,extent.x),axis(hero.y,extent.y)};
}
struct MapViewport {
 Vector2 origin;
 float zoom;
 MapViewport(Vector2 corner,Vector2 extent,Vector2 hero):zoom(float(minimapZoom)){
  const bool tracking=minimapPan.trackingZoom==minimapZoom&&distance(game.player,minimapPan.tracked)<4.f;
  const auto shift=(minimapPan.manual||tracking)&&minimapPan.current()?minimapPan.offset:followOffset(extent,hero);
  origin={corner.x+shift.x,corner.y+shift.y};
 }
 Vector2 project(Vector2 p)const{return {origin.x+p.x*zoom,origin.y+p.y*zoom};}
};
Vector2 fieldChartPoint(V p,WorldLocation realm){
 if(realm==WorldLocation::Ridge)return ridge_art::mapPoint(p);
 return terrain_masks::Field.point(p);
}
MapViewport fieldViewport(Rectangle map,WorldLocation realm){
 return {{map.x,map.y+37},FieldChartSize,fieldChartPoint(game.player,realm)};
}
Vector2 towerChartPoint(V p){
 const bool balcony=game.towerFloor==TowerBalconyFloor;
 const float sx=balcony?5.5f:6.5f;
 return {(balcony?73.f:90.f)+(p.x-p.y)*sx,51+(p.x+p.y-24)*sx*.5f};
}
// Capture the whole gesture, even outside the HUD. A DEV double-click only
// counts after the second release, when we know it wasn't the start of a pan.
bool minimapPointer(bool pressed,bool down,bool released,double now,float dt){
 auto& pan=minimapPan;
 if(!pan.current()||!gameplayInputAllowed()||dragging.place!=Place::None)pan={};
 if(!gameplayInputAllowed()||dragging.place!=Place::None)return false;
 const Vector2 extent=game.inTower()?TowerChartSize:FieldChartSize;
 auto follow=[&]{return followOffset(extent,game.inTower()?towerChartPoint(game.player):fieldChartPoint(game.player,game.location));};
 if(pressed&&overMinimap(mouse)){
  inventoryClicks.clear();
  pan.held=true;pan.moved=false;pan.press=pan.previous=mouse;
  pan.realm=game.location;pan.floor=game.towerFloor;
  if(!pan.manual&&(pan.trackingZoom!=minimapZoom||distance(game.player,pan.tracked)>=4.f))pan.offset=follow();
  pan.trackingZoom=0;
 }
 if(!pan.held){
  // Advance once per input tick. Map art, hovering, pins and the player
  // share this offset; repeated queries in a frame are side-effect free.
  if(!pan.manual&&minimapZoom>1){
   const auto target=follow();
   if(pan.trackingZoom!=minimapZoom||distance(game.player,pan.tracked)>=4.f)pan.offset=target;
   else{
    const float k=1-std::exp(-21.f*dt);
    pan.offset.x+=(target.x-pan.offset.x)*k;
    pan.offset.y+=(target.y-pan.offset.y)*k;
    if(std::hypot(target.x-pan.offset.x,target.y-pan.offset.y)<.005f)pan.offset=target;
   }
   pan.tracked=game.player;pan.trackingZoom=minimapZoom;
   pan.realm=game.location;pan.floor=game.towerFloor;
  }
  if(pan.manual&&distance(game.player,pan.player)>.05f){
   const auto target=follow();
   const float k=1-std::exp(-16.f*dt);
   pan.offset.x+=(target.x-pan.offset.x)*k;pan.offset.y+=(target.y-pan.offset.y)*k;
   if(std::hypot(target.x-pan.offset.x,target.y-pan.offset.y)<.25f){
    pan.manual=false;pan.trackingZoom=minimapZoom>1?minimapZoom:0;pan.tracked=game.player;
   }
  }
  return false;
 }
 if(pan.moved||std::hypot(mouse.x-pan.press.x,mouse.y-pan.press.y)>3.f){
  waypointClicks.site=nullptr;
  pan.moved=pan.manual=true;
  auto axis=[](float value,float span){
   const float margin=minimapZoom==1?span*.35f:10.f;
   return std::clamp(value,span*(1-minimapZoom)-margin,margin);
  };
  pan.offset={axis(pan.offset.x+mouse.x-pan.previous.x,extent.x),
              axis(pan.offset.y+mouse.y-pan.previous.y,extent.y)};
  pan.previous=mouse;
 }
 if(released||!down){
  const bool click=released&&!pan.moved&&overMinimap(mouse);
  pan.held=pan.moved=false;pan.player=game.player;
  if(click)leftClickGameplay({},now);
  else waypointClicks.site=nullptr;
 }
 return true;
}
Vector2 fieldMinimapPoint(Rectangle map,V p,WorldLocation realm=game.location){
 return fieldViewport(map,realm).project(fieldChartPoint(p,realm));
}
Rectangle fieldMapClip(Rectangle map){return {map.x+5,map.y+36,map.width-10,112};}
const FieldSite* hoveredFieldSite(WorldLocation realm,Vector2 pointer){
 const Rectangle map=minimapRect();
 const auto area=fieldMapClip(map);
 if(!CheckCollisionPointRec(pointer,area))return nullptr;
 const FieldSite* closest=nullptr;
 float best=5.f*5.f;
 for(const auto& site:FieldSites)if(site.realm==realm){
  const Vector2 p=fieldMinimapPoint(map,site.position,realm);
  if(!CheckCollisionPointRec(p,area))continue;
  const float dx=p.x-pointer.x,dy=p.y-pointer.y,distance=dx*dx+dy*dy;
  if(distance<best){best=distance;closest=&site;}
 }
 if(realm==game.location){
  static FieldSite markers[Game::ShrineCount];
  for(int k=0;k<Game::ShrineCount;k++)if(const auto* s=game.shrine(k);s&&!s->spent){
   const auto p=fieldMinimapPoint(map,s->pos,realm);
   if(!CheckCollisionPointRec(p,area))continue;
   const float dx=p.x-pointer.x,dy=p.y-pointer.y,d2=dx*dx+dy*dy;
   if(d2<best){
    const auto& desc=Game::ShrineTypes[k];
    markers[k]={desc.id,desc.name,realm,s->pos};
    best=d2;closest=&markers[k];
   }
  }
 }
 return closest;
}
void drawFieldSiteMarkers(Rectangle map,WorldLocation realm){
 std::array<Vector2,minimap_marker::BatchSize> centers;
 int count=0;
 for(const auto& site:FieldSites)if(site.realm==realm){
  centers[count++]=fieldMinimapPoint(map,site.position,realm);
  if(count==int(centers.size())){minimap_marker::markers(centers.data(),count,true);count=0;}
 }
 minimap_marker::markers(centers.data(),count,true);
}
void drawFieldSiteTooltip(){
 if(minimapPan.held||!gameplayInputAllowed()||game.inTower()||dragging.place!=Place::None)return;
 const auto* site=hoveredFieldSite(game.location,mouse);
 if(!site)return;
 const Vector2 p=fieldMinimapPoint(minimapRect(),site->position);
 const char* jumpHint="2× LPM · teleportuj";
 const float height=game.developerSession?45.f:28.f;
 const float width=std::max(textWidth(site->name,15),game.developerSession?textWidth(jumpHint,12):0.f)+24;
 const Rectangle label{p.x-width-11,std::max(8.f,p.y-height*.5f),width,height};
 DrawCircleLinesV(p,4.4f,Gold);
 panel(label,rgb(12,22,25,250));
 txt(site->name,label.x+12,label.y+6,15,Text);
 if(game.developerSession)txt(jumpHint,label.x+12,label.y+25,12,Gold);
}
Vector2 minimapHeroHeading(const AnimationState& animation,float mapSquash){
 const float angle=animation.facingInitialized?animation.facingAngle:int(animation.direction)*AnimationPi/4;
 // Animation yaw is expressed in the 2:1 world projection. The field map
 // is a slightly taller diamond, while the tower uses the world projection.
 const Vector2 direction{std::cos(angle),std::sin(angle)*mapSquash/.5f};
 const float length=std::hypot(direction.x,direction.y);
 return {direction.x/length,direction.y/length};
}
void drawMinimapHero(Vector2 position,float mapSquash){
 minimap_marker::draw(position,minimapHeroHeading(game.animation,mapSquash));
}
// Use the camera and the height of the live body, not the much larger
// culling bounds (which also include particle trails and attack effects).
bool enemyOnMinimap(const Enemy& e,const WorldView& view){
 if(!e.alive||game.inTower()||!view.actor(e))return false;
 const auto p=livingEnemyScreen(e);
 const float h=enemyInfo(e.type).visualHeight,half=enemyBoss(e.type)?55.f:24.f;
 const float feet=p.y-(e.type==CopperOwl?e.owlFlightHeight():0.f);
 return p.x+half>0&&p.x-half<WorldW&&feet>0&&feet-h<WorldH;
}
void drawEnemyMarkers(Rectangle map){
 const WorldView view;
 std::array<Vector2,minimap_marker::BatchSize> centers;
 int count=0;
 for(const auto& e:game.enemies)if(enemyOnMinimap(e,view)){
  const Vector2 p=fieldMinimapPoint(map,e.pos);
  if(enemyBoss(e.type))diamond(p.x,p.y,3,3,Gold);
  centers[count++]=p;
  if(count==int(centers.size())){minimap_marker::markers(centers.data(),count);count=0;}
 }
 minimap_marker::markers(centers.data(),count);
}
void minimap(){
 const Rectangle r=minimapRect();
 minimap_marker::frame(r,MinimapRadius,game.inTower()?rgb(24,23,40):Fade(Panel,.92f),Line);
 if(minimapZoom>1||overMinimap(mouse))
  txt(TextFormat("%d×",minimapZoom),r.x+r.width-29,r.y+11,12,Muted);
 if(game.inTower()){
  txt("WIEŻA ELDRINA",r.x+14,r.y+11,11,Gold);
  const bool balcony=game.towerFloor==TowerBalconyFloor;
  const MapViewport view{{r.x,r.y+36},TowerChartSize,towerChartPoint(game.player)};
  auto point=[&](V p){return view.project(towerChartPoint(p));};
  const Vector2 c=point({12,12});
  const float rx=(balcony?57.f:68.f)*view.zoom,ry=(balcony?35.f:42.f)*view.zoom;
  clip(r.x+5,r.y+32,r.width-10,101);
  ellipse(c.x,c.y,rx,ry,rgb(67,58,85));ellipseOutline(c.x,c.y,rx,ry,Fade(Gold,.5f));
  if(balcony){
   std::array<V,6> outline={{{6.1f,-2.4f},{10.5f,-2.4f},{11.4f,-1.5f},{11.4f,1.5f},{10.5f,2.4f},{6.1f,2.4f}}};
   Vector2 a=point(towerBalconyPoint(outline[0].x,outline[0].y));
   for(int i=1;i<5;i++){Vector2 b=point(towerBalconyPoint(outline[i].x,outline[i].y)),d=point(towerBalconyPoint(outline[i+1].x,outline[i+1].y));poly({a,b,d},rgb(72,90,104));}
   for(int i=0;i<5;i++){Vector2 b=point(towerBalconyPoint(outline[i].x,outline[i].y)),d=point(towerBalconyPoint(outline[i+1].x,outline[i+1].y));line(b.x,b.y,d.x,d.y,Fade(Gold,.8f));}
  }
  BeginShaderMode(minimap_marker::symbols);
  for(const auto& object:game.furnishings()){Vector2 p=point(object.pos);minimap_marker::pin(p,2,Muted);}
  if(game.towerFloor==0)minimap_marker::pin(point(MagePosition),3,rgb(198,150,250));
  if(game.stairPresent(1))minimap_marker::pin(point(TowerStairUp),3,Gold);if(game.stairPresent(-1))minimap_marker::pin(point(TowerStairDown),3,Blue);
  EndShaderMode();
  drawMinimapHero(point(game.player),.5f);
  EndScissorMode();
  txt(TextFormat("PIĘTRO %d / 5",game.towerFloor+1),r.x+45,r.y+135,14,Gold);return;
 }
 if(game.inMarsh()){txt("MOKRADŁA",r.x+14,r.y+4,11,Gold);txt("CICHYCH DZWONÓW",r.x+14,r.y+19,11,Gold);}
 else txt(game.inRidge()?"GRAŃ ZAĆMIENIA":game.inVolcano()?"KALDERA POPIOŁU":game.inDesert()?"MORZE PIASKÓW":"WIELKA KNIEJA",r.x+14,r.y+11,11,Gold);
 const auto area=fieldMapClip(r);
 const auto view=fieldViewport(r,game.location);
 auto point=[&](V p){return view.project(fieldChartPoint(p,game.location));};
 clip(area.x,area.y,area.width,area.height);
 const auto terrainMap=game.inRidge()?ridge_art::mini:game.inMarsh()?marsh_art::mini:game.inVolcano()?volcano_art::minimap:game.inDesert()?desert_art::minimap:minimapTerrain;
 BeginShaderMode(minimap_marker::chart);
 DrawTexturePro(terrainMap,{0,0,float(terrainMap.width),float(terrainMap.height)},
                {view.origin.x,view.origin.y,180*view.zoom,112*view.zoom},{},0,WHITE);
 EndShaderMode();
 drawFieldSiteMarkers(r,game.location);
 // The dark discs under shrine glyphs can eclipse smaller markers in isometric projection.
 for(int k=0;k<Game::ShrineCount;k++)if(const auto* s=game.shrine(k);s&&!s->spent){
  const Vector2 p=point(s->pos);
  BeginShaderMode(minimap_marker::symbols);minimap_marker::pin(p,5.f,Ink);EndShaderMode();
  shrine_art::marker(k,p,2.7f);
 }
 BeginShaderMode(minimap_marker::symbols);
 for(const auto& c:game.chests)if(c.location==game.location){
  const Vector2 p=point(c.pos);minimap_marker::pin(p,1.92f,c.opened?Muted:Gold,true);
 }
 if(game.inVolcano())minimap_marker::pin(point(VolcanoPortal),2.45f,rgb(192,153,240));
 if(game.inRidge()){minimap_marker::pin(point(ridge::Portal),2.45f,rgb(192,153,240));for(V m:ridge::Mirrors)minimap_marker::pin(point(m),1.75f,rgb(208,187,115));}
 if(game.inMarsh())minimap_marker::pin(point(marsh::Portal),2.45f,rgb(192,153,240));
 if(game.inDesert()){minimap_marker::pin(point(DesertPortal),2.45f,rgb(192,153,240));minimap_marker::pin(point(DesertOasis),2,Blue);}
 if(game.hasFountains())for(int id=0;id<FountainCount;id++){
  const auto tint=game.fountainSpent(id)?Muted:id==0?Blue:rgb(238,123,123);
  minimap_marker::pin(point(game.fountains()[id]),2.f,tint);
 }
 EndShaderMode();
 drawMinimapHero(point(game.player),48.f/78.f);
 // A nearby attacker fits under the hero arrow. Keep its red centre visible.
 drawEnemyMarkers(r);
 EndScissorMode();
}
void drawUI(){
 sand_prison::drawStatus();
 txt("EMBERFALL",28,22,34,Text,true);txt("ECHA ZAPOMNIANYCH RUIN",31,66,10,Gold);line(29,92,308,92,Fade(Gold,.35f));
 shrine_art::timer();
 const auto name=game.inTower()?TowerFloors[game.towerFloor].name:game.currentRegion();
 txt(name,31,104,20,rgb(9,17,18,215));txt(name,30,102,20,Text);
 const auto region=game.inTower()?TowerFloors[game.towerFloor].theme:game.inRidge()?"PIĄTA KRAINA / SZLAK ASTRONOMÓW":game.inMarsh()?"CZWARTA KRAINA / SZLAK DZWONNIKA":game.inVolcano()?"TRZECIA KRAINA / PIEŚŃ KALDERY":game.inDesert()?"DRUGA KRAINA / SZLAK ŻYWEJ WYDMY":"POGRANICZE  /  STREFA DZIKICH";
 txt(region,32,131,15,rgb(9,17,18,215));txt(region,31,129,15,rgb(196,212,198));
 minimap();
 drawDeveloperSummonHud();
 const Rectangle journal=journalRect();
 panel(journal,Fade(Panel,.91f));
 const float journalLeft=journal.x+JournalPadding;
 txt("DZIENNIK WYPRAWY",journalLeft,journal.y+14,15,Gold);
 line(journalLeft,journal.y+35,journal.x+journal.width-JournalPadding,journal.y+35,Fade(Gold,.3f));
 menu_scene::crystal(journalLeft+5,journal.y+53,5,5,game.dawnFragments()?Green:Gold);
 txt("Serce Świtu",journalLeft+18,journal.y+41,20,Text,true);
 txt(dawnQuestHint(game),journalLeft,journal.y+72,15,Muted);
 txt(TextFormat("Odzyskane części: %d / 5",game.recoveredDawnFragments()),
     journalLeft,journal.y+98,15,game.recoveredDawnFragments()?Green:Muted);
 if(game.messageTime>0&&!weaponWheelOpen){
  const auto layout=noticeLayout();
  DrawRectangleRec(layout.box,Fade(Panel,.94f));
  float y=layout.box.y+8;
  for(const auto& line:layout.lines){center(line,WorldW*.5f,y,NoticeFont,Text);y+=24;}
 }
 for(int i=0;i<5;i++){
  Rectangle r=actionRect(i);panel(r,i>0&&gameplayInputAllowed()&&inside(r)?rgb(40,52,50):Panel);
  if(i==0){
   if(!game.equipment[0].empty())icon(game.equipment[0],r.x+33,r.y+26,.8f);
   else{
    // Closed fist with four knuckles, folded thumb and a linen wrist wrap.
    const float x=r.x+32,y=r.y+25;
    rect(x-10,y-4,20,13,rgb(154,99,63));
    for(int finger=0;finger<4;finger++){
     const float fx=x-11+finger*5.7f,fy=y-11+std::abs(finger-1)*1.25f;
     DrawRectangleRounded({fx,fy,5,12},.8f,6,rgb(223,165,104));
     line(fx+1,fy+2,fx+3,fy+2,rgb(255,221,158));
    }
    DrawRectangleRounded({x-13,y-2,14,6},.9f,8,rgb(238,182,117));
    for(int n=0;n<3;n++)line(x-8,y+9+n*2.7f,x+8,y+7+n*2.7f,n==1?Muted:Text,2);
   }
  }
  if(i==1)spell_art::icon(game.knowsSpell(game.selectedSpell)?game.selectedSpell:Spell::None,r.x+33,r.y+26,.7f);
  if(i==2||i==3){
   const Kind kind=game.potionAssigned[i-2];
   if(kind!=Kind::None)icon(item(kind),r.x+33,r.y+26,.7f);
   else line(r.x+24,r.y+26,r.x+42,r.y+26,Muted,2);
   if(quickPickerSlot==SkillSlotCount+i-2||(gameplayInputAllowed()&&inside(r)))uiFrameBorder(r,1,Gold);
  }
  if(i==4){
   if(rollArt.id)actionIllustration(rollArt,{0,0,256,256},r);
   else icon(item(Kind::Boots),r.x+32,r.y+25,.9f);
   uiFrameBorder(r,1,gameplayInputAllowed()&&inside(r)?Gold:Line);
  }
  float cd=i==0?game.attackCooldownFraction():i==1?game.cooldownFraction(game.selectedSpell):i==4?game.rollCd/RollCooldown:game.potionCd/.65f;
  if(cd>0)rect(r.x+1,r.y+1,r.width-2,(r.height-2)*std::clamp(cd,0.f,1.f),Fade(Ink,.65f));
  if(i==1&&cd>0&&!projectileSpell(game.selectedSpell)){
   rect(r.x+12,r.y+16,42,19,Fade(Ink,.87f));
   center(TextFormat("%d s",int(std::ceil(game.spellRemaining(game.selectedSpell)))),r.x+33,r.y+18,13,Text);
  }
  if(i==0){
   const float charge=game.powerHoldFraction();
   if(charge>0){rect(r.x+7,r.y+42,r.width-14,3,Ink);rect(r.x+7,r.y+42,(r.width-14)*charge,3,charge>=1?Text:Gold);}
  }
  if(i==1&&game.knowsSpell(game.selectedSpell)){
   rect(r.x+3,r.y+3,16,16,Fade(Ink,.92f));
   center(TextFormat("%d",int(game.selectedSpell)),r.x+11,r.y+4,12,Gold);
  }
  const char* keys[]={"LPM","C",potionBindings[0].label,potionBindings[1].label,"SPACJA"};
  if(i==4)center(keys[i],r.x+32,r.y+49,9,Ink);
  center(keys[i],r.x+32,r.y+48,9,Gold);
 }
 const Kind actionWeapon=archetype(game.equipment[0].kind);
 const char* attackLabel=actionWeapon==Kind::None?"PIĘŚĆ":actionWeapon==Kind::Spear||actionWeapon==Kind::Dagger?"PCHNIĘCIE":"ATAK";
 const char* labels[]={attackLabel,"CZAR · K","ZDROWIE","MANA","UNIK"};for(int i=0;i<5;i++){Rectangle button=actionRect(i);center(labels[i],button.x+button.width/2,WorldH-30,14,Muted);}
 const std::string fps=TextFormat("%d FPS",GetFPS());
 const float fpsX=WorldW-12-textWidth(fps,15);
 txt(fps,fpsX+1,WorldH-29,15,Ink);
 txt(fps,fpsX,WorldH-30,15,Green);
 const float sx=extraWidth();
 rect(WorldW,0,SidebarWidth,WorldH,Panel);line(WorldW,0,WorldW,WorldH,Gold);rect(WorldW+1,0,4,WorldH,rgb(32,42,41));
 const Rectangle portrait=portraitRect();
 panel(portrait,rgb(37,54,51));
 hero_portrait::draw();
 uiFrameBorder(portrait,1,Fade(Gold,.62f));
 float nameSize=25;
 while(nameSize>13&&textWidth(game.heroName,nameSize,true)>241)nameSize-=.5f;
 txt(game.heroName,sx+1158,portrait.y+19+(25-nameSize)*.5f,nameSize,Text,true);
 txt("ŻYCIE",sx+1080,147-ProfileRise,10,Muted);txt(TextFormat("%d / %d",game.displayedHp(),game.maxHp()),sx+1328,144-ProfileRise,12,Text);
 txt("MANA",sx+1080,171-ProfileRise,10,Muted);txt(TextFormat("%d / %d",int(game.mana),game.maxMana()),sx+1328,168-ProfileRise,12,Text);
 const auto nextLevelExperience=experienceForLevel(game.level);
 const std::string experience=TextFormat("%lld / %lld",static_cast<long long>(game.xp),static_cast<long long>(nextLevelExperience));
 const float experienceX=std::min(sx+1320.f,sx+1400.f-textWidth(experience,12));
 txt("PD",sx+1080,193-ProfileRise,10,Muted);
 const hud_gauges::Gauges gauges{sx+1139,148.f-ProfileRise,std::min(173.f,experienceX-(sx+1147.f)),{
                  game.displayedHp()/float(game.maxHp()),game.mana/float(game.maxMana()),
                  float(game.xp)/float(nextLevelExperience)}};
 hud_gauges::draw(gauges,game.time);
 txt(experience,experienceX,191-ProfileRise,12,Text);
 icon(item(Kind::Sword),sx+1089,227-ProfileRise,.43f);
 ornament_art::badge(ornament_art::Cuirass,sx+1251,227-ProfileRise);
 const Color attackColor=game.enchantmentTime(Spell::Fury)>0?spell_art::tint(Spell::Fury):Gold;
 const Color armorColor=game.enchantmentTime(Spell::StoneSkin)>0?spell_art::tint(Spell::StoneSkin):
                        game.defenseSeconds>0?shrine_art::accent(Game::DefenseGift):Muted;
 txt(TextFormat("ATAK  %d",game.displayedAttack()),sx+1101,220-ProfileRise,11,attackColor);
 txt("PANCERZ  "+statValueText(game.defense()),sx+1263,220-ProfileRise,11,armorColor);
 ornament_art::badge(ornament_art::Rank,sx+1089,194);
 txt(TextFormat("POZIOM  %d",game.level),sx+1101,187,15,Gold);
 const std::string gold=TextFormat("ZŁOTO  %lld",static_cast<long long>(game.goldBalance()));
 const float goldX=sx+std::min(1263.f,1400.f-textWidth(gold,15));
 ornament_art::badge(ornament_art::Coins,goldX-12,194);
 txt(gold,goldX,187,15,Gold);
 const char* names[]={"BROŃ","HEŁM","TARCZA","ZBROJA","BUTY","PIERŚCIEŃ"};for(int i=0;i<EquipSize;i++)slotDraw({Place::Equip,i},equipRect(i),names[i]);
 const Rectangle skills=skillsButton(),stats=statsButton();
 panel(skills,inventoryInputAllowed()&&inside(skills)?Card:Panel);center("UMIEJĘTNOŚCI",skills.x+skills.width*.5f,skills.y+7,13,Gold);
 panel(stats,inventoryInputAllowed()&&inside(stats)?Card:Panel);center("STATYSTYKI",stats.x+stats.width*.5f,stats.y+7,13,Gold);
 txt("PLECAK",sx+1080,346,11,Gold);
 const int occupied=int(std::count_if(game.bag.begin(),game.bag.end(),[](const Item& value){return !value.empty();}));
 const char* capacity=TextFormat("%02d / %d",occupied,int(game.bag.size()));
 txt(capacity,sx+1400-textWidth(capacity,11),346,11,Muted);
 for(int i=0;i<BagSize;i++)slotDraw({Place::Bag,bagIndex(i)},bagRect(i));
 bagScroll.draw(false);
 if(auto* chest=game.findChest(game.openedChest)){
  panel({sx+1076,584,328,116},rgb(17,29,30));
  txt("ŁUP: SKRZYNIA SKARBÓW",sx+1080,594,14,Gold);
  panel(corpseCloseRect(),gameplayInputAllowed()&&inside(corpseCloseRect())?Card:Panel);center("X",sx+1388,594,14,Gold);
  const int count=Game::lootCount(chest->loot);
  for(int i=0;i<ChestLootSize;i++)slotDraw({Place::Chest,i,chest->id},lootRect(i));
  for(int i=ChestLootSize;i<5;i++)panel(lootRect(i),rgb(19,29,31));
  panel(takeAllLootRect(),count&&gameplayInputAllowed()&&inside(takeAllLootRect())?Card:Panel);uiFrameBorder(takeAllLootRect(),1,count?Gold:Line);
  center("WEŹ WSZYSTKO",sx+1157,675,13,count?Gold:Muted);
  if(!count)txt("Skrzynia jest pusta.",sx+1240,677,11,Green);
 }else if(Enemy* corpse=game.findCorpse(game.openedCorpse)){
  panel({sx+1076,584,328,116},rgb(17,29,30));uiFrameBorder({sx+1076,584,328,116},1,Fade(Green,.6f));
  txt(std::string("ŁUP: ")+enemyInfo(corpse->type).name,sx+1080,594,14,Gold);
  panel(corpseCloseRect(),gameplayInputAllowed()&&inside(corpseCloseRect())?Card:Panel);center("X",sx+1388,594,14,Gold);
  const auto rows=syncCorpsePage();const int count=Game::lootCount(corpse->loot);
  for(int i=0;i<5;i++)slotDraw({Place::Corpse,rows.first[corpsePage]+i,corpse->id},lootRect(i));
  drawLootPages(corpsePage,rows.count);
  panel(takeAllLootRect(),count&&gameplayInputAllowed()&&inside(takeAllLootRect())?Card:Panel);uiFrameBorder(takeAllLootRect(),1,count?Gold:Line);
  center("WEŹ WSZYSTKO",sx+1157,675,13,count?Gold:Muted);
  if(!count)txt(corpse->type==CopperOwl?"Sowa odpoczywa.":"Ciało jest puste.",sx+1240,677,11,Green);
 }else{
  txt("W ZASIĘGU",sx+1080,lootRect(0).y-(bagRect(0).y-346),11,Gold);
  const auto n=nearbyEntries();
  const int pages=nearbyPages(n.size());
  nearbyPage=std::clamp(nearbyPage,0,pages-1);
  for(int i=0;i<5;i++){
   const int j=nearbyPage*5+i;const Rectangle r=lootRect(i);
   if(j>=int(n.size())){panel(r,rgb(19,29,31));continue;}
   const auto& entry=n[j];
   if(entry.target.kind==HoverKind::None){slotDraw(entry.slot,r);continue;}
   panel(r,gameplayInputAllowed()&&inside(r)?Card:Panel);
   if(entry.target.kind==HoverKind::Chest){
    if(const auto* c=game.findChest(entry.target.index))treasure_art::drawScaled(*c,{r.x+28.5f,r.y+25},.39f);
    center("Skrzynia",r.x+r.width*.5f,r.y+28,15,gameplayInputAllowed()&&inside(r)?Gold:Muted);
   }else if(entry.target.kind==HoverKind::Enemy){
    if(const auto* e=game.findEnemy(entry.target.index))
     nearby_portraits::draw(*e,r,(gameplayInputAllowed()&&inside(r))||(hovered.kind==HoverKind::Enemy&&hovered.index==e->id));
   }else if(const auto* e=game.findCorpse(entry.target.index))
    drawCorpseThumbnail(*e,r);
  }
  drawLootPages(nearbyPage,pages);
 }
 drawInspectionHud();
 gauges.tooltip();
 line(sx+1080,WorldH-20,sx+1400,WorldH-20,Line);
 txt("v0.47",sx+1370,WorldH-15,10,Muted);
}
struct ItemTooltipText {std::string label,name,stat,description,instruction,value;Color color;};
ItemTooltipText itemTooltipText(Item value,Slot source){
 ItemTooltipText text;Kind shape=archetype(value.kind);int slot=gearSlot(value.kind);
 text.color=rarity(value);text.label=rarityName(itemRarity(value));text.name=itemName(value);
 if(source.place==Place::Ground&&stackable(value.kind))text.name+="  × "+std::to_string(value.count);
 if(value.kind==Kind::DawnHeart)text.stat="Kompletny artefakt · pięć połączonych odłamków";
 else if(value.kind==Kind::DawnShard)text.stat="Artefakt fabularny · część "+std::to_string(std::clamp(value.tier-1,1,5))+" z 5";
 else if(isGrimoire(value.kind))text.stat=bookBonus(value.kind)+" · zamiast tarczy · bez bloku PPM";
 else if(value.kind==Kind::ScoutBoots&&!value.tier)text.stat="Strój początkowy · zwykłe tempo marszu";
 else if(slot>=0)text.stat=(slot==0||slot==5?"Atak +":"Pancerz +")+std::to_string(power(value));
 else if(isAmmo(value.kind)){
  const int bonus=ammoType(value.kind).bonus;
  text.stat=bonus?"Obrażenia z łuku +"+std::to_string(bonus):"Zwykła amunicja do łuku";
  if(source.place==Place::Bag&&game.activeAmmo().kind==value.kind)text.stat+=" · W KOŁCZANIE";
 }
 else if(value.kind==Kind::Health)text.stat="Odnawia 50 punktów zdrowia";
 else if(value.kind==Kind::Mushroom)text.stat="Po zjedzeniu odnawia 10 HP";
 else if(value.kind==Kind::Mana)text.stat="Odnawia 35 punktów many";
 else if(isTrophy(value.kind)){
  const bool forSamir=value.kind==Kind::CobraScale&&game.charmerVisiting()&&game.cobraQuest!=CobraQuest::Delivered;
  text.stat=forSamir?"Dla Samira lub na sprzedaż u Mirona":"Trofeum · na sprzedaż u Mirona";
 }
 else if(material(value.kind))text.stat=materialDescription(value.kind);
 else text.stat="Skarb znaleziony w ruinach";
 if(shape==Kind::Shield)text.stat+=" · "+shieldCondition(value);
 if(shape==Kind::Bow)text.stat+=" · zasięg zależy od naciągu";
 if(shape==Kind::Spear||shape==Kind::Dagger)text.stat+=" · pchnięcie w linii";
 if(regionalGear(value.kind))text.label+=std::string(" · ")+RegionNames[regionalRealm(value.kind)];
 if(isTrophy(value.kind))text.description=std::string("Źródło: ")+enemyInfo(trophyOwner(value.kind)).name;
 else text.description=gearDescription(value.kind);
 if(source.place==Place::Equip)text.instruction="Dwuklik LPM · zdejmij do plecaka";
 text.value="Wartość: "+std::to_string(itemSellValue(value))+" złota";
 if(value.count>1)text.value+=" / szt. · stos: "+std::to_string(itemStackValue(value))+" złota";
 return text;
}
Rectangle tooltipBounds(const ItemTooltipText& text){
 float width=std::clamp(std::max({360.f,textWidth(text.label,14)+34,textWidth(text.value,14)+34,textWidth(text.stat,14)+34,textWidth(text.description,14)+34,textWidth(text.instruction,14)+34}),360.f,560.f),height=(text.description.empty()?122.f:148.f)+(text.instruction.empty()?0:26.f);
 const bool centered=towerPanelOpen;
 return {std::clamp(mouse.x+20,8.f,(centered?W:viewWidth())-width-12),
         std::clamp(mouse.y+20,8.f,(centered?H:WorldH)-height-14),width,height};
}
void drawItemTooltip(Item value,Slot source,const std::string& instruction=""){
 ItemTooltipText text=itemTooltipText(value,source);if(!instruction.empty())text.instruction=instruction;Rectangle box=tooltipBounds(text);
 panel(box,rgb(12,22,25,250));rect(box.x,box.y,3,box.height,text.color);
 txt(text.label,box.x+17,box.y+12,14,text.color);
 float nameSize=20;while(nameSize>14&&textWidth(text.name,nameSize)>box.width-34)nameSize--;
 txt(text.name,box.x+17,box.y+34,nameSize,text.color);
 txt(text.stat,box.x+17,box.y+65,14,Gold);
 float row=box.y+90;
 if(!text.description.empty()){txt(text.description,box.x+17,row,14,Muted);row+=26;}
 txt(text.value,box.x+17,row,14,Gold);row+=26;
 if(!text.instruction.empty())txt(text.instruction,box.x+17,row,14,Muted);
}
void tooltip(){
 if(!inventoryInputAllowed()||dragging.place!=Place::None)return;
 // The world pass already picked the visible pose at this exact pointer.
 // Input events still make their own pick, including between render frames.
 const Slot source=worldPointerAllowed(mouse)?worldItemSlot(hovered):hoverSlot();
 Item* value=game.get(source);if(value&&!value->empty())drawItemTooltip(*value,source);
}
void overlay(){
 if(welcome||paused||(!help&&!game.dead()))return;shadeScreen(rgb(6,15,18,205));Rectangle r{340,172,760,548};panel(r,rgb(19,31,33));line(370,195,1070,195,Gold);diamond(720,222,6,9,Gold);
 if(game.dead()){center("ŻAR PRZYGASŁ",720,274,39,Text,true);center("Ruiny zatrzymały twoją wyprawę.",720,347,18,Muted);center("Naciśnij ENTER, aby rozpocząć od nowa.",720,411,17,Gold);center("Spróbuj zakładać lepszy sprzęt i unikać zamachów.",720,462,15,Muted);return;}
 center(welcome?"WITAJ W EMBERFALL":help?"PRZEWODNIK WĘDROWCA":"CHWILA ODDECHU",720,258,32,Text,true);
 center("Echa zapomnianych ruin",720,307,19,Gold);line(420,348,1020,348,Line);
 const char* keys[]={"W S A D","SHIFT","SPACJA","LPM","1–6 / C / K","PPM","R / F","PRZECIĄGNIJ"};const char* desc[]={"W — góra, S — dół, A — lewo, D — prawo.","Przytrzymaj z WSAD, aby biec 50% szybciej.","Przeturlaj się w kierunku ruchu lub ustawienia.","Miecz: kliknij. Łuk: przytrzymaj i puść.","Wybierz czar / rzuć go / otwórz księgę.","Użyj lub otwórz. Przytrzymaj, by bronić się tarczą.","Wypij miksturę zdrowia / many.","Zbierz łup lub grzyb do plecaka."};
 for(int i=0;i<8;i++){txt(keys[i],384,363+i*29,15,Gold);txt(desc[i],554,360+i*29,19,Text);}
 Rectangle b{540,613,360,57};panel(b,inside(b)?rgb(73,82,61):rgb(49,62,51));center(welcome?"WYRUSZ":"WRÓĆ DO GRY",720,629,21,Text);center("Z / X / V — umiejętności    ·    O — dziennik    ·    Q — broń    ·    F2 — dźwięk    ·    ESC — pauza",720,687,14,Muted);
}
namespace world_shadows {void draw();}
#include "intro_scene.hpp"
#include "tower_scene.hpp"
#include "merchant_ui.hpp"
#include "tower_rooms_ui.hpp"
#include "expedition_journal.hpp"
#include "developer_ui.hpp"
#include "game_menu.hpp"
bool centeredPanelOpen(){
 return stack_picker::active()||journal_ui::active||welcome||paused||developerMenuOpen||intro.active()||towerStory.active()||help||game.dead()||
        audioOpen||towerPanelOpen||statsOpen||skillsOpen||spellBookOpen||game.allocationRequired;
}
void finishGameplayFrame(double dt,V move,bool running,bool leftReleased,bool leftDown,bool trackAim=true){
 if(stack_picker::active())return;
 // Press and release already aim from the current pointer. Only an
 // ongoing hold needs a fresh pick between those two events.
 if(leftReleased){if(dragging.place!=Place::None)finishDrag();else releaseWorldAttack();}
 else if(trackAim){
  if(game.bowDrawing&&!game.bowReleaseQueued){if(worldPointerAllowed(mouse))aimWorldBow();else game.cancelBow();}
  if(game.holdingMelee()){if(worldPointerAllowed(mouse))game.aimMelee(combatAimFromPointer());else game.cancelMeleeHold();}
 }
 if(stack_picker::active())return;
 startTowerReturn();if(towerStory.active()||towerPanelOpen)return;
 if(game.bowDrawing&&!game.bowReleaseQueued&&!leftDown)game.cancelBow();
 if(game.holdingMelee()&&!leftDown)game.cancelMeleeHold();
 if(!statsOpen&&!skillsOpen&&!spellBookOpen)playClock.advance(game,dt,move,running);
 // A lethal strike or a kill by a projectile can open a blocking panel
 // during this tick. Its input handler will consume the next release.
 if(game.dead()||game.allocationRequired){
  dragging={};inventoryClicks.clear();waypointClicks.site=nullptr;
  return;
 }
 if(dragging.place==Place::Corpse&&game.openedCorpse!=dragging.owner)dragging={};
 if(dragging.place==Place::Chest&&game.openedChest!=dragging.owner)dragging={};
}
void input(double elapsed){
 const float dt=float(elapsed);
 playClock.beginInput();
 PanelPointer pointer(mouse,centeredPanelOpen());
 if(stack_picker::active()){stack_picker::input();return;}
 if(!IsWindowFocused()||(bagScroll.held&&(bagScroll.shop?!towerPanelOpen:!inventoryInputAllowed())))bagScroll.held=false;
 updateShieldInput(IsMouseButtonDown(MOUSE_BUTTON_RIGHT),IsWindowFocused());
 if(!gameplayInputAllowed()||!IsWindowFocused()){inventoryClicks.clear();waypointClicks.site=nullptr;minimapPan={};game.cancelMeleeHold();}
 else {inventoryClicks.moved(mouse.x,mouse.y);waypointClicks.moved(mouse);}
 if(!welcome&&IsWindowFocused()&&IsKeyPressed(KEY_F5)){
  developerMenuOpen=false;openSaveMenu();return;
 }
 if(journal_ui::active&&IsWindowFocused()){journal_ui::input();return;}
 if(developerMenuOpen||(menuPage!=MenuPage::Name&&IsKeyPressed(KEY_F3))){if(developerInput())return;}
 if(IsWindowFocused()&&quickPickerEvent(IsKeyPressed(KEY_ESCAPE),IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))return;
 if(menuInput(dt))return;
 if(intro.active()){introInput(dt);return;}
 startTowerReturn();if(towerStory.active()){towerInput(dt);return;}
 if(audioInput()){merchantClicks.clear();game.cancelBow();if(audioOpen)weaponWheelOpen=false;return;}
 if(towerPanelInput(dt))return;
 if(progressionInput()){
  if(game.allocationRequired&&!game.inTower())game.advanceEnemyDeaths(dt);
  game.cancelBow();weaponWheelOpen=false;return;
 }
 if(weaponWheelInput())return;
 if((IsKeyPressed(KEY_O)||(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&inside(journalRect())))&&journal_ui::open())return;
 if(helpAction(IsKeyPressed(KEY_F1),IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_ESCAPE)||
               (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&inside({540,613,360,57}))))return;
 if(game.dead()){
  game.advanceEnemyDeaths(dt);
  if(IsKeyPressed(KEY_ENTER)){
#ifndef EMBERFALL_PLAYER_BUILD
 if(developerActive)startDeveloperSession(true);else
#endif
 {
  const auto previous=game.difficulty;
  menuReturnToTitle();naming::value.clear();menuPageTo(MenuPage::Difficulty);menuSelection=int(previous);
 }}return;}
 if(!IsWindowFocused()){game.cancelBow();weaponWheelOpen=false;paused=true;dragging={};return;}
 bool interacted=false;
 if(IsKeyPressed(KEY_E)){
  interacted=game.inTower()?nearestTowerInteraction():interactInReach(gameplayShiftDown());
  if(interacted){
   dragging={};inventoryClicks.clear();waypointClicks.site=nullptr;
   if(towerStory.active()||towerPanelOpen)return;
  }else if(useNearbyFieldExit()){
   dragging={};nearbyPage=0;return;
  }
 }
 V move{};if(IsKeyDown(KEY_D))move=move+V{1,-1};if(IsKeyDown(KEY_A))move=move+V{-1,1};if(IsKeyDown(KEY_S))move=move+V{1,1};if(IsKeyDown(KEY_W))move=move+V{-1,-1};
 const bool running=gameplayShiftDown();
 playClock.sampleAttackHold(game,elapsed);
 const bool trackingAim=game.bowDrawing||game.holdingMelee();
 const bool leftPressed=IsMouseButtonPressed(MOUSE_BUTTON_LEFT),leftDown=IsMouseButtonDown(MOUSE_BUTTON_LEFT);
 const bool leftReleased=IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
 const float wheel=GetMouseWheelMove();
 const bool scrolling=!minimapPan.held&&bagScroll.pointer(false,wheel,!interacted&&leftPressed,leftDown,leftReleased);
 const bool mapGesture=scrolling||minimapPointer(!interacted&&leftPressed,leftDown,leftReleased,GetTime(),dt);
 if(!interacted){
  if(IsKeyPressed(KEY_SPACE))game.startRoll(move);
  gameplayShortcuts(IsKeyPressed);
  // A single frame can contain both presses. A successful interaction
  // must not toggle the same rune twice or act again on a different floor.
  const bool rightUsed=!mapGesture&&IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)&&rightClickWorldOrInventory();
  if(towerStory.active()||towerPanelOpen)return;
  if(IsKeyPressed(KEY_C))castGameplaySpell();
  if(IsKeyPressed(KEY_Z))activateSkillSlot(Skill::StrongCut);
  if(IsKeyPressed(KEY_X))activateSkillSlot(Skill::PiercingArrow);
  if(IsKeyPressed(KEY_V))activateSkillSlot(Skill::Healing);
  // The backpack handles the wheel over its own bounds.
  if(!mapGesture){
   if(overMinimap(mouse))zoomMinimap(wheel);
   else if(wheel!=0&&mouse.x>WorldW&&mouse.y>=594&&mouse.y<702)changeLootPage(wheel<0?1:-1);
   if(!rightUsed&&leftPressed)leftClickGameplay(move);
  }
  if(developerMenuOpen||towerStory.active()||towerPanelOpen||quickPickerSlot>=0)return;
 }
 finishGameplayFrame(elapsed,move,running,!mapGesture&&leftReleased,!mapGesture&&leftDown,trackingAim);
}
void integrationTests(){
 std::ofstream out("interaction-test-v43.txt");int count=0;
 auto check=[&](bool result,const char* label){out<<(result?"PASS: ":"FAIL: ")<<label<<"\n";out.flush();count++;if(!result)std::exit(2);};
 auto midpoint=[](Rectangle r){return Vector2{r.x+r.width/2,r.y+r.height/2};};
 check(game.ground.empty(),"normal startup contains no ground loot");
 // Use the clearing for nearby gear and the actual forest edge for the separate blocked-drop check.
 game.move({2,-2});
 check(game.walkable(game.player+V{-1,.8f})&&game.walkable(game.player+V{-1,1}),"nearby loot and drop target are on playable ground");
 game.addGround(item(Kind::Sword,1),game.player+V{-1,.8f});game.addGround(item(Kind::Health,0,2),game.player+V{0,-1});game.addGround(item(Kind::Helmet),game.player+V{1,0});
 Vector2 start=screen(game.ground[0].pos);mouse={start.x,start.y-14};Slot s=hoverSlot();check(s.place==Place::Ground&&s.index==game.ground[0].id,"map hit testing finds sword");
 const int freeSlot=game.stowTarget().index;
 clickWorldOrInventory();check(dragging.place==Place::Ground,"drag begins on nearby ground item through the click handler");mouse=midpoint(bagRect(7));finishDrag();check(freeSlot!=7&&game.bag[7].empty()&&game.bag[freeSlot].kind==Kind::Sword&&game.bag[freeSlot].tier==1,"map to backpack through pointer handlers");
 mouse=midpoint(bagRect(freeSlot));beginDrag(hoverSlot());mouse=midpoint(equipRect(0));finishDrag();check(game.equipment[0].tier==1&&game.bag[freeSlot].tier==0,"backpack to equipment swaps old weapon");
 mouse=midpoint(bagRect(0));beginDrag(hoverSlot());mouse=midpoint(equipRect(1));finishDrag();check(game.bag[0].count==5&&game.equipment[1].empty(),"invalid equipment drop keeps potion");
 const V clearing=game.player;
 for(float y=10;y<MapWalkMax-10;++y){
  const V edge{MapWalkMin+1.6f,y};
  if(game.walkable(edge)){game.player=edge;break;}
 }
 const V outside=game.player+V{-2.3f,0};
 check(outside.x<MapWalkMin&&distance(outside,game.player)<Game::DropRange,"edge is within reach of the test character");
 mouse=midpoint(bagRect(freeSlot));beginDrag(hoverSlot());mouse=screen(outside);finishDrag();
 game.player=clearing;
 check(game.bag[freeSlot].kind==Kind::Sword&&game.ground.size()==2,"a nearby drop outside the forest edge keeps the item in the bag");
 check(game.message.find("wolne pole")!=std::string::npos,"a blocked drop explains the placement error");
 game.bag[8]=item(Kind::DawnShard,2);mouse=midpoint(bagRect(8));beginDrag(hoverSlot());mouse=screen(game.player+V{-1,1});finishDrag();
 check(game.bag[8].kind==Kind::DawnShard&&game.ground.size()==2&&game.message.find("Serce Świtu")!=std::string::npos,
       "a protected shard keeps its own refusal instead of asking for a different tile");
 game.bag[8]={};
 mouse=midpoint(bagRect(freeSlot));beginDrag(hoverSlot());mouse=screen(game.player+V{-1,1});finishDrag();
 check(game.bag[freeSlot].empty()&&game.ground.size()==3&&game.ground.back().value.kind==Kind::Sword&&
       distance(game.ground.back().pos,game.player+V{-1,1})<.01f,"backpack to ground through pointer handlers");
 auto n=nearby();int helmet=-1;for(int j=0;j<int(n.size());j++)if(game.get({Place::Ground,n[j]})->kind==Kind::Helmet)helmet=j;
 check(helmet>=0&&helmet<5,"nearby loot tray contains helmet");mouse=midpoint(lootRect(helmet));beginDrag(hoverSlot());mouse=midpoint(equipRect(1));finishDrag();check(game.equipment[1].kind==Kind::Helmet,"loot tray directly to equipment");
 mouse=midpoint(bagRect(2));beginDrag(hoverSlot());mouse=midpoint(equipRect(2));finishDrag();check(game.equipment[2].kind==Kind::Shield,"shield equipped from backpack");
 mouse=midpoint(bagRect(0));game.hp=30;check(game.use(hoverSlot()),"consume pointed potion");check(game.hp==80&&game.bag[0].count==4,"potion updates health and stack");
 mouse=midpoint(bagRect(3));beginDrag(hoverSlot());mouse=screen({0,0});finishDrag();check(game.bag[3].kind==Kind::Boots,"out-of-range ground drop is cancelled");
 game.hp=game.maxHp();mouse={0,0};out<<"PASS: "<<count<<" interaction checks\n";
}
#include "visual_qa.hpp"
#include "hover_qa.hpp"
#include "roll_qa.hpp"
#include "audio_qa.hpp"
#include "inspection_qa.hpp"
#include "speed_shrine_qa.hpp"
#include "swing_qa.hpp"
#include "crowd_qa.hpp"
#include "progression_qa.hpp"
#include "advanced_magic_qa.hpp"
#include "controls_qa.hpp"
#include "corpse_qa.hpp"
#include "enemy_death_qa.hpp"
#include "patrol_qa.hpp"
#include "environment_qa.hpp"
#include "presentation_qa.hpp"
#include "motion_qa.hpp"
#include "pointer_qa.hpp"
#include "performance_qa.hpp"
#include "refresh_qa.hpp"
#include "forest_qa.hpp"
#include "graphics_qa.hpp"
#include "forest_squirrels_qa.hpp"
#include "ridge_qa.hpp"
#include "shadow_qa.hpp"
#include "mushroom_qa.hpp"
#include "bow_qa.hpp"
#include "skills_qa.hpp"
#include "intro_qa.hpp"
#include "tower_qa.hpp"
#include "tower_floors_qa.hpp"
#ifndef EMBERFALL_PLAYER_BUILD
#include "developer_qa.hpp"
#endif
#include "critical_healing_qa.hpp"
#include "hero_aa_qa.hpp"
#include "actor_aa_qa.hpp"
#include "tower_stairs_qa.hpp"
#include "tower_furniture_qa.hpp"
#include "tower_scenery_qa.hpp"
#include "dialogue_portraits_qa.hpp"
#include "desert_qa.hpp"
#include "desert_tumbleweeds_qa.hpp"
#include "four_regions_scenery_qa.hpp"
#include "borders_and_magma_qa.hpp"
#include "trade_qa.hpp"
#include "map_labels_qa.hpp"
#include "world_motion_qa.hpp"
int main(int argc,char**argv) {
    bool smoke=false,benchmark=false,integration=false,visualQA=false,hoverQA=false,hoverPassed=true,rollQA=false,large=false;
    bool audioQA=false,noAudio=false,audioPassed=true,startupSmoke=false,openGL=false,menuBenchmark=false,backgroundTest=false,mistQA=false,duckQA=false;
    bool introQA=false,introPassed=true,towerQA=false,towerPassed=true,towerFloorsQA=false,towerFloorsPassed=true;
    bool inspectionQA=false,inspectionPassed=true;
    bool swingQA=false,swingPassed=true;
    bool crowdQA=false,crowdPassed=true;
    bool progressionQA=false,progressionPassed=true;
    bool controlsQA=false,controlsPassed=true;
    bool corpseQA=false,corpsePassed=true,deathQA=false,deathPassed=true;
    bool patrolQA=false,patrolPassed=true;
    bool environmentQA=false,environmentPassed=true,startFullScreen=true;
    bool presentationQA=false,presentationPassed=true;
    bool motionQA=false,motionPassed=true;
    bool pointerQA=false,pointerPassed=true;
    bool performanceQA=false,performancePassed=true;
    int qualityOverride=-1;
    bool refreshQA=false,refreshPassed=true;
    bool keeperQA=false,ridgeQA=false,forestQA=false,squirrelQA=false,forestPassed=true,graphicsQA=false,graphicsPassed=true,mushroomQA=false,mushroomPassed=true,bowQA=false,bowPassed=true,skillsQA=false,skillsPassed=true;
    bool desertQA=false,tumbleweedQA=false,sceneryQA=false,bordersQA=false,desertPassed=true;
    bool shadowQA=false,shadowPassed=true,tradeQA=false,tradePassed=true,labelsQA=false,labelsPassed=true,worldMotionQA=false,worldMotionPassed=true;
    bool stairsQA=false,stairsPassed=true,towerArtQA=false,towerArtPassed=true,towerSceneryQA=false;
    bool combatQA=false,combatPassed=true;
    bool desertBenchmark=false,towerBenchmark=false,developerQA=false,developerPassed=true,developerSmoke=false;
#ifndef EMBERFALL_PLAYER_BUILD
    DeveloperLaunch developerLaunch;
#endif
    int frameLimit=0,benchmarkStrongCuts=0,benchmarkPiercingShots=0,desertRegionsVisited=0;
    for(int i=1;i<argc;i++){
        std::string arg=argv[i];
#ifndef EMBERFALL_PLAYER_BUILD
        if(parseDeveloperArgument(arg,i,argc,argv,developerLaunch))continue;
        if(arg=="--menu-benchmark"){menuBenchmark=true;frameLimit=900;}
        if(arg=="--trade-qa")tradeQA=true;
        if(arg=="--labels-qa")labelsQA=true;
        if(arg=="--world-motion-qa")worldMotionQA=true;
        if(arg=="--shadow-qa")shadowQA=true;
        if(arg=="--desert-qa")desertQA=true;
        if(arg=="--desert-tumbleweeds-qa"){desertQA=true;tumbleweedQA=true;}
        if(arg=="--scenery-four-regions-qa"){desertQA=true;sceneryQA=true;}
        if(arg=="--borders-and-magma-qa"){desertQA=true;bordersQA=true;}
        if(arg=="--stairs-qa")stairsQA=true;
        if(arg=="--tower-art-qa")towerArtQA=true;
        if(arg=="--tower-scenery-qa"){towerArtQA=true;towerSceneryQA=true;}
        if(arg=="--combat-qa")combatQA=true;
        if(arg=="--dev-qa")developerQA=true;
        if(arg=="--dev-smoke"){developerSmoke=true;frameLimit=180;developerLaunch.enabled=true;}
        if(arg=="--smoke"){smoke=true;frameLimit=180;}
        if(arg=="--benchmark"){benchmark=true;frameLimit=900;}
        if(arg=="--desert-benchmark"){benchmark=true;desertBenchmark=true;frameLimit=900;}
        if(arg=="--tower-benchmark"){benchmark=true;towerBenchmark=true;frameLimit=900;}
        if(arg=="--benchmark-long"){benchmark=true;frameLimit=1800;}
        if(arg=="--profile"){benchmark=true;frameLimit=600;performance.enabled=true;}
        if(arg=="--integration"){integration=true;smoke=true;frameLimit=180;}
        if(arg=="--visual-qa")visualQA=true;
        if(arg=="--hover-qa")hoverQA=true;
        if(arg=="--roll-qa")rollQA=true;
        if(arg=="--audio-qa")audioQA=true;
        if(arg=="--inspection-qa")inspectionQA=true;
        if(arg=="--swing-qa")swingQA=true;
        if(arg=="--crowd-qa")crowdQA=true;
        if(arg=="--progression-qa")progressionQA=true;
        if(arg=="--controls-qa")controlsQA=true;
        if(arg=="--corpse-qa")corpseQA=true;
        if(arg=="--death-qa")deathQA=true;
        if(arg=="--patrol-qa")patrolQA=true;
        if(arg=="--environment-qa")environmentQA=true;
        if(arg=="--presentation-qa")presentationQA=true;
        if(arg=="--motion-qa")motionQA=true;
        if(arg=="--pointer-qa")pointerQA=true;
        if(arg=="--performance-qa")performanceQA=true;
        if(arg=="--refresh-qa")refreshQA=true;
        if(arg=="--forest-qa")forestQA=true;
        if(arg=="--forest-squirrels-qa"){forestQA=true;squirrelQA=true;}
        if(arg=="--graphics-qa")graphicsQA=true;
        if(arg=="--ridge-qa"){ridgeQA=true;graphicsQA=true;}
        if(arg=="--keeper-qa"){keeperQA=true;graphicsQA=true;}
        if(arg=="--marsh-mist-qa"){mistQA=true;graphicsQA=true;}
        if(arg=="--marsh-ducks-qa"){duckQA=true;graphicsQA=true;}
        if(arg=="--mushroom-qa")mushroomQA=true;
        if(arg=="--bow-qa")bowQA=true;
        if(arg=="--skills-qa")skillsQA=true;
        if(arg=="--intro-qa")introQA=true;
        if(arg=="--tower-qa")towerQA=true;
        if(arg=="--tower-floors-qa")towerFloorsQA=true;
#endif
        if(arg=="--fullscreen")startFullScreen=true;
        if(arg=="--windowed")startFullScreen=false;
        if(arg=="--no-audio")noAudio=true;
        if(arg=="--background-test")backgroundTest=true;
        if(arg=="--startup-smoke"){startupSmoke=true;frameLimit=180;}
        if(arg=="--opengl")openGL=true;
        if(arg=="--dxgi")openGL=false;
        if(arg=="--native-world")nativeWorldRendering=true;
        static const char* qualityFlags[]={"--quality=auto","--quality=low","--quality=medium","--quality=high","--quality=ultra"};
        for(int i=0;i<5;i++)if(arg==qualityFlags[i])qualityOverride=i;
        if(arg=="--large")large=true;
    }
    if((backgroundTest&&!noAudio)||((mistQA||duckQA||tumbleweedQA||sceneryQA||bordersQA||towerSceneryQA)&&!backgroundTest))return 3;
    if(backgroundTest)startFullScreen=false;
    fs::path exe=fs::absolute(argv[0]).parent_path();
    if(fs::exists(exe/"assets"))fs::current_path(exe);
    else if(fs::exists(exe.parent_path()/"assets"))fs::current_path(exe.parent_path());
    startupLog.open();startupLog.write("Emberfall v0.47: startup");
    startupLog.write(PlayerBuild?"Build edition: player":"Build edition: developer");
    SetTraceLogCallback(startupTrace);
    SetTraceLogLevel(LOG_INFO);
    if(openGL)sync_present::useOpenGL();
    // The offscreen world is antialiased already. Multisampling the final
    // pixel-aligned fullscreen texture only adds an unnecessary resolve pass.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE|FLAG_WINDOW_HIGHDPI|FLAG_VSYNC_HINT|(backgroundTest?(FLAG_WINDOW_HIDDEN|FLAG_WINDOW_ALWAYS_RUN|FLAG_WINDOW_UNDECORATED):0));
    startupLog.write("Creating graphics window");
    InitWindow((large||backgroundTest)?1920:W,(large||backgroundTest)?1080:H,"Emberfall - Echa zapomnianych ruin | v0.47");
    if(!IsWindowReady()){startupLog.write("ERROR: graphics window initialization failed");return 1;}
    game_cursor::initialize();
    startupLog.write("Graphics window ready; native Windows cursor enabled");SetTraceLogLevel(LOG_WARNING);
    SetWindowMinSize(1152,720);SetExitKey(KEY_NULL);watchWindowRestore();updateFramePacing(true);
    if(startFullScreen)toggleFullScreen();
    else if(!backgroundTest)centerWindowed(GetCurrentMonitor(),GetScreenWidth(),GetScreenHeight());
    bool diagnostic=deathQA||worldMotionQA||labelsQA||tradeQA||shadowQA||desertQA||towerArtQA||stairsQA||combatQA||developerQA||towerFloorsQA||towerQA||introQA||smoke||benchmark||integration||visualQA||hoverQA||rollQA||audioQA||inspectionQA||swingQA||crowdQA||progressionQA||controlsQA||corpseQA||patrolQA||environmentQA||presentationQA||motionQA||pointerQA||performanceQA||refreshQA||forestQA||graphicsQA||mushroomQA||bowQA||skillsQA;
    if(!diagnostic){game=Game(std::random_device{}());intro={};towerStory={};welcome=true;paused=false;menuPageTo(MenuPage::Home);}
    // Profiles, captures and background runs never use the player's settings.
    const bool controlledRun=diagnostic||backgroundTest||startupSmoke||developerSmoke||menuBenchmark;
    if(qualityOverride>=0)graphicsQuality.select({graphics::Mode(qualityOverride),qualityOverride==0&&!nativeWorldRendering});
    else if(controlledRun)graphicsQuality.select({});
    else{
        try{loadGraphicsSettings(saves::defaultRoot().parent_path()/"graphics.cfg");}
        catch(const std::exception&){graphicsQuality.select({});}
    }
    if(nativeWorldRendering)graphicsQuality.settings.dynamic=false;
    RenderTimer gpuTimer;
    if(!controlledRun||qualityOverride==0)gpuTimer.init();
    startupLog.write("Generating world graphics");
    try{startup_shaders::init(saves::defaultRoot().parent_path()/"shader-cache");}
    catch(const std::exception&){startupLog.write("Local shader cache unavailable");}
    makeArt();fallen_art::init();desert_art::make();sand_prison::make();initHoverArt();makeSkillArt();makeTowerRoomArt();tower_stairs::make();tower_furniture::make();dialogue_portraits::load();startupLog.write("World graphics ready");
    startupLog.write(TextFormat("Local shader cache: reused %d, stored %d",startup_shaders::cache.hits,startup_shaders::cache.writes));
    enemy_death_fx::init();
    audioSystem.init(!deathQA&&!worldMotionQA&&!labelsQA&&!tradeQA&&!shadowQA&&!desertQA&&!towerArtQA&&!stairsQA&&!combatQA&&!noAudio&&!developerQA&&!towerFloorsQA&&!towerQA&&!introQA&&!visualQA&&!hoverQA&&!rollQA&&!inspectionQA&&!swingQA&&!crowdQA&&!controlsQA&&!corpseQA&&!patrolQA&&!environmentQA&&!presentationQA&&!motionQA&&!pointerQA&&!performanceQA&&!refreshQA&&!forestQA&&!graphicsQA&&!mushroomQA&&!bowQA&&!skillsQA,!deathQA&&!worldMotionQA&&!labelsQA&&!tradeQA&&!shadowQA&&!desertQA&&!towerArtQA&&!stairsQA&&!combatQA&&!noAudio&&!startupSmoke&&!developerQA&&!( towerFloorsQA||towerQA||introQA||smoke||benchmark||visualQA||hoverQA||rollQA||audioQA||inspectionQA||swingQA||crowdQA||progressionQA||controlsQA||corpseQA||patrolQA||environmentQA||presentationQA||motionQA||pointerQA||performanceQA||refreshQA||forestQA||graphicsQA||mushroomQA||bowQA||skillsQA));
    startupLog.write(noAudio?"Audio skipped (--no-audio)":"Audio initialization complete");
#ifndef EMBERFALL_PLAYER_BUILD
    if(developerLaunch.enabled&&!diagnostic){
        developerSelection=developerLaunch.destination>=0?developerLaunch.destination:0;
        if(developerLaunch.destination>=0&&developerLaunch.error.empty())startDeveloperSession(true);
        else{openDeveloperMenu();developerError=developerLaunch.error;}
    }
#endif
    if(smoke||benchmark)welcome=false;
    if(benchmark)game.skillRanks={1,1};
    if(desertBenchmark){game.activateField(WorldLocation::Desert);game.collectedFragments=1;game.dawnQuest=DawnQuest::AtTower;game.player=DesertArrival;game.messageTime=0;}
    if(towerBenchmark){game.enterMageTower();game.dawnQuest=DawnQuest::AtTower;game.messageTime=0;}
    if(worldMotionQA)worldMotionPassed=runWorldMotionQA();
    if(labelsQA)labelsPassed=runMapLabelsQA();
    if(tradeQA)tradePassed=runTradeQA();
    if(shadowQA)shadowPassed=runShadowQA();
    if(bordersQA)desertPassed=runBordersAndMagmaQA(std::getenv("EMBERFALL_BORDER_REVIEW"));
    else if(sceneryQA)desertPassed=runFourRegionsSceneryQA(std::getenv("EMBERFALL_SCENERY_REVIEW"));
    else if(desertQA)desertPassed=tumbleweedQA?runDesertTumbleweedsQA(std::getenv("EMBERFALL_TUMBLEWEED_REVIEW")):runDesertQA();
    if(towerArtQA)towerArtPassed=runTowerFurnitureQA();
    if(towerSceneryQA){
        const char* review=std::getenv("EMBERFALL_TOWER_REVIEW");
        towerArtPassed=runTowerSceneryQA(review)&&towerArtPassed;
        towerArtPassed=runDialoguePortraitQA(review)&&towerArtPassed;
    }
    if(stairsQA)stairsPassed=runTowerStairsQA();
    if(combatQA){
        combatPassed=runCriticalHealingQA();
        if(backgroundTest&&noAudio)if(const char* review=std::getenv("EMBERFALL_HERO_AA_REVIEW"))
            combatPassed=runHeroEdgeQA(review)&&combatPassed;
        if(backgroundTest&&noAudio)if(const char* review=std::getenv("EMBERFALL_ACTOR_AA_REVIEW"))
            combatPassed=runActorEdgeQA(review)&&combatPassed;
    }
#ifndef EMBERFALL_PLAYER_BUILD
    if(developerQA)developerPassed=runDeveloperQA(backgroundTest&&noAudio?std::getenv("EMBERFALL_DEV_REVIEW"):nullptr);
#endif
    if(skillsQA)skillsPassed=runSkillsQA();
    if(towerQA)towerPassed=runTowerQA();
    if(towerFloorsQA)towerFloorsPassed=runTowerFloorsQA();
    if(introQA)introPassed=runIntroQA();
    if(bowQA)bowPassed=runBowQA(backgroundTest&&noAudio?std::getenv("EMBERFALL_ARROW_REVIEW"):nullptr);
    if(mushroomQA)mushroomPassed=runMushroomQA();
    if(graphicsQA){
        const char* review=backgroundTest&&noAudio?std::getenv("EMBERFALL_MARSH_REVIEW"):nullptr;
        if(keeperQA)graphicsPassed=runKeeperQA(review);
        if(ridgeQA)graphicsPassed=runRidgeQA(backgroundTest&&noAudio?std::getenv("EMBERFALL_RIDGE_REVIEW"):nullptr)&&graphicsPassed;
        else if(duckQA)graphicsPassed=runMarshDucksQA(review)&&graphicsPassed;
        else if(mistQA)graphicsPassed=runMarshMistQA(review)&&graphicsPassed;
        else if(!keeperQA)graphicsPassed=runGraphicsQA(review);
    }
    if(forestQA)forestPassed=squirrelQA?runForestSquirrelsQA(backgroundTest&&noAudio?std::getenv("EMBERFALL_SQUIRREL_REVIEW"):nullptr):runForestQA();
    if(refreshQA)refreshPassed=runRefreshQA();
    if(pointerQA)pointerPassed=runPointerQA();
    if(performanceQA)performancePassed=runPerformanceQA();
    if(motionQA)motionPassed=runMotionQA(startFullScreen);
    if(integration)integrationTests();
    const bool visualPassed=!visualQA||exportVisualQA();
    if(hoverQA)hoverPassed=runHoverQA();
    if(rollQA)exportRollQA();
    if(audioQA)audioPassed=runAudioQA(noAudio);
    if(inspectionQA){
        const char* review=backgroundTest&&noAudio?std::getenv("EMBERFALL_INSPECTION_REVIEW"):nullptr;
        inspectionPassed=runInspectionQA(review?review:"qa-v13");
        if(backgroundTest&&noAudio)if(const char* out=std::getenv("EMBERFALL_SHRINE_REVIEW"))
            inspectionPassed=runShrineQA(out)&&inspectionPassed;
    }
    if(swingQA)swingPassed=runSwordMotionQA();
    if(crowdQA)crowdPassed=runCrowdQA();
    if(progressionQA){
        progressionPassed=runProgressionQA();
        if(backgroundTest&&noAudio)if(const char* out=std::getenv("EMBERFALL_SPELL_REVIEW"))
            progressionPassed=runAdvancedMagicQA(out)&&progressionPassed;
    }
    if(controlsQA)controlsPassed=runControlsQA();
    if(corpseQA)corpsePassed=runCorpseQA();
    if(deathQA)deathPassed=runEnemyDeathQA();
    if(patrolQA)patrolPassed=runPatrolQA();
    if(environmentQA)environmentPassed=runEnvironmentQA();
    if(presentationQA)presentationPassed=runPresentationQA();
    ScreenshotWriter screenshots(developerSmoke?"screenshots/emberfall-dev-startup.png":
                                 startupSmoke?"screenshots/emberfall-startup.png":"screenshots/emberfall-v37.png");
    int frame=0;
    std::vector<double> cpuTimes,frameTimes,endTimes,presentTimes;
    double previous=GetTime();
    bool wasMeasuring=false;
    auto lastRealm=game.location;
    while(!exitRequested&&!deathQA&&!worldMotionQA&&!labelsQA&&!tradeQA&&!shadowQA&&!desertQA&&!towerArtQA&&!stairsQA&&!combatQA&&!developerQA&&!towerFloorsQA&&!towerQA&&!introQA&&!visualQA&&!hoverQA&&!rollQA&&!audioQA&&!inspectionQA&&!swingQA&&!crowdQA&&!progressionQA&&!controlsQA&&!corpseQA&&!patrolQA&&!environmentQA&&!presentationQA&&!motionQA&&!pointerQA&&!performanceQA&&!refreshQA&&!forestQA&&!graphicsQA&&!mushroomQA&&!bowQA&&!skillsQA&&!WindowShouldClose()){
        double begin=GetTime();double elapsed=begin-previous;previous=begin;
        performance.begin();
        const double frameSeconds=std::clamp(elapsed,0.0,.05);
        const float dt=float(frameSeconds);
        updateWindowPlacement();
        updateFramePacing();
        refreshDisplayLayout();
        bool displayChanged=displayAction(IsKeyPressed(KEY_F11));
        if(displayChanged)refreshDisplayLayout();
        if(smoke||benchmark){
            if(benchmark&&game.allocationRequired){Attributes points{};points[int(Attribute::MagicPower)]=game.attributePoints;game.distribute(points);SkillRanks learned{};learned[0]=game.skillPoints;game.trainSkills(learned);statsOpen=skillsOpen=false;}
            playClock.beginInput();playClock.advance(game,1./60,{});game.hp=game.maxHp();
            if(towerBenchmark){
                int floor=std::min(4,frame/180);if(game.towerFloor!=floor){game.towerFloor=floor;game.effects.clear();}
                V next=TowerCenter+V{std::cos(frame*.012f)*2.8f,std::sin(frame*.012f)*2.8f};
                if(!game.sandTrapped()&&game.walkable(next)){game.animation.advance(next.x-game.player.x,next.y-game.player.y,1.f/60,true);game.player=next;}
                game.towerRuneMask=7;mouse={0,0};
            }
            if(desertBenchmark){
                if(frame%100==0)desertRegionsVisited++;
                const V views[]={DesertArrival,DesertOasis+V{0,-5},DesertBossHome+V{0,-4},DesertFountains[0]+V{1.6f,0},DesertFountains[1]+V{1.6f,0},{35,2},{69,35},{35,69},{69,69}};
                if(frame==205)if(auto* boss=game.findEnemy(DesertBossId))boss->sandPrisonCd=.2f;
                V center=views[std::min(8,frame/100)];V next=center+V{std::cos(frame*.04f),std::sin(frame*.04f)}*.7f;
                if(!game.sandTrapped()&&game.walkable(next)){game.animation.advance(next.x-game.player.x,next.y-game.player.y,1.f/60,true);game.player=next;}
                if(frame%64==0)game.attack();if(frame%90==0){game.mana=float(game.maxMana());game.spell({0,1});}game.level=100;game.xp=0;
                for(const auto& enemy:game.enemies)if(enemy.alive){Vector2 p=screen(enemy.pos);p.y-=35;if(worldPointerAllowed(p)){mouse=p;break;}}
            }
            if(benchmark&&!towerBenchmark&&!desertBenchmark){
                if(frame==300)game.selectWeapon(1);if(frame==600)game.selectWeapon(0);
                V next{24+std::sin(frame*.004f)*17,24+std::cos(frame*.004f)*17};
                if(!game.rolling())game.animation.advance(next.x-game.player.x,next.y-game.player.y,1.f/60,true);
                game.player=next;
                if(frame%95==0&&!game.bowDrawing)game.startRoll({std::cos(frame*.004f),-std::sin(frame*.004f)});
                if(frame%120==0&&archetype(game.equipment[0].kind)==Kind::Sword&&game.strongCut())benchmarkStrongCuts++;
                if(frame%32==0)game.attack();
                if(archetype(game.equipment[0].kind)==Kind::Bow){
                    V aim{1,0};for(const auto& e:game.enemies)if(e.alive&&distance(e.pos,game.player)<12){aim=e.pos-game.player;break;}
                    if(frame%90==0){game.preparePiercingArrow();game.beginBow(aim);}if(game.bowDrawing)game.aimBow(aim);if(frame%90==45){bool piercing=game.piercingArrowArmed;if(game.releaseBow()&&piercing)benchmarkPiercingShots++;}
                }
                if(frame%90==0){game.mana=float(game.maxMana());V aim{};for(const auto& e:game.enemies)if(e.alive&&distance(e.pos,game.player)<8){aim=e.pos-game.player;break;}game.spell(aim);}
                // Include hover picking and the outline pass in the performance test.
                for(const Enemy& enemy:game.enemies)if(enemy.alive){
                    Vector2 p=screen(enemy.pos);p.y-=enemy.type==0?18:enemy.type==1?36:enemy.type==2?66:92;
                    if(worldPointerAllowed(p)){mouse=p;break;}
                }
            }
        }else if(menuBenchmark)menuClock+=dt;
        else if(!displayChanged){
            const bool fullscreen=fullScreen();
            const float uiScale=renderScale;
            if(lastWorldScale>0&&!welcome&&!paused)renderScale=lastWorldScale;
            input(frameSeconds);
            renderScale=uiScale;
            if(fullscreen!=fullScreen())refreshDisplayLayout();
        }
        const bool storyPlaying=intro.active()||towerStory.active();
        const bool menuBlocking=stack_picker::active()||journal_ui::active||developerMenuOpen||welcome||help||paused||audioOpen||statsOpen||skillsOpen||spellBookOpen||weaponWheelOpen||quickPickerSlot>=0;
        audioSystem.update(dt,game,menuBlocking||towerPanelOpen||storyPlaying,smoke||benchmark||IsWindowFocused(),
                           storyPlaying&&!menuBlocking,towerPanelOpen&&!menuBlocking&&game.merchantReachable(),&towerStory,
                           towerPanelOpen&&!menuBlocking&&game.inTower()&&towerPanelObject>=0&&towerPanelObject<int(game.furnishings().size())&&
                           game.furnishings()[towerPanelObject].type==7);
        const bool measure=graphicsQuality.adaptive()&&(!controlledRun||qualityOverride==0)&&
            (IsWindowFocused()||benchmark)&&!IsWindowMinimized()&&!displayChanged&&!welcome&&!paused&&!help&&
            !stack_picker::active()&&!journal_ui::active&&!statsOpen&&!skillsOpen&&!developerMenuOpen&&!towerPanelOpen&&!intro.active()&&!towerStory.active()&&
            !audioOpen&&!spellBookOpen&&!weaponWheelOpen&&quickPickerSlot<0&&!game.dead()&&!game.allocationRequired;
        if(measure){
            if(!wasMeasuring||lastRealm!=game.location)graphicsQuality.resetSamples();
            graphicsQuality.resize(canvas.texture.width);
            gpuTimer.begin();
        }
        wasMeasuring=measure;lastRealm=game.location;
        performance.end(RenderStage::Update);
        renderScene();
        gpuTimer.end();
        const double sceneMs=measure?(GetTime()-begin)*1000:0;
        if(frame==0)startupLog.write("First scene rendered");
        BeginDrawing();
        presentCanvas();
        if(((smoke||startupSmoke||developerSmoke)&&frame==119)||(!smoke&&!benchmark&&IsKeyPressed(KEY_F12))){
            screenshots.submit(presentedImage());
        }
        double submitted=GetTime();double cpu=submitted-begin;EndDrawing();double ended=GetTime();performance.end(RenderStage::Present,true);finishFramePacing();double shown=GetTime();
        if(measure){
            const double budget=std::max(1000./60,1000.*swapInterval/refreshHz);
            graphicsQuality.sample(gpuTimer.workMs(sceneMs,cpu*1000),(shown-begin)*1000,budget,renderScale);
        }
        if(frame==0){startupLog.write("First frame presented");startupLog.write(pacingName());if(*sync_present::error())startupLog.write(sync_present::error());}
        if(frameLimit&&frame>60){cpuTimes.push_back(cpu*1000);frameTimes.push_back(elapsed*1000);endTimes.push_back((ended-submitted)*1000);presentTimes.push_back((shown-ended)*1000);}
        frame++;
        if(frameLimit&&frame>=frameLimit)break;
    }
    if(frameLimit&&!cpuTimes.empty()){
        std::sort(cpuTimes.begin(),cpuTimes.end());std::sort(frameTimes.begin(),frameTimes.end());
        std::ofstream f(menuBenchmark?"menu-benchmark.txt":developerSmoke?"dev-startup-v43.txt":desertBenchmark?"desert-benchmark-v43.txt":towerBenchmark?"tower-benchmark-v43.txt":startupSmoke?"startup-smoke.txt":benchmark?(startFullScreen?"benchmark-v43-fullscreen.txt":large?"benchmark-v43-large.txt":"benchmark-v43.txt"):"smoke-test-v43.txt");
        f<<"Build edition: "<<(PlayerBuild?"player":"developer")<<"\nFrames: "<<frame<<"\nWindow: "<<GetScreenWidth()<<"x"<<GetScreenHeight()
         <<"\nFullscreen: "<<(fullScreen()?"yes":"no")
         <<"\nRefresh rate (Hz): "<<refreshHz<<"\nV-sync interval: "<<swapInterval
         <<"\nPresentation clock: "<<pacingName()
         <<"\nDXGI synchronized presents: "<<sync_present::presentCount()
         <<"\nOccluded presentations: "<<sync_present::occludedCount()
         <<"\nSuppressed native swaps: "<<sync_present::suppressedSwaps()
         <<"\nActual presentation interval: "<<sync_present::lastSyncInterval()
         <<"\nPresentation fallback: "<<sync_present::error()
         <<"\nStrong cuts performed: "<<benchmarkStrongCuts<<"\nPiercing arrows fired: "<<benchmarkPiercingShots
         <<"\nDeveloper mode: "<<developerActive<<"\nDeveloper menu open: "<<developerMenuOpen<<"\nDeveloper destination: "
#ifndef EMBERFALL_PLAYER_BUILD
         <<DeveloperDestinations[developerSelection].id
#else
         <<"unavailable"
#endif
         <<"\nWorld location: "<<(game.inTower()?"mage-tower":game.inRidge()?"eclipse-ridge":game.inMarsh()?"swamp":game.inVolcano()?"volcano":game.inDesert()?"desert":"forest")<<"\nBenchmark scenario: "<<(desertBenchmark?"desert":towerBenchmark?"tower":"forest")<<"\nDesert areas visited: "<<desertRegionsVisited
         <<"\nSand prisons cast: "<<(game.inDesert()&&game.findEnemy(DesertBossId)?game.findEnemy(DesertBossId)->sandPrisonCasts:0)
         <<"\nTower floor: "<<game.towerFloor+1<<"\nIntro active: "<<intro.active()<<"\nDeveloper error: "<<developerError
         <<"\nMain menu open: "<<welcome<<"\nPause menu open: "<<paused
         <<"\nAudio device opened: "<<(audioSystem.available?"yes":"no")
         <<"\nDynamic resolution: "<<(graphicsQuality.settings.dynamic?"on":"off")
         <<"\nGraphics detail: "<<int(graphicsQuality.active)<<"\nWorld scale target: "<<graphicsQuality.percent()<<"%"
         <<"\nNative canvas: "<<canvas.texture.width<<"x"<<canvas.texture.height
         <<"\nDesert background buffer: "<<desert_art::mountainBackdrop.texture.width<<'x'<<desert_art::mountainBackdrop.texture.height
         <<"\nHidden background diagnostic: "<<(backgroundTest?"yes":"no")
         <<"\nWindow hidden: "<<(IsWindowHidden()?"yes":"no")
         <<(backgroundTest?"\nDiagnostic loop rate (not foreground FPS): ":"\nAverage FPS: ")<<1000/(std::accumulate(frameTimes.begin(),frameTimes.end(),0.0)/frameTimes.size())
         <<"\nCPU frame mean (ms): "<<std::accumulate(cpuTimes.begin(),cpuTimes.end(),0.0)/cpuTimes.size()
         <<"\nEndDrawing mean (ms): "<<std::accumulate(endTimes.begin(),endTimes.end(),0.0)/endTimes.size()
         <<"\nPresentation mean (ms): "<<std::accumulate(presentTimes.begin(),presentTimes.end(),0.0)/presentTimes.size()
         <<"\nCPU frame p95 (ms): "<<cpuTimes[size_t(cpuTimes.size()*.95)]
         <<"\nCPU frame p99 (ms): "<<cpuTimes[size_t(cpuTimes.size()*.99)]
         <<"\nFrame p95 (ms): "<<frameTimes[size_t(frameTimes.size()*.95)]
         <<"\nFrame p99 (ms): "<<frameTimes[size_t(frameTimes.size()*.99)]
         <<"\nFrame max (ms): "<<frameTimes.back()
         <<"\nFrames over 25 ms: "<<std::count_if(frameTimes.begin(),frameTimes.end(),[](double ms){return ms>25;})<<"\n";
        if(developerSmoke){
            f<<"Developer level: "<<game.level<<"\nDeveloper arrows: "<<game.ammoCount()
             <<"\nDeveloper health potions: "<<game.bagCount(Kind::Health)
             <<"\nDeveloper mana potions: "<<game.bagCount(Kind::Mana)
             <<"\nDeveloper learned spells: "<<game.learnedSpells<<"\nDeveloper skill ranks:";
            for(int rank:game.skillRanks)f<<' '<<rank;
            f<<'\n';
        }
    }
    const bool screenshotsSaved=screenshots.finish();
    if(!screenshotsSaved)startupLog.write("WARNING: Could not save screenshot");
    performance.save();gpuTimer.unload();
    dialogue_portraits::unload();charmer_art::unload();
    startupLog.write("Shutting down");game_cursor::shutdown();audioSystem.shutdown();
    sync_present::shutdown();
    enemy_death_fx::unload();
    arrow_impact_art::unload();spell_art::unload();inventory_icons::unload();world_shadows::unload();actor_art::finishShadowFrame();fallen_art::unload();unloadHoverArt();unloadSkillArt();unloadTowerRoomArt();tower_stairs::unload();tower_furniture::unload();desert_art::unload();sand_prison::unload();treasure_art::unload();
    forest_tree_art::unloadLitter();
    ridge_art::unload();marsh_pond_life::unload();desert_tumbleweeds::unload();forest_squirrels::unload();marsh_ducks::unload();marsh_lantern::unload();marsh_art::unload();marsh_roots_art::unload();hero_portrait::unload();regional_enemy_art::unload();volcano_actors::unload();volcano_art::unload();caldera_attack_art::unload();scarab_wave_art::unload();fountain_art::unload();shrine_art::unload();guardian_art::unload();menu_scene::unload();actor_art::unloadCreatureBatch();hero_paint::unload();creature_paint::unload();for(auto& t:propArt)UnloadRenderTexture(t);
    ground_items::unload();eldrin_art::unload();caldera_magma::unload();minimap_marker::unload();ornament_art::unload();wheel_art::unload();hud_gauges::unload();actor_art::unloadEdgeCoverage();power_fx::unload();wind_post::unload();forest_water::unload();forest_cliff::unload();terrain_surface::unload();unloadPausedWorld();UnloadRenderTexture(terrain);UnloadTexture(minimapTerrain);if(canvas.id)UnloadRenderTexture(canvas);if(worldCanvas.id)UnloadRenderTexture(worldCanvas);
    if(wildMushrooms.id)UnloadTexture(wildMushrooms);
    plant_filter::unload();
    typography.clear();CloseWindow();return visualPassed&&hoverPassed&&deathPassed&&worldMotionPassed&&labelsPassed&&swingPassed&&tradePassed&&shadowPassed&&desertPassed&&towerArtPassed&&stairsPassed&&combatPassed&&developerPassed&&towerFloorsPassed&&towerPassed&&introPassed&&audioPassed&&inspectionPassed&&crowdPassed&&progressionPassed&&controlsPassed&&corpsePassed&&patrolPassed&&environmentPassed&&presentationPassed&&motionPassed&&pointerPassed&&performancePassed&&refreshPassed&&forestPassed&&graphicsPassed&&mushroomPassed&&bowPassed&&skillsPassed&&(!controlledRun||screenshotsSaved)?0:2;
}




