#pragma once
// Both warnings and the permanent arena share a local unit circle. Project
// the mesh through the same elevation field as the feet, not a flat decal.
namespace varkhor_seal {
inline Shader marks{};
inline int params=-1;
inline void load(){
 if(params>=0)return;
 marks=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform vec4 state; // local phase, heat, seed, opacity
const float tau=6.28318530718;
const vec3 bronze=vec3(.69,.33,.15),gold=vec3(1.,.72,.34);
const vec3 iron=vec3(.105,.077,.077),magma=vec3(1.,.22,.024);
float stroke(float d,float w,float aa){return 1.-smoothstep(w-aa,w+aa,abs(d));}
float lineDist(vec2 p,vec2 a,vec2 b){
 vec2 v=b-a;return length(p-a-v*clamp(dot(p-a,v)/dot(v,v),0.,1.));
}
float hot(float d,float falloff){return exp2(-abs(d)*falloff);}
void main(){
 vec2 uv=fragTexCoord;
 float r=length(uv),a=atan(uv.y,uv.x+.00001);
 float aa=max(.001,.55*fwidth(r));
 // Sandstone and mud underneath are still visible between the inlays.
 bool arena=state.x<0.;
 float t=state.x,heat=state.y;
 float grain=fract(52.982*fract(dot(floor(uv*(arena?170.:73.)),vec2(.06711,.00584))));
 vec3 col;float alpha;
 if(arena){
  if(r<.61||r>1.085)discard;
  float sector=a*12./tau;
  float block=floor(sector+.5);
  float q=abs(fract(sector+.5)-.5);
  vec2 p=vec2(q*.47,r-.897);
  float faces=sin(2.4*block);
  float bevel=stroke(r-.895,.098,aa);
  float slot=stroke(q-.5,.015,aa*2.);
  float key=stroke(p.x+abs(p.y)*.65,.074,aa);
  float inset=abs(p.y)*.82+p.x;
  float diamond=stroke(inset-.055,.0065,aa);
  float gem=stroke(inset,.031,aa);
  float etch=min(lineDist(p,vec2(.054,.052),vec2(.15,-.034)),lineDist(p,vec2(.15,-.034),vec2(.18,.034)));
  etch=min(etch,lineDist(p,vec2(.073,.008),vec2(.121,-.034)));
  float engraving=stroke(etch,.005,aa);
  float seam=min(abs(r-.999),abs(r-.795));
  float rails=stroke(seam,.008,aa)+.56*stroke(seam-.025,.004,aa);
  float arc=stroke(r-.733,.005,aa)*smoothstep(.06,.17,q);
  float notches=stroke(r-.754,.017,aa)*stroke(abs(fract(sector*9.+.5)-.5),.09,aa*7.);
  float glow=hot(inset,22.);
  vec3 rock=iron+vec3(.052,.04,.05)*(1.+faces)+.076*grain;
  col=mix(rock,iron,slot);
  col=mix(col,bronze*(.68+.27*faces+.31*grain),key);
  col=mix(col,vec3(.145,.055,.038),stroke(inset,.048,aa));
  col=mix(col,bronze,clamp(rails+arc+notches,0.,1.));
  col+=gold*(.38*stroke(seam-.008,.003,aa)+.24*stroke(inset-.062,.0035,aa));
  col+=magma*(.82*glow+.2*hot(seam,72.))*heat;
  col=mix(col,mix(bronze,gold,.42+.50*heat),max(engraving,diamond));
  col=mix(col,mix(magma,vec3(1.,.9,.45),.39+heat*.49),gem);
  alpha=max(bevel*(.63+.15*grain),max(max(rails,arc),max(.82*notches,key)));
  alpha=max(alpha,.55*hot(seam,37.));
 }else{
  if(r>1.15)discard;
  // Crack tips grow from the centre without changing their paths.
  float sector=(a+state.z)*8./tau;
  float k=floor(sector+.5),turn=tau/8.;
  float theta=(fract(sector+.5)-.5)*turn;
  vec2 p=r*vec2(cos(theta),sin(theta));
  float seed=k*2.35+state.z;
  float bend=sin(seed);
  vec2 z=vec2(.025,0),b=vec2(.30,.078*bend);
  vec2 c=vec2(.447,-.04-.059*bend),d=vec2(.66,.079*cos(seed*1.83));
  vec2 e=vec2(.82+.082*bend,-.129*bend);
  float fissure=min(min(lineDist(p,z,b),lineDist(p,b,c)),min(lineDist(p,c,d),lineDist(p,d,e)));
  fissure=min(fissure,lineDist(p,c,c+vec2(.22,-.13+.05*bend))+.006);
  fissure=min(fissure,lineDist(p,d,d+vec2(.09,.124))+.007);
  float growth=1.-smoothstep(.18+.69*heat,.30+.7*heat,r);
  float crack=stroke(fissure,.008+.021*(1.-r),aa)*growth;
  float fire=hot(fissure,29.)*growth;
  float border=stroke(r-1.,.014,aa);
  float distanceToFront=abs(r-(.19+.735*t));
  float fronts=stroke(distanceToFront,.009,aa);
  float teeth=abs(fract(sector+.5)-.5);
  float chevron=stroke((.887-r)*.64-teeth*.57,.013,aa)*smoothstep(.72,.80,r)*(1.-smoothstep(.892,.93,r));
  float inner=stroke(r-.912,.006,aa)*smoothstep(.1,.18,teeth);
  float gleam=hot(r-1.,27.)+.42*hot(distanceToFront,21.);
  float core=hot(r,4.);
  vec3 yellow=vec3(1.,.87,.49);
  col=mix(vec3(.29,.038,.019)+grain*.066,iron,stroke(fissure,.045,aa)*growth);
  col+=magma*(fire*.7+heat*(.58*core+.28)+.64*gleam);
  col=mix(col,mix(magma,yellow,heat*(1.-r*.49)+core*.3),crack);
  col=mix(col,mix(vec3(.96,.30,.055),gold,heat),max(fronts*.84,inner));
  col=mix(col,mix(vec3(1.,.61,.17),yellow,heat),max(border,chevron));
  alpha=(.30+.24*heat+.085*grain)*(1.-smoothstep(.96,1.,r));
  alpha=max(alpha,max(fire*.84,crack));
  alpha=max(alpha,max(gleam*.64,max(border,max(.75*inner,max(chevron,.8*fronts)))));
 }
 finalColor=vec4(clamp(col,0.,1.),clamp(alpha*state.w,0.,1.));
})GLSL");
 if(IsShaderValid(marks)&&marks.id!=rlGetShaderIdDefault())params=GetShaderLocation(marks,"state");
}
inline bool draw(V center,float radius,float phase,float heat,float seed,float fade){
 if(params<0)return false;
 const float size=radius*1.16f;
 const int n=phase<0?14:6;
 const float data[]={phase,heat,seed,fade};
 // Axes are aligned with the two diagonals, giving exactly the radius
 // used by distance(player, centre), even on slopes.
 constexpr float diagonal=.70710678118f;
 const Vector2 anchor=screen(center);
 const float h0=flatGroundProjection?0:terrain_height::pixels(game.location,center);
 Vector2 grid[15][15];
 for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){
  const float a=(2.f*i/n-1)*size,b=(2.f*j/n-1)*size;
  const V delta{(a+b)*diagonal,(b-a)*diagonal};
  const float h=phase<0?h0:flatGroundProjection?0:terrain_height::pixels(game.location,center+delta);
  grid[j][i]={anchor.x+(delta.x-delta.y)*40,anchor.y+(delta.x+delta.y)*20+h0-h};
 }
 BeginShaderMode(marks);
 SetShaderValue(marks,params,data,SHADER_UNIFORM_VEC4);
 rlBegin(RL_QUADS);rlColor4ub(255,255,255,255);
 auto vertex=[&](int i,int j){
  rlTexCoord2f((2.f*i/n-1)*1.16f,(2.f*j/n-1)*1.16f);
  rlVertex2f(grid[j][i].x,grid[j][i].y);
 };
 for(int j=0;j<n;j++)for(int i=0;i<n;i++){
  vertex(i,j);vertex(i,j+1);vertex(i+1,j+1);vertex(i+1,j);
 }
 rlEnd();EndShaderMode();
 return true;
}
inline void unload(){
 if(marks.id&&marks.id!=rlGetShaderIdDefault())UnloadShader(marks);
 marks={};params=-1;
}
}
