#pragma once
#include "raylib.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <exception>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

// OpenGL readback stays on the render thread. Only the owned CPU pixels
// cross to the encoder. Repeated F12 presses target the same file, so keep
// at most one waiting frame in addition to the one already being encoded.
class ScreenshotWriter {
    const std::filesystem::path file;
    std::mutex mutex;
    std::condition_variable ready;
    Image waiting{};
    bool closing=false;
    std::atomic<bool> ok{true};
    std::thread worker;

    bool save(Image image)const{
        namespace fs=std::filesystem;
        std::error_code ec;
        if(file.has_parent_path())fs::create_directories(file.parent_path(),ec);
        if(ec)return false;
        int size=0;
        std::unique_ptr<unsigned char,decltype(&MemFree)> png(ExportImageToMemory(image,".png",&size),MemFree);
        if(!png||size<=0)return false;

        // Leave the previous screenshot intact if encoding or writing fails.
        fs::path temp=file;
        temp+="."+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".tmp";
        std::ofstream out(temp,std::ios::binary);
        if(!out)return false;
        out.write(reinterpret_cast<const char*>(png.get()),size);
        out.close();
        if(out)fs::rename(temp,file,ec);
        if(out&&!ec)return true;
        fs::remove(temp,ec);
        return false;
    }
    void encode(Image image){
        try{if(!save(image))ok=false;}
        catch(const std::exception&){ok=false;}
        UnloadImage(image);
    }
    void run(){
        for(;;){
            Image image{};
            {
                std::unique_lock lock(mutex);
                ready.wait(lock,[&]{return closing||waiting.data;});
                if(!waiting.data)return;
                std::swap(image,waiting);
            }
            encode(image);
        }
    }
public:
    explicit ScreenshotWriter(std::filesystem::path path):file(std::move(path)){}
    ~ScreenshotWriter(){finish();}

    // Takes ownership of the result of presentedImage().
    void submit(Image image){
        if(!image.data){ok=false;return;}
        if(!worker.joinable()){
            closing=false;
            try{worker=std::thread(&ScreenshotWriter::run,this);}
            catch(const std::exception&){encode(image);return;}
        }
        {
            std::lock_guard lock(mutex);
            std::swap(waiting,image);
        }
        ready.notify_one();
        if(image.data)UnloadImage(image);
    }
    bool finish(){
        if(worker.joinable()){
            {
                std::lock_guard lock(mutex);
                closing=true;
            }
            ready.notify_one();
            worker.join();
        }
        return ok;
    }
};
