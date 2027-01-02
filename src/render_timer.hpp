#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// OpenGL 3.3 timer queries. Never wait for the GPU or add the presentation
// interval to rendering time. A driver without timers falls back to CPU time.
struct RenderTimer {
 static constexpr unsigned Elapsed=0x88bf,Available=0x8867,Result=0x8866;
 using Generate=void (*)(int,unsigned*);
 using Destroy=void (*)(int,const unsigned*);
 using Begin=void (*)(unsigned,unsigned);
 using End=void (*)(unsigned);
 using Read=void (*)(unsigned,unsigned,unsigned*);
 std::array<unsigned,4> queries{};
 unsigned head=0,pending=0;
 bool recording=false;
 double latestMs=0;
 Begin beginQuery=nullptr;
 End endQuery=nullptr;
 Read read=nullptr;
 Destroy destroy=nullptr;
 void init(){
  auto generate=reinterpret_cast<Generate>(glfwGetProcAddress("glGenQueries"));
  destroy=reinterpret_cast<Destroy>(glfwGetProcAddress("glDeleteQueries"));
  beginQuery=reinterpret_cast<Begin>(glfwGetProcAddress("glBeginQuery"));
  endQuery=reinterpret_cast<End>(glfwGetProcAddress("glEndQuery"));
  read=reinterpret_cast<Read>(glfwGetProcAddress("glGetQueryObjectuiv"));
  if(generate&&destroy&&beginQuery&&endQuery&&read)generate(int(queries.size()),queries.data());
 }
 void begin(){
  if(!queries[0])return;
  while(pending){
   unsigned available=0,nanoseconds=0;
   read(queries[head],Available,&available);
   if(!available)break;
   read(queries[head],Result,&nanoseconds);
   latestMs=nanoseconds*.000001;
   head=(head+1)%queries.size();--pending;
  }
  if(pending<queries.size()){
   beginQuery(Elapsed,queries[(head+pending)%queries.size()]);
   recording=true;
  }
 }
 void end(){
  if(recording){endQuery(Elapsed);++pending;recording=false;}
 }
 // The final surface handoff may wait for the display driver even when
 // the world is inexpensive. Measure scene submission and GPU execution
 // independently. Until a timestamp is available (or if the query ring
 // is backed up), keep the conservative whole submission time.
 double workMs(double sceneMs,double submittedMs)const{
  if(!(latestMs>0)||!std::isfinite(latestMs))return submittedMs;
  return std::max(pending<queries.size()?sceneMs:submittedMs,latestMs);
 }
 void unload(){
  if(queries[0])destroy(int(queries.size()),queries.data());
  *this={};
 }
};
