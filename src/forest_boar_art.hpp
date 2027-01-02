#pragma once

namespace forest_boar_art {
inline constexpr Color Flank{115,86,65,255}, Shoulder{98,73,58,255}, Belly{119,93,73,255}, Bristle{61,49,41,255};
inline constexpr Color Muzzle{139,96,79,255}, Nose{146,99,89,255}, HoofColor{48,40,33,255}, Ivory{205,192,155,255};
inline constexpr int Bristles=creature_paint::BoarLeg;
inline Color finish(Color color,bool flash){return flash?Text:color;}

// Shared anchors for the continuous coat and the bristles along the spine.
inline constexpr std::array<forest_detail::pelts::Section,11> backProfile{{
    {-27.3f,-1,0,0},{-24,-.7f,8.1f,7.3f},{-18,-.9f,11.9f,10.5f},
    {-12,-.8f,13.4f,11.8f},{-5,-.4f,13.8f,12.7f},{1,1.3f,14.4f,14.4f},
    {7,3.2f,15.4f,15.5f},{12,3.6f,15.1f,15.0f},{17,2.4f,13,13.5f},
    {22,1.1f,9.9f,10.3f},{25,0,0,0}
}};

inline void guardHairs(Rig& rig,float cycle,float rush,bool flash){
    // Fine, swept-back strokes anchored in the painted pelt. Both endpoints
    // follow the actual back line, including the slope behind the shoulders.
    struct Hair { P3 root,tip,halfWidth; Vector2 uv,tipUV; float light; };
    static const auto brush=[]{
        constexpr int steps=forest_detail::pelts::FlankSteps;
        std::array<Hair,104> hairs{};
        const auto surface=[](float f,float side){
            size_t j=1;
            while(j+1<backProfile.size()&&backProfile[j].forward<f)++j;
            const auto& a=backProfile[j-1];const auto& b=backProfile[j];
            const float t=(f-a.forward)/(b.forward-a.forward);
            const auto point=[&](const auto& cut){
                // First arc of the pelt, between the spine and the next rib.
                const float arc=PI/steps;
                return P3{cut.width*std::sin(arc)*side,cut.forward,
                          cut.height+cut.depth*(1-(1-std::cos(arc))*std::abs(side))};
            };
            return point(a)*(1-t)+point(b)*t;
        };
        const auto uv=[](P3 p,float side){
            return Vector2{(p.f-backProfile.front().forward)/(backProfile.back().forward-backProfile.front().forward),
                           std::abs(side)/steps};
        };
        unsigned seed=4919;
        auto jitter=[&](){seed=1664525u*seed+1013904223u;return (seed>>16)/65536.f;};
        for(size_t i=0;i<hairs.size();i++){
            const float f=-20.f+40.f*(i+jitter())/hairs.size();
            const float spread=jitter()-.5f;
            const float side=spread+(jitter()-.5f)*.76f;
            const float endSide=side+.22f*(jitter()-.5f);
            const float crest=std::exp(-.009f*(f-7.f)*(f-7.f))*(1-std::abs(side));
            const float reach=1.35f+1.40f*jitter()+1.04f*crest;
            const float lift=(.63f+1.57f*crest)*(.66f+.48f*jitter());
            P3 root=surface(f,side),tip=surface(f-reach,endSide);
            root.z-=.32f;tip.z+=lift;
            const P3 width{spread*.52f,.31f+.16f*jitter(),0};
            hairs[i]={root,tip,width,uv(root,side),uv(tip,endSide),.90f+.30f*jitter()};
        }
        return hairs;
    }();
    const int material=flash?-1:creature_paint::BoarPelt;
    const Color base=finish(Flank,flash);
    const float drift=std::sin(cycle)*(.06f+.14f*rush);
    for(const auto& hair:brush){
        const P3 tip=hair.tip+P3{drift,0,0};
        // Flat, two-sided hair tips use the same pigment as their roots.
        for(float side:{-1.f,1.f}){
            const auto d=hair.halfWidth*side;
            rig.paintedCreatureQuad({hair.root-d,hair.root+d,tip+d*.24f,tip-d*.24f},
                {hair.uv,hair.uv,hair.tipUV,hair.tipUV},{.81f,.81f,hair.light,hair.light},
                material,base);
        }
    }
}

inline void trunk(Rig& rig,float cycle,float rush,float wag,float flick,bool flash){
    const Color flank=finish(Flank,flash),bristle=finish(Bristle,flash);
    forest_detail::pelts::draw(rig,backProfile,0,0,flash,creature_paint::BoarPelt,Flank);
    guardHairs(rig,cycle,rush,flash);
    rig.tapered({0,-26,1.7f},{wag,-29,2.8f+flick},2.9f,2.9f,flank,.72f);
    rig.tapered({wag,-29,2.8f+flick},{wag+.8f,-34,1.0f+flick},2.18f,2.23f,flank,.66f);
    rig.spike({wag+.8f,-33.2f,1.3f+flick},{wag+1.7f,-38,.2f+flick},3.5f,2.8f,bristle);

}

inline void head(Rig& rig,float earLag,bool flash,bool eyesClosed=false){
    const Color shoulder=finish(Shoulder,flash),bristle=finish(Bristle,flash);
    const Color muzzle=finish({97,70,53,255},flash),nose=finish(Nose,flash);
    const Color hoofColor=finish(HoofColor,flash), ivory=finish(Ivory,flash);
    const Color cheek=shade(shoulder,.98f), gum=shade(muzzle,.44f);
    forest_detail::surface(rig,{0,.6f,0.5f},{21,20.8f,19.8f},shoulder,creature_paint::BoarPelt,flash);
    forest_detail::surface(rig,{0,7.4f,-2.7f},{17,17.1f,12.4f},cheek,creature_paint::BoarPelt,flash);
    forest_detail::surface(rig,{0,13.7f,-5.f},{14.6f,13.7f,9.3f},muzzle,creature_paint::BoarPelt,flash);
    rig.rounded({0,12.65f,-8.3f},{13.6f,11,4.8f},shade(bristle,1.23f));
    rig.rounded({0,19.1f,-5.4f},{14.6f,4.3f,8.5f},nose);
    for(float side:{-1.f,1.f}){
        // Short bristles lie below the eyes, clear of tusk and snout.
        for(int i=0;i<26;++i){
            const float u=(i*23%29)/28.f,v=(i*17%27)/26.f;
            const P3 root{side*(9.8f-.8f*u-1.6f*v),7*u,-4.8f*v};
            const P3 end=root+P3{side*(1.7f+v),-2.4f-u,-1.15f-1.55f*v};
            const P3 width{0,0,side*(.49f+.42f*u)};
            rig.surfaceQuad(root,root+width,end+width*.12f,end,bristle,cheek,shade(cheek,1.44f),bristle);
        }
        const P3 eye{side*7.9f,6.0f,2.6f};
        if(eyesClosed){
            const P3 lid=eye+P3{side*1.45f,.42f,-.32f};
            rig.tapered(lid+P3{0,-1.8f,.4f},lid+P3{side*.3f,1.55f,-.28f},.80f,.79f,hoofColor,.76f);
        }else{
            rig.rounded(eye,{4.5f,4.2f,3.2f},bristle);
            const P3 iris=eye+P3{side*1.6f,.7f,-.13f};
            rig.rounded(iris,{1.1f,1.9f,1.55f},flash?Text:rgb(162,114,60));
            rig.rounded(iris+P3{side*.53f,.22f,-.2f},{.55f,.75f,.9f},hoofColor);
        }
        rig.tapered(eye+P3{side*.7f,-2.8f,1.6f},eye+P3{side*.3f,2.4f,.7f},1.8f,1.5f,shade(shoulder,.83f),.7f);

        const P3 ear{side*6.7f,-4.3f,5.5f}, point{side*9.9f,-5.55f+earLag,15.0f+earLag*.7f};
        rig.spike(ear,point,8.7f,5.0f,bristle);
        rig.spike(ear+P3{side*.48f,1.25f,.75f},point+P3{-side*.55f,1.1f,-2.8f},4.55f,2.5f,shade(nose,.86f));
        rig.rounded({side*3.4f,20.95f,-5.0f},{4.01f,1.3f,2.4f},gum);
        rig.tapered({side*4.9f,13.8f,-8.6f},{side*6.8f,8.6f,-7.4f},.88f,.82f,gum);

        const P3 root{side*5.6f,9.5f,-8.52f};
        const P3 curve{side*8.8f,12.25f,-7.0f}, bend{side*10.25f,14.72f,-4.12f};
        const P3 tip{side*10.6f,16.62f,.75f};
        rig.tapered(root,curve,4.1f,3.8f,shade(ivory,.85f),.83f);
        rig.tapered(curve,bend,3.4f,3.16f,ivory,.61f);
        rig.spike(bend,tip,2.4f,2.15f,shade(ivory,1.09f));
    }
}

struct Stance {
    forest_boar_motion::LegPose limbs;
    hero_motion::Transform body,head;
    float cycle,rush,wag,flick,earLag;
};
inline Stance stance(const AnimationState& state,float walk,float attack,float action){
    using namespace forest_boar_motion;
    // Standalone poses use the same contact and recovery ranges as normal melee.
    const float contact=meleeWindup(BoarType)/(meleeWindup(BoarType)+meleeRecovery(BoarType));
    const auto pose=phase(action>=0?action:attack<0?-attack*contact:attack>0?contact+(1-attack)*(1-contact):0);
    const auto key=sample(pose);
    const float rush=gallopBlend(pose);
    if(pose.action==Action::Windup)walk*=1-blend(pose.progress/.25f);
    if(pose.action==Action::Recovery)walk*=1-blend(pose.progress/.22f);
    const float cycle=state.phase*2*PI;
    const auto limbPose=legs(state,pose,walk,rush,key);
    const float spine=limbPose.pitch;
    const auto bodyRotation=hero_motion::axisAngle({1,0,0},spine);
    const hero_motion::Transform bodyMount{{0,key.lean,limbPose.center},bodyRotation};
    auto bridge=bodyMount.p+hero_motion::rotate(bodyRotation,{0,21.f+key.reach,4.6f});
    const hero_motion::Transform headMount{bridge,
        hero_motion::axisAngle({1,0,0},spine+key.headPitch+walk*std::sin(cycle-.6f)*1.4f)};
    const float wag=std::sin(state.idleTime*4.5f+cycle)*(.65f+walk*1.2f);
    const float earLag=std::sin(cycle-.9f)*(.31f+rush*.8f)-key.headPitch*.034f;
    return {limbPose,bodyMount,headMount,cycle,rush,wag,key.tail*.25f,earLag};
}

inline void draw(Rig& rig,const AnimationState& state,float walk,float attack,float action,bool flash){
    using namespace forest_boar_motion;
    const auto look=stance(state,walk,attack,action);
    const Color flank=finish(Flank,flash),bristle=finish(Bristle,flash),hoofColor=finish(HoofColor,flash);

    // Elbows fold behind the forelegs. Hind stifles fold forward while
    // the low hocks bear the weight through the short hind cannon bones.
    for(const auto& limb:look.limbs.legs){
        const bool front=limb.front;
        const auto point=[side=limb.side](Joint offset){return P3{side,offset.forward,offset.height};};
        const P3 hip=point(limb.hip), hinge=point(limb.knee), hock=point(limb.hock), foot=point(limb.foot);
        const float width=front?7.4f:9.65f;
        const auto upper=shade(flank,front?.92f:1.f);
        const auto shin=shade(bristle,1.3f);
        const auto lower=shade(bristle,1.15f);
        rig.tapered(hip,hinge,width,width*1.06f,upper,.66f,flash?-1:Bristles);
        rig.rounded(hinge,{width*.63f,width*.69f,width*.64f},upper,flash?-1:100+Bristles,false,-1,true);
        rig.tapered(hinge,hock,front?4.6f:5.25f,front?4.7f:5.2f,shin,.71f);
        rig.rounded(hock,{3.65f,4.05f,3.85f},shin);
        rig.tapered(hock,foot,3.65f,4.05f,lower,.97f);
        const hero_motion::Transform hoofMount{{foot.r,foot.f,foot.z},
            hero_motion::axisAngle({1,0,0},limb.rock)};
        rig.setAttachment(&hoofMount);
        rig.rounded({0,.45f,.6f},{4.8f,4.1f,3.3f},lower);
        for(float split:{-1.f,1.f}){
            const P3 toe{split*1.2f,1.18f,-.49f};
            rig.rounded(toe,{2.3f,5.55f,3.9f},hoofColor);
            rig.tapered(toe+P3{split*.60f,1,1.f},toe+P3{split*.60f,3.1f,.37f},.59f,.48f,shade(hoofColor,1.36f));
        }
        rig.setAttachment(nullptr);
    }

    rig.setAttachment(&look.body);
    trunk(rig,look.cycle,look.rush,look.wag,look.flick,flash);

    rig.setAttachment(&look.head);
    head(rig,look.earLag,flash);
    rig.setAttachment(nullptr);
}
}
