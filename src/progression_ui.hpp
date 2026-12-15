#pragma once

Rectangle statsButton(){return {extraWidth()+1238.f,ProgressionButtonsY,169,29};}
Rectangle statAdjust(int row,bool add){return {add?951.f:878.f,273.f+row*56,add?72.f:68.f,36};}
Rectangle statAddFive(int row){return {1028,273.f+row*56,84,36};}
Rectangle statRow(int row){return {330,266.f+row*56,782,54};}
Rectangle statsConfirm(){return {520,685,400,47};}
Rectangle spellChoice(int index=0){return {210.f+index%3*344.f,152.f+index/3*276.f,332,264};}
Rectangle spellConfirm(int index=0){auto r=spellChoice(index);return {r.x+20,r.y+r.height-55,r.width-40,40};}
Rectangle spellBookClose(){return {548,768,344,42};}

int draftRemaining(){return game.attributePoints-std::accumulate(statDraft.begin(),statDraft.end(),0);}
void openStats(){
    invalidatePausedWorld();
    if(game.skillAllocationPending()){openSkills();return;}
    game.cancelBow();weaponWheelOpen=false;skillsOpen=false;statsOpen=true;spellBookOpen=false;statDraft={};draftForLevel=game.level;dragging={};
}
void syncAdvancement(){
 if(!game.allocationRequired)return;
 if(game.attributePoints>0){if(!statsOpen||draftForLevel!=game.level)openStats();}
 else if(game.skillAllocationPending()){if(!skillsOpen||skillDraftLevel!=game.level)openSkills();}
}
void openSpellBook(bool lessons=false){
    if(game.allocationRequired||game.dead())return;
    invalidatePausedWorld();game.cancelBow();weaponWheelOpen=false;skillsOpen=false;spellBookOpen=true;statsOpen=false;dragging={};spellLessonOpen=lessons&&game.spellLessonsUnlocked()&&game.mageReachable();spellBookNotice.clear();audioSystem.play(Cue::Ui);
}
void openSpellLessons(){
    if(!game.spellLessonsUnlocked()||!game.mageReachable()){game.say(learnSpellMessage(LearnSpellResult::Unavailable));return;}
    towerStory={};openSpellBook(true);
}
bool selectKnownSpell(Spell spell){
    if(!game.chooseSpell(spell)){
        const std::string notice=std::string(spellDefinition(spell).name)+" — najpierw poznaj to zaklęcie u Eldrina.";
        if(spellBookOpen)spellBookNotice=notice;
        else game.say(notice);
        audioSystem.play(Cue::Reject);return false;
    }
    spellBookOpen=spellLessonOpen=false;audioSystem.play(Cue::Ui);return true;
}
// Use the book's fixed order, including gaps for spells the player hasn't learned.
// A digit selects only. It never follows the paid lesson path.
template<class Pressed> bool selectSpellShortcut(Pressed pressed){
    if(spellBookOpen&&spellLessonOpen)return false;
    static_assert(Spells.size()<=9);
    for(int i=0;i<int(Spells.size());i++)
        if(pressed(KEY_ONE+i)||pressed(KEY_KP_1+i))return selectKnownSpell(Spell(i+1));
    return false;
}
bool spellBookAction(int index){
    if(index<0||index>=int(Spells.size()))return false;
    Spell spell=Spell(index+1);
    if(spellLessonOpen&&!game.knowsSpell(spell)){
        auto result=game.learnSpell(spell);spellBookNotice=learnSpellMessage(result);if(result!=LearnSpellResult::Success)audioSystem.play(Cue::Reject);return result==LearnSpellResult::Success;
    }
    return selectKnownSpell(spell);
}
bool castSelectedSpell(){
    if(selfSpell(game.selectedSpell))return game.spell();
    if(game.selectedSpell==Spell::FireRain&&!worldPointerAllowed(mouse))return false;
    return game.spell(advanced_magic_art::aimAt(pickWorld(mouse)));
}
bool adjustStat(int row,bool add,int amount=1){
    if(!game.allocationRequired||row<0||row>=AttributeCount||amount<=0)return false;
    if(add){if(draftRemaining()<amount)return false;statDraft[row]+=amount;}
    else{if(statDraft[row]<amount)return false;statDraft[row]-=amount;}
    audioSystem.play(Cue::Ui);return true;
}
bool confirmStats(){
    bool advancing=game.allocationRequired;
    if(advancing&&!game.distribute(statDraft))return false;
    statsOpen=false;statDraft={};draftForLevel=-1;if(advancing&&game.skillAllocationPending())openSkills();audioSystem.play(Cue::Ui);return true;
}
bool clickProgression(){
    if(skillsOpen)return clickSkills();
    if(statsOpen){
        for(int i=0;i<AttributeCount;i++)if(inside(statAddFive(i))){adjustStat(i,true,5);return true;}
        for(int i=0;i<AttributeCount;i++)for(bool add:{false,true})if(inside(statAdjust(i,add))){adjustStat(i,add);return true;}
        if(inside(statsConfirm()))confirmStats();
        return true;
    }
    if(spellBookOpen){
        if(inside(spellBookClose())){spellBookOpen=spellLessonOpen=false;return true;}
        for(int i=0;i<int(Spells.size());i++)if(inside(spellChoice(i))){
            if(!spellLessonOpen||game.knowsSpell(Spell(i+1))||inside(spellConfirm(i)))spellBookAction(i);
            break;
        }
        return true;
    }
    if(!welcome&&!help&&!paused&&!game.dead()&&inside(skillsButton())){openSkills();return true;}
    if(!welcome&&!help&&!paused&&!game.dead()&&inside(statsButton())){openStats();return true;}
    return false;
}
bool progressionInput(){
    syncAdvancement();
    if(statsOpen){
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))clickProgression();
        if(IsKeyPressed(KEY_ENTER))confirmStats();
        if(!game.allocationRequired&&(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_P)))statsOpen=false;
        return true;
    }
    if(skillsOpen){
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))clickSkills();
        if(IsKeyPressed(KEY_ENTER))confirmSkills();
        if(!game.allocationRequired&&(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_U)))skillsOpen=false;
        return true;
    }
    if(spellBookOpen){
        if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_K)||(IsKeyPressed(KEY_ENTER)&&!spellLessonOpen))
            spellBookOpen=spellLessonOpen=false;
        else if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))clickProgression();
        else if(IsWindowFocused())selectSpellShortcut(IsKeyPressed);
        return true;
    }
    if(!welcome&&!help&&!paused&&!game.dead()){
        if(IsKeyPressed(KEY_U)){openSkills();return true;}
        if(IsKeyPressed(KEY_P)){openStats();return true;}
        if(IsKeyPressed(KEY_K)){openSpellBook();return true;}
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&clickProgression())return true;
    }
    return false;
}
struct AttributeHelp {const char* name;const char* effect;const char* detail;const char* five;};
constexpr AttributeHelp AttributeHints[]={
 {"Siła","+2 obrażenia fizyczne za punkt.","Wzmacnia miecze, topory, sztylety i łuki. Zwiększa też obrażenia Mocnego cięcia i Przeszywającej strzały. Nie wpływa na obrażenia magii.","5 punktów: +10 do ataku fizycznego."},
 {"Moc magiczna","+3 bazowe obrażenia magiczne za punkt.","Wzmacnia czary ofensywne, w tym każdą falę Ognistego deszczu. Nie zmienia kosztów many ani Leczenia, które odnawia 30 HP.","5 punktów: +15 bazowych obrażeń magii."},
 {"Obrona","+1 obrony fizycznej za punkt.","Chroni przed trafieniami fizycznymi. Każdy punkt obrony zmniejsza takie obrażenia o 0,45 HP. Trafienie zadaje co najmniej 2 HP. Nie chroni przed magią.","5 punktów: +5 obrony, do 2,25 HP mniej na cios."},
 {"Obrona magiczna","+1 obrony magicznej za punkt.","Chroni przed atakami magicznymi. Każdy punkt zmniejsza ich obrażenia o 0,45 HP. Trafienie zadaje co najmniej 2 HP. Nie zmniejsza obrażeń fizycznych.","5 punktów: +5 obrony, do 2,25 HP mniej na czar."},
 {"Wytrzymałość","+10 maksymalnego HP za punkt.","Zwiększa maksymalne zdrowie. Po zatwierdzeniu każdy punkt dodaje także 10 do obecnego HP, zachowując wcześniejszy ubytek zdrowia.","5 punktów: +50 maksymalnego i obecnego HP."},
 {"Mana","+5 maksymalnej many za punkt.","Zwiększa zasób many i po zatwierdzeniu dodaje tyle samo do obecnej many. Nie zmienia kosztów zdolności ani regeneracji: 1 punkt many co 5 sekund.","5 punktów: +25 maksymalnej i obecnej many."}
};
static_assert(std::size(AttributeHints)==AttributeCount);
std::vector<std::string> attributeRows(const std::string& text,float width){
 std::istringstream words(text);std::string word,row;std::vector<std::string> rows;
 while(words>>word){std::string next=row.empty()?word:row+" "+word;if(!row.empty()&&textWidth(next,16)>width){rows.push_back(row);row=word;}else row=next;}
 if(!row.empty())rows.push_back(row);return rows;
}
int hoveredAttribute(){for(int i=0;i<AttributeCount;i++)if(inside(statRow(i)))return i;return -1;}
const std::vector<std::string>& attributeDetailRows(int i){
 static std::array<std::vector<std::string>,AttributeCount> rows;static float cachedScale=-1;
 if(cachedScale!=renderScale){for(int index=0;index<AttributeCount;index++)rows[index]=attributeRows(AttributeHints[index].detail,418);cachedScale=renderScale;}
 return rows[i];
}
// Use a decimal comma for fractional armor and keep whole stats compact.
std::string statValueText(float value){
 const int tenths=int(std::lround(value*10));
 auto text=std::to_string(tenths/10);
 if(tenths%10)text+=","+std::to_string(tenths%10);
 return text;
}
float attributeValue(int i,int points){switch(Attribute(i)){
 case Attribute::Strength:return game.displayedAttack(points);case Attribute::MagicPower:return game.magicDamage()+points*3;
 case Attribute::Defense:return game.defense(points);case Attribute::MagicDefense:return game.magicDefense()+points;
 case Attribute::Vitality:return game.maxHp()+points*10;case Attribute::Mana:return game.maxMana()+points*5;default:return 0;}}
