#pragma once
// Part of the tower's modal input path. Only the two confirmed transactions
// mutate the quest. Closing or declining an offer leaves it available.
namespace charmer_dialogue {
enum class Choice { Continue, Offer, Deliver };
using Speaker=dialogue_portraits::Speaker;
struct LineOfSpeech {Speaker who;std::string text;Choice choice;};
inline std::vector<LineOfSpeech> lines;
inline int index=0,selection=0;
inline float age=0;
constexpr Rectangle frame{212,248,1016,404},portrait{253,311,224,224},closeBox{1148,269,52,36};
inline Rectangle button(int k){return {k?980.f:752.f,558,210,42};}
inline const auto& current(){return lines[index];}
inline void start(){
 lines.clear();age=0;index=selection=0;
 auto samir=[](std::string text,Choice c=Choice::Continue){lines.push_back({Speaker::Samir,std::move(text),c});};
 auto hero=[](std::string text){lines.push_back({Speaker::Wanderer,std::move(text),Choice::Continue});};
 if(game.cobraQuest==CobraQuest::Delivered){
  samir("Słyszysz ten niski ton? Już nie świszczy. Teraz nawet moja kapryśna towarzyszka wystawi łeb z kosza.");
 }else if(game.cobraQuest==CobraQuest::Available){
  samir(addressedTo("Ostrożnie z tym koszem, wędrowcze. Z nas dwojga tylko ja lubię, gdy ktoś mnie budzi.",game.heroName));
  hero("A ja myślałem, że to drewno tak syczy. Co cię sprowadza do Eldrina?");
  samir("Pękła mi tykwa przy flecie. Eldrin ma żywicę, ale na pustynny skwar pomaga tylko łatka z łusek. Potrzeba mi pięciu, od kobr piaskowych.");
  hero("Mam ruszyć na Morze Piasków. Ile mam czasu?");
  samir("Do odjazdu karawany. Wróć przez Bramę Eldrina, zanim zabierzesz odłamek Żywej Wydmy. Zapłacę ci za łuski. Umowa stoi?",Choice::Offer);
 }else if(game.bagCount(Kind::CobraScale)<Game::RequiredScales){
  hero("Jeszcze szukam łusek. Jak rozpoznam te właściwe?");
  samir("Obróć łuskę pod słońce. Jeśli mieni się złotem, masz ją. Przynieś mi pięć, zanim zabierzesz odłamek Żywej Wydmy.");
 }else{
  hero("Mam łuski. Po drodze co chwila sprawdzałem, czy w plecaku nic nie syczy.");
  samir("Pokaż… Piasek wygładził je jak szkło. Mogę je wziąć? Zapłacę, tak jak obiecałem.",Choice::Deliver);
 }
}
inline void respond(bool yes){
 const auto c=current().choice;
 if(c==Choice::Continue){
  if(index+1==int(lines.size())){closeTowerPanel();return;}
  ++index;
 }else{
  lines.clear();index=0;
  if(c==Choice::Offer){
   if(yes&&game.acceptScales()){
    lines.push_back({Speaker::Wanderer,"Stoi. Wrócę z łuskami, zanim sięgnę po odłamek.",Choice::Continue});
    lines.push_back({Speaker::Samir,"Będę przy ogniu. Poznasz mnie po fałszywych nutach.",Choice::Continue});
   }else lines.push_back({Speaker::Wanderer,"Nic nie obiecuję. Jeśli zmienię zdanie, wrócę tu przed odjazdem karawany.",Choice::Continue});
  }else if(!yes)lines.push_back({Speaker::Wanderer,"Jeszcze chwilę je zatrzymam. Wrócę przed twoim wyjazdem.",Choice::Continue});
  else if(game.deliverScales()){
   lines.push_back({Speaker::Samir,"Trzymaj sakiewkę. A gdy na szlaku usłyszysz mój flet, podejdź do ognia. Zawsze znajdzie się dla ciebie miejsce przy karawanie.",Choice::Continue});
  }else lines.push_back({Speaker::Samir,"Nie zmieścisz tylu monet. Zrób trochę miejsca w sakiewce, a potem wróć. Łuski zostają u ciebie.",Choice::Continue});
 }
 selection=0;age=0;
}
inline bool click(){
 if(inside(closeBox)){closeTowerPanel();return true;}
 if(current().choice==Choice::Continue){
  if(inside(frame)){
   const auto end=story_speech::duration(current().text);
   if(age<end)age=end;else respond(true);
  }
 }else if(inside(button(0)))respond(true);
 else if(inside(button(1)))respond(false);
 return true;
}
inline void input(float dt){
 age=std::min(age+dt,story_speech::duration(current().text));
 if(IsKeyPressed(KEY_ESCAPE)){closeTowerPanel();return;}
 if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){click();return;}
 if(IsKeyPressed(KEY_LEFT)||IsKeyPressed(KEY_RIGHT)||IsKeyPressed(KEY_TAB))selection=1-selection;
 if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE)){
  const auto end=story_speech::duration(current().text);
  if(age<end)age=end;else respond(!selection||current().choice==Choice::Continue);
 }
}
inline void draw(){
 const auto& lineOfSpeech=current();
 const auto choice=lineOfSpeech.choice;
 const bool guest=lineOfSpeech.who==Speaker::Samir;
 const bool complete=age>=story_speech::duration(lineOfSpeech.text);
 shadeScreen(rgb(4,10,16,197));panel(frame,rgb(14,26,29,253));
 uiFrameBorder({222,258,996,384},1,Fade(Gold,.52f));
 for(float x:{222.f,1218.f})for(float y:{258.f,642.f})diamond(x,y,4,6,Gold);
 panel(closeBox,inside(closeBox)?Card:Panel);center("X",1174,276,18,Gold);
 dialogue_portraits::draw(lineOfSpeech.who,portrait,guest?Gold:Green,
   dialogue_portraits::pose(lineOfSpeech.text,age,complete));
 txt(guest?"Samir":game.heroName,516,319,28,guest?Gold:Green,true);
 if(guest)txt("ZAKLINACZ KOBR",638,326,15,Muted);
 towerParagraph(story_speech::visible(lineOfSpeech.text,age).c_str(),518,375,653,Text);
 line(518,516,1187,516,Line);
 if(choice!=Choice::Continue){
  icon(item(Kind::CobraScale),318,579,.72f);
  line(347,579,383,579,Line);diamond(365,579,3,5,Gold);
  ornament_art::badge(ornament_art::Coins,411,579);
 }
 auto option=[](Rectangle box,const char* text,bool chosen){
  panel(box,chosen?rgb(47,54,46):Card);uiFrameBorder(box,1,chosen?Gold:Line);
  center(text,box.x+box.width*.5f,box.y+(box.height-17)*.5f,17,chosen?Gold:Text);
 };
 if(choice==Choice::Continue)option(button(1),!complete?"Pokaż całość":index+1<int(lines.size())?"Dalej":"Zakończ rozmowę",true);
 else{
  const int highlight=inside(button(0))?0:inside(button(1))?1:selection;
  option(button(0),choice==Choice::Offer?"Przyjmij misję":"Oddaj łuski",!highlight);
  option(button(1),choice==Choice::Offer?"Odrzuć":"Później",highlight);
 }
}
}
