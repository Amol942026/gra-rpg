#pragma once
#include "rlgl.h"
#include "wind_motion.hpp"
#include "plant_filter.hpp"

namespace tree_wind {
// Tall crowns bend gradually. Short plants spend their movement closer to
// the ground, while waxy stems and woody branches have more resistance.
struct Profile{float height,amplitude,flex;};
inline Profile profile(int type){
    switch(type){
        case 0:return {200,.94f,.78f};
        case 4:return {200,1.f,1.18f};
        case 5:return {200,.96f,.92f};
        case 12:return {155,1.85f,1.33f};
        case 2:case ForestDecorationStart+4:return {64,1.32f,1.35f};
        case ForestDecorationStart+1:return {45,1.27f,1.52f};
        case 7:case 8:return {125,.83f,.70f};
        case 11:return {47,1.13f,1.28f};
        case DesertDecorationStart+2:return {53,.91f,1.37f};
        default:return {1,0,0};
    }
}
inline bool moves(int type){return profile(type).amplitude>0;}
inline float gust(V position,float time){
    return .65f+.25f*std::sin(time*.43f-(position.x-position.y)*.13f)
                +.10f*std::sin(time*.79f+position.y*.19f);
}
struct Motion {
 Profile plant;
 float sway,ripplePhase;
 Motion(const Prop& prop,float time):plant(profile(prop.type)){
  const float phase=prop.pos.x*.71f+prop.pos.y*.43f;
  time*=wind_motion::Rate;
  if(forest_tree_art::slot(prop.type)>=0){
   // The full-size crowns have three texels per mesh unit. Let their
   // mass filter the short gusts so even the tips travel continuously,
   // keeping the underlying leaves sharp without blending frames.
   time*=.5f;
   sway=2.4f*gust(prop.pos,time)+5.35f*std::sin(time*1.05f+phase)+.50f*std::sin(time*1.73f+phase*.7f);
   plant.flex*=.28f;
  }else sway=gust(prop.pos,time)*(2.4f+5.7f*std::sin(time*1.05f+phase)+1.7f*std::sin(time*1.73f+phase*.7f));
  ripplePhase=time*2.6f+phase;
 }
 float bend(float sourceY)const{
  const float height=std::clamp((200-sourceY)/plant.height,0.f,1.21f);
  return height*height*plant.amplitude*(sway+.63f*plant.flex*std::sin(ripplePhase+height*6.f));
 }
};
}
float treeBend(const Prop& prop,float sourceY,float time){return tree_wind::Motion(prop,time).bend(sourceY);}

