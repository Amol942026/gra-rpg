#pragma once
#include "interaction_motion.hpp"
#include "sprite_outline.hpp"
// Reusable hover outline. Do not spread opacity across atlas cell boundaries.
inline Texture2D atlasOutline(const unsigned char* alpha,int Width,int Height,int CellW,int CellH,int Radius){
 Image border=GenImageColor(Width,Height,BLANK);
 auto* edge=static_cast<Color*>(border.data);
 constexpr int Opaque=96;
 for(int row=0;row<Height/CellH;row++)for(int col=0;col<Width/CellW;col++){
  const int start=row*CellH*Width+col*CellW;
  sprite_outline::paint(edge+start,Width,CellW,CellH,{Radius,Opaque+1,Opaque+1},
                        [&](int i){return alpha[start+i];});
 }
 Texture2D outline=sprite_outline::uploadMask(border);UnloadImage(border);
 SetTextureFilter(outline,TEXTURE_FILTER_BILINEAR);
 return outline;
}
// Original Krita poses and Blender hinge animation. Both atlases load once.
namespace treasure_art {
constexpr int Cell=256,States=3,Realms=5,Width=Cell*States,Height=Cell*Realms;
// World position is the center of the base footprint, not its frontmost corner.
constexpr float Scale=.42f,AnchorX=128,AnchorY=183;
inline Texture2D atlas{},outline{};
inline std::array<unsigned char,Width*Height> alpha{};
constexpr int Tile=136,Columns=14,Frames=40,Parts=Frames+2,SheetWidth=Tile*Columns,SheetHeight=Tile*15;
static_assert(Columns*15==Parts*Realms);
inline Texture2D hinges{},hingeOutline{};
inline std::vector<unsigned char> hingeAlpha;
inline int realm(const TreasureChest& chest){return chest.location==WorldLocation::Ridge?4:chest.location==WorldLocation::Swamp?3:chest.location==WorldLocation::Volcano?2:chest.location==WorldLocation::Desert?1:0;}
inline int frame(const TreasureChest& chest){
 if(!chest.opened)return 0;
 for(const auto& value:chest.loot)if(!value.empty())return 1;
 return 2;
}
inline Rectangle bounds(Vector2 p,float foot=AnchorY,float scale=1.f){
 const float s=Scale*scale;
 return {p.x-AnchorX*s,p.y-foot*s,Cell*s,Cell*s};
}
inline Rectangle bounds(const TreasureChest& chest,Vector2 p,float scale=1.f){
 return bounds(p,chest.location==WorldLocation::Ridge?170.f:AnchorY,scale);
}
inline void make(){
 if(atlas.id)return;
 Image image=LoadImage("assets/sprites/treasure-chests.png");
 if(!image.data||image.width!=Width||image.height!=3*Cell){
  if(image.data)UnloadImage(image);
  TraceLog(LOG_WARNING,"TREASURE: Missing or invalid chest atlas");return;
 }
 Image marshRow=LoadImage(marsh_art::SceneryPath);
 ImageResizeCanvas(&image,Width,Height,0,0,BLANK);
 if(marshRow.data){ImageDraw(&image,marshRow,marsh_art::ChestRow,{0,float(3*Cell),float(Width),float(Cell)},WHITE);UnloadImage(marshRow);}
 Image alpine=LoadImage("assets/media/gran-zacmienia/skrzynia.png");
 if(alpine.data){ImageDraw(&image,alpine,{0,0,float(Width),float(Cell)},{0,float(4*Cell),float(Width),float(Cell)},WHITE);UnloadImage(alpine);}
 Color* pixels=LoadImageColors(image);
 for(int i=0;i<Width*Height;i++)alpha[i]=pixels[i].a;
 UnloadImageColors(pixels);atlas=LoadTextureFromImage(image);UnloadImage(image);
 SetTextureFilter(atlas,TEXTURE_FILTER_BILINEAR);
 outline=atlasOutline(alpha.data(),Width,Height,Cell,Cell,5);
 Image sheet=LoadImage("assets/sprites/chest-hinges.png");
 if(!sheet.data||sheet.width!=SheetWidth||sheet.height!=SheetHeight){
  if(sheet.data)UnloadImage(sheet);
  TraceLog(LOG_WARNING,"TREASURE: Missing or invalid hinge atlas");return;
 }
 ImageFormat(&sheet,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 hingeAlpha.resize(SheetWidth*SheetHeight);
 for(int i=0;i<SheetWidth*SheetHeight;i++)hingeAlpha[i]=static_cast<const Color*>(sheet.data)[i].a;
 hinges=LoadTextureFromImage(sheet);UnloadImage(sheet);
 SetTextureFilter(hinges,TEXTURE_FILTER_BILINEAR);
 hingeOutline=atlasOutline(hingeAlpha.data(),SheetWidth,SheetHeight,Tile,Tile,2);
}
// Latch at 0, hinge at ~120 ms, contact at 720 ms. Only the base changes
// when taking the last item. The moving silhouette also drives picking and shadows.
inline int lidFrame(const TreasureChest& chest){
 return std::clamp(int((ChestOpenTime-chest.lidTimeLeft)*60.f+.5f)-7,-1,Frames-1);
}
template<class Emit> inline void layers(const TreasureChest& chest,Emit emit){
 const int row=realm(chest),pose=frame(chest),lid=lidFrame(chest);
 if(!pose||!hinges.id||lid<0){
  emit(atlas,outline,alpha.data(),Rectangle{float((lid<0?0:pose)*Cell),float(row*Cell),Cell,Cell});
  return;
 }
 auto part=[&](int i){
  const int cell=row*Parts+i;
  emit(hinges,hingeOutline,hingeAlpha.data(),Rectangle{float(cell%Columns*Tile),float(cell/Columns*Tile),Tile,Tile});
 };
 part(pose-1);
 part(2+lid);
}
inline bool contains(const TreasureChest& chest,Vector2 p,Vector2 point){
 if(!atlas.id)return false;
 const auto r=bounds(chest,p);
 point=caldera_tree_fit::Foundation(chest.pos,p,r,23).unproject(point);
 if(!CheckCollisionPointRec(point,r))return false;
 bool hit=false;
 layers(chest,[&](Texture2D tex,Texture2D,const unsigned char* mask,Rectangle src){
  const int x=int((point.x-r.x)*src.width/r.width),y=int((point.y-r.y)*src.height/r.height);
  hit|=x>=0&&y>=0&&x<src.width&&y<src.height&&mask[(int(src.y)+y)*tex.width+int(src.x)+x]>96;
 });
 return hit;
}
inline void drawScaled(const TreasureChest& chest,Vector2 p,float scale,Color highlight=BLANK,const caldera_tree_fit::Foundation* base=nullptr){
 if(!atlas.id)return;
 const auto dst=bounds(chest,p,scale);
 const auto paint=[&](Texture2D tex,Rectangle r,Color color){
  if(base)base->paint(tex,r,color);
  else DrawTexturePro(tex,r,dst,{},0,color);
 };
 if(highlight.a)layers(chest,[&](Texture2D,Texture2D edge,const unsigned char*,Rectangle src){
  if(edge.id)paint(edge,src,highlight);
 });
 layers(chest,[&](Texture2D tex,Texture2D,const unsigned char*,Rectangle src){
  paint(tex,src,WHITE);
 });
}
inline void draw(const TreasureChest& chest,Vector2 p,Color highlight=BLANK){
 const caldera_tree_fit::Foundation base(chest.pos,p,bounds(chest,p),23);
 drawScaled(chest,p,1,highlight,&base);
 if(chest.lidTimeLeft<=0||frame(chest)!=1)return;
 const float elapsed=ChestOpenTime-chest.lidTimeLeft;
 const float light=interaction_motion::sample(interaction_motion::Shine,elapsed);
 if(light<=0)return;
 const Vector2 mouth={p.x+2,p.y-(realm(chest)>=3?27.f:20.f)};
 ridge_art::radiance(mouth,82,30,Fade(rgb(255,174,55),.66f*light),-12);
 ridge_art::radiance(mouth,40,13,Fade(rgb(255,239,163),.82f*light),-12);
 for(int i=0;i<7;i++){
  const float t=(elapsed-.21f-.033f*i)/.37f;
  if(t<=0||t>=1)continue;
  const float x=mouth.x+float((i*17)%39-19),y=mouth.y-5-t*(18+(i*11)%23);
  const float w=std::sin(t*PI)*light;
  const auto tint=Fade(rgb(255,238,156),w);
  line(x,y-3*w,x,y+3*w,tint,1.3f);line(x-2*w,y,x+2*w,y,tint);
 }
}
inline void unload(){
 for(auto* tex:{&atlas,&outline,&hinges,&hingeOutline}){
  if(tex->id)UnloadTexture(*tex);
  *tex={};
 }
 alpha.fill(0);hingeAlpha.clear();
}
}
