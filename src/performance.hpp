#pragma once

extern "C" void (*glfwGetProcAddress(const char*))(void);
enum class RenderStage { Update, Backdrop, Shadows, Picking, Water, World, Hud, Present, Count };
struct PerformanceProbe {
    bool enabled=false;
    void (*finish)()=nullptr;
    double previous=0;
    int frames=0;
    std::array<std::vector<double>,int(RenderStage::Count)> samples;
    void begin(){
        if(!enabled)return;
        if(!finish)finish=reinterpret_cast<void(*)()>(glfwGetProcAddress("glFinish"));
        previous=GetTime();frames++;
    }
    void end(RenderStage stage,bool gpu=false){
        if(!enabled)return;
        if(gpu){rlDrawRenderBatchActive();if(finish)finish();}
        double now=GetTime();if(frames>60)samples[int(stage)].push_back((now-previous)*1000);previous=now;
    }
    void save(){
        if(!enabled)return;
        std::ofstream report("performance-profile.txt");
        report<<"CPU and completed GPU work by stage (diagnostic glFinish barriers, excluding frame pacing)\n";
        const char* names[]={"Simulation/input/audio","Backdrop","Shadow preparation","Pointer picking","Water and terrain","World/actors","HUD","Presentation"};
        for(int i=0;i<int(RenderStage::Count);i++){
            auto values=samples[i];if(values.empty())continue;std::sort(values.begin(),values.end());
            report<<names[i]<<": mean="<<std::accumulate(values.begin(),values.end(),0.0)/values.size()
                  <<" ms; p95="<<values[size_t(values.size()*.95)]<<" ms; max="<<values.back()<<" ms\n";
        }
        // Track the time to finish one complete image. The diagnostic
        // barriers include GPU work, excluding simulation and presentation.
        std::vector<double> completed;
        for(int i=int(RenderStage::Backdrop);i<=int(RenderStage::Hud);++i){
            if(i==int(RenderStage::Backdrop))completed.assign(samples[i].size(),0.);
            if(completed.size()!=samples[i].size()){completed.clear();break;}
            for(size_t j=0;j<completed.size();j++)completed[j]+=samples[i][j];
        }
        if(!completed.empty()){
            std::sort(completed.begin(),completed.end());
            report<<"Completed render: mean="<<std::accumulate(completed.begin(),completed.end(),0.)/completed.size()
                  <<" ms; p95="<<completed[size_t(completed.size()*.95)]<<" ms; samples="<<completed.size()<<"\n";
        }
        report<<"Native frame buffer="<<canvas.texture.width<<'x'<<canvas.texture.height<<"\nAudio device opened="<<audioSystem.available<<'\n';
    }
} performance;
