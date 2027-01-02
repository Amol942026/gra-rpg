#pragma once
#include "intro_art.hpp"

Rectangle introSkipButton(){return {1190,77,170,34};}
Rectangle introDialogueBox(){return {112,626,1216,222};}
Rectangle introNextButton(){Rectangle box=introDialogueBox();return {box.x+box.width-34-162,794,162,40};}
void startIntro(){
    quickPickerSlot=-1;developerActive=developerMenuOpen=false;developerError.clear();
    towerPanelOpen=false;towerPanelObject=-1;towerPage=0;game.cancelBow();intro.begin(game.heroName);towerStory={};welcome=help=paused=audioOpen=statsOpen=skillsOpen=spellBookOpen=weaponWheelOpen=false;
    dragging={};audioDragging=-1;nearbyPage=0;hovered={};
}
void applyIntroArrival(){
    if(!intro.takeArrival())return;
    game.player=ForestArrival;game.travelRemainder={};game.animation=AnimationState{};game.cancelBow();dragging={};mouse={0,0};
    game.sound(Cue::TeleportArrival,game.player);
    game.message.clear();game.messageTime=0;
    startupLog.write("Prologue complete: hero teleported to the forest");
}
void introAction(bool advance,bool skip,float dt,bool focused=true){
    if(!intro.active()||!focused)return;
    if(skip)intro.skip();else if(advance)intro.advance();
    const auto previous=intro.phase;
    intro.update(dt);
    if(previous!=IntroPhase::Departing&&intro.phase==IntroPhase::Departing)
        game.sound(Cue::TeleportCast,game.player);
    applyIntroArrival();
}
void introInput(float dt){
    bool advance=IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE)||IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool skip=IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&inside(introSkipButton());
    introAction(advance,skip,dt,IsWindowFocused());
}
void drawStoryPortal(float x,float y,float size,float time,float energy){
    Color violet=rgb(172,126,246);float wave=std::sin(time*3)*.5f+.5f;
    ellipse(x,y,90*size,31*size,Fade(violet,.10f*energy));
    for(int ring=0;ring<3;ring++)ellipseOutline(x,y,(58+ring*12+wave*3)*size,(20+ring*4)*size,Fade(violet,energy*(.75f-ring*.18f)));
    for(int i=0;i<12;i++){
        float a=i*PI/6+time*.35f;float px=x+std::cos(a)*72*size,py=y+std::sin(a)*25*size;
        diamond(px,py,3*size,6*size,Fade(i%3?Gold:Text,energy*.9f));
    }
    for(int i=0;i<25;i++){
        float rise=std::fmod(time*(.18f+(i%4)*.02f)+i*.043f,1.f);
        float px=x+std::sin(i*2.7f+time*.5f)*(28+energy*35)*size;
        float py=y-rise*(110+energy*135)*size;
        DrawCircleV({px,py},(1.5f+i%3)*size,Fade(violet,energy*(1-rise)*.7f));
    }
}
void drawStoryMage(float x,float y,float size,float time,float casting){
    const auto paint=[&]{intro_art::mage(x,y,size,time,casting);};
    if(!actor_art::drawWithEdgeCoverage(BLANK,{x-68*size,y-156*size},{x+43*size,y+10*size},paint))paint();
}
std::vector<std::string> storyRows(const std::string& text,float width,float size){
    std::istringstream words(text);std::string word,row;std::vector<std::string> rows;
    while(words>>word){
        std::string next=row.empty()?word:row+" "+word;
        if(!row.empty()&&textWidth(next,size)>width){rows.push_back(row);row=word;}else row=next;
    }
    if(!row.empty())rows.push_back(row);return rows;
}
void storyWrappedText(const std::string& text,float x,float y,float width,float size,Color color){
    for(const std::string& row:storyRows(text,width,size)){txt(row,x,y,size,color);y+=size*1.5f;}
}
Rectangle storyPortraitFrame(){const auto box=introDialogueBox();return {box.x+21,box.y+21,180,180};}
constexpr float StoryTextLeft=345.f,StoryTextWidth=947.f;