namespace tree_wind {
inline bool cached=true,shared=true;
struct Samples {
 std::array<float,47> bends{};
 Samples()=default;
 Samples(const Prop& prop,float time){
  if(!cached)return;
  const Motion wind(prop,time);
  const int step=graphicsQuality.detail().plantStep;
  for(int y=0;y<230;y+=step)bends[y/5]=wind.bend(float(y));
  bends.back()=wind.bend(230);
 }
};
struct Entry {V position;int type;float time;int step;Samples samples;};
inline std::vector<Entry> frameSamples;
inline void init(){frameSamples.reserve(256);}
inline void beginFrame(){
 frameSamples.clear();
 // Picking precedes drawing. Use the actual world resolution, including
 // dynamic scaling, until the camera for this pass supplies its matrix.
 plant_filter::view={renderScale,renderScale,0,0};
}
inline const Samples& samples(const Prop& prop,float time){
 if(cached&&shared){
  const int step=graphicsQuality.detail().plantStep;
  for(const auto& entry:frameSamples)if(entry.type==prop.type&&entry.position.x==prop.pos.x&&entry.position.y==prop.pos.y&&entry.time==time&&entry.step==step)return entry.samples;
  if(frameSamples.size()<256){
   if(frameSamples.capacity()<256)init();
   frameSamples.push_back({prop.pos,prop.type,time,step,Samples(prop,time)});return frameSamples.back().samples;
  }
 }
 // Reference rendering and unusually crowded views keep identical behaviour
 // without letting the frame cache grow beyond its fixed budget.
 static Samples fallback;fallback=Samples(prop,time);return fallback;
}
}
// Hit testing uses the exact piecewise-linear deformation of the drawn mesh.
float treeShift(const Prop& prop,float sourceY,float time){
    const float step=float(graphicsQuality.detail().plantStep);
    float y=std::clamp(sourceY,0.f,230.f),a=std::floor(y/step)*step,b=std::min(a+step,230.f);
    float fraction=b>a?(y-a)/(b-a):0;
    const tree_wind::Motion wind(prop,time);
    return wind.bend(a)*(1-fraction)+wind.bend(b)*fraction;
}
bool propVisible(const Prop& prop,Vector2 base){
    const float size=propArtSize(prop);
    const float half=std::max(130.f,110.f*size);
    return base.x>=-half&&base.x<=WorldW+half&&base.y>=-std::max(50.f,22.f*size)
        &&base.y<=WorldH+std::max(210.f,208.f*size);
}
void drawPropTexture(const Prop& prop,Texture2D texture,bool upright,Color tint,plant_filter::Batch* group=nullptr){
    if(prop.type==13&&volcano_art::gateFrame().id){volcano_art::drawPortal(prop,upright,tint);return;}
    if(volcanoSceneryProp(prop.type)){volcano_art::drawProp(prop,upright,tint);return;}
    Vector2 base=screen(prop.pos);
    if(caldera_tree_fit::supports(prop.type)){
        caldera_tree_fit::draw(caldera_tree_fit::mount(prop,base),texture,upright,tint);
        return;
    }
    const float size=propArtSize(prop);
    if(prop.type==RidgeMirror){
        const int mirror=game.ridgeMirrorAt(prop.pos,.01f);
        if(mirror>=0){
            rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(tint.r,tint.g,tint.b,tint.a);
            ridge_art::mirrorStrips(mirror,base,size,upright,[&](const auto& points,const auto& uv){
                for(int i=0;i<4;i++){rlTexCoord2f(uv[i].x,uv[i].y);rlVertex2f(points[i].x,points[i].y);}
            });
            rlEnd();rlSetTexture(0);return;
        }
    }
    if(!tree_wind::moves(prop.type)){
        const bool willow=prop.type==MarshPropStart&&!upright;
        if(willow){
            // This cache already contains premultiplied antialiased edges.
            const auto modulate=[&](unsigned char value){return (value*tint.a+127)/255;};
            tint=rgb(modulate(tint.r),modulate(tint.g),modulate(tint.b),tint.a);
            BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
        }
        DrawTexturePro(texture,{0,0,float(texture.width),upright?float(texture.height):-float(texture.height)},
            {base.x-90*size,base.y-propFootRow(prop.type)*size,180*size,230*size},{0,0},0,tint);
        if(willow)native_world::endBlendMode();
        return;
    }
    // Filtered, connected quads preserve fractional-pixel movement of the crown.
    const auto& wind=tree_wind::samples(prop,game.time);
    const int step=graphicsQuality.detail().plantStep;
    const auto bend=[&](int y){return tree_wind::cached?wind.bends[y/5]:treeBend(prop,float(y),game.time);};
    plant_filter::Batch single;
    const auto roots=plant_filter::Roots::at(prop,size,texture.width/180);
    const int slot=(group?*group:single).add(base,size,texture,step,bend,roots,upright);
    rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(tint.r,tint.g,tint.b,tint.a);
    for(int y=0;y<230;y+=step){
        const int end=std::min(y+step,230);
        const int pad=(slot>=0&&end>176&&(roots.left||roots.right))?12:0;
        const auto band=prop_coverage::profiles[prop.type].strip(std::max(0,y-pad),std::min(230,end+pad),texture.id);
        if(band.empty())continue;
        float top=base.y+(y-208)*size,bottom=base.y+(end-208)*size;
        float left0=base.x+(-90+bend(y))*size;
        float left1=base.x+(-90+bend(end))*size;
        float v0=y/230.f,v1=end/230.f;if(!upright){v0=1-v0;v1=1-v1;}
        const float a=band.left*180*size,b=band.right*180*size;
        // The coverage shader computes UVs on the pixel grid. Use the
        // spare coordinate to select this plant and strip once per vertex.
        if(slot>=0)rlTexCoord2f(float(slot),float(y/step));
        auto point=[&](float x,float y,float u,float v){
            if(slot<0)rlTexCoord2f(u,v);
            rlVertex2f(x,y);
        };
        point(left0+a,top,band.left,v0);
        point(left1+a,bottom,band.left,v1);
        point(left1+b,bottom,band.right,v1);
        point(left0+b,top,band.right,v0);
    }
    rlEnd();rlSetTexture(0);
}
bool waterAt(V p){return p.x<.5f||p.x>(MapSize-1.5f)||p.y<.5f||p.y>(MapSize-1.5f);}
#include "forest_wave_crests.hpp"

