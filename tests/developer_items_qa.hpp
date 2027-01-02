#pragma once
template<class Check,class Reset>
void developerItemChecks(Check check,Reset reset){
 namespace di=developer_items;
 reset();welcome=false;
 auto point=[](Rectangle r){mouse={r.x+r.width/2,r.y+r.height/2};};
 const auto top=developerSummonHudRect(),next=developerItemHudRect();
 check(next.y>top.y+top.height&&textWidth("PRZYZWANIE PRZEDMIOTU",13)<=next.width-4,"item summon button clears beast button");
 point(next);
 check(!developerSummonHudHit(mouse)&&!clickDeveloperSummonHud(),"ordinary play has no item button");
 check(developerStart(game,0,true),"enter DEV from normal game");developerActive=true;
 point(next);leftClickGameplay({});
 check(developerMenuOpen&&di::active&&!developerSummonMenu&&!gameplayInputAllowed(),"DEV click opens a blocking catalogue");
 check(di::matches.size()==ItemKindCount-1+4,"every kind plus the other four fragment variants can be selected");
 check(inventory_icons::bookAtlas.id&&creature_paint::flankPaint.id&&wheel_art::hub.rim.id&&wheel_art::sector.rim.id,"Krita materials and wheel masks loaded");
 di::query="LUSKA KOBRY";di::filterList();
 check(di::matches.size()==1,"Polish search accepts plain letters");
 if(!di::matches.empty()){
  const auto k=Kind::CobraScale;int count=game.bagCount(k);
  point(di::row(0));clickDeveloperMenu();di::quantity=200;point(di::add);clickDeveloperMenu();
  check(game.bagCount(k)==count+200&&std::any_of(game.bag.begin()+bagScroll.first(),game.bag.begin()+bagScroll.first()+BagSize,[&](Item i){return i.kind==k;}),"summoning a multi-stack amount scrolls to the result");
 }
 di::query.clear();point(di::filter(3));clickDeveloperMenu();
 check(std::count_if(di::matches.begin(),di::matches.end(),[](int i){return isGrimoire(di::catalogue[i].value.kind);})==BookCount,"every book is in the off-hand filter");
 point(di::back);clickDeveloperMenu();
 check(!developerMenuOpen&&!di::active,"closing the catalogue releases gameplay");
 check(developerStart(game,1,false),"travel with existing character");
 auto restored=saves::decode(saves::encode({game,{},{},{}})).game;
 refreshDeveloperLoadout(restored);
 for(auto& b:Grimoires)check(restored.bagCount(b.kind)==1&&game.bagCount(b.kind)==1,"each tome survives DEV transfer and reloading without duplication");
 for(auto shape:{wheel_art::sector,wheel_art::hub}){
  auto im=LoadImageFromTexture(shape.rim);int partial=0;
  if(im.data)for(int y=0;y<im.height;y++)for(int x=0;x<im.width;x++){
   auto alpha=GetImageColor(im,x,y).a;partial+=alpha>0&&alpha<255;
  }
  check(partial>100,"antialiased edge masks have intermediate coverage");
  if(im.data)UnloadImage(im);
 }
 developerActive=false;reset();
}