void drawStoryDialogue(const StoryLine& current,const std::string& text,bool complete,bool controls,float age){
    Rectangle box=introDialogueBox();panel(box,rgb(15,20,31,248));uiFrameBorder(box,1.5f,rgb(104,88,121));
    Color speaker=current.mage?rgb(191,148,243):Gold;
    rect(box.x,box.y,4,box.height,speaker);
    dialogue_portraits::draw(current.mage?dialogue_portraits::Speaker::Eldrin:dialogue_portraits::Speaker::Wanderer,
                             storyPortraitFrame(),speaker,dialogue_portraits::pose(current.text,age,complete||!controls));
    line(329,649,329,824,Fade(speaker,.29f));
    txt(current.mage?"ELDRIN":game.heroName,StoryTextLeft,647,23,speaker,true);
    txt(current.mage?"Strażnik Pieczęci Popiołu":"Strażnik żaru",StoryTextLeft,678,15,Muted);
    line(StoryTextLeft,706,1294,706,Fade(speaker,.23f));
    // Break the complete line first so a word never jumps rows as it appears.
    size_t consumed=0;float y=718;
    for(const auto& row:storyRows(current.text,StoryTextWidth,21)){
        if(consumed>=text.size())break;
        const auto count=std::min(text.size()-consumed,row.size());
        txt(row.substr(0,count),StoryTextLeft,y,21,Text);
        consumed+=row.size()+1;y+=27.f;
    }
    if(controls){
        txt("ENTER / SPACJA / LPM — dalej",StoryTextLeft,811,14,Muted);
        Rectangle next=introNextButton();DrawRectangleRounded(next,.22f,12,inside(next)?rgb(72,53,91):rgb(37,32,51));
        DrawRectangleRoundedLinesEx(next,.22f,12,1,Fade(speaker,.3f));
        center(complete?"DALEJ":"POKAŻ TEKST",next.x+next.width/2,next.y+10,14,speaker);
    }
}
void drawIntroDialogue(){
    if(intro.phase!=IntroPhase::Dialogue&&intro.phase!=IntroPhase::Charging)return;
    const bool charging=intro.phase==IntroPhase::Charging;
    drawStoryDialogue(intro.current(),charging?intro.current().text:intro.visibleText(),
                      charging||intro.textComplete(),!charging,intro.age);
}
void drawPrologueRoom(float t){
    const auto sky=eldrin_art::chamber;
    if(!sky.id){intro_art::observatory(t,false);return;}
    const float h=1440.f*sky.height/sky.width;
    const auto off=panelOrigin();
    rect(-off.x,-off.y,viewWidth(),900+2*off.y,rgb(10,12,23));
    DrawTexturePro(sky,{0,0,float(sky.width),float(sky.height)},{0,17,1440,h},{},0,WHITE);
    // Keep the architecture and the horizon fixed even on very wide displays.
    for(int side:{0,1})
        DrawRectangleGradientH(side?1272:0,17,168,int(h),side?BLANK:rgb(10,12,23,255),side?rgb(10,12,23,255):BLANK);
    DrawRectangleGradientV(0,17,1440,126,rgb(9,12,24,202),BLANK);
    DrawRectangleGradientV(0,520,1440,125,BLANK,rgb(10,12,23));
    DrawRectangleGradientH(0,55,395,102,rgb(8,10,20,208),BLANK);
    for(float x:{40.f,89.f,1349.f,1382.f}){
        float pulse=.14f+.034f*std::sin(t*6+x)+.021f*std::sin(t*9.3f+x);
        intro_art::glow(x,294,94,105,Fade(rgb(250,148,60),pulse));
        intro_art::glow(x,490,80,40,Fade(Gold,pulse*.55f));
    }
    for(int i=0;i<48;i++){
        float f=std::fmod(t*(.052f+i%5*.006f)+i*.237f,1.f);
        float x=210+(i*137)%1030+13*std::sin(t*.53f+i);
        intro_art::star(x,491-365*f,.85f+.36f*(i%3),Fade(rgb(255,215,146),.54f*std::sin(PI*f)));
    }
    // Cracks in the seal, seen above the distant ridge.
    for(int i=0;i<3;i++){
        const V a{515.f+196*i,127.f+46*(i%2)};
        float pulse=.64f+.2f*std::sin(t*2.7f+i*3)+.09f*std::sin(t*7.7f+i);
        const auto fissure=[&](V from,int count,float dx,float dy,int n){
            for(int j=0;j<count;j++){
                float s=std::sin((j+1)*1.72f+i*6.6f+n);
                V to=from+V{dx+8*s,dy+2*std::cos(j*3.4f)};
                float k=(1-float(j)/count)*pulse;
                for(int l=3;l>=0;l--)line(from.x,from.y,to.x,to.y,
                    Fade(l?rgb(248,34,32):rgb(255,192,151),k*(l?.225f:1.f)),(l?l*3.8f:1.75f)*k+.4f);
                from=to;
            }
        };
        fissure(a,7,1,8,1);fissure(a,5,-4,-7,4);fissure(a,4,7,-4,2);
    }
}
void drawStageSpeech(Vector2 hero,const ChamberCast& cast,float t){
    if(intro.phase!=IntroPhase::Dialogue||intro.textComplete())return;
    const auto& cue=intro.current();
    const auto words=dialogue_portraits::pose(cue.text,intro.age,false);
    if(words.x<.025f)return;
    const bool mage=cue.mage;
    Vector2 at=hero;
    if(mage){
        if(!eldrin_art::paint.id)return;
        const auto& rig=tower_idle_data::Eldrin;
        const Vector2 pin=tower_idle::pose(rig,t).points[4*rig.cols+6];
        at=eldrin_art::contactPoint(cast.mage,cast.mageSize,{pin.x-9.f,pin.y+6.6f});
    }
    if(!mage){
        // Right-facing profile. Keep the corner fixed inside the cheek.
        // Articulation happens at the front edge, just below the nose.
        const float u=std::clamp(words.x,0.f,1.f)*.5f;
        const float gap=3.52f*sun_wind::at(sun_wind::lipDrop,u);
        const float reach=sun_wind::at(sun_wind::lipReach,u);
        const float x=at.x,y=at.y;
        const Vector2 corner{x-2.65f-.35f*words.y,y+.30f};
        const Vector2 upper{x+1.93f+(.2f+.64f*words.z)*reach,y-.19f};
        const Vector2 lower{upper.x-.14f-.60f*reach,y+.26f+gap};
        const auto profile=[&]{
            intro_art::shape({x,y+gap*.38f},{
              {corner,{x-.90f,y+.35f},{x+.64f,y-.47f},upper},
              {upper,{upper.x-.28f,y+.1f},{lower.x-.32f,lower.y-.23f},lower},
              {lower,{x+.14f,y+.40f+gap*.97f},{x-1.42f,y+.46f},corner}},rgb(69,32,25));
            intro_art::stroke(corner,{x-1,y+.63f},{x+.32f,lower.y+.65f},lower,.9f,rgb(172,100,72));
            intro_art::stroke({x-.39f,y-.47f},{x+.45f,y-.77f},{upper.x-.7f,y-.66f},upper,.75f,rgb(190,123,88));
            if(words.w>.1f&&gap>1)line(upper.x-1.65f,y+.29f,upper.x-.36f,y+.16f,Fade(rgb(241,201,156),words.w*.64f),.61f);
        };
        if(!actor_art::drawWithEdgeCoverage(BLANK,{x-6,y-3},{x+6,y+6},profile))profile();
        return;
    }
    const float open=sun_wind::at(sun_wind::jaw,std::clamp(words.x,0.f,1.f)*5/12);
    const float width=2.85f*(1+.18f*words.y-.18f*words.z);
    const float drop=3.9f*open;
    const float x=at.x,y=at.y;
    const auto lips=[&]{
        const Vector2 left{x-width,y},right{x+width,y+.3f};
        intro_art::shape({x,y+drop*.44f},{{left,{x-width*.62f,y-.8f},{x+width*.73f,y-1},right},
           {right,{x+width*.65f,y+drop*1.21f},{x-width*.68f,y+drop*1.3f},left}},rgb(60,27,24));
        intro_art::stroke(left,{x-width*.72f,y+drop*1.4f},{x+width*.5f,y+drop*1.26f},right,.92f,rgb(188,129,99));
        if(words.w>.1f)line(x-width*.61f,y+.05f,x+width*.55f,y+.15f,Fade(rgb(243,212,176),words.w*.83f),.76f);
    };
    if(!actor_art::drawWithEdgeCoverage(BLANK,{x-7,y-3},{x+7,y+7},lips))lips();
}
void drawIntroChamber(){
    float t=intro.time,charge=intro.phase==IntroPhase::Charging?storyEase(intro.age/IntroSequence::ChargeTime):intro.phase==IntroPhase::Departing?1:0;
    const ChamberCast cast(t);
    drawPrologueRoom(t);world_shadows::draw();
    if(!eldrin_art::chamber.id)intro_art::observatoryObjects(t);
    for(int i=0;i<5;i++){
        float a=-PI*.5f+i*2*PI/5+t*.12f,x=720+std::cos(a)*83,y=337+std::sin(a)*28+std::sin(t*2+i)*5;
        line(720,351,x,y,Fade(Gold,.18f));ellipse(x,y+12,15,5,Fade(rgb(169,126,216),.12f));
        intro_art::glow(x,y,33,38,Fade(Gold,.19f+.07f*std::sin(t*2+i)));
        icon(item(Kind::DawnShard),x,y,.85f,1,false);
        intro_art::star(x-3,y-9,1.8f,Fade(Text,.55f+.4f*std::sin(t*2+i)));
    }
    drawStoryPortal(510,539,1.2f,t,.25f+charge*.75f);
    const auto& pose=cast.pose;Vector2 mouth{};actor_art::storyLipAnchor=&mouth;
    actor_art::shadowCacheKey=0;
    actor_art::draw(0,510,532-charge*24,2.5f,pose,0,!game.equipment[1].empty(),!game.equipment[2].empty(),archetype(game.equipment[0].kind),false,BLANK,nullptr,-1,-1,-1,game.ammoCount(),false,&game.equipment);
    actor_art::shadowCacheKey=-1;
    actor_art::storyLipAnchor=nullptr;
    eldrin_art::drawContact(cast.mage,cast.mageSize);
    eldrin_art::draw(cast.mage,cast.mageSize,t,charge);
    drawStageSpeech(mouth,cast,t);
    if(charge>0){
        for(int i=0;i<5;i++)ellipse(510,460-charge*50,58+i*13,90+i*16,Fade(rgb(168,116,242),charge*.025f));
        intro_art::stroke(eldrin_art::contactPoint(cast.mage,cast.mageSize,{57,42}),{741,349},{609,379},{510,482-charge*24},
                          2+charge*3,Fade(rgb(191,153,250),charge*.45f));
    }
    rect(-panelOrigin().x,-panelOrigin().y,viewWidth(),55,rgb(5,8,16));rect(-panelOrigin().x,860+panelOrigin().y,viewWidth(),40,rgb(5,8,16));
    txt("EMBERFALL",79,79,29,Gold,true);txt("PROLOG  /  PIECZĘĆ POPIOŁU",80,121,14,Muted);
    if(intro.phase==IntroPhase::Opening){center("Obserwatorium Eldrina",720,581,22,Text,true);center("Nad Doliną Świtu pęka niebo.",720,616,16,Muted);}
    drawIntroDialogue();
    if(intro.phase==IntroPhase::Opening||intro.phase==IntroPhase::Dialogue){
        Rectangle skip=introSkipButton();panel(skip,inside(skip)?Card:rgb(25,24,38));center("POMIŃ PROLOG",skip.x+skip.width/2,skip.y+10,14,Muted);
    }
    if(intro.fade()>0)shadeScreen(Fade(intro.phase==IntroPhase::Opening?rgb(5,8,16):rgb(226,214,249),intro.fade()));
}
void drawIntroArrival(){
    Vector2 p=screen(game.player);p.x-=panelOrigin().x;p.y-=panelOrigin().y;float energy=1-storyEase(intro.age/IntroSequence::ArrivalTime);
    shadeScreen(Fade(rgb(219,233,255),intro.fade()));
    intro_art::column({p.x,p.y+4},intro.time,energy);
    rect(-panelOrigin().x,-panelOrigin().y,viewWidth(),55,rgb(5,8,16));rect(-panelOrigin().x,860+panelOrigin().y,viewWidth(),40,rgb(5,8,16));
    center("WIELKA KNIEJA",W*.5f,88,29,Gold,true);center("Pierwszy krok ku Sercu Świtu",W*.5f,127,17,Muted);
}
