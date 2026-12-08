#pragma once

namespace marsh_lantern {
inline RenderTexture2D receiver{};
inline bool receiving=false;

struct View {
 Matrix projection{},modelview{};
 unsigned framebuffer=0;
 int viewport[4]{},scissor[4]{};
 bool clipped=false;
 float scaleX=1,scaleY=1,offsetX=0,offsetY=0;
};
inline View view{};

inline void load(){
 if(receiver.id)return;
 receiver=LoadRenderTexture(1024,1280);
 if(receiver.id)SetTextureFilter(receiver.texture,TEXTURE_FILTER_POINT);
}
inline void unload(){
 if(receiver.id)UnloadRenderTexture(receiver);
 receiver={};
}

inline void beginScene(){
 receiving=false;
 if(!game.inMarsh()||!native_world::drawingWorld||!marsh_art::floorReady||
    !receiver.id||marsh_art::visibleLampCount==0||
    marsh_art::receiverPassLoc<0||marsh_art::receiverBaseLoc<0)return;
 static const auto get=reinterpret_cast<void(*)(unsigned,int*)>(glfwGetProcAddress("glGetIntegerv"));
 static const auto enabled=reinterpret_cast<unsigned char(*)(unsigned)>(glfwGetProcAddress("glIsEnabled"));
 if(!get||!enabled)return;
 view.projection=rlGetMatrixProjection();
 view.modelview=rlGetMatrixModelview();
 const auto& camera=view.modelview;
 if(camera.m1!=0||camera.m4!=0||view.projection.m15!=1)return;
 get(0x0BA2,view.viewport); // GL_VIEWPORT
 view.clipped=enabled(0x0C11)!=0;
 if(view.clipped)get(0x0C10,view.scissor); // GL_SCISSOR_BOX
 view.framebuffer=rlGetActiveFramebuffer();
 const float x=view.projection.m0*view.viewport[2]*.5f,y=-view.projection.m5*view.viewport[3]*.5f;
 view.scaleX=x*camera.m0;view.scaleY=y*camera.m5;
 view.offsetX=(1.f+view.projection.m12)*view.viewport[2]*.5f+x*camera.m12;
 view.offsetY=(1.f-view.projection.m13)*view.viewport[3]*.5f+y*camera.m13;
 receiving=view.scaleX>0&&view.scaleY>0;
}
inline void endScene(){receiving=false;}

inline bool inRange(Vector2 base){
 for(int i=0;i<marsh_art::visibleLampCount;++i){
  const auto light=marsh_art::visibleLamps[i];
  const float x=(base.x-marsh_art::lampOrigin.x-light.x)*light.z;
  const float y=(base.y-marsh_art::lampOrigin.y-light.y)*2.f*light.z;
  if(x*x+y*y<1.f)return true;
 }
 return false;
}

template<class Paint>
inline void draw(Vector2 base,Rectangle bounds,Paint paint){
 if(!receiving||!inRange(base)){paint();return;}
 // Use the same device-pixel grid as the scene. The scratch buffer contains
 // just this receiver, including its equipment and existing material passes.
 const float sx=view.scaleX,sy=view.scaleY,tx=view.offsetX,ty=view.offsetY;
 const int left=std::max(0,int(std::floor(bounds.x*sx+tx))-2);
 const int top=std::max(0,int(std::floor(bounds.y*sy+ty))-2);
 const int right=std::min(view.viewport[2],int(std::ceil((bounds.x+bounds.width)*sx+tx))+2);
 const int bottom=std::min(view.viewport[3],int(std::ceil((bounds.y+bounds.height)*sy+ty))+2);
 const int width=right-left,height=bottom-top;
 if(width<=0||height<=0||width>receiver.texture.width||height>receiver.texture.height){paint();return;}

 const bool depth=actor_art::sceneDepth;
 rlDrawRenderBatchActive();
 rlEnableFramebuffer(receiver.id);
 rlViewport(0,0,width,height);
 rlEnableScissorTest();rlScissor(0,0,width,height);
 ClearBackground(BLANK);
 rlSetMatrixProjection(MatrixOrtho(0,width,height,0,0,1));
 Matrix local=MatrixScale(sx,sy,1);
 local.m12=tx-left;local.m13=ty-top;
 rlSetMatrixModelview(local);
 actor_art::sceneDepth=false;
 native_world::beginOpaqueFrame();
 paint();
 rlDrawRenderBatchActive();

 actor_art::sceneDepth=depth;
 rlEnableFramebuffer(view.framebuffer);
 rlViewport(view.viewport[0],view.viewport[1],view.viewport[2],view.viewport[3]);
 if(view.clipped)rlScissor(view.scissor[0],view.scissor[1],view.scissor[2],view.scissor[3]);
 else rlDisableScissorTest();
 rlSetMatrixProjection(view.projection);rlSetMatrixModelview(view.modelview);
 const Vector2 anchor{base.x-marsh_art::lampOrigin.x,base.y-marsh_art::lampOrigin.y};
 const int on=1,off=0;
 BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
 BeginShaderMode(marsh_art::floorShader);
 SetShaderValue(marsh_art::floorShader,marsh_art::receiverBaseLoc,&anchor,SHADER_UNIFORM_VEC2);
 SetShaderValue(marsh_art::floorShader,marsh_art::receiverPassLoc,&on,SHADER_UNIFORM_INT);
 DrawTexturePro(receiver.texture,{0,0,float(width),-float(height)},
                {(left-tx)/sx,(top-ty)/sy,width/sx,height/sy},{},0,WHITE);
 EndShaderMode();
 SetShaderValue(marsh_art::floorShader,marsh_art::receiverPassLoc,&off,SHADER_UNIFORM_INT);
 native_world::endBlendMode();
}
}
