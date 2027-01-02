#pragma once
#include "tower_rooms_art.hpp"

void drawTowerFurniture(int index){
 const auto& object=game.furnishings()[index];Vector2 p=screen(object.pos);
 if(object.type==CharmerObjectType){
  if(hovered.kind==HoverKind::TowerObject&&hovered.index==index)ellipseOutline(p.x,p.y,31,14,Gold);
  charmer_art::draw(p,game.time);return;
 }
 tower_furniture::draw(object.type,p,game.time,game.towerFloor,index,hovered.kind==HoverKind::TowerObject&&hovered.index==index);
}
// Local occlusion sits under feet and plinths. The longer directional
// shadows are drawn later, independently of these small contact patches.
void towerContacts(){
 for(const auto& item:game.furnishings()){
  const auto at=screen(item.pos);
  const auto shadeAt=[&](float x,float y,float w,float h){
   intro_art::glow(at.x+x,at.y+y,w,h,rgb(13,10,19,170));
  };
  switch(item.type){
   case 1:
    for(int side:{-1,1})shadeAt(side*37.f,game.towerFloor==2?22:21,16,6);
    shadeAt(0,3,69,26);break;
   case 3:shadeAt(0,1,100,26);break;
   case 5:shadeAt(0,25,97,19);break;
   case 6:shadeAt(2,7,36,13);break;
   case 7:
    for(int side:{-1,1})shadeAt(side*33.f,13,13,5);
    shadeAt(0,2,57,20);break;
   case 8:
    for(int i=-2;i<=2;i++)shadeAt(i*24.f,10+4.f*i,31,12);
    break;
   case 10:
    for(int side:{-1,1})shadeAt(side*38.f,22,16,6);
    shadeAt(0,-3,27,9);break;
   case CharmerObjectType:shadeAt(0,0,24,7);shadeAt(22,-2,12,4);break;
   case MerchantObjectType:shadeAt(0,8,28,7);break;
   case 12:case 9:shadeAt(0,5,60,21);break;
   default:shadeAt(0,5,42,18);break;
  }
 }
}
void drawTowerBackground(){
    ClearBackground(rgb(14,15,30));Vector2 c=screen(TowerCenter);
    Color accent=towerAccent(game.towerFloor);
    DrawRectangleGradientV(0,0,WorldW,WorldH,rgb(18,19,38),rgb(34,29,47));
    bool balcony=game.towerFloor==TowerBalconyFloor;
    if(balcony)tower_balcony::panorama(game.time,true,tower_balcony::viewProgress(game.player));
    intro_art::glow(c.x,c.y-220,600,380,Fade(accent,.13f));
    bool masonry=drawTowerWall(c,balcony);
    for(int i=-2;i<=2;i++){
        if(balcony&&i>0)continue; // The terrace side is open to the valley.
        float x=c.x+i*162,y=c.y-320+std::abs(i)*19;
        if(masonry){
            float sill=c.y+towerWallFoot(i*162.f)-17;
            tower_furniture::drawSprite(tower_furniture::Window,{x,sill},.9f);
            y=sill-113;
        }else tower_furniture::drawSprite(tower_furniture::Window,{x,y+125});
        // Light stays inside the painted panes. Each window has its own phase.
        const float pulse=game.time*.79f+i*1.72f;
        const float starY=y+(masonry?2.f:0.f);
        intro_art::glow(x,starY,45,79,Fade(accent,.11f+.045f*std::sin(pulse)));
        tower_furniture::glint(x,starY,.28f+.68f*tower_furniture::glimmer(pulse),Gold,6.f);
        for(int side:{-1,1}){
            const float light=tower_furniture::glimmer(pulse*1.46f+side*2);
            tower_furniture::glint(x+side*16,starY-34,light,Gold,3.1f);
        }
    }
    const auto& floor=towerFloorArt[game.towerFloor];
    if(floor.id)DrawTexturePro(floor.texture,{0,0,1024,-600},{c.x-512,c.y-300,1024,600},{0,0},0,WHITE);else drawTowerGround(c,game.towerFloor);
    towerContacts();
    if(balcony)tower_balcony::terrace(false);
}
void drawTowerForeground(){
    const bool balcony=game.towerFloor==TowerBalconyFloor;
    if(game.towerFloor==3){for(int i=0;i<3;i++)if(game.towerRuneMask&(1<<i)){Vector2 p=screen(towerFurnishings(3)[i].pos),q=screen({12,11.3f});line(p.x-1,p.y-67,q.x,q.y-90,Fade(towerAccent(3),.22f),2);}}
    for(const auto& item:game.ground)if(game.groundVisible(item)&&!item.value.empty()){
        if(dragging.place==Place::Ground&&dragging.index==item.id&&item.value.count<2)continue;
        const auto p=screen(item.pos);
        ground_items::highlight(item,p);
        const auto at=ground_items::place(item,p);
        if(at.depth==1)ground_support::contact(item.pos,p,at.foot.width,at.foot.width*.47f,196);
        ground_items::draw(item,at);
    }
    for(auto object:worldDrawOrder()){
        if(object.type==7)drawTowerFurniture(object.index);
        else if(object.type==8)drawTowerStairs(object.index);
        else if(object.type==6){
            Vector2 p=screen(MagePosition);if(hovered.kind==HoverKind::Mage)ellipseOutline(p.x,p.y,31,14,Gold);
            eldrin_art::drawContact(p,eldrin_art::WorldSize);
            eldrin_art::draw(p,eldrin_art::WorldSize,game.time,towerStory.phase==TowerPhase::TravelOut?storyEase(towerStory.age/.9f):0);
        }else if(object.type==2){Vector2 p=screen(game.player);ellipseOutline(p.x,p.y+2,25,12,Fade(Gold,.6f));hero(p.x,p.y,1);}
    }
    if(balcony)tower_balcony::terrace(true);
    drawHealingAura();
    DrawRectangleGradientV(0,0,WorldW,160,rgb(9,12,26,238),rgb(9,12,26,0));
    DrawRectangleGradientV(0,WorldH-220,WorldW,220,rgb(9,12,26,0),rgb(9,12,26,250));EndScissorMode();
}