namespace forest_water {
inline Shader material{};
inline Texture2D variation{},valley{},riverBanks{};
inline int banksLocation=-1;
inline int viewportLocation=-1,cameraLocation=-1,timeLocation=-1,valleyLocation=-1,valleyCropLocation=-1,waterLayersLocation=-1;

// River limits in the 1672 x 941 valley painting. One lookup per scanline
// keeps the banks, the island and the panorama in the same parallax space.
inline Texture2D makeRiverBanks(){
    struct Section{int row,left,right;};
    constexpr Section outline[]={
        {0,1325,1325},{302,1325,1325},{320,1326,1416},{354,1376,1530},
        {377,1214,1495},{410,1094,1468},{426,1145,1444},{442,959,1424},
        {470,780,1340},{492,729,1418},{515,633,1420},{535,525,1398},
        {564,377,1350},{584,313,1292},{614,223,1222},{646,150,1296},
        {686,180,1394},{754,189,1360},{799,270,1310},{845,390,1282},
        {876,405,1198},{914,425,1120},{941,432,1127}
    };
    std::array<Vector4,941> rows{};
    for(size_t i=1;i<std::size(outline);++i){
        const auto a=outline[i-1],b=outline[i];
        for(int y=a.row;y<b.row;++y){
            const float t=(y+.5f-a.row)/(b.row-a.row);
            rows[y]={a.left+t*(b.left-a.left),a.right+t*(b.right-a.right),0,0};
        }
    }
    Image data{rows.data(),1,int(rows.size()),1,PIXELFORMAT_UNCOMPRESSED_R32G32B32A32};
    auto texture=LoadTextureFromImage(data);
    if(texture.id){
        SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(texture,TEXTURE_WRAP_CLAMP);
    }
    return texture;
}

inline void init(){
    const std::string fragment=std::string(R"GLSL(#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform sampler2D valleyPaint;
uniform sampler2D riverBanks;
uniform vec4 valleyCrop;
uniform vec2 viewportSize;
uniform int paintedValley;
uniform int waterLayers;
uniform vec2 origin;
uniform float time;
uniform float farBank;
)GLSL")+forest_shore::Material+R"GLSL(

vec4 surfaceVariation(vec2 p){return texture(texture0,p/64.0);}

float reflectedLine(float phase,float width){
    // Broaden subpixel highlights just enough to remain stable in motion.
    float antialias=max(.47,.66*fwidth(phase));
    float offset=abs(fract(phase/6.2831853+.5)-.5)*6.2831853;
    return 1.0-smoothstep(width,width+.095+antialias,offset);
}

void main(){
    vec2 pixel=fwidth(fragTexCoord)*valleyCrop.zw/viewportSize*vec2(1672.,941.);
    vec2 screen=fragTexCoord-origin;
    vec2 d=screen/vec2(40.0,20.0);
    vec2 world=vec2(d.y+d.x,d.y-d.x)*.5;
    // The full bank offset is bounded by 1.28 tiles. Neither the coast
    // nor its foam varies past nine more tiles of open water.
    vec4 margins=vec4(world-.5,vec2(farBank)-world);
    float closest=min(min(margins.x,margins.y),min(margins.z,margins.w));
    if(closest>4.8) discard;
    // The four sine amplitudes of bankShape sum to 1.20 tiles. A bank more
    // than 2.4 tiles behind the nearest one can never control the shoreline.
    float bank=-9.;
    if(closest>=-10.3){
        float reach=closest+2.41;
        if(margins.x<=reach)margins.x+=bankShape(world.y,0.);
        if(margins.y<=reach)margins.y+=bankShape(world.x,1.);
        if(margins.z<=reach)margins.z+=bankShape(world.y,2.);
        if(margins.w<=reach)margins.w+=bankShape(world.x,3.);
        bank=min(min(margins.x,margins.y),min(margins.z,margins.w));
    }
    if(bank>3.5) discard;
    float shore=max(0.,-bank);

    // The map ends at a cliff. Distance from that cliff does not tell
    // us whether the exposed background is water, trees or mountains.
    vec2 uv=valleyCrop.xy+fragTexCoord/viewportSize*valleyCrop.zw;
    vec3 painted=vec3(0.);
    float coverage=1.;
    if(paintedValley!=0){
        painted=texture(valleyPaint,uv).rgb;
        vec2 point=uv*vec2(1672.,941.);
        vec2 banks=texture(riverBanks,vec2(.5,uv.y)).rg;
        float margin=min(point.x-banks.x,banks.y-point.x);
        float island=length((point-vec2(373.,585.))/vec2(46.,18.));
        coverage=smoothstep(1.,23.,margin)*smoothstep(1.,1.45,island)*smoothstep(302.,389.,point.y);
        // The glints use derivatives over a 2x2 pixel group. Keep the dry
        // neighbours of a wet pixel active until those derivatives exist.
        // The steepest bank moves 186 columns over 16 rows of the painting.
        if(margin<=1.-pixel.x-12.*pixel.y||point.y<=302.-pixel.y){
            finalColor=vec4(painted,1.);return;
        }
    }

    float age=.58*time;
    // Wind aligns the long highlights, while crossing waves and drifting
    // variations bend and break them into clusters of smaller reflections.
    vec2 p=mat2(.94,-.342,.342,.94)*(screen/40.0);
    vec4 swellNoise=surfaceVariation(p*vec2(.35,.51)+vec2(.11,-.20)*age);
    vec2 warp=vec2(swellNoise.r-.5,swellNoise.g-.5);
    vec4 chop=waterLayers>1?surfaceVariation((p+warp*.78)*vec2(1.86,3.25)+vec2(.26,-.46)*age):swellNoise;
    vec4 grain=waterLayers>2?surfaceVariation(p*vec2(9.1,14.4)+vec2(-.38,.81)*age):vec4(.5);

    // Each scale has its own amplitude. A tall swell bends the smaller
    // ripples on its face, and calmer pockets keep only short crests.
    float swellHeight=mix(.26,1.52,smoothstep(.18,.82,swellNoise.a));
    float chopHeight=mix(.36,1.19,smoothstep(.20,.82,chop.b));
    float fineHeight=mix(.38,.94,grain.b);
    float swell=1.72*p.y+.21*p.x-1.62*age+2.6*warp.x+.33*sin(1.23*p.x+.26*p.y);
    float chopPhase=4.90*p.y-.55*p.x-2.45*age+3.10*warp.y
        +(.30+.62*swellHeight)*sin(swell+.55)+.64*(chop.g-.5);
    float finePhase=waterLayers<3?chopPhase:12.6*p.y+1.58*p.x-3.18*age+2.6*warp.x
        +(.27+.32*chopHeight)*sin(chopPhase+.45)+.43*(chop.b-.5)+.19*(grain.r-.5);

    float swellLight=sin(swell);
    float relief=.73*swellHeight*swellLight+.21*chopHeight*sin(chopPhase)+.06*fineHeight*sin(finePhase);
    float slope=.60*swellHeight*cos(swell)+.29*chopHeight*cos(chopPhase)+.11*fineHeight*cos(finePhase);
    float highCrest=smoothstep(.55,.95,swellLight)*smoothstep(.56,1.40,swellHeight);
    float shallow=1.0-smoothstep(.7,5.8,shore);
    float pockets=smoothstep(.25,.67,.62*chop.b+.23*swellNoise.a+.16*slope);
    float mainGlint=reflectedLine(chopPhase+.38,.05+.051*chopHeight)*pockets
        *mix(.65,1.10,highCrest);
    float fineGlint=waterLayers<3?0.:reflectedLine(finePhase+.12,.035+.031*fineHeight)
        *smoothstep(.37,.77,.67*chop.a+.33*grain.b+.12*swellLight);
    if(coverage<=0.){finalColor=vec4(painted,1.);return;}
    // Little broken crests run inward, then dissolve at the foot of the bank.
    float wash=9.4*shore+2.56*age+2.8*warp.x+.35*chop.g;
    float foam=reflectedLine(wash,.20)*smoothstep(.43,.82,.75*chop.b+.25*grain.r)
        *smoothstep(.12,.46,shore)*(1.0-smoothstep(.95,2.05,shore));
    if(paintedValley==0){
        vec3 water=mix(vec3(18,63,93),vec3(25,76,97),shallow);
        water+=vec3(22,28,30)*(swellNoise.b-.37)
            +vec3(17,28,31)*(.65*relief+.35*slope)
            +vec3(14,25,30)*highCrest
            +vec3(15,20,22)*(.62*(chop.r-.5)+.62*(grain.g-.5))
            +vec3(5,9,12)*sin(finePhase+.7);

        float trailingGlint=reflectedLine(chopPhase-.44+.35*cos(finePhase),.041)
            *smoothstep(.50,.78,chop.r)*pockets;
        float sheen=mainGlint*.78+fineGlint*.45+trailingGlint*.24;
        water=mix(water,vec3(157,203,217),clamp(sheen,0.0,.84));

        water=mix(water,vec3(150,192,199),foam*.46);
        finalColor=vec4(water/255.,1.);return;
    }
    float nearBank=1.-smoothstep(.4,9.0,shore);
    float riverTint=smoothstep(-.013,.035,painted.b-painted.r);
    float reflectivity=coverage*max(riverTint*.9,nearBank*.55);
    vec2 refractOffset=vec2(.0024*sin(chopPhase)+.0017*cos(finePhase),.0017*sin(swell+finePhase*.31));
    vec3 reflected=waterLayers==1?painted:texture(valleyPaint,uv+refractOffset*reflectivity).rgb;
    vec3 river=mix(vec3(.10,.19,.17),vec3(.105,.19,.205),shallow);
    river+=vec3(.027,.046,.043)*(.60*relief+.4*slope);
    float flecks=(mainGlint*.72+fineGlint*.28)*(.55+.45*grain.g);
    river+=vec3(.085,.115,.099)*flecks;
    river=mix(river,vec3(.29,.36,.32),foam*.26);
    finalColor=vec4(mix(reflected,river,reflectivity*(.22+.32*nearBank)),1.);
}
)GLSL";
    material=LoadShaderFromMemory(nullptr,fragment.c_str());
    if(material.id==rlGetShaderIdDefault())return;
    // One small repeatable noise field supplies irregularity, not wave frames.
    Image noise=GenImageColor(64,64,WHITE);
    auto* pixels=static_cast<Color*>(noise.data);
    for(int y=0;y<64;y++)for(int x=0;x<64;x++){
        unsigned seed=Game::hash(x+59,y+1207);
        pixels[y*64+x]=rgb(seed&255,(seed>>8)&255,(seed>>16)&255,(seed>>24)&255);
    }
    variation=LoadTextureFromImage(noise);UnloadImage(noise);
    valley=terrain_paint::load("forest-valley.png");
    if(valley.id)riverBanks=makeRiverBanks();
    SetTextureFilter(variation,TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(variation,TEXTURE_WRAP_REPEAT);
    forest_wave_crests::init();
    cameraLocation=GetShaderLocation(material,"origin");
    timeLocation=GetShaderLocation(material,"time");
    waterLayersLocation=GetShaderLocation(material,"waterLayers");
    valleyLocation=GetShaderLocation(material,"valleyPaint");
    banksLocation=GetShaderLocation(material,"riverBanks");
    valleyCropLocation=GetShaderLocation(material,"valleyCrop");
    viewportLocation=GetShaderLocation(material,"viewportSize");
    const int painted=valley.id?1:0;
    SetShaderValue(material,GetShaderLocation(material,"paintedValley"),&painted,SHADER_UNIFORM_INT);
    const float farBank=MapSize-1.5f;
    SetShaderValue(material,GetShaderLocation(material,"farBank"),&farBank,SHADER_UNIFORM_FLOAT);
}

inline void draw(){
    if(cameraLocation<0||!variation.id)return;
    Vector2 origin=screenFlat({0,0});
    const float margin=terrain_height::MaxPixels/40+1;
    const float minX=-origin.x/80-origin.y/40,maxX=minX+WorldW/80.f+WorldH/40.f;
    const float minY=(origin.x-WorldW)/80-origin.y/40,maxY=minY+WorldW/80.f+WorldH/40.f;
    if(minX>.5f+margin&&minY>.5f+margin&&maxX<MapSize-1.5f-margin&&maxY<MapSize-1.5f-margin)return;
    BeginShaderMode(material);
    const Vector2 viewportSize{float(WorldW),float(WorldH)};
    SetShaderValue(material,viewportLocation,&viewportSize,SHADER_UNIFORM_VEC2);
    SetShaderValue(material,cameraLocation,&origin.x,SHADER_UNIFORM_VEC2);
    SetShaderValue(material,timeLocation,&game.time,SHADER_UNIFORM_FLOAT);
    SetShaderValue(material,waterLayersLocation,&graphicsQuality.detail().waterLayers,SHADER_UNIFORM_INT);
    if(valley.id){
        const Rectangle crop=terrain_paint::panoramaCrop(valley);
        const float uv[]={crop.x/valley.width,crop.y/valley.height,crop.width/valley.width,crop.height/valley.height};
        SetShaderValueTexture(material,valleyLocation,valley);
        SetShaderValueTexture(material,banksLocation,riverBanks);
        SetShaderValue(material,valleyCropLocation,uv,SHADER_UNIFORM_VEC4);
    }
    rlSetTexture(variation.id);rlBegin(RL_QUADS);rlColor4ub(255,255,255,255);
    for(Vector2 corner:{Vector2{0,0},Vector2{0,WorldH},Vector2{WorldW,WorldH},Vector2{WorldW,0}}){
        rlTexCoord2f(corner.x,corner.y);rlVertex2f(corner.x,corner.y);
    }
    rlEnd();rlSetTexture(0);EndShaderMode();
}
inline void drawRaisedCrests(){
    if(variation.id&&!valley.id)forest_wave_crests::draw(screenFlat({0,0}),variation,game.time);
}
inline void unload(){
    forest_wave_crests::unload();
    if(variation.id)UnloadTexture(variation);
    if(valley.id)UnloadTexture(valley);
    if(riverBanks.id)UnloadTexture(riverBanks);
    if(material.id&&material.id!=rlGetShaderIdDefault())UnloadShader(material);
    variation={};valley={};riverBanks={};material={};cameraLocation=timeLocation=valleyLocation=valleyCropLocation=banksLocation=-1;
}
}
