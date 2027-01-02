#pragma once
// Krita material marks, preloaded with world art. Accept the previous atlas
// dimensions for older asset folders and skip any unavailable new cells.
extern "C" void (*glfwGetProcAddress(const char*))(void);
namespace creature_paint {
inline constexpr int Tile=128,DetailTile=256,DetailMargin=24;
inline constexpr int RockCell=17,SandCell=18;
inline Texture2D atlas{};
inline Texture2D cobraSkin{};
inline Texture2D cobraParts{};
inline Texture2D forestPaint{},flankPaint{};
enum ForestPaint { WolfPelt=24,BoarPelt,OldBone,OldIron,WolfRuff,BoarMuzzle,WolfLeg,BoarLeg };
inline bool forestCell(int cell){return cell>=WolfPelt&&cell<=BoarLeg;}
inline bool forestTexture(unsigned id){return id&&(id==forestPaint.id||id==flankPaint.id);}
inline std::vector<unsigned char> alpha;
inline bool detailed(){return atlas.width==4*DetailTile;}
inline constexpr int CobraCell=10;
inline constexpr int CobraHoodFront=20,CobraHoodBack=21,CobraHead=22,CobraJaw=23;
inline bool solidCobraSkin=false;
inline Texture2D loadCobraPaint(const char* path){
 if(!FileExists(path))return {};
 auto paint=LoadTexture(path);
 if(paint.id){
  GenTextureMipmaps(&paint);
  SetTextureFilter(paint,TEXTURE_FILTER_TRILINEAR);
  SetTextureFilter(paint,TEXTURE_FILTER_ANISOTROPIC_4X);
  rlTextureParameters(paint.id,RL_TEXTURE_MIPMAP_BIAS_RATIO,-20);
  SetTextureWrap(paint,TEXTURE_WRAP_CLAMP);
 }
 return paint;
}
inline void filterAtlas(Texture2D& sheet,int bias){
 SetTextureFilter(sheet,TEXTURE_FILTER_BILINEAR);
 // Leave a full guard texel between materials even on foreshortened surfaces.
 const auto parameter=reinterpret_cast<void(*)(unsigned,unsigned,int)>(glfwGetProcAddress("glTexParameteri"));
 if(!parameter)return;
 GenTextureMipmaps(&sheet);
 SetTextureFilter(sheet,TEXTURE_FILTER_TRILINEAR);
 SetTextureFilter(sheet,TEXTURE_FILTER_ANISOTROPIC_4X);
 rlTextureParameters(sheet.id,RL_TEXTURE_MIPMAP_BIAS_RATIO,bias);
 rlEnableTexture(sheet.id);
 parameter(0x0DE1,0x813D,4); // GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL
 rlDisableTexture();
}
inline void load(){
 if(atlas.id)return;
 constexpr const char* guardHair="assets/media/podszerstek/pelts.png";
 if(!flankPaint.id&&FileExists(guardHair)){
  flankPaint=LoadTexture(guardHair);
  if(flankPaint.id&&flankPaint.width==1024&&flankPaint.height==512)filterAtlas(flankPaint,-43);
  else if(flankPaint.id){UnloadTexture(flankPaint);flankPaint={};}
 }
 constexpr const char* coat="assets/media/kronika-kniei/okrywa.png";
 const char* forest=FileExists(coat)?coat:"assets/media/knieja-futro-kosci/okrywa.png";
 if(!forestPaint.id&&FileExists(forest)){
  forestPaint=LoadTexture(forest);
  if(forestPaint.id){
   if(forestPaint.width==4*DetailTile&&forestPaint.height==2*DetailTile)filterAtlas(forestPaint,-60);
   else{UnloadTexture(forestPaint);forestPaint={};}
  }
 }
 if(!cobraSkin.id)cobraSkin=loadCobraPaint("assets/sprites/cobra-skin.png");
 if(!cobraParts.id)cobraParts=loadCobraPaint("assets/sprites/cobra-parts.png");
 constexpr const char* path="assets/media/faktury-bestii/skory.png";
 Image im=FileExists(path)?LoadImage(path):Image{};
 if(!im.data||im.width!=4*DetailTile||im.height!=5*DetailTile){
  if(im.data)UnloadImage(im);
  im=LoadImage("assets/sprites/creature-paints.png");
  if(!im.data||im.width!=4*Tile||(im.height!=4*Tile&&im.height!=5*Tile)){if(im.data)UnloadImage(im);return;}
 }
 const int side=im.width/4;
 ImageFormat(&im,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 const auto* p=static_cast<const Color*>(im.data);
 alpha.resize(im.width*im.height);
 for(size_t i=0;i<alpha.size();++i)alpha[i]=p[i].a;
 solidCobraSkin=true;
 for(int y=0;y<side;y++)for(int x=0;x<side;x++)
  if(alpha[(CobraCell/4*side+y)*im.width+CobraCell%4*side+x]!=255)solidCobraSkin=false;
 atlas=LoadTextureFromImage(im);UnloadImage(im);
 if(!atlas.id)return;
 if(detailed())filterAtlas(atlas,-38);
 else SetTextureFilter(atlas,TEXTURE_FILTER_BILINEAR);
}
inline void unload(){
 if(atlas.id)UnloadTexture(atlas);
 if(cobraSkin.id)UnloadTexture(cobraSkin);
 if(cobraParts.id)UnloadTexture(cobraParts);
 if(flankPaint.id)UnloadTexture(flankPaint);flankPaint={};
 if(forestPaint.id)UnloadTexture(forestPaint);
 forestPaint={};
 atlas={};cobraSkin={};cobraParts={};alpha={};solidCobraSkin=false;
}
inline bool opaqueCobraTexture(unsigned id){return id&&(id==cobraSkin.id||id==cobraParts.id);}
inline unsigned texture(int cell){
 if(flankPaint.id&&(cell==WolfPelt||cell==WolfRuff||cell==WolfLeg||cell==BoarPelt))return flankPaint.id;
 if(forestCell(cell))return forestPaint.id;
 if(cell==CobraCell&&cobraSkin.id)return cobraSkin.id;
 if(cell>=CobraHoodFront&&cell<=CobraJaw)return cobraParts.id;
 if(cell>=RockCell&&!detailed())return 0;
 return cell>=0&&cell/4<atlas.height/(detailed()?DetailTile:Tile)?atlas.id:0;
}
inline bool available(int cell){return texture(cell)!=0;}
inline Vector2 uv(int cell,float u,float v){
 if(flankPaint.id&&(cell==WolfRuff||cell==WolfLeg)){
  // Legs, brush and muzzle take the midtones from the same coat as the
  // flank. Wrapping the entire back-to-belly gradient on each small bone
  // would repeat a bright stripe at every joint.
  const float y=cell==WolfRuff?.25f+.30f*v:.24f+.23f*v;
  return {(80+342*u)/1024.f,(18+476*y)/512.f};
 }
 if(flankPaint.id&&(cell==WolfPelt||cell==BoarPelt)){
  return {((cell-WolfPelt)*512+18+476*u)/1024.f,(18+476*v)/512.f};
 }
 if(forestCell(cell)){
  constexpr float inset=(DetailMargin+.5f)/DetailTile;
  const int index=cell-WolfPelt;
  return {(index%4+inset+u*(1-2*inset))/4,(index/4+inset+v*(1-2*inset))/2};
 }
 if(cell==CobraCell&&cobraSkin.id)return {u,v};
 if(cell>=CobraHoodFront&&cell<=CobraJaw){
  const int patch=cell-CobraHoodFront;
  return {(256*(patch%2)+8.5f+239*u)/512.f,(256*(patch/2)+8.5f+239*v)/512.f};
 }
 if(detailed()){
  constexpr float inset=(DetailMargin+.5f)/DetailTile;
  return {(cell%4+inset+u*(1-2*inset))/4,(cell/4+inset+v*(1-2*inset))/5};
 }
 return {(cell%4+u)/4.f,(cell/4+v)/(atlas.height/float(Tile))};
}
inline bool opaque(Vector2 uv){
 int x=int(uv.x*atlas.width),y=int(uv.y*atlas.height);
 return x>=0&&x<atlas.width&&y>=0&&y<atlas.height&&alpha[y*atlas.width+x]>64;
}
}
