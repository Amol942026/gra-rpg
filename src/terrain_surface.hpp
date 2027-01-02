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
inline Texture2D turf{};
inline int turfMapping=-1;

// Empty corners in one half of the diamond can store the other half.
// Keep a duplicate row at each end for bilinear taps across the fold.
// The separation in projected Y must exceed two radii of the *whole*
// shadow receiver (also the cells extending past the walkable area).
constexpr int FoldPadding=144;
constexpr int FoldRows=((TerrainCacheHeight+1)/2+FoldPadding+15)/16*16;
constexpr bool FoldFits=TerrainCacheWidth%2==0&&FoldRows+2<TerrainCacheHeight&&
 TerrainWidth*.25f+float(FoldRows)*TerrainHeight/TerrainCacheHeight>Cells*Step*40+16;
inline bool folded(Texture2D t){
 return FoldFits&&t.width==TerrainCacheWidth&&t.height==FoldRows+2;
}
inline Vector4 groundMapping(Texture2D t,bool flat=false){
 return folded(t)?Vector4{float(TerrainCacheHeight),.5f/t.width,flat?-2.f:-1.f,float(FoldRows)}:Vector4{};
}
// Shared between the baked ground and its live detail pass. The small
// stationary displacement breaks up rows of identical clumps on long slopes.
inline constexpr char GrassCoordinates[]=R"GLSL(
vec2 grassUV(vec2 projected){
 vec2 p=projected/7.15;
 return p+.067*sin(p.yx*vec2(2.41,1.94)+p*vec2(.91,-1.23))
         +.039*sin(p*vec2(3.43,2.77)-p.yx*vec2(1.81,2.94));
}
)GLSL";
// Both the indexed batch and the fallback use identical coordinates.
// sampling.z > 0 selects a live shadow, 0 an ordinary cache, negative
// values a folded cache. The flat map export uses the unlit variant.
inline const std::string SurfaceFragment=std::string(R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform vec4 sampling;
uniform vec4 exportArea;
uniform sampler2D texture0;
uniform sampler2D blades;
uniform vec4 bladeUV;
out vec4 finalColor;
)GLSL")+GrassCoordinates+R"GLSL(
void main(){
 vec2 uv=fragTexCoord;
 // Only a rectangular map overview can see the unused corners.
 if(sampling.z< -1.5){
  vec2 radius=abs(vec2(uv.x-.5,1.-uv.y)*exportArea.xy-vec2(0.,exportArea.z));
  if(radius.x+radius.y>exportArea.w){finalColor=vec4(0.);return;}
 }
 if(sampling.z<0.){
  // Preserve the sampler's bilinear tap weights on both sides of
  // the fold. Use integral texel phases to avoid losing the low bits
  // when shifting U or rescaling V in normalized coordinates.
  uvec2 fixedUV=uvec2(clamp(uv,vec2(sampling.y,0.),vec2(1.-sampling.y,1.))*4194304.);
  uint rows=uint(sampling.x);
  uint phase=(fixedUV.y>>14u)*rows+(((fixedUV.y&16383u)*rows+8192u)>>14u);
  float y=clamp(float(phase)*(1./256.),.5,sampling.x-.5);
  float upper=step(sampling.w,y);
  uv.x=float(fixedUV.x^(uint(upper)<<21u))*(1./4194304.);
  uv.y=(y-upper*sampling.w+1.00048828125)/(sampling.w+2.);
 }
 vec4 c=texture(texture0,uv);
 // Recover the painted strands at display resolution, before lighting.
 // The unwrapped UV is continuous across the cache fold and all slopes.
 if(bladeUV.x>0. && sampling.z>=-1. && sampling.z<=0.){
  vec2 p=grassUV(fragTexCoord*bladeUV.xy+bladeUV.zw);
  vec4 blade=texture(blades,p,-.54);
  vec4 broad=textureLod(blades,p,3.35);
  vec4 flank=texture(blades,p+vec2(.0012,.0018),-.36);
  float mask=smoothstep(.002,.047,c.g-c.r)*smoothstep(.0,.032,c.g-c.b);
  // Vary strand contrast between clearings without shifting the roots.
  float cover=textureLod(blades,mat2(.91,-.41,.41,.91)*p*.67+vec2(.34,.48),3.7).a;
  vec3 fiber=(blade.rgb-broad.rgb)*vec3(1.26,1.30,1.13);
  float relief=clamp(.18*(blade.a-broad.a)+.31*(blade.a-flank.a),-.046,.064);
  vec3 detail=fiber+vec3(1.,1.,.51)*relief;
  c.rgb+=mask*mix(.39,.92,smoothstep(.22,.55,cover))*clamp(detail,-.38*c.rgb,vec3(.104,.115,.066));
 }
 finalColor=sampling.z>0.||sampling.z< -1.5?c:vec4(c.rgb*fragColor.rgb*1.3,c.a*fragColor.a);
}
)GLSL";
inline int lightingMapping=-1;
// Material slots 0..3 are also used by the immediate-mode renderer.
// Keep the original turf bound across any number of terrain batch flushes.
struct TurfPass {
 static constexpr int Slot=7;
 Shader shader;
 int mapping;
 static int configure(Shader shader){
  if(!shader.id||shader.id==rlGetShaderIdDefault())return -1;
  const int unit=Slot;
  SetShaderValue(shader,GetShaderLocation(shader,"blades"),&unit,SHADER_UNIFORM_INT);
  return GetShaderLocation(shader,"bladeUV");
 }
 TurfPass(Shader program,int loc,bool forest):shader(program),mapping(forest&&turf.id?loc:-1){
  if(mapping<0)return;
  constexpr float tile=40.f;
  const Vector4 uv={TerrainWidth/tile,-TerrainHeight/tile,-TerrainOriginX/tile,(TerrainHeight-90)/tile};
  SetShaderValue(shader,mapping,&uv,SHADER_UNIFORM_VEC4);
  rlActiveTextureSlot(Slot);rlEnableTexture(turf.id);rlActiveTextureSlot(0);
 }
 ~TurfPass(){
  if(mapping<0)return;
  rlActiveTextureSlot(Slot);rlDisableTexture();rlActiveTextureSlot(0);
  const Vector4 off{};
  SetShaderValue(shader,mapping,&off,SHADER_UNIFORM_VEC4);
 }
};

