#pragma once
bool runTradeQA(){
 fs::create_directories("qa-v42");std::ofstream report("qa-v42/trade-tests.txt");int checks=0,failures=0;
 auto check=[&](bool ok,const std::string& label){checks++;failures+=!ok;report<<(ok?"PASS: ":"FAIL: ")<<label<<'\n';report.flush();};
 auto point=[](Rectangle r){mouse={r.x+r.width/2,r.y+r.height/2};};
 auto reset=[](){game=Game{};bagScroll={};intro={};towerStory={};clearStoryMenus();developerActive=developerMenuOpen=false;game.enterMageTower();game.towerFloor=MerchantFloor;game.dawnQuest=DawnQuest::AtTower;game.player=MerchantPosition+V{-1,0};game.gold=1000;game.messageTime=0;mouse={0,0};};
 auto shot=[](const char* name){renderScene();saveTexture(canvas,std::string("qa-v42/")+name+".png");};
 reset();refreshDisplayLayout();check(!audioSystem.available,"trading graphics QA opens no audio device");
 int index=-1;const auto& objects=towerFurnishings(MerchantFloor);for(int i=0;i<int(objects.size());i++)if(objects[i].type==MerchantObjectType)index=i;
 check(index>=0&&game.merchantReachable(),"trader exists and can be reached on the alchemy floor");
 Vector2 base=screen(MerchantPosition);bool picked=false;
 for(int y=-100;y<15&&!picked;y+=3)for(int x=-50;x<50&&!picked;x+=3){mouse={base.x+x,base.y+y};WorldHover hit=pickWorld(mouse);if(hit.kind==HoverKind::TowerObject&&hit.index==index)picked=true;}
 check(picked,"actual opaque merchant silhouette can be selected by mouse");
 WorldHover hit=pickWorld(mouse);Inspection info=inspectWorld(hit);
 check(info.name.find("Miron")!=std::string::npos&&info.kind.find("Handlarz")!=std::string::npos,"hover HUD identifies the friendly trader");
 constexpr float size=tower_furniture::MerchantScale;
 const auto above=pickWorld({base.x,base.y-145*size});
 check(above.kind!=HoverKind::TowerObject||above.index!=index,"the air above Miron's hat is not part of his counter");
 for(Vector2 sample:{Vector2{2,-114},Vector2{-2,-39}}){
  const auto pickedPart=pickWorld({base.x+sample.x*size,base.y+sample.y*size});
  check(pickedPart.kind==HoverKind::TowerObject&&pickedPart.index==index,"the painted face and open ledger select Miron in the room");
 }
 mouse={0,0};shot("merchant-in-tower");
 check(nearestTowerInteraction()&&towerPanelOpen&&towerPanelObject==index,"E interaction opens the actual merchant HUD");
 check(!gameplayInputAllowed()&&!worldPointerAllowed(base),"merchant HUD pauses gameplay and blocks world clicks");
 check(!castGameplaySpell()&&!clickWorldOrInventory()&&!rightClickWorldOrInventory(),"trading cannot leak spells, sword attacks or looting into the world");

 auto& sprite=tower_furniture::sprites[tower_furniture::MerchantSprite];
 Image im=LoadImageFromTexture(sprite.art.texture);Color* pixels=LoadImageColors(im);int solid=0,clipped=0;
 for(int y=0;y<im.height;y++)for(int x=0;x<im.width;x++)if(pixels[y*im.width+x].a>210){solid++;clipped+=x<3||y<3||x>=im.width-3||y>=im.height-3;}
 check(solid>3000&&clipped==0,"merchant, counter and wares have a complete detailed sprite without cut edges");
 UnloadImageColors(pixels);ImageFlipVertical(&im);
 Image authored=LoadImage(merchant_art::Paint);
 bool matching=authored.data&&authored.width==im.width&&authored.height==im.height;
 if(matching){
  ImageFormat(&authored,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  ImageFormat(&im,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  matching=std::memcmp(authored.data,im.data,size_t(im.width)*im.height*4)==0;
 }
 check(matching,"Miron's in-world texture and alpha match the hand-finished sprite pixel for pixel");
 if(authored.data)UnloadImage(authored);
 ExportImage(im,"qa-v42/merchant-sprite.png");UnloadImage(im);
 check(tower_furniture::groundShadows[tower_furniture::MerchantSprite].art.id!=0,"merchant's physical silhouette produces a ground shadow");

 for(int kind=1;kind<ItemKindCount;kind++){
  Item value=item(Kind(kind),0,3);auto text=itemTooltipText(value,{Place::Bag,10});Rectangle box=tooltipBounds(text);
  check(text.value.find("Wartość: ")==0&&text.value.find(std::to_string(itemSellValue(value)))!=std::string::npos&&text.value.find(std::to_string(itemStackValue(value)))!=std::string::npos,"every item tooltip shows unit and stack gold values");
  check(textWidth(text.value,14)<=box.width-34&&textWidth(text.label,14)<=box.width-34,"value and rarity text fit without clipping");
 }
 mouse={0,0};shot("merchant-shop");
 check(inventory_icons::trophyAtlas.id&&inventory_icons::lootAtlas.id,"new and legacy trophy atlases are loaded");
 std::array<int,EnemyTypeCount> types{};
 for(int type=0;type<EnemyTypeCount;type++){
  types[type]=type;
  const auto details=itemTooltipText(item(EnemyTrophies[type],0,2),{Place::Bag,10});
  check(details.description==std::string("Źródło: ")+enemyInfo(type).name&&
        details.stat.find("Mirona")!=std::string::npos&&details.instruction.empty(),
        "trophy tooltip includes Miron and the right source for "+details.name);
 }
 std::sort(types.begin(),types.end(),[](int a,int b){return trophyPrice(a)<trophyPrice(b);});
 constexpr int rows=(EnemyTypeCount+2)/3,column=400;
 auto board=LoadRenderTexture(3*column+36,rows*60+100);
 BeginTextureMode(board);ClearBackground(Ink);
 txt("Trofea",24,18,29,Gold,true);
 const std::string legend="Cena za sztukę u Mirona  ·  złoto";
 txt(legend,3*column+12-textWidth(legend,18),27,18,Muted);
 for(int i=0;i<EnemyTypeCount;i++){
  const int type=types[i];const Item trophy=item(EnemyTrophies[type]);
  const float x=18+column*(i/rows),y=76+60*(i%rows);
  rect(x,y,column-6,58,i%rows%2?Panel:Card);
  if(i%rows==0)line(x,y-5,x+column-6,y-5,Gold);
  icon(trophy,x+30,y+29,1.08f);
  merchantTextFit(itemName(trophy),x+64,y+7,270,18,Text);
  merchantTextFit(enemyInfo(type).name,x+64,y+32,270,15,Muted);
  const auto price=std::to_string(itemSellValue(trophy));
  txt(price,x+column-20-textWidth(price,20),y+17,20,Gold);
 }
 EndTextureMode();saveTexture(board,"qa-v42/trofea.png");UnloadRenderTexture(board);
 game.bag[10]=item(Kind::WolfFang,0,2);const auto beforeSale=game.goldBalance();
 point(merchantBagRect(10));clickMerchantPanel(5.0);shot("trofeum");
 check(game.goldBalance()==beforeSale&&game.bag[10].count==2,"first click only selects the trophy");
 clickMerchantPanel(5.1);
 check(game.goldBalance()==beforeSale+itemSellValue(item(Kind::WolfFang))&&game.bag[10].count==1,
       "double click sells exactly one wolf fang at the quoted price");
 game.bag[10]=item(Kind::CobraScale,0,8);point(merchantBagRect(10));clickTowerPanel();
 check(!merchantBuying&&merchantSale.place==Place::Bag&&merchantSale.index==10,"clicking a backpack item selects a monster material for sale");
 point(merchantMaxRect());clickTowerPanel();check(merchantQuantity==8,"MAX selects the whole owned stack");
 auto money=game.goldBalance();point(merchantTradeRect());clickTowerPanel();
 check(game.bag[10].empty()&&game.goldBalance()==money+8*itemSellValue(item(Kind::CobraScale)),"sell button removes only the selected stack and pays its full value");
 point(merchantTradeRect());clickTowerPanel();check(game.goldBalance()==money+8*itemSellValue(item(Kind::CobraScale)),"repeated sell-button click cannot duplicate currency");
 point(merchantOfferRect(0));clickTowerPanel();point(merchantPlusRect());clickTowerPanel();
 check(merchantBuying&&merchantQuantity==2,"offer and quantity controls select a two-potion purchase");
 money=game.goldBalance();int health=game.bagCount(Kind::Health);point(merchantTradeRect());clickTowerPanel();
 check(game.goldBalance()==money-2*itemBuyPrice(item(Kind::Health))&&game.bagCount(Kind::Health)==health+2,"buy button charges the displayed cost and adds the selected quantity");
 point(merchantPageRect(true));clickTowerPanel();check(merchantPage==1,"stock page buttons reveal remaining equipment");
 money=game.goldBalance();health=game.bagCount(Kind::Health);
 point(merchantTradeRect());clickTowerPanel();
 check(merchantSelectedItem().empty()&&selectedMerchantStatus()==TradeResult::InvalidItem&&game.goldBalance()==money&&game.bagCount(Kind::Health)==health,
       "stock page change clears the hidden purchase before confirmation");
 point(merchantOfferRect(5));clickTowerPanel();check(merchantOffer==11&&merchantSelectedItem().kind==Kind::BanditBow,"second page selects its actual better bow");
 mouse={0,0};shot("merchant-equipment");
 game.collectedFragments=4;game.difficulty=Difficulty::Hard;game.gold=5000;
 const Item premium=merchantSelectedItem();
 check(premium.kind==Kind::GroveBow&&itemRarity(premium)==Rarity::ExtremelyRare,"late hard-mode shop selects the improved bow on the same page");
 money=game.goldBalance();point(merchantTradeRect());clickTowerPanel();
 check(game.bagCount(premium.kind)==1&&game.goldBalance()==money-itemBuyPrice(premium),
       "the refreshed equipment row delivers exactly the displayed item and price");
 game.collectedFragments=0;game.difficulty=Difficulty::Normal;

 for(int tier=2;tier<=6;++tier){
  const Item shard=item(Kind::DawnShard,tier);
  const auto details=itemTooltipText(shard,{Place::Bag,10});
  check(merchantItemName(shard)==details.name&&details.stat.find(std::to_string(tier-1)+" z 5")!=std::string::npos,
        "the shop shows the fragment number once and never as an item upgrade");
 }
 const Item upgraded=item(Kind::Sword,2);
 check(merchantItemName(upgraded)==itemName(upgraded)+" +2","the shop retains the tier of upgraded equipment");
 game.bag[10]=item(Kind::DawnShard,3);point(merchantBagRect(10));clickTowerPanel();money=game.goldBalance();point(merchantTradeRect());clickTowerPanel();
 check(game.bag[10].kind==Kind::DawnShard&&game.goldBalance()==money&&selectedMerchantStatus()==TradeResult::Protected,"quest protection applies through the real sell HUD");
 mouse={0,0};shot("merchant-protected-fragment");
 game.bag[10]=item(Kind::CobraScale,0,7);point(merchantBagRect(10));clickTowerPanel();point(merchantMaxRect());clickTowerPanel();mouse={0,0};shot("merchant-selling");
 point(merchantBagRect(10));shot("merchant-tooltip");

 point(merchantCloseRect());clickTowerPanel();check(!towerPanelOpen&&gameplayInputAllowed(),"close button resumes normal gameplay");
 game.player=MerchantPosition+V{-1,0};check(nearestTowerInteraction()&&towerPanelOpen,"trader can be reopened normally");
 game.player=MerchantPosition+V{-TowerUseRange-.5f,0};check(towerPanelInput(0.f)&&!towerPanelOpen,"merchant dialog closes if its context becomes unreachable");
 reset();game.gold=0;nearestTowerInteraction();point(merchantTradeRect());clickTowerPanel();
 check(game.goldBalance()==0&&game.bagCount(Kind::Health)==5&&selectedMerchantStatus()==TradeResult::NotEnoughGold,"insufficient funds show an error without removing any item");
 mouse={0,0};shot("merchant-no-gold");
 reset();nearestTowerInteraction();for(auto& value:game.bag)value=item(Kind::Crystal,0,99);money=game.goldBalance();point(merchantTradeRect());clickTowerPanel();
 check(game.goldBalance()==money&&selectedMerchantStatus()==TradeResult::NoSpace,"full bag rejects UI purchase without consuming currency");
 mouse={0,0};shot("merchant-full-bag");
 for(int i=0;i<3;i++){
  const auto offer=game.merchantOfferItem(i);const int cost=itemBuyPrice(offer);
  reset();nearestTowerInteraction();game.gold=5000;
  std::fill(game.bag.begin(),game.bag.end(),item(Kind::Helmet));
  game.bag[5]=item(offer.kind,offer.tier,96);game.bag[7]=item(offer.kind,offer.tier,98);
  point(merchantOfferRect(i));clickTowerPanel();point(merchantMaxRect());clickTowerPanel();
  check(merchantQuantity==4&&selectedMerchantStatus()==TradeResult::Success,"MAX combines the remaining space of two stacks");
  point(merchantTradeRect());clickTowerPanel();
  check(game.bag[5].count==99&&game.bag[7].count==99&&game.gold==5000-4*cost&&
        game.merchantArrows==MerchantArrowCapacity-(offer.kind==Kind::Arrow?4:0),"MAX purchase fills both stacks and charges exactly four");
  game.gold=cost;game.bag[5]=item(Kind::Gold,0,2*cost);
  point(merchantMaxRect());clickTowerPanel();
  check(merchantQuantity==3&&selectedMerchantStatus()==TradeResult::Success,"MAX counts the slot freed by spending a whole coin stack");
  point(merchantTradeRect());clickTowerPanel();
  check(game.bag[5].kind==offer.kind&&game.bag[5].count==3&&game.goldBalance()==0,"purchased stack occupies the freed coin slot");
  game.bag[5]=item(Kind::Gold,0,99);game.bag[18]=item(Kind::Gold);
  const int limit=std::min(100/cost,offer.kind==Kind::Arrow?game.merchantArrows:99);
  point(merchantMaxRect());clickTowerPanel();
  check(merchantQuantity==limit&&selectedMerchantStatus()==TradeResult::Success,
        "MAX sees a later coin stack that can pay for space in a full backpack");
  point(merchantTradeRect());clickTowerPanel();
  check(game.bag[18].kind==offer.kind&&game.bag[18].count==limit&&game.goldBalance()==100-limit*cost,
        "the selected offer takes the exact slot freed by payment");
  std::fill(game.bag.begin(),game.bag.end(),item(Kind::Crystal,0,99));
  game.gold=4*cost+1;game.bag[14]=item(Kind::Gold,0,cost);
  game.merchantArrows=MerchantArrowCapacity;
  point(merchantMaxRect());clickTowerPanel();
  check(merchantQuantity==5&&selectedMerchantStatus()==TradeResult::Success,
        "MAX reserves an affordable coin slot even if smaller purchases fit the wallet alone");
  point(merchantTradeRect());clickTowerPanel();
  check(game.bag[14].kind==offer.kind&&game.bag[14].count==5&&game.goldBalance()==1,
        "MAX keeps its selection and spends the right total on confirmation");
 }
 reset();nearestTowerInteraction();game.bag[5]=item(Kind::CobraScale,0,8);
 game.gold=GoldLimit-2*itemSellValue(game.bag[5]);
 point(merchantBagRect(5));clickTowerPanel();point(merchantMaxRect());clickTowerPanel();
 check(merchantQuantity==2&&selectedMerchantStatus()==TradeResult::Success,"MAX sale respects remaining gold capacity");
 point(merchantTradeRect());clickTowerPanel();
 check(game.goldBalance()==GoldLimit&&game.bag[5].count==6,"MAX sale preserves the unsold remainder");
 reset();game.developerSession=true;game.bag.resize(BagSize*2);game.bag[6]=item(Kind::Mushroom,0,4);bagScroll={};
 for(int n=7;n<=BagSize+6;++n)game.bag[n]=item(Kind::Boots);
 nearestTowerInteraction();
 point(merchantBagRect(6));clickTowerPanel();point(merchantMaxRect());clickTowerPanel();
 point(merchantPageRect(true));clickTowerPanel();
 check(merchantQuantity==4&&!merchantBuying&&merchantSale.index==6,"stock paging preserves a visible sale");
 point(merchantPageRect(false));clickTowerPanel();point(merchantOfferRect(1));clickTowerPanel();
 point(merchantPlusRect());clickTowerPanel();point(merchantBagRect(0));merchantBagPointer(-5,false,false,false);
 check(bagIndex(0)==BagSize&&merchantBuying&&merchantQuantity==2&&merchantSelectedItem().kind==Kind::Mana,
       "a previous sale cannot reset a visible purchase when browsing the backpack");
 point(merchantPageRect(false));clickTowerPanel();
 check(merchantPage==0&&merchantOffer==1&&merchantQuantity==2,"an inactive page button keeps the current purchase");
 money=game.goldBalance();int manaBefore=game.bagCount(Kind::Mana);point(merchantTradeRect());clickTowerPanel();
 check(game.bagCount(Kind::Mana)==manaBefore+2&&game.goldBalance()==money-2*itemBuyPrice(item(Kind::Mana)),"confirmed purchase matches visible quantity after scrolling");
 bagScroll={};
 reset();game.collectedFragments=1;
 auto scaleDetail=[](){return itemTooltipText(item(Kind::CobraScale),{Place::Bag,1}).stat;};
 check(scaleDetail().find("Samira")!=std::string::npos&&scaleDetail().find("Mirona")!=std::string::npos,
       "cobra scales can be handed in or sold while the caravan waits");
 game.cobraQuest=CobraQuest::Delivered;
 check(scaleDetail().find("Samira")==std::string::npos&&scaleDetail().find("Mirona")!=std::string::npos,
       "the completed errand is not suggested again");
 for(int rank=3;rank<=17;++rank){
  reset();game.collectedFragments=rank/3;game.difficulty=Difficulty(rank%3);
  game.bag.assign(BagSize,{});game.gold=2000;
  const int offerIndex=int(MerchantOffers.size())-1;
  const Item volume=game.merchantOfferItem(offerIndex);
  check(isGrimoire(volume.kind)&&game.buyMerchantItem(offerIndex)==TradeResult::Success&&
        game.bagCount(volume.kind)==1&&game.goldBalance()==2000-itemBuyPrice(volume),
        "the grimoire for this delivery can be purchased at its listed price");
  const int oldCap=game.maxMana();
  check(game.quickTransfer({Place::Bag,0})&&game.maxMana()==oldCap+bookMana(volume.kind),
        "a purchased book goes into the shield slot");
  game.mana=float(game.maxMana());
  check(game.sellMerchantItem({Place::Equip,2})==TradeResult::Success&&game.mana==oldCap&&
        game.maxMana()==oldCap&&game.goldBalance()==2000-itemBuyPrice(volume)+itemSellValue(volume),
        "selling the equipped book clamps mana and credits its unit value");
 }
 reset();game.developerSession=true;game.bag.resize(DeveloperBagLimit);game.gold=1700;
 check(nearestTowerInteraction()&&towerPanelObject==index,"DEV can open the same counter");
 for(double t:{1.,2.,3.}){point(merchantUpgradeRect());clickMerchantPanel(t);clickMerchantPanel(t+.2);}
 check(game.goldBalance()==0&&game.bag.size()==415&&!game.nextBagPrice(),"DEV can test each expansion once");
 refreshDeveloperLoadout(game);
 check(game.bag.size()==415&&!game.nextBagPrice(),"DEV equipment refresh retains the purchased slots");
 reset();check(nearestTowerInteraction()&&towerPanelObject==index,"open counter for upgrades");game.gold=1700;
 point(merchantUpgradeRect());clickMerchantPanel(5);
 check(bagServiceSelected()&&game.bag.size()==30,"one click shows the permanent upgrade without charging");
 shot("merchant-expansion");point(merchantTradeRect());clickMerchantPanel(5.2);clickMerchantPanel(5.3);
 check(game.goldBalance()==1500&&game.bag.size()==35&&!bagServiceSelected(),"double confirmation cannot buy another upgrade");
 for(double t:{6.,7.}){point(merchantUpgradeRect());clickMerchantPanel(t);clickMerchantPanel(t+.2);}
 check(game.goldBalance()==0&&game.bag.size()==45&&!game.nextBagPrice()&&!bagServiceSelected(),"buy remaining upgrades by double click");
 point(merchantUpgradeRect());clickMerchantPanel(8);check(!bagServiceSelected(),"no remaining service after purchase");
 game.bag[44]=item(Kind::CobraScale,0,7);
 point(merchantBagRect(6));clickMerchantPanel(10);merchantBagPointer(-12,false,false,false);
 check(!bagScroll.last()&&merchantSale.index==44&&merchantSelectedItem().kind==Kind::CobraScale,"hidden rows project into an available slot at Miron");
 for(int n=6;n<BagSize;++n)game.bag[n]=item(Kind::Boots);
 point(merchantBagRect(0));merchantBagPointer(-12,false,false,false);check(bagIndex(24)==44,"new last row accessible at Miron's counter");
 reset();report<<"Checks: "<<checks<<"; failures: "<<failures<<'\n';return failures==0;
}
