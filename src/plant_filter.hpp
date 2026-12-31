#pragma once
#include <limits>

// Keep the colour pass and the cursor on the same pixel centres. Native
// linear texture filtering can round a leaf edge to 159 on one GPU and
// 160 on another. Share the texel coordinates and round coverage once.
namespace plant_filter {
constexpr int Subtexel=256,Precision=1<<20;
struct View {
 float sx=1,sy=1,tx=0,ty=0;
 // At wide fractional scales a round trip through the window transform
 // can put an integer mouse position two float steps below its pixel.
 static int pixel(float p){
  const float error=std::max(.00025f,std::abs(p)*(2*std::numeric_limits<float>::epsilon()));
  return int(std::floor(p+error));
 }
 int column(float x)const{return pixel(x*sx+tx);}
 int row(float y)const{return pixel(y*sy+ty);}
};
inline View view;

struct Axis {
 int origin=0,step=0,phase=0;
 Axis()=default;
 Axis(double first,double pixelsPerUnit,int density){
  origin=int(std::floor(first));
  const double increment=std::min(1024.*Precision,Precision*density/pixelsPerUnit);
  step=int(std::round(increment));
  phase=int(std::round((origin+.5-first)*increment))+(Precision/Subtexel)/2;
 }
 int at(int pixel)const{return int(((std::int64_t(pixel)-origin)*step+phase)>>12);}
};
struct Grid {
 Axis x,y;
 int density,band,height;
 Grid(View camera,Vector2 base,float size,Texture2D texture,int step):
  x((double(base.x)-90.*size)*camera.sx+camera.tx,double(size)*camera.sx,texture.width/180),
  y((double(base.y)-208.*size)*camera.sy+camera.ty,double(size)*camera.sy,texture.height/230),
  density(texture.width/180),band(step*density*Subtexel),height(texture.height*Subtexel){}
 int bend(float amount)const{return int(std::round(amount*(density*Subtexel)));}
 int shift(int v,int a,int b)const{
  const int start=v/band*band,span=std::min(band,height-start);
  const int delta=(b-a)*(v-start);
  return a+(delta+(delta<0?-span/2:span/2))/span;
 }
};

// Height at both sides of the root collar. Reconstruct the local row in
// fixed-point in both paths so slope fitting cannot break leaf picking.
struct Roots {
 int left=0,right=0,unit=0;
 static Roots at(const Prop& p,float size,int density){
  if(flatGroundProjection||game.inMarsh())return {};
  const int unit=density*Subtexel;
  const float h=terrain_height::pixels(game.location,p.pos);
  auto rise=[&](float dx){
   const float d=dx*size/80;
   const float r=terrain_height::pixels(game.location,p.pos+V{d,-d})-h;
   return int(std::round(std::clamp(r/size,-12.f,12.f)*unit));
  };
  return {rise(-32),rise(32),unit};
 }
 int source(int u,int v)const{
  if(!unit||v<=176*unit)return v;
  const int x=u-90*unit,span=32*unit;
  const int raise=(x<0?left:right)*std::min(std::abs(x),span)/span;
  if(v>=208*unit-raise)return v+raise;
  return 176*unit+(v-176*unit)*span/(span-raise);
 }
};
inline Shader shader{};
// Pack 16 consecutive plants below the GL 3.3 limit of 1024 uniform
// components. A 230-row crown has at most 46 strips of five rows.
constexpr int BatchSize=16,PlantVectors=15;
inline int uniforms[BatchSize];
inline void load(){
 if(shader.id)return;
 // All weighted channel sums fit in 24 bits. The four source samples
 // come from the vertically flipped, unmodified sprite render texture.
 shader=LoadShaderFromMemory(R"GLSL(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec4 fragColor;
flat out ivec4 grid,phase,bends,roots;
flat out int startY;
// Each plant has two grid vectors and up to 47 bend samples.
uniform ivec4 plants[240];
int bend(int start,int i){return plants[start+2+(i>>2)][i&3];}
void main(){
 int slot=15*int(vertexTexCoord.x),band=int(vertexTexCoord.y);
 grid=plants[slot];
 phase=plants[slot+1];
 roots=plants[slot+14];
 startY=band*phase.z;
 int last=(phase.w-1)/phase.z+1;
 bends=ivec4(bend(slot,max(0,band-1)),bend(slot,band),
             bend(slot,band+1),bend(slot,min(last,band+2)));
 fragColor=vertexColor;
 gl_Position=mvp*vec4(vertexPosition,1.0);
}
)GLSL",R"GLSL(#version 330
#if defined(GL_ARB_texture_gather) && defined(GL_ARB_gpu_shader5)
#extension GL_ARB_texture_gather : enable
#extension GL_ARB_gpu_shader5 : enable
#define GATHER_ALPHA
#endif
layout(origin_upper_left) in vec4 gl_FragCoord;
flat in ivec4 grid,phase,bends,roots;
flat in int startY;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
void main(){
 ivec2 pixel=ivec2(gl_FragCoord.xy)-grid.xy;
 ivec2 q=(pixel*grid.zw+phase.xy)>>12;
 int v=clamp(q.y,0,phase.w-1);
 // The rasterizer and the quantised source row can round to opposite
 // sides of a strip boundary. Include the two neighbouring segments.
 int part=v<startY?0:(v>=startY+phase.z?2:1);
 int start=startY+(part-1)*phase.z,span=min(phase.z,phase.w-start);
 int a0=bends[part],delta=(bends[part+1]-a0)*(v-start);
 q.x-=a0+(delta+(delta<0?-span/2:span/2))/span;
 int unit=roots.z;
 if(unit>0 && q.y>176*unit){
  int x=q.x-90*unit,extent=32*unit;
  int rise=(x<0?roots.x:roots.y)*min(abs(x),extent)/extent;
  if(q.y>=208*unit-rise)q.y+=rise;
  else q.y=176*unit+(q.y-176*unit)*extent/(extent-rise);
 }
 ivec2 last=textureSize(texture0,0)-1;
 if(roots.w!=0){
  finalColor=texture(texture0,vec2(q)/(256.0*vec2(last+1)))*fragColor;
  return;
 }
 q=clamp(q-128,ivec2(0),last*256);
 ivec2 p=q>>8;
 vec2 f=vec2(q&255);
 p.y=last.y-p.y;
 // Four neighbours in clockwise order, with texture Y flipped.
#ifdef GATHER_ALPHA
 vec4 coverage=textureGather(texture0,vec2(p.x+1,p.y)/vec2(last+1),3);
#else
 ivec2 next=ivec2(min(p.x+1,last.x),max(p.y-1,0));
 vec4 coverage=vec4(texelFetch(texture0,p,0).a,texelFetch(texture0,ivec2(next.x,p.y),0).a,
                    texelFetch(texture0,next,0).a,texelFetch(texture0,ivec2(p.x,next.y),0).a);
#endif
 vec4 a=floor(coverage*255.0+0.5);
 vec4 weights=vec4((256.0-f.x)*(256.0-f.y),f.x*(256.0-f.y),f.x*f.y,(256.0-f.x)*f.y);
 float alpha=floor((dot(a,weights)+32768.0)/65536.0);
 vec2 uv=vec2(q+128)/(256.0*vec2(last+1));
 finalColor=vec4(texture(texture0,vec2(uv.x,1.0-uv.y)).rgb,alpha/255.0)*fragColor;
}
)GLSL");
 if(!IsShaderValid(shader)||shader.id==rlGetShaderIdDefault()){shader={};return;}
 for(int i=0;i<BatchSize;++i){
  uniforms[i]=GetShaderLocation(shader,TextFormat("plants[%d]",i*PlantVectors));
  if(uniforms[i]<0){UnloadShader(shader);shader={};break;}
 }
}
inline void unload(){if(shader.id)UnloadShader(shader);shader={};}

// Consecutive plants can share a draw batch. Never reorder sprites or
// keep the shader active across an actor, outline or lighting pass.
struct Batch {
 int count=0;
 void finish(){if(count){EndShaderMode();count=0;}}
 ~Batch(){finish();}
 template<class Bend>
 int add(Vector2 base,float size,Texture2D texture,int step,Bend bend,Roots roots,bool outline){
  if(!shader.id)return -1;
  const auto m=rlGetMatrixModelview();
  if(m.m1!=0||m.m4!=0||m.m0<=0||m.m5<=0){finish();return -1;}
  view={m.m0,m.m5,m.m12,m.m13};
  const Grid g(view,base,size,texture,step);
  int data[4*PlantVectors]={g.x.origin,g.y.origin,g.x.step,g.y.step,g.x.phase,g.y.phase,g.band,g.height};
  int n=8;
  for(int y=0;y<230;y+=step)data[n++]=g.bend(bend(y));
  data[n++]=g.bend(bend(230));
  data[56]=roots.left;data[57]=roots.right;data[58]=roots.unit;data[59]=int(outline);
  if(count==BatchSize)finish();
  if(!count)BeginShaderMode(shader);
  SetShaderValueV(shader,uniforms[count],data,SHADER_UNIFORM_IVEC4,PlantVectors);
  return count++;
 }
};
}
