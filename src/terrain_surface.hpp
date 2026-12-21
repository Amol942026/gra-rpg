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

// Evaluate the very triangles that receive the shadow mask. Looking up
// only the hill function at the object's centre can miss a steep lip.
inline float supportHeight(WorldLocation realm,V pos){
 const auto& mesh=surfaces[int(realm)].vertices;
 const float x=(pos.x-Min)/Step,y=(pos.y-Min)/Step;
 if(mesh.empty()||x<0||y<0||x>=Cells||y>=Cells)return terrain_height::pixels(realm,pos);
 const int i=int(y)*Nodes+int(x);
 const auto h=[&](int j){return mesh[j].flat.y-mesh[j].raised.y;};
 const float u=x-int(x),v=y-int(y);
 return h(i)*(1-std::max(u,v))+h(i+Nodes+1)*std::min(u,v)+h(i+(v>u?Nodes:1))*std::abs(v-u);
}

// Keep a slightly oversized patch of static triangles resident on the GPU.
// The terrain and the live shadow mask share those vertices. Only projection
// uniforms change while the camera remains inside the patch.
struct GroundBatch {
 static constexpr int Capacity=16384;
 static constexpr float Border=96;
 Mesh mesh{};
 Material material{};
 Shader projection{};
 int originLoc=-1,samplingLoc=-1;
 const Surface* cached=nullptr;
 Vector2 anchor{};
 int width=0,height=0;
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
  projection=LoadShaderFromMemory(R"GLSL(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
uniform vec2 origin;
uniform vec4 sampling;
out vec2 fragTexCoord;
out vec4 fragColor;
void main(){
 fragTexCoord=vertexTexCoord;
 fragColor=vertexColor;
 if(sampling.z>0.){
  fragTexCoord=(vec2(vertexPosition.x,-vertexPosition.z)+sampling.xy)*sampling.zw;
  fragColor=vec4(1.);
 }
 gl_Position=mvp*vec4(vertexPosition.xy+origin,0.,1.);
}
)GLSL",R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform vec4 sampling;
uniform sampler2D texture0;
out vec4 finalColor;
void main(){
 vec4 c=texture(texture0,fragTexCoord);
 finalColor=sampling.z>0.?c:vec4(c.rgb*fragColor.rgb*1.3,c.a*fragColor.a);
}
)GLSL");
  originLoc=GetShaderLocation(projection,"origin");
  samplingLoc=GetShaderLocation(projection,"sampling");
  active=mesh.vaoId&&mesh.vboId&&mesh.vboId[0]&&mesh.vboId[1]&&mesh.vboId[3]&&mesh.vboId[6]&&material.maps&&
         projection.id&&originLoc>=0&&samplingLoc>=0;
 }
 void unload(){
  if(projection.id&&projection.id!=rlGetShaderIdDefault())UnloadShader(projection);
  projection={};cached=nullptr;
  UnloadMesh(mesh);mesh={};active=false;
  if(material.maps)MemFree(material.maps);
  material={};
 }
 void reset(){points=indices=0;slots.fill(0);}
 bool covers(const Surface& surface,Vector2 offset)const{
  return cached==&surface&&width==WorldW&&height==WorldH&&
         std::abs(anchor.x-offset.x)<Border-1&&std::abs(anchor.y-offset.y)<Border-1;
 }
 unsigned short add(int index,const Vertex& v){
  auto& slot=slots[index];
  if(slot)return slot-1;
  const int i=points++;
  slot=static_cast<unsigned short>(i+1);
  mesh.vertices[3*i]=v.raised.x;mesh.vertices[3*i+1]=v.raised.y;
  // Both renderers must sample the same precomputed ground UV. Keep the
  // unraised Y in the spare component for the projected shadow mask.
  mesh.vertices[3*i+2]=v.flat.y;
  mesh.texcoords[2*i]=v.uv.x;mesh.texcoords[2*i+1]=v.uv.y;
  const Color c=v.light;
  mesh.colors[4*i]=c.r;mesh.colors[4*i+1]=c.g;mesh.colors[4*i+2]=c.b;mesh.colors[4*i+3]=c.a;
  return static_cast<unsigned short>(i);
 }
 void refresh(){
  // A wide viewport can submit several patches in one frame. Keep the
  // original buffer capacities while earlier draws still reference them.
  UpdateMeshBuffer(mesh,0,mesh.vertices,points*3*sizeof(float),0);
  UpdateMeshBuffer(mesh,1,mesh.texcoords,points*2*sizeof(float),0);
  UpdateMeshBuffer(mesh,3,mesh.colors,points*4,0);
  UpdateMeshBuffer(mesh,6,mesh.indices,indices*sizeof(unsigned short),0);
 }
 void draw(Texture2D texture,Vector2 offset,Vector4 sampling){
  if(!indices)return;
  rlDrawRenderBatchActive();
  if(!cached)refresh();
  SetShaderValue(projection,originLoc,&offset,SHADER_UNIFORM_VEC2);
  SetShaderValue(projection,samplingLoc,&sampling,SHADER_UNIFORM_VEC4);
  Mesh part=mesh;part.vertexCount=points;part.triangleCount=indices/3;
  Material paint=material;paint.maps[MATERIAL_MAP_DIFFUSE].texture=texture;
  paint.shader=projection;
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
 init();batch.cached=nullptr;auto& surface=surfaces[int(realm)];surface.texture=texture.id;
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
 // Precompute the same projection for both paths. Invert Y before
 // multiplying so the shader and the fallback round at the same step.
 const Vector4 sampling=shadow?Vector4{offset.x+maskOffset.x,texture.height/maskScale-(offset.y+maskOffset.y),
                                      maskScale/texture.width,maskScale/texture.height}:Vector4{};
 const float padding=batch.active?GroundBatch::Border:0;
 bool split=false;
 if(batch.active){
  if(batch.covers(surface,offset)){batch.draw(texture,offset,sampling);return;}
  batch.cached=nullptr;batch.reset();
 }
 else if(!shadow)BeginShaderMode(lighting);
 int remaining=0;
 // The raised quads project within this flat screen interval before the
 // exact bounds check. Traversal retains the original back-to-front order.
 for(int row=0;row<Cells;row++){
  float y=Min+row*Step;
  float left=std::max(y-(o.x+padding)/40-Step,-y-(o.y+padding)/20-2*Step);
  float right=std::min(y+(WorldW+padding-o.x)/40+Step,-y+(WorldH+padding+surface.maxRise-o.y)/20);
  int start=std::max(0,int(std::floor((left-Min)/Step)));
  int end=std::min(Cells-1,int(std::ceil((right-Min)/Step)));
  for(int column=start;column<=end;column++){
  const auto& cell=surface.cells[row*Cells+column];const auto& b=cell.bounds;
  if(b.x+offset.x>WorldW+padding||b.x+b.width+offset.x< -padding||b.y+offset.y>WorldH+padding||b.y+b.height+offset.y< -padding)continue;
  if(batch.active){
   if(batch.points+4>GroundBatch::Capacity||batch.indices+6>GroundBatch::Capacity*6){
    batch.draw(texture,offset,sampling);batch.reset();split=true;
   }
   auto corner=[&](int i){return batch.add(i,surface.vertices[i]);};
   const auto a=corner(cell.index),b=corner(cell.index+Nodes),c=corner(cell.index+Nodes+1),d=corner(cell.index+1);
   auto* out=batch.mesh.indices+batch.indices;
   out[0]=a;out[1]=b;out[2]=c;out[3]=a;out[4]=c;out[5]=d;batch.indices+=6;
   continue;
  }
  if(remaining==0){rlCheckRenderBatchLimit(256*4);rlSetTexture(texture.id);rlBegin(RL_QUADS);remaining=256;}
  for(int index:{cell.index,cell.index+Nodes,cell.index+Nodes+1,cell.index+1}){
   const auto& v=surface.vertices[index];Color c=shadow?WHITE:v.light;rlColor4ub(c.r,c.g,c.b,c.a);
   Vector2 uv=v.uv;
   if(shadow)uv={(v.flat.x+sampling.x)*sampling.z,(sampling.y-v.flat.y)*sampling.w};
   rlTexCoord2f(uv.x,uv.y);rlVertex2f(v.raised.x+offset.x,v.raised.y+offset.y);
  }
  if(--remaining==0){rlEnd();rlSetTexture(0);}
  }
 }
 if(batch.active){
  batch.draw(texture,offset,sampling);
  if(!split){batch.cached=&surface;batch.anchor=offset;batch.width=WorldW;batch.height=WorldH;}
  return;
 }
 if(remaining)rlEnd();rlSetTexture(0);if(!shadow)EndShaderMode();
}
inline void unload(){batch.unload();if(lighting.id)UnloadShader(lighting);lighting={};for(auto& s:surfaces){s.vertices.clear();s.cells.clear();s.texture=0;}}
}
