#pragma once
// The pack uses a fixed square per icon. On the ground the contact may be
// well off-centre (a sword hilt) or much higher in the cell (a small vial).
namespace ground_items {
constexpr int Cell=56,Cols=20,Rows=(ItemKindCount+Cols-1)/Cols;
// Keep the measured image for projecting equipment onto the terrain.
inline RenderTexture2D sheet{};
struct Rest {float x=0,y=0,turn=0;};
inline std::array<Rest,ItemKindCount> rest{};
inline bool laidOut(Kind kind){return gearSlot(kind)>=0||isAmmo(kind);}
struct Foot {float x=0,bottom=9,width=9,scale=.58f,extent=0;};
inline std::array<std::array<uint64_t,Cell>,ItemKindCount> masks{};
inline float wornSpan(Kind kind){
 using namespace ember::weapon_profiles;
 if(isAmmo(kind))return 34;
 if(isGrimoire(kind))return 26;
 switch(archetype(kind)){
 case Kind::Spear:return spear(kind).tipOffset()-SpearHeel;
 case Kind::Sword:case Kind::Dagger:return blade(kind).length+9.f;
 case Kind::Bow:return bow(kind).half*2;
 case Kind::Axe:return axe(kind).haftEnd+16;
 case Kind::Armor:return 37;
 case Kind::Cloak:return 46;
 case Kind::Helmet:return 22;
 case Kind::Shield:return 32;
 case Kind::Boots:return 20;
 default:return 0;
 }
}
inline std::array<Foot,ItemKindCount> feet{};

// Bake coverage at four times the gameplay resolution. Using the ellipse
// gradient keeps the stroke the same thickness at its sides and at its poles.
inline Texture2D selection{};
inline void prepareSelection(){
 constexpr int factor=4;
 Image mask=GenImageColor(48*factor,26*factor,WHITE);
 if(!mask.data)return;
 auto* pixels=static_cast<Color*>(mask.data);
 for(int y=0;y<mask.height;++y)for(int x=0;x<mask.width;++x){
  const float u=((x+.5f)/factor-24)/21.f,v=((y+.5f)/factor-13)/10.f;
  const float distance=(u*u+v*v-1)/std::max(.001f,2*std::hypot(u/21,v/10));
  const float edge=std::clamp((1.05f-std::abs(distance))*1.36f,0.f,1.f);
  const float wash=.16f*std::clamp(-distance*.45f,0.f,1.f);
  pixels[y*mask.width+x].a=static_cast<unsigned char>(255*(wash+edge*(1-wash)));
 }
 selection=LoadTextureFromImage(mask);UnloadImage(mask);
 if(selection.id){GenTextureMipmaps(&selection);SetTextureFilter(selection,TEXTURE_FILTER_TRILINEAR);}
}
inline void highlight(const Ground& g,Vector2 p){
 if(!selection.id||hovered.kind!=HoverKind::Ground||hovered.index!=g.id)return;
 const auto& foot=feet[int(g.value.kind)];
 const float zoom=std::clamp(foot.extent/37.f,1.f,1.53f);
 DrawTextureEx(selection,{p.x-24*zoom,p.y-13*zoom},0,.25f*zoom,Gold);
}
inline void unload(){
 if(sheet.id)UnloadRenderTexture(sheet);
 sheet={};
 if(selection.id)UnloadTexture(selection);
 selection={};
}
inline void measure(){
 prepareSelection();
 // Read the finished silhouettes together once, after the equipment atlases
 // have been baked. One sheet provides both the masks and the surface UVs.
 masks={};
 if(sheet.id)UnloadRenderTexture(sheet);
 sheet=render_targets::colorOnly(Cols*Cell,Rows*Cell);
 if(!sheet.id)return;
 BeginTextureMode(sheet);ClearBackground(BLANK);
 for(int i=1;i<ItemKindCount;i++){
  native_world::beginSourceOver();
  icon(item(Kind(i)),(i%Cols+.5f)*Cell,(i/Cols+.5f)*Cell,1,1,false);
 }
 EndBlendMode();EndTextureMode();
 GenTextureMipmaps(&sheet.texture);
 SetTextureFilter(sheet.texture,TEXTURE_FILTER_TRILINEAR);
 SetTextureFilter(sheet.texture,TEXTURE_FILTER_ANISOTROPIC_4X);
 rlTextureParameters(sheet.texture.id,RL_TEXTURE_MIPMAP_BIAS_RATIO,-48);
 Image im=LoadImageFromTexture(sheet.texture);
 if(!im.data)return;
 ImageFormat(&im,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 const auto* pixels=static_cast<const Color*>(im.data);
 for(int i=1;i<ItemKindCount;++i){
  const int left=i%Cols*Cell,base=im.height-(i/Cols+1)*Cell;
  int low=Cell,high=0,x0=Cell,x1=0,count=0,sum=0;
  for(int y=0;y<Cell;++y)for(int x=0;x<Cell;++x){
   if(pixels[(base+y)*im.width+left+x].a<65)continue;
   masks[i][y]|=uint64_t(1)<<x;
   low=std::min(y,low);high=y;x0=std::min(x,x0);x1=std::max(x,x1);
   if(y<=low+2){sum+=x;++count;}
  }
  if(!count)continue;
  const float width=x1-x0+1,height=high-low+1,target=wornSpan(Kind(i));
  const bool shaft=gearSlot(Kind(i))==0||isAmmo(Kind(i));
  const float span=shaft?std::hypot(width,height):std::max(width,height);
  const float scale=target>0?target/span:.58f;
  // Lay blades and bows along the ground. Use the actual long axis of
  // each silhouette so curved and upright artwork retain their length.
  const float midX=(x0+x1+1)*.5f,midY=(low+high+1)*.5f;
  float axis=0;
  if(shaft){
   float xx=0,yy=0,xy=0;
   for(int y=low;y<=high;++y)for(int x=x0;x<=x1;++x)if(masks[i][y]&(uint64_t(1)<<x)){
    const float dx=x+.5f-midX,dy=midY-y-.5f;
    xx+=dx*dx;yy+=dy*dy;xy+=dx*dy;
   }
   axis=.5f*std::atan2(2*xy,xx-yy);
  }
  rest[i]={midX-Cell*.5f,Cell*.5f-midY,axis};
  feet[i]={scale*(float(sum)/count+.5f-Cell*.5f),scale*(Cell*.5f-low-.5f),
           std::clamp(5.f+count*.21f*scale,6.f,18.f),scale,span*scale};
 }
 UnloadImage(im);
}
struct Placement {
 Vector2 pivot,center;
 float angle;
 Foot foot;
 float depth=1;
};
inline Placement place(const Ground& g,Vector2 p){
 const int i=int(g.value.kind);
 const auto foot=feet[i];
 if(!laidOut(g.value.kind)||!sheet.id)
  return {p,{p.x-foot.x,p.y+.5f-foot.bottom},0,foot};
 const bool weapon=gearSlot(g.value.kind)==0||isAmmo(g.value.kind);
 const float turn=((g.id&1)?1.f:-1.f)*(weapon?.40f:.64f)+.04f*(g.id%4);
 return {p,p,turn-rest[i].turn,foot,weapon?.52f:.59f};
}
// Isometric footprint. Each vertex is draped over the local height field,
// including the tip and heel of a long spear straddling a ridge.
struct Projection {
 const Placement& at;
 ground_support::Surface surface;
 Rest mid;
 float c,s;
 bool flat;
 Projection(const Ground& g,const Placement& placement):
  at(placement),surface(g.pos,at.pivot),mid(rest[int(g.value.kind)]),
  c(std::cos(at.angle)*at.foot.scale),s(std::sin(at.angle)*at.foot.scale),
  flat(game.inTower()||flatGroundProjection){}
 Vector2 operator()(Vector2 texel)const{
  const float x=texel.x-mid.x,y=texel.y-mid.y;
  const float dx=c*x-s*y,dy=(s*x+c*y)*at.depth;
  if(flat)return {at.pivot.x+dx,at.pivot.y+dy};
  return surface.sample(dx,dy);
 }
};
// Vertical profile in screen pixels. The underside follows the local
// ground mesh and the lit face stays parallel to it, even on a crest.
inline float thickness(Kind kind){
 if(isGrimoire(kind))return 4.1f;
 switch(archetype(kind)){
 case Kind::Helmet:return 7.5f;
 case Kind::Armor:return 5.8f;
 case Kind::Boots:return 4.6f;
 case Kind::Shield:return 3.4f;
 case Kind::Axe:return 2.8f;
 case Kind::Cloak:return 2.4f;
 case Kind::Bow:case Kind::Spear:return 1.9f;
 case Kind::Sword:case Kind::Dagger:return 1.45f;
 default:return 1.15f;
 }
}
inline void draw(const Ground& g,const Placement& at){
 if(at.depth==1){
  icon(g.value,at.center.x,at.center.y,at.foot.scale,1,false);
  return;
 }
 const int i=int(g.value.kind),col=i%Cols,row=i/Cols;
 const int n=game.inTower()?1:(at.foot.extent>48?8:4);
 const Projection project(g,at);
 Vector2 v[9][9];
 for(int j=0;j<=n;++j)for(int k=0;k<=n;++k)
  v[j][k]=project({(float(k)/n-.5f)*Cell,(float(j)/n-.5f)*Cell});
 BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 rlSetTexture(sheet.texture.id);rlBegin(RL_QUADS);
 const float h=thickness(g.value.kind);
 const int layers=int(std::ceil(h));
 for(int layer=-1;layer<=layers;layer++){
  const float t=float(layer)/layers;
  if(layer<0)rlColor4ub(0,0,0,126);
  else if(layer==layers)rlColor4ub(255,255,255,255);
  else{
   // Keep the material colour in the bevel, darkest at the contact.
   const auto light=static_cast<unsigned char>(79+104*t*t);
   rlColor4ub(light,light-5,light-9,248);
  }
  const float lift=layer<0?1.12f:-h*t;
  auto emit=[&](int k,int j){
   rlTexCoord2f((col+float(k)/n)/Cols,1-(row+float(j)/n)/Rows);
   rlVertex2f(v[j][k].x+(layer<0?.85f:0.f),v[j][k].y+lift);
  };
  for(int j=0;j<n;++j)for(int k=0;k<n;++k){
   emit(k,j);emit(k,j+1);emit(k+1,j+1);emit(k+1,j);
  }
 }
 rlEnd();rlSetTexture(0);native_world::endBlendMode();
}
inline bool hit(const Ground& g,Vector2 point){
 const Vector2 p=screen(g.pos);
 const auto at=place(g,p);
 if(CheckCollisionPointRec(point,{p.x-16,p.y-30,32,at.depth==1?34.f:45.f}))return true;
 if(at.foot.extent<=30)return CheckCollisionPointRec(point,{at.center.x-15,at.center.y-15,30,30});
 const float dx=point.x-at.center.x;
 const float reach=at.foot.extent+8;
 if(std::abs(dx)>reach||std::abs(point.y-at.center.y)>reach)return false;
 const float height=at.depth<1?thickness(g.value.kind):0.f;
 const auto onLayer=[&](float offset){
  const float screenY=point.y+offset;
  float dy=screenY-at.center.y;
  const auto mid=at.depth==1?Rest{}:rest[int(g.value.kind)];
  if(at.depth<1&&!game.inTower()&&!flatGroundProjection){
   const ground_support::Surface surface(g.pos,p);
   for(int n=0;n<6;++n)dy+=screenY-surface.sample(dx,dy).y;
  }
  dy/=at.depth;
  const float c=std::cos(at.angle),s=std::sin(at.angle);
  const int x=int(std::floor(Cell*.5f+mid.x+(c*dx+s*dy)/at.foot.scale));
  const int y=int(std::floor(Cell*.5f-mid.y+(s*dx-c*dy)/at.foot.scale));
  const int r=std::max(1,int(std::ceil(3.f/at.foot.scale)));
  if(x<-r||y<-r||x>=Cell+r||y>=Cell+r)return false;
  const int left=std::max(0,x-r),right=std::min(Cell-1,x+r);
  const auto mask=(uint64_t(2)<<right)-(uint64_t(1)<<left);
  for(int j=std::max(0,y-r);j<=std::min(Cell-1,y+r);j++)
   if(masks[int(g.value.kind)][j]&mask)return true;
  return false;
 };
 return onLayer(height)||(height>0&&onLayer(0))||(height>3&&onLayer(height*.5f));
}
}
