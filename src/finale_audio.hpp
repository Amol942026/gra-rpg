#pragma once
#include "raylib.h"
#include "tower_story.hpp"

// Each shot has its own clock. Advancing a subtitle can change when a shot
// starts, but the glass contacts and the three fractures stay in sync.
class FinaleAudio {
    struct Track {
        Music stream{};
        bool started=false,paused=false;
        void load(const char* path){
            if(!FileExists(path))return;
            stream=LoadMusicStream(path);
            if(IsMusicValid(stream)){stream.looping=false;SetMusicVolume(stream,0);}
        }
        void stop(){
            if(started)StopMusicStream(stream);
            started=paused=false;
        }
        void pause(){
            if(started&&!paused){PauseMusicStream(stream);paused=true;}
        }
        void volume(float gain){
            if(started)SetMusicVolume(stream,gain);
        }
        void tick(float offset,float gain){
            if(!IsMusicValid(stream))return;
            if(offset<0||offset>=GetMusicTimeLength(stream)){stop();return;}
            if(!started){
                SetMusicVolume(stream,gain);
                PlayMusicStream(stream);
                if(offset>.015f)SeekMusicStream(stream,offset);
                started=true;
            }else{
                volume(gain);
                if(paused){ResumeMusicStream(stream);paused=false;}
            }
            UpdateMusicStream(stream);
        }
        void unload(){
            stop();
            if(IsMusicValid(stream))UnloadMusicStream(stream);
            stream={};
        }
    };
    Track music,shards,seal,ending;
    float last=-1,shardStart=-1,sealStart=-1,creditsAge=-1,blend=0;
    void reset(){
        music.stop();shards.stop();seal.stop();ending.stop();
        last=shardStart=sealStart=creditsAge=-1;
        blend=0;
    }
    // Let the reverb trail over the cut. For a manually advanced shot,
    // jump to the resolved accent instead of playing the skipped build-up.
    static float shot(const ember::TowerSequence& scene,size_t line,float accent,float& start,Track& track){
        if(scene.phase==ember::TowerPhase::Dialogue&&scene.line==line){
            start=scene.time-scene.age;
            return scene.age;
        }
        if(start<0)return -1;
        if(scene.phase==ember::TowerPhase::Dialogue&&scene.line>line&&scene.time-start<accent){
            track.stop();
            start=scene.time-accent;
        }
        return scene.time-start;
    }
public:
    void load(){
        music.load("assets/media/serce-switu-final/lamp.ogg");
        shards.load("assets/media/serce-switu-final/shards.wav");
        seal.load("assets/media/serce-switu-final/seal.wav");
        ending.load("assets/media/napisy-koncowe/home.ogg");
    }
    void unload(){reset();music.unload();shards.unload();seal.unload();ending.unload();}
    void muteMusic(){music.volume(0);ending.volume(0);}
    void muteEffects(){shards.volume(0);seal.volume(0);}
    bool rolling()const{return creditsAge>=0;}
    float regionGain()const{return 1-blend;}
    void update(const ember::TowerSequence* scene,bool playing,float song,float effects){
        using namespace ember;
        if(!scene||!scene->active()||!scene->finale()){
            if(last>=0)reset();
            return;
        }
        if(!playing){music.pause();shards.pause();seal.pause();ending.pause();return;}
        const auto& s=*scene;
        // A save can replace the current scene without a frame of exploration.
        if(last>=0&&(s.time<last||s.time-last>.15f||rolling()!=s.credits()))reset();
        last=s.time;
        if(s.credits()){
            // The score starts at the cut, regardless of how quickly the
            // player advanced the preceding conversation.
            if(creditsAge>=0&&(s.age<creditsAge||s.age-creditsAge>.15f))ending.stop();
            creditsAge=s.age;
            blend=IsMusicValid(ending.stream)?1:0;
            ending.tick(s.age,song);
            return;
        }
        const float join=shot(s,dawn_finale::Join,dawn_finale::Contact,shardStart,shards);
        const float wave=shot(s,dawn_finale::Window,dawn_finale::SealClosed,sealStart,seal);
        const float end=s.phase==TowerPhase::Closing?1-storyEase(s.age/TowerSequence::ClosingTime):1;
        blend=IsMusicValid(music.stream)?storyEase(s.time/1.35f):0;
        const auto duck=[](float t,float release){
            if(t<0)return 0.f;
            return storyEase(t/.48f)*(1-storyEase((t-release)/.85f));
        };
        const float space=std::max(duck(join,3.55f),duck(wave,4.14f));
        music.tick(s.time,song*blend*end*(1-.38f*space));
        shards.tick(join,effects*end);
        seal.tick(wave,effects*end);
    }
};
