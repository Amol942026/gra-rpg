#pragma once

// Worn shin and foot panels. Included after fittedGarment, in actor_art.
namespace hero_boots {
struct Style {int upper;bool plate=false,fur=false;};
inline Style style(Kind kind){
    using namespace hero_paint;
    switch(kind){
        case Kind::SilkBoots:case Kind::BanditBoots:case Kind::CliffBoots:return {Lacing};
        case Kind::CobraBoots:case Kind::ScarabCourtBoots:return {Scutes};
        case Kind::RootBoots:case Kind::GreenheartBoots:return {Veined};
        case Kind::WolfBoots:case Kind::RimeBoots:case Kind::StagBoots:return {Stitch,false,true};
        case Kind::GuardianBoots:case Kind::SunwingBoots:case Kind::MiremoonBoots:return {Greave,true};
        case Kind::ScarabBoots:case Kind::DuneBoots:case Kind::BelfryBoots:return {Lamellar,true};
        case Kind::CokeBoots:case Kind::EclipseBoots:return {Facets,true};
        case Kind::FirebirdBoots:case Kind::LavaveinBoots:return {Chevrons,true};
        default:return {Straps};
    }
}
inline void draw(Rig& rig,const GearAppearance& boots,P3 foot,P3 knee,int ankle,float side,bool flash){
    using namespace hero_armor_variants;
    const auto kind=boots.value.kind;
    const auto cut=style(kind);
    const auto dye=[&](unsigned c){return flash?Text:equipment_art::color(c);};
    const Color cap=dye(boots.paint.primary),lining=dye(boots.paint.secondary);
    const Color trim=dye(boots.paint.trim),stud=dye(boots.paint.accent);
    const Color upper=ColorLerp(cap,lining,cut.plate?.16f:.42f);
    const int grain=flash?-1:cut.upper;
    const bool tall=cut.plate||kind==Kind::BanditBoots||kind==Kind::FerrymanBoots;
    const P3 shin=knee-foot;
    // The leg inclines from ankle to knee. Keep every fastener on that line.
    const Edge heel{foot,3.54f,3.76f};
    const Edge instep{foot+shin*.24f,3.86f,4.35f};
    const Edge calf{foot+shin*.71f,4.28f,4.50f};
    const Edge cuff{foot+shin*(tall?.96f:.88f),4.58f,4.76f};
    strip(rig,heel,instep,lining,flash?-1:hero_paint::Stitch);
    strip(rig,instep,calf,upper,grain,1,.26f);
    strip(rig,calf,cuff,upper,grain,.26f,0);
    Edge strap=instep;strap.width+=.15f;strap.depth+=.22f;
    piping(rig,strap,ColorLerp(trim,lining,.36f),1.25f);
    Edge fold=cuff;fold.center=fold.center-shin*(cut.fur?.27f:.14f);
    fold.width+=cut.fur?.67f:.24f;fold.depth+=.34f;
    strip(rig,fold,cuff,cut.fur?ColorLerp(trim,WHITE,.19f):shade(lining,.88f),flash||!cut.fur?-1:hero_paint::Pelt);
    piping(rig,cuff,trim,cut.plate?1.12f:.82f);
    // The folded cuff returns to the leg at the top, rather than leaving a gap.
    Edge inside=cuff;inside.width=3.33f;inside.depth=3.40f;inside.center.z+=.52f;
    Edge rim=cuff;rim.center.z+=.87f;
    strip(rig,rim,inside,shade(lining,.78f));
    if(cut.plate){
        const P3 kneeGuard=cuff.center+P3{0,3.52f,-.2f};
        rig.rounded(kneeGuard,{7.15f,3.98f,6.1f},shade(cap,1.08f));
        badge(rig,kneeGuard+P3{0,2.0f,0},1.6f,2.08f,{cap,lining,trim,stud,grain});
    }else if(cut.fur){
        for(float x:{-1.f,0.f,1.f}){
            const auto tip=fold.at({x*.63f,x==0?1.f:.82f,0});
            rig.spike(tip+P3{0,0,1.2f},tip+P3{.35f,-.18f,-1.7f-.65f*x},2.12f,1.35f,trim);
        }
    }
    const P3 clasp=calf.at({side*.8f,.65f,0});
    rig.rounded(clasp,{2.22f,1.73f,2.44f},trim);
    rig.rounded(clasp+P3{side*.44f,.56f,0},{1.37f,1.1f,1.39f},stud);

    rig.setBone(ankle);
    fittedGarment(rig,foot+P3{0,-2.55f,0},foot+P3{0,10.7f,-1.1f},
                  {{{5.2f,5.3f},{7.4f,8.2f},{8.2f,5.4f},{4.25f,2.9f}}},
                  ColorLerp(cap,lining,.26f),flash?-1:hero_paint::Stitch,true);
    // Curved heel counter, tapered inward at both ends of the ankle.
    const Edge sole{foot+P3{0,-.55f,-3.5f},3.47f,3.8f};
    const Edge counter{foot+P3{0,-.55f,-2.1f},3.85f,4.12f};
    const Edge tab{foot+P3{0,-.41f,1.3f},3.74f,3.98f,-.53f};
    const Edge inset{foot+P3{0,-.1f,2.37f},3.14f,3.24f};
    strip(rig,sole,counter,shade(lining,.58f));
    strip(rig,counter,tab,upper,grain,.82f,.40f);
    strip(rig,tab,inset,ColorLerp(trim,lining,.36f));
    // A leather welt and an articulated toe cap. The arch follows the foot
    // bone even when the calf swings in the opposite direction.
    auto arch=[&](int i,float y,float width,float height){
        const auto n=Rig::unitSphere<12,2>()[1][i];
        return foot+P3{width*n.r,y,-.73f+height*n.f};
    };
    for(int i=0;i<6;i++){
        P3 a=arch(i,5.42f,4.18f,3.03f),b=arch(i+1,5.42f,4.18f,3.03f);
        P3 c=arch(i+1,10.28f,2.57f,1.62f),d=arch(i,10.28f,2.57f,1.62f);
        const auto n=Rig::unitSphere<12,2>()[1][i];
        const Color leather=shade(cap,rig.surfaceLight({n.r,.38f,n.f}));
        rig.attireQuad(b,a,d,c,leather,leather,shade(leather,.8f),shade(leather,.8f),
                       flash?-1:cut.plate?hero_paint::Fluted:hero_paint::Stitch,(i+1)/6.f,.15f,i/6.f,.60f);
        rig.tapered(a,b,.72f,.60f,cut.plate?trim:shade(upper,1.32f));
    }
    fittedGarment(rig,foot+P3{0,-3.9f,-2.9f},foot+P3{0,10.8f,-2.8f},
                  {{{6.1f,1.3f},{7.6f,1.7f},{8.1f,1.65f},{3.6f,1.1f}}},
                  shade(lining,.52f),-1,true);
}
}
