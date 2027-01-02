#pragma once
// Map labels follow world positions and snap to the final framebuffer grid.
struct MapNameplate {
 std::string name,hint;Vector2 anchor;float size;Color color,hintColor;
 bool title=false,bold=true;
};
template<class Emit> void forEachMapNameplate(Emit emit){
 if(game.inRidge()){
  const int m=game.reachableRidgeMirror();
  if(m>=0){auto q=screen(ridge::Mirrors[m]);const char* hint=ridgeMirrorPrompt(game,m);
   emit(MapNameplate{"ZWIERCIADŁO",hint,{q.x,q.y-146},14,Gold,Text});}
  if(const auto* body=game.ridgeShardSource()){
   const auto at=screen(body->pos);emit(MapNameplate{"ODŁAMEK SERCA ŚWITU","E · podnieś",{at.x,at.y-122},14,Gold,Text});
  }
  if(game.portalReachable(ridge::Portal)){
   const auto at=screen(ridge::Portal);emit(MapNameplate{"BRAMA POWROTNA","E · wróć do Eldrina",{at.x,at.y-138},14,Gold,Text});
  }return;
 }
 if(!game.inTower())return;
 if(game.towerFloor==0){
  const auto nearest=nearestTowerTarget();
  if(game.charmerVisiting()){
   const auto at=screen(CharmerPosition);
   const bool close=nearest.kind==HoverKind::TowerObject&&game.furnishings()[nearest.index].type==CharmerObjectType;
   emit(MapNameplate{"SAMIR",close?"E / PPM · ROZMAWIAJ":"ZAKLINACZ KOBR",
    {at.x,at.y-317*charmer_art::Scale-48},15,Gold,close?Gold:Muted,true,false});
  }
  Vector2 p=screen(MagePosition);
  const bool byKey=nearest.kind==HoverKind::Mage;
  emit(MapNameplate{"ELDRIN",byKey?"E / PPM · ROZMAWIAJ":game.mageReachable()?"PPM · ROZMAWIAJ":"MAG · MENTOR",
   {p.x,p.y-381*eldrin_art::Scale*eldrin_art::WorldSize-46},15,rgb(205,172,248),byKey?Gold:Muted,true,false});
 }
 if(game.towerFloor==MerchantFloor){
  Vector2 p=screen(MerchantPosition);
  const auto& trader=tower_furniture::sprites[tower_furniture::MerchantSprite];
  const float crown=(.5f*trader.opaqueTop-trader.oy)*tower_furniture::MerchantScale;
  constexpr float clearance=13.f;
  constexpr float twoLines=20+6+14;
  // Miron and the cauldron share part of their interaction circles.
  const bool inReach=game.merchantReachable();
  const auto target=nearestTowerTarget();
  const bool byKey=target.kind==HoverKind::TowerObject&&
                   towerFurnishings(MerchantFloor)[target.index].type==MerchantObjectType;
  emit(MapNameplate{"MIRON",byKey?"E / PPM · HANDEL":inReach?"PPM · HANDEL":"HANDLARZ",
   {p.x,p.y+crown-clearance-twoLines},20,Gold,inReach?Text:Muted});
 }
}
Rectangle mapNameplateBounds(const MapNameplate& label){
 float width=std::max(typography.width(label.name,label.size,label.title,label.bold),
                      typography.width(label.hint,14,false,true))+16;
 width=std::ceil(width*renderScale)/renderScale;
 float height=std::ceil((label.size+8+(label.hint.empty()?0:20))*renderScale)/renderScale;
 return {std::round((label.anchor.x-width/2)*renderScale)/renderScale,
         std::round((label.anchor.y-4)*renderScale)/renderScale,width,height};
}
void drawMapNameplate(const MapNameplate& label){
 Rectangle box=mapNameplateBounds(label);
 // Snap both text lines together. A glyph shadow keeps them legible over
 // bright scenery while leaving the space around the letters transparent.
 const int boxX=std::lround(box.x*renderScale),boxY=std::lround(box.y*renderScale);
 const int pixelWidth=std::lround(box.width*renderScale);
 auto drawLine=[&](const std::string& text,float offset,float size,Color color,bool title,bool bold){
  // Round alignment within the block before adding the integer camera translation.
  const int textWidth=std::lround(typography.width(text,size,title,bold)*renderScale);
  const int left=boxX+(pixelWidth-textWidth+1)/2,top=boxY+std::lround(offset*renderScale);
  typography.draw(text,(left+1)/renderScale,(top+1)/renderScale,size,rgb(12,16,25,225),title,bold);
  typography.draw(text,left/renderScale,top/renderScale,size,color,title,bold);
 };
 const float nameTop=label.hint.empty()?4.f:9.f;
 drawLine(label.name,nameTop,label.size,label.color,label.title,label.bold);
 if(!label.hint.empty())drawLine(label.hint,4+label.size+6,14,label.hintColor,false,true);
}
void drawWorldLabels(){
 clip(0,0,WorldW,WorldH);
 forEachMapNameplate([](const MapNameplate& label){drawMapNameplate(label);});
 drawImpactBursts();
 drawCombatEffects();
 if(hovered.kind==HoverKind::Enemy)if(const Enemy* target=game.findEnemy(hovered.index))
  enemyVitals(*target,screen(target->pos),true);
 EndScissorMode();
}
