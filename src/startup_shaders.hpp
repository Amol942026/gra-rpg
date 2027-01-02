#pragma once
#include "raylib.h"
#include "rlgl.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <utility>
#include <string>
#include <vector>

extern "C" void (*glfwGetProcAddress(const char*))(void);
extern "C" int glfwExtensionSupported(const char*);

// Only used during startup. The source remains authoritative. Never ship
// a driver's native binaries with the game or look for them in a save.
namespace startup_shaders {
namespace fs=std::filesystem;
struct Cache {
 fs::path directory;
 std::string driver;
 std::vector<int> formats;
 unsigned (*create)()=nullptr;
 void (*query)(unsigned,unsigned,int*)=nullptr;
 void (*restore)(unsigned,unsigned,const void*,int)=nullptr;
 void (*store)(unsigned,int,int*,unsigned*,void*)=nullptr;
 int hits=0,writes=0;
};
inline Cache cache;

template<class T> inline bool function(T& fn,const char* name){
 fn=reinterpret_cast<T>(glfwGetProcAddress(name));
 return fn!=nullptr;
}

inline void init(const fs::path& directory){
 cache={};
 if(directory.empty()||(rlGetVersion()!=RL_OPENGL_33&&rlGetVersion()!=RL_OPENGL_43))return;
 void (*integer)(unsigned,int*)=nullptr;
 const unsigned char* (*info)(unsigned)=nullptr;
 if(!function(integer,"glGetIntegerv")||!function(info,"glGetString"))return;
 int major=0,minor=0;
 integer(0x821B,&major);integer(0x821C,&minor);
 if(major*10+minor<41&&!glfwExtensionSupported("GL_ARB_get_program_binary"))return;
 if(!function(cache.create,"glCreateProgram")||!function(cache.query,"glGetProgramiv")||
    !function(cache.restore,"glProgramBinary")||!function(cache.store,"glGetProgramBinary"))return;
 int count=0;integer(0x87FE,&count); // GL_NUM_PROGRAM_BINARY_FORMATS
 if(count<=0||count>256)return;
 cache.formats.resize(count);integer(0x87FF,cache.formats.data());
 cache.driver=RAYLIB_VERSION;
 for(unsigned field:{0x1F00u,0x1F01u,0x1F02u,0x8B8Cu}){ // Vendor, renderer, GL and GLSL
  const auto* text=info(field);
  if(!text)return;
  cache.driver+='\n';cache.driver+=reinterpret_cast<const char*>(text);
 }
 std::error_code ec;
 fs::create_directories(directory,ec);
 if(!ec)cache.directory=directory;
}

// Find locations on the new program. A driver may assign different
// locations after restoring a binary. Raylib owns and frees shader.locs.
using Locations=std::array<int,RL_MAX_SHADER_LOCATIONS>;
inline Locations bindings(unsigned id){
 Locations result;result.fill(-1);
 for(auto [slot,name]:std::initializer_list<std::pair<int,const char*>>{
     {SHADER_LOC_VERTEX_POSITION,"vertexPosition"},{SHADER_LOC_VERTEX_TEXCOORD01,"vertexTexCoord"},
     {SHADER_LOC_VERTEX_TEXCOORD02,"vertexTexCoord2"},{SHADER_LOC_VERTEX_COLOR,"vertexColor"},
     {SHADER_LOC_VERTEX_NORMAL,"vertexNormal"},{SHADER_LOC_VERTEX_TANGENT,"vertexTangent"}})
  result[slot]=rlGetLocationAttrib(id,name);
 for(auto [slot,name]:std::initializer_list<std::pair<int,const char*>>{
     {SHADER_LOC_MATRIX_MVP,"mvp"},{SHADER_LOC_MATRIX_VIEW,"matView"},{SHADER_LOC_MATRIX_PROJECTION,"matProjection"},
     {SHADER_LOC_MATRIX_MODEL,"matModel"},{SHADER_LOC_MATRIX_NORMAL,"matNormal"},
     {SHADER_LOC_COLOR_DIFFUSE,"colDiffuse"},{SHADER_LOC_MAP_DIFFUSE,"texture0"},
     {SHADER_LOC_MAP_SPECULAR,"texture1"},{SHADER_LOC_MAP_NORMAL,"texture2"}})
  result[slot]=rlGetLocationUniform(id,name);
 return result;
}

struct Header {
 std::uint32_t version=0x45464701,sourceBytes=0,format=0,binaryBytes=0,crc=0;
};
static_assert(sizeof(Header)==20);
constexpr int MaxProgram=4*1024*1024;
inline Shader restore(const fs::path& path,const std::string& source){
 std::ifstream in(path,std::ios::binary);
 Header h;
 if(!in.read(reinterpret_cast<char*>(&h),sizeof h)||h.version!=Header{}.version||
    h.sourceBytes!=source.size()||h.binaryBytes==0||h.binaryBytes>MaxProgram||
    std::find(cache.formats.begin(),cache.formats.end(),int(h.format))==cache.formats.end())return {};
 std::string expected(source.size(),'\0');
 if(!in.read(expected.data(),h.sourceBytes)||expected!=source)return {};
 std::vector<unsigned char> data(h.binaryBytes);
 if(!in.read(reinterpret_cast<char*>(data.data()),h.binaryBytes)||in.peek()!=EOF||
    ComputeCRC32(data.data(),int(data.size()))!=h.crc)return {};
 const unsigned program=cache.create();
 if(!program)return {};
 cache.restore(program,h.format,data.data(),int(data.size()));
 int linked=0;cache.query(program,0x8B82,&linked); // GL_LINK_STATUS
 if(linked){
  const auto locs=bindings(program);
  if(auto* dst=static_cast<int*>(MemAlloc(sizeof locs))){
   std::copy(locs.begin(),locs.end(),dst);
   cache.hits++;
   return {program,dst};
  }
 }
 rlUnloadShaderProgram(program);
 return {};
}

inline void remember(const fs::path& path,const std::string& source,Shader shader){
 if(!shader.id||shader.id==rlGetShaderIdDefault()||!shader.locs)return;
 const auto locs=bindings(shader.id);
 if(!std::equal(locs.begin(),locs.end(),shader.locs))return;
 int size=0;cache.query(shader.id,0x8741,&size); // GL_PROGRAM_BINARY_LENGTH
 if(size<=0||size>MaxProgram||source.size()>MaxProgram)return;
 std::vector<unsigned char> data(size);
 int written=0;unsigned format=0;
 cache.store(shader.id,size,&written,&format,data.data());
 if(written<=0||written>size)return;
 Header h;
 h.sourceBytes=unsigned(source.size());h.binaryBytes=unsigned(written);h.format=format;
 h.crc=ComputeCRC32(data.data(),written);
 auto tmp=path;
 tmp+="."+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".tmp";
 std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
 if(!out)return;
 out.write(reinterpret_cast<const char*>(&h),sizeof h);
 out.write(source.data(),h.sourceBytes);
 out.write(reinterpret_cast<const char*>(data.data()),written);
 out.close();
 std::error_code ec;
 if(out){
  fs::rename(tmp,path,ec);
  if(!ec){++cache.writes;return;}
 }
 fs::remove(tmp,ec);
}

inline Shader memory(const char* name,const char* vertex,const char* fragment){
 if(cache.directory.empty()||!fragment)return LoadShaderFromMemory(vertex,fragment);
 const auto path=cache.directory/(std::string(name)+".bin");
 const std::string source=cache.driver+'\0'+(vertex?vertex:"")+'\0'+fragment;
 if(auto program=restore(path,source);program.id)return program;
 auto program=LoadShaderFromMemory(vertex,fragment);
 remember(path,source,program);
 return program;
}

inline Shader files(const char* name,const char* vs,const char* fs){
 if(cache.directory.empty())return LoadShader(vs,fs);
 char* vertex=vs?LoadFileText(vs):nullptr;
 char* fragment=LoadFileText(fs);
 auto shader=(!vs||vertex)&&fragment?memory(name,vertex,fragment):LoadShader(vs,fs);
 if(vertex)UnloadFileText(vertex);
 if(fragment)UnloadFileText(fragment);
 return shader;
}
}

