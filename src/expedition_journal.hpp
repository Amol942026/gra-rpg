#pragma once

// A read-only view of the existing campaign, rebuilt on opening. No quest
// state in the interface needs migrating or serialising with a saved game.
namespace journal_ui {
struct Chapter {
 WorldLocation realm;
 const char* place;
 const char* name;
 const char* story;
 const char* objective;
 const char* result;
};
inline constexpr Chapter chapters[]={
 {WorldLocation::Forest,"Wielka Knieja","Strażnik wśród ruin",
  "Pośród omszałych kolumn wciąż czuwa Kamienny Strażnik. Powierzono mu pierwszą część Serca Świtu. Tylko ona może otworzyć ci drogę do Eldrina.",
  "Odszukaj Kamiennego Strażnika w Ruinach Mchu, pokonaj go i zabierz odłamek.",
  "W gruzach Strażnika odnalazł się pierwszy odłamek. Jego blask wskazał Eldrinowi drogę do ciebie."},
 {WorldLocation::Desert,"Morze Piasków","Ślad na piasku",
  "Kupcy omijają okolice Tronu Żywej Wydmy. Piasek porusza się tam nawet bez wiatru i skrywa pod sobą drugi odłamek.",
  "Od Bramy Piasków idź na południowy wschód do Tronu Żywej Wydmy. Pokonaj ją i przeszukaj jej szczątki.",
  "Po walce piasek opadł i odsłonił drugi odłamek. Droga do Kaldery stanęła otworem."},
 {WorldLocation::Volcano,"Kaldera Popiołu","Władca Kaldery",
  "Trzecia część Serca trafiła w ręce Varkhora. Do jego tronu wiodą bazaltowe mosty nad rzekami lawy.",
  "Od Bramy Popiołu idź na północny wschód do Tronu Serca Kaldery. Pokonaj Varkhora i wydobądź odłamek z popiołu.",
  "Po Varkhorze pozostała garść popiołu. Spod niej wyłoniła się trzecia część Serca."},
 {WorldLocation::Swamp,"Mokradła Cichych Dzwonów","Zatopiony dzwon",
  "Na mokradłach niesie się głos dzwonu. Eldrin rozpoznał w nim echo czwartego odłamka. Pilnuje go Dzwonnik Topieli.",
  "Przejdź przez Zatopioną Osadę do Dzwonnicy Topieli. Pokonaj Dzwonnika i zabierz odłamek.",
  "Głos dzwonu ucichł. Światło czwartego odłamka odbiło się w zwierciadle na Grani Zaćmienia."},
 {WorldLocation::Ridge,"Grań Zaćmienia","Światło na grani",
  "Ostatni odłamek spoczywa pod skrzydłem Miedzianej Sowy. Cień odebrał jej wolność. Zwierciadła dawnych astronomów wciąż potrafią skupić światło wieży.",
  "Użyj zwierciadeł, żeby otworzyć drogę do kopuły. Zwab Sowę w promień światła.",
  "Cień opuścił Miedzianą Sowę. Pod jej skrzydłem czekała ostatnia część Serca Świtu."}
};
enum class Kind { Heading, Empty, Main, Stage, Scales };
struct Row {
 Kind kind;
 const char* label;
 int chapter=-1;
 bool selectable()const{return kind==Kind::Main||kind==Kind::Stage||kind==Kind::Scales;}
};
struct Journal {
 std::vector<Row> rows;
 int selected=0,parts=0,current=-1;
 bool finished[5]{};
 bool scalesPaid=false,scalesExpired=false;
 int scales=0,payment=0;
 std::string objective;
 bool completed()const{return parts==5;}
 void read(const Game& g){
  *this={};
  for(int i=0;i<5;i++){
   finished[i]=g.recoveredDawnPart(i);
   if(finished[i])++parts;
   else if(current<0)current=i;
  }
  rows.push_back({Kind::Heading,"MISJE GŁÓWNE"});
  selected=int(rows.size());
  rows.push_back({Kind::Main,"Serce Świtu"});
  if(!completed()){
   const auto& c=chapters[current];
   rows.push_back({Kind::Stage,c.name,current});
   if(g.inTower()&&g.developerSession)objective=dawnQuestHint(g);
   else if(g.location!=c.realm){
    if(!g.inTower())objective="Wróć do wieży przez Bramę Eldrina i porozmawiaj z magiem.";
    else if(g.dawnShardUnclaimed(c.realm))objective=dawnQuestHint(g);
    else objective=std::string("Pomów z Eldrinem w wieży. Kolejny cel wyprawy to ")+c.place+".";
   }else if(g.dawnShardUnclaimed(c.realm)||g.inRidge())objective=dawnQuestHint(g);
   else objective=c.objective;
  }else objective=dawnQuestHint(g);
  rows.push_back({Kind::Heading,"MISJE POBOCZNE"});
  const Row scalesTask{Kind::Scales,"Pięć łusek dla Samira"};
  scalesPaid=g.cobraQuest==CobraQuest::Delivered;
  scalesExpired=g.cobraQuest==CobraQuest::Accepted&&!g.charmerVisiting();
  scales=scalesPaid?Game::RequiredScales:std::min(Game::RequiredScales,g.bagCount(ember::Kind::CobraScale));
  payment=g.scaleReward();
  if(g.cobraQuest==CobraQuest::Accepted&&!scalesExpired)rows.push_back(scalesTask);
  else rows.push_back({Kind::Empty,"Brak misji pobocznych"});
  if(scalesExpired){rows.push_back({Kind::Heading,"WYGASŁE MISJE"});rows.push_back(scalesTask);}
  if(parts||scalesPaid)rows.push_back({Kind::Heading,"UKOŃCZONE MISJE"});
  if(scalesPaid)rows.push_back(scalesTask);
  for(int i=4;i>=0;--i)if(finished[i])rows.push_back({Kind::Stage,chapters[i].name,i});
 }
};
inline Journal book;
inline bool active=false,drag=false;
inline float offset=0,grip=0;
inline constexpr Rectangle list{212,234,345,448},rail{570,234,18,list.height},dismiss{1170,135,53,39};
inline constexpr float step=64;
inline float limit(){return std::max(0.f,step*book.rows.size()-list.height);}
inline Rectangle thumb(){
 const float h=rail.height*list.height/(list.height+limit());
 return {rail.x,rail.y+(rail.height-h)*(limit()>0?offset/limit():0.f),rail.width,h};
}
inline Rectangle rowRect(int i){return {list.x,list.y+i*step-offset,list.width,step};}
inline void close(){active=drag=false;offset=grip=0;}
inline bool open(){
 if(!gameplayInputAllowed()||dragging.place!=Place::None||bagScroll.held||minimapPan.held||game.towerReturnPending)return false;
 invalidatePausedWorld();game.cancelBow();game.shieldHeld=false;
 inventoryClicks.clear();waypointClicks.site=nullptr;hovered={};playClock.cancel();
 book.read(game);offset=grip=0;drag=false;active=true;audioSystem.play(Cue::Ui);return true;
}
inline void select(int i){
 if(i<0||i>=int(book.rows.size())||!book.rows[i].selectable())return;
 if(i!=book.selected)audioSystem.play(Cue::Ui);
 book.selected=i;
 offset=std::clamp(offset,std::max(0.f,(i+1)*step-list.height),std::min(limit(),i*step));
}
inline void event(bool dismissKey,int direction,float wheel,bool pressed,bool held){
 if(dismissKey||(pressed&&inside(dismiss))){close();audioSystem.play(Cue::Ui);return;}
 if(pressed&&inside(rail)&&limit()>0){
  const auto t=thumb();
  grip=inside(t)?mouse.y-t.y:t.height*.5f;
  drag=true;
 }
 if(drag){
  offset=limit()*std::clamp((mouse.y-rail.y-grip)/(rail.height-thumb().height),0.f,1.f);
  if(!held)drag=false;
  return;
 }
 if(wheel!=0&&(inside(list)||inside(rail)))offset=std::clamp(offset-wheel*step,0.f,limit());
 if(pressed&&inside(list))select(int((mouse.y-list.y+offset)/step));
 if(direction){
  for(int i=book.selected+direction;i>=0&&i<int(book.rows.size());i+=direction)
   if(book.rows[i].selectable()){select(i);break;}
 }
}
inline void input(){
 event(IsKeyPressed(KEY_O)||IsKeyPressed(KEY_ESCAPE),int(IsKeyPressed(KEY_DOWN))-int(IsKeyPressed(KEY_UP)),
       GetMouseWheelMove(),IsMouseButtonPressed(MOUSE_BUTTON_LEFT),IsMouseButtonDown(MOUSE_BUTTON_LEFT));
}
inline void drawList(){
 const auto origin=panelOrigin();
 clip(list.x+origin.x,list.y+origin.y,list.width,list.height);
 for(int i=0;i<int(book.rows.size());++i){
  auto r=rowRect(i);const auto& entry=book.rows[i];const float cy=r.y+step*.5f;
  if(r.y>=list.y+list.height||r.y+step<=list.y)continue;
  if(entry.kind==Kind::Heading){
   txt(entry.label,r.x+6,cy-10,17,Gold,true);
   const float start=r.x+19+textWidth(entry.label,17,true);
   line(start,cy,r.x+r.width-8,cy,Fade(Gold,.34f));continue;
  }
  if(!entry.selectable()){txt(entry.label,r.x+39,cy-10,17,Muted);continue;}
  bool selected=book.selected==i,over=!drag&&inside(list)&&inside(r);
  bool done=entry.kind==Kind::Scales?book.scalesPaid:entry.kind==Kind::Main?book.completed():book.finished[entry.chapter];
  Rectangle tile{r.x,r.y+2,r.width,r.height-4};
  panel(tile,selected?rgb(47,55,47):over?rgb(33,48,48):Card);
  if(selected){uiFrameBorder(tile,1,Fade(Gold,.69f));rect(tile.x,tile.y,3,tile.height,Gold);}
  menu_scene::crystal(r.x+22,cy,6,9,done?Green:Gold);
  if(!done)menu_scene::crystal(r.x+22,cy,3,5,Card);
  txt(entry.label,r.x+41,r.y+10,19,selected?Gold:Text);
  txt(entry.kind==Kind::Scales?(done?"Samir · nagroda odebrana":book.scalesExpired?"Karawana odjechała":TextFormat("Łuski kobry   %d / 5",book.scales)):entry.chapter<0?done?"Pieczęć odnowiona":"Główna misja wyprawy":chapters[entry.chapter].place,r.x+41,r.y+34,15,Muted);
 }
 EndScissorMode();
 const auto t=thumb();float x=t.x+t.width*.5f,cy=t.y+t.height*.5f;
 rect(x-2,rail.y,4,rail.height,Ink);
 Color brass=limit()>0?(drag||inside(rail)?Gold:rgb(157,134,88)):Line;
 rect(x-4,t.y+2,8,t.height-4,brass);
 rect(x-3,t.y+3,6,t.height-6,Card);
 menu_scene::crystal(x,cy,6,9,brass);menu_scene::crystal(x,cy,3,5,Panel);
}
inline void draw(){
 shadeScreen(rgb(4,12,17,201));
 Rectangle frame{175,102,1090,696};
 panel(frame,rgb(13,26,30,253));uiFrameBorder({185,112,1070,676},1,Fade(Gold,.45f));
 for(float x:{185.f,1255.f})for(float y:{112.f,788.f})menu_scene::crystal(x,y,4,6,Gold);
 center("DZIENNIK WYPRAWY",720,137,32,Text,true);
 panel(dismiss,inside(dismiss)?Card:Panel);center("X",dismiss.x+dismiss.width*.5f,145,19,Gold);
 line(215,200,697,200,Fade(Gold,.44f));menu_scene::crystal(720,200,5,8,Gold);line(743,200,1225,200,Fade(Gold,.44f));
 drawList();
 line(607,232,607,695,Line);
 const auto& row=book.rows[book.selected];
 if(row.kind==Kind::Scales){
  const bool paid=book.scalesPaid,lost=book.scalesExpired;
  const bool enough=book.scales>=Game::RequiredScales;
  txt(paid?"UKOŃCZONA MISJA POBOCZNA":lost?"WYGASŁA MISJA POBOCZNA":"MISJA POBOCZNA",644,244,15,paid?Green:Gold);
  txt(row.label,642,279,28,Text,true);
  icon(item(ember::Kind::CobraScale),1170,277,1.58f);
  line(644,331,1216,331,Line);
  towerParagraph("Samir, zaklinacz kobr, chce naprawić pękniętą tykwę przy flecie. Do uszczelnienia pęknięcia potrzebuje pięciu łusek kobry piaskowej.",644,353,558,Text);
  if(!lost){
   txt(TextFormat(paid?"Oddane łuski    %d / 5":"Łuski kobry w plecaku    %d / 5",book.scales),644,455,19,enough?Green:Gold);
   for(int n=0;n<5;++n)menu_scene::crystal(1086+29*n,467,6,9,n<book.scales?Gold:Line);
  }
  line(644,492,1216,492,Line);
  txt(paid||lost?"ZAKOŃCZENIE":"AKTUALNY CEL",644,514,17,paid?Green:Gold,true);
  towerParagraph(paid?"Samir ma już łuski. Na pożegnanie zaprosił cię do ogniska swojej karawany.":
   lost?"Po odzyskaniu drugiego odłamka karawana opuściła wieżę. Samir ruszył z nią w drogę.":
   enough?"Wróć przez Bramę Eldrina i oddaj łuski Samirowi przy kominku w Sali przybycia, zanim zabierzesz odłamek Żywej Wydmy.":
   "Zbierz łuski z pokonanych kobr na Morzu Piasków. Wróć przez Bramę Eldrina do kominka w Sali przybycia przed zabraniem drugiego odłamka.",644,553,558,Muted);
  line(644,653,1216,653,Line);
  txt(lost?"Nagroda przepadła":TextFormat(paid?"Odebrano %d sztuk złota":"Nagroda    %d sztuk złota",book.payment),644,674,17,paid?Green:Gold);
 }else{
 const int i=row.chapter;const bool main=i<0,done=main?book.completed():book.finished[i];
 txt(main?"MISJA GŁÓWNA":done?"UKOŃCZONA MISJA":"AKTUALNY ETAP",644,244,15,done?Green:Gold);
 txt(row.label,642,279,28,Text,true);
 const auto relic=tower_furniture::relics;
 if(relic.id){
  intro_art::glow(1174,278,56,48,Fade(Gold,.14f));
  DrawTexturePro(relic,{0,0,320,320},{1134,238,80,80},{},0,WHITE);
 }
 line(644,331,1216,331,Line);
 towerParagraph(main?towerChronicleText(0,game):chapters[i].story,644,353,558,Text);
 line(644,492,1216,492,Line);
 menu_scene::crystal(650,525,5,8,done?Green:Gold);
 txt(done?"ZAKOŃCZENIE":"AKTUALNY CEL",668,514,17,done?Green:Gold,true);
 towerParagraph(done?(main?"Pieczęć Popiołu znów chroni dolinę.":chapters[i].result):book.objective.c_str(),644,557,558,Muted);
 line(644,653,1216,653,Line);
 txt(TextFormat("Odzyskane części Serca Świtu  ·  %d / 5",book.parts),644,674,17,Text);
 for(int j=0;j<5;j++){
  float x=1086+29*j;
  menu_scene::crystal(x,685,8,13,book.finished[j]?Gold:Line);
  menu_scene::crystal(x,685,5,9,book.finished[j]?rgb(255,235,172):Panel);
 }
 }
 line(215,723,1225,723,Fade(Gold,.35f));
 center("↑ ↓  Wybierz wpis      ·      Kółko myszy  Przewiń listę      ·      O / ESC  Wróć do gry",720,745,16,Muted);
}
}
