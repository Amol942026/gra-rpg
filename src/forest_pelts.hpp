#pragma once
// Shared by the walking, attacking and fallen silhouettes. The coat is
// continuous along each flank, with the two sides meeting at the spine.
namespace pelts {
inline constexpr int FlankSteps=10;
struct Section {float forward,height,width,depth;};
template<size_t N>
inline void draw(Rig& rig,const std::array<Section,N>& profile,float sway,float shift,bool flash,int material,Color base){
    rig.setEdgeCoverage();
    constexpr int Half=FlankSteps,Count=2*Half;
    static const auto ring=[]{
        std::array<P3,Count> circle{};
        for(int i=0;i<Count;i++){
            const float a=i*2*PI/Count;
            circle[i]={std::sin(a),0,std::cos(a)};
        }
        return circle;
    }();
    const float span=profile.back().forward-profile.front().forward;
    const auto at=[&](size_t row,int edge){
        auto n=ring[edge];const auto& cut=profile[row];
        return P3{n.r*cut.width+sway,cut.forward+shift,cut.height+n.z*cut.depth};
    };
    const bool boar=material==creature_paint::BoarPelt;
    const auto light=[&](P3 n){
        // Leave the dorsal strip darker than the sides and throat.
        return rig.surfaceLight(n)*(1.f-(boar?.27f:.23f)*std::max(n.z,0.f)+.12f*std::max(-n.z,0.f));
    };
    std::array<float,Count> lit{};
    for(int e=0;e<Count;e++)lit[e]=light(ring[e]);
    for(size_t row=1;row<N;row++){
        const float u0=(profile[row-1].forward-profile.front().forward)/span;
        const float u1=(profile[row].forward-profile.front().forward)/span;
        for(int e=0;e<Count;e++){
            const int next=(e+1)%Count;
            const float v0=std::min(e,Count-e)/float(Half);
            const float v1=std::min(next,Count-next)/float(Half);
            rig.paintedCreatureQuad({at(row-1,e),at(row-1,next),at(row,next),at(row,e)},
                {{{u0,v0},{u0,v1},{u1,v1},{u1,v0}}},{lit[e],lit[next],lit[next],lit[e]},
                flash?-1:material,flash?Text:base);
        }
    }
    // Two depths of guard hairs above a darker undercoat. Roots live in
    // flank coordinates, so the parting, colour and silhouette turn together.
    // Precompute the comb once per species, including the individual bends.
    struct Lock {int index;float t,length,droop,height,width,shade,bend; P3 normal,across;};
    static const auto brush=[boar]{
        std::array<Lock,564> result{};
        unsigned state=boar?21871u:33703u;
        auto jitter=[&](){state=1664525u*state+1013904223u;return (state>>8)/16777216.f;};
        for(size_t i=0;i<result.size();++i){
            const float side=i%2?1.f:-1.f;
            const float arc=jitter()*2.54f;
            const float fore=.87f+jitter()*(N-2.71f);
            // Shoulder ruff, softer belly and the coarse ridge of the boar.
            const float u=fore/(N-1);
            const float ruff=std::exp(-45.f*(u-.73f)*(u-.73f));
            const float ridge=std::max(0.f,1.f-arc);
            const float coarse=i%5==0?1.f:0.f;
            const float width=.14f+jitter()*.20f+.15f*coarse;
            const float length=(boar?2.75f+ridge*1.05f:3.85f+ruff*1.36f)*(.64f+.66f*jitter()+.3f*coarse);
            const float lift=(boar?1.34f+ridge*.34f:1.75f+ruff*.53f)*(.63f+.59f*jitter()+.35f*coarse);
            const float drape=((boar?.17f:.32f)+.27f*ruff+.14f*std::cos(u*19+arc*2.7f)+.36f*jitter())*std::sin(arc);
            const P3 n={side*std::sin(arc),0,std::cos(arc)};
            const P3 tangent={side*n.z,0,-std::sin(arc)};
            result[i]={int(fore),fore-int(fore),length,drape*length,lift,width,
                       (.65f+jitter()*.66f)*(1-.18f*ridge+.09f*arc),jitter()-.5f,n,tangent};
        }
        return result;
    }();
    for(const auto& hair:brush){
        const int row=hair.index;
        const auto n=hair.normal;
        const auto& a=profile[row];const auto& b=profile[row+1];
        const auto surface=[&](Section c){return P3{n.r*c.width+sway,c.forward+shift,c.height+n.z*c.depth};};
        const P3 root=surface(a)*(1-hair.t)+surface(b)*hair.t-n*.19f;
        const P3 tip=root+n*hair.height+hair.across*hair.droop+P3{0,-hair.length,0};
        const P3 side=hair.across*(n.r>0?hair.width:-hair.width);
        const P3 fold=(root+tip)*.5f+n*(hair.height*.23f)+hair.across*(hair.bend*.38f);
        const float tone=light(n)*hair.shade;
        // A narrow bright ridge and an occluded underside, sharing a
        // tapered tip. The asymmetric ends break up the outer contour.
        const auto dye=[&](float value){return flash?Text:shade(base,tone*value);};
        const auto dark=dye(boar?.38f:.44f),mid=dye(.88f);
        const auto rim=dye(boar?1.71f:1.56f),end=dye(boar?1.33f:1.29f);
        rig.surfaceQuad(root-side,fold-side,tip,fold,mid,dark,mid,dark);
        rig.surfaceQuad(root,fold,tip,fold+side,mid,rim,end,mid);
        if(hair.width>.316f){
            // Fine hair splits off from the sunlit edge of the lock.
            const auto start=root+side*.37f;
            const auto fine=tip+side*(1.9f+hair.bend)-P3{0,.6f+.8f*hair.bend,.27f};
            rig.surfaceQuad(start,start+side*.52f,fine+side*.07f,fine,dark,mid,rim,end);
        }
    }
}
}
