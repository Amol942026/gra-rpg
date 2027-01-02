#pragma once
// Draw the three vials in a single batch. Local X is measured in logical
// pixels, so changing canvas resolution or the XP label never shifts the flow.
namespace hud_gauges {
inline Shader shader{};
inline int motion=-1,levels=-1;
inline void load(){
 if(motion>=0)return;
 shader=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform vec4 motion;
uniform vec3 levels;
out vec4 finalColor;
float bell(float x){return exp2(-x*x);}
// Each pocket rises independently. A dark inner rim and a small meniscus
// keep even a two-pixel bubble legible in a narrow blood vial.
vec3 bubble(vec2 p,float t,float cell,float salt){
 float k=floor(p.x/cell);
 float rnd=fract(sin(k*35.927+salt)*2317.34);
 float age=fract(t*(.39+.38*rnd)+rnd*7.9);
 float rad=(.98+1.23*rnd)*smoothstep(0.,.26,age);
 vec2 center=vec2(cell*(.31+.38*rnd)+.67*sin(age*6.+7.*rnd),10.4-age*(9.6-rnd));
 vec2 v=vec2(mod(p.x,cell),p.y)-center;
 float d=length(v);
 float vis=smoothstep(.02,.23,age)*(1.-smoothstep(.77,1.,age));
 float mask=1.-smoothstep(rad-.5,rad+.5,d);
 float glint=bell(length(v+rad*vec2(.34,.48))*1.65);
 float rim=bell((d-rad+.31)*1.95);
 return vis*(vec3(-.32,-.043,-.021)*mask+vec3(.39,.122,.084)*rim*(.7+v.y*.21)
             +vec3(.98,.70,.48)*glint);
}
void main(){
 int i=int(fragColor.r*2.+.5);
 float w=round(fragColor.g*255.);
 vec2 p=fragTexCoord;
 float x=p.x,y=p.y,t=motion.x;
 float u=x/w;
 float d=min(min(x,w-x),min(y,11.-y));
 // Recessed bezel, narrow brass ferrules, and a shaded glass channel.
 vec3 rim=mix(vec3(.12,.165,.161),vec3(.39,.39,.286),.5+.45*cos(y*.52));
 float cap=1.-smoothstep(1.,2.,min(x,w-x));
 rim=mix(rim,vec3(.59,.48,.30)*(.7+.43*bell((y-3.)*.45)),cap);
 vec3 empty=vec3(.022,.055,.061)+vec3(.034,.036,.035)*smoothstep(3.,11.,y);
 float edge=levels[i]*(w-3.)-(x-1.5);
 float strength=motion[i+1];
 float wave=sin(x*.106-t*3.1)+.52*sin(x*.21+t*2.7);
 float crest=3.0+wave*.52;
 vec3 deep,light,foam;
 float shine;
 if(i==0){
   deep=vec3(.247,.006,.034);light=vec3(.87,.051,.095);foam=vec3(1.,.42,.31);
   wave=0.;crest=2.65;
   shine=.08*strength;
 }else if(i==1){
   deep=vec3(.023,.126,.36);light=vec3(.028,.56,.915);foam=vec3(.48,.97,1.);
   float eddy=5.8+1.6*sin(.115*x-t*3.9)+.52*sin(.26*x+t*2.3);
   shine=.35*bell((y-eddy)*1.3)+.2*strength+.13*cos(.133*x+t*3.7);
 }else{
   // Intertwining strands and golden-green motes travelling toward the tip.
   deep=vec3(.017,.175,.108);light=vec3(.10,.67,.316);foam=vec3(.78,1.,.49);
   float ribbon=bell((y-5.8-1.65*sin(.139*x-t*3.))*1.22);
   float seed=bell((fract((x-t*21.)/27.)-.5)*16.);
   shine=.31*ribbon+.21*strength+.63*seed*bell((y-5.1)*.52);
 }
 float head=bell((edge-1.)*.85);
 float v=clamp(.17+.62*bell((y-4.1)*.27)+.09*wave+.34*shine,0.,1.);
 vec3 liquid=mix(deep,light,v);
 liquid+=foam*(.41*bell((y-crest)*1.65)+.39*shine+.5*head);
 liquid+=foam*.16*bell((y-8.8)*1.7);
 if(i==0)liquid+=bubble(p,t,16.3,1.3)+bubble(p+vec2(6.7,0.),t,24.5,4.7);
 vec3 channel=mix(empty,liquid,levels[i]==0.?0.:smoothstep(-.48,.48,edge));
 float lens=smoothstep(.86,1.56,d)*(1.-cap);
 finalColor=vec4(mix(rim,channel,lens),1.);
})GLSL");
 if(IsShaderValid(shader)&&shader.id!=rlGetShaderIdDefault()){
  motion=GetShaderLocation(shader,"motion");
  levels=GetShaderLocation(shader,"levels");
 }
}
struct Gauges {
 float x,y,xpWidth;
 float ratios[3];
 Rectangle bar(int i)const{return {x,y+(i==2?47.f:i*24.f),i==2?std::round(xpWidth):173.f,11.f};}
 int hover(Vector2 p)const{
  for(int i=0;i<3;i++)if(CheckCollisionPointRec(p,bar(i)))return i;
  return -1;
 }
 void tooltip()const{
  const int i=hover(mouse);
  if(i<0||!inventoryInputAllowed()||dragging.place!=Place::None)return;
  const char* labels[]={"Życie","Mana","Zdobyte PD"};
  const float value=std::clamp(ratios[i],0.f,1.f)*100;
  const auto percent=value>=100?100:std::min(99,int(std::round(value)));
  const std::string msg=TextFormat("%s  ·  %d%%",labels[i],percent);
  const float width=textWidth(msg,15)+24;
  const Rectangle r{std::clamp(mouse.x-width*.5f,x+19.f,WorldW+SidebarWidth-width-8),y-32,width,26};
  rect(r.x,r.y,r.width,r.height,rgb(10,21,24,248));
  uiFrameBorder(r,1,Fade(Gold,.65f));txt(msg,r.x+12,r.y+5,15,Text);
 }
};
inline void draw(const Gauges& gauges,float t){
 const float x=gauges.x;
 const float* value=gauges.ratios;
 if(motion<0||levels<0){
  const Color colors[]={rgb(188,41,53),rgb(33,143,225),rgb(39,173,92)};
  for(int i=0;i<3;i++){
   const auto r=gauges.bar(i);
   rect(x,r.y,r.width,11,rgb(9,19,21));
   rect(x+1,r.y+1,(r.width-2)*value[i],9,colors[i]);
  }
  return;
 }
 const float phase[]={t,sun_wind::at(sun_wind::pulse,std::fmod(t,1.75f)/1.75f),
  sun_wind::at(sun_wind::current,std::fmod(t,2.9f)/2.9f),sun_wind::at(sun_wind::sprout,std::fmod(t,3.666667f)/3.666667f)};
 BeginShaderMode(shader);
 SetShaderValue(shader,motion,phase,SHADER_UNIFORM_VEC4);
 SetShaderValue(shader,levels,value,SHADER_UNIFORM_VEC3);
 rlBegin(RL_QUADS);
 for(int i=0;i<3;++i){
  const auto r=gauges.bar(i);
  auto corner=[&](float a,float b){rlTexCoord2f(a,b);rlVertex2f(x+a,r.y+b);};
  rlColor4ub(i*127,(unsigned char)r.width,0,255);
  corner(0,0);corner(0,11);corner(r.width,11);corner(r.width,0);
 }
 rlEnd();EndShaderMode();
}
inline void unload(){
 if(shader.id&&shader.id!=rlGetShaderIdDefault())UnloadShader(shader);
 shader={};motion=levels=-1;
}
}