inline void foldTerrain(RenderTexture2D& target){
 if(!FoldFits||lightingMapping<0||!target.id||target.texture.width!=TerrainCacheWidth||
    target.texture.height!=TerrainCacheHeight)return;
 Shader fold=LoadShaderFromMemory(nullptr,R"GLSL(#version 330
uniform sampler2D texture0;
uniform int offsetY;
out vec4 finalColor;
void main(){
 ivec2 size=textureSize(texture0,0);
 ivec2 low=ivec2(gl_FragCoord.xy)-ivec2(0,1);
 ivec2 high=ivec2((low.x+size.x/2)%size.x,low.y+offsetY);
 vec4 a=low.y>=0?texelFetch(texture0,low,0):vec4(0.);
 vec4 b=high.y<size.y?texelFetch(texture0,high,0):vec4(0.);
 finalColor=max(a,b);
}
)GLSL");
 if(!fold.id||fold.id==rlGetShaderIdDefault())return;
 const int offsetLoc=GetShaderLocation(fold,"offsetY");
 if(offsetLoc<0){UnloadShader(fold);return;}
 auto result=render_targets::colorOnly(TerrainCacheWidth,FoldRows+2);
 if(result.id&&result.texture.id){
  BeginTextureMode(result);
  rlSetBlendFactors(RL_ONE,RL_ZERO,RL_FUNC_ADD);
  BeginBlendMode(BLEND_CUSTOM);BeginShaderMode(fold);
  SetShaderValue(fold,offsetLoc,&FoldRows,SHADER_UNIFORM_INT);
  DrawTextureRec(target.texture,{0,0,float(TerrainCacheWidth),float(FoldRows+2)},{0,0},WHITE);
  EndShaderMode();EndBlendMode();EndTextureMode();
  UnloadRenderTexture(target);target=result;
  SetTextureFilter(target.texture,TEXTURE_FILTER_BILINEAR);
 }else if(result.id)UnloadRenderTexture(result);
 UnloadShader(fold);
}

