#pragma once
// Raised 2D surface using the existing painted ground caches. Heights, UVs and
// normals are prepared once. No new world-sized render target or asset is used.
namespace terrain_surface {
inline constexpr float Min=-4,Step=.5f;
inline constexpr int Cells=(MapSize+8)*2,Nodes=Cells+1;
struct Vertex{V world;Vector2 flat,raised,uv;Color light;};
struct Cell{int index;Rectangle bounds;};
struct Surface{std::vector<Vertex> vertices;std::vector<Cell> cells;unsigned texture=0;float maxRise=0;};
inline std::array<Surface,int(WorldLocation::Ridge)+1> surfaces;
inline Shader lighting{};

// Keep the same two triangles per visible cell, but transform and stream a
// shared corner only once per pass. The complete map exceeds 16-bit indices,
// so the index space is local to the visible batch, also on ultrawide screens.
struct GroundBatch {
 static constexpr int Capacity=16384;
 Mesh mesh{};
 Material material{};
 std::array<unsigned short,Nodes*Nodes> slots{};
 int points=0,indices=0;
 bool active=false;
 void init(){
  mesh.vertexCount=Capacity;mesh.triangleCount=Capacity*2;
  mesh.vertices=static_cast<float*>(MemAlloc(Capacity*3*sizeof(float)));
  mesh.texcoords=static_cast<float*>(MemAlloc(Capacity*2*sizeof(float)));
  mesh.colors=static_cast<unsigned char*>(MemAlloc(Capacity*4));
  mesh.indices=static_cast<unsigned short*>(MemAlloc(Capacity*6*sizeof(unsigned short)));
  if(!mesh.vertices||!mesh.texcoords||!mesh.colors||!mesh.indices)return;
  std::fill_n(mesh.vertices,Capacity*3,0.f);std::fill_n(mesh.texcoords,Capacity*2,0.f);
  std::fill_n(mesh.colors,Capacity*4,255);std::fill_n(mesh.indices,Capacity*6,0);
  UploadMesh(&mesh,true);material=LoadMaterialDefault();
  active=mesh.vaoId&&mesh.vboId&&mesh.vboId[0]&&mesh.vboId[1]&&mesh.vboId[3]&&mesh.vboId[6]&&material.maps;
 }
 void unload(){
  UnloadMesh(mesh);mesh={};active=false;
  if(material.maps)MemFree(material.maps);
  material={};
 }
 void reset(){points=indices=0;slots.fill(0);}
 unsigned short add(int index,const Vertex& v,Vector2 offset,Texture2D texture,bool shadow,float scale,Vector2 shift){
  auto& slot=slots[index];
  if(slot)return slot-1;
  const int i=points++;
  slot=static_cast<unsigned short>(i+1);
  mesh.vertices[3*i]=v.raised.x+offset.x;mesh.vertices[3*i+1]=v.raised.y+offset.y;
  const auto uv=shadow?Vector2{(v.flat.x+offset.x+shift.x)*scale/texture.width,
                              1-(v.flat.y+offset.y+shift.y)*scale/texture.height}:v.uv;
  mesh.texcoords[2*i]=uv.x;mesh.texcoords[2*i+1]=uv.y;
  const Color c=shadow?WHITE:v.light;
  mesh.colors[4*i]=c.r;mesh.colors[4*i+1]=c.g;mesh.colors[4*i+2]=c.b;mesh.colors[4*i+3]=c.a;
  return static_cast<unsigned short>(i);
 }
 void draw(Texture2D texture,bool shadow){
  if(!indices)return;
  rlDrawRenderBatchActive();
  // Replacing busy storage lets the ground and the shadow receiver use the
  // same stream without waiting for the GPU to finish the previous draw.
  static const auto stream=reinterpret_cast<void(*)(unsigned,std::ptrdiff_t,const void*,unsigned)>(glfwGetProcAddress("glBufferData"));
  auto upload=[&](int buffer,void* data,int bytes){
   if(stream){rlEnableVertexBuffer(mesh.vboId[buffer]);stream(0x8892,bytes,data,0x88E0);}
   else UpdateMeshBuffer(mesh,buffer,data,bytes,0);
  };
  upload(0,mesh.vertices,points*3*sizeof(float));
  upload(1,mesh.texcoords,points*2*sizeof(float));
  upload(3,mesh.colors,points*4);
  upload(6,mesh.indices,indices*sizeof(unsigned short));
  rlDisableVertexBuffer();
  Mesh part=mesh;part.vertexCount=points;part.triangleCount=indices/3;
  Material paint=material;paint.maps[MATERIAL_MAP_DIFFUSE].texture=texture;
  if(!shadow)paint.shader=lighting;
  Matrix identity{};identity.m0=identity.m5=identity.m10=identity.m15=1;
  DrawMesh(part,paint,identity);
 }
};
inline GroundBatch batch;
inline void ring(V center,float radius,Color color){
 static const auto circle=[](){std::array<V,32> points{};for(int i=0;i<32;i++){float a=i*2*PI/32;points[i]={std::cos(a),std::sin(a)};}return points;}();
 for(int i=0;i<32;i++){Vector2 a=screen(center+circle[i]*radius),b=screen(center+circle[(i+1)%32]*radius);DrawLineEx(a,b,1,color);}
}
inline void init(){
 if(lighting.id)return;
 batch.init();
 lighting=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
out vec4 finalColor;
void main(){vec4 c=texture(texture0,fragTexCoord);finalColor=vec4(c.rgb*fragColor.rgb*1.3,c.a*fragColor.a);}
)GLSL");
}
inline void prepare(WorldLocation realm,Texture2D texture){
 init();auto& surface=surfaces[int(realm)];surface.texture=texture.id;
 // The raised mesh extends past the terrain cache. Its transparent border
 // must not wrap to the opposite shore when UVs leave the painted texture.
 SetTextureWrap(texture,TEXTURE_WRAP_CLAMP);
 surface.maxRise=0;surface.vertices.clear();surface.cells.clear();surface.vertices.reserve(Nodes*Nodes);surface.cells.reserve(Cells*Cells);
 for(int y=0;y<Nodes;y++)for(int x=0;x<Nodes;x++){
  V p{Min+x*Step,Min+y*Step};Vector2 flat{TerrainOriginX+(p.x-p.y)*40,90+(p.x+p.y)*20};
  V slope=terrain_height::gradient(realm,p);
  float light=std::clamp(1+.38f*(slope.x*.8f+slope.y*.65f)-.16f*(slope.x*slope.x+slope.y*slope.y),.72f,1.22f);
  unsigned char tint=static_cast<unsigned char>(std::round(light*255/1.3f));
  float rise=terrain_height::pixels(realm,p);
  surface.maxRise=std::max(surface.maxRise,rise);
  surface.vertices.push_back({p,flat,{flat.x,flat.y-rise},{flat.x/TerrainWidth,1-flat.y/TerrainHeight},{tint,tint,tint,255}});
 }
 for(int y=0;y<Cells;y++)for(int x=0;x<Cells;x++){
  int index=y*Nodes+x;float left=1e9f,right=-1e9f,top=1e9f,bottom=-1e9f;
  for(int i:{index,index+Nodes,index+Nodes+1,index+1}){auto p=surface.vertices[i].raised;left=std::min(left,p.x);right=std::max(right,p.x);top=std::min(top,p.y);bottom=std::max(bottom,p.y);}
  surface.cells.push_back({index,{left,top,right-left,bottom-top}});
 }
}
inline void draw(Texture2D texture,bool shadow=false,float maskScale=1,Vector2 maskOffset={}){
 const auto& surface=surfaces[int(game.location)];if(surface.vertices.empty())return;
 Vector2 o=screenFlat({0,0}),offset{o.x-TerrainOriginX,o.y-90};
 if(batch.active)batch.reset();
 else if(!shadow)BeginShaderMode(lighting);
 int remaining=0;
 // The raised quads project within this flat screen interval before the
 // exact bounds check. Traversal retains the original back-to-front order.
 for(int row=0;row<Cells;row++){
  float y=Min+row*Step;
  float left=std::max(y-o.x/40-Step,-y-o.y/20-2*Step);
  float right=std::min(y+(WorldW-o.x)/40+Step,-y+(WorldH+surface.maxRise-o.y)/20);
  int start=std::max(0,int(std::floor((left-Min)/Step)));
  int end=std::min(Cells-1,int(std::ceil((right-Min)/Step)));
  for(int column=start;column<=end;column++){
  const auto& cell=surface.cells[row*Cells+column];const auto& b=cell.bounds;
  if(b.x+offset.x>WorldW||b.x+b.width+offset.x<0||b.y+offset.y>WorldH||b.y+b.height+offset.y<0)continue;
  if(batch.active){
   if(batch.points+4>GroundBatch::Capacity||batch.indices+6>GroundBatch::Capacity*6){
    batch.draw(texture,shadow);batch.reset();
   }
   auto corner=[&](int i){return batch.add(i,surface.vertices[i],offset,texture,shadow,maskScale,maskOffset);};
   const auto a=corner(cell.index),b=corner(cell.index+Nodes),c=corner(cell.index+Nodes+1),d=corner(cell.index+1);
   auto* out=batch.mesh.indices+batch.indices;
   out[0]=a;out[1]=b;out[2]=c;out[3]=a;out[4]=c;out[5]=d;batch.indices+=6;
   continue;
  }
  if(remaining==0){rlCheckRenderBatchLimit(256*4);rlSetTexture(texture.id);rlBegin(RL_QUADS);remaining=256;}
  for(int index:{cell.index,cell.index+Nodes,cell.index+Nodes+1,cell.index+1}){
   const auto& v=surface.vertices[index];Color c=shadow?WHITE:v.light;rlColor4ub(c.r,c.g,c.b,c.a);
   Vector2 uv=v.uv;
   if(shadow)uv={(v.flat.x+offset.x+maskOffset.x)*maskScale/texture.width,1-(v.flat.y+offset.y+maskOffset.y)*maskScale/texture.height};
   rlTexCoord2f(uv.x,uv.y);rlVertex2f(v.raised.x+offset.x,v.raised.y+offset.y);
  }
  if(--remaining==0){rlEnd();rlSetTexture(0);}
  }
 }
 if(batch.active){batch.draw(texture,shadow);return;}
 if(remaining)rlEnd();rlSetTexture(0);if(!shadow)EndShaderMode();
}
inline void unload(){batch.unload();if(lighting.id)UnloadShader(lighting);lighting={};for(auto& s:surfaces){s.vertices.clear();s.cells.clear();s.texture=0;}}
}
