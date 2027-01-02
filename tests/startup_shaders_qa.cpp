// From a private runtime with the released assets, pass --no-audio
// --background-test and a fresh directory for this cache only.
#include "../src/startup_shaders.hpp"
#include <iostream>

int main(int argc,char** argv){
 using namespace startup_shaders;
 if(argc!=4||std::string(argv[1])!="--no-audio"||std::string(argv[2])!="--background-test")return 11;
 const fs::path out=argv[3];
 if(!fs::create_directories(out))return 98;
 SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_WINDOW_ALWAYS_RUN);
 InitWindow(320,200,"Emberfall QA");
 if(!IsWindowReady()||!IsWindowHidden()||IsAudioDeviceReady())return 96;
 int checks=0,errors=0;
 const auto check=[&](bool ok,const char* name){checks++;if(!ok){std::cerr<<"FAILED "<<name<<'\n';errors++;}};
 const auto draw=[&](Shader shader){
  check(shader.id&&shader.id!=rlGetShaderIdDefault(),"compiled");
  auto target=LoadRenderTexture(32,32);
  BeginTextureMode(target);ClearBackground(BLACK);BeginShaderMode(shader);
  DrawRectangle(0,0,32,32,WHITE);
  EndShaderMode();EndTextureMode();
  auto image=LoadImageFromTexture(target.texture);
  Color result=image.data?GetImageColor(image,15,15):BLANK;
  if(image.data)UnloadImage(image);
  UnloadRenderTexture(target);UnloadShader(shader);return result;
 };
 const char* red="#version 330\nout vec4 c;void main(){c=vec4(1,0,0,1);}";
 const char* blue="#version 330\nout vec4 c;void main(){c=vec4(0,0,1,1);}";
 check(draw(memory("plain",nullptr,red)).r==255,"fallback without cache");
 init(out);
 const auto path=out/"color.bin";
 const auto test=[&](const char* fragment,bool hit,const char* name){
  const int count=cache.hits;
  const auto color=draw(memory("color",nullptr,fragment));
  check((fragment==red?color.r==255&&color.b==0:color.r==0&&color.b==255)&&color.a==255,name);
  check(cache.hits==count+int(hit),name);
 };
 test(red,false,"first");
 if(cache.writes){
  test(red,true,"warm");
  test(blue,false,"different shader");
  test(blue,true,"second warm");
  auto originalDriver=cache.driver;
  cache.driver+=" (changed)";
  test(blue,false,"different driver");
  cache.driver=originalDriver;
  test(red,false,"restore source and driver");
  {std::ofstream damaged(path,std::ios::binary|std::ios::trunc);damaged<<"broken";}
  test(red,false,"truncated cache");
  test(red,true,"recovered cache");
  {std::fstream bad(path,std::ios::binary|std::ios::out|std::ios::in);
   bad.seekg(-1,std::ios::end);const char byte=char(bad.get()^1);bad.seekp(-1,std::ios::end);bad.put(byte);}
  test(red,false,"bad checksum");
  test(red,true,"rewritten cache");
  {std::ofstream extended(path,std::ios::binary|std::ios::app);extended.put('x');}
  test(red,false,"extra data");
  test(red,true,"valid after oversized input");
  const auto vs="assets/shaders/mokradla.vs",ps="assets/shaders/mokradla.fs";
  auto first=files("marsh",vs,ps);
  const int old=cache.hits;
  auto second=files("marsh",vs,ps);
  check(first.id&&second.id&&first.id!=second.id,"two independent programs");
  check(std::equal(first.locs,first.locs+RL_MAX_SHADER_LOCATIONS,second.locs),"raylib bindings");
  check(GetShaderLocation(first,"origin")>=0&&GetShaderLocation(second,"origin")>=0,"application uniforms");
  check(cache.hits==old+1,"disk shader warm");
  UnloadShader(first);UnloadShader(second);
  std::cout<<"Warm programs="<<cache.hits<<" writes="<<cache.writes<<std::endl;
  init(path/"invalid");
  check(cache.directory.empty(),"non-directory rejected");
  test(red,false,"read-only fallback");
 }else std::cout<<"Program binary unavailable, checking fallback only."<<std::endl;
 unsigned (*error)()=nullptr;function(error,"glGetError");
 check(error&&error()==0,"no GL errors");
 check(IsWindowHidden()&&!IsAudioDeviceReady(),"silent");
 CloseWindow();
 std::cout<<"checks="<<checks<<" errors="<<errors<<std::endl;
 return errors?1:0;
}
