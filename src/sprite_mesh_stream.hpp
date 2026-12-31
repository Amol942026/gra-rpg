#pragma once
#include "raymath.h"
#include "shadow_geometry.hpp"

// Bounded, interleaved sprite geometry. Keep the CPU pose for picking and
// reuse this upload buffer for both the shadow and colour passes.
namespace sprite_stream {
// In rlgl 5.5 a texture switch can open a fresh draw in quad mode, and
// switching to triangles resets its texture. Both must be fixed before
// submitting the first vertex, even after a different triangle mesh.
inline void beginTriangles(unsigned texture){
 rlSetTexture(texture);
 rlBegin(RL_TRIANGLES);
 rlSetTexture(texture);
}
struct MeshStream {
 struct Packed {Vector3 position;Vector2 uv;Color color;};
 using Upload=void(*)(unsigned,std::ptrdiff_t,const void*,unsigned);
 Upload upload=nullptr;
 unsigned vao=0,vbo=0,ibo=0;
 std::vector<Packed> points;
 std::vector<unsigned short> indices;
 void unload(){
  if(vao)rlUnloadVertexArray(vao);
  if(vbo)rlUnloadVertexBuffer(vbo);
  if(ibo)rlUnloadVertexBuffer(ibo);
  *this={};
 }
 void load(){
  if(vao)return;
  upload=reinterpret_cast<Upload>(glfwGetProcAddress("glBufferData"));
  if(!upload)return;
  vao=rlLoadVertexArray();
  if(!vao||!rlEnableVertexArray(vao)){unload();return;}
  vbo=rlLoadVertexBuffer(nullptr,sizeof(Packed),true);
  ibo=rlLoadVertexBufferElement(nullptr,6*sizeof(unsigned short),true);
  if(vbo&&ibo){
   auto attribute=[](unsigned slot,int components,int type,int offset){
    rlSetVertexAttribute(slot,components,type,type==RL_UNSIGNED_BYTE,sizeof(Packed),offset);
    rlEnableVertexAttribute(slot);
   };
   attribute(RL_DEFAULT_SHADER_ATTRIB_LOCATION_POSITION,3,RL_FLOAT,offsetof(Packed,position));
   attribute(RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD,2,RL_FLOAT,offsetof(Packed,uv));
   attribute(RL_DEFAULT_SHADER_ATTRIB_LOCATION_COLOR,4,RL_UNSIGNED_BYTE,offsetof(Packed,color));
   points.resize(49152);indices.resize(49152);
  }
  rlDisableVertexArray();rlDisableVertexBuffer();
  if(!vbo||!ibo)unload();
 }
 bool submit(unsigned texture,Shader shader,int count,int elements=0){
  if(!vao||!shader.locs||!shader.id||count<=0||count>int(points.size())||elements>int(indices.size()))return false;
  rlDrawRenderBatchActive();
  if(!rlEnableVertexArray(vao))return false;
  rlEnableVertexBuffer(vbo);
  // Orphan both streams together so the CPU never edits in-flight storage.
  upload(0x8892,count*sizeof(Packed),points.data(),0x88E0);
  if(elements)upload(0x8893,elements*sizeof(unsigned short),indices.data(),0x88E0);
  rlEnableShader(shader.id);
  rlSetUniformMatrix(shader.locs[SHADER_LOC_MATRIX_MVP],MatrixMultiply(rlGetMatrixModelview(),rlGetMatrixProjection()));
  const int unit=0;
  rlSetUniform(shader.locs[SHADER_LOC_MAP_DIFFUSE],&unit,SHADER_UNIFORM_INT,1);
  if(shader.locs[SHADER_LOC_COLOR_DIFFUSE]>=0){
   const float white[]={1,1,1,1};
   rlSetUniform(shader.locs[SHADER_LOC_COLOR_DIFFUSE],white,SHADER_UNIFORM_VEC4,1);
  }
  rlActiveTextureSlot(0);rlEnableTexture(texture);
  if(elements)rlDrawVertexArrayElements(0,elements,nullptr);
  else rlDrawVertexArray(0,count);
  rlDisableTexture();rlDisableShader();rlDisableVertexArray();rlDisableVertexBuffer();
  return true;
 }
};
inline MeshStream stream;
}
