#pragma once
#include "game.hpp"
#include "tower_story.hpp"
namespace ember {
// Wyliczamy też po odczytaniu gry. Etap wyprawy nie wymaga osobnego pola w pliku zapisu.
inline TowerVisit towerVisit(const Game& game){
 switch(game.dawnFragments()){
  case 1:return game.desertCreated?TowerVisit::Repeat:TowerVisit::First;
  case 2:return game.volcanoCreated?TowerVisit::Repeat:TowerVisit::First;
  case 3:return game.marshCreated?TowerVisit::Repeat:TowerVisit::First;
  case 4:
   if(game.owlFreed)return TowerVisit::Shard;
   if(game.ridgeLight.gate)return TowerVisit::Owl;
   if(game.ridgeLight.steps)return TowerVisit::Gate;
   if(game.ridgeCreated)return TowerVisit::Stairs;
   break;
 }
 return TowerVisit::First;
}
inline void beginEldrinTalk(TowerSequence& scene,const Game& game){
 if(game.developerSession){
  // Start at the tower shot. The descent from the summit and its arrival
  // event belong to the campaign and would move the test character.
  scene.beginReturn(5,false,false,game.heroName);
  scene.enter(TowerPhase::Opening);
  return;
 }
 scene.beginTalk(game.canTravelDesert(),game.dawnFragments(),game.canTravelVolcano(),
                 game.dawnShardUnclaimed(WorldLocation::Desert),game.dawnShardUnclaimed(WorldLocation::Volcano),
                 game.canTravelMarsh(),game.dawnShardUnclaimed(WorldLocation::Swamp),game.canTravelRidge());
 scene.visit=towerVisit(game);
}
inline std::string mironGreeting(const Game& game){
 if(game.dawnFragments()>=5)return addressedTo("Pierwszy spokojny świt od dawna. Dziękuję ci, Wędrowcze.",game.heroName);
 switch(game.fieldLocation){
  case WorldLocation::Desert:return "Piasek wytrzep za progiem. Ostatnio zatarł mi wagę.";
  case WorldLocation::Volcano:return "Czuję siarkę. Znowu będę wietrzył do rana.";
  case WorldLocation::Swamp:return "Kapiesz mi na księgę! O, tu możesz położyć towar.";
  case WorldLocation::Ridge:return "Ogrzej dłonie przy kotle. Potem policzymy złoto.";
  default:return "Skóry na ladę, błoto za progiem. Czego ci trzeba?";
 }
}
inline const char* ridgeMirrorPrompt(const Game& game,int mirror){
 switch(game.thawingBarrier(mirror)){
  case 0:return "Lód na schodach topnieje.";
  case 1:return "Lód przy bramie topnieje.";
  case 2:return "Lód przy skarbcu topnieje.";
 }
 if(mirror==0)return game.ridgeLight.steps?"Schody są już wolne.":"E · skieruj na schody";
 if(mirror==1){
  if(game.ridgeLight.gate&&game.ridgeLight.vault)return "Brama i skarbiec są otwarte.";
  if(game.ridgeLight.gate)return "Shift+E · otwórz skarbiec";
  if(game.ridgeLight.vault)return "E · otwórz bramę";
  return "E · brama     Shift+E · skarbiec";
 }
 return "E · obróć     Shift+E · wstecz";
}
inline const char* dawnQuestHint(const Game& game){
 if(game.inRidge()){
  if(game.owlFreed){
   if(game.recoveredDawnPart(4))return "Serce Świtu odzyskane.";
   return distance(game.player,ridge::Roost)>2.5f?"Podejdź do Sowy pod kopułą.":"Zabierz odłamek spod skrzydła Sowy.";
  }
  if(game.thawingBarrier(0)>=0)return ridgeMirrorPrompt(game,0);
  if(!game.ridgeLight.steps)return "Roztop lód na schodach zwierciadłem.";
  if(!game.ridgeLight.gate&&game.thawingBarrier(1)>=0)return ridgeMirrorPrompt(game,1);
  return !game.ridgeLight.gate?"Na tarasie skieruj światło na bramę.":"Zwab Sowę w promień przy kopule.";
 }
 if(game.inTower()){
  if(game.developerSession)return "Pomów z Eldrinem, by obejrzeć finał.";
  if(game.dawnShardUnclaimed(WorldLocation::Desert))return "Odłamek Wydmy czeka na pustyni.";
  if(game.dawnShardUnclaimed(WorldLocation::Volcano))return "Odłamek Varkhora czeka w Kalderze.";
  if(game.dawnShardUnclaimed(WorldLocation::Swamp))return "Wróć po odłamek do Dzwonnicy Topieli.";
  if(game.recoveredDawnFragments()>=5)return "Pieczęć Popiołu została odnowiona.";
  if(game.owlFreed)return "Odbierz odłamek od Sowy na grani.";
  if(game.recoveredDawnPart(3))return "Pomów z Eldrinem o Grani Zaćmienia.";
  if(game.recoveredDawnPart(2))return "Pomów z Eldrinem o mokradłach.";
  if(game.recoveredDawnPart(1))return "Pomów z Eldrinem o Kalderze.";
  return "Pomów z Eldrinem o Morzu Piasków.";
 }
 if(game.inMarsh())return game.marshBossDead?(game.dawnShardUnclaimed(WorldLocation::Swamp)?"Zbierz odłamek z ciała Dzwonnika.":"Odłamek Dzwonnika odzyskany."):"Za osadą szukaj Dzwonnicy Topieli.";
 if(game.inVolcano())return game.dawnShardUnclaimed(WorldLocation::Volcano)?"Zbierz odłamek z prochów Varkhora.":game.recoveredDawnPart(2)?"Wróć do wieży przez Bramę Eldrina.":"Varkhor strzeże Tronu Serca Kaldery.";
 if(game.inDesert())return game.dawnShardUnclaimed(WorldLocation::Desert)?"Zbierz odłamek ze szczątków Wydmy.":game.recoveredDawnPart(1)?"Wróć do wieży przez Bramę Eldrina.":"Odszukaj Tron Żywej Wydmy.";
 return game.dawnShardUnclaimed(WorldLocation::Forest)?"Zbierz odłamek z ciała Strażnika.":game.recoveredDawnPart(0)?"Pierwsza część odzyskana.":"Odnajdź Strażnika w Ruinach Mchu.";
}
inline const char* mageTravelDescription(const Game& game,bool volcano){
 if(game.dawnShardUnclaimed(WorldLocation::Desert)){
  if(game.dawnShardUnclaimed(WorldLocation::Volcano))return "Dwa odłamki zostały przy szczątkach strażników. Jeden w piasku, drugi w popiele.";
  if(game.dawnShardUnclaimed(WorldLocation::Swamp))return "Wróć po odłamki Żywej Wydmy i Dzwonnika Topieli.";
  return "Odłamek wciąż leży wśród szczątków Żywej Wydmy. Przez Bramę Eldrina wrócisz do wieży.";
 }
 if(game.dawnShardUnclaimed(WorldLocation::Volcano))return "Varkhor został pokonany. Jego odłamek wciąż leży w popiele u stóp tronu.";
 if(game.dawnShardUnclaimed(WorldLocation::Swamp))return "Odłamek czeka pod kloszem dzwonu w Dzwonnicy Topieli.";
 if(game.canTravelMarsh())return "Z Grobli Powrotu idź przez Zatopioną Osadę do dzwonnicy.";
 if(volcano)return game.volcanoBossDead?"Varkhor został pokonany. Drogi do Kaldery i do oazy są wciąż otwarte.":"Bazaltowe mosty prowadzą do Tronu Serca Kaldery. Tam czeka Varkhor. Wrócisz przez Bramę Eldrina.";
 return game.desertBossDead?"Droga do Oazy Bursztynu jest otwarta. Wrócisz przez Bramę Eldrina.":"Od Bramy Piasków ruszaj na południowy wschód do Tronu Żywej Wydmy. Tam znajdziesz drugi odłamek.";
}
struct DawnReturnCaption {const char* title;const char* subtitle;};
inline DawnReturnCaption dawnReturnCaption(const Game& game){
 switch(game.recoveredDawnFragments()){
  case 5:return {"SERCE ŚWITU / ŚWIATŁO W OKNIE","Pięć odłamków po raz pierwszy od wieków jest razem."};
  case 4:return {"SERCE ŚWITU / CZWARTY BLASK","Cztery odłamki. Ostatnia runa wciąż jest ciemna."};
  case 3:return {"SERCE ŚWITU / TRZECI BLASK","Trzy odłamki. Do odzyskania zostały jeszcze dwa."};
  case 2:return {"SERCE ŚWITU / DRUGI BLASK","Dwa odłamki odpowiadają sobie blaskiem."};
  default:return {"SERCE ŚWITU / PIERWSZY BLASK","Nad runami pojawia się pierwsze światło."};
 }
}
inline std::string towerChronicleText(int page,const Game& game){
 const bool restored=game.recoveredDawnFragments()==5;
 if(page==0&&restored)return "W wieży Eldrina pięć odłamków znów złączyło się w Serce Świtu. Jego światło odnowiło Pieczęć Popiołu. Zgasły czerwone rysy nad doliną, a uwolniona od cienia Miedziana Sowa znów czuwa nad granią.";
 if(page==0)return "Mocą Serca Świtu wzniesiono Pieczęć Popiołu, która oddziela nasz świat od Otchłani. Dawno temu Serce podzielono na pięć części. Dziś Eldrin sam podtrzymuje pękającą Pieczęć. By ją odnowić, trzeba połączyć wszystkie odłamki.";
 if(page==1&&restored)return "Kamienny Strażnik, Żywa Wydma i Varkhor strzegli trzech odłamków Serca. Czwarty spoczywał pod kloszem dzwonu na mokradłach. Piąty ukryła pod skrzydłem Miedziana Sowa.";
 if(page==1)return game.recoveredDawnPart(0)?addressedTo("W Ruinach Mchu na północy Wielkiej Kniei Wędrowiec pokonał Kamiennego Strażnika. Gdy ujął odłamek, w wieży rozbłysła pierwsza runa. Każda runa odbija światło jednej części Serca. Same odłamki Wędrowiec nosi przy sobie.",game.heroName):"Kamienny Strażnik strzeże odłamka w Ruinach Mchu na północy Wielkiej Kniei. Dopiero gdy ktoś zabierze odłamek z ruin, pierwsza runa w wieży rozbłyśnie jego światłem.";
 return "W Sali przybycia bije źródło, które przywraca siły podróżnym. Na trzecim piętrze, w pracowni alchemicznej, można uwarzyć mikstury i uzupełnić zapasy u Mirona. Wyżej leży Sala pieczęci, a nad nią obserwatorium Eldrina.";
}
inline const char* towerConstellationHint(const Game& game){
 if(game.dawnShardUnclaimed(WorldLocation::Desert))return "Ślad odłamka nadal prowadzi do Morza Piasków.";
 if(game.dawnShardUnclaimed(WorldLocation::Volcano))return "Ślad odłamka nadal prowadzi do Kaldery Popiołu.";
 if(game.dawnShardUnclaimed(WorldLocation::Swamp))return "Czwarty odłamek pozostał przy Dzwonnicy Topieli.";
 if(game.recoveredDawnFragments()>=5)return "Na niebie nad doliną nie widać już czerwonych szczelin.";
 if(game.owlFreed)return "Pod skrzydłem uwolnionej Sowy lśni ostatni odłamek.";
 if(game.recoveredDawnPart(3))return "Zwierciadło na Grani Zaćmienia odbija światło wieży.";
 if(game.recoveredDawnPart(2))return "Czwarty głos dobiega z Mokradeł Cichych Dzwonów.";
 return game.desertBossDead?"Szlak trzeciego strażnika wiedzie do Kaldery Popiołu.":"Ślad drugiego odłamka prowadzi do Morza Piasków.";
}
}