float attributePreviewValue(int i){return attributeValue(i,statDraft[i]);}
Rectangle attributeTooltipBounds(int i){
 float width=450,height=139+attributeDetailRows(i).size()*22;
 float x=mouse.x+20,y=mouse.y+20;if(x+width>W-12)x=mouse.x-width-20;if(y+height>H-12)y=mouse.y-height-20;
 return {std::clamp(x,8.f,W-width-12),std::clamp(y,8.f,H-height-12),width,height};
}
void drawAttributeTooltip(){
 if(!statsOpen||welcome||paused||help||audioOpen)return;int i=hoveredAttribute();if(i<0)return;
 const auto& info=AttributeHints[i];Rectangle box=attributeTooltipBounds(i);panel(box,rgb(12,22,25,253));rect(box.x,box.y,3,box.height,Gold);
 txt(info.name,box.x+16,box.y+12,20,Text);txt(info.effect,box.x+16,box.y+42,15,Gold);
 const auto base=statValueText(attributeValue(i,0)),preview=statValueText(attributePreviewValue(i));
 txt(TextFormat("Wartość teraz: %s  →  %s w podglądzie",base.c_str(),preview.c_str()),box.x+16,box.y+68,16,statDraft[i]?Green:Muted);
 float y=box.y+101;for(const auto& row:attributeDetailRows(i)){txt(row,box.x+16,y,16,Text);y+=22;}
 txt(info.five,box.x+16,box.y+box.height-28,15,Green);
}
void drawStatsMenu(){
    shadeScreen(rgb(6,15,18,215));panel({296,101,848,666},Panel);line(324,122,1116,122,Gold);
    center(game.allocationRequired?TextFormat("AWANS — POZIOM %d",game.level):"STATYSTYKI BOHATERA",720,147,30,Text,true);
    center("5 punktów za każdy zdobyty poziom",720,193,17,Muted);
    center(game.allocationRequired?TextFormat("Pozostało: %d / %d punktów",draftRemaining(),game.attributePoints):"Kolejne punkty zdobędziesz po awansie.",720,226,19,Gold);
    for(int i=0;i<AttributeCount;i++){
        float y=266+i*56.f;line(330,y+53,1106,y+53,Line);
        txt(AttributeHints[i].name,336,y+2,20,Text);txt(AttributeHints[i].effect,336,y+28,14,Muted);
        center(std::to_string(game.attributes[i]+statDraft[i]),839,y+13,22,statDraft[i]?Green:Gold);
        for(bool add:{false,true}){
            Rectangle r=statAdjust(i,add);bool enabled=game.allocationRequired&&(add?draftRemaining()>0:statDraft[i]>0);
            if(enabled){panel(r,inside(r)?Card:Panel);center(add?"DODAJ":"COFNIJ",r.x+r.width/2,r.y+10,14,Gold);}
        }
        if(game.allocationRequired&&draftRemaining()>=5){Rectangle r=statAddFive(i);panel(r,inside(r)?Card:Panel);center("DODAJ 5",r.x+r.width/2,r.y+10,14,Gold);}
    }
    center(TextFormat("Atak %d   ·   Magia %d   ·   HP %d   ·   Mana %d",game.displayedAttack(statDraft[0]),
        game.magicDamage()+statDraft[1]*3,game.maxHp()+statDraft[4]*10,game.maxMana()+statDraft[5]*5),720,630,17,Text);
    Rectangle button=statsConfirm();bool ready=!game.allocationRequired||draftRemaining()==0;
    panel(button,ready&&inside(button)?rgb(53,73,57):Card);
    center(game.allocationRequired?"DALEJ — WYBÓR UMIEJĘTNOŚCI":"WRÓĆ DO GRY",720,699,18,ready?Gold:Muted);
    if(game.allocationRequired)center("Świat jest zatrzymany. Rozdaj wszystkie punkty i zatwierdź.",720,742,14,Muted);
}
void drawSpellBook(){
    shadeScreen(rgb(6,15,18,215));panel({190,54,1060,778},Panel);
    center(spellLessonOpen?"ELDRIN — NAUKA ZAKLĘĆ":"KSIĘGA CZARÓW",720,75,28,Text,true);
    center(spellLessonOpen?TextFormat("Złoto na lekcje   %lld",static_cast<long long>(game.goldBalance())):
           TextFormat("Mana   %d / %d     ·     1–6 wybór czaru     ·     C rzucenie czaru",int(game.mana),game.maxMana()),720,114,16,spellLessonOpen?Gold:Muted);
    for(int i=0;i<int(Spells.size());i++){
        const Spell spell=Spell(i+1);
        const auto& def=Spells[i];
        const bool known=game.knowsSpell(spell),selected=known&&game.selectedSpell==spell;
        const Rectangle card=spellChoice(i),button=spellConfirm(i);
        const float x=card.x+card.width/2,y=card.y;
        const Color accent=spell_art::tint(spell);
        panel(card,inside(card)||selected?Card:Panel);
        DrawRectangleLinesEx(card,selected?2:1,selected?Green:Line);
        if(!spellLessonOpen){
            const Rectangle key{card.x+14,y+14,28,26};
            rect(key.x,key.y,key.width,key.height,Ink);
            DrawRectangleLinesEx(key,1,selected?Green:Line);
            center(TextFormat("%d",i+1),key.x+14,key.y+5,15,selected?Green:known?Gold:Muted);
        }
        spell_art::icon(spell,x,y+44,1.26f,known||spellLessonOpen?1:.5f);
        center(def.name,x,y+85,21,known||spellLessonOpen?Text:Muted,true);
        if(selfSpell(spell)){
            center(spell==Spell::StoneSkin?"+20% pancerza":"+20% obrażeń fizycznych",x,y+117,17,accent);
            center(TextFormat("Na siebie  ·  Czas działania %.0f s",EnchantmentDuration),x,y+142,14,Muted);
        }else if(spell==Spell::FireRain){
            center(TextFormat("%d obrażeń w %d falach",game.spellDamage(spell),RainWaves),x,y+117,17,accent);
            center(TextFormat("Pod kursorem  ·  Promień %s  ·  Zasięg %.0f",statValueText(def.radius).c_str(),def.range),x,y+142,14,Muted);
        }else{
            center(TextFormat("%d obrażeń",game.spellDamage(spell)),x,y+117,17,accent);
            center(TextFormat("Pocisk  ·  Zasięg %.0f",def.range),x,y+142,14,Muted);
        }
        center(TextFormat("Mana %d     ·     Odnowienie %s s",int(def.mana),statValueText(def.cooldown).c_str()),x,y+173,15,Blue);
        bool enabled=known||(spellLessonOpen&&game.spellLessonStatus(spell)==LearnSpellResult::Success);
        panel(button,enabled&&inside(button)?Card:Ink);DrawRectangleLinesEx(button,1,enabled?Gold:Line);
        const char* action=known?(selected?"WYBRANO":"WYBIERZ"):(spellLessonOpen?"NAUCZ SIĘ":"U ELDRINA");
        if(!known)action=TextFormat("%s  —  %d ZŁ",action,def.price);
        else if(game.spellRemaining(spell)>0)action=TextFormat("%s  ·  GOTOWE ZA %d s",action,int(std::ceil(game.spellRemaining(spell))));
        center(action,x,button.y+11,15,selected?Green:enabled?Gold:Muted);
    }
    const char* tip=spellLessonOpen?"Wybierz lekcję. Eldrin od razu wpisze zaklęcie do twojej księgi.":
        game.learnedSpells==AllSpells?"Każde z trzech zaawansowanych zaklęć odnawia się osobno.":
        "Po pokonaniu Kamiennego Strażnika odwiedź Eldrina w wieży.";
    center(spellBookNotice.empty()?tip:spellBookNotice.c_str(),720,721,15,Gold);
    Rectangle close=spellBookClose();panel(close,inside(close)?Card:Ink);center("WRÓĆ · ESC / K",720,close.y+12,15,Muted);
}
void drawProgression(){syncAdvancement();if(statsOpen)drawStatsMenu();else if(skillsOpen)drawSkillsMenu();else if(spellBookOpen)drawSpellBook();}
