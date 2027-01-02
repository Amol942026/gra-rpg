#pragma once
bool merchantBuying=true;int merchantOffer=0,merchantPage=0,merchantQuantity=1;
Slot merchantSale{};Item merchantSaleSnapshot{};std::string merchantNotice;
constexpr int MerchantRows=6;
InventoryClicks merchantClicks;
float merchantGreetingAge=0;
// A separate quote for the permanent service stays visible on every stock page.
constexpr int BagService=-2;
int merchantBagQuote=0;
bool bagServiceSelected(){return merchantBuying&&merchantOffer==BagService;}
Rectangle merchantUpgradeRect(){return {737,561,554,32};}
Rectangle merchantPortraitFrame(){return {124,119,70,70};}
Rectangle merchantCloseRect(){return {1273,128,42,36};}
Rectangle merchantOfferRect(int row){return {137,248.f+row*50,544,46};}
Rectangle merchantBagRect(int index){return {737.f+(index%5)*108,328.f+(index/5)*47,101,40};}
Rectangle merchantEquipRect(int index){return {737.f+index*93,250,85,54};}
Rectangle merchantPageRect(bool next){return {next?555.f:138.f,557,125,32};}
bool merchantBagPointer(float wheel,bool press,bool down,bool release){
 const int before=bagScroll.first();
 const bool held=bagScroll.pointer(true,wheel,press,down,release);
 if(held||before!=bagScroll.first())merchantClicks.clear();
 if(merchantSale.place==Place::Bag&&bagScroll.last()&&
    (merchantSale.index<bagScroll.first()||merchantSale.index>=bagScroll.first()+BagSize)){
  merchantSale={};merchantSaleSnapshot={};merchantQuantity=1;merchantNotice.clear();
 }
 return held;
}
Rectangle merchantMinusRect(){return {776,641,34,34};}
Rectangle merchantPlusRect(){return {871,641,34,34};}
Rectangle merchantMaxRect(){return {920,641,70,34};}
Rectangle merchantTradeRect(){return {1009,622,282,64};}
Item merchantSelectedItem(){
 if(merchantBuying)return game.merchantOfferItem(merchantOffer);
 Item* value=game.get(merchantSale);return value?*value:Item{};
}
int merchantQuantityLimit(){
 const Item value=merchantSelectedItem();
 if(value.empty()||!stackable(value.kind))return 1;
 // Keep quantity 1 when even one unit is unavailable so the panel shows the rejection reason.
 if(!merchantBuying){
  if(value.kind==Kind::Gold)return value.count; // Coins move from the bag to the wallet.
  const auto room=std::max<std::int64_t>(0,GoldLimit-game.goldBalance());
  return std::clamp(int(room/std::max(1,itemSellValue(value))),1,value.count);
 }
 const int price=std::max(1,itemBuyPrice(value));
 const int stock=value.kind==Kind::Arrow?game.merchantArrows:99;
 const int limit=int(std::min<std::int64_t>(stock,game.goldBalance()/price));
 if(limit<=1)return 1;
 return std::clamp(game.exchangeSpace(Kind::Gold,std::int64_t(limit)*price,value).capacity(),1,limit);
}
void syncMerchantSelection(){
 if(!merchantBuying){Item value=merchantSelectedItem();if(value.kind!=merchantSaleSnapshot.kind||value.tier!=merchantSaleSnapshot.tier||value.shieldWear!=merchantSaleSnapshot.shieldWear){merchantSale={};merchantSaleSnapshot={};merchantQuantity=1;}}
 merchantQuantity=std::clamp(merchantQuantity,1,merchantQuantityLimit());
}
void openMerchantSelection(){merchantClicks.clear();merchantBuying=true;merchantOffer=merchantPage=0;merchantQuantity=1;merchantSale={};merchantSaleSnapshot={};merchantNotice.clear();merchantGreetingAge=0;}
void selectMerchantSale(Slot source){
 Item* value=game.get(source);if(!value||value->empty())return;
 merchantBuying=false;merchantSale=source;merchantSaleSnapshot=*value;merchantQuantity=1;merchantNotice.clear();
}
TradeResult selectedMerchantStatus(){
 syncMerchantSelection();
 if(bagServiceSelected())return game.bagUpgradeStatus(merchantBagQuote);
 if(!merchantBuying)return game.merchantSaleStatus(merchantSale,merchantQuantity);
 std::vector<Item> result;std::int64_t wallet=0;return game.merchantPurchasePlan(merchantOffer,merchantQuantity,result,wallet);
}
void executeMerchantTrade(int quantity){
 const bool upgrade=bagServiceSelected();
 TradeResult status=upgrade?game.buyBagUpgrade(merchantBagQuote):
    merchantBuying?game.buyMerchantItem(merchantOffer,quantity):game.sellMerchantItem(merchantSale,quantity);
 merchantClicks.clear();merchantNotice=game.message;
 if(status!=TradeResult::Success)return;
 if(upgrade)merchantOffer=-1; // Require a fresh selection for the next price.
 invalidatePausedWorld(); // Miron can buy gear directly off the hero.
 syncMerchantSelection();
 if(merchantBuying&&game.merchantOfferItem(merchantOffer).kind==Kind::Arrow&&!game.merchantArrows)
  merchantNotice+=" "+std::string(game.merchantMessage(TradeResult::OutOfStock));
}
void clickMerchantSale(Slot source,double now){
 Item* value=game.get(source);if(!value||value->empty()){merchantClicks.clear();return;}
 bool quick=merchantClicks.press(source,*value,now,mouse.x,mouse.y);selectMerchantSale(source);if(quick)executeMerchantTrade(1);
}
bool clickMerchantPanel(double now){
 syncMerchantSelection();
 if(inside(merchantCloseRect())){merchantClicks.clear();closeTowerPanel();return true;}
 for(bool next:{false,true})if(inside(merchantPageRect(next))){
  merchantClicks.clear();
  const int newPage=std::clamp(merchantPage+(next?1:-1),0,int(MerchantOffers.size()-1)/MerchantRows);
  if(newPage!=merchantPage&&merchantBuying){
   merchantOffer=-1;merchantQuantity=1;merchantNotice.clear();
  }
  merchantPage=newPage;return true;
 }
 if(game.nextBagPrice()&&inside(merchantUpgradeRect())){
  merchantBagQuote=int(game.bag.size());
  const bool quick=merchantClicks.press({Place::None,BagService,merchantBagQuote},{},now,mouse.x,mouse.y);
  merchantBuying=true;merchantOffer=BagService;merchantSale={};merchantSaleSnapshot={};
  merchantQuantity=1;merchantNotice.clear();
  if(quick)executeMerchantTrade(1);
  return true;
 }
 for(int row=0;row<MerchantRows;row++)if(inside(merchantOfferRect(row))){
  int index=merchantPage*MerchantRows+row;if(index<int(MerchantOffers.size())){
   bool quick=merchantClicks.press({Place::None,index,-2},game.merchantOfferItem(index),now,mouse.x,mouse.y);
   merchantBuying=true;merchantOffer=index;merchantSale={};merchantSaleSnapshot={};
   merchantQuantity=1;merchantNotice.clear();if(quick)executeMerchantTrade(1);
  }return true;
 }
 for(int i=0;i<EquipSize;i++)if(inside(merchantEquipRect(i))){clickMerchantSale({Place::Equip,i},now);return true;}
 for(int i=0;i<BagSize;i++)if(inside(merchantBagRect(i))){clickMerchantSale({Place::Bag,bagIndex(i)},now);return true;}
 merchantClicks.clear();
 if(inside(merchantMinusRect())||inside(merchantPlusRect())||inside(merchantMaxRect())){
  const int previous=merchantQuantity;
  const int limit=merchantQuantityLimit();
  const int desired=inside(merchantMaxRect())?limit:previous+(inside(merchantPlusRect())?1:-1);
  merchantQuantity=std::clamp(desired,1,limit);
  if(previous!=merchantQuantity)merchantNotice.clear();
  return true;
 }
 if(inside(merchantTradeRect())){
  if(!merchantBuying||merchantOffer>=0||bagServiceSelected())executeMerchantTrade(merchantQuantity);return true;
 }
 return true;
}
void merchantTextFit(const std::string& text,float x,float y,float width,float size,Color color){
 while(size>14&&textWidth(text,size)>width)size--;txt(text,x,y,size,color);
}
std::string merchantItemName(Item value){
 // A shard stores its position in the story, not an upgrade to a piece of equipment.
 if(value.tier<=0||gearSlot(value.kind)<0)return itemName(value);
 return itemName(value)+" +"+std::to_string(value.tier);
}
void drawMerchantSlot(Slot source,Rectangle r,const char* emptyLabel=""){
 Item* value=game.get(source);bool selected=!merchantBuying&&merchantSale.place==source.place&&merchantSale.index==source.index;
 panel(r,selected?rgb(46,57,49):inside(r)?Card:Panel);uiFrameBorder(r,selected?2:1,selected?Gold:Line);
 if(value&&!value->empty()){
  icon(*value,r.x+r.width*.5f,r.y+r.height*.5f-2,.59f);
  if(value->count>1)txt(std::to_string(value->count),r.x+r.width-27,r.y+r.height-16,14,Text);
  rect(r.x+5,r.y+r.height-3,r.width-10,1,rarity(*value));
 }else if(*emptyLabel)center(emptyLabel,r.x+r.width/2,r.y+19,14,Muted);
}
void drawMerchantPanel(){
 syncMerchantSelection();
 shadeScreen(rgb(5,12,16,220));panel({98,110,1244,666},rgb(19,29,31));
 rect(99,111,5,664,Gold);line(130,198,1310,198,Line);
 const auto greeting=mironGreeting(game);
 const float greetingEnd=story_speech::duration(greeting);
 dialogue_portraits::draw(dialogue_portraits::Speaker::Miron,merchantPortraitFrame(),Gold,
                          dialogue_portraits::pose(greeting,merchantGreetingAge,merchantGreetingAge>=greetingEnd));
 txt("Miron",207,129,30,Text,true);txt("HANDLARZ WIEŻY",208,169,14,Gold);
 txt(story_speech::visible(greeting,merchantGreetingAge),399,150,18,Text);
 ornament_art::badge(ornament_art::Coins,1043,159);merchantTextFit(TextFormat("ZŁOTO  %lld",static_cast<long long>(game.goldBalance())),1061,149,198,20,Gold);
 panel(merchantCloseRect(),inside(merchantCloseRect())?Card:Panel);center("X",1294,135,19,Gold);
 txt("KUP OD MIRONA",138,219,17,Gold);
 merchantTextFit(TextFormat("Ukończone krainy  %d/5   ·   %s",game.collectedFragments,difficultyRules(game.difficulty).name),389,220,292,15,Muted);
 txt("SPRZEDAJ Z PLECAKA LUB EKWIPUNKU",737,219,17,Gold);
 line(713,217,713,590,Line);
 for(int row=0;row<MerchantRows;row++){
  int index=merchantPage*MerchantRows+row;if(index>=int(MerchantOffers.size()))break;
  Item value=game.merchantOfferItem(index);Rectangle r=merchantOfferRect(row);bool selected=merchantBuying&&merchantOffer==index;
  panel(r,selected?rgb(47,54,42):inside(r)?Card:Panel);uiFrameBorder(r,selected?2:1,selected?Gold:Line);
  icon(value,r.x+28,r.y+23,.62f);const std::string name=merchantItemName(value);
  merchantTextFit(name,r.x+55,r.y+5,342,18,rarity(value));
  std::string detail=isGrimoire(value.kind)?bookBonus(value.kind):gearSlot(value.kind)>=0?std::string(gearSlot(value.kind)==0||gearSlot(value.kind)==5?"Atak +":"Pancerz +")+std::to_string(power(value)):
   value.kind==Kind::Health?"+50 HP":value.kind==Kind::Mana?"+35 many":"Amunicja do łuku";
  if(value.kind==Kind::Arrow)detail+=" · Zapas: "+std::to_string(game.merchantArrows)+" / "+std::to_string(MerchantArrowCapacity);
  txt(detail+" · "+rarityName(itemRarity(value)),r.x+55,r.y+27,14,Muted);
  txt(std::to_string(itemBuyPrice(value))+" zł",r.x+r.width-90,r.y+16,16,Gold);
 }
 for(bool next:{false,true}){Rectangle r=merchantPageRect(next);panel(r,inside(r)?Card:Panel);center(next?"DALEJ >":"< WSTECZ",r.x+r.width/2,r.y+8,14,Gold);}
 center(TextFormat("OFERTA %d / %d",merchantPage+1,int(MerchantOffers.size()+MerchantRows-1)/MerchantRows),413,566,14,Muted);
 const char* slots[]={"BROŃ","HEŁM","TARCZA","ZBROJA","BUTY","BIŻUT."};
 for(int i=0;i<EquipSize;i++)drawMerchantSlot({Place::Equip,i},merchantEquipRect(i),slots[i]);
 txt("PLECAK · 2× LPM: sprzedaj jedną sztukę",737,311,14,Muted);
 for(int i=0;i<BagSize;i++)drawMerchantSlot({Place::Bag,bagIndex(i)},merchantBagRect(i));
 bagScroll.draw(true);
 const bool service=bagServiceSelected();
 if(const int price=game.nextBagPrice()){
  const auto r=merchantUpgradeRect();
  panel(r,service?rgb(47,54,42):inside(r)?Card:Panel);
  uiFrameBorder(r,1,service||inside(r)?Gold:Line);
  for(int n=0;n<5;++n){
   const float x=r.x+11+n*11;
   uiFrameBorder({x,r.y+12,9,9},1,n==4?Gold:Muted);
  }
  txt(TextFormat("Powiększ plecak do %d pól  (+%d)",int(game.bag.size())+BagUpgradeSlots,BagUpgradeSlots),
      r.x+78,r.y+7,17,Text);
  ornament_art::badge(ornament_art::Coins,r.x+r.width-103,r.y+16);
  txt(std::to_string(price)+" zł",r.x+r.width-86,r.y+8,16,Gold);
 }else txt("Skup sprzętu, mikstur, amunicji i trofeów bestii.",737,572,14,Muted);
 panel({129,603,1180,109},rgb(13,23,26));
 Item selected=merchantSelectedItem();TradeResult status=selectedMerchantStatus();
 if(service){
  txt(TextFormat("Powiększenie plecaka  ·  %d / %d",1+(merchantBagQuote-game.baseBagSize())/BagUpgradeSlots,int(BagUpgradePrices.size())),152,620,20,Gold);
  txt("Miron doszyje dodatkową kieszeń na pięć przedmiotów.",152,650,16,Text);
  txt(TextFormat("Pojemność wzrośnie z %d do %d pól na stałe.",merchantBagQuote,merchantBagQuote+BagUpgradeSlots),152,675,15,Muted);
 }else if(!selected.empty()){
  icon(selected,157,647,.64f);
  const std::string name=merchantItemName(selected);
  merchantTextFit(name,191,617,550,20,rarity(selected));
  ItemTooltipText details=itemTooltipText(selected,merchantBuying?Slot{}:merchantSale);
  merchantTextFit(std::string(rarityName(itemRarity(selected)))+" · "+details.stat,191,647,550,14,Muted);
  merchantTextFit(details.value,191,673,550,14,Gold);
 }else txt("Wybierz towar lub przedmiot do sprzedaży.",152,639,18,Muted);
 if(!service){
 txt("LICZBA SZTUK",776,616,14,Muted);
 for(auto button:{merchantMinusRect(),merchantPlusRect(),merchantMaxRect()})panel(button,inside(button)?Card:Panel);
 center("-",793,647,18,Gold);center(std::to_string(merchantQuantity),840,649,17,Text);center("+",888,647,18,Gold);center("MAX",955,650,14,Gold);
 }
 Rectangle action=merchantTradeRect();bool available=status==TradeResult::Success;panel(action,available?(inside(action)?rgb(67,82,52):rgb(43,61,45)):rgb(29,37,39));
 uiFrameBorder(action,1,available?Gold:Line);center(service?"POWIĘKSZ":merchantBuying?"KUP":"SPRZEDAJ",action.x+action.width/2,action.y+10,18,available?Text:Muted);
 std::int64_t amount=service?game.nextBagPrice():std::int64_t(merchantBuying?itemBuyPrice(selected):itemSellValue(selected))*merchantQuantity;
 center(std::to_string(amount)+" złota",action.x+action.width/2,action.y+35,16,available?Gold:Muted);
 std::string notice=!merchantNotice.empty()?merchantNotice:merchantBuying&&merchantOffer==-1?"Wybierz towar z bieżącej strony.":status!=TradeResult::Success?game.merchantMessage(status):service?"Rozbudowa jest możliwa nawet z pełnym plecakiem.":"2× LPM: kup / sprzedaj jedną sztukę. Przyciski ilości pozwalają handlować całym stosem.";
 merchantTextFit(notice,139,724,1170,15,status==TradeResult::Success?Green:Gold);

 // The same value/rarity descriptions apply to stock, backpack and worn gear.
 for(int row=0;row<MerchantRows;row++)if(inside(merchantOfferRect(row))){
  Item value=game.merchantOfferItem(merchantPage*MerchantRows+row);
  if(!value.empty())drawItemTooltip(value,{},"Cena zakupu: "+std::to_string(itemBuyPrice(value))+" złota / szt.");return;
 }
 for(int i=0;i<BagSize;i++)if(inside(merchantBagRect(i))){Slot slot{Place::Bag,bagIndex(i)};Item* value=game.get(slot);if(value&&!value->empty())drawItemTooltip(*value,slot,dawnArtifact(value->kind)?"Artefakt fabularny · nie na sprzedaż":"2× LPM: sprzedaj jedną sztukę.");return;}
 for(int i=0;i<EquipSize;i++)if(inside(merchantEquipRect(i))){Item* value=game.get({Place::Equip,i});if(value&&!value->empty())drawItemTooltip(*value,{Place::Equip,i},"2× LPM: sprzedaj noszony sprzęt.");return;}
}
