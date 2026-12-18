#pragma once
extern "C" void (*glfwGetProcAddress(const char*))(void);
namespace native_world {
inline bool drawingWorld=false;
// Submit a finished layer without waiting for the GPU. In particular, do
// not keep an entire frame queued on the CPU until the final DXGI handoff.
inline void submitLayer(){
 static const auto flush=reinterpret_cast<void(*)()>(glfwGetProcAddress("glFlush"));
 if(flush){rlDrawRenderBatchActive();flush();}
}
inline void beginSourceOver(){
 // Blend RGB normally while keeping the coverage of the pixels underneath.
 rlSetBlendFactorsSeparate(RL_SRC_ALPHA,RL_ONE_MINUS_SRC_ALPHA,RL_ONE,RL_ONE_MINUS_SRC_ALPHA,RL_FUNC_ADD,RL_FUNC_ADD);
 BeginBlendMode(BLEND_CUSTOM_SEPARATE);
}
inline void restoreBlend(){if(drawingWorld)beginSourceOver();}
inline void endBlendMode(){EndBlendMode();restoreBlend();}
inline void beginOpaqueFrame(){drawingWorld=true;restoreBlend();}
inline void finishOpaqueBackground(){drawingWorld=false;EndBlendMode();}
}
