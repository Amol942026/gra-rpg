#pragma once

// The HUD, weapon wheel and shop look at the same five rows. Only the
// viewport moves. Dragged items and trades always reference the real slot.
struct BagScroll {
 static constexpr int Columns=5, Rows=BagSize/Columns;
 int row=0;
 float wheelRest=0,grab=0,position=0;
 bool held=false,shop=false;
 int last()const{
  int used=0;
  for(const auto& item:game.bag)if(!item.empty()&&++used>BagSize)
   return (int(game.bag.size())+Columns-1)/Columns-Rows;
  return 0;
 }
 int first()const{return std::clamp(row,0,last())*Columns;}
 Rectangle area(bool trade)const{
  return trade?Rectangle{735,308,558,252}:Rectangle{extraWidth()+1078,346,324,237};
 }
 Rectangle track(bool trade)const{
  return trade?Rectangle{1276,328,16,228}:Rectangle{extraWidth()+1385,366,16,216};
 }
 Rectangle thumb(bool trade)const{
  Rectangle r=track(trade);
  const float h=std::max(24.f,r.height*Rows/(Rows+last()));
  const float t=held&&shop==trade?position:float(first()/Columns)/std::max(1,last());
  r.y+=t*(r.height-h);r.height=h;return r;
 }
 void move(int next){
  next=std::clamp(next,0,last());
  if(row!=next)inventoryClicks.clear();
  row=next;
 }
 bool pointer(bool trade,float wheel,bool press,bool down,bool release){
  if(held&&shop!=trade)held=false;
  if(!last()){*this={};return false;}
  if(press&&inside(track(trade))&&dragging.place==Place::None){
   auto t=thumb(trade);
   grab=inside(t)?mouse.y-t.y:t.height*.5f;
   held=true;shop=trade;wheelRest=0;inventoryClicks.clear();
  }
  if(held){
   const auto r=track(trade);
   position=std::clamp((mouse.y-grab-r.y)/(r.height-thumb(trade).height),0.f,1.f);
   move(int(std::lround(position*last())));
   if(release||!down)held=false;
   return true;
  }
  if(!inside(area(trade)))wheelRest=0;
  else if(wheel!=0){
   if(wheelRest*wheel<0)wheelRest=0;
   wheelRest+=wheel;
   const int steps=int(std::trunc(wheelRest));
   wheelRest-=steps;move(row-steps);
  }
  return false;
 }
 void draw(bool trade)const{
  if(!last())return;
  const auto rail=track(trade),t=thumb(trade);
  const bool active=held&&shop==trade;
  const bool hover=inside(rail);
  const Color brass=active?rgb(255,224,151):hover?Gold:rgb(188,151,87);
  const Color enamel=active?rgb(47,93,85):hover?rgb(39,70,65):rgb(28,50,48);
  const float x=rail.x+8,y=std::round(t.y),b=std::round(t.y+t.height),cy=std::round((y+b)*.5f);
  rect(x-3,rail.y,6,rail.height,rgb(53,66,61));
  rect(x-2,rail.y,4,rail.height,rgb(8,17,18));
  for(float end:{rail.y+3,rail.y+rail.height-3})diamond(x,end,3,3,rgb(160,131,78));
  auto bevel=[&](float w,float a,float z,Color color){
   poly({{x,a},{x+w,a+4},{x+w,z-4},{x,z},{x-w,z-4},{x-w,a+4}},color);
  };
  bevel(7,y,b,rgb(9,17,17));
  bevel(6,y+1,b-1,brass);
  bevel(5,y+2,b-2,enamel);
  line(x-4,y+6,x-4,b-6,shade(enamel,1.55f));
  line(x+4,y+6,x+4,b-6,Panel);
  if(b-y>30)for(float k:{cy-8,cy+8})rect(x-3,k,6,1,brass);
  diamond(x,cy,4,6,brass);
  diamond(x,cy,2,3,active?rgb(255,243,203):rgb(22,39,36));
 }
};
BagScroll bagScroll;
int bagIndex(int slot){
 const int first=bagScroll.first();
 if(first||!game.bag[slot].empty()||bagScroll.last())return first+slot;
 // A sale or a drop can leave an item in the hidden rows. Project only
 // those items into holes, keeping the real slot for clicks and dragging.
 int gap=0;
 for(int i=0;i<slot;++i)gap+=game.bag[i].empty();
 for(int i=BagSize;i<int(game.bag.size());++i)
  if(!game.bag[i].empty()&&gap--==0)return i;
 return slot;
}
Rectangle bagRect(int i){
 const bool bar=bagScroll.last()>0;
 return {extraWidth()+1080.f+(i%5)*(bar?61:65),366.f+(i/5)*44,bar?54.f:57.f,40};
}
