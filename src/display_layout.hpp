#pragma once

// The authored 16:10 layout is a safe area, not the size of the framebuffer.
// Use a single pixel scale. Extra space reveals more of the world, while the
// inventory stays against the right edge and modal panels stay centered.
constexpr int W=1440,H=900,SidebarWidth=390,BaseWorldW=W-SidebarWidth;
int WorldW=BaseWorldW,WorldH=H;
inline int viewWidth(){return WorldW+SidebarWidth;}
inline int extraWidth(){return WorldW-BaseWorldW;}
inline int extraHeight(){return WorldH-H;}
inline float cameraRow(){return 428.f+extraHeight()*.5f;}
inline Vector2 panelOrigin(){return {extraWidth()*.5f,extraHeight()*.5f};}
inline Rectangle panelBackdrop(){return {-panelOrigin().x,-panelOrigin().y,float(viewWidth()),float(WorldH)};}
inline void shadeScreen(Color tint){DrawRectangleRec(panelBackdrop(),tint);}

// Background paintings use the original world aspect. Only their outer
// edges can be cropped. Foreground terrain always uses projected map space.
inline Rectangle backdropCrop(Texture2D texture){
 const float zoom=std::max(float(WorldW)/BaseWorldW,float(WorldH)/H);
 const float w=texture.width*(WorldW/(BaseWorldW*zoom)),h=texture.height*(WorldH/(H*zoom));
 return {(texture.width-w)*.5f,(texture.height-h)*.5f,w,h};
}

struct DisplayLayout {
 int width,height;
 float zoom;
 int logicalWidth,logicalHeight;
 static DisplayLayout fit(int width,int height){
  width=std::max(1,width);height=std::max(1,height);
  const double zoom=std::min(double(width)/W,double(height)/H);
  // Round the last fractional logical pixel outwards, never the framebuffer.
  return {width,height,float(zoom),int(std::ceil(width/zoom-1e-6)),int(std::ceil(height/zoom-1e-6))};
 }
 Vector2 pointer(Vector2 raw,Rectangle client)const{
  return {(raw.x-client.x)*width/(client.width*zoom),(raw.y-client.y)*height/(client.height*zoom)};
 }
};
DisplayLayout displayLayout=DisplayLayout::fit(W,H);

// Menu, dialogue and character sheets share the same design-space controls.
// Keep the original cursor intact for world picking, dragging and the HUD.
struct PanelPointer {
 Vector2& position;
 Vector2 saved;
 bool active;
 explicit PanelPointer(Vector2& point,bool enabled=true):position(point),saved(point),active(enabled){
  if(active){position.x-=panelOrigin().x;position.y-=panelOrigin().y;}
 }
 ~PanelPointer(){if(active)position=saved;}
};
