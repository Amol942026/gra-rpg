#pragma once

struct Inspection {
    HoverKind source=HoverKind::None;
    std::string name,kind,detail,secondary;
    Color nameColor=Text;
    float hp=0,maxHp=0;
    int armor=0,ward=0;
    std::string kindLine()const{return source==HoverKind::Corpse?kind:"Rodzaj: "+kind;}
};
std::string towerInteractionHint(WorldHover hit){
    if(const auto* keys=towerActionKeys(hit))return std::string("Użyj ")+keys+".";
    return game.towerUseAllowed()?"Podejdź bliżej.":"";
}
// Attack in the card is the basic, unblocked hit against zero armour.
// Do not use rounded text for combat. The difficulty multiplier applies
// once, after mitigation, and the same attack can be fractional here.
std::string enemyAttackText(const Enemy& enemy){
    const int tenths=int(std::lround(10.f*difficultyRules(game.difficulty).damage(float(enemy.damage()))));
    std::string value=std::to_string(tenths/10);
    if(tenths%10)value+=","+std::to_string(tenths%10);
    return value;
}
std::string enemyTactic(const Enemy& enemy){
    if(enemy.highOwl())return "Wysoko w locie · użyj łuku.";
    if(enemy.type==CopperOwl){
        if(enemy.owlFlight==ridge::Flight::Gust)return "Podmuch odpycha · użyj łuku lub czaru.";
        if(enemy.owlFlight==ridge::Flight::Exposed)return "Oślepiona światłem · osłabiona obrona.";
        if(enemy.owlFlight==ridge::Flight::Dive)return "Pikuje · zejdź z linii uderzenia.";
        return "Szpony, tornado i odpychający podmuch.";
    }
    if(enemy.type==BellKeeper&&!enemy.abilityBusy())return "Głos zatopionego dzwonu i więzy topieli";
    if(enemy.activeAbility()!=EnemyAbility::None){
        const auto& skill=enemy.abilityProfile();
        return std::string(skill.name)+(enemy.abilityBusy()&&enemy.abilityAge<skill.windup?" · przygotowanie":"");
    }
    if(chargingSpecies(enemy.type))return enemy.type==FrostLynx?"Skok na ofiarę · uskocz w bok.":"Szarża · uskocz w bok.";
    if(enemy.type==StoneGuardianType)return "Cios pięścią i rzut głazem";
    if(enemy.type==DesertBossType)return "Piaskowe więzienie";
    if(enemy.type==VolcanoBossType)return "Erupcja i szczeliny w ziemi";
    if(enemy.type==FireImpType)return "Kula ognia";
    return game.usesCinders(enemy)||enemyInfo(enemy.type).attackReach>3?"Atak z dystansu":"Walka w zwarciu";
}
Inspection inspectWorld(WorldHover hit) {
    Inspection info;
    if(hit.kind==HoverKind::Enemy){
        const auto* enemy=game.findEnemy(hit.index);
        if(!enemy||game.inTower())return info;
        const auto& stats=enemyInfo(enemy->type);
        info.source=hit.kind;info.name=stats.name;info.kind=stats.kind;
        info.nameColor=enemyBoss(enemy->type)?Gold:Text;
        info.hp=enemy->hp;info.maxHp=enemy->maxHp;
        info.armor=game.enemyDefense(*enemy,DamageType::Physical);
        info.ward=game.enemyDefense(*enemy,DamageType::Magic);
        info.detail=std::string(enemy->attackType()==DamageType::Magic?"Atak magiczny  ":"Atak fizyczny  ")+enemyAttackText(*enemy);
        info.detail+="   ·   "+std::to_string(stats.experience)+" PD";
        info.secondary=enemyTactic(*enemy);
    }else if(hit.kind==HoverKind::Shrine&&game.shrine(hit.index)){
        const auto& desc=Game::ShrineTypes[hit.index];
        const bool spent=game.shrine(hit.index)->spent;
        info.source=hit.kind;info.name=desc.name;info.nameColor=spent?Muted:shrine_art::accent(hit.index);
        info.kind=std::string(desc.gift)+" · jedno użycie";
        info.detail=spent?"Moc tej kapliczki już wygasła.":desc.effect;
        info.secondary=shrineOrFountainHint(hit).detail;
    }else if(hit.kind==HoverKind::Fountain&&game.hasFountains()&&hit.index>=0&&hit.index<FountainCount){
        info.source=hit.kind;info.name=game.fountainLabel(hit.index);info.nameColor=hit.index==0?Blue:rgb(238,123,123);info.kind=game.inMarsh()?"Jednorazowe źródło Mokradeł":game.inVolcano()?"Jednorazowa kapliczka kaldery":"Jednorazowa kapliczka pustyni";
        info.detail=game.fountainSpent(hit.index)?"Wyczerpane źródło · sucha misa.":hit.index==0?"Odnawia całą manę. Jedno użycie.":"Odnawia całe zdrowie. Jedno użycie.";
        info.secondary=shrineOrFountainHint(hit).detail;
    }else if(hit.kind==HoverKind::TowerStair&&game.inTower()){
        info.source=hit.kind;info.name=hit.index==1?"Schody w górę":"Schody w dół";info.kind="Przejście między piętrami";
        info.detail=std::string("Cel: ")+TowerFloors[std::clamp(game.towerFloor+hit.index,0,TowerFloorCount-1)].name;
        info.secondary=towerInteractionHint(hit);
    }else if(hit.kind==HoverKind::TowerObject&&game.inTower()&&hit.index>=0&&hit.index<int(game.furnishings().size())){
        int type=game.furnishings()[hit.index].type;info.source=hit.kind;info.name=towerObjectName(type);info.kind=type==MerchantObjectType?"Handlarz / przyjazny NPC":TowerFloors[game.towerFloor].name;
        switch(type){
        case CharmerObjectType:
         info.kind="Zaklinacz kobr / przyjazny NPC";
         info.detail=game.cobraQuest==CobraQuest::Delivered?"Niedługo ruszy z karawaną.":"Szuka pięciu łusek kobry piaskowej.";break;
        case MerchantObjectType:info.detail="Kupuje i sprzedaje sprzęt oraz materiały.";break;
        case 4:info.detail="Odnawia całe zdrowie i manę.";break;
        case 5:case 6:info.detail="Kroniki krainy i jej strażników.";break;
        case 7:info.detail="Warzenie mikstur z materiałów.";break;
        case 9:info.detail="Dotknij, aby zmienić blask runy.";break;
        case 10:info.detail="Pozwala oglądać gwiazdozbiory.";break;
        case 12:info.detail="Odzyskane części: "+std::to_string(game.recoveredDawnFragments())+" / 5";break;
        default:info.detail="Wyposażenie wieży Eldrina.";
        }
        info.secondary=towerInteractive(type)?towerInteractionHint(hit):"Blokuje ruch. Element wystroju.";
    }else if(hit.kind==HoverKind::Mage&&game.inTower()&&game.towerFloor==0){
        info.source=hit.kind;info.name="Eldrin";info.kind="Mag / przyjazny NPC";
        info.detail="Strażnik Pieczęci Popiołu.";
        info.secondary=game.mageReachable()?"E / PPM: porozmawiaj.":"Podejdź bliżej, aby porozmawiać.";
    }else if(hit.kind==HoverKind::Corpse){
        const Enemy* e=game.findCorpse(hit.index);if(!e)return info;
        info.source=hit.kind;info.name=e->type==CopperOwl?"Miedziana Sowa":std::string("Ciało: ")+enemyInfo(e->type).name;info.kind=e->type==CopperOwl?"Uwolniona strażniczka":"Pokonany przeciwnik";
        if(e->type==CopperOwl&&e->dying())info.detail="Zaczekaj, aż Sowa osiądzie.";
        else if(!Game::lootCount(e->loot))info.detail=e->type==CopperOwl?"Sowa czuwa nad doliną.":"Ciało jest puste.";
        else if(!game.canUseFieldObject())info.detail=fieldWaitHint();
        else if(!game.corpseReachable(*e))info.detail="Podejdź bliżej (maks. 2,5 pola).";
        else if(game.openedCorpse==e->id)info.detail="Wybierz przedmiot lub „Weź wszystko”.";
        else info.detail="Kliknij PPM, aby zobaczyć łup.";
    }else if(hit.kind==HoverKind::Chest){
        const auto* c=game.findChest(hit.index);if(!c)return info;
        info.source=hit.kind;info.name="Skrzynia skarbów";info.kind="Pojemnik z wyposażeniem";
        const int count=Game::lootCount(c->loot);
        info.detail=!c->opened?"W środku znajdziesz też sprzęt z tej krainy.":
            count?"Pozostało w skrzyni: "+std::to_string(count):"Skrzynia jest pusta.";
        if(!c->opened||count){
            if(!game.canUseFieldObject())info.secondary=fieldWaitHint();
            else if(!game.chestReachable(c->id))info.secondary="Podejdź bliżej (maks. 2,5 pola).";
            else if(game.openedChest==c->id)info.secondary="Wybierz przedmiot lub „Weź wszystko”.";
            else info.secondary="E / LPM / PPM, aby otworzyć skrzynię.";
        }
    }else if(hit.kind==HoverKind::Prop&&hit.index>=0&&hit.index<int(game.props.size())){
        const auto& prop=propInfo(game.props[hit.index].type);
        info.source=hit.kind;info.name=prop.name;info.kind=prop.kind;
        info.detail=game.props[hit.index].type==13?"Powrót do wieży Eldrina.":"Przeszkoda terenowa.";
        if(game.props[hit.index].type==RidgeMirror){
            info.detail="Korba obraca miedziane zwierciadło.";
            const auto mirror=game.ridgeMirrorAt(game.props[hit.index].pos,.01f);
            if(mirror>=0&&game.canUseFieldObject()){
                if(game.thawingBarrier(mirror)<0&&game.reachableRidgeMirror()!=mirror)info.secondary="Podejdź bliżej.";
                else info.secondary=ridgeMirrorPrompt(game,mirror);
            }
        }else if(game.props[hit.index].type==13){
            if(game.location==WorldLocation::Forest){
                info.name="Próg Eldrina";info.detail="Nieaktywny portal przybycia.";info.secondary="Nie prowadzi z powrotem do wieży.";
            }else if(game.canUseFieldObject())info.secondary=game.portalReachable(game.props[hit.index].pos)?"Użyj E / LPM / PPM.":"Podejdź bliżej.";
        }else info.secondary="Blokuje ruch i przeturlanie.";
    }else if(hit.kind==HoverKind::Forage){
        const Item* value=game.get({Place::Forage,hit.index});if(!value||value->empty())return info;
        info.source=hit.kind;info.name=itemName(*value);info.nameColor=rarity(*value);info.kind="Grzyb jadalny";info.detail="Pospolity · +10 HP.";
        info.secondary=game.reachable({Place::Forage,hit.index})?"Przenieś do plecaka. Tam użyj PPM.":"Podejdź bliżej, aby zebrać.";
    }else if(hit.kind==HoverKind::Ground){
        const Item* value=game.get({Place::Ground,hit.index});if(!value||value->empty())return info;
        info.source=hit.kind;info.name=itemName(*value);info.nameColor=rarity(*value);
        info.kind=isAmmo(value->kind)?"Amunicja":value->kind==Kind::DawnHeart?"Kompletny artefakt":value->kind==Kind::DawnShard?"Odłamek Serca Świtu":value->kind==Kind::Mushroom?"Grzyb jadalny":gearSlot(value->kind)>=0?"Wyposażenie":isTrophy(value->kind)?"Trofeum na sprzedaż":material(value->kind)?"Materiał":value->kind==Kind::Health||value->kind==Kind::Mana?"Mikstura":"Skarb";
        info.detail=std::string(rarityName(itemRarity(*value)))+"  ·  Ilość: "+std::to_string(value->count);
        if(isAmmo(value->kind)&&ammoType(value->kind).bonus)
            info.detail+=" · Atak +"+std::to_string(ammoType(value->kind).bonus);
        if(isGrimoire(value->kind))info.detail=bookBonus(value->kind)+" · bez bloku PPM";
        if(shieldCapacity(value->kind))info.detail=std::string(rarityName(itemRarity(*value)))+" · "+shieldCondition(*value);
        if(isTrophy(value->kind))info.detail="Miron zapłaci "+std::to_string(itemStackValue(*value))+" złota za "+std::to_string(value->count)+" szt.";
        info.secondary=game.reachable({Place::Ground,hit.index})?"Przeciągnij łup do plecaka.":"Podejdź bliżej, aby podnieść.";
    }
    return info;
}
WorldHover inspectionTarget(){
    const auto entry=nearbyUnderPointer();
    if(entry.target.kind!=HoverKind::None)return entry.target;
    if(entry.slot.place==Place::Ground||entry.slot.place==Place::Forage)
        return {false,{},entry.slot.place==Place::Ground?HoverKind::Ground:HoverKind::Forage,entry.slot.index};
    return hovered;
}
constexpr float InspectionWidth=294.f;
float inspectionTitleSize(const std::string& text){
    float size=22;
    while(size>15&&textWidth(text,size)>InspectionWidth)--size;
    return size;
}
void inspectionLines(const std::string& text,float x,float y,Color color){
    if(text.empty())return;
    if(textWidth(text,15)>InspectionWidth){
        size_t split=text.rfind(' ');
        while(split!=std::string::npos&&split>0&&textWidth(text.substr(0,split),15)>InspectionWidth)
            split=text.rfind(' ',split-1);
        if(split!=std::string::npos){
            txt(text.substr(0,split),x,y,15,color);
            txt(text.substr(split+1),x,y+18,15,color);
            return;
        }
    }
    txt(text,x,y,15,color);
}
void drawInspectionHud() {
    const auto info=inspectWorld(inspectionTarget());
    const float sx=extraWidth(),dy=extraHeight()*.5f,x=sx+1094,y=dy+717;
    panel({sx+1078,705,326,169.f+extraHeight()},rgb(16,26,28));
    if(info.source==HoverKind::None){
        txt("Najedź na przeciwnika lub obiekt.",x,dy+750,16,Text);
        txt("Tutaj zobaczysz informacje o nim.",x,dy+777,15,Muted);
        return;
    }
    txt(info.name,x,y,inspectionTitleSize(info.name),info.nameColor);
    txt(info.kindLine(),x,y+26,15,Muted);
    if(info.source==HoverKind::Enemy){
        const std::string hp=TextFormat("%d / %d",int(std::ceil(info.hp)),int(info.maxHp));
        const float right=x+InspectionWidth-textWidth(hp,15);
        txt("ŻYCIE",x,y+49,15,Muted);
        bar(x+57,y+52,right-x-68,9,info.hp,info.maxHp,rgb(175,86,75));
        txt(hp,right,y+49,15,Text);
        txt(info.detail,x,y+71,15,Gold);
        txt(TextFormat("Pancerz  %d   ·   Obrona magiczna  %d",info.armor,info.ward),x,y+93,15,Text);
        inspectionLines(info.secondary,x,y+116,Muted);
    }else{
        line(x,y+53,x+InspectionWidth,y+53,Line);
        inspectionLines(info.detail,x,y+67,Gold);
        inspectionLines(info.secondary,x,y+110,Muted);
    }
}
