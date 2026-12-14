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
    // A sparse second row of tapered locks interrupts the smooth contour.
    // Every root is inside a moving section. The tips trail towards the rump.
    for(size_t j=2;j+1<N;j++)for(int s:{-1,1})for(int k=1;k<=5;k++){
        const int e=(Count+s*k)%Count;
        const float variation=((j*7+k*5+(s>0?3:0))%11)*.1f;
        const P3 n=ring[e];
        const P3 root=at(j,e)*(.70f+.26f*variation)+at(j-1,e)*(.30f-.26f*variation);
        const P3 tip=root+n*(.67f+.52f*variation)+P3{0,-(boar?2.45f:3.72f)-1.45f*variation,-(.19f+.32f*k)};
        const Color col=flash?Text:shade(base,light(n)*(.81f+.45f*variation));
        rig.spike(root-n*.83f,tip,boar?.71f:1.04f,boar?.56f:.69f,col);
    }
}
}
