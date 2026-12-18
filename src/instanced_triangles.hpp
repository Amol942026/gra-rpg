#pragma once
#include "raymath.h"

// For repeated screen-space shapes. The vertex shader reconstructs each
// triangle from its vertex ID so the CPU only sends per-instance attributes.
struct InstancedTriangles {
 Shader shader{};
 unsigned vao=0;
 void unload(){
  if(vao)rlUnloadVertexArray(vao);
  if(shader.id&&shader.id!=rlGetShaderIdDefault())UnloadShader(shader);
  *this={};
 }
 bool load(const char* vertex,const char* fragment){
  if(vao)return true;
  shader=LoadShaderFromMemory(vertex,fragment);
  if(shader.id&&shader.id!=rlGetShaderIdDefault()&&shader.locs[SHADER_LOC_MATRIX_MVP]>=0)
   vao=rlLoadVertexArray();
  if(!vao)unload();
  return vao!=0;
 }
 template<class Uniforms>bool draw(int vertices,int count,Uniforms setup)const{
  if(!vao||!count)return false;
  rlDrawRenderBatchActive();
  if(!rlEnableVertexArray(vao))return false;
  rlEnableShader(shader.id);
  const auto model=MatrixMultiply(rlGetMatrixTransform(),rlGetMatrixModelview());
  rlSetUniformMatrix(shader.locs[SHADER_LOC_MATRIX_MVP],MatrixMultiply(model,rlGetMatrixProjection()));
  setup();
  rlDrawVertexArrayInstanced(0,vertices,count);
  rlDisableShader();rlDisableVertexArray();
  return true;
 }
};
