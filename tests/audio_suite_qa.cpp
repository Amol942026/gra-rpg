// Executes the real AudioSystem against an in-memory output sink. LoadWave is
// raylib's real decoder; every device/transport function is replaced locally.
// This cannot initialize hardware, open a window or emit audio.
#include "raylib.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>
namespace offline {
struct Voice {Wave wave{};bool alias=false,playing=false;float volume=0,pitch=1,pan=.5f;};
struct Score {Wave wave{};bool playing=false;float volume=0,offset=0;int starts=0;};
std::vector<Voice*> voices;std::vector<Score*> scores;double clock=0;bool device=false;int starts=0,plays=0,loads=0,updates=0;float masterGain=0;
Voice* voice(Sound s){return reinterpret_cast<Voice*>(s.stream.buffer);}
Score* score(Music m){return static_cast<Score*>(m.ctxData);}
void init(){device=true;starts++;}bool ready(){return device;}void close(){device=false;}
void master(float gain){masterGain=gain;}void processor(AudioCallback){}
Sound load(const char* path){Wave w=LoadWave(path);if(!w.data)return {};auto* v=new Voice;v->wave=w;voices.push_back(v);Sound s{};s.stream.buffer=reinterpret_cast<rAudioBuffer*>(v);s.frameCount=w.frameCount;loads++;return s;}
bool valid(Sound s){return s.frameCount&&s.stream.buffer;}
Sound alias(Sound src){auto* v=new Voice(*voice(src));v->alias=true;voices.push_back(v);Sound s=src;s.stream.buffer=reinterpret_cast<rAudioBuffer*>(v);return s;}
void unload(Sound s){auto* v=voice(s);if(!v->alias)UnloadWave(v->wave);voices.erase(std::find(voices.begin(),voices.end(),v));delete v;}
void play(Sound s){voice(s)->playing=true;plays++;}void stop(Sound s){voice(s)->playing=false;}
void volume(Sound s,float f){voice(s)->volume=f;}void pitch(Sound s,float f){voice(s)->pitch=f;}void pan(Sound s,float f){voice(s)->pan=f;}
Music loadMusic(const char* path){Wave w=LoadWave(path);if(!w.data)return {};auto* s=new Score;s->wave=w;scores.push_back(s);Music m{};m.ctxData=s;m.frameCount=w.frameCount;return m;}
bool validMusic(Music m){return m.ctxData&&m.frameCount;}
void unloadMusic(Music m){auto* s=score(m);UnloadWave(s->wave);scores.erase(std::find(scores.begin(),scores.end(),s));delete s;}
void playMusic(Music m){auto s=score(m);s->playing=true;s->offset=0;++s->starts;}
void stopMusic(Music m){score(m)->playing=false;}
void resumeMusic(Music m){score(m)->playing=true;}
void seekMusic(Music m,float t){score(m)->offset=t;}
float duration(Music m){Wave w=score(m)->wave;return float(w.frameCount)/w.sampleRate;}
bool playing(Music m){return score(m)->playing;}void musicVolume(Music m,float f){score(m)->volume=f;}
void updateMusic(Music){updates++;}double time(){return clock;}
}
#define InitAudioDevice offline::init
#define IsAudioDeviceReady offline::ready
#define CloseAudioDevice offline::close
#define SetMasterVolume offline::master
#define AttachAudioMixedProcessor offline::processor
#define DetachAudioMixedProcessor offline::processor
#define LoadSound offline::load
#define LoadSoundAlias offline::alias
#define IsSoundValid offline::valid
#define UnloadSound offline::unload
#define UnloadSoundAlias offline::unload
#define PlaySound offline::play
#define StopSound offline::stop
#define SetSoundVolume offline::volume
#define SetSoundPitch offline::pitch
#define SetSoundPan offline::pan
#define LoadMusicStream offline::loadMusic
#define IsMusicValid offline::validMusic
#define UnloadMusicStream offline::unloadMusic
#define PlayMusicStream offline::playMusic
#define StopMusicStream offline::stopMusic
#define PauseMusicStream offline::stopMusic
#define ResumeMusicStream offline::resumeMusic
#define SeekMusicStream offline::seekMusic
#define GetMusicTimeLength offline::duration
#define IsMusicStreamPlaying offline::playing
#define SetMusicVolume offline::musicVolume
#define UpdateMusicStream offline::updateMusic
#define GetTime offline::time
#include "../src/audio.hpp"
#undef IsAudioDeviceReady

