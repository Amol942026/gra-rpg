#pragma once
#include "entity_info.hpp"
#include "generated/marsh_death_data.hpp"
#include "generated/varkhor_ash_motion.hpp"
#include <array>

namespace ember::enemy_death {
struct Key {float collapse,recoil,settle;};
struct Mark {int frame;float collapse,recoil,settle;};
using Track=std::array<Mark,6>;
}
#include "generated/enemy_death_data.hpp"

namespace ember::enemy_death {
static_assert(std::size(data::tracks)==PeatToad);
// The final Blender pose lands on the fourth mark. Keep six ticks for the settling effects.
inline constexpr Track marshFall(int contact){
 return {{{0,0,0,0},{2,.045f,1,0},{contact/2,.4f,.14f,0},{contact,1,0,0},
          {contact+3,1,0,0},{contact+6,1,0,0}}};
}
inline constexpr Track marshTracks[]={
 marshFall(marsh_art::fall::ToadContact),marshFall(marsh_art::fall::LeechContact),
 marshFall(marsh_art::fall::WispContact),marshFall(marsh_art::fall::KeeperContact)};
static_assert(data::framesPerSecond==marsh_art::fall::FallTicksPerSecond);
static_assert(std::size(marshTracks)==BellKeeper-PeatToad+1);
// The last flight reaches the ledge before the folded settling pose.
inline constexpr int OwlPerchFrame=61;
inline constexpr Track owlLanding={{{0,0,0,0},{9,.08f,1,0},{31,.43f,.12f,0},
                                    {OwlPerchFrame,1,0,0},{69,1,0,0},{76,1,0,0}}};
inline constexpr Track ibexFall={{{0,0,0,0},{3,.08f,.70f,0},{15,.51f,.12f,0},{30,1,0,0},{33,1,0,0},{36,1,0,0}}};
inline constexpr Track mothFall={{{0,0,0,0},{4,.07f,.55f,0},{22,.43f,.12f,0},{39,1,0,0},{42,1,0,0},{45,1,0,0}}};
inline constexpr Track lynxFall=marshFall(27),hedgeFall=marshFall(22);
inline constexpr const Track& trackFor(int type){return type==FrostLynx?lynxFall:type==ShardHedgehog?hedgeFall: type==CopperOwl?owlLanding:type==SlateIbex?ibexFall:type==EclipseMoth?mothFall:marshEnemy(type)?marshTracks[type-PeatToad]:data::tracks[type];}
inline constexpr float durationScale(int type){return type==DuneJackalType?.70f:1.f;}
inline float duration(int type){return trackFor(type).back().frame*durationScale(type)/data::framesPerSecond;}
inline float endTime(int type){
 if(type==StoneGuardianType)return data::guardianSmoke.back().frame/data::framesPerSecond;
 return type==VolcanoBossType?float(varkhor_ash_motion::AirFrames)/varkhor_ash_motion::FramesPerSecond:duration(type);
}
inline float ease(float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);}
inline float window(float progress,float from,float to){return ease((progress-from)/(to-from));}
inline Key sampleTrack(const Track& track,float frame){
 frame=std::clamp(frame,0.f,float(track.back().frame));
 std::size_t i=1;
 while(i+1<track.size()&&frame>track[i].frame)++i;
 const auto a=track[i-1],b=track[i];
 const float t=ease((frame-a.frame)/(b.frame-a.frame));
 return {a.collapse+(b.collapse-a.collapse)*t,a.recoil+(b.recoil-a.recoil)*t,a.settle+(b.settle-a.settle)*t};
}
inline Key sample(int type,float progress){
 const auto& track=trackFor(type);
 return sampleTrack(track,progress*track.back().frame);
}
inline float groundContact(int type){const auto& track=trackFor(type);return float(track[3].frame)/track.back().frame;}
inline float groundContactTime(int type){return trackFor(type)[3].frame*durationScale(type)/data::framesPerSecond;}
}
