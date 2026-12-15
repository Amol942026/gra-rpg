#pragma once
namespace shrine_art {
constexpr int DrawType=23,Cell=200,Height=320,Width=Cell*FieldRealms.size(),Rows=Game::ShrineCount;
constexpr float Scale=.5f;
inline Texture2D atlas{},outline{};
inline std::array<unsigned char,Width*Height*Rows> alpha{};
inline Color accent(int kind){
 if(kind==Game::DefenseGift)return rgb(110,207,255);
 return kind==Game::AttackGift?rgb(255,131,102):Gold;
}

inline void load(){
 // One row per gift, one column per field. Keep their masks and UVs together.
 Image sheet=GenImageColor(Width,Height*Rows,BLANK);
 if(!sheet.data)return;
 const char* const files[Rows]={"assets/media/swift-shrines/shrines.png","assets/media/attack-shrines/shrines.png","assets/media/defense-shrines/shrines.png"};
 for(int k=0;k<Rows;k++){
  Image image=LoadImage(files[k]);
  if(image.data&&image.width==Width&&image.height==Height){
   const int start=k*Width*Height;
   Color* pixels=LoadImageColors(image);
   std::copy_n(pixels,Width*Height,static_cast<Color*>(sheet.data)+start);
   for(int i=0;i<Width*Height;i++)alpha[start+i]=pixels[i].a;
   UnloadImageColors(pixels);
  }else TraceLog(LOG_WARNING,"SHRINES: Missing or invalid atlas %s",files[k]);
  if(image.data)UnloadImage(image);
 }
 atlas=LoadTextureFromImage(sheet);
 UnloadImage(sheet);
 GenTextureMipmaps(&atlas);
 SetTextureFilter(atlas,TEXTURE_FILTER_TRILINEAR);
 outline=atlasOutline(alpha.data(),Width,Height*Rows,Cell,Height,4);
}
inline void unload(){
 if(atlas.id)UnloadTexture(atlas);
 if(outline.id)UnloadTexture(outline);
 atlas=outline={};alpha.fill(0);
}
inline Rectangle bounds(Vector2 p){return {p.x-Cell*Scale*.5f,p.y-284*Scale,Cell*Scale,Height*Scale};}
inline bool contains(int kind,Vector2 p,Vector2 point){
 const auto r=bounds(p);
 const int index=regionIndex(game.location);
 if(!atlas.id||index<0||kind<0||kind>=Rows||!CheckCollisionPointRec(point,r))return false;
 const int x=int((point.x-r.x)/Scale),y=int((point.y-r.y)/Scale);
 return x>=0&&x<Cell&&y>=0&&y<Height&&alpha[(kind*Height+y)*Width+index*Cell+x]>96;
}
inline void draw(int kind,Vector2 p,float opacity=1.f,bool shadow=false){
 const auto* s=game.shrine(kind);
 if(!atlas.id||!s)return;
 const int index=regionIndex(game.location);
 const Rectangle frame{float(index*Cell),float(kind*Height),Cell,Height},area=bounds(p);
 if(shadow){DrawTexturePro(atlas,frame,area,{},0,WHITE);return;}
 const bool spent=s->spent;
 static const Color stone[]={rgb(191,205,186),rgb(217,205,187),rgb(202,189,193),rgb(168,196,178),rgb(208,219,230)};
 ellipse(p.x,p.y+2,43,14,Fade(BLACK,.20f));
 ellipse(p.x,p.y+3,34,10,Fade(BLACK,.28f));
 if(hovered.kind==HoverKind::Shrine&&hovered.index==kind)
  DrawTexturePro(outline,frame,area,{},0,spent?Muted:accent(kind));
 DrawTexturePro(atlas,frame,area,{},0,Fade(spent?rgb(110,121,125):stone[index],opacity));
 static const Color light[Rows]={rgb(255,191,73),rgb(255,74,37),rgb(41,154,255)};
 if(!spent)ridge_art::radiance({p.x,p.y-60},60,56,Fade(light[kind],.23f*opacity));
}
inline void chevrons(Vector2 center,float size){
 for(float dx:{-.95f,.05f}){
  const float x=center.x+dx*size,y=center.y;
  line(x,y-size,x+size*.87f,y,Gold,1.8f);
  line(x,y+size,x+size*.87f,y,Gold,1.8f);
 }
}
inline void marker(int kind,Vector2 p,float size){
 if(kind==Game::SpeedGift){chevrons(p,size);return;}
 if(kind==Game::DefenseGift){
  const float x=p.x,y=p.y,s=size*1.1f;
  const Color blue=accent(kind);
  const Vector2 a{x-s,y-s},b{x+s,y-s},c{x+s*.82f,y+s*.27f},d{x,y+s*1.1f},e{x-s*.82f,y+s*.27f};
  DrawTriangle(a,e,d,blue);DrawTriangle(a,d,b,blue);DrawTriangle(b,d,c,blue);
  line(x,y-s*.72f,x,y+s*.43f,rgb(30,95,149),1.f);
  return;
 }
 const Color hot=accent(kind);
 for(int sign:{-1,1}){
  const float d=sign*size;
  line(p.x-d,p.y+size,p.x+d,p.y-size,hot,1.8f);
  line(p.x-d*.9f,p.y+size*.22f,p.x-d*.22f,p.y+size*.9f,Gold,1.2f);
 }
}
inline Rectangle timerArea(int row){return {30,103.f+row*32,173,28};}
inline bool overTimer(Vector2 point){
 int row=0;
 for(int k=0;k<Rows;k++)if(game.shrineSeconds(k)>0&&CheckCollisionPointRec(point,timerArea(row++)))return true;
 for(Spell s:{Spell::StoneSkin,Spell::Fury})if(game.enchantmentTime(s)>0&&CheckCollisionPointRec(point,timerArea(row++)))return true;
 return false;
}
inline void timer(){
 int row=0;
 for(int k=0;k<Rows;k++){
  const double seconds=game.shrineSeconds(k);
  if(seconds<=0)continue;
  const auto box=timerArea(row++);
  const float x=box.x,y=box.y;
  DrawRectangleRec(box,Fade(Ink,.89f));
  marker(k,{x+13,y+13},4);
  txt(Game::ShrineTypes[k].label,x+27,y+6,12,Text);
  txt("+30%",x+88,y+6,12,accent(k));
  txt(TextFormat("%d s",int(std::ceil(seconds))),x+133,y+6,12,Text);
  rect(x,y+26,box.width*float(seconds/Game::ShrineDuration),2,accent(k));
 }
 for(Spell s:{Spell::StoneSkin,Spell::Fury}){
  const double seconds=game.enchantmentTime(s);
  if(seconds<=0)continue;
  const auto box=timerArea(row++);
  const Color color=spell_art::tint(s);
  DrawRectangleRec(box,Fade(Ink,.89f));
  spell_art::icon(s,box.x+14,box.y+13,.43f);
  txt(s==Spell::StoneSkin?"SKÓRA":"FURIA",box.x+30,box.y+6,12,Text);
  txt("+20%",box.x+88,box.y+6,12,color);
  txt(TextFormat("%d s",int(std::ceil(seconds))),box.x+133,box.y+6,12,Text);
  rect(box.x,box.y+26,box.width*float(seconds/EnchantmentDuration),2,color);
 }
}
}
