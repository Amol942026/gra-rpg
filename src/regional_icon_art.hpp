#pragma once

// Called once while baking the HUD. Coordinates are in a 128 px cell.
namespace inventory_icons::regional_icon_art {
struct Palette {
    Color main,lining,rim,gem;
    int realm,grade;
};
inline void panel(Vector2 a,Vector2 b,Vector2 c,Vector2 d,Color color){
    auto tri=[&](Vector2 u,Vector2 v,Vector2 w){
        if((v.x-u.x)*(w.y-u.y)>(v.y-u.y)*(w.x-u.x))std::swap(v,w);
        DrawTriangle(u,v,w,color);
    };
    tri(a,b,c);tri(a,c,d);
}
inline void jewel(Vector2 center,float size,const Palette& p){
    constexpr int cuts[]{6,8,5,7,4};
    const int n=cuts[p.realm];
    const auto at=[&](int i,float radius){
        float a=2*PI*i/n-PI*.5f;
        return Vector2{center.x+std::cos(a)*radius,center.y+std::sin(a)*radius*1.14f};
    };
    for(int i=0;i<n;++i){
        float light=1.f+.29f*std::cos(2*PI*(i+1)/n);
        panel(at(i,size*1.36f),at(i+1,size*1.36f),at(i+1,size),at(i,size),shade(p.rim,light));
        panel(at(i,size),at(i+1,size),center,center,shade(p.gem,light*.87f));
    }
    DrawCircleV({center.x-.15f*size,center.y-.21f*size},.42f*size,p.gem);
    DrawCircleV({center.x-.28f*size,center.y-.29f*size},.17f*size,shade(p.gem,1.52f));
}
inline void cloak(const Palette& p){
    // Overlapping folds, a scalloped hem, lining and clasp.
    const int folds=8+p.grade*2;
    auto edge=[&](int i){
        float t=2.f*i/folds-1;
        return Vector2{63+t*(44+3*p.grade),110-regionalHem(p.realm,float(i)/folds)*3.f-(i%2)*2.f};
    };
    auto neck=[&](int i){return Vector2{43+42.f*i/folds,27+std::abs(i-folds/2)*1.6f};};
    for(int i=0;i<folds;i++){
        auto a=neck(i),b=neck(i+1),c=edge(i+1),d=edge(i);
        panel(a,b,c,d,shade(i==0||i==folds-1?p.lining:p.main,i%2?.68f:1.04f));
        DrawLineEx(d,c,3+p.grade,p.rim);
        if(i%2==0)DrawLineEx(a,d,2,shade(p.main,1.4f));
        if(p.grade>0)DrawLineEx({d.x*.9f+a.x*.1f,d.y-8},{c.x*.9f+b.x*.1f,c.y-8},2,p.rim);
    }
    for(float side:{-1.f,1.f}){
        Vector2 a{64,21},b{64+side*24,16},c{64+side*32,42},d{64,52};
        panel(a,b,c,d,shade(p.main,side<0?1.18f:.86f));
        DrawLineEx(b,c,3,shade(p.main,1.48f));DrawLineEx(c,d,4,p.rim);
    }
    DrawEllipse(64,22,22,10,p.rim);DrawEllipse(64,23,20,8,shade(p.lining,.7f));
    jewel({64,46},7.f+p.grade,p);
}
inline void boots(const Palette& p){
    for(int i=0;i<2;i++){
        const float x=i?62.f:29.f,y=i?107.f:95.f;
        const float height=64+6*p.grade+p.realm;
        auto at=[=](float u,float v){return Vector2{x+u,y+v};};
        const Color leather=shade(p.lining,i?1.24f:.89f),shell=shade(p.main,i?1.14f:.82f);
        auto band=[&](float v,float height,float width,Color color){
            panel(at(-width,v),at(width,v+4),at(width,v+height+4),at(-width,v+height),color);
        };
        panel(at(-15,-height),at(16,-height),at(12,-21),at(-10,-19),leather);
        panel(at(1,-height),at(15,-height),at(12,-21),at(-1,-18),shell);
        DrawLineEx(at(0,-height),at(-1,-20),2,p.rim);
        DrawLineEx(at(-10,-height),at(-7,-23),2,shade(leather,1.55f));
        band(-height-4,14,18,shell);band(-height-4,3,18,p.rim);
        band(-height+9,3,17,shade(shell,.59f));
        for(int j=0;j<=p.grade;j++)band(-33-10*j,4,13,p.rim);
        panel(at(-11,-22),at(12,-26),at(35,-9),at(-11,0),leather);
        DrawEllipse(int(x+25),int(y-8),18,10,shade(leather,1.35f));
        panel(at(-11,-4),at(43,-8),at(40,0),at(-12,5),shade(leather,.46f));
        DrawLineEx(at(-11,-4),at(41,-8),3,p.rim);
        panel(at(24,-16),at(38,-16),at(43,-9),at(26,-8),shell);
        DrawLineEx(at(23,-16),at(36,-16),2,shade(p.rim,1.34f));
        jewel(at(7,-24),4.6f,p);
    }
}
inline void ring(const Palette& p){
    auto at=[](int i,float radius){
        float angle=i*PI/24;
        return Vector2{64+radius*std::cos(angle),69+.89f*radius*std::sin(angle)};
    };
    for(int i=0;i<48;i++){
        float shine=.65f+.55f*std::pow(std::cos((i+4)*PI/19),2.f);
        panel(at(i,45),at(i+1,45),at(i+1,39),at(i,39),shade(p.rim,shine));
        panel(at(i,39),at(i+1,39),at(i+1,28),at(i,28),shade(p.main,shine));
        DrawLineEx(at(i,28),at(i+1,28),3,shade(p.rim,shine));
        if(i%4==0)DrawCircleV(at(i,35),2,p.rim);
    }
    for(float side:{-1.f,1.f})for(int j=0;j<p.grade;j++)
        jewel({64+side*(26+8*j),40+12.f*j},6.f-j,p);
    jewel({64,35},14.f+p.grade*1.8f,p);
}
inline void draw(const GearAppearance& look,Texture2D amulets){
    using equipment_art::color;
    const auto k=look.value.kind;
    if(k==Kind::ScoutBoots){
        // Chestnut leather, folded tops and crossed laces like the starter outfit.
        boots({{134,78,49,255},{98,59,39,255},{195,145,85,255},{243,200,125,255},0,0});
        for(int i=0;i<2;i++){
            const float x=i?62.f:29.f,y=i?107.f:95.f;
            for(int j=0;j<2;j++){
                const float v=y-46.f+j*6;
                DrawLineEx({x-8,v},{x+10,v+6},2.4f,{198,139,79,255});
                DrawLineEx({x+10,v+1},{x-8,v+6},2.4f,{233,177,106,255});
            }
        }
        return;
    }
    Palette p{color(look.paint.primary),color(look.paint.secondary),color(look.paint.trim),color(look.paint.accent),
              regionalRealm(k),regionalGrade(k)};
    switch(look.shape){
    case Kind::Armor:{
        const auto cut=gearCut(k);
        const actor_art::hero_armor_variants::Finish finish{p.main,p.lining,p.rim,p.gem,
            actor_art::hero_armor_variants::fabric(cut)};
        actor_art::Rig rig(64,64+48*2.15f,2.15f,Direction::S);
        rig.setSmoothSurfaces();
        actor_art::hero_armor_variants::torso(rig,cut,finish);
        for(float side:{-1.f,1.f})actor_art::hero_armor_variants::shoulder(rig,cut,{side*12,0,54},side,finish);
        rig.draw();break;
    }
    case Kind::Boots:boots(p);break;
    case Kind::Cloak:cloak(p);break;
    case Kind::Ring:ring(p);break;
    case Kind::Amulet:{
        // Trimmed rectangles from the five painted Krita layers, ordered by set.
        constexpr Rectangle icons[]{
            {94,18,184,295},{42,331,282,270},{22,612,305,334},
            {394,22,236,285},{387,332,225,261},{343,617,301,315},
            {715,17,205,298},{723,324,170,283},{657,621,294,328},
            {1045,17,143,301},{1019,333,192,254},{966,612,283,330},
            {1316,21,237,293},{1326,331,220,273},{1265,613,334,333}
        };
        static_assert(std::size(icons)*SetWidth==RegionalGearCount);
        if(!amulets.id){jewel({64,64},33,p);break;}
        auto src=icons[regionalSet(k)];
        float scale=110.f/std::max(src.width,src.height);
        float w=src.width*scale,h=src.height*scale;
        DrawTexturePro(amulets,src,{64-w/2,64-h/2,w,h},{},0,WHITE);
        break;
    }
    default:break;
    }
}
}
