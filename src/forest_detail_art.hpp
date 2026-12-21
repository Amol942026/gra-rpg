#pragma once

namespace forest_detail {
inline constexpr Color Gel{84,143,83,255}, Fur{112,121,116,255}, Ruff{176,178,155,255};
inline constexpr Color Bone{197,181,141,255}, Bark{84,72,52,255}, Leaf{68,99,54,255};
inline constexpr Color Amber{236,178,77,255};
inline constexpr int BarkMaterial=7;

inline forest_motion::Key sample(const forest_motion::Key* keys,int section,float phase){
    float f=std::clamp(phase,0.f,1.f)*forest_motion::Frames;
    int i=std::min(int(f),forest_motion::Frames-1);
    const auto& a=keys[section*(forest_motion::Frames+1)+i];
    const auto& b=keys[section*(forest_motion::Frames+1)+i+1];
    auto mix=[t=f-i](float x,float y){return x+(y-x)*t;};
    return {mix(a.squash,b.squash),mix(a.lean,b.lean),mix(a.reach,b.reach),
            mix(a.rise,b.rise),mix(a.drift,b.drift),mix(a.twist,b.twist)};
}

struct Motion {forest_motion::Key gait,action;};
inline Motion motion(const forest_motion::Key* keys,const AnimationState& state,float walk,float attack,float breathRate){
    float breath=state.idleTime*breathRate;
    auto idle=sample(keys,0,breath-std::floor(breath)),step=sample(keys,1,state.phase);
    auto mix=[walk](float a,float b){return a+(b-a)*walk;};
    auto action=sample(keys,2,attack<0?.55f*std::sin(-std::clamp(attack,-1.f,0.f)*PI):attack);
    if(attack<0){action.squash=-action.squash;action.lean=-action.lean;action.reach=-action.reach;}
    return {{mix(idle.squash,step.squash),mix(idle.lean,step.lean),mix(idle.reach,step.reach),
             mix(idle.rise,step.rise),mix(idle.drift,step.drift),mix(idle.twist,step.twist)},action};
}

inline void surface(Rig& r,P3 p,P3 size,Color base,int cell,bool flash){
    r.rounded(p,size,flash?Text:base,flash?-1:100+cell,false,-1,true);
}

inline void slime(Rig& r,const AnimationState& s,float walk,float hit,bool flash){
    auto m=motion(forest_motion::slime,s,walk,hit,.63f);
    float stretch=1+m.gait.squash+m.action.squash;
    float height=31*stretch,width=1/std::sqrt(stretch);
    float forward=m.gait.lean+m.action.lean+m.action.reach*.32f;
    Color gel=flash?Text:Gel,rim=shade(gel,.70f);
    surface(r,{0,forward,height*.50f},{44*width,41*width+m.action.reach,height},gel,0,flash);
    for(int i=0;i<5;i++){
        float angle=(i+.35f)*2*PI/5;
        float ripple=std::sin(angle+m.gait.drift)*1.7f;
        r.rounded({std::cos(angle)*(15*width+ripple),forward+std::sin(angle)*16,3.5f},
                  {15,16,7},shade(rim,1+i*.045f));
    }
    for(float side:{-1.f,1.f}){
        float eyeZ=height*(.57f+side*.022f*m.gait.twist);
        creatureEye(r,{side*6.5f,forward+width*17.8f+m.action.reach*.32f,eyeZ},4.25f,Amber);
    }
    r.tube({{-4,forward+width*19.5f,8},{0,forward+width*21,7.5f},{4,forward+width*19.5f,8}},
           1.15f,.8f,shade(rim,.72f));
    r.rounded({-7,forward+4,height*.87f},{9,5,2},flash?Text:rgb(168,203,117));
    r.rounded({-10,forward+6,height*.93f},{4,2.6f,1.5f},flash?Text:rgb(215,231,159));
}

#include "forest_pelts.hpp"
#include "wolf_art.hpp"

#include "forest_skeleton.hpp"

struct TreantFall {
    float nearKnee,farKnee,tip,brace,flank,recoil;
};
struct TreantFallTrunk {
    P3 liveHip,posedHip;
    float pitchCos=1,pitchSin=0,rollCos=1,rollSin=0,crownLag=0,flank=0;
};
inline P3 fallenTreantTrunk(P3 point,const void* context){
    const auto& pose=*static_cast<const TreantFallTrunk*>(context);
    P3 local=point-pose.liveHip;
    // The crown lags behind the trunk just as the front branches catch it.
    const float bow=pose.crownLag*enemy_death::window(local.z,12.f,75.f);
    local.f-=12*bow;
    local.z+=15*bow;
    const float forward=local.f*pose.pitchCos+local.z*pose.pitchSin;
    const float height=local.z*pose.pitchCos-local.f*pose.pitchSin;
    return pose.posedHip+P3{local.r*pose.rollCos+height*pose.rollSin+3.5f*pose.flank*bow,
                            forward,height*pose.rollCos-local.r*pose.rollSin};
}
inline void treant(Rig& r,const AnimationState& s,float walk,float phase,bool flash,float glow=1,const TreantFall* fall=nullptr){
    auto m=motion(forest_motion::treant,s,walk,0,.32f);
    const bool striking=phase>=0;
    const auto idle=forest_melee::treantSwing[0];
    auto action=striking?forest_melee::sample(forest_melee::treantSwing,phase):idle;
    if(fall){
        const auto release=[glow](float a,float b){return a+(b-a)*glow;};
        action={release(idle.side,action.side),release(idle.forward,action.forward),release(idle.up,action.up),
                release(idle.lean,action.lean),release(idle.drop,action.drop),release(idle.twist,action.twist),
                release(idle.follow,action.follow)};
    }
    const auto gait=grounded_gait::pose(s,walk,treant_gait::Contact);
    float z=gait.hip-40+action.drop,lean=m.gait.lean+action.lean;
    Color bark=flash?Text:Bark,leaf=flash?Text:Leaf,dark=shade(bark,.53f);
    const int material=flash?-1:BarkMaterial;
    const P3 liveHip{0,action.lean*.35f,gait.hip+action.drop};
    TreantFallTrunk trunk{liveHip,{}};
    for(float side:{-1.f,1.f}){
        const auto& leg=gait.legs[side>0];
        P3 foot{side*12,leg.forward,leg.height},knee{side*10,leg.joint.forward,leg.joint.height};
        P3 hip=liveHip+P3{side*8,0,0};
        float rootTip=0;
        if(fall){
            const float flex=side==fall->flank?fall->nearKnee:fall->farKnee;
            const float upperLength=std::hypot(hip.f-knee.f,hip.z-knee.z);
            const float lowerLength=std::hypot(knee.f-foot.f,knee.z-foot.z);
            const float upper=std::atan2(knee.f-hip.f,hip.z-knee.z);
            const float lower=std::atan2(foot.f-knee.f,knee.z-foot.z);
            const float foldedUpper=(57.f-131.f*fall->tip)*DEG2RAD;
            const float foldedLower=(-82.f-16.f*fall->tip)*DEG2RAD;
            const float upperAngle=upper+(foldedUpper-upper)*flex;
            const float lowerAngle=lower+(foldedLower-lower)*flex;
            // Once the knee is down, pivot forward over that same foothold.
            const float kneeContact=side==fall->flank?5.f:2.f;
            hip.f+=(kneeContact-upperLength*std::sin(foldedUpper)-hip.f)*flex;
            hip.z+=(5.4f+upperLength*std::cos(foldedUpper)-hip.z)*flex;
            knee={side*(10+1.5f*flex),hip.f+upperLength*std::sin(upperAngle),hip.z-upperLength*std::cos(upperAngle)};
            foot={side*(12+2.f*flex),knee.f+lowerLength*std::sin(lowerAngle),
                  std::max(3.2f,knee.z-lowerLength*std::cos(lowerAngle))};
            // Finish with the roots trailing, so the prone legs keep their
            // full length and the feet do not fold underneath the trunk.
            rootTip=-2.52f*flex*enemy_death::window(fall->tip,.23f,1);
            trunk.posedHip=trunk.posedHip+P3{0,hip.f,hip.z}*.5f;
        }
        // One uninterrupted strip of grain flows out of a wide buttress
        // inside the trunk. Shared rings round the joint at the moving knee.
        const float flex=fall?(side==fall->flank?fall->nearKnee:fall->farKnee):0.f;
        const P3 buttress=hip+P3{-side*3.4f,0,10-8*flex};
        const P3 thigh=hip+(knee-hip)*.42f,shin=knee+(foot-knee)*.35f;
        r.tube({buttress,hip+(buttress-hip)*.37f,hip,thigh,
                knee+(thigh-knee)*.34f,knee*.78f+(thigh+shin)*.11f,shin,
                foot+(shin-foot)*.33f,foot,foot+(foot-shin)*.17f},
               13,12.5f,bark,material,true,{1.44f,1.34f,1.22f,1.02f,.95f,.93f,.86f,.78f,.87f,.04f});
        for(int root=0;root<3;root++){
            const float length=10+root*2.f;
            P3 tip=foot+P3{side*(root-1)*7,length*std::cos(rootTip),-3-length*std::sin(rootTip)};
            r.tapered(foot,tip,5.1f,3.9f,shade(bark,1-root*.08f),.18f,material);
        }
    }
    if(fall){
        const float knees=(fall->nearKnee+fall->farKnee)*.5f;
        const float pitch=(9*knees+81*fall->tip-5*fall->recoil)*DEG2RAD;
        const float roll=fall->flank*(9*fall->tip+7*fall->recoil)*DEG2RAD;
        trunk.pitchSin=std::sin(pitch);trunk.pitchCos=std::cos(pitch);
        trunk.rollSin=std::sin(roll);trunk.rollCos=std::cos(roll);
        trunk.crownLag=fall->tip*(1-fall->tip);
        trunk.flank=fall->flank;
        r.setDeformation(fallenTreantTrunk,&trunk);
    }
    for(float side:{-1.f,1.f}){
        const auto key=side>0?action:forest_melee::treantSwing[0];
        P3 shoulder{side*16,lean+side*action.twist*.6f,70+z+m.gait.rise};
        const float brace=fall?fall->brace*(side==fall->flank?1.f:.70f):0;
        const auto arm=enemy_arm::solve({shoulder.r,shoulder.f,shoulder.z},
            {shoulder.r+side*(key.side+brace*13),shoulder.f+key.forward+side*m.gait.reach+brace*29,
             shoulder.z+key.up+brace*15},21,20);
        P3 elbow{arm.elbow.side,arm.elbow.forward,arm.elbow.up};
        P3 hand{arm.hand.side,arm.hand.forward,arm.hand.up};
        const P3 socket{side*5,lean*.41f,64+z};
        const P3 upper=shoulder+(elbow-shoulder)*.38f,lower=elbow+(hand-elbow)*.35f;
        const P3 crook=shoulder*.70f+(socket+upper)*.15f;
        r.tube({socket,socket+(shoulder-socket)*.54f,crook,upper,
                elbow+(upper-elbow)*.34f,elbow*.78f+(upper+lower)*.11f,lower,
                hand+(lower-hand)*.4f,hand,hand+(hand-lower)*.18f},
               11,11,bark,material,true,{1.62f,1.45f,1.26f,.96f,.83f,.81f,.72f,.60f,.62f,.04f});
        const P3 axis=(hand-elbow)*(1.f/20);
        for(int n=0;n<3;n++){
            P3 root=hand+P3{side*(n-1)*2.8f,0,0};
            r.tapered(root,root+axis*(9.f+n)+P3{side*(n-1)*3,2,0},2.7f,2.8f,bark,.26f,material);
        }
        // Moss follows the junction of trunk and bough.
        surface(r,crook+P3{side*1.1f,-1.7f,4.7f},{20,18,12},shade(leaf,.84f),16,flash);
        surface(r,crook*.58f+upper*.42f+P3{side*3,-1,3},{12,14,9},shade(leaf,.75f),16,flash);
        P3 bough{side*9,lean-3,95+z};
        P3 fork=bough+P3{side*8+m.gait.drift*.55f,-3,18};
        r.tapered(bough,fork,7,6,bark,.35f);
        r.spike(fork+P3{0,0,-7},fork+P3{side*7,0,6},4.3f,3.2f,bark);
    }
    surface(r,{0,lean*.37f,57+z},{31,26,46},bark,BarkMaterial,flash);
    P3 head{m.gait.twist*.48f+action.follow*.35f,lean+1,87+z+m.gait.rise};
    surface(r,head,{24.8f,23,27},bark,BarkMaterial,flash);
    for(float side:{-1.f,1.f}){
        P3 eye=head+P3{side*5.1f,10.8f,3};
        r.rounded(eye,{7.2f,2.9f,4.7f},dark);
        r.rounded(eye+P3{0,1.5f,0},{4.8f,1.4f,1.5f},ColorLerp(dark,Amber,glow));
        r.tapered(eye+P3{-side*2.4f,1.5f,1.6f},eye+P3{side*3.7f,-.9f,3.3f},1.5f,1.6f,shade(bark,.83f));
    }
    r.tube({head+P3{-5.7f,10.6f,-7.8f},head+P3{-.5f,11.5f,-8.9f},head+P3{5.7f,10.6f,-6.7f}},
           2,1.7f,dark);
    for(int i=0;i<7;i++){
        float wave=m.gait.drift+action.follow;
        float x=-21+i*7.f+wave*(.42f+i*.08f),f=-7+i%3*5.f+lean*.72f;
        float h=111+(i%2)*5.f+z+m.gait.rise*.9f+std::cos(i*2.f)*wave*.34f;
        surface(r,{x,f,h},{18+i%3*2.f,21+i%2*3.f,14+i%3*2.f},shade(leaf,.74f+i*.06f),16,flash);
        if(i%2==0)surface(r,{x-4,f-3,h+5},{12,15,9},shade(leaf,1.17f),16,flash);
    }
    for(int i=0;i<5;i++){
        float x=-8+i*4.f,f=8+i%2*1.5f;
        r.tube({{x,f,42+z},{x-2,f+3+lean*.28f,55+z},{x+1,f+lean*.38f,72+z}},
               .85f,.85f,shade(bark,.64f));
    }
    if(fall)r.setDeformation(nullptr,nullptr);
}
}