int main(int argc,char** argv){
 if(argc!=4||std::string(argv[1])!="--no-audio"||std::string(argv[3])!="--background-test")return 3;
 namespace fs=std::filesystem;fs::current_path(fs::absolute(argv[0]).parent_path());fs::path root=argv[2];if(fs::exists(root))return 4;fs::create_directories(root);
 SetTraceLogLevel(LOG_ERROR);std::ofstream log(root/"checks.txt");int checks=0,failures=0;
 auto check=[&](bool b,const std::string& label){checks++;failures+=!b;log<<(b?"PASS ":"FAIL ")<<label<<'\n';log.flush();};
 AudioSystem audio;audio.init(true,false);ember::Game world;
 check(!IsAudioDeviceReady(),"real raylib hardware output stays closed");
 check(audio.loadedEffects==AudioSystem::CueCount&&audio.loadedVariations==AudioSystem::CueCount*3&&audio.loadedScores==AudioSystem::ScoreCount,"real AudioSystem preloads every effect, variation and regional score through the offline sink");
 check(offline::loads==AudioSystem::CueCount*3&&offline::voices.size()==size_t(AudioSystem::CueCount*6)&&offline::scores.size()==AudioSystem::ScoreCount+4,"source and alias ownership includes four non-looping finale tracks");
 check(audio.musicEnabled()&&audio.effectsEnabled()&&audio.musicVolume==.85f&&audio.effectsVolume==.95f&&offline::masterGain==.9f,"fresh defaults enable both channels with louder music, effects and master gain");
 for(auto* v:offline::voices)if(!v->alias){
  Wave w=v->wave;check(w.channels==2&&w.sampleRate==48000&&w.sampleSize==16&&w.frameCount>4000,"raylib fully decodes each PCM16 stereo effect");
  auto* samples=static_cast<short*>(w.data);int peak=0;for(unsigned i=0;i<w.frameCount*2;i++)peak=std::max(peak,std::abs(int(samples[i])));
  check(peak>100&&peak<32000,"decoded effect is non-silent with headroom");
 }
 for(int i=0;i<int(offline::scores.size());++i){
  auto* s=offline::scores[i];
  Wave m=s->wave;
  if(i>=AudioSystem::ScoreCount){
   constexpr float lengths[]={53,4.24f,6.53f,ember::dawn_finale::CreditsTime};
   check(i-AudioSystem::ScoreCount<int(std::size(lengths))&&m.channels==2&&m.sampleRate==48000&&m.sampleSize==16&&
         std::abs(m.frameCount/48000.f-lengths[i-AudioSystem::ScoreCount])<.01f,
         "raylib decodes the complete finale master at 48 kHz in stereo");
   continue;
  }
  bool decoded=m.channels==2&&m.sampleRate==48000&&m.sampleSize==16&&m.frameCount>48000*80;
  check(decoded,"raylib decodes every actual Vorbis track and complete musical phrase");
  if(!decoded)continue;
  const auto* pcm=static_cast<const short*>(m.data);
  int jump=0,firstPeak=0,lastPeak=0;
  for(unsigned c=0;c<2;c++)jump=std::max(jump,std::abs(int(pcm[c])-pcm[(m.frameCount-1)*2+c]));
  for(unsigned j=0;j<9600;j++){
   firstPeak=std::max(firstPeak,std::abs(int(pcm[j])));
   lastPeak=std::max(lastPeak,std::abs(int(pcm[m.frameCount*2-1-j])));
  }
  check(jump<600&&firstPeak>50&&lastPeak>50,"decoded loop joins without silence or an abrupt sample jump");
 }
 // Compare decoded audio, not filenames or WAV metadata. Capture the name
 // table the real game uses, so the review can be repeated after asset swaps.
 std::array<bool,AudioSystem::CueCount> enemyClip{};
 std::vector<Wave> unique;
 {
  using namespace ember;
  std::ofstream out(root/"enemy-cues.tsv");
  out<<"type\tname\tattack\thit\tdying\tfall\n";
  for(int type=0;type<EnemyTypeCount;type++){
   out<<type<<'\t'<<enemyInfo(type).name;
   for(Cue c:{enemyAttackCue(type),enemyHitCue(type),enemyDyingCue(type),enemyFallCue(type)}){
    enemyClip[int(c)]=true;out<<'\t'<<AudioSystem::Names[int(c)];
   }
   out<<'\n';
  }
  for(Cue c:{Cue::VenomCast,Cue::CopperWave,Cue::ObsidianCleave,Cue::FireBreath,Cue::CinderhornCharge,
             Cue::BoarRush,Cue::GuardianThrow,Cue::GuardianCrash,Cue::DunePrison,Cue::VarkhorEruption,
             Cue::VarkhorFissure,Cue::KeeperToll,Cue::KeeperRoots,Cue::IbexRush,Cue::LynxPounce,
             Cue::LunarPollen,Cue::ShardVolley,Cue::OwlStorm,Cue::OwlVortex,Cue::OwlStagger,Cue::ImpBurst,
             Cue::WraithBurst})enemyClip[int(c)]=true;
 }
 for(int cue=0;cue<AudioSystem::CueCount;cue++){
  std::vector<offline::Voice*> selected;
  for(int v=0;v<3;v++){for(auto* p:offline::voices)p->playing=false;offline::clock+=.2;int before=offline::plays;audio.play(static_cast<ember::Cue>(cue));
   check(offline::plays==before+1,"actual cue routes into one voice / "+std::string(AudioSystem::Names[cue]));
   for(auto* p:offline::voices)if(p->playing)selected.push_back(p);
  }
  check(selected.size()==3&&selected[0]!=selected[1]&&selected[1]!=selected[2],"successive events select three authored variants / "+std::string(AudioSystem::Names[cue]));
  if(enemyClip[cue]||cue==int(ember::Cue::ChestOpen)||cue>=int(ember::Cue::FountainHealth))for(auto* selectedVoice:selected){
   const Wave sample=selectedVoice->wave;
   if(cue==int(ember::Cue::ChestOpen))
    check(selectedVoice->pitch==1.f&&sample.frameCount>ember::ChestOpenTime*sample.sampleRate,
          "the latch and wood stop keep their authored timing throughout the hinge motion");
   auto equalPCM=[&](Wave prev){
    auto* a=static_cast<short*>(sample.data);auto* b=static_cast<short*>(prev.data);
    return sample.frameCount==prev.frameCount&&std::equal(a,a+sample.frameCount*2,b);
   };
   check(std::none_of(unique.begin(),unique.end(),equalPCM),"distinct enemy, interaction or spell PCM / "+std::string(AudioSystem::Names[cue]));
   unique.push_back(sample);
  }
 }
 {
  using namespace ember;
  Game explorer;
  for(auto field:FieldRealms){
   explorer.activateField(field);explorer.enemies.clear();
   for(auto& c:explorer.chests)if(c.location==field){
    audio.stopEffects();offline::clock+=2;
    explorer.player=c.pos+V{1.5f,0};
    const int before=audio.playedEffects;
    check(explorer.openChest(c.id)&&c.lidTimeLeft==ChestOpenTime,"open an actual regional chest");
    audio.update(.01f,explorer,false,true);
    check(audio.playedEffects==before+1&&std::count_if(offline::voices.begin(),offline::voices.end(),
        [](auto* voice){return voice->playing&&voice->volume>0&&voice->pan>.5f&&voice->pitch==1;})==1,
        "one audible hinge to the left of the listener in the offline mix");
    explorer.closeCorpse();offline::clock+=1.2;
    for(int n=0;n<20;n++)explorer.update(.05f,{},false);
    check(!c.lidTimeLeft&&explorer.openChest(c.id),"inspect the loot after the lid settles");
    audio.update(.01f,explorer,false,true);
    check(audio.playedEffects==before+1,"a settled lid cannot restart its sound");
   }
  }
  // Return the score to the initial forest state before testing crossfades.
  for(int n=0;n<100;n++)audio.update(.05f,world,false,true);
 }
 {
  using namespace ember;
  audio.stopEffects();offline::clock+=1;
  Game caster;caster.enemies.clear();caster.learnedSpells=AllSpells;caster.chooseSpell(Spell::FireRain);caster.mana=100;
  V victim=caster.player+V{13,0};caster.enemies.push_back({1,0,victim,victim,500,500});
  const int before=audio.playedEffects;
  check(caster.spell({10,0}),"cast at maximum rain range");
  audio.update(.01f,caster,false,true);offline::clock+=.51;caster.advanceAdvancedMagic(.51f);
  audio.update(.01f,caster,false,true);
  check(audio.playedEffects==before+3&&caster.enemies[0].hp<500,"the player hears cast, wave and contact at the far edge of the rain");
  check(std::count_if(offline::voices.begin(),offline::voices.end(),[](auto* v){return v->playing&&v->volume>0&&v->pan<.5f;})==2,
        "both the rain and the distant hit follow their world positions");
  caster.allocationRequired=true;offline::clock+=1;
  caster.sound(Cue::IceHit,victim);audio.update(.01f,caster,false,true);
  check(audio.playedEffects==before+4,"level-up keeps the killing spell hit audible");
  audio.toggleEffects();caster.sound(Cue::FuryCast,caster.player);caster.sound(Cue::FireRainHit,victim);
  audio.update(.01f,caster,false,true);audio.toggleEffects();
  check(audio.playedEffects==before+4&&caster.sounds.empty(),"muting effects discards spell audio without a replay");
 }
 {
  audio.stopEffects();offline::clock+=1;
  world.enemies.push_back({987,ember::CopperOwl,world.player,world.player,100,100});
  auto& owl=world.enemies.back();owl.owlFlight=ember::ridge::Flight::Storm;
  world.sound(ember::Cue::OwlStorm,world.player);
  world.sound(ember::Cue::OwlVortex,world.player);
  audio.update(.05f,world,false,true);
  auto playing=[](){return std::count_if(offline::voices.begin(),offline::voices.end(),[](auto* v){return v->playing;});};
  check(playing()==2,"the call and moving funnel can overlap");
  owl.alive=false;audio.update(.05f,world,false,true);
  check(playing()==0,"defeating the caster cuts both storm voices");
  world.enemies.pop_back();
 }
 using Location=ember::WorldLocation;
 const std::pair<Location,const char*> itinerary[]={
  {Location::Desert,"desert"},{Location::Volcano,"volcano"},{Location::Swamp,"marsh"},
  {Location::Ridge,"ridge"},{Location::MageTower,"tower"},{Location::Forest,"echoes-of-the-ruins"}
 };
 for(auto [realm,name]:itinerary){
  world.location=realm;int desired=AudioSystem::scoreFor(world);int before=offline::loads;
  check(std::string(AudioSystem::ScoreNames[desired])==name,"regional theme / "+std::string(name));
  offline::clock+=.05;audio.update(.05f,world,false,true);
  check(offline::scores[desired]->volume>0&&offline::scores[desired]->volume<audio.musicVolume&&
        std::count_if(offline::scores.begin(),offline::scores.end(),[](auto* s){return s->playing&&s->volume>0;})==2,
        "both scores play during the crossfade / "+std::string(name));
  for(int frame=1;frame<100;frame++){offline::clock+=.05;audio.update(.05f,world,false,true);}
  check(audio.music.looping,"continuous loop / "+std::string(name));
  bool quiet=true;for(int i=0;i<AudioSystem::ScoreCount;i++)if(i!=desired)quiet&=offline::scores[i]->volume<.001f&&!offline::scores[i]->playing;
  check(offline::score(audio.music)==offline::scores[desired]&&offline::scores[desired]->playing&&offline::scores[desired]->volume>.4f&&quiet,"region selects its score, fades in and stops the previous score");
  check(offline::loads==before,"realm transition does no sound-file I/O");
 }
 audio.toggleMusic();bool silent=true;for(auto* s:offline::scores)silent&=s->volume==0;check(silent&&audio.effectsEnabled(),"music toggle immediately silences every crossfading score alone");audio.toggleMusic();
 int played=audio.playedEffects;audio.toggleEffects();world.sound(ember::Cue::ChestOpen,world.player);audio.update(.05f,world,false,true);
 check(audio.playedEffects==played&&world.sounds.empty()&&audio.effectiveMusicVolume()>0,"disabled effects discard events while music continues");audio.toggleEffects();
 world.sound(ember::Cue::Swing,world.player);audio.update(.05f,world,true,true);check(audio.playedEffects==played&&world.sounds.empty(),"pause drains queued combat without replay");
 world.sound(ember::Cue::LandStone,world.player);audio.update(.05f,world,true,true);
 check(audio.playedEffects==played&&world.sounds.empty(),"pause drops queued landings while the world is frozen");
 offline::clock+=1;
 world.sound(ember::Cue::Ui,world.player);world.sound(ember::Cue::Swing,world.player);
 audio.update(.05f,world,true,true,true);
 check(audio.playedEffects==played+1,"opening Eldrin dialogue plays the interaction but suppresses combat");
 world.sound(ember::Cue::Pickup,world.player);
 audio.update(.05f,world,true,true);
 check(audio.playedEffects==played+1,"a regular pause still discards world pickups");
 world.sound(ember::Cue::Pickup,world.player);world.sound(ember::Cue::Swing,world.player);
 audio.update(.05f,world,true,true,false,false,nullptr,true);
 check(audio.playedEffects==played+2,"brewing plays the acquired potion sound in the tower panel only");
 played=audio.playedEffects;
 world.allocationRequired=true;
 world.sound(ember::Cue::LandStone,world.player);world.sound(ember::Cue::LandStone,world.player+ember::V{1,0});
 world.sound(ember::Cue::Swing,world.player);audio.update(.05f,world,false,true);
 check(audio.playedEffects==played+2&&world.sounds.empty(),"same-material landings use separate voices during visible level allocation");
 audio.stopEffects();offline::clock+=2;played=audio.playedEffects;
 world.sound(ember::enemyDyingCue(1),world.player+ember::V{13,0});
 world.sound(ember::enemyDyingCue(1),world.player+ember::V{13,0});
 world.sound(ember::Cue::LevelUp,world.player);
 audio.update(.05f,world,false,true);
 check(audio.playedEffects==played+3&&world.sounds.empty(),"distinct death voices carry beyond other effects and both play during level-up");
 played=audio.playedEffects;world.sound(ember::enemyDyingCue(1),world.player);
 audio.update(.05f,world,true,true);
 check(audio.playedEffects==played&&world.sounds.empty()&&
       std::none_of(offline::voices.begin(),offline::voices.end(),[](auto* voice){return voice->playing;}),
       "actual pause stops and drains death voices even while allocating a level");
 world.allocationRequired=false;
 for(int frame=0;frame<80;frame++)audio.update(.05f,world,true,true);check(std::abs(audio.effectiveMusicVolume()-audio.musicVolume*.65f)<.001f,"menu and pause retain sixty-five percent music instead of excessively ducking it");
 audio.update(.05f,world,false,false);silent=true;for(auto* s:offline::scores)silent&=!s->playing;check(audio.isSuspended()&&silent,"focus loss pauses every active score");
 audio.update(.05f,world,false,true);check(!audio.isSuspended()&&offline::playing(audio.music),"focus return resumes the existing selected score");
 float mix[]={-9,-1,-.5f,0,.5f,1,9,0};limitEmberMix(mix,4);check(std::abs(mix[0])<.961f&&mix[4]==.5f&&mix[2]==-.5f,"real stereo mix limiter bounds overlapping peaks while preserving quieter dynamics");
 // A story's reveal blocks combat input, but its arrival burst must be heard.
 offline::clock+=2;played=audio.playedEffects;world.sound(ember::Cue::TeleportArrival,world.player);world.sound(ember::Cue::FireballCast,world.player);
 audio.update(.05f,world,true,true,true);check(audio.playedEffects==played+1&&world.sounds.empty(),"cinematic arrival alone crosses the story input block, without leaking combat");
 offline::clock+=2;played=audio.playedEffects;world.sound(ember::Cue::TeleportArrival,world.player);audio.update(.05f,world,true,true,false);
 check(audio.playedEffects==played&&world.sounds.empty(),"actual pause drops arrival instead of replaying it later");
 offline::clock+=2;world.sound(ember::Cue::TeleportArrival,world.player);audio.update(.05f,world,true,false,true);
 check(audio.playedEffects==played&&world.sounds.empty(),"unfocused cinematic cannot emit arrival audio");
 audio.update(.05f,world,false,true);world.props.clear();world.enemies.clear();world.forage.clear();world.equipment[0]=ember::item(ember::Kind::Bow);
 world.beginBow({1,0});offline::clock+=2;played=audio.playedEffects;
 auto bowPlaying=[](){int active=0;for(auto* p:offline::voices)if(p->alias&&p->playing&&p->wave.frameCount==67200)active++;return active;};
 const int nockFrames=int(std::lround(ember::BowNockDuration*60));
 for(int i=1;i<nockFrames;i++){world.update(1.f/60,{},false);offline::clock+=1.f/60;audio.update(1.f/60,world,false,true);}
 check(audio.playedEffects==played&&bowPlaying()==0,"reaching back, extracting and placing an arrow on the string keep the tension voice silent");
 world.update(1.f/60,{},false);offline::clock+=1.f/60;audio.update(1.f/60,world,false,true);
 check(audio.playedEffects==played+1&&bowPlaying()==1,"real bow draw event starts exactly one authored 1.4-second tension voice");
 world.cancelBow();audio.update(.05f,world,false,true);check(bowPlaying()==0,"bow cancellation stops the tension voice immediately");
 world.bowDrawing=true;world.sound(ember::Cue::BowDraw,world.player);world.cancelBow();played=audio.playedEffects;audio.update(.05f,world,false,true);
 check(audio.playedEffects==played&&bowPlaying()==0,"press and release in one update cannot start stale tension audio");
 world.bowDrawing=true;world.sound(ember::Cue::BowDraw,world.player);offline::clock+=2;audio.update(.05f,world,false,true);audio.update(.05f,world,true,true);
 check(bowPlaying()==0,"opening pause stops an active bow tension sound");world.cancelBow();
 offline::clock+=2;played=audio.playedEffects;world.sound(ember::Cue::SpellLearn,world.player);world.sound(ember::Cue::IceCast,world.player);audio.update(.05f,world,true,true);
 check(audio.playedEffects==played+1&&world.sounds.empty(),"paid lesson confirmation can sound in its menu while combat cues remain blocked");
 audio.toggleEffects();offline::clock+=2;played=audio.playedEffects;world.sound(ember::Cue::SpellLearn,world.player);audio.update(.05f,world,true,true);
 check(audio.playedEffects==played&&world.sounds.empty(),"muted lesson confirmations are discarded instead of replayed after closing the menu");audio.toggleEffects();
 {
  using ember::Cue;
  if(!audio.effectsEnabled())audio.toggleEffects();
  auto emit=[&](bool focused,bool cinematic,bool shop,int expected){
   offline::clock+=1;int before=audio.playedEffects;
   for(auto c:{Cue::MerchantBuy,Cue::MerchantSell,Cue::TeleportCast,Cue::TeleportArrival,Cue::Swing,Cue::Pickup})world.sound(c,world.player);
   audio.update(.05f,world,true,focused,cinematic,shop);
   check(audio.playedEffects==before+expected&&world.sounds.empty(),"only the active overlay can play its actions, all other events are drained");
  };
  emit(true,false,true,2);emit(true,true,false,2);emit(true,false,false,0);
  emit(false,true,false,0);emit(false,false,true,0);emit(true,false,false,0);
  offline::clock+=1;const int before=audio.playedEffects;
  audio.play(Cue::PauseHover);offline::clock+=.012;audio.play(Cue::PauseHover);
  check(audio.playedEffects==before+1,"a rapid mouse sweep cannot stack hover ticks");
  offline::clock+=.09;audio.play(Cue::PauseHover);
  check(audio.playedEffects==before+2,"the next distinct hover can tick while the game is paused");
  audio.toggleEffects();emit(true,false,true,0);emit(true,true,false,0);
  audio.play(Cue::PauseHover);check(audio.playedEffects==before+2,"effects mute covers paused UI as well");
 }
 if(offline::scores.size()==AudioSystem::ScoreCount+4){
  using namespace ember;
  if(!audio.musicEnabled())audio.toggleMusic();
  if(!audio.effectsEnabled())audio.toggleEffects();
  auto* song=offline::scores[AudioSystem::ScoreCount];
  auto* glass=offline::scores[AudioSystem::ScoreCount+1];
  auto* seal=offline::scores[AudioSystem::ScoreCount+2];
  auto* ending=offline::scores[AudioSystem::ScoreCount+3];
  TowerSequence t;
  auto tick=[&](bool focus=true,bool cinematic=true){audio.update(.05f,world,true,focus,cinematic,false,&t);};
  t.beginReturn(4);tick();
  check(!song->starts&&!glass->starts&&!seal->starts,"earlier returns do not play the finale");
  t.beginReturn(5);
  bool joined=false,healed=false,credits=true;
  for(int n=0;n<2400&&t.active();++n){
   tick();
   if(t.credits())credits&=ending->playing&&ending->volume>0&&!song->playing&&!glass->playing&&!seal->playing&&offline::score(audio.music)->volume==0;
   else credits&=!ending->playing;
   if(t.phase==TowerPhase::Dialogue&&t.line==dawn_finale::Join&&t.age>=dawn_finale::Contact)
    joined=song->playing&&glass->playing&&glass->volume>0&&!seal->playing&&offline::score(audio.music)->volume==0;
   if(t.phase==TowerPhase::Dialogue&&t.line==dawn_finale::Window&&t.age>=dawn_finale::SealClosed)
    healed=song->playing&&!glass->playing&&seal->playing&&seal->volume>0;
   t.update(.05f);
  }
  tick();
  check(joined&&healed&&song->starts==1&&glass->starts==1&&seal->starts==1,"one score, five shard contacts and the seal cue follow their shots once");
  check(credits&&ending->starts==1&&!ending->playing,"the ending score plays once, alone, and stops when the title returns");
  check(!song->playing&&!glass->playing&&!seal->playing&&offline::score(audio.music)->volume>0,"regional music returns after the finale");
  t.beginReturn(5);t.enter(TowerPhase::Dialogue);t.line=dawn_finale::Join;t.age=1.2f;t.time=16.9f;tick();
  check(song->offset==t.time&&glass->offset==t.age&&!seal->playing,"a loaded assembly seeks the score and glass track independently");
  tick(false);check(!song->playing&&!glass->playing,"loss of focus pauses the finale");
  tick();tick(true,false);check(!song->playing&&!glass->playing,"the pause menu freezes music and glass together");
  tick();check(song->playing&&glass->playing&&song->starts==2&&glass->starts==2,"resume does not retrigger the cues");
  audio.toggleMusic();tick();check(song->volume==0&&glass->volume>0,"music mute preserves the glass");
  audio.toggleMusic();audio.toggleEffects();tick();check(song->volume>0&&glass->volume==0,"effects mute preserves the score");
  audio.toggleEffects();t.nextLine();tick();
  const auto synced=[](float a,float b){return std::abs(a-b)*48000.f<1;};
  check(synced(glass->offset,dawn_finale::Contact)&&seal->playing&&seal->offset==0,"fast dialogue resolves the heart on the cut to the valley");
  t.nextLine();tick();
  check(synced(seal->offset,dawn_finale::SealClosed),"advancing to the village resolves the last fracture");
  t.enter(TowerPhase::Dialogue);t.line=dawn_finale::Window;t.age=2.1f;t.time=21.8f;tick();
  check(!glass->playing&&seal->playing&&synced(seal->offset,t.age)&&synced(song->offset,t.time),
        "loading at the valley seeks the seal without replaying the glass");
  t.skip();for(int i=0;i<17;i++){t.update(.05f);tick();}
  check(!song->playing&&!glass->playing&&!seal->playing&&ending->playing,"skipping the finale clears its cues before the credits");
  tick(false);check(!ending->playing,"unfocused credits pause their music");
  tick();audio.toggleMusic();tick();check(ending->playing&&ending->volume==0,"music mute silences the credits");
  audio.toggleMusic();tick();
  check(ending->volume>0&&ending->starts==2,"resume and unmute do not restart the music");
  t.time+=18;t.age+=18;tick();
  check(synced(ending->offset,t.age)&&ending->starts==3,"restoring credits seeks the independent music clock");
  t.skip();tick();check(!ending->playing&&offline::score(audio.music)->volume>0,"skipping credits restores the menu score");
 }
 AudioSystem disabled;int starts=offline::starts;disabled.init(false,false);world.sound(ember::Cue::Roll,world.player);disabled.update(.05f,world,false,true);disabled.shutdown();check(offline::starts==starts&&!disabled.available&&world.sounds.empty(),"no-audio mode skips the output sink and all preloading");
 audio.shutdown();check(!IsAudioDeviceReady()&&!offline::device&&offline::voices.empty()&&offline::scores.empty(),"shutdown releases all sources and aliases once with real hardware still closed");
 std::ofstream out(root/"summary.json");out<<"{\"status\":\""<<(failures?"FAIL":"PASS")<<"\",\"checks\":"<<checks<<",\"failures\":"<<failures<<",\"effects\":"<<AudioSystem::CueCount<<",\"variants\":"<<AudioSystem::CueCount*3<<",\"music_tracks\":"<<audio.loadedScores<<",\"real_raylib_decode\":true,\"transport\":\"offline in-memory sink\",\"window_created\":false,\"audio_device_opened\":false,\"audio_played\":false}";
 std::cout<<"Offline audio integration: "<<checks<<" checks, "<<failures<<" failures\n";return failures?2:0;
}