// CPU readback is reserved for full-map exports and QA. Copy exact
// source texels inside the receiver and clear unused corners.
inline Image flatImage(Texture2D texture){
 Image rows=LoadImageFromTexture(texture);
 if(!rows.data||!folded(texture))return rows;
 Image flat=GenImageColor(TerrainCacheWidth,TerrainCacheHeight,BLANK);
 if(!flat.data){UnloadImage(rows);return {};}
 const auto* src=static_cast<const Color*>(rows.data);auto* dst=static_cast<Color*>(flat.data);
 constexpr int w=TerrainCacheWidth,h=TerrainCacheHeight;
 for(int y=0;y<h;y++){
  float flatY=(h-y-.5f)*TerrainHeight/h;
  float radius=Cells*Step*20+5-std::abs(flatY-(90+MapSize*20));
  if(radius<=0)continue;
  const int span=std::min(w/2,int(std::ceil(radius*2*w/TerrainWidth)));
  const int shift=y<FoldRows?0:w/2;
  const auto* from=src+(1+y%FoldRows)*w+w/2;
  auto* to=dst+y*w+w/2;
  std::copy_n(from+shift-span,span,to-span);
  std::copy_n(from-shift,span,to);
 }
 UnloadImage(rows);
 return flat;
}
inline void flatMap(Texture2D texture,Rectangle dst){
 if(folded(texture)){
  BeginShaderMode(lighting);
  const auto mapping=groundMapping(texture,true);
  const Vector4 clip={TerrainWidth*.5f,float(TerrainHeight),90.f+MapSize*20,Cells*Step*20+5};
  SetShaderValue(lighting,GetShaderLocation(lighting,"exportArea"),&clip,SHADER_UNIFORM_VEC4);
  SetShaderValue(lighting,lightingMapping,&mapping,SHADER_UNIFORM_VEC4);
 }
 DrawTexturePro(texture,{0,0,float(texture.width),-float(texture.height)},dst,{0,0},0,WHITE);
 if(folded(texture))EndShaderMode();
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
 int originLoc=-1,samplingLoc=-1,turfLoc=-1;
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
)GLSL",SurfaceFragment.c_str());
  turfLoc=TurfPass::configure(projection);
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
 combat_markers::ring(center,radius,color);
}
inline void init(){
 if(lighting.id)return;
 batch.init();
 lighting=LoadShaderFromMemory(nullptr,SurfaceFragment.c_str());
 lightingMapping=GetShaderLocation(lighting,"sampling");
 turfMapping=TurfPass::configure(lighting);
}
inline void prepare(WorldLocation realm,RenderTexture2D& target){
 init();batch.cached=nullptr;
 foldTerrain(target);
 const Texture2D texture=target.texture;
 auto& surface=surfaces[int(realm)];surface.texture=texture.id;
 // Folded UVs clamp the original map first. After the horizontal
 // translation the sampler must filter through the middle of the map.
 SetTextureWrap(texture,folded(texture)?TEXTURE_WRAP_REPEAT:TEXTURE_WRAP_CLAMP);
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
                                      maskScale/texture.width,maskScale/texture.height}:groundMapping(texture);
 const TurfPass detail(batch.active?batch.projection:lighting,batch.active?batch.turfLoc:turfMapping,
                       !shadow&&game.location==WorldLocation::Forest);
 const float padding=batch.active?GroundBatch::Border:0;
 bool split=false;
 if(batch.active){
  if(batch.covers(surface,offset)){batch.draw(texture,offset,sampling);return;}
  batch.cached=nullptr;batch.reset();
 }
 else if(!shadow){
  BeginShaderMode(lighting);
  SetShaderValue(lighting,lightingMapping,&sampling,SHADER_UNIFORM_VEC4);
 }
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
inline void unload(){
 if(turf.id)UnloadTexture(turf);
 turf={};turfMapping=-1;
 batch.unload();if(lighting.id)UnloadShader(lighting);lighting={};lightingMapping=-1;for(auto& s:surfaces){s.vertices.clear();s.cells.clear();s.texture=0;}}
}
