#pragma once
#include "generated/spring_motion.hpp"

// One surface for the three regions, clipped independently of the dry masonry.
// The original painted sheets remain a fallback on systems without this shader.
namespace fountain_liquid {
inline Shader surface{};
inline Texture2D material{};
inline int tracks=-1;
inline bool ready(){return tracks>=0&&material.id;}
inline void unload(){
 if(surface.id&&surface.id!=rlGetShaderIdDefault())UnloadShader(surface);
 if(material.id)UnloadTexture(material);
 tracks=-1;surface={};material={};
}
inline void load(){
 material=LoadTexture("assets/media/tafle-fontann/tafle.png");
 if(!material.id||material.width!=768||material.height!=384){unload();return;}
 SetTextureFilter(material,TEXTURE_FILTER_BILINEAR);
 surface=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
// Blender tracks in sprite pixels. All layers share a single pass.
uniform vec4 keys[5];
out vec4 finalColor;
float sat(float v){return clamp(v,0.,1.);}
float sq(vec2 v){return dot(v,v);}
float disk(vec2 v,float radius,float aa){
 return 1.-smoothstep(radius-aa,radius+aa,length(v));
}
mat2 spin(float a){
 float c=cos(a),s=sin(a);
 return mat2(c,s,-s,c);
}
void over(inout vec4 dst,vec3 color,float a){
 dst=vec4(mix(dst.rgb,color,a),dst.a+(1.-dst.a)*a);
}
void main(){
 vec4 motion=keys[0], drop=keys[1], hit=keys[2], drain=keys[3];
 float t=hit.z,b=hit.w,elapsed=keys[4].x;
 vec2 p=fragTexCoord*vec2(104.,110.)+vec2(-52.,24.);
 float aa=clamp(fwidth(p.x)*.59,.23,1.15);
 vec3 light=mix(vec3(.16,.88,1.),vec3(1.,.235,.095),b);
 vec3 white=mix(vec3(.81,1.,1.),vec3(1.,.78,.57),b);
 vec3 mid=mix(vec3(.02,.49,.95),vec3(.86,.018,.062),b);
 vec3 deep=mix(vec3(.008,.075,.22),vec3(.23,.003,.027),b);
 float supply=1.-smoothstep(0.,.32,elapsed);
 float age=keys[4].y;
 float wakeLife=1.-smoothstep(.16+.27*(1.-b),.53+.46*(1.-b),age);
 float pulse=.91+.09*sin(t*3.);
 // The colour in the crystal dies away as the last drop is released.
 if(p.y<70.){
  vec2 gem=(p-vec2(0.,41.))*vec2(.124,.09);
  float core=exp(-2.2*sq(gem)),haze=exp(-.39*sq(gem));
  float spark=exp(-9.*sq(gem+vec2(.18,.22)));
  finalColor=vec4(mix(light,white,.84*spark),(.55*core+.16*haze+.21*spark)*pulse*supply*smoothstep(24.,32.,p.y));
  return;
 }
 float fall=drain.x;
 vec2 basin=vec2(p.x,p.y-106.3-fall);
 vec2 plane=basin*vec2(1.,2.29);
 float dist=length(plane);
 float lip=length(vec2(p.x,(p.y-104.)*1.98));
 float radius=42.75*drain.z;
 float boundary=max(dist-radius,lip-43.9);
 vec4 colour=vec4(0.);
 // The wall and the moving surface have separate boundaries. The liquid
 // goes behind the foreground rim as it recedes into the carved floor.
 if(boundary<aa+4.){
  float wet=1.-smoothstep(-aa,aa,boundary*.63);
  vec2 q=plane/max(radius,3.);
  vec2 wake=plane+vec2(0.,10.8);
  float r=length(wake);
  vec2 dir=wake/max(r,.5);
  float u=t*(6.-3.*b);
  float speed=1.-.45*b;
  float bends=sin(wake.y*.33+t*3.)*.52+sin(wake.x*.43-t*4.)*.36;
  float front=r-hit.x+bends;
  float swell=exp(-.065*front*front)*wakeLife*supply;
  float swell2=sin(r*.64-u+bends)*exp(-r*.049)*supply;
  // Crossing capillary waves, disturbed by the jet and reflected wall.
  vec3 waves=vec3(dot(plane,vec2(.141,.21))+t*2.,
                  dot(plane,vec2(-.222,.095))-t*3.+.54*sin(q.x*4.+t),
                  dot(plane,vec2(.056,-.377))+u+bends*.64);
  vec3 slopes=sin(waves);
  vec2 normal=vec2(.42*slopes.x-.51*slopes.y+.15*slopes.z,
                   .60*slopes.x+.30*slopes.y-.49*slopes.z)*speed;
  normal+=dir*(.86*swell2-.34*front*swell);
  float edge=smoothstep(.72,1.03,length(q));
  vec2 uv=spin(motion.z-drain.y*(1.17-.62*dot(q,q)))*
          (q*.80+.046*normal+.017*motion.xy*(1.-edge));
  // The deep refraction moves more slowly than the sharp surface glints.
  vec2 tc=clamp(uv*.5+.5,vec2(.012),vec2(.988));
  vec3 pigment=texture(texture0,vec2((tc.x+b)*.5,tc.y)).rgb;
  vec3 body=mix(mid,pigment,.72);
  body*=vec3(1.09,1.19,1.15)*(.96+.095*normal.y);
  body+=light*(.17+.045*sin(t*2.+q.x*3.))*max(0.,1.-dot(q,q));
  body=mix(body,deep,edge*.65+.16*sat(-q.y));
  // Broken glints on the wave and the meniscus.
  float glitter=smoothstep(.72,1.19,dot(normal,vec2(-.32,.94))+.14*slopes.z+.26*b);
  float sheen=glitter*(.54-.1*b)*(.74+.26*cos(plane.x*.36+t*2.));
  float spec=exp(-.62*front*front)*(.23+.6*sat(dot(dir,vec2(-.61,.78))))*
             wakeLife*supply;
  float crest=exp(-.66*sq(vec2(boundary+1.6,0.)))*(.3+.23*sin(4.7*q.x+2.6*q.y+t*2.));
  body+=light*(.15*swell+.17*sat(normal.y));
  // Narrow facets resolve to a few points of reflected daylight.
  float flecks=smoothstep(.72,1.28,normal.y+.45*normal.x+.19*b)
       *smoothstep(.10,.92,cos(.65*plane.y+2.*t+.5*slopes.z));
  body=mix(body,white,sat(sheen+spec+.6*crest+.73*flecks));
  float throat=1.-smoothstep(0.,.27,length(q));
  body=mix(body,deep,throat*smoothstep(.17,.61,elapsed));
  // Light plays across wet stone as the pool empties.
  float bounce=.31*exp(-.112*boundary*boundary)*smoothstep(.0,.45,drain.z)*(.81+.19*slopes.x);
  body*=1.-elapsed*.28;
  over(colour,light,bounce);
  over(colour,body,wet*drain.w);
 }
 if(abs(p.x)<16.&&p.y>74.&&p.y<117.&&supply>0.){
  float dy=p.y-80.;
  float head=21.5+fall, z=sat(dy/head);
  vec2 mouth=vec2(p.x,2.1*(dy-.28));
  float rim=disk(mouth,3.8,aa);
  over(colour,light,rim*supply*.38);
  over(colour,deep,disk(mouth-vec2(0.,.5),3.15,aa)*supply*.94);
  float flow=dy*.75-18.*t;
  float stop=smoothstep(.0,.2,elapsed);
  // Pressure narrows the falling stream. Its broken highlight accelerates.
  float axis=(1.-b)*(.44*sin(3.*t+z*2.)+.43*sin(flow*.5))*(.2+.8*z);
  float width=motion.w*(1.-.41*z)+.27*sin(flow)+.25*sin(2.*flow+.6);
  float size=mix(width,1.2*motion.w-.14*dy,b);
  float end=mix(head+1.3,1.05+1.73*motion.w,b);
  size*=mix(1.,1.-.86*smoothstep(end-1.,end+.35,dy),b);
  float mask=(1.-smoothstep(size-aa,size+aa,abs(p.x-axis)))*
             smoothstep(-.4,.33,dy-stop*head)*(1.-smoothstep(end-.7,end+aa,dy));
  float shine=exp(-2.5*pow(abs(p.x-axis+.48*size),2.))*(.68+.21*sin(flow));
  vec3 jet=mix(mid,light,.41+.22*sin(flow));
  over(colour,mix(jet,white,shine),mask*supply);
  vec2 dd=p-vec2(drop.x,80.+drop.y);
  vec2 ratio=dd/max(drop.zw,vec2(.01));
  float bead=1.-smoothstep(.74,1.22,length(ratio));
  float gleam=exp(-4.3*sq(ratio+vec2(.32,.33)));
  over(colour,mix(jet,white,gleam),bead*supply*sat(drop.z));
  vec2 base=p-vec2(.0,80.+head);
  float force=mix(.40+.60*hit.y,hit.y,b);
  float halo=exp(-sq(base*vec2(.14,.28)));
  over(colour,light,halo*force*.37*supply);
  float splash=disk(base*vec2(1.,2.1),1.55+1.45*force,aa);
  splash*=.42+.45*exp(-sq(base*vec2(.65,1.1)))+.13*sin(1.7*base.x+18.*t);
  over(colour,white,splash*force*.87*supply);
  // Ballistic spray fades on its return to the surface.
  float v=1.-hit.y;
  for(int n=0;n<3;n++){
   float k=float(n);
   vec2 offset=vec2((n==1?-1.:1.)*((8.+k*3.)*v+1.4),
                    -(5.+1.2*k)*4.*v*(1.-v)+k*1.4*v);
   offset*=1.-b*.32;
   float m=disk((base-offset)*vec2(1.18,.82),1.24-.17*k,aa)*smoothstep(0.,.13,v)*(1.-smoothstep(.58,1.,v));
   over(colour,mix(light,white,.78-.38*b),m*supply);
  }
 }
 if(colour.a<.001)discard;
 finalColor=vec4(colour.rgb/colour.a,colour.a);
}
)GLSL");
 if(IsShaderValid(surface)&&surface.id!=rlGetShaderIdDefault())
  tracks=GetShaderLocation(surface,"keys[0]");
 if(tracks<0)unload();
}
inline void paint(int id,Rectangle bowl,float seconds,float elapsed){
 using namespace spring_motion;
 // Animation keeps its current phase when the source is tapped. Only the
 // level and the strength of the flow depend on the saved drain timer.
 const float at=std::fmod(std::max(seconds,0.f),3.f)*60;
 const int i=int(at)%180;
 const auto& a=flow[id][i];const auto& b=flow[id][(i+1)%180];
 const float w=at-int(at);
 const auto mix=[](float x,float y,float t){return x+(y-x)*t;};
 // A falling droplet breaks up on contact. Do not tween it back to the lip.
 const int period=id?60:30;
 const float f=i%period==period-1?0.f:w;
 const float phase=std::clamp(elapsed,0.f,1.f)*60;
 const int k=std::min(59,int(phase));
 const auto& d=drain[k];const auto& e=drain[k+1];
 const float z=phase-k;
 const float values[20]={
  mix(a.x,b.x,w),mix(a.y,b.y,w),mix(a.turn,b.turn,w),mix(a.mouth,b.mouth,w),
  mix(a.dropX,b.dropX,f),mix(a.dropY,b.dropY,f),mix(a.rx,b.rx,f),mix(a.ry,b.ry,f),
  mix(a.wave,b.wave,f),mix(a.impact,b.impact,f),at*(2*PI/180),float(id),
  mix(d.fall,e.fall,z),mix(d.turn,e.turn,z),mix(d.radius,e.radius,z),mix(d.coverage,e.coverage,z),
  elapsed,(i%period+w)/period,0,0
 };
 BeginShaderMode(surface);
 SetShaderValueV(surface,tracks,values,SHADER_UNIFORM_VEC4,5);
 DrawTexturePro(material,{0,0,float(material.width),float(material.height)},
                {bowl.x+12,bowl.y+24,104,110},{},0,WHITE);
 EndShaderMode();
}
}
