#pragma once
template<class Check,class Reset>
void charmerChecks(Check check,Reset reset){
 namespace j=journal_ui;
 namespace d=charmer_dialogue;
 check(menu_scene::symbols.id&&menu_scene::symbols.mipmaps>=2,"antialiased menu symbols have a native-size mip level");
 check(dialogue_portraits::samir.id&&charmer_art::body.id,"both Samir paintings loaded");
 check(lootRect(0).y>bagRect(BagSize-1).y+bagRect(BagSize-1).height+28,"nearby heading clears the final backpack row");
 auto symbols=LoadImageFromTexture(menu_scene::symbols);
 for(int k=0;k<11;++k){
  int partial=0;
  if(symbols.data)for(int y=0;y<64;y++)for(int x=0;x<64;x++){
   const unsigned alpha=GetImageColor(symbols,k*64+x,y).a;
   if(alpha>0&&alpha<255)++partial;
  }
  check(partial>=12,"each menu symbol has fractional edge coverage");
 }
 if(symbols.data)UnloadImage(symbols);
 const charmer_art::Pose still({},0),moving({},1.075f),end({},4.8f);
 check(still.center[0].y==moving.center[0].y&&moving.angle[1]<-2&&moving.angle[3]>1&&
       still.angle[3]==end.angle[3],"the basket and boots stay planted during the looping flute gesture");
 for(int direction=0;direction<8;direction++){
  Enemy attack{};attack.type=SporekinType;
  attack.animation.face(std::cos(direction*PI/4),std::sin(direction*PI/4));
  using Pose=regional_enemy_art::sporekin::Pose;
  const auto centers=[](const Pose& p){
   std::array<Vector2,2> hands{};
   for(int k=0;k<p.count;++k)if(p.pieces[k].cell==regional_enemy_art::sporekin::Turns)
     hands[p.pieces[k].width>0]=p.pieces[k].center;
   return hands;
  };
  attack.windup=meleeWindup(attack.type)*11/34;
  const auto raised=centers(Pose(attack));
  attack.windup=0;attack.strike=meleeRecovery(attack.type);
  const auto landed=centers(Pose(attack));
  for(int side:{0,1})check(std::hypot(raised[side].x-landed[side].x,raised[side].y-landed[side].y)>14,"both claws move between anticipation and contact in every direction");
 }
 int previous=0;
 for(auto level:{Difficulty::Easy,Difficulty::Normal,Difficulty::Hard}){
  reset();welcome=false;game=Game(12017,level);
  check(!game.charmerVisiting()&&!game.acceptScales(),"no quest before the first shard");
  game.enterMageTower();game.dawnQuest=DawnQuest::AtTower;game.collectedFragments=1;
  game.player=CharmerPosition+V{1.48f,-.4f};
  const auto place=screen(CharmerPosition);
  const int guest=int(game.furnishings().size())-1;
  check(game.walkable(game.player)&&!game.walkable(CharmerPosition),"guest collision and a clear approach beside the hearth");
  auto hit=pickWorld({place.x,place.y-64});
  check(hit.kind==HoverKind::TowerObject&&hit.index==guest&&nearestTowerTarget().index==guest,"Samir matches both mouse and keyboard");
  check(game.scaleReward()>previous&&game.scaleReward()>5*itemSellValue(item(Kind::CobraScale)),"a delivery pays more than sale, with increasing difficulty");
  previous=game.scaleReward();
  auto choose=[&](int option){
   auto r=d::button(option);
   mouse={r.x+20,r.y+20};clickTowerPanel();mouse={};
  };
  for(int answer:{1,0}){
   bool opened=nearestTowerInteraction();
   check(opened&&towerPanelOpen&&towerPanelObject==guest,"open or reopen the offer");
   if(!opened||towerPanelObject!=guest){reset();return;}
   for(int step=0;step<6&&d::current().choice==d::Choice::Continue;++step)d::respond(true);
   check(d::current().choice==d::Choice::Offer,"Samir asks the Wanderer for a decision");
   choose(answer);closeTowerPanel();
   check(game.cobraQuest==(answer?CobraQuest::Available:CobraQuest::Accepted),"decline leaves the choice open and acceptance starts the quest");
  }
  game.bag[5]=item(Kind::CobraScale,0,3);
  auto restored=saves::decode(saves::encode({game,{},{},{}})).game;
  check(restored.cobraQuest==CobraQuest::Accepted&&!restored.deliverScales()&&restored.bagCount(Kind::CobraScale)==3,"partial hand-in after reload keeps all scales");
  j::Journal log;log.read(restored);
  check(log.scales==3&&log.rows[4].kind==j::Kind::Scales,"the side quest counts held scales after load");
  restored.activateField(WorldLocation::Desert);
  check(std::count_if(restored.enemies.begin(),restored.enemies.end(),[](auto& e){return e.type==SandCobraType;})>=Game::RequiredScales,"the desert offers enough cobra trophies");
  const auto drops=rollEnemyLoot(SandCobraType,restored.rng,WorldLocation::Desert,level);
  check(std::any_of(drops.begin(),drops.end(),[](auto& v){return v.kind==Kind::CobraScale&&v.count==1;}),"a cobra drops a scale at each difficulty");
  restored.player=DesertPortal;
  check(restored.useDesertPortal()&&restored.charmerVisiting(),"return before picking up the second shard");
  auto late=restored;
  late.activateField(WorldLocation::Desert);late.completeDawnFragmentPickup();late.enterMageTower();late.finishTowerReturn();
  log.read(late);
  check(!late.charmerVisiting()&&late.walkable(CharmerPosition)&&log.scalesExpired&&!late.deliverScales(),"an unfinished request expires when the caravan leaves");
  game.bag[8]=item(Kind::CobraScale,0,4);
  const auto balance=game.goldBalance();
  game.gold=GoldLimit;
  check(!game.deliverScales()&&game.bagCount(Kind::CobraScale)==7,"full purse cannot consume scales");
  game.gold=balance;
  check(nearestTowerInteraction()&&d::current().choice!=d::Choice::Offer,"a returning visitor cannot accept twice");
  d::respond(true);choose(1);closeTowerPanel();
  check(game.bagCount(Kind::CobraScale)==7&&game.goldBalance()==balance,"defer payment without losing scales");
  nearestTowerInteraction();d::respond(true);choose(0);closeTowerPanel();
  check(game.bagCount(Kind::CobraScale)==2&&game.goldBalance()==balance+previous,"take only five across split stacks");
  auto paid=saves::decode(saves::encode({game,{},{},{}})).game;
  paid.bag[12]=item(Kind::CobraScale,0,5);
  check(paid.cobraQuest==CobraQuest::Delivered&&!paid.deliverScales()&&paid.goldBalance()==balance+previous,"reloading never repeats the reward");
  paid.collectedFragments=2;log.read(paid);
  check(log.scalesPaid&&!log.scalesExpired&&!paid.charmerVisiting(),"the completed record outlives the visitor");
 }
 reset();
}
