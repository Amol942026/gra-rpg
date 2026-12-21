#pragma once

struct Inspection {
    HoverKind source=HoverKind::None;
    std::string name,kind,detail,secondary;
    Color nameColor=Text;
};
std::string towerInteractionHint(WorldHover hit){
    if(const auto* keys=towerActionKeys(hit))return std::string("Użyj ")+keys+".";
    return game.towerUseAllowed()?"Podejdź bliżej.":"";
}
Inspection inspectWorld(WorldHover hit) {
    Inspection info;
    if(hit.kind==HoverKind::Shrine&&game.shrine(hit.index)){
        const auto& desc=Game::ShrineTypes[hit.index];
        const bool spent=game.shrine(hit.index)->spent;
        info.source=hit.kind;info.name=desc.name;info.nameColor=spent?Muted:shrine_art::accent(hit.index);
        info.kind=std::string(desc.gift)+" · jedno użycie";
        info.detail=spent?"Moc tej kapliczki już wygasła.":desc.effect;
        if(!spent)info.secondary=game.shrineSeconds(hit.index)>0?"Poczekaj, aż poprzedni dar wygaśnie.":"Podejdź i użyj E / LPM / PPM.";
    }else if(hit.kind==HoverKind::Fountain&&game.hasFountains()&&hit.index>=0&&hit.index<FountainCount){
        info.source=hit.kind;info.name=game.fountainLabel(hit.index);info.nameColor=hit.index==0?Blue:rgb(238,123,123);info.kind=game.inMarsh()?"Jednorazowe źródło Mokradeł":game.inVolcano()?"Jednorazowa kapliczka kaldery":"Jednorazowa kapliczka pustyni";
        info.detail=game.fountainSpent(hit.index)?"Wyczerpane źródło · sucha misa.":hit.index==0?"Odnawia całą manę. Jedno użycie.":"Odnawia całe zdrowie. Jedno użycie.";
        info.secondary=game.fountainSpent(hit.index)?"Moc źródła została wykorzystana.":"Podejdź i użyj E / LPM / PPM.";
    }else if(hit.kind==HoverKind::TowerStair&&game.inTower()){
        info.source=hit.kind;info.name=hit.index==1?"Schody w górę":"Schody w dół";info.kind="Przejście między piętrami";
        info.detail=std::string("Cel: ")+TowerFloors[std::clamp(game.towerFloor+hit.index,0,TowerFloorCount-1)].name;
        info.secondary=towerInteractionHint(hit);
    }else if(hit.kind==HoverKind::TowerObject&&game.inTower()&&hit.index>=0&&hit.index<int(towerFurnishings(game.towerFloor).size())){
        int type=towerFurnishings(game.towerFloor)[hit.index].type;info.source=hit.kind;info.name=towerObjectName(type);info.kind=type==MerchantObjectType?"Handlarz / przyjazny NPC":TowerFloors[game.towerFloor].name;
        info.detail=type==MerchantObjectType?"Kupuje sprzęt i materiały z bestii.":type==4?"Odnawia całe HP i manę.":type==7?"Warzenie mikstur z materiałów.":type==9?"Dotknij, aby zmienić blask runy.":"Wyposażenie wieży Eldrina.";
        info.secondary=towerInteractive(type)?towerInteractionHint(hit):"Blokuje ruch. Element wystroju.";
    }else if(hit.kind==HoverKind::Mage&&game.inTower()&&game.towerFloor==0){
        info.source=hit.kind;info.name="Eldrin";info.kind="Mag / przyjazny NPC";
        info.detail="Strażnik Pieczęci Popiołu.";
        info.secondary=game.mageReachable()?"E / PPM: porozmawiaj.":"Podejdź bliżej, aby porozmawiać.";
    }else if(hit.kind==HoverKind::Corpse){
        const Enemy* e=game.findCorpse(hit.index);if(!e)return info;
        info.source=hit.kind;info.name=e->type==CopperOwl?"Miedziana Sowa":std::string("Ciało: ")+enemyInfo(e->type).name;info.kind=e->type==CopperOwl?"Uwolniona strażniczka":"Pokonany potwór";
        if(e->type==CopperOwl&&e->dying())info.detail="Zaczekaj, aż Sowa osiądzie.";
        else if(!Game::lootCount(e->loot))info.detail=e->type==CopperOwl?"Sowa czuwa nad doliną.":"Ciało jest puste.";
        else if(!game.corpseReachable(e->id))info.detail="Podejdź bliżej (maks. 2,5 pola).";
        else if(game.openedCorpse==e->id)info.detail="Wybierz przedmiot lub „Weź wszystko”.";
        else info.detail="Kliknij PPM, aby zobaczyć łup.";
    }else if(hit.kind==HoverKind::Chest){
        const auto* c=game.findChest(hit.index);if(!c)return info;
        info.source=hit.kind;info.name="Skrzynia skarbów";info.kind="Pojemnik z wyposażeniem";
        const int count=Game::lootCount(c->loot);
        info.detail=!c->opened?"W środku znajdziesz też sprzęt z tej krainy.":
            count?"Pozostało w skrzyni: "+std::to_string(count):"Skrzynia jest pusta.";
        if(!c->opened||count){
            if(!game.chestReachable(c->id))info.secondary="Podejdź bliżej (maks. 2,5 pola).";
            else if(game.openedChest==c->id)info.secondary="Wybierz przedmiot lub „Weź wszystko”.";
            else info.secondary="E / LPM / PPM, aby otworzyć skrzynię.";
        }
    }else if(hit.kind==HoverKind::Prop&&hit.index>=0&&hit.index<int(game.props.size())){
        const auto& prop=propInfo(game.props[hit.index].type);
        info.source=hit.kind;info.name=prop.name;info.kind=prop.kind;
        info.detail=game.props[hit.index].type==13?"Powrót do wieży Eldrina.":"Przeszkoda terenowa.";if(game.props[hit.index].type==RidgeMirror){
            info.detail="Korba obraca miedziane zwierciadło.";
            const auto mirror=game.ridgeMirrorAt(game.props[hit.index].pos,.01f);
            if(mirror>=0&&game.canUseFieldObject()){
                if(game.reachableRidgeMirror()!=mirror)info.secondary="Podejdź bliżej.";
                else info.secondary=mirror==0?"E kieruje światło na schody.":mirror==1?
                     "E otwiera bramę, Shift+E skarbiec.":"E obraca, Shift+E obraca wstecz.";
            }
        }else if(game.props[hit.index].type==13){
            if(game.canUseFieldObject())info.secondary=game.portalReachable(game.props[hit.index].pos)?"Użyj E / LPM / PPM.":"Podejdź bliżej.";
        }else info.secondary="Blokuje ruch i przeturlanie.";
    }else if(hit.kind==HoverKind::Forage){
        const Item* value=game.get({Place::Forage,hit.index});if(!value||value->empty())return info;
        info.source=hit.kind;info.name=itemName(*value);info.nameColor=rarity(*value);info.kind="Grzyb jadalny";info.detail="Pospolity · +10 HP.";
        info.secondary=game.reachable({Place::Forage,hit.index})?"Przenieś do plecaka. Tam użyj PPM.":"Podejdź bliżej, aby zebrać.";
    }else if(hit.kind==HoverKind::Ground){
        const Item* value=game.get({Place::Ground,hit.index});if(!value||value->empty())return info;
        info.source=hit.kind;info.name=itemName(*value);info.nameColor=rarity(*value);
        info.kind=value->kind==Kind::Mushroom?"Grzyb jadalny":gearSlot(value->kind)>=0?"Wyposażenie":isTrophy(value->kind)?"Trofeum na sprzedaż":material(value->kind)?"Materiał":value->kind==Kind::Health||value->kind==Kind::Mana?"Mikstura":"Skarb";
        info.detail=std::string(rarityName(itemRarity(*value)))+"  ·  Ilość: "+std::to_string(value->count);
        if(shieldCapacity(value->kind))info.detail=std::string(rarityName(itemRarity(*value)))+" · "+shieldCondition(*value);
        if(isTrophy(value->kind))info.detail="Miron zapłaci "+std::to_string(itemStackValue(*value))+" złota za "+std::to_string(value->count)+" szt.";
        info.secondary=game.reachable({Place::Ground,hit.index})?"Przeciągnij łup do plecaka.":"Podejdź bliżej, aby podnieść.";
    }
    return info;
}
void drawInspectionHud() {
    const WorldHover nearbyTarget=nearbyUnderPointer().target;
    const auto* enemy=nearbyTarget.kind==HoverKind::Enemy?game.findEnemy(nearbyTarget.index):nullptr;
    if(hovered.kind==HoverKind::Enemy&&!enemy)return;
    const Inspection info=inspectWorld(nearbyTarget.kind==HoverKind::None?hovered:nearbyTarget);
    const float x=extraWidth()+1078.f;
    const bool empty=info.source==HoverKind::None;
    const float h=empty?70.f:info.secondary.empty()?97.f:122.f;
    const float start=LootTop+86;
    const float y=std::round((start+WorldH-26-h)*.5f);
    panel({x,y,326,h},rgb(16,26,28));
    auto label=[&](const std::string& value,float offset,float size,Color color){
        const float width=textWidth(value,size);
        txt(value,x+12,y+offset,width>302.f?size*302.f/width:size,color);
    };
    if(enemy){
        label(enemyInfo(enemy->type).name,10,19,Gold);
        label(enemyBoss(enemy->type)?"Boss w zasięgu":"Przeciwnik w zasięgu",39,14,Muted);
    }else if(empty){
        label("Najedź na przeciwnika lub obiekt.",11,16,Text);
        label("Tutaj zobaczysz informacje o nim.",38,14,Muted);
    }else{
        label(info.name,10,21,info.nameColor);
        label("Rodzaj: "+info.kind,37,14,Muted);
        label(info.detail,65,14,Gold);
        if(!info.secondary.empty())label(info.secondary,90,14,Muted);
    }
}
