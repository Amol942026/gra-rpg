#pragma once
#include "tower_chamber_pose.hpp"

void completeCampaign();
namespace end_credits {inline Rectangle skipButton();}

void clearStoryMenus(){
    quickPickerSlot=-1;spellLessonOpen=false;spellBookNotice.clear();
    game.cancelBow();game.closeCorpse();welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=weaponWheelOpen=false;
    towerPanelOpen=false;towerPanelObject=-1;towerPage=0;dragging={};audioDragging=-1;nearbyPage=0;hovered={};
}
void startTowerReturn(){if(game.takeTowerReturn()){clearStoryMenus();towerStory.beginReturn(game.dawnFragments(),game.dawnShardUnclaimed(WorldLocation::Desert),game.dawnShardUnclaimed(WorldLocation::Volcano));}}
bool talkToMage(){
    if(!gameplayInputAllowed()||dragging.place!=Place::None||!game.inTower())return false;
    if(!game.mageReachable()){game.say("Podejdź bliżej Eldrina, aby porozmawiać (E / PPM).");return false;}
    clearStoryMenus();beginEldrinTalk(towerStory,game);game.sound(Cue::Ui,game.player);return true;
}
void towerAction(bool advance,bool skip,float dt,bool focused=true){
    if(!towerStory.active()||!focused)return;
    if(skip)towerStory.skip();else if(advance)towerStory.advance();
    towerStory.update(dt);
    if(towerStory.takeArrival()){game.enterMageTower();game.sound(Cue::TeleportArrival,game.player);mouse={0,0};startupLog.write("Dawn shard collected: hero returned to Eldrin's tower");}
    if(towerStory.takeDesertArrival()){
        if(towerStory.travelRidge?game.travelToRidge():towerStory.travelMarsh?game.travelToMarsh():towerStory.travelVolcano?game.travelToVolcano():game.travelToDesert()){dragging={};nearbyPage=0;mouse={0,0};startupLog.write("Eldrin dialogue choice: hero teleported to the chosen realm");}
        else towerStory.enter(TowerPhase::Finished);
    }
    if(towerStory.takeCompletion()){
        game.finishTowerReturn();
        if(towerStory.finale())completeCampaign();
    }
}
Rectangle ridgeTravelButton(){return {395,320,650,44};}
Rectangle marshTravelButton(){return {395,374,650,46};}
Rectangle volcanoTravelButton(){return {395,430,650,46};}
Rectangle desertTravelButton(){return {395,487,650,46};}
Rectangle mageLessonButton(){return {395,544,650,46};}
Rectangle desertStayButton(){return {395,601,650,46};}
bool clickMageTravelChoice(){
 if(towerStory.phase!=TowerPhase::Choice)return false;
 if((inside(ridgeTravelButton())&&game.canTravelRidge()&&towerStory.chooseRidge())||
    (inside(marshTravelButton())&&game.canTravelMarsh()&&towerStory.chooseMarsh())||
    (inside(volcanoTravelButton())&&game.canTravelVolcano()&&towerStory.chooseVolcano())||
    (inside(desertTravelButton())&&game.canTravelDesert()&&towerStory.chooseDesert())){
  game.sound(Cue::TeleportCast,game.player);
  return true;
 }
 if(inside(mageLessonButton())&&game.spellLessonsUnlocked()){openSpellLessons();return spellBookOpen&&spellLessonOpen;}
 if(inside(desertStayButton())){towerStory.skip();return true;}return false;
}
void towerInput(float dt){
 bool pressed=IsMouseButtonPressed(MOUSE_BUTTON_LEFT),focused=IsWindowFocused();
 if(towerStory.credits()){
  const bool skip=IsKeyPressed(KEY_SPACE)||IsKeyPressed(KEY_ENTER)||(pressed&&inside(end_credits::skipButton()));
  towerAction(false,skip,dt,focused);return;
 }
 if(towerStory.phase==TowerPhase::Choice){if(focused&&pressed)clickMageTravelChoice();towerAction(false,false,dt,focused);return;}
 towerAction(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE)||pressed,pressed&&inside(introSkipButton()),dt,focused);
}
void drawMageTravelChoice(){
 panel({320,172,800,515},rgb(22,27,39));line(350,199,1090,199,Gold);
 dialogue_portraits::draw(dialogue_portraits::Speaker::Eldrin,{347,212,83,83},rgb(191,148,243));
 center("ELDRIN — NASTĘPNA WYPRAWA",720,223,27,Text,true);
 center(towerStory.fragments>=5?"DROGI Z WIEŻY":towerStory.missingDesertShard?"MORZE PIASKÓW":towerStory.offerRidge?"GRAŃ ZAĆMIENIA":towerStory.offerMarsh?"MOKRADŁA CICHYCH DZWONÓW":towerStory.offerVolcano?"KALDERA POPIOŁU":"MORZE PIASKÓW",720,272,24,Gold,true);
 if(towerStory.offerRidge){Rectangle r=ridgeTravelButton();panel(r,inside(r)?rgb(65,70,80):rgb(40,47,63));uiFrameBorder(r,1.5f,Gold);center("Przenieś mnie na Grań Zaćmienia.",720,r.y+10,20,Gold);}
 else storyWrappedText(mageTravelDescription(game,towerStory.offerVolcano),380,towerStory.offerMarsh?306:321,680,20,Text);
 if(towerStory.offerMarsh){Rectangle r=marshTravelButton();panel(r,inside(r)?rgb(57,77,63):rgb(35,52,45));uiFrameBorder(r,1.5f,Gold);center("Przenieś mnie na mokradła.",720,r.y+12,20,Gold);}
 else center(TextFormat("Odzyskane części Serca Świtu: %d / 5",game.recoveredDawnFragments()),720,towerStory.offerVolcano?402:443,17,Muted);
 if(towerStory.offerVolcano){Rectangle next=volcanoTravelButton();panel(next,inside(next)?rgb(87,57,48):rgb(56,37,39));uiFrameBorder(next,1.5f,Gold);center("Przenieś mnie do Kaldery Popiołu.",720,next.y+12,20,Gold);}
 if(towerStory.offerDesert){Rectangle travel=desertTravelButton();panel(travel,inside(travel)?rgb(74,61,41):rgb(49,42,34));uiFrameBorder(travel,1.5f,Gold);center("Przenieś mnie na pustynię.",720,travel.y+12,20,Gold);}
 if(game.spellLessonsUnlocked()){Rectangle lesson=mageLessonButton();panel(lesson,inside(lesson)?rgb(46,50,71):rgb(30,35,49));uiFrameBorder(lesson,1.5f,Gold);center("Pomówmy o zaklęciach.",720,lesson.y+12,20,Gold);}
 Rectangle stay=desertStayButton();panel(stay,inside(stay)?Card:Panel);center("Jeszcze zostanę w wieży.",720,stay.y+12,18,Muted);
 center("Wybierz odpowiedź myszą · ESC — menu pauzy",720,652,15,Muted);
}
void drawTowerDialogue(){
    if(towerStory.phase!=TowerPhase::Dialogue)return;
    drawStoryDialogue(towerStory.current(),towerStory.line,towerStory.lineCount(),towerStory.visibleText(),towerStory.textComplete(),true,towerStory.age);
}
void drawTowerActors(const ChamberCast& cast,float casting){
    actor_art::shadowCacheKey=0;
    actor_art::draw(0,cast.hero.x,cast.hero.y,cast.heroSize,cast.pose,0,!game.equipment[1].empty(),!game.equipment[2].empty(),archetype(game.equipment[0].kind),false,BLANK,nullptr,-1,-1,-1,game.ammoCount(),false,&game.equipment);
    actor_art::shadowCacheKey=-1;
    eldrin_art::draw(cast.mage,cast.mageSize,cast.pose.idleTime,casting);
}
#include "dawn_finale.hpp"
#include "end_credits.hpp"
void drawTowerChamber(){
    if(towerStory.credits()){end_credits::draw();return;}
    if(towerStory.finale()){dawn_finale::draw();return;}
    float t=towerStory.time;
    const bool balcony=towerStory.fragments==4&&towerStory.line>=2;
    if(balcony){
        const float zoom=std::max(viewWidth()/float(W),WorldH/float(H));
        DrawTexturePro(ridge_art::panorama,{0,0,float(ridge_art::panorama.width),float(ridge_art::panorama.height)},
                       {720-720*zoom,400-482*zoom,W*zoom,782*zoom},{},0,WHITE);
        rect(-panelOrigin().x,504,viewWidth(),WorldH-504,rgb(34,43,53));
        for(int i=-int(std::ceil(panelOrigin().x/109));i<15+panelOrigin().x/109;i++){
            float x=i*109.f-24;
            rect(x,413,17,93,rgb(69,78,83));rect(x-4,407,25,10,rgb(107,111,105));
        }
        rect(-panelOrigin().x,401,viewWidth(),9,rgb(75,78,82));rect(-panelOrigin().x,400,viewWidth(),2,rgb(164,152,125));
        if(towerStory.line>=3){
            float glow=towerStory.line>3?.65f:.15f+.8f*storyEase(towerStory.age/.9f);
            intro_art::glow(1224,83,20,20,Fade(Gold,.44f*glow));
            line(1216,83,1232,83,Fade(Gold,glow),1.2f);line(1224,78,1224,88,Fade(Gold,glow),1);
        }
    }else{intro_art::observatory(t,false);world_shadows::draw();intro_art::observatoryObjects(t);}
    if(!balcony)
    for(int i=0;i<5;i++){
        float a=-PI*.5f+i*2*PI/5+t*.12f,x=720+std::cos(a)*83,y=337+std::sin(a)*28+std::sin(t*2+i)*5;
        Color c=game.recoveredDawnPart(i)?Gold:rgb(115,114,147,110);line(720,351,x,y,Fade(c,.24f));diamond(x,y,8,18,c);
        if(game.recoveredDawnPart(i)){intro_art::glow(x,y,29,29,Fade(Gold,.18f));diamond(x-2,y-3,3,9,rgb(255,240,188));}
    }
    drawTowerActors(ChamberCast(t),0);
    if(towerStory.phase==TowerPhase::Opening)intro_art::column({510,539},t,1-storyEase(towerStory.age/TowerSequence::OpeningTime));
    rect(-panelOrigin().x,-panelOrigin().y,viewWidth(),55,rgb(5,8,16));rect(-panelOrigin().x,860+panelOrigin().y,viewWidth(),40,rgb(5,8,16));
    const auto caption=dawnReturnCaption(game);
    txt("EMBERFALL",79,79,29,Gold,true);txt(caption.title,80,121,14,Muted);
    if(towerStory.phase==TowerPhase::Opening){center("Wieża Eldrina",720,581,27,Text,true);center(caption.subtitle,720,616,16,Muted);}
    drawTowerDialogue();
    if(towerStory.phase==TowerPhase::Opening||towerStory.phase==TowerPhase::Dialogue){
        Rectangle skip=introSkipButton();panel(skip,inside(skip)?Card:rgb(25,24,38));center("POMIŃ ROZMOWĘ",skip.x+skip.width/2,skip.y+10,14,Muted);
    }
    if(towerStory.fade()>0)shadeScreen(Fade(BLACK,towerStory.fade()));
}
void drawTowerStoryOverlay(){
    if(!towerStory.active())return;
    if(!towerStory.returning){
        shadeScreen(rgb(5,8,16,95));
        if(towerStory.phase==TowerPhase::Choice){drawMageTravelChoice();return;}
        if(towerStory.phase==TowerPhase::TravelOut||towerStory.phase==TowerPhase::TravelIn){
            Vector2 p=screen(game.player);p.x-=panelOrigin().x;p.y-=panelOrigin().y;intro_art::column(p,towerStory.time,towerStory.phase==TowerPhase::TravelOut?storyEase(towerStory.age/.9f):1-storyEase(towerStory.age/1.2f));
            center(towerStory.phase==TowerPhase::TravelOut?"Eldrin otwiera przejście…":towerStory.travelRidge?"Grań Zaćmienia":towerStory.travelMarsh?"Mokradła Cichych Dzwonów":towerStory.travelVolcano?"Kaldera Popiołu":"Morze Piasków",BaseWorldW*.5f,557,26,Gold,true);
            if(towerStory.fade()>0)shadeScreen(Fade(BLACK,towerStory.fade()));return;
        }
        drawTowerDialogue();
        Rectangle skip=introSkipButton();panel(skip,inside(skip)?Card:rgb(25,24,38));center("ZAKOŃCZ",skip.x+skip.width/2,skip.y+10,14,Muted);
    }else{
        if(towerStory.phase==TowerPhase::FadeOut&&towerStory.summitLookTime()>0){
            const auto& sky=ridge_art::panorama;
            const float blend=storyEase(towerStory.age/.62f);
            const float pan=storyEase(towerStory.age/towerStory.summitLookTime());
            const float left=sky.width*(.045f-.045f*pan),width=sky.width*(.78f-.10f*pan);
            const float zoom=std::max(viewWidth()/float(W),WorldH/float(H));
            DrawTexturePro(sky,{left,sky.height*.07f,width,sky.height*.75f},{720-720*zoom,450-450*zoom,W*zoom,H*zoom},{},0,Fade(WHITE,blend));
            const Vector2 tower{(sky.width*.125f-left)*W/width,(.31f-.07f)*H/.75f};
            intro_art::glow(720+(tower.x-720)*zoom,450+(tower.y-450)*zoom,7,9,Fade(Gold,.52f*blend));
        }
        if(towerStory.fade()>0)shadeScreen(Fade(BLACK,towerStory.fade()));
    }
}
