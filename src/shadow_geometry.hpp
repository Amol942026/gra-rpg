#pragma once
#include "shadow_math.hpp"
#include "render_targets.hpp"
namespace shadow_geometry {
using Polygons=std::vector<std::array<Vector2,4>>;
struct Sprite {RenderTexture2D art{};Vector2 origin{};};
inline bool recording=false;
// Cap both CPU staging and the GPU stream at 16K quads. MAX blending
// makes the union of shadow masks independent of the number of draws.
inline constexpr int BatchQuads=16384;
inline int queued=0; // triangles
inline Shader batchShader{};
inline Mesh gpuMesh{};
inline Material gpuMaterial{};
inline unsigned allocations=0;
inline void beginBatch(Shader shader){
 batchShader=shader;queued=0;
 recording=gpuMesh.vertices&&shader.id;
}
inline void unloadBatch(){
 if(gpuMesh.vertices)UnloadMesh(gpuMesh);
 if(gpuMaterial.maps)MemFree(gpuMaterial.maps);
 gpuMesh={};gpuMaterial={};batchShader={};queued=0;recording=false;
}
inline void prepareBatch(){
 if(gpuMesh.vertices)return;
 gpuMesh.vertexCount=BatchQuads*6;gpuMesh.triangleCount=BatchQuads*2;
 gpuMesh.vertices=static_cast<float*>(MemAlloc(BatchQuads*18*sizeof(float)));
 if(!gpuMesh.vertices){gpuMesh={};return;}
 std::fill_n(gpuMesh.vertices,BatchQuads*18,0.f);
 UploadMesh(&gpuMesh,true);gpuMaterial=LoadMaterialDefault();
 if(!gpuMesh.vaoId||!gpuMesh.vboId||!gpuMesh.vboId[0]||!gpuMaterial.maps){unloadBatch();return;}
 ++allocations;
}
inline void submit(){
 if(!queued)return;
 const int count=queued*3,bytes=count*3*sizeof(float);
 rlDrawRenderBatchActive();
 static const auto stream=reinterpret_cast<void(*)(unsigned,std::ptrdiff_t,const void*,unsigned)>(glfwGetProcAddress("glBufferData"));
 if(stream){rlEnableVertexBuffer(gpuMesh.vboId[0]);stream(0x8892,bytes,gpuMesh.vertices,0x88E0);rlDisableVertexBuffer();}
 else UpdateMeshBuffer(gpuMesh,0,gpuMesh.vertices,bytes,0);
 Mesh drawing=gpuMesh;drawing.vertexCount=count;drawing.triangleCount=count/3;
 Material material=gpuMaterial;material.shader=batchShader;
 Matrix identity{};identity.m0=identity.m5=identity.m10=identity.m15=1;
 DrawMesh(drawing,material,identity);
 queued=0;
}
inline void flushBatch(){submit();recording=false;}
inline void raster(const Polygons& polygons,float opacity=1,Vector2 shift={0,0}){
 const auto alpha=static_cast<unsigned char>(std::clamp(opacity,0.f,1.f)*255+.5f);
 if(!alpha||polygons.empty())return;
 const bool batch=recording&&alpha==255;
 if(!batch)rlSetTexture(rlGetTextureIdDefault());
 for(size_t start=0;start<polygons.size();){
  float* output=nullptr;
  size_t end=polygons.size();
  if(batch){
   if(queued+2>BatchQuads*2)submit();
   // Reserve for both triangles, then advance only by the vertices written.
   end=std::min(end,start+size_t((BatchQuads*2-queued)/2));
   output=gpuMesh.vertices+queued*9;
  }
  for(;start<end;start++){
   const auto& p=polygons[start];
   for(size_t j=1;j+1<p.size();j++){
    int a=0,b=int(j),c=int(j+1);
    // Closed caps repeat the final corner. Match the color pass and
    // skip their zero-area second triangle before streaming the mesh.
    if(batch&&j==2&&((p[3].x==p[0].x&&p[3].y==p[0].y)||(p[3].x==p[2].x&&p[3].y==p[2].y)))continue;
    if((p[b].x-p[a].x)*(p[c].y-p[a].y)-(p[b].y-p[a].y)*(p[c].x-p[a].x)>0)std::swap(b,c);
    if(batch){++queued;for(int k:{a,b,c}){*output++=p[k].x+shift.x;*output++=p[k].y+shift.y;*output++=0.f;}}
    else{
     rlCheckRenderBatchLimit(3);rlBegin(RL_TRIANGLES);rlColor4ub(255,255,255,alpha);
     for(int k:{a,b,c}){rlTexCoord2f(0,0);rlVertex2f(p[k].x+shift.x,p[k].y+shift.y);}rlEnd();
    }
   }
  }
 }
 if(!batch)rlSetTexture(0);
}
inline Sprite bake(const Polygons& polygons){
 float l=1e6f,t=1e6f,r=-1e6f,b=-1e6f;
 for(const auto& p:polygons)for(Vector2 v:p){l=std::min(l,v.x);t=std::min(t,v.y);r=std::max(r,v.x);b=std::max(b,v.y);}
 if(r<l)return {};
 l=std::floor(l)-2;t=std::floor(t)-2;r=std::ceil(r)+2;b=std::ceil(b)+2;
 Sprite result;result.origin={-l,-t};result.art=render_targets::colorOnly(int((r-l)*2),int((b-t)*2));
 BeginTextureMode(result.art);ClearBackground(BLANK);BeginMode2D({{0,0},{0,0},0,2});
 raster(polygons,1,result.origin);EndMode2D();EndTextureMode();SetTextureFilter(result.art.texture,TEXTURE_FILTER_BILINEAR);return result;
}
inline void draw(const Sprite& sprite,Vector2 base,float opacity=1){
 if(!sprite.art.id||opacity<=0)return;const auto& tex=sprite.art.texture;
 DrawTexturePro(tex,{0,0,float(tex.width),-float(tex.height)},{base.x-sprite.origin.x,base.y-sprite.origin.y,tex.width*.5f,tex.height*.5f},{0,0},0,Fade(WHITE,opacity));
}
inline void unload(Sprite& s){if(s.art.id)UnloadRenderTexture(s.art);s={};}
}
