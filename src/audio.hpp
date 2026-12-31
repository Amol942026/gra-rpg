#pragma once
#include <array>
#include <fstream>
#include <cmath>
#include <string>
#include "raylib.h"
#include "game.hpp"
#include "startup_log.hpp"
#include "music_blend.hpp"
#include "finale_audio.hpp"

// Preserve headroom when several enemies, a spell and a fanfare overlap.
// The mixer is stereo float; this callback allocates nothing on the audio thread.
inline void limitEmberMix(void* buffer,unsigned int frames) {
    float* samples=static_cast<float*>(buffer);
    for(unsigned int i=0;i<frames*2;i++){
        float magnitude=std::abs(samples[i]);
        if(magnitude>.8f)samples[i]=std::copysign(.8f+.16f*(1-std::exp(-(magnitude-.8f)/.16f)),samples[i]);
    }
}

class AudioSystem {
public:
    static constexpr int CueCount=int(ember::Cue::Count);
    inline static constexpr const char* Names[CueCount]={
        "step","swing","slime-hit","wolf-hit","bone-hit","stone-hit","enemy-fall",
        "hurt","death","roll","dodge","spell","potion","pickup","equip","drop",
        "level-up","victory","enemy-attack","ui","reject","bow-shot",
        "chest-open","weapon-equip","chitin-hit","fire-hit","beast-attack","stone-attack",
        "magic-attack","venom-cast","copper-wave","obsidian-cleave","fire-breath",
        "bone-attack","chitin-attack","serpent-attack","reptile-attack","wood-attack","armored-attack","blade-attack","heavy-swing",
        "fireball-cast","fireball-impact","teleport-arrival","bow-draw",
        "ice-cast","ice-impact","lightning-cast","lightning-impact","spell-learn",
        "sporekin-attack","sporekin-hit","sporekin-fall",
        "dune-eye-attack","dune-eye-hit","dune-eye-fall",
        "cinderhorn-attack","cinderhorn-hit","cinderhorn-fall","spear-thrust","spear-impact",
        "spear-briar-thrust","spear-briar-impact","spear-oasis-thrust","spear-oasis-impact",
        "spear-basalt-thrust","spear-basalt-impact","spear-dawn-thrust","spear-dawn-impact",
        "power-sword","power-axe","power-dagger","power-spear","power-bow","cinderhorn-charge",
        "land-slime","land-beast","land-bone","land-stone","land-wood","land-shell","land-sand","land-ember",
        "slime-voice-attack","slime-voice-hit","slime-voice-fall",
        "wolf-voice-attack","wolf-voice-hit","wolf-voice-fall",
        "skeleton-voice-attack","skeleton-voice-hit","skeleton-voice-fall",
        "stone-guardian-voice-attack","stone-guardian-voice-hit","stone-guardian-voice-fall",
        "boar-voice-attack","boar-voice-hit","boar-voice-fall",
        "forest-spider-voice-attack","forest-spider-voice-hit","forest-spider-voice-fall",
        "forest-bandit-voice-attack","forest-bandit-voice-hit","forest-bandit-voice-fall",
        "treant-voice-attack","treant-voice-hit","treant-voice-fall",
        "amber-scorpion-voice-attack","amber-scorpion-voice-hit","amber-scorpion-voice-fall",
        "copper-scarab-voice-attack","copper-scarab-voice-hit","copper-scarab-voice-fall",
        "sand-cobra-voice-attack","sand-cobra-voice-hit","sand-cobra-voice-fall",
        "living-dune-voice-attack","living-dune-voice-hit","living-dune-voice-fall",
        "slag-crawler-voice-attack","slag-crawler-voice-hit","slag-crawler-voice-fall",
        "lava-salamander-voice-attack","lava-salamander-voice-hit","lava-salamander-voice-fall",
        "fire-imp-voice-attack","fire-imp-voice-hit","fire-imp-voice-fall",
        "ash-wraith-voice-attack","ash-wraith-voice-hit","ash-wraith-voice-fall",
        "obsidian-sentinel-voice-attack","obsidian-sentinel-voice-hit","obsidian-sentinel-voice-fall",
        "ember-drake-voice-attack","ember-drake-voice-hit","ember-drake-voice-fall",
        "varkhor-voice-attack","varkhor-voice-hit","varkhor-voice-fall",
        "slime-dying","wolf-dying","skeleton-dying","stone-guardian-dying",
        "boar-dying","forest-spider-dying","forest-bandit-dying","treant-dying",
        "amber-scorpion-dying","copper-scarab-dying","sand-cobra-dying","living-dune-dying",
        "slag-crawler-dying","lava-salamander-dying","fire-imp-dying","ash-wraith-dying",
        "obsidian-sentinel-dying","ember-drake-dying","varkhor-dying","sporekin-dying",
        "dune-eye-dying","cinderhorn-dying","copper-owl-flyby","copper-owl-release",
        "jackal-attack","jackal-hit","jackal-fall","jackal-dying",
        "glass-reaper-attack","glass-reaper-hit","glass-reaper-fall","glass-reaper-dying",
        "peat-toad-attack","peat-toad-hit","peat-toad-fall","peat-toad-dying",
        "marsh-leech-attack","marsh-leech-hit","marsh-leech-fall","marsh-leech-dying",
        "reed-wisp-attack","reed-wisp-hit","reed-wisp-fall","reed-wisp-dying",
        "bell-keeper-attack","bell-keeper-hit","bell-keeper-fall","bell-keeper-dying",
        "slate-ibex-attack","slate-ibex-hit","slate-ibex-fall","slate-ibex-dying",
        "eclipse-moth-attack","eclipse-moth-hit","eclipse-moth-fall","eclipse-moth-dying",
        "copper-owl-hit","copper-owl-fall",
        "frost-lynx-attack","frost-lynx-hit","frost-lynx-fall","frost-lynx-dying",
        "shard-hedgehog-attack","shard-hedgehog-hit","shard-hedgehog-fall","shard-hedgehog-dying",
        "boar-rush","guardian-throw","guardian-crash","dune-prison",
        "varkhor-eruption","varkhor-fissure","bell-keeper-toll","bell-keeper-roots",
        "slate-ibex-rush","frost-lynx-pounce","eclipse-moth-pollen","shard-hedgehog-volley",
        "copper-owl-storm","copper-owl-vortex","copper-owl-stagger","imp-burst",
        "wraith-burst",
        "fountain-health","fountain-mana","tower-renewal","stairs-up","stairs-down",
        "merchant-buy","merchant-sell","teleport-cast","pause-hover",
        "fire-rain-cast","fire-rain-wave","stone-skin-cast","fury-cast",
        "fireball-hit","ice-hit","lightning-hit","fire-rain-hit"
    };
    static constexpr int ScoreCount=MusicBlend::Count;
    inline static constexpr const char* ScoreNames[ScoreCount]={"echoes-of-the-ruins","desert","volcano","tower","marsh","ridge"};
    static constexpr float DefaultMusicVolume=.85f,DefaultEffectsVolume=.95f,MasterGain=.9f;
    float musicVolume=DefaultMusicVolume,effectsVolume=DefaultEffectsVolume;
    bool muted=false,musicMuted=false,effectsMuted=false,available=false;
    int loadedEffects=0,loadedVariations=0,loadedScores=0,playedEffects=0;
    Music music{};
private:
    struct Bank {std::array<Sound,3> sources{},voices{};std::array<float,3> gains{};int next=0;double last=-100;};
    std::array<Bank,CueCount> banks{};
    std::array<Music,ScoreCount> scores{};
    MusicBlend musicBlend{};
    FinaleAudio finale;
    bool suspended=false,wasBlocked=false,savePreferences=true,deviceOpened=false;
    bool vortexPlaying=false;
    float currentMusicVolume=0;
    unsigned variation=0;
    void applyMusicVolume(){for(int i=0;i<ScoreCount;i++)if(IsMusicValid(scores[i]))SetMusicVolume(scores[i],currentMusicVolume*musicBlend.weights[i]*finale.regionGain());}
public:
    static int scoreFor(const ember::Game& world){
        using Location=ember::WorldLocation;
        switch(world.location){
            case Location::Forest:    return 0;
            case Location::Desert:    return 1;
            case Location::Volcano:   return 2;
            case Location::MageTower: return 3;
            case Location::Swamp:     return 4;
            case Location::Ridge:     return 5;
        }
        return 0;
    }
    void loadSettings(const char* path="audio-settings.cfg") {
        std::ifstream file(path);float m,e;int mute;
        if(file>>m>>e>>mute&&std::isfinite(m)&&std::isfinite(e)){
            musicVolume=std::clamp(m,0.f,1.f);effectsVolume=std::clamp(e,0.f,1.f);muted=mute!=0;
            // The original settings contain only volumes and the master mute.
            int musicMute=0,effectsMute=0;
            musicMuted=effectsMuted=false;
            if(file>>musicMute>>effectsMute){musicMuted=musicMute!=0;effectsMuted=effectsMute!=0;}
        }
    }
    void saveSettings(const char* path="audio-settings.cfg") const {
        std::ofstream file(path);if(file)file<<musicVolume<<' '<<effectsVolume<<' '<<int(muted)<<' '<<int(musicMuted)<<' '<<int(effectsMuted)<<'\n';
    }
    void init(bool enabled=true,bool preferences=true) {
        savePreferences=preferences;
        if(preferences)loadSettings();
        if(!enabled)return;
        startupLog.write("Opening audio device");
        InitAudioDevice();deviceOpened=IsAudioDeviceReady();available=deviceOpened;
        startupLog.write(available?"Audio device ready":"Audio device unavailable");
        if(!available)return; // The game remains playable without an audio device.
        SetMasterVolume(MasterGain);
        AttachAudioMixedProcessor(limitEmberMix);
        for(int i=0;i<CueCount;i++){
            auto& bank=banks[i];std::string stem=std::string("assets/audio/")+Names[i];
            for(int v=0;v<3;v++){
                std::string path=stem+(v?"-v"+std::to_string(v+1):"")+".wav";
                if(FileExists(path.c_str())){bank.sources[v]=LoadSound(path.c_str());if(IsSoundValid(bank.sources[v]))loadedVariations++;}
                Sound source=IsSoundValid(bank.sources[v])?bank.sources[v]:bank.sources[0];
                if(IsSoundValid(source))bank.voices[v]=LoadSoundAlias(source);
            }
            if(!IsSoundValid(bank.sources[0]))continue;
            loadedEffects++;
        }
        startupLog.write("Sound effects ready; loading music");
        for(int i=0;i<ScoreCount;i++){
            std::string path=std::string("assets/audio/")+ScoreNames[i]+".ogg";
            if(!FileExists(path.c_str()))continue;scores[i]=LoadMusicStream(path.c_str());
            if(IsMusicValid(scores[i])){scores[i].looping=true;SetMusicVolume(scores[i],0);loadedScores++;}
        }
        finale.load();
        music=scores[0];if(IsMusicValid(music))PlayMusicStream(music);
    }
    void stopEffects() {
        if(!available)return;
        for(auto& bank:banks)for(Sound voice:bank.voices)if(IsSoundValid(voice))StopSound(voice);
    }
    void stopCue(ember::Cue cue) {
        if(!available)return;
        for(Sound voice:banks[int(cue)].voices)if(IsSoundValid(voice))StopSound(voice);
    }
    void play(ember::Cue cue,ember::V position={},ember::V listener={},bool spatial=false,float gain=1) {
        if(!available||!effectsEnabled()||effectsVolume<=0||suspended)return;
        int i=int(cue);if(i<0||i>=CueCount)return;
        auto& bank=banks[i];if(!IsSoundValid(bank.sources[0]))return;
        const bool dying=ember::enemyDyingCue(cue);
        const double spacing=cue==ember::Cue::Step?.085:cue==ember::Cue::PauseHover?.065:.045;
        double now=GetTime();if(!dying&&!ember::enemyLandingCue(cue)&&now-bank.last<spacing)return;
        float attenuation=1,pan=.5f;
        if(spatial){
            const ember::V delta=position-listener;
            // The edge of the rain can hit targets beyond the normal 12-unit falloff.
            const bool longRange=dying||ember::spellHitCue(cue)||cue==ember::Cue::FireRainWave;
            const float d=ember::length(delta),range=longRange?17.f:12.f;
            if(d>=range)return;
            attenuation=longRange?1.f-(d/range)*(d/range):std::clamp(1-d/range,.05f,1.f);
            // raylib's pan=0 is right; isometric screen X increases with x-y.
            pan=std::clamp(.5f-(delta.x-delta.y)*.045f,.1f,.9f);
        }
        int slot=bank.next;Sound voice=bank.voices[slot];bank.next=(slot+1)%3;
        if(!IsSoundValid(voice))return;
        StopSound(voice);float pitch=1;
        // Keep the tuned chimes, the portal build-up and the authored step sequences intact.
        const bool interaction=cue==ember::Cue::ChestOpen||(cue>=ember::Cue::FountainHealth&&cue<=ember::Cue::PauseHover);
        if(!interaction&&cue!=ember::Cue::Ui&&cue!=ember::Cue::Reject&&cue!=ember::Cue::LevelUp&&cue!=ember::Cue::Victory&&cue!=ember::Cue::Pickup&&cue!=ember::Cue::BowDraw){
            variation=variation*1664525u+1013904223u;pitch=.975f+(variation%51)/1000.f;
        }
        SetSoundPitch(voice,pitch);SetSoundPan(voice,pan);
        bank.gains[slot]=gain*attenuation*(cue==ember::Cue::Step?.52f:1.f);
        SetSoundVolume(voice,effectsVolume*bank.gains[slot]);
        PlaySound(voice);bank.last=now;playedEffects++;
        if(cue==ember::Cue::OwlStorm||cue==ember::Cue::OwlVortex)vortexPlaying=true;
    }
    void update(float dt,ember::Game& world,bool blocked,bool focused,bool cinematic=false,bool merchantOpen=false,
                const ember::TowerSequence* story=nullptr,bool towerWorkPanel=false) {
        if(!available){world.sounds.clear();return;}
        if(blocked&&!wasBlocked)stopEffects();wasBlocked=blocked;
        const bool stringUnderTension=world.bowDrawing&&world.bowDrawTime>=0;
        if(!stringUnderTension)stopCue(ember::Cue::BowDraw);
        if(!focused&&!suspended){stopEffects();for(auto score:scores)if(IsMusicValid(score))PauseMusicStream(score);suspended=true;}
        if(focused&&suspended){for(int i=0;i<ScoreCount;i++)if(IsMusicValid(scores[i])&&musicBlend.weights[i]>.001f)ResumeMusicStream(scores[i]);suspended=false;}
        int desired=scoreFor(world);if(!IsMusicValid(scores[desired]))desired=0;
        musicBlend.update(dt,desired);music=scores[desired];
        float target=!musicEnabled()||!focused?0:musicVolume*((blocked||world.allocationRequired)?.65f:world.dead()?.3f:1.f);
        for(auto& bank:banks)for(int i=0;i<3;i++)if(IsSoundValid(bank.voices[i]))
            SetSoundVolume(bank.voices[i],effectsEnabled()?effectsVolume*bank.gains[i]:0);
        if(finale.rolling()&&(!story||!story->credits()))currentMusicVolume=0;
        currentMusicVolume+=(target-currentMusicVolume)*std::min(1.f,std::max(0.f,dt)*5);
        finale.update(story,focused&&cinematic,musicEnabled()?musicVolume:0,effectsEnabled()?effectsVolume:0);
        applyMusicVolume();
        for(int i=0;i<ScoreCount;i++)if(IsMusicValid(scores[i])&&!suspended){
            if(musicBlend.weights[i]>.001f){if(!IsMusicStreamPlaying(scores[i]))PlayMusicStream(scores[i]);UpdateMusicStream(scores[i]);}
            else if(IsMusicStreamPlaying(scores[i]))StopMusicStream(scores[i]);
        }
        if(vortexPlaying&&(blocked||!focused||world.dead()||std::none_of(world.enemies.begin(),world.enemies.end(),[](const auto& e){
            return e.alive&&e.type==ember::CopperOwl&&e.owlFlight==ember::ridge::Flight::Storm;
        }))){
            stopCue(ember::Cue::OwlStorm);stopCue(ember::Cue::OwlVortex);vortexPlaying=false;
        }
        if(focused){
            const bool audibleDeath=!blocked&&std::any_of(world.sounds.begin(),world.sounds.end(),[&](const auto& event){
                return ember::enemyDyingCue(event.cue)&&ember::distance({event.x,event.y},world.player)<17.f;
            });
            for(const auto& event:world.sounds){
                const bool fanfare=event.cue==ember::Cue::LevelUp||event.cue==ember::Cue::Victory;
                const bool deathSound=ember::enemyDyingCue(event.cue)||ember::enemyLandingCue(event.cue);
                const bool gameplaySound=!blocked&&(!world.allocationRequired||deathSound||ember::spellHitCue(event.cue));
                // Opening a panel blocks the world in the very frame that queued its
                // confirmation. Pass only interface actions and the workbench result.
                const bool ui=event.cue==ember::Cue::Ui||event.cue==ember::Cue::Reject;
                const bool crafted=towerWorkPanel&&event.cue==ember::Cue::Pickup;
                const bool portal=cinematic&&(event.cue==ember::Cue::TeleportCast||event.cue==ember::Cue::TeleportArrival);
                const bool trade=merchantOpen&&(event.cue==ember::Cue::MerchantBuy||event.cue==ember::Cue::MerchantSell);
                if((event.cue!=ember::Cue::BowDraw||stringUnderTension)&&
                   (gameplaySound||fanfare||event.cue==ember::Cue::SpellLearn||portal||trade||ui||crafted))
                    play(event.cue,{event.x,event.y},world.player,!(trade||ui||crafted),audibleDeath&&fanfare?.58f:1.f);
            }
        }
        world.sounds.clear();
    }
    void toggleMute(){muted=!muted;if(muted){stopEffects();finale.muteMusic();finale.muteEffects();}}
    bool musicEnabled()const{return !muted&&!musicMuted;}
    bool effectsEnabled()const{return !muted&&!effectsMuted;}
    void toggleMusic(){
        // A channel button can re-enable just that channel after M muted both.
        if(muted){muted=false;musicMuted=false;effectsMuted=true;}
        else musicMuted=!musicMuted;
        if(musicMuted){currentMusicVolume=0;applyMusicVolume();finale.muteMusic();}
    }
    void toggleEffects(){
        if(muted){muted=false;effectsMuted=false;musicMuted=true;currentMusicVolume=0;applyMusicVolume();}
        else effectsMuted=!effectsMuted;
        if(effectsMuted){stopEffects();finale.muteEffects();}
    }
    bool musicReady()const{return IsMusicValid(music);}
    float effectiveMusicVolume()const{return currentMusicVolume;}
    bool isSuspended()const{return suspended;}
    void shutdown() {
        if(savePreferences)saveSettings();
        if(!deviceOpened)return;
        stopEffects();
        finale.unload();
        for(auto score:scores)if(IsMusicValid(score))UnloadMusicStream(score);music={};
        for(auto& bank:banks){
            for(Sound voice:bank.voices)if(IsSoundValid(voice))UnloadSoundAlias(voice);
            for(auto source:bank.sources)if(IsSoundValid(source))UnloadSound(source);
        }
        DetachAudioMixedProcessor(limitEmberMix);
        CloseAudioDevice();available=false;deviceOpened=false;
    }
};
