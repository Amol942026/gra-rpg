#pragma once
#include "generated/dawn_finale_motion.hpp"
#include "dawn_paint.hpp"
#include "dawn_sky.hpp"

// Drawn on the same panel camera as the prologue. Shot and motion are
// derived from the saved TowerSequence, including when a line is advanced.
namespace ember::dawn_finale {
using intro_art::glow;

inline float progress(size_t beat,float duration,float delay=0){
    if(towerStory.line!=beat)return towerStory.line>beat?1.f:0.f;
    return storyEase((towerStory.age-delay)/duration);
}
inline float forgeTime(){
    if(towerStory.line==Join)return towerStory.age;
    return towerStory.line<Join?0.f:10.f;
}

// Keep the lamps, the inlaid floor and the view through the arch on the
// same painting coordinates, including when the game exposes more width.
struct Stage {
    float width=std::min(1600.f,float(viewWidth()));
    float scale=width/1839.f;
    float left=720-width*.5f;
    // At 16:9 show the extra height of the wider painting above the stage,
    // so the lower gold inlay stays clear of the dialogue.
    float top=46*(1600-width)/160;
    Vector2 at(float x,float y)const{return {left+scale*x,top+scale*y};}
};

inline void gleam(Vector2 p,float r,float a){
    if(a<=0)return;
    glow(p.x,p.y,r*1.65f,r*1.55f,Fade(rgb(250,158,39),.28f*a));
    const Color c=Fade(rgb(255,244,184),a);
    for(int i=0;i<4;i++){
        const float angle=PI*.5f*i;
        const Vector2 dir{std::cos(angle),std::sin(angle)};
        const float h=.13f*r,len=i%2?r:r*.73f;
        poly({{p.x-dir.y*h,p.y+dir.x*h},{p.x+dir.x*len,p.y+dir.y*len},
              {p.x+dir.y*h,p.y-dir.x*h}},c);
    }
}

// Rasterize fine lines on the same subpixel grid as the character artwork.
// The helper reuses the game's scratch texture and honours the graphics preset.
template<class Paint>
inline void fineDetail(Vector2 low,Vector2 high,Paint paint){
    if(!actor_art::drawWithEdgeCoverage(BLANK,low,high,paint))paint();
}

// Sample the five independent rigid placements from Blender. The cut faces
// never scale. Their final vertices meet to form a single faceted crystal.
inline dawn_motion::Pose placement(int index,float t){
    using namespace dawn_motion;
    if(t<=0)return Keys[0].piece[index];
    if(t>=Keys[std::size(Keys)-1].time)return Keys[std::size(Keys)-1].piece[index];
    const auto* key=std::upper_bound(std::begin(Keys),std::end(Keys),t,
        [](float age,const Key& k){return age<k.time;});
    const auto& a=key[-1].piece[index];
    const auto& b=key->piece[index];
    const float u=(t-key[-1].time)/(key->time-key[-1].time);
    return {a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u,a.angle+(b.angle-a.angle)*u};
}
inline Vector2 heartCenter(float t){
    return {720,333+3*std::sin(1.7f*t)-14*progress(Join,.30f,Contact-.18f)};
}
inline Vector2 fragmentCenter(const dawn_motion::Pose& pose,Vector2 origin,float clock,float drift){
    return {origin.x+pose.x,origin.y+pose.y+drift*4.f*std::sin(clock*1.6f)};
}
inline void shard(int index,Vector2 origin,float t,float drift,float light){
    const auto pose=placement(index,t);
    const float clock=towerStory.time+index*2.39f;
    const float angle=pose.angle+drift*.08f*std::sin(clock);
    const Vector2 center=fragmentCenter(pose,origin,clock,drift);
    Vector2 tips[4];
    for(int i=0;i<4;i++){
        auto p=dawn_motion::Glass[index][i];
        tips[i]={center.x+p.x*std::cos(angle)-p.y*std::sin(angle),
                 center.y+p.x*std::sin(angle)+p.y*std::cos(angle)};
    }
    glow(center.x,center.y,49,46,Fade(rgb(255,154,40),.28f+.24f*light));
    // UVs share the same eight cut points as the Blender plates. At contact
    // the rays inside the amber meet without a sprite swap or a double edge.
    constexpr Vector2 n{512,416},e{713,725},s{512,978},w{309,725};
    constexpr Vector2 top{512,29},right{907,725},bottom{512,1480},left{116,725};
    constexpr Vector2 uv[5][4]={{n,e,s,w},{top,right,e,n},{right,bottom,s,e},
                                {bottom,left,w,s},{left,top,n,w}};
    if(jewel.id){
        rlCheckRenderBatchLimit(4);
        rlSetTexture(jewel.id);
        rlBegin(RL_QUADS);
        rlColor4ub(255,255,255,255);
        for(int i=3;i>=0;--i){
            rlTexCoord2f(uv[index][i].x/1024,uv[index][i].y/1536);
            rlVertex2f(tips[i].x,tips[i].y);
        }
        rlEnd();
        rlSetTexture(0);
    }else poly({tips[0],tips[1],tips[2],tips[3]},Gold);
    for(int i=0;i<4;i++){
        const auto a=tips[i],b=tips[(i+1)%4];
        const float rim=1-progress(Join,.27f,Contact-.16f);
        DrawLineEx(a,b,1.25f,Fade(rgb(255,235,156),.73f*rim+.13f));
        const float glint=std::max(0.f,std::cos(2*clock+i*1.65f));
        poly({a,b,center},Fade(rgb(255,248,190),.23f*light+.16f*glint*glint*glint));
    }
    const float flicker=std::pow(std::max(0.f,std::cos(2.f*towerStory.time+index)),8.f);
    gleam(tips[0],3.f+8.f*flicker,.65f+.35f*flicker);
}
inline void heart(float t){
    const float age=forgeTime(),sealed=progress(Join,.30f,Contact-.18f);
    const float drift=1-progress(Join,.9f);
    const float pulse=std::max(0.f,1.f-std::abs(age-Contact)/.63f);
    const float glowBeat=.5f+.5f*std::sin(3.2f*t);
    const Vector2 origin=heartCenter(t);
    const Stage stage;
    const Vector2 pool=stage.at(919,602);
    glow(pool.x,pool.y,184,54,Fade(rgb(238,154,54),.12f+.24f*sealed+.26f*pulse));
    glow(pool.x,pool.y,58,14,Fade(rgb(255,213,122),.10f+.25f*sealed+.18f*pulse));
    glow(pool.x,pool.y,18,45,Fade(rgb(255,178,61),.16f*sealed+.17f*pulse));
    for(int i=0;i<5;i++){
        const float a=i*2*PI/5-PI*.5f;
        const auto p=placement(i,age);
        const float x=pool.x+156*stage.scale*std::cos(a),y=pool.y+48*stage.scale*std::sin(a);
        diamond(x,y,10,4,Fade(Gold,.71f));
        diamond(x,y,6,2,rgb(255,245,190));
        glow(x,y,31,11,Fade(rgb(255,185,69),.38f+.25f*pulse));
        if(sealed<1){
            const Vector2 b{x,y-68},c{origin.x+p.x,origin.y+p.y+65},d{origin.x+p.x,origin.y+p.y};
            intro_art::stroke({x,y},b,c,d,4.f,Fade(rgb(255,165,65),.115f*(1-sealed)));
            intro_art::stroke({x,y},b,c,d,1.1f,Fade(rgb(255,218,122),.62f*(1-sealed)));
        }
    }
    const float x=origin.x,y=origin.y;
    glow(x,y,147,160,Fade(rgb(41,21,48),.42f+.18f*sealed));
    glow(x,y,103,127,Fade(rgb(243,138,39),.12f+.22f*sealed+.22f*pulse));
    for(int ring=0;ring<2;ring++){
        const float radius=ring?84:74;
        const float start=t*(ring?.12f:-.15f);
        for(int i=0;i<5;i++){
            float a=start+i*2*PI/5;
            intro_art::arc(x,y,radius,radius,a+.05f,a+2*PI/5-.05f,
                Fade(Gold,(ring?.47f:.75f)*sealed),ring?1.f:1.75f);
            if(sealed>0)gleam({x+radius*std::cos(a),y+radius*std::sin(a)},ring?5:8,sealed);
        }
    }
    for(int i=0;i<40;i++){
        const float a=2*PI*i/40+.12f*t;
        const float ray=86+(i%5==0?31:i%2?7:13)*(1+pulse);
        line(x+86*std::cos(a),y+86*std::sin(a),x+ray*std::cos(a),y+ray*std::sin(a),
            Fade(Gold,(i%5==0?.9f:.46f)*sealed),i%5?1.f:2.f);
    }
    for(int i=4;i>=0;i--)shard(i,origin,age,drift,pulse+.19f*glowBeat*sealed);
    if(sealed>0){
        glow(x,y,40,55,Fade(rgb(255,223,108),(.14f+.18f*glowBeat)*sealed));
        gleam({x,y},10+5*glowBeat,sealed);
    }
    if(pulse>0){
        glow(x,y,223,19,Fade(rgb(255,231,141),pulse*.82f));
        glow(x,y,85,112,Fade(rgb(255,250,195),pulse));
        const float r=90+230*progress(Join,.7f,Contact);
        DrawRing(origin,r-2,r,0,360,112,Fade(rgb(255,234,159),.42f*pulse*sealed));
    }
    for(int i=0;i<54;i++){
        float u=std::fmod(t*(.14f+i%4*.037f)+i*.618034f,1.f);
        const float a=i*2.4f+3*u,spread=(55+2*(i%33))*(1+.33f*pulse);
        DrawCircleV({x+spread*std::sin(a),pool.y-(pool.y-183)*u},i%3?.95f:1.9f,
            Fade(rgb(255,223,129),std::sin(PI*u)*(.4f+.45f*sealed)));
    }
}

inline float chamberZoom(float t){
    return 1+.09f*storyEase(t/14.f)-.065f*progress(Return,.95f);
}

// The dissolve changes the projection of the painting. Move the lightning
// through that change once, instead of cross-fading two sets of bright lines.
inline void skyEffect(storm::Sky sky,bool wide,float t,float cut){
    if(towerStory.line>Window)return;
    const float age=towerStory.line==Window?towerStory.age:0.f;
    if(!wide&&age>0)return;
    if(wide&&cut<1){
        const Stage stage;
        const float zoom=chamberZoom(t);
        const Vector2 pivot{720,139};
        const Vector2 corner=pivot+(stage.at(240,58)-pivot)*zoom;
        sky.origin=Vector2Lerp(corner,sky.origin,cut);
        sky.z=Lerp(1359*stage.scale*zoom/1817,sky.z,cut);
    }
    const float power=wide?.78f+.22f*cut:.78f;
    for(int i=0;i<3;i++){
        const auto& bolt=dawn_storm::Bolts[i];
        const float hit=age-(SealStart+i*SealStep);
        if(hit>=SealDuration)continue;
        // Include the path from the Heart in the same antialiasing pass.
        // Keep its sampling grid stable for the entire shot.
        const float x=storm::contact(bolt).x;
        const float left=wide?std::min(x-201,810.f):x-201;
        const float right=wide?std::max(x+201,1006.f):x+201;
        fineDetail(sky.map({left,0}),sky.map({right,wide?540.f:379.f}),[&]{
            storm::discharge(sky,bolt,t,hit,power);
            storm::flight(sky,bolt,hit,power);
            storm::impact(sky,bolt,hit,power);
        });
    }
}

template<class Project>
inline void villageLights(const Project& point,float z,float t,float opacity,bool allLit){
    // Inside edges of the painted window frames, in the full 1817 x 866
    // illustration. Keep the dark wooden mullions between panes.
    struct WindowLight {float x,y,w,h;int order;};
    constexpr WindowLight panes[]={
        {320,480,5,7,0},{565,432,5,8,1},{492,470,4,6,2},
        {698,529,6,8,3},{598,558,8,9,4},{732,568,9,10,5},
        {824,613,6,8,6},{733,589,6,8,7},{440,608,15,23,8},
        {398,607,17,23,9},{417,549,16,15,10}
    };
    for(const auto& l:panes){
        const auto p=point(l.x,l.y);
        const float lit=(allLit?1:progress(Village,.62f,.37f+.21f*l.order))*opacity;
        if(lit<=0)continue;
        const float w=l.w*z,h=l.h*z;
        const float light=(.95f+.04f*std::sin(t*4+l.x))*lit;
        glow(p.x,p.y,2.5f*w,1.75f*h,Fade(rgb(255,128,20),.46f*light));
        glow(p.x,p.y,1.1f*w,1.1f*h,Fade(rgb(255,192,67),.65f*light));
        const int rows=h>15?3:2;
        for(int j=0;j<rows;j++)for(int k=0;k<2;k++){
            const float gap=std::min(w*.12f,1.55f);
            rect(p.x+(k-1)*w*.5f+gap*.5f,p.y-h*.5f+h*j/rows+.4f*gap,
                 w*.5f-gap,h/rows-.8f*gap,Fade(j?rgb(255,224,133):rgb(255,166,63),light));
        }
    }
    const auto home=point(417,549);
    const float flame=(allLit?1:progress(Village,.7f,2.38f))*opacity;
    glow(home.x,home.y,z*67,z*52,Fade(rgb(255,157,48),.29f*flame));
    gleam(home,z*(5+.74f*std::sin(t*4)),.9f*flame);
}

inline void valley(float t,bool wide,float opacity){
    const Stage stage;
    const float shift=progress(Window,4.4f)+progress(Village,4.8f);
    const float dawn=progress(Window,2.65f,.92f);
    const Vector2 corner=stage.at(240,58);
    const Rectangle frame=wide?Rectangle{stage.left,0,stage.width,690}:
        Rectangle{corner.x,corner.y,1359*stage.scale,425*stage.scale};
    const float z=wide?std::max(frame.width/1817,frame.height/866)*(1+.035f*shift):frame.width/1817;
    const Rectangle crop{(1817-frame.width/z)*.44f,wide?shift*12.f:0,frame.width/z,frame.height/z};
    const auto point=[&](float x,float y){return Vector2{frame.x+(x-crop.x)*z,frame.y+(y-crop.y)*z};};
    const Color sky=ColorLerp(rgb(137,155,201),rgb(255,249,241),dawn);
    if(land.id)DrawTexturePro(land,crop,frame,{},0,Fade(sky,opacity));
    else rect(frame.x,frame.y,frame.width,frame.height,Fade(rgb(58,64,92),opacity));
    const auto sun=point(863,357-34*dawn);
    glow(sun.x,sun.y,z*375,z*172,Fade(rgb(255,162,70),opacity*(.04f+.34f*dawn)));
    glow(sun.x,sun.y,z*127,z*43,Fade(rgb(255,235,152),opacity*.73f*dawn));
    glow(sun.x,sun.y,z*321,z*6,Fade(rgb(255,235,139),opacity*.42f*dawn));
    glow(sun.x,sun.y,z*28,z*23,Fade(rgb(255,255,208),opacity*.9f*dawn));
    skyEffect({point(0,0),z},wide,t,opacity);
    if(wide&&towerStory.line==Window){
        // The last strike opens the dawn. Let the glow fall across the ridges
        // without drawing a hard ring through the flight of the shards.
        const float wave=progress(Window,1.52f,SealClosed-.76f);
        const float light=std::sin(PI*wave);
        if(light>0){
            glow(sun.x,sun.y,z*(128+wave*872),z*(56+wave*313),Fade(rgb(255,195,94),.34f*light));
            glow(sun.x,sun.y,z*(73+wave*480),z*13,Fade(rgb(255,247,188),.48f*light));
        }
    }
    if(towerStory.line>=Village)villageLights(point,z,t,opacity,false);
}

inline void galleryLights(const Stage& stage,float t){
    // Positions refer to the candle wicks and the amber glass in the foreground.
    constexpr Vector2 lights[]={{354,266},{59,488},{32,533},{1773,597},{1813,568}};
    for(int i=0;i<5;i++){
        const auto p=stage.at(lights[i].x,lights[i].y);
        const float wobble=std::sin(6*t+i*1.7f)+.45f*std::sin(12.5f*t+i);
        const float r=stage.scale*(i?39:118);
        glow(p.x,p.y,r,r*1.13f,Fade(rgb(255,158,49),.2f+.044f*wobble));
        glow(p.x,p.y,r*.34f,r*.42f,Fade(rgb(255,210,90),.25f+.06f*wobble));
        glow(p.x,p.y,r*.12f,r*.2f,Fade(rgb(255,245,183),.52f+.14f*wobble));
    }
}

inline void chamber(float t){
    const float light=progress(Return,.95f);
    const float zoom=chamberZoom(t);
    // Keep the zoom in the camera matrix. A local scaling transform bypasses
    // the actor edge pass and leaves sawteeth on the traveller's armour.
    rlDrawRenderBatchActive();
    const Matrix panel=rlGetMatrixModelview();
    Matrix camera=panel;
    camera.m12+=720*(1-zoom)*panel.m0;
    camera.m13+=139*(1-zoom)*panel.m5;
    camera.m0*=zoom;camera.m5*=zoom;
    rlSetMatrixModelview(camera);
    const Stage stage;
    shadeScreen(rgb(7,10,20));
    valley(t,false,1);
    if(gallery.id){
        DrawTexturePro(gallery,{0,0,float(gallery.width),float(gallery.height)},
                       {stage.left,stage.top,stage.width,855*stage.scale},{},0,WHITE);
        galleryLights(stage,t);
    }else{
        intro_art::observatoryArch();
        intro_art::observatoryDais(t,false);
        intro_art::observatoryObjects(t);
    }
    world_shadows::draw();
    const float casting=progress(1,1.4f,1.f)*(1-progress(Join,1.24f,Contact));
    glow(720,383,420,203,Fade(rgb(234,167,72),.04f+.13f*light));
    const ChamberCast cast(t);
    for(auto foot:{cast.hero,cast.mage}){
        glow(foot.x,foot.y+1,79,18,rgb(9,8,21,164));
        glow(foot.x,foot.y+2,46,9,rgb(9,8,19,154));
    }
    drawTowerActors(cast,casting);
    if(towerStory.phase==TowerPhase::Opening)
        intro_art::column({cast.hero.x,cast.hero.y+7},t,1-storyEase(towerStory.age/TowerSequence::OpeningTime));
    fineDetail({388,-20},{1052,666},[&]{
        if(casting>0){
            const auto tip=eldrin_art::contactPoint(cast.mage,cast.mageSize,{57,42});
            const auto end=fragmentCenter(placement(0,forgeTime()),heartCenter(t),t,1-progress(Join,.9f));
            for(int i=0;i<2;i++){
                const Vector2 a{815+18*std::sin(t*3+i),154},b{739,180.f+27*i};
                intro_art::stroke(tip,a,b,end,9,Fade(rgb(152,108,248),casting*.13f));
                intro_art::stroke(tip,a,b,end,3,Fade(rgb(196,158,255),casting*.28f));
                intro_art::stroke(tip,a,b,end,1.2f,Fade(rgb(252,227,255),casting*.88f));
            }
            gleam(tip,11,casting);
        }
        heart(t);
    });
    rlDrawRenderBatchActive();
    rlSetMatrixModelview(panel);
}

constexpr float TextSize=20.4f*1.1f,CaptionWidth=946,RowHeight=30;
inline void subtitles(){
    const auto& cue=towerStory.current();
    const Color accent=cue.mage?rgb(216,188,253):rgb(255,215,143);
    constexpr Rectangle portrait{139,642,164,164};
    const auto speaker=cue.mage?dialogue_portraits::Speaker::Eldrin:dialogue_portraits::Speaker::Wanderer;
    dialogue_portraits::draw(speaker,portrait,accent,
        dialogue_portraits::pose(cue.text,towerStory.age,towerStory.textComplete()));
    uiFrameBorder({135,638,172,172},1,Fade(accent,.46f));
    for(int dx:{-1,1})for(int dy:{-1,1}){
        const float x=221+86*dx,y=724+86*dy;
        diamond(x,y,3,4,accent);
        line(x,y,x-17*dx,y,accent,1.7f);
        line(x,y,x,y-17*dy,accent,1.7f);
    }
    constexpr float left=339;
    const char* name=cue.mage?"Eldrin":game.heroName.c_str();
    txt(name,left,646,30,accent,true);
    const float notch=left+textWidth(name,30,true)+21;
    diamond(notch,664,4,6,accent);
    line(notch+12,664,1285,664,Fade(accent,.31f));
    std::istringstream visible(towerStory.visibleText());
    std::string row;
    // Reserve both rows from the beginning so revealing a line never shifts the first one.
    float y=711;
    while(std::getline(visible,row)){
        txt(row,left,y,TextSize,rgb(251,243,222));
        y+=RowHeight;
    }
    const float fraction=std::min(towerStory.age/towerStory.readingTime(),1.f);
    const float end=left+(1285-left)*fraction;
    line(left,814,1285,814,Fade(accent,.19f));
    line(left,814,end,814,Fade(accent,.65f),1.5f);
    diamond(end,814,3,4,accent);
    center("ENTER / SPACJA / LPM  ·  dalej",720,851,15,Muted);
}
inline void draw(){
    // Preserve opaque coverage through the layered sky, sun and window glow
    // when the panel is composed over the backbuffer.
    const bool ownBlend=!native_world::drawingWorld;
    if(ownBlend)native_world::beginOpaqueFrame();
    const float time=towerStory.time;
    const float cut=progress(Window,.78f)*(1-progress(Return,.85f));
    if(cut<1)chamber(time);
    if(cut>0)valley(time,true,cut);
    const auto bg=panelBackdrop();
    const Color ink=rgb(7,10,20);
    DrawRectangleGradientV(int(std::floor(bg.x)),546,int(bg.width)+2,134,Fade(ink,0.f),ink);
    rect(bg.x,680,bg.width,WorldH-680,ink);
    const Stage stage;
    rect(bg.x,bg.y,bg.width,stage.top+1-bg.y,ink);
    if(bg.width>stage.width){
        const float margin=(bg.width-stage.width)*.5f;
        rect(bg.x,0,margin,680,ink);
        rect(stage.left+stage.width,0,margin,680,ink);
    }
    for(int side:{-1,1}){
        const float edge=720+side*stage.width*.5f;
        DrawRectangleGradientH(int(edge)-(side>0?94:0),0,94,680,
            Fade(ink,side>0?0.f:.62f),Fade(ink,side>0?.62f:0.f));
    }
    if(towerStory.phase==TowerPhase::Opening){
        center("Serce Świtu",720,666,46,Gold,true);
        center("WIEŻA ELDRINA",720,739,18,Text);
    }
    if(towerStory.phase==TowerPhase::Dialogue)subtitles();
    if(towerStory.phase!=TowerPhase::Closing){
        const auto button=introSkipButton();
        DrawRectangleRounded(button,.26f,8,Fade(ink,.76f));
        center("POMIŃ SCENĘ",button.x+button.width*.5f,button.y+9,15,inside(button)?Gold:rgb(222,212,190));
    }
    if(towerStory.fade()>0)shadeScreen(Fade(BLACK,towerStory.fade()));
    if(ownBlend)native_world::finishOpaqueBackground();
}
}
