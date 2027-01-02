#pragma once
#include "generated/menu_motion_data.hpp"

namespace menu_scene {
inline std::array<Texture2D,4> layers{};
inline bool ready(){for(auto t:layers)if(!t.id)return false;return true;}
// Subpixel coverage of a union of strokes. Rasterise once, with round ends
// and white RGB even in transparent pixels to avoid dark bilinear fringes.
inline Texture2D symbols{};
inline bool insideSymbol(int row,float x,float y){
 bool covered=false;
 auto stroke=[&](float a,float b,float c,float d){
  if(covered)return;
  const float dx=c-a,dy=d-b;
  const float t=std::clamp(((x-a)*dx+(y-b)*dy)/(dx*dx+dy*dy),0.f,1.f);
  const float u=x-a-t*dx,v=y-b-t*dy;
  covered=u*u+v*v<=.84f*.84f;
 };
 auto gem=[&](float cx,float cy,float rx,float ry){
  covered=covered||std::abs(x-cx)/rx+std::abs(y-cy)/ry<=1;
 };
 if(row==0){
  stroke(-5,5,9,-10);stroke(-7,1,-1,7);stroke(-4,4,-9,9);
  stroke(9,-10,7,-4);stroke(7,-4,-1,4);gem(-9,9,2,2);
 }else if(row==1){
  stroke(0,-6,0,10);
  for(float k:{-1.f,1.f}){
   stroke(0,-6,10*k,-9);stroke(10*k,-9,10*k,7);stroke(10*k,7,0,10);
   stroke(3*k,-2,7*k,-3);stroke(3*k,2,7*k,1);
  }
 }else if(row==2){
  // Broad, bevelled tooth heads and a drilled hub.
  float r2=x*x+y*y;
  covered=r2>=4.15f*4.15f&&r2<=8.65f*8.65f;
  for(int i=0;i<8&&!covered;i++){
   float a=PI*(i+.5f)/4,dx=std::cos(a),dy=std::sin(a);
   float u=x*dx+y*dy,v=std::abs(y*dx-x*dy);
   covered=u>=7.4f&&u<=11.65f&&v<2.8f-.21f*(u-7.4f)&&v+u<12.98f;
  }
 }else if(row==3){
  // Curved shaft with asymmetric barbs, a cut nib and notched vanes.
  const float t=(x-y)*.707107f,v=(x+y)*.707107f;
  const float shaft=v-1.1f+.009f*(t+2)*(t+2);
  if(t>-15&&t<12)covered=std::abs(shaft)<.74f;
  if(t>-9&&t<15){
   const float span=std::sin(PI*(t+9)/24);
   const float d=std::abs(shaft),b=t-d*.88f;
   const bool notch=shaft>0?(d>1.8f&&std::abs(b+1.6f)<.9f)||(d>1&&std::abs(b-4)<.68f):
                     (d>2.2f&&std::abs(b+4.4f)<.85f)||(d>2.8f&&std::abs(b-1)<.7f);
   covered|=d<(shaft<0?5.5f:4.7f)*std::pow(span,.7f)&&!notch&&(d>1.75f||t>8);
  }
 }else if(row==4){
  stroke(1,-10,-8,-10);stroke(-8,-10,-8,10);stroke(-8,10,1,10);
  stroke(-4,0,10,0);stroke(10,0,5,-5);stroke(10,0,5,5);
 }else if(row==5){
  stroke(-6,-5,-11,0);stroke(-11,0,-6,5);stroke(6,-5,11,0);stroke(11,0,6,5);stroke(3,-9,-3,9);
 }else if(row==6)gem(0,0,4,7);
 else if(row==7)gem(0,0,3,5);
 else if(row==8){
  const float d=x*x+y*y;
  covered=d>=169&&d<=225&&std::fmod(std::atan2(y,x)*RAD2DEG+445.f,72.f)<62;
 }else if(row==9){
  gem(0,0,4,10);gem(0,0,8,2);
 }else gem(0,0,10,12);
 return covered;
}
inline void loadSymbols(){
 if(symbols.id)return;
 constexpr int cell=64,passes=4,countSymbols=11;
 Image image=GenImageColor(cell*countSymbols,cell,WHITE);
 if(!image.data)return;
 auto* pixels=static_cast<Color*>(image.data);
 for(int row=0;row<countSymbols;row++)for(int y=0;y<cell;y++)for(int x=0;x<cell;x++){
  int count=0;
  for(int j=0;j<passes;j++)for(int i=0;i<passes;i++)
   count+=insideSymbol(row,(x+(i+.5f)/passes)*.5f-16,(y+(j+.5f)/passes)*.5f-16);
  pixels[y*image.width+row*cell+x].a=(count*255+passes*passes/2)/(passes*passes);
 }
 symbols=LoadTextureFromImage(image);UnloadImage(image);
 GenTextureMipmaps(&symbols);SetTextureFilter(symbols,TEXTURE_FILTER_TRILINEAR);
}
inline void insignia(int row,float x,float y,Color ink){
 const auto align=[](float v){return std::round(v*renderScale)/renderScale;};
 DrawTexturePro(symbols,{row*64.f,0,64,64},{align(x)-16,align(y)-16,32,32},{},0,ink);
}
inline void crystal(float x,float y,float rx,float ry,Color ink){
 // Leave a transparent gutter at all mip levels used by the small HUD gems.
 if(!symbols.id){diamond(x,y,rx,ry,ink);return;}
 const float dx=rx*1.6f,dy=ry*(16.f/12.f);
 DrawTexturePro(symbols,{640,0,64,64},{x-dx,y-dy,2*dx,2*dy},{},0,ink);
}
inline void load(){
 loadSymbols();
 const char* names[]={"background","foreground","mist","glow"};
 for(int i=0;i<4;i++)if(!layers[i].id){
  constexpr const char* dawn="assets/media/kronika-kniei/pieczec.png";
  Image image=LoadImage(i==0&&FileExists(dawn)?dawn:TextFormat("assets/menu/%s.png",names[i]));
  if(!image.data)continue;
  const bool standardSize=image.width==1440&&image.height==900;
  const bool detailedBackground=i==0&&image.width==1920&&image.height==1200;
  if(standardSize||detailedBackground){layers[i]=LoadTextureFromImage(image);SetTextureFilter(layers[i],TEXTURE_FILTER_BILINEAR);}
  UnloadImage(image);
 }
}
inline void unload(){if(symbols.id)UnloadTexture(symbols);symbols={};for(auto& t:layers){if(t.id)UnloadTexture(t);t={};}}
inline void draw(float time){
 if(!ready()){intro_art::observatory(time,false);intro_art::observatoryObjects(time);return;}
 auto motion=menu_motion::sample(time);
 auto paint=[&](int layer,float x,float y,float alpha=1,float zoom=1){
  const auto& texture=layers[layer];
  // Uniform cover for background artwork only. Buttons and text keep their scale.
  zoom*=std::max(viewWidth()/float(W),WorldH/float(H));
  DrawTexturePro(texture,{0,0,float(texture.width),float(texture.height)},{720-740*zoom+x,-panelOrigin().y-12.5f*zoom+y,1480*zoom,925*zoom},{0,0},0,Fade(WHITE,alpha));
 };
 paint(0,motion.cameraX,motion.cameraY);
 paint(3,0,0,motion.glow*.19f,motion.scale);
 const float zoom=std::max(viewWidth()/float(W),WorldH/float(H));
 // The five fragments are part of the painting. Keep the bloom centred
 // on the seal in the same camera coordinates, including ultrawide crops.
 const float x=720+(1480*.451f-740)*zoom+motion.cameraX;
 const float y=-panelOrigin().y+(925*.147f-12.5f)*zoom+motion.cameraY;
 DrawCircleGradient(int(x),int(y),152*zoom,rgb(255,157,63,int(42*motion.glow)),rgb(255,167,61,0));
 paint(2,motion.mistX,motion.mistY,.8f);
 // Quiet motes and fireflies, deterministic and bounded. The rise fades at
 // both endpoints; the complete background returns to its first pose at 12s.
 for(int i=0;i<48;i++){
  float age=std::fmod(time/menu_motion::Duration+i*.618033989f,1.f);
  float fade=std::sin(PI*age),x=175+(i*113)%680+motion.mistX*(.3f+i%3*.2f),y=810-age*615;
  Color color=i%4?rgb(242,198,116):rgb(255,233,173);
  DrawCircleV({x,y},i%5==0?2.1f:1.05f,Fade(color,fade*(i%4?.43f:.8f)));
  if(i%8==0)DrawCircleV({x,y},5,Fade(color,fade*.07f));
 }
 paint(1,motion.foregroundX,motion.foregroundY,.62f);
}
// Small brass inlays in logical pixels, drawn with the rest of the menu.
inline void title(){
 const float x=55-panelOrigin().x*.74f;
 const float y=105,span=textWidth("EMBERFALL",76,true),mid=x+span*.5f;
 DrawRectangleGradientV(int(-panelOrigin().x),int(-panelOrigin().y),viewWidth(),int(246+panelOrigin().y),rgb(3,10,18,104),rgb(3,10,18,0));
 txt("EMBERFALL",x+2,y+4,76,rgb(4,8,12,220),true);
 txt("EMBERFALL",x,y+1.5f,76,rgb(156,109,53),true);
 txt("EMBERFALL",x,y,76,rgb(255,235,191),true);
 for(float k:{-1.f,1.f}){
  line(mid+k*17,y+92,mid+k*(span*.5f-9),y+92,Fade(Gold,.75f));
  diamond(mid+k*12,y+92,2,3,Gold);
 }
 diamond(mid,y+92,5,8,Gold);diamond(mid,y+92,2,4,rgb(255,248,203));
 center("ECHA ZAPOMNIANYCH RUIN",mid,y+110,19,rgb(8,15,20));
 center("ECHA ZAPOMNIANYCH RUIN",mid,y+108,19,rgb(244,230,200));
 DrawRectangleGradientV(int(-panelOrigin().x),671,viewWidth(),int(177+panelOrigin().y),rgb(5,13,18,0),rgb(5,13,18,218));
 txt("PIĘĆ CZĘŚCI. JEDNA NADZIEJA.",x+5,748,21,Gold,true);
 txt("Gdy gasną pieczęcie, ktoś musi podtrzymać światło.",x+6,784,18,Text);
}
inline void border(Rectangle r){
 const float cx=r.x+r.width*.5f,cy=r.y+39;
 DrawRectangleRec({r.x-4,r.y-4,r.width+8,r.height+8},rgb(6,13,17,141));
 DrawRectangleGradientV(int(r.x),int(r.y),int(r.width),int(r.height),rgb(16,35,39,238),rgb(7,18,23,248));
 uiFrameBorder(r,1,Fade(Gold,.62f));
 uiFrameBorder({r.x+8,r.y+8,r.width-16,r.height-16},1,Fade(Gold,.23f));
 for(float h:{-1.f,1.f})for(float v:{-1.f,1.f}){
  const float x=cx-h*(r.width*.5f-8),y=r.y+r.height*.5f-v*(r.height*.5f-8);
  line(x,y+v*47,x,y,Gold);line(x,y,x+h*47,y,Gold);
  line(x,y+v*22,x+h*22,y,Gold);
  diamond(x,y,4,4,Gold);diamond(x+h*14,y+v*14,2,3,Gold);
 }
 DrawCircleGradient(int(cx),int(cy),38,rgb(235,163,60,55),rgb(235,163,60,0));
 for(float h:{-1.f,1.f}){
  line(cx+h*30,cy,cx+h*130,cy,Fade(Gold,.52f));
  crystal(cx+h*24,cy,3,3,Gold);
 }
 insignia(8,cx,cy,Gold);
 insignia(9,cx,cy,rgb(255,231,173));
}
}
