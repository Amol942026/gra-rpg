#pragma once
#include "rarity_qa.hpp"
bool exportForestOverview(){
 RenderTexture2D map=LoadRenderTexture(1440,900);BeginTextureMode(map);ClearBackground(Ink);
 txt("WIELKA KNIEJA",30,25,30,Gold);
 txt(TextFormat("Rozmiar mapy  %d × %d  ·  Liczba przeciwników  %d",MapSize,MapSize,int(game.enemies.size())),32,74,17,Text);
 float factor=1000.f/TerrainWidth;
 terrain_surface::flatMap(terrain.texture,{25,150,1000,TerrainHeight*factor});
 auto point=[&](V p){return Vector2{25+(TerrainOriginX+(p.x-p.y)*40)*factor,150+(90+(p.x+p.y)*20)*factor};};
 for(const auto& prop:game.props){Vector2 p=point(prop.pos);DrawCircleV(p,treeProp(prop.type)?1.4f:1,Fade(treeProp(prop.type)?rgb(36,70,51):rgb(128,133,104),.8f));}
 // Species are added across realms. Local palette rows are not global enemy IDs.
 const Color palette[]={rgb(146,199,114),rgb(203,144,117),rgb(222,215,179),Gold,rgb(181,137,94),
                        rgb(180,203,96),rgb(219,113,98),rgb(129,179,149),rgb(226,157,212)};
 std::array<int,EnemyTypeCount> totals{};
 for(const auto& e:game.enemies)
  if(e.type>=0&&e.type<EnemyTypeCount&&enemyInfo(e.type).realm==WorldLocation::Forest)++totals[e.type];
 panel({1060,142,350,520},Panel);txt("MIESZKAŃCY LASU",1083,163,18,Gold);
 int rows=0,markers=0;
 for(int type=0;type<EnemyTypeCount;type++){
  if(!totals[type])continue;
  const Color color=palette[rows%std::size(palette)];
  const float y=207+rows*36.f;
  DrawCircleV({1091,y},4,color);txt(TextFormat("%s · %d",enemyInfo(type).name,totals[type]),1107,y-11,15,Text);
  for(const auto& e:game.enemies)if(e.type==type){
   const auto p=point(e.home);const float radius=enemyBoss(type)?4.f:2.6f;
   DrawCircleV(p,radius+1,Ink);DrawCircleV(p,radius,color);++markers;
  }
  ++rows;
 }
 // Use the same destinations as the minimap. Keep long names off the
 // markers, including the two clearings with the same legacy label.
 txt("Duża kropka oznacza Strażnika.",1083,548,15,Muted);
 txt("Biały numer wskazuje start.",1083,582,15,Muted);
 txt("Jasne linie wyznaczają trakty.",1083,616,15,Muted);
 panel({25,697,1385,177},Panel);
 std::vector<Vector2> labels;
 bool placed=true;
 int index=0;
 for(const auto& site:FieldSites)if(site.realm==WorldLocation::Forest){
  const Vector2 p=point(site.position);
  const Color tint=index?Gold:Text;
  const float x=42.f+(index%6)*229,y=714.f+(index/6)*40;
  const std::string number=TextFormat("%02d",++index);
  auto clear=[&](Vector2 q){
   for(const auto& e:game.enemies)if(CheckCollisionCircles(q,10,point(e.home),5))return false;
   for(const auto& tag:labels)if(CheckCollisionCircles(q,11,tag,11))return false;
   return true;
  };
  Vector2 tag=p;
  for(int n=0;n<24&&!clear(tag);n++){
   const float a=n*PI/4,r=17.f+7*(n/8);
   tag={p.x+r*std::cos(a),p.y+r*std::sin(a)};
  }
  if(!clear(tag))placed=false;
  if(tag.x!=p.x||tag.y!=p.y)DrawLineEx(p,tag,1,tint);
  labels.push_back(tag);
  DrawCircleV(tag,10,tint);DrawCircleV(tag,9,Ink);
  center(number,tag.x,tag.y-8,14,tint);
  txt(number,x,y,16,tint);
  txt(site.name,x+29,y,16,Text);
 }
 EndTextureMode();saveTexture(map,"qa-v25/forest-overview.png");UnloadRenderTexture(map);
 return placed&&markers==int(game.enemies.size())&&totals[SporekinType]>0&&rows<=int(std::size(palette));
}
bool runForestQA(){
 fs::create_directories("qa-v25");std::ofstream report("qa-v25/forest-tests.txt");int checks=0,failures=0;
 auto check=[&](bool ok,const char* label){checks++;failures+=!ok;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();};
 game=Game{};welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=false;dragging={};mouse={0,0};refreshDisplayLayout();
 check(!audioSystem.available,"forest diagnostic opens no audio device");
 check(terrain.id&&IsTextureValid(terrain.texture)&&terrain.texture.width==TerrainCacheWidth&&
       (terrain.texture.height==TerrainCacheHeight||terrain_surface::folded(terrain.texture))&&IsTextureValid(minimapTerrain),
       "GPU loads the enlarged color-only terrain and the cached minimap");
 const bool overviewComplete=exportForestOverview();
 for(const auto& glade:ForestGlades){V camera=glade.center;
  if(distance(camera,ForestRitualCircle)<.01f)camera=ForestRitualApproach;
  game.player=camera;game.time=.9f;game.messageTime=0;renderScene();BeginDrawing();presentCanvas();Image actual=presentedImage();
  ExportImage(actual,TextFormat("qa-v25/forest-region-%d.png",checks));UnloadImage(actual);EndDrawing();finishFramePacing();
  check(game.walkable(camera),"added forest region renders at a traversable camera location");
 }
 for(V camera:{V{35,42},V{66,64},V{68,68}}){
  game.player=camera;game.time=1;renderScene();BeginDrawing();presentCanvas();Image actual=presentedImage();
  ExportImage(actual,TextFormat("qa-v25/forest-region-%d.png",checks));UnloadImage(actual);EndDrawing();finishFramePacing();
  check(game.walkable(camera),"expanded crossroads and distant border show accessible land beyond the former map");
 }
 check(overviewComplete,"forest overview marks every local enemy, including the sporekin, with a matching legend row");
 RenderTexture2D sheet=LoadRenderTexture(1300,750);
 const char* directions[]={"E","SE","S","SW","W","NW","N","NE"};
 BeginTextureMode(sheet);ClearBackground(Ink);txt("NOWI MIESZKAŃCY KNIEI — OSIEM KIERUNKÓW",24,16,24,Gold);
 for(int d=0;d<8;d++)center(directions[d],220+d*140.f,56,14,Text);
 for(int type=4;type<ForestEnemyTypeCount;type++){
  txt(enemyInfo(type).name,16,112+(type-4)*155,14,Muted);
  for(int d=0;d<8;d++){AnimationState pose;pose.direction=static_cast<Direction>(d);pose.moving=true;pose.phase=.2f;pose.idleTime=.7f;
   actor_art::draw(type+1,220+d*140.f,225+(type-4)*155,1,pose,.7f,false,false,Kind::Sword);
  }
 }
 EndTextureMode();saveTexture(sheet,"qa-v25/new-monsters-8-directions.png");UnloadRenderTexture(sheet);
 for(int type=4;type<ForestEnemyTypeCount;type++){
  game=Game{};game.props.clear();game.enemies.clear();game.player={20,20};V pos=game.player+V{1,2};
  game.enemies.push_back({501,type,pos,pos,enemyInfo(type).health,enemyInfo(type).health});auto& e=game.enemies.back();e.animation.direction=Direction::SE;
  bool found=false;Vector2 base=screen(pos);
  for(int y=-int(enemyInfo(type).visualHeight);y<5&&!found;y+=3)for(int x=-55;x<55&&!found;x+=3){Vector2 p{base.x+x,base.y+y};auto hit=pickWorld(p);if(hit.kind==HoverKind::Enemy&&hit.index==e.id){mouse=p;found=true;}}
  check(found,"new species is selectable through its actual rendered geometry");
  check(inspectWorld(pickWorld(mouse)).name==enemyInfo(type).name,"the sidebar identifies the hovered forest species");
  renderScene();saveTexture(canvas,TextFormat("qa-v25/species-%d-hud.png",type));
  game.hit(e,1000);game.allocationRequired=false;game.attributePoints=0;
  found=false;for(int y=-35;y<20&&!found;y+=2)for(int x=-55;x<55&&!found;x+=2){Vector2 p{base.x+x,base.y+y};auto hit=pickWorld(p);if(hit.kind==HoverKind::Corpse&&hit.index==e.id){mouse=p;found=true;}}
  check(found&&rightClickWorldOrInventory()&&game.openedCorpse==e.id,"new species has a pickable persistent corpse opened by PPM");
  e.loot={};e.loot[0]=item(enemyLootTable(type)[1].kind,0,2);
  mouse={lootRect(0).x+20,lootRect(0).y+20};beginDrag(hoverSlot());mouse={bagRect(24).x+20,bagRect(24).y+20};finishDrag();
  check(e.loot[0].empty()&&game.bag[24].count==2&&material(game.bag[24].kind),"new species material drags from corpse into far-right backpack slot");
  renderScene();saveTexture(canvas,TextFormat("qa-v25/species-%d-corpse.png",type));
 }
 for(int type:{4,5}){game=Game{};game.props.clear();game.enemies.clear();Prop prop{game.player,type,1};Vector2 base=screen(prop.pos);
  bool found=false;for(int y=-180;y<-50&&!found;y+=3)for(int x=-65;x<65&&!found;x+=3)found=propContains(prop,{base.x+x,base.y+y});
  check(found&&std::abs(treeShift(prop,45,0)-treeShift(prop,45,2))>1,"new deciduous trees retain animated crown geometry and matching hit masks");
 }
 game=Game{};game.props.clear();game.enemies.clear();game.player={15,15};V pos=game.player+V{1,2};game.enemies.push_back({802,1,pos,pos,0,54});auto& wolf=game.enemies.back();wolf.alive=false;
 wolf.loot[0]=item(Kind::WolfFang);wolf.loot[1]=item(Kind::WolfFur);game.openCorpse(802);refreshDisplayLayout();mouse={lootRect(0).x+20,lootRect(0).y+20};renderScene();BeginDrawing();presentCanvas();
 Image actual=presentedImage();ExportImage(actual,"qa-v25/wolf-loot.png");UnloadImage(actual);EndDrawing();finishFramePacing();
 check(lootChance(1,wolf.loot[0])==100&&lootChance(1,wolf.loot[1])==60,"wolf trophy is guaranteed and fur is optional");
 game=Game{};mouse={0,0};dragging={};report<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';return runRarityQA()&&failures==0;
}
