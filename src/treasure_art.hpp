#pragma once
// Reusable hover outline. Do not spread opacity across atlas cell boundaries.
inline Texture2D atlasOutline(const unsigned char* alpha,int Width,int Height,int CellW,int CellH,int Radius){
 Image border=GenImageColor(Width,Height,BLANK);
 auto* edge=static_cast<Color*>(border.data);
 constexpr int Opaque=96;
 for(int row=0;row<Height/CellH;row++)for(int col=0;col<Width/CellW;col++){
  const int start=row*CellH*Width+col*CellW;
  for(int y=0;y<CellH;y++)for(int x=0;x<CellW;x++){
   const int i=start+y*Width+x;
   if(alpha[i]>Opaque)continue;
   bool near=false;
   for(int dy=-Radius;dy<=Radius&&!near;dy++)for(int dx=-Radius;dx<=Radius;dx++){
    const int u=x+dx,v=y+dy;
    if(dx*dx+dy*dy<=Radius*Radius&&u>=0&&u<CellW&&v>=0&&v<CellH&&alpha[start+v*Width+u]>Opaque){near=true;break;}
   }
   if(near)edge[i]=WHITE;
  }
 }
 Texture2D outline=LoadTextureFromImage(border);UnloadImage(border);
 SetTextureFilter(outline,TEXTURE_FILTER_BILINEAR);
 return outline;
}
// Original layered Krita artwork. One atlas upload; no per-frame file I/O.
namespace treasure_art {
constexpr int Cell=256,States=3,Realms=5,Width=Cell*States,Height=Cell*Realms;
// World position is the center of the base footprint, not its frontmost corner.
constexpr float Scale=.42f,AnchorX=128,AnchorY=183;
inline Texture2D atlas{},outline{};
inline std::array<unsigned char,Width*Height> alpha{};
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
}
inline bool contains(const TreasureChest& chest,Vector2 p,Vector2 point){
 if(!atlas.id)return false;
 Rectangle r=bounds(chest,p);if(!CheckCollisionPointRec(point,r))return false;
 int x=int((point.x-r.x)/Scale),y=int((point.y-r.y)/Scale);
 return x>=0&&x<Cell&&y>=0&&y<Cell&&alpha[(realm(chest)*Cell+y)*Width+frame(chest)*Cell+x]>96;
}
inline void drawScaled(const TreasureChest& chest,Vector2 p,float scale){
 if(atlas.id)DrawTexturePro(atlas,{float(frame(chest)*Cell),float(realm(chest)*Cell),float(Cell),float(Cell)},
  bounds(chest,p,scale),{0,0},0,WHITE);
}
inline void draw(const TreasureChest& chest,Vector2 p,Color highlight=BLANK){
 if(highlight.a&&outline.id)DrawTexturePro(outline,{float(frame(chest)*Cell),float(realm(chest)*Cell),float(Cell),float(Cell)},
  bounds(chest,p),{},0,highlight);
 drawScaled(chest,p,1);
}
inline void unload(){if(atlas.id)UnloadTexture(atlas);if(outline.id)UnloadTexture(outline);atlas=outline={};alpha.fill(0);}
}
