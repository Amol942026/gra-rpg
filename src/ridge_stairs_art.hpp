#pragma once
// Included inside ridge_art. The projection of every tread and ice bank uses
// the same world coordinates as the walkable incline and its three locks.
inline void ridgeStamp(int cell,V ground,float width,float height,bool flip=false){
 const auto p=screen(ground);
 // Inset the atlas sampling rectangle; the opaque masonry cell borders the ice.
 DrawTexturePro(stairArt,{float(cell*256+1),1,flip?-254.f:254.f,254},
                {p.x-width*.5f,p.y-height*248/256,width,height},{},0,WHITE);
}
inline void astronomicalStairs(){
 const V foot=ridge::StairStart,path=ridge::StairHead-foot;
 const auto a=screen(foot),b=screen(ridge::StairHead);
 if(b.x<-140||a.x>WorldW+140||std::min(a.y,b.y)>WorldH+140||std::max(a.y,b.y)<-140)return;
 const V dir=normalized(path),side{-dir.y,dir.x};
 for(int i:{0,2})ridgeStamp(0,ridge::stairPost(i),48,51,i==2);
 if(stairFlight.id){
  auto point=[&](float u,float v,float height){
   const V p=foot+path*(u*1.05f-.025f)+side*((v-.5f)*5.05f);
   auto q=screen(p);q.y+=ridge::stairLift(p)-height;return q;
  };
  auto face=[](Texture2D texture,const std::array<Vector2,4>& p,Rectangle uv,Color color){
   const Vector2 coords[]={{uv.x,uv.y},{uv.x,uv.y+uv.height},{uv.x+uv.width,uv.y+uv.height},{uv.x+uv.width,uv.y}};
   const bool reverse=(p[1].x-p[0].x)*(p[2].y-p[0].y)>(p[1].y-p[0].y)*(p[2].x-p[0].x);
   rlSetTexture(texture.id);rlBegin(RL_QUADS);rlColor4ub(color.r,color.g,color.b,color.a);
   for(int i=0;i<4;i++){const int j=reverse?(4-i)%4:i;rlTexCoord2f(coords[j].x,coords[j].y);rlVertex2f(p[j].x,p[j].y);}
   rlEnd();rlSetTexture(0);
  };
  struct Tread{float u,height;};
  std::array<Tread,20> strips{};int count=0;float level=0;
  strips[count++]={0,0};
  for(const auto& flight:ridge::Flights)for(int j=0;j<flight.steps;j++){
   level+=ridge::Riser;
   strips[count++]={flight.first+(j+.5f)*(flight.last-flight.first)/flight.steps,level};
  }
  strips[count++]={1,level};
  // The retaining wall is built from offset courses of split schist; its
  // visible face runs down into the scree below the near lip of the flight.
  auto outside=[](float u){return .868f+.012f*std::sin(u*32)+.009f*std::sin(u*67);};
  if(stairStone.id)for(int row=0;row<3;row++){
   float start=0;
   for(int block=0;start<.999f;block++){
    const unsigned seed=Game::hash(row+71,block+17);
    const float end=std::min(1.f,start+((row&1)&&block==0?.023f:.047f)+(seed%11)*.0011f);
    const float v0=outside(start),v1=outside(end);
    auto corner=[&](float u,float v,float depth){
     const float thickness=(11+27*std::sin(PI*u))*std::min({1.f,u*23,(1-u)*23});
     return point(u,v,ridge::stairRise(u)+1-thickness*depth);
    };
    auto p=corner(start,v0,row/3.f),q=corner(end,v1,row/3.f);
    auto r=corner(start,v0,(row+1)/3.f),s=corner(end,v1,(row+1)/3.f);
    const int tint=210-row*20+int(seed%19);
    face(stairStone,{{p,r,s,q}},{.03f+(seed%12)*.043f,.07f+((seed>>8)%9)*.076f,.33f,.21f},rgb(tint-6,tint,tint+7));
    line(r.x,r.y,s.x,s.y,rgb(30,36,41,143),1.1f);
    line(p.x,p.y,r.x,r.y,rgb(30,37,43,125),1.f);
    start=end;
   }
  }
  const auto deck=[&](float u,float v,float height,bool toe=false){
   // A slightly battered riser has a projecting foot. The irregular snowbanks
   // outside the paving follow a continuous slope across the height changes.
   const float stone=ridge::stairBlend(.13f,.24f,v)*(1.f-ridge::stairBlend(.76f,.88f,v));
   const float s=u-(toe?.0048f*stone:0);
   const float bank=ridge::stairRise(s);
   return point(s,v,bank+(height-bank)*stone);
  };
  constexpr float bands[]={0,.13f,.24f,.76f,.88f,1};
  for(int i=0;i<count-1;i++){
   const auto [u,h]=strips[i];const float end=strips[i+1].u;
   for(int j=0;j<5;j++){
    const float a=bands[j],b=bands[j+1];const bool aboutToRise=i+1<count-1;
    face(stairFlight,{{deck(u,a,h),deck(u,b,h),deck(end,b,h,aboutToRise),deck(end,a,h,aboutToRise)}},
         {u,a,end-u,b-a},WHITE);
   }
   if(i==0)continue;
   const float low=strips[i-1].height;
   for(int j=1;j<4;j++){
    const float a=bands[j],b=bands[j+1];
    const auto p=deck(u,a,h),q=deck(u,b,h),r=deck(u,a,low,true),s=deck(u,b,low,true);
    if(j==2&&stairStone.id){
     face(stairStone,{{p,r,s,q}},{.027f+(i%5)*.076f,.1f+(i%8)*.075f,.5f,.15f},rgb(137,147,156));
     line(r.x,r.y,s.x,s.y,rgb(31,35,39,180),1.1f);
     line(p.x,p.y,q.x,q.y,rgb(211,214,214,144),1.1f);
    }else face(stairFlight,{{p,q,s,r}},{u,a,.001f,b-a},rgb(170,176,183));
   }
  }
 }
 for(int i:{1,3})ridgeStamp(0,ridge::stairPost(i),52,54,i==1);
}
struct IceAnchors {V back,front;int intervals;};
inline IceAnchors iceAnchors(int index){
 const auto& lock=ridge::Barriers[index];const V side{-lock.forward.y,lock.forward.x};
 const auto& span=ridge::iceSpan(index);const V far=lock.center+side*(span.lo+span.hi)-(span.front-lock.center);
 // iceSpan describes the collision, right up to the drop. The paintings
 // extend on both sides of their anchor. Leave room for their snowy feet
 // according to the wall's projected orientation, independently of camera zoom.
 const V delta=span.front-far;
 const V projected=ridge::projection(span.front)-ridge::projection(far);
 const float horizontal=std::abs(projected.x)/(std::abs(projected.x)+std::abs(projected.y)+.001f);
 const float length=span.hi-span.lo;
 const float inset=std::min(length*.23f,.47f+.30f*horizontal);
 const V pad=delta*(inset/length);
 return {far+pad,span.front-pad,std::max(1,int(std::ceil((length-2*inset)/.90f)))};
}
inline void frozenSeal(int index){
 const auto [back,front,intervals]=iceAnchors(index);
 const auto a=screen(back),b=screen(front);
 if(std::max(a.x,b.x)<-45||std::min(a.x,b.x)>WorldW+45||b.y<-10||a.y>WorldH+90)return;
 const bool drift=iceFoot.id&&iceFoot.id!=rlGetShaderIdDefault();
 if(drift){
  // The atlas has empty space above the tips and a translucent skirt
  // under the base. Spend the animation on the visible part of the ice.
  const float elapsed=1-game.ridgeMelt[index]/ridge::MeltDuration;
  const float melt=game.ridgeMelt[index]>0?.115f+.64f*elapsed+.17f*sun_wind::at(sun_wind::thaw,elapsed):0.f;
  BeginShaderMode(iceFoot);
  SetShaderValue(iceFoot,meltLoc,&melt,SHADER_UNIFORM_FLOAT);
  // A seal parallel to the camera has two exposed flanks. Bank snow along
  // both sides of the crystals, following the incline at each anchor.
  const float sideView=std::abs(a.y-b.y)/(std::abs(a.x-b.x)+std::abs(a.y-b.y)+.001f);
  for(int band=0;band<=intervals;++band){
   const auto at=screen(back+(front-back)*(float(band)/intervals));
   const bool tip=band==0||band==intervals;
   const float w=(tip?63.f:81.f)+sideView*23+float(Game::hash(index+77,band)%14);
   const float h=(tip?18.f:22.f)+sideView*(tip?9.f:20.f);
   DrawTexturePro(stairArt,{2,2,250,250},{at.x-w*.5f,at.y-h*.55f,w,h},{},0,WHITE);
  }
 }
 for(int band=0;band<=intervals;band++){
  const V at=back+(front-back)*(float(band)/intervals);
  const unsigned seed=Game::hash(band+83,index+71);
  const int cell=(band+index)%3==0?1:2;
  const bool lip=band==0||band==intervals;
  const float w=(lip?54.f:63.f)+float(seed%12);
  const float h=(cell==1?83.f:68.f)+float((seed>>9)%23);
  if(!drift){ridgeStamp(cell,at,w,h,bool(seed&16));continue;}
  // Keep the summit and the foot anchor unchanged. Only the extra rows south
  // of the painted cell carry the contact shadow and the drift of loose snow.
  const auto p=screen(at);
  const float skirt=lip?19.f:40.f;
  const float middle=1.f-std::abs(2.f*band/intervals-1.f);
  const Color heat=rgb(int(16+middle*132+seed%105),int((seed>>9)%256),255);
  DrawTexturePro(stairArt,{float(cell*256+1),1,(seed&16)?-254.f:254.f,254+skirt},
    {p.x-w*.5f,p.y-h*248/256,w,h*(254+skirt)/254},{},0,heat);
 }
 if(drift)EndShaderMode();
}
