#pragma once
// The floor follows the six corners of towerBalconyDeck, in the coordinates
// of the previous terrace illustration. The rail facing the viewer must
// cover the feet of actors, but the arches on the far side must not.
namespace observatory_deck {
inline RenderTexture2D layers[2]{};
constexpr float L=64,R=351,B=306,Top=99,Bottom=221;
inline void unload(){
 for(auto& page:layers){if(page.id)UnloadRenderTexture(page);page={};}
}
inline void panelSpan(Texture2D t,Vector2 a,Vector2 b,float height,Color tint,float u0=0,float u1=1){
 rlSetTexture(t.id);rlBegin(RL_QUADS);rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 rlTexCoord2f(u0,0);rlVertex2f(a.x,a.y-height);rlTexCoord2f(u0,1);rlVertex2f(a.x,a.y);
 rlTexCoord2f(u1,1);rlVertex2f(b.x,b.y);rlTexCoord2f(u1,0);rlVertex2f(b.x,b.y-height);
 rlEnd();rlSetTexture(0);
}
inline bool load(){
 if(layers[0].id&&layers[1].id)return true;
 Texture2D pieces[5]{};
 bool valid=true;
 int index=0;
 for(auto name:{"rosa","luk","filar","gzyms","bluszcz"}){
  auto& t=pieces[index++];
  t=LoadTexture((std::string("assets/media/taras-obserwatorium/")+name+".png").c_str());
  if(!t.id){valid=false;break;}
  GenTextureMipmaps(&t);SetTextureFilter(t,TEXTURE_FILTER_TRILINEAR);
 }
 if(valid)for(auto& page:layers){
  page=render_targets::colorOnly(960,640);
  if(!page.id){unload();valid=false;break;}
  SetTextureFilter(page.texture,TEXTURE_FILTER_BILINEAR);
 }
 if(valid){
  const auto [floor,rail,column,base,ivy]=pieces;
  auto post=[&](float x,float y,float height,Color tint){
   const float w=height*.437f;
   DrawTexturePro(column,{0,0,float(column.width),float(column.height)},{x-w*.5f,y-height,w,height},{},0,tint);
  };
  auto begin=[&](int side){
   BeginTextureMode(layers[side]);ClearBackground(BLANK);BeginMode2D({{},{},0,2});
   native_world::beginOpaqueFrame();
  };
  auto end=[](){native_world::finishOpaqueBackground();EndMode2D();EndTextureMode();};
  begin(0);
  // Texture coordinates come from the planar floor. The clipped corners
  // have no stretched tiles, and the central compass remains elliptical.
  rlSetTexture(floor.id);rlBegin(RL_QUADS);rlColor4ub(190,207,234,255);
  auto stone=[](float x,float y){
   rlTexCoord2f((x-L)/(R-L),(y-Top)/(Bottom-Top));rlVertex2f(x,y);
  };
  stone(L,Top);stone(L,Bottom);stone(B,Bottom);stone(B,Top);
  stone(B,Top);stone(B,Bottom);stone(R,Bottom-22);stone(R,Top+22);
  rlEnd();rlSetTexture(0);
  // Masonry beneath the overhang and its foreshortened return.
  panelSpan(base,{L-3,Bottom+45},{B+3,Bottom+45},49,rgb(120,142,170));
  panelSpan(base,{B-2,Bottom+45},{R+3,Bottom+22},49,rgb(85,106,134),.018f,.263f);
  line(L,Top+2,B,Top+2,Gold,2);line(B,Top+2,R-3,Top+24,Gold,2);
  line(R-3,Top+24,R-3,Bottom-24,Gold,2);
  line(R-3,Bottom-24,B,Bottom-2,Gold,2);line(B,Bottom-2,L,Bottom-2,Gold,2);
  for(int n=0;n<2;++n){
   const float left=L+n*121;
   panelSpan(rail,{left-2,Top+3},{left+123,Top+3},48,rgb(195,210,231));
   for(int i=0;i<5;++i)intro_art::glow(left+i*30+3,Top+2,14,6,rgb(14,22,39,130));
  }
  panelSpan(rail,{B-2,Top+3},{R+2,Top+26},48,rgb(148,165,196),.03f,.535f);
  post(B,Top+6,64,rgb(211,223,246));
  post(R,Top+27,62,rgb(188,200,217));
  post(L,Top+6,73,WHITE);
  end();
  begin(1);
  // A low brass sight rail preserves the view past the telescope.
  for(float h:{18.f,39.f}){
   line(R+1,Top+24-h,R+1,Bottom-21-h,rgb(34,40,58),5);
   line(R,Top+24-h,R,Bottom-21-h,rgb(201,169,102),2);
  }
  for(int n=0;n<2;++n){
   const float left=L+n*121;
   panelSpan(rail,{left-2,Bottom+4},{left+123,Bottom+4},48,rgb(180,193,216));
  }
  panelSpan(rail,{B-2,Bottom+4},{R+3,Bottom-19},48,rgb(138,162,183),.03f,.535f);
  post(R,Bottom-17,61,rgb(197,212,226));post(B,Bottom+8,64,rgb(211,217,225));
  post(L,Bottom+9,73,WHITE);
  for(auto q:{Vector2{79,51},Vector2{110,32},Vector2{239,37},Vector2{258,56}}){
   DrawTexturePro(ivy,{0,0,float(ivy.width),float(ivy.height)},{q.x,Bottom+1,q.y*.59f,q.y},{},0,rgb(158,181,173));
  }
  end();
 }
 for(auto t:pieces)if(t.id)UnloadTexture(t);
 return valid;
}
inline void draw(Vector2 anchor,bool foreground){
 const auto tex=layers[foreground].texture;
 const Vector2 p{anchor.x-64,anchor.y-160};
 BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 DrawTexturePro(tex,{0,0,960,-640},{p.x,p.y,480,320},{},0,WHITE);
 native_world::endBlendMode();
 // Reflections of the two gallery lanterns on the compass and crystal tips.
 const float level=.52f+.16f*std::sin(game.time*1.53f);
 if(!foreground)intro_art::glow(p.x+207,p.y+160,19,9,Fade(Gold,level*.29f));
 for(const Vector2 v: {Vector2{L,foreground?165.f:41.f},Vector2{B,foreground?172.f:49.f},Vector2{R,foreground?146.f:72.f}}){
  intro_art::glow(p.x+v.x,p.y+v.y,11,11,Fade(rgb(76,208,239),level*.65f));
  intro_art::star(p.x+v.x,p.y+v.y,2.f+2.f*level,Fade(rgb(219,250,255),level));
 }
}
}
