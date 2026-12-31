#pragma once
#include "raylib.h"
#include <array>
#include <future>
#include <string>
#include <thread>
#include <utility>

namespace startup_images {
#if defined(_WIN32) && defined(EMBERFALL_WIC_PNG)
void* readRgbaPNG(const char* path,int& w,int& h) noexcept;
#endif

// Only CPU work is queued. A page is owned by this batch until take(),
// including when an incomplete set of assets triggers an early return.
class Batch {
 struct Page {
  std::string path;
  Image image{};
  std::future<void> decoding;
  void join(){if(decoding.valid())decoding.get();}
 };
 std::array<Page,32> pages{};
 int count=0;
#if defined(_WIN32) && defined(EMBERFALL_WIC_PNG)
 int next=0;
 void schedule(){
  if(next>=count)return;
  auto& page=pages[next++];
  page.decoding=std::async(std::launch::async|std::launch::deferred,[&page]{
   int w=0,h=0;
   if(auto* bytes=readRgbaPNG(page.path.c_str(),w,h))
    page.image={bytes,w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
  });
 }
#endif
public:
 Batch()=default;
 Batch(const Batch&)=delete;
 Batch& operator=(const Batch&)=delete;
 ~Batch(){
  for(auto& page:pages){
   page.join();
   if(page.image.data)UnloadImage(page.image);
  }
 }
 bool queue(const char* path){
  if(count==int(pages.size())||!FileExists(path))return false;
  pages[count++].path=path;
  return true;
 }
 void during(void (*compile)()=nullptr){
  const unsigned cores=std::thread::hardware_concurrency();
  if(!count||cores<4){if(compile)compile();return;}
#if defined(_WIN32) && defined(EMBERFALL_WIC_PNG)
  // Two or three independent system PNG decoders. Request the next page
  // only as one leaves the window. At most four 2048² images incl. upload.
  for(int i=0;i<(cores>=6?3:2);++i)schedule();
  if(compile)compile();
#else
  // This raylib build has shared decoder state. A single worker may
  // overlap shader compilation, but must finish before the next image.
  if(!compile)return;
  auto work=std::async(std::launch::async|std::launch::deferred,[this]{
   for(int i=0;i<count&&i<6;++i)pages[i].image=LoadImage(pages[i].path.c_str());
  });
  compile();
  work.get();
#endif
 }
 Image take(const char* path){
  for(int i=0;i<count;++i){
   auto& page=pages[i];
   if(page.path!=path)continue;
#if defined(_WIN32) && defined(EMBERFALL_WIC_PNG)
   if(page.decoding.valid()){page.join();schedule();}
#endif
   if(page.image.data)return std::exchange(page.image,Image{});
   break;
  }
  return LoadImage(path);
 }
};
}
