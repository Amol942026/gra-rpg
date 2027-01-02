#pragma once
#include "ember_motion.hpp"
#include "varkhor_seal.hpp"
#include "sprite_outline.hpp"
namespace volcano_actors {inline Vector2 impReleasePoint(const Enemy& owner);inline Vector2 impMuzzleAtHeading(float angle);}
namespace wraith_death_art {inline Vector2 releaseAtHeading(float angle);}
namespace tower_balcony {extern Texture2D valley;}
namespace intro_art {void glow(float,float,float,float,Color);}
namespace volcano_art {
inline Texture2D eruptionFlame{};
inline Shader eruptionShader{};
inline int eruptionLoc=-1;
inline Texture2D tiles{},scenery{},sceneryEdge{},sky{},lava{},minimap{},macro{},road{},bank{},bridge{},steam{},channelWall{};inline RenderTexture2D terrain{};
inline Shader bridgeBlend{},lavaMaterial{};
inline int lavaClock=-1,lavaRock=-1;
inline Texture2D extraScenery{},extraSceneryEdge{};inline std::vector<unsigned char> extraSceneryAlpha;
inline Texture2D abyssCliff{},abyssDistance{};
inline std::vector<unsigned char> sceneryAlpha;
inline constexpr int SceneryWidth=4*360,SceneryHeight=4*460;
inline Texture2D portalFrame{},portalLoop{},portalOutline{},desertPortalFrame{},desertPortalOutline{},portalAperture{},desertPortalAperture{};
inline Shader portalClip{};
inline int portalClock=-1,portalOpening=-1,portalLight=-1,portalValley=-1,portalEye=-1;
inline Texture2D ridgeGateFrame{},ridgeGateOutline{},ridgeAperture{},thresholdGlow{};
inline std::vector<unsigned char> ridgePortalMask;
inline std::vector<unsigned char> portalMask,desertPortalMask;
inline Texture2D gateFrame(){return game.inRidge()&&ridgeGateFrame.id?ridgeGateFrame:game.inDesert()?desertPortalFrame:portalFrame;}
inline int portalSample(float time){return int(std::floor(std::fmod(std::max(0.f,time)*60+.0001f,120.f)));}
inline void drawPortal(const Prop& p,bool outline,Color tint){
 Vector2 at=screen(p.pos);Rectangle bounds{at.x-90*p.size,at.y-208*p.size,180*p.size,230*p.size};
 const bool alpine=game.inRidge()&&ridgeGateFrame.id;
 if(outline){DrawTexturePro(alpine?ridgeGateOutline:game.inDesert()?desertPortalOutline:portalOutline,{0,0,360,460},bounds,{0,0},0,tint);return;}
 if(game.location==WorldLocation::Forest){
  DrawTexturePro(gateFrame(),{0,0,360,460},bounds,{0,0},0,ColorTint(tint,rgb(184,200,177)));
  return;
 }
 const Texture2D aperture=alpine?ridgeAperture:game.inDesert()?desertPortalAperture:portalAperture;
 const Vector3 light=alpine?Vector3{.32f,.74f,1.f}:game.inDesert()?Vector3{.23f,.86f,.77f}:
                     game.inMarsh()?Vector3{.31f,.80f,.76f}:Vector3{.62f,.43f,1.f};
 const float clock=game.time;
 if(thresholdGlow.id){
  const Color spill{(unsigned char)(light.x*255),(unsigned char)(light.y*255),(unsigned char)(light.z*255),
                   (unsigned char)((.39f+.045f*std::sin(clock*1.7f))*tint.a)};
  const float y=alpine?3.f:-12.f;
  DrawTexturePro(thresholdGlow,{0,0,192,64},{at.x-61*p.size,at.y+(y-8)*p.size,122*p.size,20*p.size},{},0,spill);
 }
 if(aperture.id&&portalClock>=0){
  const Vector4 opening=alpine?Vector4{.5f,.653f,.197f,.228f}:Vector4{.5f,.568f,.231f,.232f};
  const V eye=game.player-p.pos;
  const Vector3 view{std::clamp((eye.x-eye.y)*.014f,-.075f,.075f),std::clamp((eye.x+eye.y)*.009f,-.05f,.05f),tower_balcony::valley.id?1.f:0.f};
  BeginShaderMode(portalClip);
  SetShaderValue(portalClip,portalClock,&clock,SHADER_UNIFORM_FLOAT);
  SetShaderValue(portalClip,portalOpening,&opening,SHADER_UNIFORM_VEC4);
  SetShaderValue(portalClip,portalLight,&light,SHADER_UNIFORM_VEC3);
  SetShaderValue(portalClip,portalEye,&view,SHADER_UNIFORM_VEC3);
  if(tower_balcony::valley.id)SetShaderValueTexture(portalClip,portalValley,tower_balcony::valley);
  DrawTexturePro(aperture,{0,0,360,460},bounds,{0,0},0,tint);
  EndShaderMode();
 }else if(portalLoop.id){
  const int f=portalSample(game.time);Rectangle cell{float(f%15*132+2),float(f/15*212+2),128,208};
  DrawTexturePro(portalLoop,cell,{at.x-48*p.size,at.y-163*p.size,96*p.size,142*p.size},{0,0},0,tint);
 }
 DrawTexturePro(gateFrame(),{0,0,360,460},bounds,{0,0},0,tint);
 if(alpine)for(int i=0;i<8;i++){
  const float u=std::fmod(clock*(.25f+.024f*(i%3))+i*.381966f,1.f);
  const float angle=i*2.39996f+u*1.7f;
  const Vector2 mote{at.x+(22+17*u)*std::cos(angle)*p.size,at.y-(13+93*u+4*std::sin(angle))*p.size};
  DrawCircleV(mote,(.65f+.35f*std::sin(3.14159f*u))*p.size,{160,225,249,(unsigned char)(155*std::sin(3.14159f*u))});
 }
}
inline bool portalContains(const Prop& p,Vector2 point){Vector2 at=screen(p.pos);int x=int(std::floor(((point.x-at.x)/p.size+90)*2)),y=int(std::floor(((point.y-at.y)/p.size+208)*2));const auto& mask=game.inRidge()&&ridgeGateFrame.id?ridgePortalMask:game.inDesert()?desertPortalMask:portalMask;return x>=0&&x<360&&y>=0&&y<460&&!mask.empty()&&mask[y*360+x];}
struct Strip{std::array<V,4> corners;float from,to;};inline std::vector<Strip> lavaStrips;
struct CanyonFace{std::array<V,4> corners;std::array<float,4> depth;float from,to;};inline std::vector<CanyonFace> canyonFronts;
inline Vector2 projected(V p){return {TerrainOriginX+(p.x-p.y)*40,90+(p.x+p.y)*20};}
inline void textured(Texture2D texture,const std::array<Vector2,4>& p,float u0=0,float v0=0,float u1=1,float v1=1){
 rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(255,255,255,255);
 const Vector2 uv[]={{u0,v0},{u0,v1},{u1,v1},{u1,v0}};
 // Isometric ribbons can run in either direction; keep front-face winding.
 bool flip=(p[1].x-p[0].x)*(p[2].y-p[0].y)-(p[1].y-p[0].y)*(p[2].x-p[0].x)>0;
 const int normal[]={0,1,2,3},reverse[]={0,3,2,1};for(int k=0;k<4;k++){int i=flip?reverse[k]:normal[k];rlTexCoord2f(uv[i].x,uv[i].y);rlVertex2f(p[i].x,p[i].y);}rlEnd();rlSetTexture(0);
}
inline void groundQuad(Texture2D texture,const std::array<V,4>& points,float u0=0,float v0=0,float u1=1,float v1=1){std::array<Vector2,4> p;for(int i=0;i<4;i++)p[i]=projected(points[i]);textured(texture,p,u0,v0,u1,v1);}
inline std::array<V,4> bridgeDeck(int index){
 const float y=VolcanoBridges[index].y;
 const V center{lavaCenter(VolcanoBridgeRivers[index],y),y};
 const float span=VolcanoBridgeHalfSpan,depth=VolcanoBridgeHalfDepth;
 return {center+V{-span,-depth},center+V{-span,depth},center+V{span,depth},center+V{span,-depth}};
}
inline void initBridgeBlend(){
 bridgeBlend=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
out vec4 finalColor;
// Coordinates lie on the exposed vertical face of the span, in logical
// pixels. Radial joints follow the arch instead of stretching deck stones.
vec4 archFace(vec2 uv){
 float x=(uv.x-.5)*192.;
 float y=(uv.y-2.)*38.;
 float a=abs(x);
 float border=96.-a-(x<0.?.45:.74)*y;
 float aa=clamp(.54*fwidth(y),.42,1.3);
 vec2 p=vec2(x,(y-38.)*2.08);
 float radius=length(p);
 float angle=atan(p.x,-p.y);
 float grain=texture(texture0,vec2(x,y)/119.+.33).r;
 float chip=clamp((grain-.26)*7.,-.8,.8);
 float inner=49.+.52*chip;
 // A darker second curve reads as the recessed vault behind the stones.
 float deep=length(p-vec2(12.,-7.))-49.;
 float shell=smoothstep(-aa,aa,radius-inner);
 float coverage=max(shell,smoothstep(-aa,aa,deep))*smoothstep(-aa,aa+2.,border+chip);
 if(coverage<.005)discard;
 float crown=1.-smoothstep(.10,.12,abs(angle));
 float outer=66.+crown*5.+chip;
 float wedge=angle*(13./3.14159265)+.5;
 float block=floor(wedge);
 vec2 grainUV=vec2(angle*.54+block*.19,radius*.012+block*.42);
 float seam=min(min(fract(wedge),1.-fract(wedge))*13.,min(outer-radius,radius-inner));
 vec3 cut=texture(texture0,grainUV).rgb*vec3(1.,.96,.97);
 cut*=.89+.10*cos(block*7.7)+.21*crown;
 cut+=vec3(.11,.091,.072)*smoothstep(.6,1.4,seam)*(1.-smoothstep(1.4,2.7,seam));
 cut*=.42+.58*smoothstep(.03,1.32,seam);
 vec3 backing=texture(texture0,vec2(x/126.,y/74.)+.21).rgb*vec3(.61,.60,.69);
 vec3 stone=mix(backing,cut,1.-smoothstep(outer-aa,outer+aa,radius));
 // The springers sit on projecting plinths. The left foot is seen against
 // the far bank and needs a wider return than the one on the near lip.
 float stepIn=1.-smoothstep(22.,24.,y);
 float edge=46.+stepIn*3.-smoothstep(33.,35.,y)*3.;
 float pier=smoothstep(edge-aa,edge+aa,a)*smoothstep(19.5,21.,y);
 float course=mod(y-20.,7.);
 float front=1.-smoothstep(60.,62.,a);
 vec3 blockFace=texture(texture0,vec2(x/95.+.35,y/78.)).rgb;
 blockFace*=.64+.24*front+.10*stepIn;
 blockFace*=.5+.5*smoothstep(0.,1.4,course);
 blockFace+=vec3(.092,.077,.055)*(1.-smoothstep(.0,1.3,abs(course-1.6)));
 blockFace+=vec3(.115,.062,.025)*(1.-smoothstep(0.,2.2,a-edge));
 stone=mix(stone,blockFace,pier);
 shell=max(pier,shell);
 coverage=max(coverage,pier*smoothstep(-aa,aa+2.,border+chip));
 // Long coping slabs, a small overhang, then the reflected light of the river.
 vec3 cap=texture(texture0,vec2(x/158.,y/58.)+.36).rgb;
 cap*=.62+.31*smoothstep(0.,2.,y);
 cap+=vec3(.16,.131,.082)*(1.-smoothstep(.25,1.9,y));
 float ledge=4.+chip*.42;
 stone=mix(stone*(.43+.57*smoothstep(ledge,ledge+3.,y)),cap,1.-smoothstep(ledge-aa,ledge+aa,y));
 float glow=smoothstep(8.,40.,y);
 vec3 soffit=vec3(.055,.032,.035)+vec3(.105,.029,.009)*(1.-smoothstep(0.,15.,deep));
 stone=mix(soffit,stone,shell);
 stone+=vec3(.166,.044,.008)*(glow*glow+.32*(1.-smoothstep(0.,4.,abs(radius-inner))));
 return vec4(stone,coverage);
}
void main(){
 vec2 uv=fragTexCoord;
 if(uv.y>1.5){finalColor=archFace(uv);return;}
 float end=abs(uv.x-1.0);
 float side=abs(uv.y*2.0-1.0);
 float grit=.045*sin(uv.y*24.0+uv.x*17.0)+.028*sin(uv.y*61.0-uv.x*47.0);
 float fade=smoothstep(.48,.97,end+grit+side*side*.11);
 float width=mix(1.0,.74,smoothstep(.46,.99,end));
 float shoulder=smoothstep(width-.12,width,side+grit)*smoothstep(.46,.88,end);
 vec4 flagstone=texture(texture0,uv);
 vec3 dust=flagstone.rgb*vec3(.92,.86,.90);
 finalColor=vec4(mix(flagstone.rgb,dust,fade),flagstone.a*(1.0-fade)*(1.0-shoulder)*(1.0-smoothstep(.93,1.0,end)));
}
)GLSL");
}
inline void initLavaMaterial(){
 lavaMaterial=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform float age;
uniform sampler2D rock;
void main(){
 // The far wall ends at u=0. The near lip is drawn over the spray with
 // u=2 at the dry edge and u=1 a quarter of the channel into the flow.
 float u=fragTexCoord.x;
 float river=fragTexCoord.y;
 bool front=u>1.;
 // Match the wall at t=1, and continue the cracks onto the riverbed.
 float t=front?(2.-u)*.5:1.+u+max(u,0.);
 float aa=clamp(.65*fwidth(t),.004,.024);
 vec3 basalt=vec3(0.);
 float edge=1.;
 if(front||u<.16){
  // World-locked broken stone. Only the contour has a pixel of antialiasing.
  float along=river*2.+(front?.41:0.);
  float ridge=texture(texture0,vec2(along*.094,.14)).r;
  float relief=texture(texture0,vec2(along*.207,t*.097)).r;
  float grit=texture(texture0,vec2(along*.36,t*.195+.43)).r;
  float chip=clamp(.26*ridge+.114*relief+.074*grit,.035,.23);
  float cut=t-clamp(.178-chip*.84,.034,.132);
  float coverage=smoothstep(-aa,aa,cut);
  float shore=t-(front?.215:1.)-chip*.8;
  edge=smoothstep(-.026,.066,shore);
  float lip=1.-smoothstep(.004,.061,cut);
  vec2 rockUV=vec2(along*.57+.032*relief-.054*ridge,clamp(t+.13*grit-.035*relief,.01,.99));
  vec3 stone=texture(rock,rockUV).rgb;
  basalt=mix(vec3(.12,.10,.12),stone,.8)*(.61+1.05*relief+.65*grit);
  basalt*=1.-.27*smoothstep(.028,.073,cut);
  basalt+=vec3(.11,.092,.074)*lip*(.48+relief);
  basalt+=vec3(.048,.040,.034)*smoothstep(.30,.74,grit);
  float warm=smoothstep(front?-.13:-.50,.01,shore);
  basalt+=vec3(.172,.033,.002)*warm*(.36+1.3*grit+.78*relief);
  if(front||u<0.){
   finalColor=vec4(basalt,coverage*fragColor.a*(front?1.-edge:1.));
   return;
  }
 }
 vec2 p=fragTexCoord;
 float crossFlow=sin(p.y*1.83-age*.54+sin(p.x*6.3)*.48);
 float mid=1.-smoothstep(.22,.53,abs(p.x-.5));
 vec2 crustUV=vec2(p.x*.86+crossFlow*.043,p.y*.74-age*.058+crossFlow*.027);
 vec2 meltUV=vec2(p.x*.97-.03*cos(p.y*3.1-age*.69),p.y*.87-age*.108);
 vec3 crust=texture(texture0,crustUV).rgb;
 vec3 melt=texture(texture0,meltUV).rgb;
 float heat=smoothstep(.22,.74,melt.r);
 float pulse=.90+.10*sin(age*1.24+p.y*1.67+crossFlow);
 vec3 color=mix(crust,melt,heat*(.21+.33*mid));
 color*=.66+.34*mid;
 color+=vec3(.11,.033,.006)*heat*pulse;
 color=mix(color,vec3(.13,.063,.044),(1.-mid)*.21);
 color+=vec3(.10,.024,.002)*heat*(1.-edge)*pulse;
 // End the molten layer inside the opaque portion of the foreground lip.
 finalColor=vec4(mix(basalt,color,edge),smoothstep(.082,.096,1.-u)*fragColor.a);
}
)GLSL");
 if(IsShaderValid(lavaMaterial)&&lavaMaterial.id!=rlGetShaderIdDefault()){
  lavaClock=GetShaderLocation(lavaMaterial,"age");
  lavaRock=GetShaderLocation(lavaMaterial,"rock");
 }
}
inline bool beginLava(){
 if(lavaClock<0)return false;
 BeginShaderMode(lavaMaterial);
 SetShaderValue(lavaMaterial,lavaClock,&game.time,SHADER_UNIFORM_FLOAT);
 SetShaderValueTexture(lavaMaterial,lavaRock,channelWall);
 return true;
}
inline void canyonFace(const CanyonFace& face){std::array<Vector2,4> p;for(int i=0;i<4;i++){p[i]=projected(face.corners[i]);p[i].y+=face.depth[i];}textured(channelWall,p,face.from,0,face.to,1);}
inline int variant(const Prop& p){return Game::hash(int(std::round(p.pos.x*4))+p.type*131,int(std::round(p.pos.y*4))+53)%8;}
inline Rectangle source(const Prop& p){return {float((p.type-14)*360),float(variant(p)%4*460),360,460};}
inline Texture2D propTexture(const Prop& p,bool outline=false){return variant(p)>=4?(outline?extraSceneryEdge:extraScenery):(outline?sceneryEdge:scenery);}
inline Rectangle propUV(const Prop& p){
 const Rectangle s=source(p);
 const auto t=propTexture(p);
 return {s.x/t.width,s.y/t.height,s.width/t.width,s.height/t.height};
}
inline void drawProp(const Prop& p,bool outline,Color tint){
 const auto fit=caldera_tree_fit::mount(p,screen(p.pos));
 caldera_tree_fit::draw(fit,propTexture(p,outline),true,tint,propUV(p));
 if(!outline&&p.type==16&&steam.id){
  const int frame=(int(game.time*24)+variant(p)*9)%36;
  const auto at=fit.vertex(90,61);
  DrawTexturePro(steam,{float(frame%6*128),float(frame/6*128),128,128},{at.x-49*p.size,at.y,98*p.size,154*p.size},{0,0},0,Fade(WHITE,tint.a/255.f*.65f));
 }
}
inline bool propMask(const Prop& p,Vector2 cell){
 const int x=int(std::floor(cell.x*2)),y=int(std::floor(cell.y*2));
 if(x<0||x>=360||y<0||y>=460)return false;
 const Rectangle s=source(p);
 const auto& alpha=variant(p)>=4?extraSceneryAlpha:sceneryAlpha;
 const size_t index=size_t(int(s.y)+y)*SceneryWidth+int(s.x)+x;
 return index<alpha.size()&&alpha[index]>=160;
}
inline bool propContains(const Prop& p,Vector2 point){
 return propMask(p,caldera_tree_fit::mount(p,screen(p.pos)).local(point));
}
inline void drawPropContact(const Prop& prop){
 if(!caldera_tree_fit::supports(prop.type))return;
 const Vector2 base=screen(prop.pos);
 const float radius=95*prop.size;
 if(base.x+radius<0||base.x-radius>WorldW||base.y+radius<0||base.y-radius>WorldH)return;
 caldera_tree_fit::contact(caldera_tree_fit::mount(prop,base));
}
inline constexpr float BoundaryLow=MapWalkMin-.25f,BoundaryHigh=MapWalkMax+.25f;
struct Fault {V center;float length,width;int pattern;};
inline std::vector<Fault> faults;
inline Texture2D cracks{},chasms{};
struct RockPatch {
 static constexpr int cols=10,rows=7;
 struct Vertex {Vector2 offset,uv;};
 V center;
 float extent;
 std::array<Vertex,(cols+1)*(rows+1)> vertices;
};
inline std::vector<RockPatch> smallPatches,widePatches;
inline RockPatch makePatch(V center,float width,float height,float angle,int cell,bool wide,bool flip=false){
 // The painting is already isometric. Project only the elevation difference
 // onto its native aspect ratio, once, instead of stretching it on a tile.
 RockPatch patch{center,.5f*std::hypot(width,height)+48,{}};
 const float c=std::cos(angle),s=std::sin(angle);
 const float base=terrain_height::pixels(WorldLocation::Volcano,center);
 const int across=wide?2:3;
 int i=0;
 for(int y=0;y<=RockPatch::rows;++y)for(int x=0;x<=RockPatch::cols;++x){
  const float u=float(x)/RockPatch::cols,v=float(y)/RockPatch::rows;
  const float a=(u-.5f)*width,b=(v-.5f)*height,dx=a*c-b*s,dy=a*s+b*c;
  const V at=center+caldera_rifts::unproject(dx,dy);
  const float lift=terrain_height::pixels(WorldLocation::Volcano,at)-base;
  patch.vertices[i++]={{dx,dy-lift},{(cell%across+(flip?1-u:u))/across,(cell/across+v)*.5f}};
 }
 return patch;
}
inline void drawFaults(){
 auto draw=[](const std::vector<RockPatch>& patches,Texture2D atlas){
  if(!atlas.id)return;
  for(const auto& p:patches){
   const auto at=screen(p.center);const float radius=p.extent;
   if(at.x<-radius||at.x>WorldW+radius||at.y<-radius||at.y>WorldH+radius)continue;
   constexpr int stride=RockPatch::cols+1;
   rlSetTexture(atlas.id);rlBegin(RL_QUADS);rlColor4ub(255,255,255,255);
   for(int y=0;y<RockPatch::rows;++y)for(int x=0;x<RockPatch::cols;++x){
    for(int k:{0,stride,stride+1,1}){
     const auto& v=p.vertices[y*stride+x+k];
     rlTexCoord2f(v.uv.x,v.uv.y);rlVertex2f(at.x+v.offset.x,at.y+v.offset.y);
    }
   }
   rlEnd();rlSetTexture(0);
  }
 };
 draw(smallPatches,cracks);draw(widePatches,chasms);
}
// Measure inward from the irregular alpha contour of each ledge once on load.
// Dark shafts and hot seams stay legible even where the rim narrows to a point.
inline Texture2D faultMaterial(const char* path,bool chasm){
 Image im=LoadImage(path);
 if(!im.data)return {};
 ImageFormat(&im,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 auto* px=static_cast<Color*>(im.data);
 const int w=im.width,h=im.height;
 std::vector<unsigned char> dist(w*h,180);
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  const int i=y*w+x;
  if(px[i].a<68||!x||!y||x==w-1||y==h-1)dist[i]=0;
  else dist[i]=static_cast<unsigned char>(std::min({180,dist[i-1]+3,dist[i-w]+3,
                                                    dist[i-w-1]+4,dist[i-w+1]+4}));
 }
 for(int y=h-2;y>0;y--)for(int x=w-2;x>0;x--){
  const int i=y*w+x;
  dist[i]=static_cast<unsigned char>(std::min({int(dist[i]),dist[i+1]+3,dist[i+w]+3,
                                              dist[i+w+1]+4,dist[i+w-1]+4}));
  Color& c=px[i];
  if(!c.a)continue;
  const float d=dist[i]/(chasm?105.f:56.f);
  const float t=std::min(1.f,d);
  const float inner=t*t*(3-2*t);
  const float pit=std::clamp((48.f-c.g)/28.f,0.f,1.f);
  const float ember=std::clamp((c.r-c.g-38.f)/52.f,0.f,1.f);
  const float retain=std::max(pit,ember)*std::min(1.f,d*4);
  const float weight=std::max(inner,retain);
  c.a=static_cast<unsigned char>(c.a*(.035f+.965f*weight));
  c.r=static_cast<unsigned char>(c.r*(.81f+.19f*weight));
  c.g=static_cast<unsigned char>(c.g*(.88f+.12f*weight));
  c.b=static_cast<unsigned char>(c.b*(.94f+.06f*weight));
 }
 auto tex=LoadTextureFromImage(im);UnloadImage(im);
 return tex;
}
inline void prepareFaults(){
 faults.clear();smallPatches.clear();widePatches.clear();
 cracks=faultMaterial("assets/media/kaldera-pekniecia/faults.png",false);
 chasms=faultMaterial("assets/media/kaldera-rozpadliny/rifts.png",true);
 for(auto tex:{cracks,chasms})if(tex.id)SetTextureFilter(tex,TEXTURE_FILTER_BILINEAR);
 for(auto site:caldera_rifts::sites)
  widePatches.push_back(makePatch(site.center,384*site.scale,256*site.scale,0,site.shape,true,site.mirror));
 if(!cracks.id)return;
 for(int i=6;i<MapSize-4;i+=11)for(int j=6;j<MapSize-4;j+=11){
  const auto noise=[&](int k){return (Game::hash(i+k*247,j+k*113)%1000)*.001f;};
  const V p{i+noise(1)*6-3,j+noise(2)*6-3};
  const float a=1.1f+noise(3)*2.1f,b=a*(.46f+.52f*noise(4)),r=std::hypot(a,b);
  if(p.x-r<=BoundaryLow||p.y-r<=BoundaryLow||p.x+r>=BoundaryHigh||p.y+r>=BoundaryHigh||
     length(p-VolcanoBossHome)<5+r||volcano_roads::distanceTo(p)<1.6f+.74f*r)continue;
  bool clear=true;
  for(int river=0;river<2;river++)for(float t:{-r,-r*.5f,0.f,r*.5f,r})
   if(std::abs(p.x-lavaCenter(river,p.y+t))<3.6f+std::sqrt(std::max(0.f,r*r-t*t)))clear=false;
  if(!clear||caldera_rifts::blocked(p,r+.7f))continue;
  const float side=92*a;
  const int k=Game::hash(i+997,j+67)%6;
  smallPatches.push_back(makePatch(p,side,side,noise(5)*PI*2,k,false));
  faults.push_back({p,2*a,2*a,k});
 }
}
inline bool solidBasalt=false;
inline std::array<int,4> boundarySides{};
inline std::vector<CanyonFace> abyssFaces,abyssFalls;
inline std::vector<std::array<V,4>> abyssLips;
inline void prepareAbyss(){
 // Painted 2D cliff strips drop below the platform. Their lower alpha fades
 // into the distant caldera; there is no raised wall or line of boulders.
 const float low=BoundaryLow,high=BoundaryHigh;
 const V corners[]={{low,low},{low,high},{high,high},{high,low},{low,low}};
 const V outward[]={{-1,0},{0,1},{1,0},{0,-1}};
 const int segments=int(std::ceil((high-low)/1.2f));boundarySides={};
 abyssFaces.clear();abyssLips.clear();abyssFalls.clear();abyssFaces.reserve(segments*4);abyssLips.reserve(segments*4);
 auto depth=[&](int side,int n){int vertex=(side*segments+n)%(segments*4);return 480.f+45*std::sin(vertex*.41f)+float(Game::hash(vertex+87,72)%70);};
 for(int side=0;side<4;side++)for(int n=0;n<segments;n++){
  V a=corners[side]+(corners[side+1]-corners[side])*(float(n)/segments);
  V b=corners[side]+(corners[side+1]-corners[side])*(float(n+1)/segments);
  float jagA=.16f+float(Game::hash(n+51,side+810)%24)*.01f,jagB=.16f+float(Game::hash(n+52,side+810)%24)*.01f;
  V rimA=a+outward[side]*jagA,rimB=b+outward[side]*jagB;
  V spreadA=outward[side]*.7f,spreadB=spreadA;
  // Adjacent sides share their complete corner, including its lower point.
  // This closes the seam all the way down into the mist.
  if(n==0){V cornerOut=outward[side]+outward[(side+3)%4];rimA=a+cornerOut*.25f;spreadA=cornerOut*.35f;}
  if(n==segments-1){V cornerOut=outward[side]+outward[(side+1)%4];rimB=b+cornerOut*.25f;spreadB=cornerOut*.35f;}
  abyssLips.push_back({a,rimA,rimB,b});boundarySides[side]++;
  abyssFaces.push_back({{{rimA,rimA+spreadA,rimB+spreadB,rimB}},{{0,depth(side,n),depth(side,n+1),0}},n*.19f,(n+1)*.19f});
 }
 for(int river=0;river<2;river++)for(int edge=0;edge<2;edge++){
  float y=edge?high:low;V out{0,edge?1.f:-1.f},a{lavaCenter(river,y)-1.6f,y},b{lavaCenter(river,y)+1.6f,y};
  abyssFalls.push_back({{{a,a+out*.7f,b+out*.7f,b}},{{VolcanoRiverDepth,540,540,VolcanoRiverDepth}},0,1});
 }
}
inline void bakeBoundary(){for(size_t n=0;n<abyssLips.size();n++)groundQuad(tiles,abyssLips[n],n*.23f,0,(n+1)*.23f,.2f);}
inline void drawAbyssFaces(Texture2D texture,const std::vector<CanyonFace>& faces,bool fall=false){
 rlSetTexture(texture.id);rlBegin(RL_QUADS);
 for(const auto& f:faces){std::array<Vector2,4> p;float left=1e9f,right=-1e9f,top=1e9f,bottom=-1e9f;
  for(int i=0;i<4;i++){p[i]=screen(f.corners[i]);p[i].y+=f.depth[i];left=std::min(left,p[i].x);right=std::max(right,p[i].x);top=std::min(top,p[i].y);bottom=std::max(bottom,p[i].y);}
  if(right<0||left>WorldW||bottom<0||top>WorldH)continue;
  const Vector2 uv[]={{f.from,0},{f.from,1},{f.to,1},{f.to,0}};
  bool flip=(p[1].x-p[0].x)*(p[2].y-p[0].y)-(p[1].y-p[0].y)*(p[2].x-p[0].x)>0;const int normal[]={0,1,2,3},reverse[]={0,3,2,1};
  for(int k=0;k<4;k++){int i=flip?reverse[k]:normal[k];unsigned char alpha=fall&&(i==1||i==2)?0:255;rlColor4ub(255,255,255,alpha);rlTexCoord2f(uv[i].x,uv[i].y);rlVertex2f(p[i].x,p[i].y);}
 }rlEnd();rlSetTexture(0);
}
#include "volcano_road_art.hpp"
inline void make(){
 varkhor_seal::load();
 eruptionFlame=LoadTexture("assets/media/iskry-kniei/plomien.png");
 if(eruptionFlame.id){
  GenTextureMipmaps(&eruptionFlame);SetTextureFilter(eruptionFlame,TEXTURE_FILTER_TRILINEAR);
  eruptionShader=LoadShader(nullptr,"assets/shaders/wybuch-varkhora.fs");
  if(IsShaderValid(eruptionShader)&&eruptionShader.id!=rlGetShaderIdDefault())
   eruptionLoc=GetShaderLocation(eruptionShader,"eruption");
 }
 if(terrain.id)return;
 portalFrame=LoadTexture("assets/volcano/portal-frame.png");portalOutline=sprite_outline::loadWhite("assets/volcano/portal-outline.png");
 desertPortalFrame=LoadTexture("assets/sprites/desert-portal-frame.png");desertPortalOutline=sprite_outline::loadWhite("assets/sprites/desert-portal-outline.png");
 portalAperture=LoadTexture("assets/volcano/portal-aperture.png");desertPortalAperture=LoadTexture("assets/sprites/desert-portal-aperture.png");
 for(auto t:{portalFrame,portalLoop,portalOutline,desertPortalFrame,desertPortalOutline,portalAperture,desertPortalAperture})if(t.id)SetTextureFilter(t,TEXTURE_FILTER_BILINEAR);
 ridgeGateFrame=LoadTexture("assets/media/niebo-grani/brama.png");ridgeGateOutline=sprite_outline::loadWhite("assets/media/niebo-grani/obrys.png");
 ridgeAperture=LoadTexture("assets/media/niebo-grani/otwor.png");thresholdGlow=LoadTexture("assets/media/niebo-grani/poswiata.png");
 for(auto tex:{ridgeGateFrame,ridgeGateOutline,ridgeAperture,thresholdGlow})if(tex.id)SetTextureFilter(tex,TEXTURE_FILTER_BILINEAR);
 portalClip=LoadShader(nullptr,"assets/shaders/brama-eldrina.fs");
 portalClock=GetShaderLocation(portalClip,"moment");portalOpening=GetShaderLocation(portalClip,"opening");portalLight=GetShaderLocation(portalClip,"tintLight");
 portalValley=GetShaderLocation(portalClip,"valley");portalEye=GetShaderLocation(portalClip,"eye");
 if(portalClock<0||!portalAperture.id||!desertPortalAperture.id||!ridgeAperture.id){
  portalLoop=LoadTexture("assets/volcano/portal-loop.png");
  if(portalLoop.id)SetTextureFilter(portalLoop,TEXTURE_FILTER_BILINEAR);
 }
 auto loadPortalMask=[](const char* path,std::vector<unsigned char>& target){
  Image mask=LoadImage(path);
  if(mask.data&&mask.width==360&&mask.height==460){
   Color* pixels=LoadImageColors(mask);target.resize(mask.width*mask.height);
   for(size_t i=0;i<target.size();i++)target[i]=pixels[i].r>=160;
   UnloadImageColors(pixels);
  }
  if(mask.data)UnloadImage(mask);
 };
 loadPortalMask("assets/volcano/portal-mask.png",portalMask);
 loadPortalMask("assets/media/niebo-grani/trafienie.png",ridgePortalMask);
 loadPortalMask("assets/sprites/desert-portal-mask.png",desertPortalMask);
 // Picking and rendering must see the same page. Decode it once and
 // retain only alpha on the CPU after submitting the colour texture.
 auto loadScenery=[](const char* path,std::vector<unsigned char>& alpha)->Texture2D{
  alpha.clear();
  Image sheet=LoadImage(path);
  if(!sheet.data)return {};
  if(sheet.width!=SceneryWidth||sheet.height!=SceneryHeight){UnloadImage(sheet);return {};}
  ImageFormat(&sheet,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const Texture2D texture=LoadTextureFromImage(sheet);
  if(texture.id){
   const auto* pixels=static_cast<const Color*>(sheet.data);
   alpha.resize(sheet.width*sheet.height);
   for(size_t i=0;i<alpha.size();++i)alpha[i]=pixels[i].a;
  }
  UnloadImage(sheet);
  return texture;
 };
 tiles=terrain_paint::load("caldera-ground.png",true);
 solidBasalt=tiles.id!=0;
 if(!solidBasalt)tiles=LoadTexture("assets/volcano/ground.png");
 scenery=loadScenery("assets/volcano/scenery.png",sceneryAlpha);
 macro=solidBasalt?Texture2D{}:LoadTexture("assets/volcano/macro.png");
 road=terrain_paint::load("caldera-path.png",true);
 if(!road.id)road=LoadTexture("assets/volcano/road.png");
 bridge=LoadTexture("assets/volcano/bridge.png");
 steam=LoadTexture("assets/volcano/steam-flow.png");
 channelWall=LoadTexture("assets/volcano/channel-wall.png");SetTextureFilter(channelWall,TEXTURE_FILTER_BILINEAR);SetTextureWrap(channelWall,TEXTURE_WRAP_REPEAT);
 extraScenery=loadScenery("assets/volcano/scenery-extra.png",extraSceneryAlpha);
 {
  std::vector<unsigned char> coverage;
  sceneryEdge=sprite_outline::loadWhite("assets/volcano/scenery-edge.png",&coverage);
  extraSceneryEdge=sprite_outline::loadWhite("assets/volcano/scenery-extra-edge.png",&coverage,sceneryEdge);
 }
 SetTextureFilter(extraScenery,TEXTURE_FILTER_BILINEAR);SetTextureFilter(extraSceneryEdge,TEXTURE_FILTER_BILINEAR);
 // The distant panorama covers the viewport. Keep the sky underlay for
 // transparent and missing panoramas, including older asset sets.
 bool solidPanorama=false;
 abyssCliff=terrain_paint::load("caldera-cliff.png");
 abyssDistance=terrain_paint::load("caldera-distance.png",false,&solidPanorama);
 if(!solidPanorama)sky=LoadTexture("assets/volcano/sky.png");
 if(!abyssCliff.id)abyssCliff=LoadTexture("assets/volcano/abyss-cliff.png");
 if(!abyssDistance.id)abyssDistance=LoadTexture("assets/volcano/abyss-distance.png");
 SetTextureFilter(abyssCliff,TEXTURE_FILTER_BILINEAR);
 rlTextureParameters(abyssCliff.id,RL_TEXTURE_WRAP_S,RL_TEXTURE_WRAP_REPEAT);
 rlTextureParameters(abyssCliff.id,RL_TEXTURE_WRAP_T,RL_TEXTURE_WRAP_CLAMP);
 SetTextureFilter(abyssDistance,TEXTURE_FILTER_BILINEAR);prepareAbyss();
 lava=LoadTexture("assets/media/realm-fluids-20261114/lava-crust.png");
 if(!lava.id)lava=LoadTexture("assets/volcano/lava-surface.png");
 if(lava.id){SetTextureFilter(lava,TEXTURE_FILTER_BILINEAR);SetTextureWrap(lava,TEXTURE_WRAP_REPEAT);}
 initLavaMaterial();
 if(lavaClock<0)bank=LoadTexture("assets/volcano/bank.png");
 for(Texture2D t:{tiles,scenery,sceneryEdge,sky,macro,road,bank,bridge,steam})if(t.id)SetTextureFilter(t,TEXTURE_FILTER_BILINEAR);
 for(Texture2D t:{tiles,road,bank,bridge})if(t.id)SetTextureWrap(t,TEXTURE_WRAP_REPEAT);
 initBridgeBlend();
 prepareFaults();
 terrain=render_targets::colorOnly(TerrainCacheWidth,TerrainCacheHeight);BeginTextureMode(terrain);ClearBackground(BLANK);BeginMode2D({{0,0},{0,0},0,TerrainBakeScale});
 // Feathered road/dust layers must preserve opaque basalt underneath. The
 // default alpha blend squares coverage and punches translucent holes in the
 // cache, exposing the distant backdrop as streaks along raised road edges.
 rlSetBlendFactorsSeparate(RL_SRC_ALPHA,RL_ONE_MINUS_SRC_ALPHA,RL_ONE,RL_ONE_MINUS_SRC_ALPHA,RL_FUNC_ADD,RL_FUNC_ADD);BeginBlendMode(BLEND_CUSTOM_SEPARATE);
 // The surface ends at its actual cliff edge. Transparent surroundings reveal
 // the panorama and the deep faces underneath, instead of continuing the land.
 std::array<V,4> land={V{BoundaryLow,BoundaryLow},V{BoundaryLow,BoundaryHigh},V{BoundaryHigh,BoundaryHigh},V{BoundaryHigh,BoundaryLow}};
 groundQuad(tiles,land,BoundaryLow/5,BoundaryLow/5,BoundaryHigh/5,BoundaryHigh/5);
 if(!solidBasalt)groundQuad(macro,land);
 bakeRoad();
 lavaStrips.reserve(VolcanoRiverSegments*2);canyonFronts.reserve(VolcanoRiverSegments*2);
 for(int river=0;river<2;river++)for(int segment=0;segment<VolcanoRiverSegments;segment++){
  float y=std::max(BoundaryLow,VolcanoRiverStart+segment*.5f),z=std::min(BoundaryHigh,VolcanoRiverStart+(segment+1)*.5f);if(z<=y)continue;
  V a{lavaCenter(river,y),y},b{lavaCenter(river,z),z};
  if(lavaClock<0)groundQuad(bank,{{a+V{-3.5f,0},a+V{3.5f,0},b+V{3.5f,0},b+V{-3.5f,0}}},y/4,0,z/4,1);
  const V half{LavaHalfWidth,0};
  std::array<V,4> strip={{a-half,b-half,b+half,a+half}};
  lavaStrips.push_back({strip,y/4,z/4});
  CanyonFace far{{{a+V{-2.3f,0},strip[0],strip[1],b+V{-2.3f,0}}},{{0,VolcanoRiverDepth,VolcanoRiverDepth,0}},y/2,z/2};
  if(lavaClock<0){
   canyonFace(far);
   canyonFronts.push_back({{{a+V{2.3f,0},strip[3],strip[2],b+V{2.3f,0}}},{{0,VolcanoRiverDepth,VolcanoRiverDepth,0}},y/2,z/2});
  }else{
   // A vertical front face projects edge-on at some bends and reverses
   // winding at others. Seat the exposed shelf on the outer quarter of the
   // floor, sharing the same vertices and longitudinal UVs as the current.
   const V inset{LavaHalfWidth*.5f,0};
   constexpr float h=VolcanoRiverDepth;
   canyonFronts.push_back({{{strip[3],strip[3]-inset,strip[2]-inset,strip[2]}},{{h,h,h,h}},y/2,z/2});
  }
 }
 bakeBoundary();
 EndBlendMode();EndMode2D();EndTextureMode();SetTextureFilter(terrain.texture,TEXTURE_FILTER_BILINEAR);
 // The baked land owns all these layers from now on. Live lava, cliffs
 // and the bridge use their own textures.
 for(Texture2D* layer:{&tiles,&road,&macro,&bank})if(layer->id){UnloadTexture(*layer);*layer={};}
 terrain_surface::prepare(WorldLocation::Volcano,terrain);
 minimap=terrain_masks::Field.bake([](V p){
  if(std::min({p.x-BoundaryLow,p.y-BoundaryLow,BoundaryHigh-p.x,BoundaryHigh-p.y})<1.f)return rgb(157,131,108);
  return caldera_rifts::blocked(p)?rgb(28,21,24):volcanoLava(p)?rgb(218,96,46):
         volcano_roads::distanceTo(p)<1.4f?rgb(158,134,126):rgb(75,65,79);
 });
}
inline void prop(int type,float x,float y){if(scenery.id)DrawTexturePro(scenery,{float((type-14)*360),0,360,460},{x-90,y-208,180,230},{0,0},0,WHITE);}
inline void backdrop(){
 if(sky.id)DrawTexturePro(sky,backdropCrop(sky),{0,0,float(WorldW),float(WorldH)},{0,0},0,WHITE);
 terrain_paint::drawPanorama(abyssDistance);
 drawAbyssFaces(abyssCliff,abyssFaces);
 const bool animated=beginLava();
 drawAbyssFaces(lava,abyssFalls,true);
 if(animated)EndShaderMode();
}
inline void flow(bool ambience=true){
 struct Visible {std::array<Vector2,4> points;float from,to;};std::array<Visible,VolcanoRiverSegments*2> visible{};int count=0;
 for(const auto& strip:lavaStrips){std::array<Vector2,4> p;float left=1e9f,right=-1e9f,top=1e9f,bottom=-1e9f;for(int i=0;i<4;i++){p[i]=screen(strip.corners[i]);p[i].y+=VolcanoRiverDepth;left=std::min(left,p[i].x);right=std::max(right,p[i].x);top=std::min(top,p[i].y);bottom=std::max(bottom,p[i].y);}if(right<0||left>WorldW+28||bottom<0||top>WorldH+52)continue;visible[count++]={p,strip.from,strip.to};}
 if(count){
  const bool animated=beginLava();
  rlSetTexture(lava.id);rlBegin(RL_QUADS);rlColor4ub(255,255,255,255);
  for(int n=0;n<count;n++){
   const auto& q=visible[n];
   if(animated){
    // Far rim lies .7 world units above the submerged foot of the wall.
    const auto vertex=[&](int i,float u){
     rlTexCoord2f(u,i?q.to:q.from);
     rlVertex2f(q.points[i].x+28*u,q.points[i].y+(14+VolcanoRiverDepth)*u);
    };
    vertex(0,-1);vertex(1,-1);vertex(1,0);vertex(0,0);
   }
   const Vector2 uv[]={{0,q.from},{0,q.to},{1,q.to},{1,q.from}};
   for(int i=0;i<4;i++){rlTexCoord2f(uv[i].x,uv[i].y);rlVertex2f(q.points[i].x,q.points[i].y);}}
  rlEnd();rlSetTexture(0);
  if(animated)EndShaderMode();
 }
 // The near bank and bridge decks still occlude low parts of the spray.
 if(ambience)caldera_magma::drawSpray();
 // Foreground canyon faces occlude the lower molten surface. One texture batch,
 // precomputed geometry, no per-frame allocations, extra render target or I/O.
 const bool molten=beginLava();
 rlSetTexture(molten?lava.id:channelWall.id);rlBegin(RL_QUADS);rlColor4ub(255,255,255,255);
 for(const auto& face:canyonFronts){std::array<Vector2,4> p;float left=1e9f,right=-1e9f,top=1e9f,bottom=-1e9f;
  for(int i=0;i<4;i++){p[i]=screen(face.corners[i]);p[i].y+=face.depth[i];left=std::min(left,p[i].x);right=std::max(right,p[i].x);top=std::min(top,p[i].y);bottom=std::max(bottom,p[i].y);}if(right<0||left>WorldW||bottom<0||top>WorldH)continue;
  const Vector2 uv[]={{face.from,0},{face.from,1},{face.to,1},{face.to,0}};
  const bool flip=(p[1].x-p[0].x)*(p[2].y-p[0].y)-(p[1].y-p[0].y)*(p[2].x-p[0].x)>0;const int normal[]={0,1,2,3},reverse[]={0,3,2,1};
  for(int k=0;k<4;k++){
   int i=flip?reverse[k]:normal[k];
   if(molten)rlTexCoord2f(2-uv[i].y,uv[i].x*.5f);
   else rlTexCoord2f(uv[i].x,uv[i].y);
   rlVertex2f(p[i].x,p[i].y);
  }
 }rlEnd();rlSetTexture(0);
 if(molten)EndShaderMode();
 // The deck spans the channel, then feathers into the baked road on each bank.
 const bool blended=IsShaderValid(bridgeBlend);
 if(blended)BeginShaderMode(bridgeBlend);
 for(int index=0;index<int(VolcanoBridges.size());index++){
  const auto deck=bridgeDeck(index);
  std::array<Vector2,4> points{};
  for(int corner=0;corner<4;corner++)points[corner]=screen(deck[corner]);
  if(points[3].x<0||points[1].x>WorldW||points[2].y<0||points[0].y>WorldH)continue;
  // The river bends below the road. Place the abutments at the downstream
  // edge, not the centreline of the road, and anchor their feet at lava depth.
  if(blended){
   const float y=deck[1].y;
   const float x=lavaCenter(VolcanoBridgeRivers[index],y);
   const auto a=screen({x-2.4f,y}),b=screen({x+2.4f,y});
   const Vector2 left{a.x,a.y+VolcanoRiverDepth},right{b.x,b.y+VolcanoRiverDepth};
   textured(bridge,{{a,left,right,b}},0,2,1,3);
  }
  textured(bridge,points,0,0,2,1);
 }
 if(blended)EndShaderMode();
 if(!ambience)return;
 for(int n=0;n<20*graphicsQuality.detail().particlePercent/100;n++){float x=std::fmod(n*191.f+game.time*(5+n%3),float(WorldW)),y=std::fmod(n*119.f-game.time*14+WorldH*100,float(WorldH));ellipse(x,y,1.2f,2.5f,Fade(rgb(255,177,99),.2f+.15f*std::sin(n+game.time*2)));}
}
inline void varkhorCracks(V center,float reach,float progress,float visibility,float seed){
 const Color crust=rgb(45,26,26),ember=rgb(236,94,36),hot=rgb(255,193,98);
 for(int i=0;i<7;++i){
  const float angle=i*2*PI/7+.35f+seed+.17f*std::sin(i*3.8f);
  const V along{std::cos(angle),std::sin(angle)},across{-along.y,along.x};
  const float length=reach*(.18f+progress*(.55f+.20f*std::cos(i*2.8f)));
  const auto point=[&](float distance,float bend){return screen(center+along*(length*distance)+across*bend);};
  const Vector2 a=point(.10f,0),b=point(.47f,length*.13f),c=point(.72f,-length*.075f),d=point(1,0);
  const float edge=visibility*(.62f+.30f*std::cos(i*1.7f));
  DrawLineEx(a,b,5.4f,Fade(crust,edge));
  DrawLineEx(b,c,3.6f,Fade(crust,edge));
  DrawLineEx(c,d,2.25f,Fade(crust,edge));
  DrawLineEx(a,b,1.9f,Fade(hot,edge*progress));
  DrawLineEx(b,c,1.35f,Fade(ember,edge*progress));
  DrawLineEx(c,d,.83f,Fade(ember,edge*progress*.9f));
  DrawLineEx(b,point(.71f,length*.29f),1.1f,Fade(ember,edge*progress*.74f));
 }
}

inline void varkhorDebris(V center,float reach,float phase,int pieces,float seed){
 const float ease=1-(1-phase)*(1-phase);
 const float fade=(1-phase)*(.85f+.15f*ease);
 for(int i=0;i<pieces;++i){
  const float angle=i*2.399963f+seed;
  const V direction{std::cos(angle),std::sin(angle)};
  const float travel=(.15f+ease*(.55f+.41f*((i*7)%13)/12.f))*reach;
  const float flight=4*phase*(1-phase)*(15+(i*13)%43);
  auto p=screen(center+direction*travel);
  p.y-=flight;
  const float size=(1.2f+.62f*(i%6))*(1-.24f*phase);
  const float spin=angle+7.f*phase;
  const Vector2 axis{std::cos(spin)*size,std::sin(spin)*size};
  const Vector2 left{p.x-axis.x*.75f-axis.y*.86f,p.y-axis.y*.75f+axis.x*.86f};
  const Vector2 tip{p.x+axis.x*1.30f,p.y+axis.y*1.30f};
  const Vector2 right{p.x-axis.x*.82f+axis.y*.56f,p.y-axis.y*.82f-axis.x*.56f};
  DrawTriangle(left,tip,right,Fade(rgb(72,61,61),fade));
  DrawLineEx(left,tip,1.15f,Fade(i%3==0?rgb(255,148,71):rgb(155,126,105),fade));
  if(i%3==0)DrawLineEx({p.x-direction.x*5,p.y-direction.y*2+5},p,1.15f,Fade(rgb(238,93,34),fade*.86f));
 }
}

inline void varkhorSlams(){
 for(const auto& e:game.enemies){
  if(e.type!=VolcanoBossType||!e.alive||e.eruptionWindup>0||game.volcanoSpecialPose(e)>=0||
     (e.windup<=0&&e.strike<=0))continue;
  const auto p=screen(e.pos);
  if(p.x<-132||p.x>WorldW+132||p.y<-80||p.y>WorldH+80)continue;
  if(e.windup>0){
   const float t=1-e.windup/meleeWindup(e.type);
   const float weight=enemy_death::ease(t);
   terrain_surface::ring(e.pos,LargeBossMeleeReach,Fade(rgb(248,163,85),.30f+.56f*weight));
   varkhorCracks(e.pos,LargeBossMeleeReach,.35f+.5f*weight,.35f*weight,e.animation.facingAngle);
  }else{
   const float phase=std::clamp(1-e.strike/meleeRecovery(e.type),0.f,1.f);
   const float wave=1-(1-phase)*(1-phase);
   terrain_surface::ring(e.pos,LargeBossMeleeReach*(.24f+.76f*wave),Fade(rgb(255,217,145),.90f*(1-phase)));
   varkhorCracks(e.pos,LargeBossMeleeReach,1,.86f*(1-phase),e.animation.facingAngle);
   varkhorDebris(e.pos,LargeBossMeleeReach*.84f,phase,18,e.animation.facingAngle);
  }
 }
}
inline void groundAttacks(){
 if(game.inVolcano()){
  const auto p=screen(VolcanoBossHome);
  if(p.x>-215&&p.x<WorldW+215&&p.y>-145&&p.y<WorldH+145){
   const float heat=game.volcanoBossDead?.08f:.46f+.26f*std::sin(game.time*2.3f)+(game.fissures.empty()?0.f:.27f);
   constexpr float radius=VolcanoSealRadius;
   if(!varkhor_seal::draw(VolcanoBossHome,radius,-1,heat,0,1))
    terrain_surface::ring(VolcanoBossHome,radius,rgb(190,116,69));
  }
 }
 varkhorSlams();
 for(const auto& f:game.fissures){
  Vector2 p=screen(f.pos);
  if(p.x<-115||p.x>WorldW+115||p.y<-70||p.y>WorldH+80)continue;
  float t=std::clamp(f.age/f.delay,0.f,1.f);
  float fade=f.struck?1-std::clamp((f.age-f.delay)/.65f,0.f,1.f):1.f;
  const float ignite=sun_wind::at(sun_wind::fracture,t);
  const float seed=std::fmod(f.pos.x*.61f+f.pos.y*.44f,2*PI);
  if(varkhor_seal::draw(f.pos,VarkhorFissureReach,t,ignite,seed,fade))continue;
  ellipse(p.x,p.y,36+24*ignite,14+12*ignite,Fade(rgb(126,46,34),(.14f+.22f*ignite)*fade));
  terrain_surface::ring(f.pos,VarkhorFissureReach,Fade(rgb(255,168,85),(.57f+.39f*ignite)*fade));
  terrain_surface::ring(f.pos,VarkhorFissureReach*(.21f+.73f*ignite),Fade(rgb(255,224,151),.62f*ignite*fade));
  varkhorCracks(f.pos,VarkhorFissureReach,t,(.40f+.60f*ignite)*fade,f.pos.x*.61f+f.pos.y*.44f);
 }
}
inline void eruptionJet(Vector2 p,float t,float seed){
 const auto motion=ember_curves::at(t);
 const float burst=sun_wind::at(sun_wind::emberJet,t);
 const float heat=motion.heat*(.81f+.19f*burst);
 if(heat<=0)return;
 // The mouth of the vent keeps its width as the jet clears it.
 intro_art::glow(p.x,p.y,79,31,Fade(rgb(250,61,13),.68f*heat));
 intro_art::glow(p.x,p.y-4,46,16,Fade(rgb(255,172,26),.8f*heat));
 // The ground stays hot after the column breaks into rising ribbons.
 for(int i=0;i<11;++i){
  const float a=i*2.4f+seed,r=9+(i*19%34);
  const Vector2 foot{p.x+r*std::cos(a),p.y+.34f*r*std::sin(a)};
  const Vector2 tip{foot.x+(7+15*burst)*std::cos(a+.12f),foot.y+5*std::sin(a)};
  combat_markers::strokeLine(foot,tip,2.4f,Fade(rgb(252,94,12),heat*.84f));
  combat_markers::strokeLine(foot,tip,1,Fade(rgb(255,215,95),burst));
 }
 const Vector2 phase{t,seed};
 BeginShaderMode(eruptionShader);
 SetShaderValue(eruptionShader,eruptionLoc,&phase,SHADER_UNIFORM_VEC2);
 auto jet=[&](float x,float y,float width,float height,float angle,bool flip,float a){
  const Rectangle uv{0,0,(flip?-1.f:1.f)*eruptionFlame.width,float(eruptionFlame.height)};
  DrawTexturePro(eruptionFlame,uv,{x,y,width,height},{width*.5f,height*.945f},angle,Fade(WHITE,a));
 };
 for(int i:{-1,1}){
  const float offset=.09f+.052f*std::sin(seed+4*i);
  const auto branch=ember_curves::at(std::clamp((t-offset)*1.22f,0.f,1.f));
  const float alpha=branch.heat*std::clamp((t-offset)*14,0.f,1.f);
  if(alpha>0)jet(p.x+19*i,p.y+4,(56+10*burst)*branch.width,(102+16*i)*branch.height,(26-11*burst)*i,i>0,alpha*.92f);
 }
 jet(p.x,p.y+3,111*motion.width,(151+29*burst)*motion.height,5*std::sin(seed+4*t),std::cos(seed)<0,heat);
 for(int i:{-1,1}){
  const float kick=sun_wind::at(sun_wind::emberJet,(t-.13f+.062f*i)*1.28f);
  if(kick>0)jet(p.x+29*i,p.y+7,25+14*kick,(55+21*std::cos(seed+i))*kick,34*i,i<0,kick*.86f);
 }
 EndShaderMode();
 // The smaller incandescent fragments rise on different ballistic paths.
 for(int i=0;i<27;i++){
  const float a=seed+2.4f*i,s=std::sin(a);
  const float u=t*(1.12f+.07f*(i%6))-.033f*(i%8);
  if(u<=0||u>=1)continue;
  const float height=(45+19*(i%7))*(1-.38f*std::abs(s));
  const Vector2 at{p.x+s*(9+64*u),p.y+9*std::cos(a)-4*height*u*(1-u)};
  const float glow=std::sin(PI*u)*heat;
  const Vector2 trail{s*3,11*(2*u-1)};
  combat_markers::strokeLine(at-trail,at,1.65f,Fade(rgb(255,114,25),glow*.92f));
  DrawCircleV(at,.85f+.38f*(i%3),Fade(rgb(255,237,147),glow));
 }
}
inline void eruptionPlumes(){
 for(const auto& f:game.fissures){
  if(!f.struck)continue;
  Vector2 p=screen(f.pos);
  if(p.x<-130||p.x>WorldW+130||p.y<-45||p.y>WorldH+200)continue;
  float phase=std::clamp((f.age-f.delay)/.65f,0.f,1.f);
  const float fade=1-phase,seed=f.pos.x*.61f+f.pos.y*.44f;
  const float flare=std::clamp(1-phase*4.8f,0.f,1.f);
  if(flare>0)DrawCircleGradient(int(p.x),int(p.y-8),22+31*phase,Fade(rgb(255,180,75),flare*.73f),BLANK);
  const auto clip=caldera_attack_art::Clip::Eruption;
  if(eruptionLoc>=0)eruptionJet(p,phase,seed);
  else if(caldera_attack_art::draw(clip,p,{163,190},0,phase,1,{.5f,.83f})){
   for(float side:{-1.f,1.f}){
    const Vector2 lip{p.x+side*(12+11*phase),p.y+side*4};
    caldera_attack_art::draw(clip,lip,{78,112},side*20,std::min(1.f,phase*1.30f),.50f,{.5f,.83f});
   }
  }else for(int i=0;i<5;i++){
   const float offset=(i-2)*13;
   line(p.x+offset,p.y+std::abs(offset)*.18f,p.x+offset*.8f,p.y-(35+22*std::sin(i+2))*fade,
        Fade(rgb(255,184,87),fade),5*fade+1);
  }
  varkhorDebris(f.pos,VarkhorFissureReach,phase,22,seed);
 }
}
inline const Enemy* cinderOwner(const CinderBolt& b){
 for(const auto& e:game.enemies)if(e.id==b.owner)return &e;
 return nullptr;
}
inline Vector2 cinderScreen(V world){
 // Keep continuous flight between the renderer's world-anchored pixel rows.
 const auto foot=screen(world);
 const double x=(double(world.x)-world.y)*40*renderScale;
 const double y=((double(world.x)+world.y)*20-(flatGroundProjection?0:terrain_height::pixels(game.location,world)))*renderScale;
 return {foot.x+float((x-std::round(x))/renderScale),foot.y+float((y-std::round(y))/renderScale)};
}
inline constexpr float CinderChestHeight=39.f;
inline Vector2 cinderHeightOffset(Vector2 muzzle,float weight){
 return {muzzle.x*weight,(muzzle.y+CinderChestHeight)*weight-CinderChestHeight};
}
inline Vector2 wraithOrb(V point,float facing,float weight){
 const auto p=cinderScreen(point);
 const auto muzzle=wraith_death_art::releaseAtHeading(facing);
 return {p.x+muzzle.x*weight,p.y-35.f+(muzzle.y+35.f)*weight};
}
inline Vector2 boltAnchor(const CinderBolt& b,const Enemy* owner){
 Vector2 p=cinderScreen(b.pos);
 if(owner&&owner->type==AshWraithType){
  return wraithOrb(b.pos,b.castFacing,std::clamp(1.f-b.flown()/2.8f,0.f,1.f));
 }
 if((!owner||owner->type!=FireImpType)&&b.aimRange<=0){p.y-=35;return p;}
 // The muzzle and target were fixed at release. Offset decays linearly
 // with distance along that ray, so turning around cannot drag the orb.
 const auto muzzle=b.aimRange>0?volcano_actors::impMuzzleAtHeading(b.castFacing):volcano_actors::impReleasePoint(*owner);
 const auto offset=cinderHeightOffset(muzzle,b.handWeight());
 return {p.x+offset.x,p.y+offset.y};
}
inline Vector2 boltAnchor(const CinderBolt& b){return boltAnchor(b,cinderOwner(b));}
inline void bolt(const CinderBolt& b){
 const Enemy* owner=cinderOwner(b);
 const auto p=boltAnchor(b,owner);
 Vector2 v{(b.velocity.x-b.velocity.y)*40,(b.velocity.x+b.velocity.y)*20};
 const float n=std::hypot(v.x,v.y);if(n<=0)return;v.x/=n;v.y/=n;
 if(owner&&owner->type==FireImpType){
  const float age=b.flown()/CinderSpeed;
  const float trail=enemy_death::window(age,0,.12f);
  if(trail>0){
   Vector2 smoke{p.x-v.x*6,p.y-v.y*6};
   // The full jet grows behind the orb after it clears the caster's fingers.
   caldera_attack_art::draw(caldera_attack_art::Clip::Breath,smoke,{41*trail,14},
                             std::atan2(v.y,v.x)*RAD2DEG,std::fmod(.53f+age*.6f,1.f),.78f*trail,{.89f,.53f});
  }
  const float orbScale=caldera_attack_art::heldOrbScale+(1-caldera_attack_art::heldOrbScale)*trail;
  caldera_attack_art::fireOrb(p,orbScale,1,1+age*4,trail);
  return;
 }
 float phase=std::fmod(b.flown()*.29f,1.f);
 if(caldera_attack_art::draw(caldera_attack_art::Clip::Cinder,p,{80,48},std::atan2(v.y,v.x)*RAD2DEG,phase,1,{.64f,.5f}))return;
 for(int i=4;i>=0;i--)ellipse(p.x-v.x*i*5,p.y-v.y*i*5,6-i*.7f,5-i*.6f,Fade(rgb(255,110+i*15,48),1-i*.16f));ellipse(p.x,p.y,2.3f,2.3f,rgb(255,239,183));
}
inline void unload(){
 varkhor_seal::unload();
 if(eruptionFlame.id)UnloadTexture(eruptionFlame);
 if(eruptionLoc>=0)UnloadShader(eruptionShader);
 eruptionFlame={};eruptionShader={};eruptionLoc=-1;
 for(auto t:{cracks,chasms})if(t.id)UnloadTexture(t);
 cracks=chasms={};smallPatches.clear();widePatches.clear();faults.clear();
 for(auto t:{ridgeGateFrame,ridgeGateOutline,ridgeAperture,thresholdGlow})if(t.id)UnloadTexture(t);ridgeGateFrame=ridgeGateOutline=ridgeAperture=thresholdGlow={};ridgePortalMask.clear();
 if(extraSceneryEdge.id==sceneryEdge.id)extraSceneryEdge={};
 for(auto t:{tiles,scenery,sceneryEdge,extraScenery,extraSceneryEdge,sky,lava,minimap,macro,road,bank,bridge,steam,channelWall,portalFrame,portalLoop,portalOutline,desertPortalFrame,desertPortalOutline,portalAperture,desertPortalAperture,abyssCliff,abyssDistance})if(t.id)UnloadTexture(t);if(terrain.id)UnloadRenderTexture(terrain);if(IsShaderValid(bridgeBlend))UnloadShader(bridgeBlend);bridgeBlend={};if(lavaClock>=0)UnloadShader(lavaMaterial);lavaMaterial={};lavaClock=-1;if(IsShaderValid(portalClip))UnloadShader(portalClip);portalClip={};tiles=scenery=sceneryEdge=extraScenery=extraSceneryEdge=sky=lava=minimap=macro=road=bank=bridge=steam=channelWall=portalFrame=portalLoop=portalOutline=desertPortalFrame=desertPortalOutline=portalAperture=desertPortalAperture=abyssCliff=abyssDistance={};terrain={};lavaStrips.clear();canyonFronts.clear();abyssFaces.clear();abyssFalls.clear();abyssLips.clear();sceneryAlpha.clear();extraSceneryAlpha.clear();portalMask.clear();desertPortalMask.clear();}
}
