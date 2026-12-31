#pragma once
// Ground decals share the anchor of the sprite. Offset in the two
// isometric axes before sampling the height, also on the far side of a hill.
namespace ground_support {
struct Surface {
 V at;
 Vector2 center;
 float height;
 Surface(V pos,Vector2 p):at(pos),center(p),height(terrain_height::pixels(game.location,pos)){}
 Vector2 sample(float x,float y)const{
  const V delta{x/80+y/40,y/40-x/80};
  return {center.x+x,center.y+y+height-terrain_height::pixels(game.location,at+delta)};
 }
};
// Local tangent of a resting body. Its painted height contains both ground
// depth and vertical relief. Only the former foreshortens on a slope.
struct Plane {
 float bank=0,depth=1,shift=0;
 bool level()const{return bank==0&&depth==1&&shift==0;}
 Vector2 map(Vector2 p)const{return {p.x,p.y*depth+p.x*bank+shift};}
 Vector2 inverse(Vector2 p)const{return {p.x,(p.y-p.x*bank-shift)/depth};}
 Rectangle bounds(Rectangle r)const{
  const float a=map({r.x,r.y}).y,b=map({r.x+r.width,r.y}).y;
  return {r.x,std::min(a,b),r.width,r.height*depth+std::abs(a-b)};
 }
 // Also used for the ridge shadow pass. The other fields project the
 // entire flat shadow mask onto the terrain mesh once, at composition.
 struct Scope {
  bool tilted;
  explicit Scope(const Plane& p):tilted(!p.level()){
   if(tilted){
    const float matrix[]={1,p.bank,0,0,0,p.depth,0,0,0,0,1,0,0,p.shift,0,1};
    rlPushMatrix();rlMultMatrixf(matrix);
   }
  }
  ~Scope(){if(tilted)rlPopMatrix();}
  Scope(const Scope&)=delete;
  Scope& operator=(const Scope&)=delete;
 };
};
// Offsets are measured in flat isometric pixels relative to the unit's feet.
// The slide after the final blow is part of the footprint, not an altitude.
struct Landing {
 Surface floor;
 Vector2 slide;
 Landing(V pos,Vector2 feet,Vector2 rest):floor(pos,{}),slide{rest.x-feet.x,rest.y-feet.y}{}
 float lift(float x,float y)const{
  const auto point=floor.sample(x+slide.x,y+slide.y);
  return point.y-(y+slide.y);
 }
 Plane tangent(Vector2 ground,Vector2 pivot,float weight,float width,float depthFraction)const{
  if(weight<=0)return {};
  const float x=ground.x,y=ground.y,d=width*.5f;
  const float bank=(lift(x+width,y)-lift(x-width,y))/(2*width)*weight;
  const float pitch=(lift(x,y+d)-lift(x,y-d))/(2*d);
  const float stretch=std::clamp(pitch*depthFraction,-.48f,.48f)*weight;
  return {bank,1+stretch,weight*lift(x,y)-bank*pivot.x-stretch*pivot.y};
 }
};
inline void decal(V pos,Vector2 base,Texture2D texture,Rectangle src,Rectangle rect,Color tint){
 const Surface ground(pos,base);
 constexpr int cols=6,rows=3;
 Vector2 points[rows+1][cols+1];
 for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++)
  points[j][i]=ground.sample(rect.x-base.x+rect.width*i/cols,rect.y-base.y+rect.height*j/rows);
 const float u=src.x+(src.width<0?-src.width:0);
 auto emit=[&](int i,int j){
  rlTexCoord2f((u+src.width*i/cols)/texture.width,(src.y+src.height*j/rows)/texture.height);
  rlVertex2f(points[j][i].x,points[j][i].y);
 };
 rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(tint.r,tint.g,tint.b,tint.a);
 for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
  emit(i,j);emit(i,j+1);emit(i+1,j+1);emit(i+1,j);
 }
 rlEnd();rlSetTexture(0);
}
inline void contact(V pos,Vector2 base,float width,float depth,int opacity){
 if(base.x+width<0||base.x-width>WorldW||base.y+depth*3<0||base.y-depth*3>WorldH)return;
 const Surface ground(pos,base);
 static const auto disk=[](){
  std::array<Vector2,20> points{};
  for(int i=0;i<20;i++)points[i]={std::cos(i*PI*.1f),std::sin(i*PI*.1f)};
  return points;
 }();
 // Keep the near rim of the foot dark, then fall off into the cast shadow.
 const auto center=ground.sample(0,depth*.23f);
 const auto emit=[](Vector2 p,int a){rlColor4ub(16,12,16,(unsigned char)a);rlVertex2f(p.x,p.y);};
 const auto edge=[&](Vector2 v){return ground.sample(v.x*width,(v.y+.16f)*depth);};
 Vector2 prev=edge(disk.back());
 rlBegin(RL_TRIANGLES);
 for(Vector2 v:disk){
  const Vector2 next=edge(v);
  emit(center,opacity);emit(next,0);emit(prev,0);prev=next;
 }
 rlEnd();
}
}
