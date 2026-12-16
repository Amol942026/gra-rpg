#pragma once
namespace hero_portrait {
inline bool enabled=true,ready=false;
inline RenderTexture2D art{};
inline std::array<Item,EquipSize> equipment{};
inline float pixelScale=-1;
inline int cachedWorldWidth=-1;
inline int arrows=-1;
inline Kind ammunition=Kind::None;
inline unsigned builds=0;
struct PixelBounds {
 int left,top,width,height;
 void clip()const{BeginScissorMode(left,top,width,height);}
};
PixelBounds innerPixels(){
 // Round the two edges, not the origin and size. At 150% the latter
 // includes a column outside the filled portrait, copied from an older frame.
 const auto r=portraitRect();
 auto px=[](float v){return int(std::round(v*renderScale));};
 const int x=px(r.x+1),y=px(r.y+1);
 return {x,y,px(r.x+r.width-1)-x,px(r.y+r.height-1)-y};
}
void drawModel(){
 const Rectangle r=portraitRect();
 hero(r.x+30,r.y+r.height+1,.8f,true);
}
void unload(){if(art.id)UnloadRenderTexture(art);art={};ready=false;pixelScale=-1;}
void prepare(){
 if(!enabled)return;
 const auto ammo=game.activeAmmo();
 bool same=ready&&pixelScale==renderScale&&cachedWorldWidth==WorldW&&ammunition==ammo.kind&&arrows==std::min(3,ammo.count);
 for(int i=0;i<EquipSize;i++)same&=equipment[i].kind==game.equipment[i].kind&&equipment[i].tier==game.equipment[i].tier&&equipment[i].empty()==game.equipment[i].empty();
 if(same)return;
 ready=false;
 if(!canvas.id)return;
 static const auto copy=reinterpret_cast<void(*)(unsigned,int,int,int,int,int,int,int)>(glfwGetProcAddress("glCopyTexSubImage2D"));
 if(!copy)return;
 const auto bounds=innerPixels();
 const auto [left,top,width,height]=bounds;
 if(width<=0||height<=0)return;
 if(!art.id||art.texture.width!=width||art.texture.height!=height){if(art.id)UnloadRenderTexture(art);art=render_targets::colorOnly(width,height);SetTextureFilter(art.texture,TEXTURE_FILTER_POINT);}
 bool depth=actor_art::sceneDepth;actor_art::sceneDepth=false;
 // Use the exact native canvas transform, then copy only the portrait pixels
 // on the GPU. A tiny translated viewport changes subpixel rasterization.
 BeginTextureMode(canvas);BeginMode2D({{0,0},{0,0},0,renderScale});bounds.clip();native_world::beginOpaqueFrame();
 // Fill through the scissor edges, including any half-pixel rounding.
 DrawRectangleRec(portraitRect(),rgb(37,54,51));drawModel();rlDrawRenderBatchActive();
 rlEnableTexture(art.texture.id);copy(0x0DE1,0,0,0,left,canvas.texture.height-top-height,width,height);rlDisableTexture();
 native_world::finishOpaqueBackground();EndScissorMode();EndMode2D();EndTextureMode();actor_art::sceneDepth=depth;
 equipment=game.equipment;ammunition=ammo.kind;arrows=std::min(3,ammo.count);pixelScale=renderScale;cachedWorldWidth=WorldW;ready=true;builds++;
}
void draw(){
 const auto bounds=innerPixels();
 bounds.clip();
 if(!enabled||!ready){drawModel();EndScissorMode();return;}
 float x=bounds.left/renderScale,y=bounds.top/renderScale;
 // These are finished canvas pixels, including the panel beneath the hero.
 // Copy RGBA rather than applying edge alpha to the panel a second time.
 rlSetBlendFactors(RL_ONE,RL_ZERO,RL_FUNC_ADD);BeginBlendMode(BLEND_CUSTOM);
 DrawTexturePro(art.texture,{0,0,float(art.texture.width),-float(art.texture.height)},{x,y,art.texture.width/renderScale,art.texture.height/renderScale},{0,0},0,WHITE);
 native_world::endBlendMode();EndScissorMode();
}
}
