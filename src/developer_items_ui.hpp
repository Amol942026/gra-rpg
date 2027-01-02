#pragma once
// Only opened from the DEV HUD. Catalogue entries keep the original item
// ID, plus the campaign part for the five otherwise identically named shards.
namespace developer_items {
inline constexpr int Rows=8;
inline constexpr const char* filters[]={"Wszystko","Broń","Hełmy","Tarcze i księgi","Pancerze","Buty","Biżuteria","Zapasy","Materiały","Artefakty"};
struct Entry {Item value;std::string name,key;int category;};
inline std::vector<Entry> catalogue;
inline std::vector<int> matches;
inline bool active=false,numberFocus=false,held=false,replaceNumber=false;
inline int group=0,first=0,chosen=0,quantity=1;
inline float grab=0;
inline std::string query,notice;
inline constexpr Rectangle search{180,246,598,42},less{820,528,56,46},number{887,528,238,46},more{1136,528,56,46},
                           add{820,610,372,56},track{757,305,19,396},back{820,702,372,38};
inline Rectangle filter(int i){return {180.f+i*105+(i>3?22.f:0.f),190,i==3?122.f:100.f,38};}
inline Rectangle row(int i){return {180,303.f+50*i,567,46};}
inline int last(){return std::max(0,int(matches.size())-Rows);}
inline Rectangle thumb(){
 float height=std::max(25.f,track.height*Rows/std::max(Rows,int(matches.size())));
 return {track.x+3,track.y+(track.height-height)*first/std::max(1,last()),13,height};
}
inline std::string folded(const std::string& value){
 std::string key;
 for(const char* p=value.c_str();*p;){
  int bytes=0,c=GetCodepointNext(p,&bytes);p+=bytes;
  switch(c){
   case 260:case 261:c='a';break;case 262:case 263:c='c';break;
   case 280:case 281:c='e';break;case 321:case 322:c='l';break;
   case 323:case 324:c='n';break;case 211:case 243:c='o';break;
   case 346:case 347:c='s';break;case 377:case 378:case 379:case 380:c='z';break;
  }
  if(c>=32&&c<127)key+=char(std::tolower(c));
 }
 return key;
}
inline void filterList(){
 first=chosen=0;matches.clear();notice.clear();held=false;
 const auto key=folded(query);
 for(int i=0;i<int(catalogue.size());++i){
  const auto& e=catalogue[i];
  if((!group||e.category==group)&&e.key.find(key)!=std::string::npos)matches.push_back(i);
 }
}
inline void open(){
 if(!game.developerSession)return;
 if(catalogue.empty()){
  for(int id=1;id<ItemKindCount;id++){
   const Kind k=Kind(id);const int slot=gearSlot(k);
   const int category=slot>=0?slot+1:dawnArtifact(k)?9:material(k)?8:7;
   for(int part=1;part<=(k==Kind::DawnShard?5:1);part++){
    Item value=item(k,k==Kind::DawnShard?part+1:0);
    std::string name=itemName(value);
    if(k==Kind::DawnShard)name+=" · "+std::to_string(part)+"/5";
    catalogue.push_back({value,name,folded(name)+(isGrimoire(k)?" ksiega czarow":""),category});
   }
  }
  std::sort(catalogue.begin(),catalogue.end(),[](auto& a,auto& b){return a.key<b.key;});
 }
 query.clear();group=0;quantity=1;numberFocus=false;active=true;filterList();
}
inline void summon(){
 if(matches.empty()||!quantity)return;
 const auto& entry=catalogue[matches[chosen]];
 const Item v=entry.value;
 const int index=summonDeveloperItem(game,v.kind,quantity,v.kind==Kind::DawnShard?v.tier-1:1);
 if(index<0){notice="Brak miejsca w plecaku.";game.sound(Cue::Reject,game.player);return;}
 bagScroll={};bagScroll.row=std::min(bagScroll.last(),index/BagScroll::Columns);
 game.sound(Cue::Pickup,game.player);
 notice="Dodano "+std::to_string(quantity)+" szt.   ·   W plecaku "+std::to_string(game.bagCount(v.kind));
 replaceNumber=true;
}
inline void scroll(float y){
 const float range=track.height-thumb().height;
 if(range>0)first=std::clamp(int(std::round((y-track.y-grab)*last()/range)),0,last());
}
inline void click(){
 if(inside(number)){numberFocus=replaceNumber=true;return;}
 if(inside(less)||inside(more)){
  const int step=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT)?10:1;
  quantity=std::clamp(quantity+(inside(more)?step:-step),1,DeveloperMaxSummon);
  replaceNumber=true;notice.clear();return;
 }
 if(inside(add)){summon();return;}
 if(inside(track)&&last()){
  grab=inside(thumb())?mouse.y-thumb().y:thumb().height*.5f;
  held=true;scroll(mouse.y);return;
 }
 numberFocus=false;quantity=std::max(1,quantity);
 if(inside(search)&&mouse.x>search.x+search.width-42){query.clear();filterList();return;}
 for(int i=0;i<int(std::size(filters));i++)if(inside(filter(i))){
  group=i;filterList();return;
 }
 for(int i=0;i<Rows&&first+i<int(matches.size());i++)if(inside(row(i))){
  chosen=first+i;notice.clear();return;
 }
}
inline void input(){
 if(held){held=IsMouseButtonDown(MOUSE_BUTTON_LEFT);if(held)scroll(mouse.y);}
 else first=std::clamp(first-int(std::round(GetMouseWheelMove()*3)),0,last());
 if(IsKeyPressed(KEY_TAB)){numberFocus=!numberFocus;replaceNumber=true;quantity=std::max(1,quantity);}
 if(IsKeyPressed(KEY_BACKSPACE)||IsKeyPressedRepeat(KEY_BACKSPACE)){
  if(numberFocus){quantity/=10;replaceNumber=false;notice.clear();}
  else if(!query.empty()){int bytes=0;GetCodepointPrevious(query.data()+query.size(),&bytes);query.resize(query.size()-bytes);filterList();}
 }
 for(int c=GetCharPressed();c;c=GetCharPressed()){
  if(numberFocus){
   if(c>='0'&&c<='9'){quantity=std::min(DeveloperMaxSummon,(replaceNumber?0:quantity)*10+c-'0');replaceNumber=false;notice.clear();}
  }else if(c>=32&&c<=380&&query.size()<40){
   int bytes=0;const char* encoded=CodepointToUTF8(c,&bytes);query.append(encoded,bytes);filterList();
  }
 }
 if(!matches.empty()){
  const int step=(IsKeyPressed(KEY_DOWN)||IsKeyPressedRepeat(KEY_DOWN))-(IsKeyPressed(KEY_UP)||IsKeyPressedRepeat(KEY_UP));
  if(step){chosen=std::clamp(chosen+step,0,int(matches.size())-1);first=std::clamp(first,std::max(0,chosen-Rows+1),std::min(last(),chosen));notice.clear();}
  if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER))summon();
 }
}
inline void draw(){
 auto button=[](Rectangle r,const std::string& label,bool on,int size){
  panel(r,on?rgb(57,54,38):inside(r)?Card:Panel);uiFrameBorder(r,1,on||inside(r)?Gold:Line);
  center(label,r.x+r.width*.5f,r.y+(r.height-size)*.5f-1,size,on||inside(r)?Gold:Text);
 };
 for(int i=0;i<int(std::size(filters));++i)button(filter(i),filters[i],group==i,15);
 panel(search,Panel);uiFrameBorder(search,1,numberFocus?Line:Gold);
 merchantTextFit(query.empty()?"Szukaj po nazwie…":query,196,257,508,18,query.empty()?Muted:Text);
 if(!query.empty())center("×",756,253,23,Gold);
 if(matches.empty())center("Brak pasujących przedmiotów",466,453,21,Muted);
 for(int i=0;i<Rows&&first+i<int(matches.size());++i){
  const auto r=row(i);const auto& entry=catalogue[matches[first+i]];
  const bool selected=first+i==chosen;
  panel(r,selected?rgb(54,50,35):inside(r)?Card:Panel);uiFrameBorder(r,1,selected?Gold:Line);
  icon(entry.value,r.x+28,r.y+23,.79f);
  merchantTextFit(entry.name,r.x+62,r.y+13,462,18,selected?Gold:Text);
  diamond(r.x+r.width-21,r.y+23,4,6,rarity(entry.value));
 }
 panel(track,Panel);const auto handle=thumb();panel(handle,held||inside(track)?Gold:rgb(161,134,86));
 center("Znaleziono "+std::to_string(matches.size()),470,720,16,Muted);
 panel({802,246,408,454},Panel);uiFrameBorder({802,246,408,454},1,Line);
 if(!matches.empty()){
  const auto& entry=catalogue[matches[chosen]];
  const auto v=entry.value;
  icon(v,1006,318,2.45f);
  center(rarityName(itemRarity(v)),1006,386,16,rarity(v));
  float size=22;while(size>14&&textWidth(entry.name,size)>371)--size;
  center(entry.name,1006,415,size,Text,true);
  center(isGrimoire(v.kind)?bookBonus(v.kind):filters[entry.category],1006,455,16,Muted);
 }
 center("LICZBA SZTUK",1006,499,15,Gold);
 button(less,"–",false,26);button(number,quantity?std::to_string(quantity):"",numberFocus,21);button(more,"+",false,24);
 center("1–999   ·   Z klawiszem Shift zmieniasz o 10",1006,583,14,Muted);
 button(add,"DODAJ DO PLECAKA",!matches.empty()&&quantity,18);
 center(notice,1006,672,15,Gold);
 button(back,"WRÓĆ DO GRY",false,15);
}
}
