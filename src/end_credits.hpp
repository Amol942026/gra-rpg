#pragma once
#include "generated/credits_motion.hpp"

namespace end_credits {
using namespace dawn_finale;

struct Card {const char *role,*name,*line,*detail;};
inline constexpr Card cards[]={
    {"","Emberfall","Echa zapomnianych ruin",""},
    {"AUTOR GRY","Amadeusz","Przy realizacji pomagał Codex",""},
    {"GRAFIKA I ANIMACJA","Blender   ·   Krita","Synfig Studio   ·   Laigter","ComfyUI   ·   GPT Image"},
    {"UTWÓR KOŃCOWY","„Droga do domu”","Muzyka i efekty dźwiękowe","LMMS   ·   Csound   ·   Audacity"},
    {"SILNIK GRY","raylib","Ramon Santamaria i współtwórcy",""},
    {"KROJE PISMA","Cinzel   ·   Lato   ·   Manrope","Natanael Gama   ·   Łukasz Dziedzic","Mikhail Sharanda i współtwórcy"},
    {"","Dziękujemy za grę","Do zobaczenia, Wędrowcze.",""}
};
static_assert(std::size(cards)==CreditCards);
static_assert(std::size(credits_motion::Keys)==2*CreditsTime+1);
inline Rectangle skipButton(){return {1150,804,231,46};}
inline credits_motion::Pose sample(float t){
    const float frame=std::clamp(t,0.f,CreditsTime)*2;
    const int i=std::min(int(frame),int(std::size(credits_motion::Keys))-2);
    auto a=credits_motion::Keys[i],b=credits_motion::Keys[i+1];
    auto mix=[&](float x,float y){return Lerp(x,y,frame-i);};
    return {mix(a.x,b.x),mix(a.y,b.y),mix(a.height,b.height),mix(a.lift,b.lift),mix(a.angle,b.angle)};
}

inline void landscape(float t,const credits_motion::Pose& pose){
    const auto bg=panelBackdrop();
    const float z=std::max(bg.height/pose.height,bg.width/1817);
    const float w=bg.width/z,h=bg.height/z;
    const float x=std::clamp(pose.x-w/2,0.f,std::max(0.f,1817-w));
    const float y=std::clamp(pose.y-h/2,0.f,std::max(0.f,866-h));
    const auto project=[&](float u,float v){return Vector2{bg.x+(u-x)*z,bg.y+(v-y)*z};};
    if(land.id){
        DrawTexturePro(land,{x,y,w,h},bg,{},0,rgb(238,231,235));
        villageLights(project,z,t,1,true);
        const auto sun=project(863,323);
        glow(sun.x,sun.y,z*263,z*132,rgb(255,168,69,67));
        glow(sun.x,sun.y,z*118,z*37,rgb(255,232,153,148));
    }
    const int left=int(std::floor(bg.x)),top=int(std::floor(bg.y));
    const auto ink=rgb(6,12,24);
    DrawRectangleGradientV(left,top,int(bg.width)+2,305,Fade(ink,.52f),Fade(ink,0));
    DrawRectangleGradientV(left,569,int(bg.width)+2,332-top,Fade(ink,0),Fade(ink,.84f));
    DrawRectangleGradientH(387,top,632,int(bg.height)+2,Fade(ink,0),Fade(ink,.93f));
    rect(1019,top,bg.x+bg.width-1018,bg.height+2,Fade(ink,.93f));
    for(int i=0;i<62;i++){
        float u=std::fmod(storm::noise(i)+t*(.018f+.02f*storm::noise(i+136)),1.f);
        const float px=bg.x+bg.width*storm::noise(i+78)+std::sin(t*.42f+i)*19;
        const float py=790-u*656;
        const float a=std::sin(u*PI)*(.34f+.23f*std::sin(i+t*2));
        if(i%4==0)glow(px,py,8,8,Fade(Gold,.32f*a));
        DrawCircleV({px,py},i%4?.84f:1.55f,Fade(rgb(255,223,150),a));
    }
}

inline void gem(Vector2 p,float h,float a){
    if(jewel.id)DrawTexturePro(jewel,{0,0,float(jewel.width),float(jewel.height)},
        {p.x,p.y,h*2/3,h},{h/3,h/2},0,Fade(WHITE,a));
    else diamond(p.x,p.y,.24f*h,h*.49f,Fade(Gold,a));
}
inline void medallion(const credits_motion::Pose& pose,float t){
    constexpr float x=1050,y=273;
    const float breath=.5f+.5f*std::cos(t*PI/1.5f);
    glow(x,y,230,221,Fade(rgb(162,96,44),.13f+.05f*breath));
    fineDetail({793,128},{1307,401},[&]{
        for(int i=0;i<60;i++){
            const float a=PI*i/30;
            const float r=92+(i%15==0?18:i%5==0?9:2);
            line(x+90*std::cos(a),y+90*std::sin(a),x+r*std::cos(a),y+r*std::sin(a),
                 Fade(Gold,i%5?.4f:.88f),i%5?1.f:1.6f);
        }
        for(float r:{62.f,74.f,86.f})intro_art::arc(x,y,r,r,0,2*PI,Fade(Gold,r==86?.69f:.29f),1);
        for(int i=0;i<5;i++){
            const float angle=-PI*.5f+i*2*PI/5-pose.angle;
            const Vector2 p{x+74*std::cos(angle),y+74*std::sin(angle)};
            const Vector2 h=storm::axis(angle)*10,v=storm::side(h)*4;
            glow(p.x,p.y,18,18,Fade(Gold,.42f));
            poly({p-h,p-v,p+h,p+v},rgb(255,222,141));
        }
        const Vector2 stone{x,y-pose.lift};
        glow(x,stone.y,72,82,Fade(rgb(255,139,22),.28f+.17f*breath));
        gem(stone,107,1);
        gleam(stone,10+6*breath,1);
    });
}

inline void draw(){
    const bool own=!native_world::drawingWorld;
    if(own)native_world::beginOpaqueFrame();
    const float t=towerStory.age;
    const auto pose=sample(t);
    landscape(t,pose);
    medallion(pose,t);
    const int index=std::min(int(t/CardTime),CreditCards-1);
    const float elapsed=t-index*CardTime;
    const float a=storyEase(elapsed/.77f)*(1-storyEase((elapsed-5.22f)/.78f));
    const auto& card=cards[index];
    constexpr float x=1050;
    const auto text=[&](const char* s,float y,float size,Color c,bool title=false){
        if(!*s)return;
        center(s,x,y+2,size,Fade(BLACK,.46f*a),title);
        center(s,x,y,size,Fade(c,a),title);
    };
    text(card.role,421,19,Gold);
    text(card.name,index?469:437,index?39:76,rgb(255,241,207),true);
    for(int sign:{-1,1})line(x+sign*17,544,x+sign*163,544,Fade(Gold,.58f*a));
    diamond(x,544,5,7,Fade(Gold,a));
    text(addressedTo(card.line,game.heroName).c_str(),573,24,Text);
    text(card.detail,614,20,rgb(191,205,202));
    const auto button=skipButton();
    const bool hot=inside(button);
    if(hot)DrawRectangleRounded(button,.22f,6,rgb(232,193,111,24));
    center("Pomiń napisy  ·  SPACJA",button.x+button.width*.5f,button.y+12,17,hot?Gold:Muted);
    if(towerStory.fade()>0)shadeScreen(Fade(BLACK,towerStory.fade()));
    if(own)native_world::finishOpaqueBackground();
}
}
