#pragma once
#include "generated/dawn_storm.hpp"
#include "ember_motion.hpp"

// Coordinates in the painted panorama. Both views use the same set of
// branches, flight paths and impact times, including after loading a save.
namespace ember::dawn_finale::storm {
using namespace dawn_storm;
using intro_art::glow;

struct Sky {
    Vector2 origin;
    float z;
    Vector2 map(Vector2 p)const{return origin+p*z;}
};
inline Vector2 side(Vector2 d){return {-d.y,d.x};}
inline Vector2 axis(float angle){return {std::cos(angle),std::sin(angle)};}
inline float noise(int n){return (Game::hash(n,7321)&65535)/65535.f;}
inline Vector2 contact(const Bolt& b){
    const auto& node=Nodes[Forks[b.fork].first];
    return {node.x,node.y};
}

// A continuous ribbon with a hot filament, a coloured edge and a feathered
// corona. Shared normals keep the joints closed even at very small scales.
struct Section {
    Vector2 p;
    float width,alpha,gold;
};
inline void ribbon(const Section* path,int count){
    if(count<2)return;
    struct Stop {Vector2 p;Color c;};
    Stop last[2][5]{};
    auto vertex=[](Stop v){
        rlColor4ub(v.c.r,v.c.g,v.c.b,v.c.a);rlTexCoord2f(0,0);rlVertex2f(v.p.x,v.p.y);
    };
    rlCheckRenderBatchLimit(48*(count-1));
    rlBegin(RL_TRIANGLES);
    for(int i=0;i<count;i++){
        const auto& s=path[i];
        const auto a=i?path[i-1].p:s.p,b=i+1<count?path[i+1].p:s.p;
        const auto normal=side(Vector2Normalize(Vector2Normalize(s.p-a)+Vector2Normalize(b-s.p)));
        const float r=s.width,g=s.gold;
        const float band[]={0,.23f*r,.88f*r,2.25f*r,7.8f*r};
        const Color heat=ColorLerp(rgb(255,13,35),rgb(255,184,46),g);
        const Color colors[]={Fade(ColorLerp(rgb(255,244,221),WHITE,g),s.alpha),
            Fade(ColorLerp(rgb(255,93,76),rgb(255,255,194),g),s.alpha),
            Fade(heat,s.alpha*.94f),Fade(heat,s.alpha*.33f),Fade(heat,0)};
        for(int j=0;j<2;j++){
            Stop prev{},old{};
            for(int k=0;k<5;k++){
                const Stop next{s.p+normal*(j?-band[k]:band[k]),colors[k]},back=last[j][k];
                if(i&&k){
                    vertex(old);vertex(j?next:back);vertex(j?back:next);
                    vertex(old);vertex(j?prev:next);vertex(j?next:prev);
                }
                old=back;prev=last[j][k]=next;
            }
        }
    }
    rlEnd();
}

inline void glint(Vector2 p,float r,float a){
    if(a<=0||r<=0)return;
    glow(p.x,p.y,2.7f*r,2.3f*r,Fade(rgb(255,145,35),.47f*a));
    glow(p.x,p.y,3.8f*r,.18f*r,Fade(rgb(255,236,136),.86f*a));
    for(int i=0;i<4;i++){
        const Vector2 v=axis(i*.5f*PI)*r;
        const Vector2 n=side(v)*.115f;
        poly({p-n,p+v*(i%2?.64f:1.55f),p+n},Fade(rgb(255,254,214),a));
    }
}

// The time coordinate is cumulative distance from the impact, shared at
// forks. The red filament turns white-gold and only then sheds its sparks.
inline void discharge(const Sky& sky,const Bolt& bolt,float now,float age,float opacity){
    const float z=sky.z;
    const auto center=sky.map(contact(bolt));
    const float phase=now*4.3f+bolt.fork;
    const float pulse=std::pow(.5f+.5f*std::sin(phase+.24f*std::sin(phase*3.1f)),7.f);
    const float red=opacity*(1-storyEase(age/.41f));
    glow(center.x,center.y,162*z,108*z,Fade(rgb(59,7,44),.46f*red));
    glow(center.x,center.y,112*z,93*z,Fade(rgb(233,21,40),(.2f+.17f*pulse)*red));
    for(int j=0;j<bolt.count;j++){
        const auto& branch=Forks[bolt.fork+j];
        const bool major=j<2;
        const float strength=major?.94f:.68f+.15f*std::sin(phase+j*3);
        constexpr int maxNodes=[](){
            int count=0;
            for(auto& branch:Forks)count=std::max(count,branch.count);
            return count;
        }();
        Section path[5*maxNodes]{};
        int n=0;
        for(int k=0;k<branch.count;k++){
            const int key=branch.first+k;
            const auto& a=Nodes[key];
            const bool end=k+1==branch.count;
            const auto& b=end?a:Nodes[key+1];
            const Vector2 p=sky.map({a.x,a.y}),span={(b.x-a.x)*z,(b.y-a.y)*z};
            const float touch=age-(3+a.arrival)/60.f;
            // A narrow pulse runs down the main channel. The shorter forks
            // keep their own intensity without displacing their anchors.
            const float distance=j==0?-a.arrival:a.arrival;
            const float charge=.5f+.5f*std::cos(phase*1.35f-distance*.12f);
            const float current=charge*charge*charge*charge*charge*charge;
            if(major&&touch<.24f){
                const float hue=storyEase((touch+.12f)/.17f);
                glow(p.x,p.y,34*z,28*z,Fade(ColorLerp(rgb(252,12,29),rgb(255,181,31),hue),
                    (.13f+pulse*.075f+current*.17f)*opacity*(1-storyEase(touch/.24f))));
                if(current>.05f&&touch<0)
                    glow(p.x,p.y,8*z,8*z,Fade(rgb(255,116,95),.54f*current*red));
            }
            // Fine leaders share the root and extinction time of their parent.
            if(major&&!end&&k>0&&touch<.12f){
                const float flicker=.5f+.5f*std::cos(phase*1.41f+key*2.7f);
                const auto tangent=Vector2Normalize(span);
                const auto across=side(tangent)*(key%2?1.f:-1.f);
                const float length=z*(14+25*noise(87+key));
                Section leader[8]{};
                for(int l=0;l<8;++l){
                    const float u=l/7.f,along=.67f*u+.16f*noise(33*key+l)*std::min(1.f,u*7);
                    const auto q=p+(across*along+tangent*(u*u-.21f*u))*length;
                    leader[l]={q,z*(1.15f-.97f*u),opacity*(.33f+.52f*flicker)*
                        (1-u*u)*(1-storyEase((touch+.04f)/.16f)),storyEase((touch+.04f)/.07f)};
                }
                ribbon(leader,8);
            }
            if(touch>0&&touch<.46f){
                const float u=touch/.46f;
                const float shine=opacity*(1-u)*storyEase(u*9);
                if(major||end)glint(p,z*(major?8:4),shine);
                // Gold sweeps down each fork. Fragments peel away from the
                // actual channel, so the sky clears outwards from the hit.
                for(int i=0;i<(major?4:1);++i){
                    const int seed=key*7+i;
                    const auto velocity=axis(6.28f*noise(seed))*(14+noise(seed+311)*39);
                    const auto spark=p+(velocity*(u*(1.6f-.6f*u))+Vector2{0,32*u*u})*z;
                    const auto tail=Vector2Normalize(velocity+Vector2{0,64*u})*(z*(1-u));
                    const auto c=ColorLerp(rgb(255,233,143),rgb(255,72,30),noise(seed+81)*u);
                    DrawLineEx(spark-tail*(2+5*noise(seed+11)),spark,z*(major?1.9f:1.3f),Fade(c,shine));
                }
            }
            // Secondary kinks are fixed in the sky. Only the current moves.
            for(int h=0;h<(end?1:5);h++){
                const float f=h/5.f;
                const float t=touch-(b.arrival-a.arrival)*f/60.f;
                const float fire=storyEase((t+.058f)/.095f);
                const float fade=1-storyEase((t-.05f)/.23f);
                const float flash=fire*(1-storyEase(t/.15f));
                const float jitter=noise(key*13+h);
                const float r=(a.r+(b.r-a.r)*f)*(.68f+.33f*jitter+.14f*pulse+.33f*current+.76f*flash);
                const auto pos=p+span*f+side(span)*(h?(jitter-.5f)*.24f:0.f);
                path[n++]={pos,z*r,opacity*fade*std::min(1.f,strength+.13f*charge+.35f*fire),fire};
            }
        }
        ribbon(path,n);
    }
}

inline Vector2 flightPoint(const Bolt& b,float frame){
    frame=std::clamp(frame,0.f,float(b.frames));
    const int f=std::min(int(frame),b.frames-1);
    return Vector2Lerp(Flight[b.flight+f],Flight[b.flight+f+1],frame-f);
}

inline void flight(const Sky& sky,const Bolt& b,float age,float opacity){
    const float frame=b.frames+age*60;
    if(frame<=0||age>=.41f)return;
    const float z=sky.z;
    const float strength=opacity*storyEase(frame/11.f);
    // Sample the already travelled path, not a straight line to the target.
    // Its tail keeps catching up after the leading facet makes contact.
    constexpr int count=25;
    Section trail[count+1]{};
    const float head=std::min(frame,float(b.frames)),tail=std::max(0.f,frame-count);
    const Vector2 p=sky.map(flightPoint(b,head));
    for(int k=0;k<=count;k++){
        const float f=tail+(head-tail)*k/count;
        const auto q=sky.map(flightPoint(b,f));
        const float u=1-(frame-f)/count;
        const float taper=storyEase(Vector2Distance(p,q)/(z*32));
        const float light=strength*u*u*taper;
        trail[k]={q,z*(.3f+3.8f*u)*taper,light,1};
        if(k%3==1)glow(q.x,q.y,z*24,z*24,Fade(rgb(255,144,31),.29f*light));
    }
    ribbon(trail,count+1);
    // Two reflected threads wrap around the curved wake, meeting at the tip.
    for(float sign:{-1.f,1.f}){
        Section thread[count+1]{};
        for(int i=0;i<=count;i++){
            const Vector2 tangent=trail[std::min(count,i+1)].p-trail[std::max(0,i-1)].p;
            const float u=float(i)/count;
            const float offset=std::sin(u*PI)*std::sin(u*7.f-frame*.14f)*sign*z*10;
            thread[i]={trail[i].p+side(Vector2Normalize(tangent))*offset,
                       z*(.45f+.75f*u),strength*std::sin(u*PI)*.74f*(1-storyEase(age/.33f)),1};
        }
        ribbon(thread,count+1);
    }
    for(int i=0;i<32;i++){
        const float f=(i+.5f)*b.frames/32;
        const float u=(frame-f)/29;
        if(u<=0||u>=1)continue;
        const float a=std::sin(u*PI)*strength;
        const auto dust=sky.map(flightPoint(b,f)+axis(6.28f*noise(i+57))*(u*(9+25*noise(i+42))));
        if(i%6==0)glint(dust,4.6f*z,a);
        else DrawCircleV(dust,(.6f+noise(i)*1.3f)*z,Fade(rgb(255,231,141),a));
    }
    if(age>=.055f)return;
    const auto dir=Vector2Normalize(flightPoint(b,head+1)-flightPoint(b,head-1));
    const float size=z*storyEase(frame/13)*(1-storyEase(age/.055f));
    const Vector2 h=dir*size,v=side(h)*9;
    const auto mid=p-h*23,back=p-h*46;
    glow(mid.x,mid.y,z*49,z*45,Fade(rgb(255,166,35),.72f*strength));
    // The top point of the cut glass, rather than its centre, hits the fork.
    if(jewel.id){
        const float angle=std::atan2(dir.y,dir.x)*RAD2DEG+90;
        const Rectangle face{.10f*jewel.width,.015f*jewel.height,.80f*jewel.width,.96f*jewel.height};
        DrawTexturePro(jewel,face,{p.x,p.y,20*size,46*size},
                       {10*size,0},angle,Fade(WHITE,strength));
    }else poly({p,mid+v,back,mid-v},Fade(rgb(255,188,42),strength));
    poly({p,mid+v*.37f,back,mid-v*.25f},Fade(rgb(255,253,190),.85f*strength));
    glint(mid,8*size,strength);
}

inline void impact(const Sky& sky,const Bolt& bolt,float age,float opacity){
    if(age<=0||age>=.88f)return;
    const auto p=sky.map(contact(bolt));
    const float z=sky.z;
    const float flash=opacity*storyEase(age/.045f)*(1-storyEase((age-.05f)/.38f));
    glow(p.x,p.y,z*124,z*93,Fade(rgb(255,167,47),.61f*flash));
    glow(p.x,p.y,z*45,z*39,Fade(rgb(255,247,168),flash));
    const auto wave=ember_curves::at(age/.68f);
    glint(p,z*(19+28*wave.radius),flash);
    if(wave.burst>0){
        glow(p.x,p.y,z*(40+132*wave.radius),z*6,Fade(rgb(255,210,90),wave.burst*opacity*.85f));
        for(int j=0;j<7;j++){
            Section arc[10]{};
            const float a=j*(2*PI/7)+.21f*noise(j+bolt.fork);
            for(int i=0;i<10;i++){
                const float u=i/9.f;
                const auto d=axis(a+u*(.38f+.51f*noise(j+55)));
                const float r=z*wave.radius*(92+13*noise(j+17)+3*std::cos(a*5+u*5));
                arc[i]={p+Vector2{d.x,.84f*d.y}*r,z*(1.2f+.62f*noise(11*j+i)),
                        std::sin(u*PI)*.66f*wave.burst*opacity,1};
            }
            ribbon(arc,10);
        }
    }
    for(int i=0;i<30;i++){
        const float u=age/(.38f+.5f*noise(i+47));
        if(u>=1)continue;
        const auto d=axis(2.4f*i+bolt.fork+.23f*noise(i+1));
        const float radius=(42+noise(i+19)*85)*(1-(1-u)*(1-u));
        const auto q=p+(d*radius+Vector2{0,55*u*u})*z;
        const float a=opacity*storyEase(u*10)*(1-storyEase((u-.15f)/.85f));
        const auto color=ColorLerp(rgb(255,71,40),rgb(255,236,133),storyEase(u*3+i%2));
        const float r=(1-u)*z*(i%3?1.5f:3.1f)*(.77f+.46f*wave.sparks);
        const auto v=side(d)*r,h=d*(r*(2.5f+4*noise(i)));
        poly({q+h*.46f,q+v,q-h,q-v},Fade(color,a));
        if(i%3==0)glint(q,2.4f*r,a);
    }
}
}
