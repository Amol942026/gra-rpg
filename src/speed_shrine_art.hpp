#pragma once
#include "generated/field_cycles.hpp"
namespace shrine_art {
constexpr int DrawType=23,Cell=200,Height=320,Width=Cell*FieldRealms.size(),Rows=Game::ShrineCount;
constexpr float Scale=.5f;
inline Texture2D atlas{},outline{};
inline std::array<unsigned char,Width*Height*Rows> alpha{};
inline Color accent(int kind){
 if(kind==Game::DefenseGift)return rgb(110,207,255);
 return kind==Game::AttackGift?rgb(255,131,102):Gold;
}

inline void load(){
 // One row per gift, one column per field. Keep their masks and UVs together.
 Image sheet=GenImageColor(Width,Height*Rows,BLANK);
 if(!sheet.data)return;
 const char* const files[Rows]={"assets/media/swift-shrines/shrines.png","assets/media/attack-shrines/shrines.png","assets/media/defense-shrines/shrines.png"};
 for(int k=0;k<Rows;k++){
  Image image=LoadImage(files[k]);
  if(image.data&&image.width==Width&&image.height==Height){
   const int start=k*Width*Height;
   Color* pixels=LoadImageColors(image);
   std::copy_n(pixels,Width*Height,static_cast<Color*>(sheet.data)+start);
   for(int i=0;i<Width*Height;i++)alpha[start+i]=pixels[i].a;
   UnloadImageColors(pixels);
  }else TraceLog(LOG_WARNING,"SHRINES: Missing or invalid atlas %s",files[k]);
  if(image.data)UnloadImage(image);
 }
 atlas=LoadTextureFromImage(sheet);
 UnloadImage(sheet);
 GenTextureMipmaps(&atlas);
 SetTextureFilter(atlas,TEXTURE_FILTER_TRILINEAR);
 outline=atlasOutline(alpha.data(),Width,Height*Rows,Cell,Height,4);
}
inline void unload(){
 if(atlas.id)UnloadTexture(atlas);
 if(outline.id)UnloadTexture(outline);
 atlas=outline={};alpha.fill(0);
}
inline Rectangle bounds(Vector2 p){return {p.x-Cell*Scale*.5f,p.y-284*Scale,Cell*Scale,Height*Scale};}
inline bool contains(int kind,Vector2 p,Vector2 point){
 const auto r=bounds(p);
 const auto* s=game.shrine(kind);
 if(!s)return false;
 point=caldera_tree_fit::Foundation(s->pos,p,r,30).unproject(point);
 const int index=regionIndex(game.location);
 if(!atlas.id||index<0||kind<0||kind>=Rows||!CheckCollisionPointRec(point,r))return false;
 const int x=int((point.x-r.x)/Scale),y=int((point.y-r.y)/Scale);
 return x>=0&&x<Cell&&y>=0&&y<Height&&alpha[(kind*Height+y)*Width+index*Cell+x]>96;
}
inline void draw(int kind,Vector2 p,float opacity=1.f,bool shadow=false){
 const auto* s=game.shrine(kind);
 if(!atlas.id||!s)return;
 const int index=regionIndex(game.location);
 const Rectangle frame{float(index*Cell),float(kind*Height),Cell,Height},area=bounds(p);
 if(shadow){DrawTexturePro(atlas,frame,area,{},0,WHITE);return;}
 const bool spent=s->spent;
 static const Color stone[]={rgb(191,205,186),rgb(217,205,187),rgb(202,189,193),rgb(168,196,178),rgb(208,219,230)};
 const caldera_tree_fit::Foundation base(s->pos,p,area,30);
 if(hovered.kind==HoverKind::Shrine&&hovered.index==kind)
  base.paint(outline,frame,spent?Muted:accent(kind));
 const float fading=spent?std::clamp(1.f-s->pulseLeft/Game::ShrinePulseDuration,0.f,1.f):0.f;
 base.paint(atlas,frame,Fade(ColorLerp(stone[index],rgb(110,121,125),fading),opacity));
 static const Color light[Rows]={rgb(255,191,73),rgb(255,74,37),rgb(41,154,255)};
 if(!spent)ridge_art::radiance({p.x,p.y-60},60,56,Fade(light[kind],.23f*opacity));
}
// Split the orbit at the pedestal, keeping the luminous trails outside the
// shadow and the marsh lantern's material pass. No particles live past the gift.
inline void activation(int kind,Vector2 p,float left,float opacity,bool front){
 if(left<=0)return;
 const float time=Game::ShrinePulseDuration-left;
 const float strength=interaction_motion::sample(interaction_motion::Burst,time)*opacity;
 if(strength<=0)return;
 const float rise=interaction_motion::sample(interaction_motion::Rise,time);
 const Color hue=kind==Game::SpeedGift?rgb(255,182,46):kind==Game::AttackGift?rgb(255,67,22):rgb(48,163,255);
 const Color core=ColorLerp(hue,WHITE,.76f);
 auto stroke=[&](Vector2 a,Vector2 b,float width,float intensity){
  const float power=strength*intensity;
  line(a.x,a.y,b.x,b.y,Fade(hue,.20f*power),width*3.1f);
  line(a.x,a.y,b.x,b.y,Fade(hue,.78f*power),width*1.35f);
  line(a.x,a.y,b.x,b.y,Fade(core,power),std::max(.65f,width*.54f));
 };
 // A ripple on the ground ties the blessing to the actual base, even on a slope.
 const float radius=38+rise*41;
 const auto rim=[&](float a){return Vector2{p.x+radius*std::cos(a),p.y+radius*.34f*std::sin(a)};};
 if(!front){
  ridge_art::radiance(p,184,68,Fade(hue,.67f*strength));
  ridge_art::radiance({p.x,p.y-68},200,220,Fade(hue,.52f*strength));
 }
 for(int i=0;i<32;i++){
  const float a=(i+(front?0:32))*PI/32.f;
  stroke(rim(a),rim(a+PI/32.f),1.6f,.68f*(1-rise));
 }
 if(kind==Game::SpeedGift){
  // Fast, tapering ribbons climb in helices around the winged boot.
  for(int arm=0;arm<3;arm++){
   const float phase=time*8.6f+arm*2*PI/3;
   auto wind=[&](float t){
    const float a=phase-2.95f*t,r=46+10*std::sin(PI*rise)+arm*3;
    return Vector2{p.x+r*std::cos(a),p.y-16-98*rise-arm*13+28*t+17*std::sin(a)};
   };
   for(int i=0;i<24;i++){
    const float t=i/24.f;
    if((std::sin(phase-2.95f*t)>0)!=front)continue;
    stroke(wind(t),wind(t+1/24.f),.65f+3.1f*std::sin(PI*(t+.02f)),1-t*.86f);
   }
   if((std::sin(phase)>0)==front)ridge_art::radiance(wind(0),25,21,Fade(core,.9f*strength));
  }
 }
 if(!front)return;
 const Vector2 emblem{p.x,p.y-58};
 ridge_art::radiance(emblem,89,87,Fade(hue,.54f*strength));
 if(kind==Game::AttackGift){
  // Stagger the strokes so the second blade cuts across the first.
  for(int side:{-1,1}){
   const float head=(time-(side>0?.16f:.035f))/.34f;
   auto blade=[&](float t){
    return Vector2{emblem.x+side*(113*t-56+9*std::sin(PI*t)),emblem.y+53-122*t};
   };
   for(int i=0;i<32;i++){
    const float t=i/32.f,age=head-t;
    if(age<0||age>1.55f)continue;
    stroke(blade(t),blade(t+1/32.f),1.2f+5*std::sin(PI*t),std::min(1.f,1.55f-age));
   }
   if(head>0&&head<1)ridge_art::radiance(blade(head),36,33,Fade(core,strength*std::sin(PI*head)));
  }
 }else if(kind==Game::DefenseGift){
  // Facets and two nested rims grow outwards from the shield on the stone.
  const float s=15+38*rise;
  const Vector2 c{emblem.x,emblem.y-15*rise};
  for(float size:{s,.83f*s}){
   const Vector2 ring[]={{0,-1},{.45f,-.79f},{.88f,-.69f},{.79f,.13f},{.53f,.62f},{0,1.04f},
                         {-.53f,.62f},{-.79f,.13f},{-.88f,-.69f},{-.45f,-.79f}};
   auto vertex=[&](int i){return Vector2{c.x+size*ring[i%10].x,c.y+size*ring[i%10].y};};
   for(int i=0;i<10;i++){
    const auto a=vertex(i),b=vertex(i+1);
    if(size==s)poly({c,a,b},Fade(hue,(i%2?.24f:.12f)*strength));
    stroke(a,b,size==s?2.8f:1.2f,size==s?1.f:.74f);
   }
  }
  ridge_art::radiance({c.x,c.y-s},38,25,Fade(core,strength));
 }
 // Sparks are keyed to the event, never to the global or loot RNG.
 for(int i=0;i<24;i++){
  const float t=(time-.018f*((i*7)%23))/(kind==Game::AttackGift?.66f:1.04f);
  if(t<=0||t>=1)continue;
  const float a=i*2.399963f,r=35.f+(i*17)%40;
  const float x=std::cos(a)*r,y=std::sin(a)*r;
  auto point=[&](float u){
   if(kind==Game::AttackGift)return Vector2{emblem.x+x*u,emblem.y+(y-30)*u+31*u*u};
   const float angle=a+(kind==Game::SpeedGift?5.f:1.f)*u;
   return Vector2{p.x+r*std::cos(angle),p.y+16*std::sin(angle)-u*(90+(i*13)%70)};
  };
  const float power=strength*std::sin(t*PI);
  const auto tip=point(t);
  if(kind==Game::DefenseGift)diamond(tip.x,tip.y,2.4f,4.2f,Fade(core,power));
  else stroke(tip,point(t-.065f),1.7f,std::sin(t*PI));
  ridge_art::radiance(tip,15,15,Fade(hue,.8f*power));
 }
}
// The gift follows its own countdown (including after travel or loading a
// save). The short activation pulse belongs only to the stone pedestal.
inline void gifts(Vector2 feet,bool front){
 if(game.dead())return;
 for(int k=0;k<Rows;++k){
  const double left=game.shrineSeconds(k);
  if(left<=0)continue;
  const bool wind=k==Game::SpeedGift,attack=k==Game::AttackGift;
  const float time=float(Game::ShrineDuration-left);
  const float cycle=wind?1.14f:attack?1.82f:2.7f;
  const float phase=time/cycle;
  const float strength=std::min(1.f,float(left)*3.f);
  const Color hue=wind?rgb(255,185,40):attack?rgb(255,69,21):rgb(53,171,255);
  const Color core=ColorLerp(hue,WHITE,.72f);
  const int count=wind?2:3;
  const float radius=wind?32.f:attack?36.f:42.f;
  const float level=wind?12.f:attack?52.f:30.f;
  const float drift=wind?1.f:attack?-1.f:1.f;
  if(!front)ridge_art::radiance({feet.x,feet.y-level},radius*2.7f,wind?45.f:75.f,Fade(hue,.34f*strength));
  for(int m=0;m<count;m++){
   const float f=phase+float(m)/count;
   const float step=(f-std::floor(f))*field_cycles::loop.size();
   const int i=int(step)%int(field_cycles::loop.size());
   const auto a=field_cycles::loop[i],b=field_cycles::loop[(i+1)%field_cycles::loop.size()];
   const float lift=a.lift+(b.lift-a.lift)*(step-i);
   const float glow=strength*(a.light+(b.light-a.light)*(step-i));
   const float angle=drift*(2*PI*f)+k*1.72f;
   const float trail=wind?2.36f:attack?1.38f:1.72f;
   const auto point=[&](float t){
    float theta=angle-drift*t*trail;
    return Vector2{feet.x+radius*std::cos(theta),feet.y-level+10*std::sin(theta)-lift+
            (wind?10*t:attack?20*t-6*std::sin(PI*t):2*t)};
   };
   const auto stroke=[&](Vector2 u,Vector2 v,float width,float power){
    line(u.x,u.y,v.x,v.y,Fade(hue,.24f*power),width*2.7f);
    line(u.x,u.y,v.x,v.y,Fade(hue,power),width);
    line(u.x,u.y,v.x,v.y,Fade(core,power),width*.43f);
   };
   for(int j=0;j<16;++j){
    const float t=j/16.f;
    if((std::sin(angle-drift*trail*(t+.03125f))>=0)!=front)continue;
    const float w=wind?2.5f:attack?3.7f:1.6f;
    stroke(point(t),point(t+.0625f),w*(1-.74f*t),glow*(1-t*t));
    if(wind&&j<13){
     Vector2 u=point(t),v=point(t+.0625f);u.y+=5;v.y+=5;
     line(u.x,u.y,v.x,v.y,Fade(core,.78f*glow*(1-t)),1.2f);
    }
   }
   if((std::sin(angle)>=0)!=front)continue;
   const Vector2 p=point(0);
   ridge_art::radiance(p,28,30,Fade(hue,glow));
   if(wind){
    const float dir=-std::sin(angle);
    for(float dx:{0.f,6.f}){
     Vector2 tip{p.x+dx*dir,p.y};
     for(float side:{-1.f,1.f})stroke({tip.x-dir*6,tip.y+side*4},tip,2.4f,glow);
    }
   }else if(attack){
    // Three bright, tangentially moving sword points above the belt.
    const float dx=std::sin(angle)*.58f;
    stroke({p.x-8*dx,p.y+8},{p.x+10*dx,p.y-10},3.6f,glow);
    stroke({p.x-5*dx-5,p.y+5-5*dx},{p.x-5*dx+5,p.y+5+5*dx},2.4f,glow);
    diamond(p.x-9*dx,p.y+10,1.9f,2.4f,Fade(core,glow));
    diamond(p.x+8*dx-4,p.y-16-lift,1.2f,2.2f,Fade(hue,glow));
   }else{
    const Vector2 shield[]={{-7,-7},{0,-9},{7,-7},{6,2},{0,9},{-6,2}};
    for(int j=0;j<6;++j){
     auto u=shield[j],v=shield[(j+1)%6];u.x+=p.x;u.y+=p.y;v.x+=p.x;v.y+=p.y;
     DrawTriangle(p,v,u,Fade(hue,.61f*glow));stroke(u,v,1.9f,glow);
    }
    stroke({p.x,p.y-7},{p.x,p.y+6},1.6f,glow);
   }
  }
 }
}
inline void chevrons(Vector2 center,float size){
 for(float dx:{-.95f,.05f}){
  const float x=center.x+dx*size,y=center.y;
  line(x,y-size,x+size*.87f,y,Gold,1.8f);
  line(x,y+size,x+size*.87f,y,Gold,1.8f);
 }
}
inline void marker(int kind,Vector2 p,float size){
 if(kind==Game::SpeedGift){chevrons(p,size);return;}
 if(kind==Game::DefenseGift){
  const float x=p.x,y=p.y,s=size*1.1f;
  const Color blue=accent(kind);
  const Vector2 a{x-s,y-s},b{x+s,y-s},c{x+s*.82f,y+s*.27f},d{x,y+s*1.1f},e{x-s*.82f,y+s*.27f};
  DrawTriangle(a,e,d,blue);DrawTriangle(a,d,b,blue);DrawTriangle(b,d,c,blue);
  line(x,y-s*.72f,x,y+s*.43f,rgb(30,95,149),1.f);
  return;
 }
 const Color hot=accent(kind);
 for(int sign:{-1,1}){
  const float d=sign*size;
  line(p.x-d,p.y+size,p.x+d,p.y-size,hot,1.8f);
  line(p.x-d*.9f,p.y+size*.22f,p.x-d*.22f,p.y+size*.9f,Gold,1.2f);
 }
}
inline Rectangle timerArea(int row){return {30,156.f+row*32,173,28};}
inline bool overTimer(Vector2 point){
 int row=0;
 for(int k=0;k<Rows;k++)if(game.shrineSeconds(k)>0&&CheckCollisionPointRec(point,timerArea(row++)))return true;
 for(Spell s:{Spell::StoneSkin,Spell::Fury})if(game.enchantmentTime(s)>0&&CheckCollisionPointRec(point,timerArea(row++)))return true;
 return false;
}
inline void timer(){
 int row=0;
 for(int k=0;k<Rows;k++){
  const double seconds=game.shrineSeconds(k);
  if(seconds<=0)continue;
  const auto box=timerArea(row++);
  const float x=box.x,y=box.y;
  DrawRectangleRec(box,Fade(Ink,.89f));
  marker(k,{x+13,y+13},4);
  txt(Game::ShrineTypes[k].label,x+27,y+6,12,Text);
  txt("+30%",x+88,y+6,12,accent(k));
  txt(TextFormat("%d s",int(std::ceil(seconds))),x+133,y+6,12,Text);
  rect(x,y+26,box.width*float(seconds/Game::ShrineDuration),2,accent(k));
 }
 for(Spell s:{Spell::StoneSkin,Spell::Fury}){
  const double seconds=game.enchantmentTime(s);
  if(seconds<=0)continue;
  const auto box=timerArea(row++);
  const Color color=spell_art::tint(s);
  DrawRectangleRec(box,Fade(Ink,.89f));
  spell_art::icon(s,box.x+14,box.y+13,.43f);
  txt(s==Spell::StoneSkin?"SKÓRA":"FURIA",box.x+30,box.y+6,12,Text);
  txt("+20%",box.x+88,box.y+6,12,color);
  txt(TextFormat("%d s",int(std::ceil(seconds))),box.x+133,box.y+6,12,Text);
  rect(box.x,box.y+26,box.width*float(seconds/EnchantmentDuration),2,color);
 }
}
}
