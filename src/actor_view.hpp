#pragma once
Rectangle enemyHealthBar(const Enemy& enemy,Vector2 p){
    const float w=enemyBoss(enemy.type)||enemy.type==7?82.f:40.f;
    float y=p.y-enemyInfo(enemy.type).visualHeight;
    if(enemy.type==CopperOwl&&ridge_art::owl.id&&ridge_art::owlParts.id){
        const auto state=ridge_art::owlState(enemy);
        const auto drawing=ridge_art::owlDrawing(state);
        float crown=10000;
        for(int i=0;i<drawing.count;++i)if(drawing.parts[i].cut->body){
            for(auto uv:drawing.parts[i].cut->hull)crown=std::min(crown,ridge_art::owlPoint(drawing.parts[i],uv).y);
        }
        // Reserve headroom for the entire stroke, not just the head.
        y=ridge_art::owlMix(p.y-drawing.anchorY+crown-12,p.y-337,state.hovering);
    }
    if(enemy.type==3&&enemy.boulderWindup>0){
        const auto socket=Game::boulderHand(enemy,enemy.boulderProgress());
        y=std::min(y,screen(socket.ground).y-socket.height-BoulderSpriteSize*.5f-10);
    }
    return {p.x-w/2,y,w,4};
}
void enemyVitals(const Enemy& enemy,Vector2 p,bool name){
    const Rectangle bar=enemyHealthBar(enemy,p);
    if(name){
        const char* label=enemyInfo(enemy.type).name;
        const float width=textWidth(label,15);
        rect(p.x-width*.5f-7,bar.y-24,width+14,21,Fade(Ink,.86f));
        center(label,p.x,bar.y-21,15,Text);
    }
    const float health=enemy.maxHp>0?std::clamp(enemy.hp/enemy.maxHp,0.f,1.f):0.f;
    DrawRectangleRounded({bar.x-1,bar.y-1,bar.width+2,bar.height+2},1,5,Ink);
    DrawRectangleRounded(bar,1,5,rgb(58,33,34));
    if(health>0){
        Rectangle fill=bar;
        fill.width=std::max(1.f,bar.width*health);
        DrawRectangleRounded(fill,1,5,rgb(175,86,75));
        if(fill.width>5)rect(fill.x+2,fill.y,fill.width-4,1,Fade(rgb(249,173,128),.43f));
    }
}
void hero(float x,float y,float s,bool portrait,actor_art::Silhouette* fallbackSilhouette) {
    AnimationState portraitState{};
    portraitState.direction=Direction::SE;
    float roll=portrait?-1:game.rollProgress();
    if(roll>=0){
        Vector2 heading{(game.rollDirection.x-game.rollDirection.y)*40,(game.rollDirection.x+game.rollDirection.y)*20};
        float len=std::hypot(heading.x,heading.y);if(len>0){heading.x/=len;heading.y/=len;}
        for(int i=0;i<4;i++){
            float trail=(i*10+12)*s;
            ellipse(x-heading.x*trail,y-heading.y*trail+3*s,(6-i)*s,(3-i*.4f)*s,
                    Fade(Gold,std::sin(roll*PI)*(.22f-i*.04f)));
        }
        if(rollProtects(roll*RollDuration))ellipseOutline(x,y+2*s,28*s,13*s,Fade(Gold,.8f));
    }
    actor_art::shadowCacheKey=portrait?-1:0;
    const auto paint=[&]{actor_art::drawPlayer(game,x,y,s,portrait?&portraitState:nullptr,nullptr,fallbackSilhouette);};
    if(portrait)paint();
    else marsh_lantern::draw({x,y},{x-175*s,y-216*s,350*s,276*s},paint);
    actor_art::shadowCacheKey=-1;
}
void monster(Enemy& e,float x,float y) {
    const Color attackRing=rgb(235,74,60);
    sand_prison::drawCaster(e,x,y);
    if(e.eruptionWindup>0)combat_markers::oval(x,y,62,30,Fade(attackRing,.7f));
    if(chargingSpecies(e.type)&&e.boarWindup>0){
        const auto& charge=chargeProfile(e.type);
        float progress=1-e.boarWindup/charge.windup;
        Color warning=Fade((e.type==FrostLynx||e.type==SlateIbex)?rgb(206,225,230):e.type==CinderhornType?rgb(255,125,70):rgb(244,154,73),.4f+.5f*progress);
        V direction=normalized(e.boarAim-e.pos),side{-direction.y,direction.x};
        V delta=direction*(e.type==CinderhornType?charge.speed*charge.duration:std::min(distance(e.pos,e.boarAim),charge.speed*charge.duration));
        V end=e.pos+delta*std::min(1.f,game.chargeObstacleTime(e,delta));
        const float width=e.type==CinderhornType?.74f:.55f;
        auto a=combat_markers::project(e.pos+side*width),b=combat_markers::project(end+side*width),c=combat_markers::project(end-side*width),d=combat_markers::project(e.pos-side*width);
        poly({a,b,c,d},Fade(warning,.1f+.08f*progress));
        combat_markers::strokeLine(a,b,2,warning);combat_markers::strokeLine(d,c,2,warning);
        auto tip=combat_markers::project(end),left=combat_markers::project(end-direction*.45f+side*.4f),right=combat_markers::project(end-direction*.45f-side*.4f);
        combat_markers::stroke(std::array<Vector2,3>{left,tip,right},false,2,warning);
        combat_markers::oval(x,y,34+progress*5,17+progress*2,Fade(attackRing,.4f+.5f*progress));
    }
    if(chargingSpecies(e.type)&&e.boarRush>0&&(e.type!=FrostLynx||e.boarRush>LynxPounce.duration*.8f)){
        // Bounded ground dust; existing creature gait still follows actual travel.
        for(int i=0;i<3;i++){
            auto p=screen(e.pos-e.boarDirection*(.5f+i*.35f));
            float pulse=.5f+.5f*std::sin(game.time*26-i*1.7f);
            const Color ash=(e.type==FrostLynx||e.type==SlateIbex)?rgb(211,222,230):e.type==CinderhornType?rgb(177,125,106):rgb(161,139,99);
            ellipse(p.x,p.y,5+i*2+pulse*2,2+i,Fade(ash,.27f-i*.06f));
        }
    }
    if(e.windup>0){
        combat_markers::oval(x,y,36,18,attackRing);
        combat_markers::oval(x,y,32,16,attackRing);
    }
    bool underMouse=hovered.kind==HoverKind::Enemy&&hovered.index==e.id;
    actor_art::shadowCacheKey=100+e.id;
    const float top=enemyInfo(e.type).visualHeight+83.f;
    marsh_lantern::draw({x,y},{x-180,y-top,360,top+69.f},[&]{actor_art::drawEnemy(e,x,y,underMouse?Gold:BLANK);});
    actor_art::shadowCacheKey=-1;
    if(regionalEnemy(e.type)&&e.type!=GlassReaperType&&e.strike>0){
        float age=std::clamp(1-e.strike/meleeRecovery(e.type),0.f,1.f);
        const bool spores=e.type==SporekinType;
        const bool sand=e.type==DuneEyeType;
        const bool jackal=e.type==DuneJackalType;
        Color dust=spores?rgb(218,183,106):sand||jackal?rgb(223,179,106):rgb(253,111,62);
        float heading=jackal&&e.animation.facingInitialized?e.animation.facingAngle:int(e.animation.direction)*PI/4;
        Vector2 forward{std::cos(heading),std::sin(heading)};
        Vector2 origin{x+forward.x*22,y+forward.y*12-(sand?33:spores?20:jackal?11:27)};
        float radius=(sand?32:spores?21:17)*age;
        for(int i=0;i<9;i++){
            float a=heading+(i-4)*.25f;
            float travel=radius*(.65f+(i%3)*.24f);
            Vector2 at{origin.x+std::cos(a)*travel,origin.y+std::sin(a)*travel*.55f-(i%3)*5*age};
            ellipse(at.x,at.y,(spores?3.5f:2.f)*(1-.5f*age),1.7f,Fade(dust,(1-age)*.72f));
        }
        if(sand)ellipseOutline(origin.x,origin.y,6+radius,(6+radius)*.34f,Fade(rgb(98,225,207),(1-age)*.73f));
    }
    if(e.type==MarshLight&&(e.windup>0||e.strike>0)&&!actor_art::shadowBuilding){
        const auto pose=marsh_art::actorFrame(e);
        const auto core=marsh_art::lightCore(pose);
        const float size=marsh_art::actorScale(pose.species);
        Vector2 flame{x+core.x*size,y+core.y*size};
        Vector2 target=screen(game.player);target.y-=38;
        const Color glow=rgb(186,213,123);
        if(e.windup>0){float t=1-e.windup/meleeWindup(e.type);DrawCircleV(flame,3+6*t,Fade(glow,.25f+t*.4f));}
        else{
            const float t=std::clamp(1-e.strike/meleeRecovery(e.type),0.f,1.f);
            const float dx=target.x-flame.x,dy=target.y-flame.y;
            const float limit=std::min(1.f,190.f/std::max(1.f,std::hypot(dx,dy)));
            Vector2 prev=flame;
            for(int i=1;i<=10;i++){
                const float u=i*.1f;Vector2 next{flame.x+dx*limit*u,flame.y+dy*limit*u+5*std::sin(11*u-7*t)*std::sin(PI*u)};
                DrawLineEx(prev,next,2.5f,Fade(glow,(1-t)*.86f));prev=next;
            }
        }
    }
    guardian_art::held(e);
    if(e.hp<e.maxHp&&!underMouse)enemyVitals(e,{x,y},false);
}

