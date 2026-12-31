#pragma once
#include "ridge_puppet_geometry.hpp"
#include "sprite_outline.hpp"
#include "sprite_mesh_stream.hpp"

namespace actor_art {
inline Vector2 reserveSpriteDepth();
template<class Paint>inline bool drawWithEdgeCoverage(Color,Vector2,Vector2,Paint&&);
}
namespace ridge_residents {
struct Material {Texture2D paint{},mask{};Shader shader{};std::vector<unsigned char> alpha;};
inline Material material,highlandMaterial;
struct Cached {bool valid=false;Pose pose;Mesh mesh;};
inline std::array<Cached,16> cached;
inline unsigned nextCache=0;
inline const Mesh& geometry(const Pose& p){
 for(const auto& item:cached)if(item.valid&&item.pose==p)return item.mesh;
 auto& slot=cached[nextCache++%cached.size()];build(slot.mesh,p);slot.pose=p;slot.valid=true;return slot.mesh;
}
inline void loadPaint(Material& material,const char* path,int height=1024){
 Image img=LoadImage(path);
 if(!img.data)return;
 if(img.width!=1024||img.height!=height){UnloadImage(img);return;}
 ImageFormat(&img,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
 material.paint=LoadTextureFromImage(img);
 const auto* pixels=static_cast<Color*>(img.data);
 material.alpha.resize(img.width*img.height);
 for(size_t i=0;i<material.alpha.size();i++)material.alpha[i]=pixels[i].a;
 material.mask=sprite_outline::uploadWhite(material.alpha,img.width,img.height);UnloadImage(img);
 for(auto* tex:{&material.paint,&material.mask}){
  GenTextureMipmaps(tex);SetTextureFilter(*tex,TEXTURE_FILTER_TRILINEAR);
  SetTextureFilter(*tex,TEXTURE_FILTER_ANISOTROPIC_8X);
 }
 // Transparent spaces between the flight feathers and outside the antennae
 // must not write depth over a farther painted part.
 material.shader=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord; in vec4 fragColor; uniform sampler2D texture0; out vec4 finalColor;
void main(){
 vec4 c=texture(texture0,fragTexCoord,-0.46);
 if(c.a<0.065)discard;
 // Painted horns, legs and wings peak at 250-253/255. Seal the near-opaque
 // interior before applying the actor fade so the gold rim cannot bleed
 // through it. Keep the fractional coverage of the fine outer edges.
 c.a=mix(c.a,1.0,smoothstep(0.90,0.97,c.a));
 finalColor=c*fragColor;
}
)GLSL");
}
inline void load(){
 loadPaint(material,"assets/media/gran-stale-czesci/ridge-paint.png");
 loadPaint(highlandMaterial,"assets/media/gran-rys-jez/rys-i-jez.png",HighlandAtlasHeight);
}
inline void releasePaint(Material& material){
 if(material.paint.id)UnloadTexture(material.paint);
 if(material.mask.id)UnloadTexture(material.mask);
 if(material.shader.id)UnloadShader(material.shader);
 material={};
}
inline void unload(){
 releasePaint(material);releasePaint(highlandMaterial);for(auto& slot:cached)slot={};nextCache=0;
}
inline float cross(Vector2 a,Vector2 b,Vector2 c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
inline bool touched(const Material& material,const Vertex& a,const Vertex& b,const Vertex& c,Vector2 q){
 const auto outside=[](float p,float v0,float v1,float v2){
  return (v0<p-.5f&&v1<p-.5f&&v2<p-.5f)||(v0>p+.5f&&v1>p+.5f&&v2>p+.5f);
 };
 if(outside(q.x,a.xy.x,b.xy.x,c.xy.x)||outside(q.y,a.xy.y,b.xy.y,c.xy.y))return false;
 const float area=cross(a.xy,b.xy,c.xy);
 if(std::abs(area)<.00001f)return false;
 const float t=cross(a.xy,q,c.xy)/area,u=cross(a.xy,b.xy,q)/area;

 // The GPU minifies the painted atlas. A single invisible texel can
 // sit in the middle of otherwise opaque fur. Sample within the same
 // projected pixel, even where it straddles the boundary of two faces.
 const auto covered=[&](float i,float j){
  if(i<0||j<0||i+j>1)return false;
  const auto texel=[&](float v,float w,float z,int span){return std::clamp(int((v+i*(w-v)+j*(z-v))*span),0,span-1);};
  const int x=texel(a.uv.x,b.uv.x,c.uv.x,material.paint.width);
  const int y=texel(a.uv.y,b.uv.y,c.uv.y,material.paint.height);
  return material.alpha[y*material.paint.width+x]>=45;
 };
 if(covered(t,u))return true;
 const float d=.41f/area;
 const float tx=(c.xy.y-a.xy.y)*d,ty=(a.xy.x-c.xy.x)*d;
 const float ux=(a.xy.y-b.xy.y)*d,uy=(b.xy.x-a.xy.x)*d;
 return covered(t+tx,u+ux)||covered(t-tx,u-ux)||covered(t+ty,u+uy)||covered(t-ty,u-uy);
}
// Reuse the corners of the deformable grid instead of emitting the same
// vertex four times for each lit pose and silhouette.
inline bool drawGrid(const Mesh& mesh,Texture2D texture,Shader shader,Color tint,bool lit,Vector2 band){
 auto& batch=sprite_stream::stream;
 if(!batch.vao||!shader.locs||!shader.id||mesh.vertices.size()>batch.points.size()||
    mesh.faces.empty()||mesh.faces.size()>batch.indices.size()/6)return false;
 const Matrix m=rlGetMatrixTransform();
 auto* out=batch.points.data();
 for(const auto& v:mesh.vertices){
  const float x=v.xy.x,y=v.xy.y,z=band.y?band.x+band.y*(.5f+v.depth/300.f):-.5f;
  out->position={m.m0*x+m.m4*y+m.m8*z+m.m12,m.m1*x+m.m5*y+m.m9*z+m.m13,m.m2*x+m.m6*y+m.m10*z+m.m14};
  out->uv=v.uv;
  auto shade=[&](unsigned char c){return static_cast<unsigned char>(std::min(255.f,c*v.light));};
  out->color=lit?Color{shade(tint.r),shade(tint.g),shade(tint.b),tint.a}:tint;
  ++out;
 }
 unsigned short* index=batch.indices.data();
 for(const auto& f:mesh.faces){
  *index++=f[0];*index++=f[1];*index++=f[2];
  *index++=f[0];*index++=f[2];*index++=f[3];
 }
 return batch.submit(texture.id,shader,int(mesh.vertices.size()),int(mesh.faces.size()*6));
}
inline void paint(const Mesh& mesh,Texture2D tex,Color tint,bool lit,Shader shader,Vector2 band={}){
 if(drawGrid(mesh,tex,shader,tint,lit,band))return;
 constexpr int group=640;
 for(size_t first=0;first<mesh.faces.size();first+=group){
  const int count=std::min<int>(group,int(mesh.faces.size()-first));
  rlCheckRenderBatchLimit(count*4);rlSetTexture(tex.id);rlBegin(RL_QUADS);
  for(int j=0;j<count;j++)for(auto i:mesh.faces[first+j]){
   const auto& v=mesh.vertices[i];const float l=lit?v.light:1.f;
   rlColor4ub((unsigned char)std::min(255.f,tint.r*l),(unsigned char)std::min(255.f,tint.g*l),(unsigned char)std::min(255.f,tint.b*l),tint.a);
   rlTexCoord2f(v.uv.x,v.uv.y);
   if(band.y)rlVertex3f(v.xy.x,v.xy.y,band.x+band.y*(.5f+v.depth/300.f));
   else rlVertex2f(v.xy.x,v.xy.y);
  }
  rlEnd();
 }
}
inline bool draw(const Enemy& e,float x,float y,Color outline,const Vector2* probe,bool shadow,float size=1,float opacity=1){
 const auto& material=highlandBeast(e.type)?highlandMaterial:ridge_residents::material;
 if(!material.paint.id||opacity<=0)return false;
 const float scale=size*(e.type==FrostLynx?.87f:e.type==ShardHedgehog?.85f:e.type==EclipseMoth?MothScale:IbexScale);
 if(probe&&(std::abs(probe->x-x)>110*size||probe->y<y-142*size||probe->y>y+37*size))return false;
 const auto current=pose(e);
 const auto& mesh=geometry(current);
 if(probe){
  const Vector2 local{(probe->x-x)/scale,(probe->y-y)/scale};
  for(const auto& f:mesh.faces){
   const auto& a=mesh.vertices[f[0]];const auto& c=mesh.vertices[f[2]];
   if(touched(material,a,mesh.vertices[f[1]],c,local)||touched(material,a,c,mesh.vertices[f[3]],local))return true;
  }
  return false;
 }
 const auto render=[&]{
  rlPushMatrix();rlTranslatef(x,y,0);rlScalef(scale,scale,1);
  if(shadow){
   paint(mesh,material.mask,Fade(WHITE,opacity),false,shadow_geometry::recording?shadow_geometry::batchShader:Shader{});
   rlSetTexture(rlGetTextureIdDefault());rlPopMatrix();return;
  }
  BeginShaderMode(material.shader);
  if(outline.a){
   for(const Vector2 offset:{Vector2{-1,0},{1,0},{0,-1},{0,1}}){
    rlPushMatrix();rlTranslatef(offset.x/scale,offset.y/scale,0);paint(mesh,material.mask,outline,false,material.shader);rlPopMatrix();
   }
  }
  const auto band=actor_art::reserveSpriteDepth();
  rlEnableDepthTest();
  static const auto compare=reinterpret_cast<void(*)(unsigned)>(glfwGetProcAddress("glDepthFunc"));
  if(compare)compare(0x0201); // GL_LESS
  if(opacity<1&&compare){
   rlColorMask(false,false,false,false);paint(mesh,material.mask,WHITE,false,material.shader,band);rlDrawRenderBatchActive();
   rlColorMask(true,true,true,true);compare(0x0202); // Only the visible surface fades.
  }
  paint(mesh,material.paint,Fade(e.flash>.1f?rgb(255,215,189):WHITE,opacity),true,material.shader,band);
  rlDrawRenderBatchActive();if(compare)compare(0x0201);rlDisableDepthTest();EndShaderMode();
  rlSetTexture(rlGetTextureIdDefault());rlPopMatrix();
 };
 if(!shadow&&actor_art::drawWithEdgeCoverage(outline,{x+mesh.lo.x*scale,y+mesh.lo.y*scale},
                                            {x+mesh.hi.x*scale,y+mesh.hi.y*scale},render))return false;
 render();return false;
}
}
