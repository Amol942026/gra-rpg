#pragma once
#include "hero_weapon_art.hpp"
#include "hero_armor_variants.hpp"
#include "hero_headwear.hpp"
#include "round_shield_art.hpp"

// Included inside actor_art after Rig. Every view and pointer query uses this
// same articulated model, including equipment, bow poses and roll transforms.
template<std::size_t N>
inline void gearPlate(Rig& rig,const std::array<equipment_shape::Point,N>& outline,
                      const equipment_shape::Triangles<N>& triangles,P3 center,P3 u,P3 v,P3 depth,Color color){
 auto cross=[](P3 a,P3 b){return P3{a.f*b.z-a.z*b.f,a.z*b.r-a.r*b.z,a.r*b.f-a.f*b.r};};
 P3 normal=cross(u,v);bool reverse=normal.r*depth.r+normal.f*depth.f+normal.z*depth.z<0;
 auto point=[&](int i,float side){return center+u*outline[i].x+v*outline[i].y+depth*(side*.5f);};
 for(int i=0;i<triangles.count;i++){
  auto t=triangles.indices[i];if(reverse)std::swap(t[1],t[2]);
  rig.face(point(t[0],1),point(t[1],1),point(t[2],1),point(t[2],1),color,1.06f);
  rig.face(point(t[2],-1),point(t[1],-1),point(t[0],-1),point(t[0],-1),color,.78f);
 }
 for(std::size_t i=0;i<N;i++){
  int j=int((i+1)%N);P3 a=point(int(i),-1),b=point(j,-1),c=point(j,1),d=point(int(i),1);
  rig.face(a,b,c,d,color,.85f);rig.face(d,c,b,a,color,.85f);
 }
}
inline int armorMaterial(Kind kind){
    switch(kind){
        case Kind::Armor:return hero_paint::Steel;
        case Kind::BoarArmor:return hero_paint::Hide;
        case Kind::GuardianArmor:return hero_paint::Stone;
        case Kind::ScarabArmor:case Kind::CobraCloak:return hero_paint::Scales;
        case Kind::BoneArmor:return hero_paint::Bone;
        default:return hero_paint::Cloth;
    }
}
// A fitted fabric panel follows one limb, allowing the sleeve to taper into
// the cuff and each trouser leg to narrow at the knee independently.
inline void fittedGarment(Rig& rig,P3 bottom,P3 top,const std::array<Vector2,4>& diameters,
                          Color cloth,int cell,bool closedEnds=false,int frontCell=-1){
    const auto delta=top-bottom;
    const float length=std::sqrt(delta.r*delta.r+delta.f*delta.f+delta.z*delta.z);
    if(length<.001f)return;
    const P3 axis=delta*(1/length);
    const float flat=std::hypot(axis.r,axis.f);
    const P3 right=flat>.001f?P3{axis.f/flat,-axis.r/flat,0}:P3{1,0,0};
    const P3 front{axis.f*right.z-axis.z*right.f,axis.z*right.r-axis.r*right.z,
                   axis.r*right.f-axis.f*right.r};
    const bool paint=cell>=0&&!hero_paint::pattern(cell)&&hero_paint::atlas.id&&hero_paint::opaque(hero_paint::uv(cell,.5f,.5f));
    constexpr int sides=12;
    constexpr float levels[]={0,.26f,.69f,1};
    // A band shares its rim with the next band. Project each vertex once,
    // including the shadow coordinate used by both adjacent panels.
    std::array<std::array<Rig::Corner,sides>,4> points;
    std::array<float,sides> lights;
    const auto& ring=Rig::unitSphere<sides,2>()[1];
    for(int i=0;i<sides;i++){
        const P3 normal=right*ring[i].r+front*ring[i].f;
        lights[i]=rig.surfaceLight(normal);
        for(int row=0;row<4;row++){
            const auto d=diameters[row];
            points[row][i]=rig.corner(bottom+delta*levels[row]+right*(.5f*d.x*ring[i].r)+front*(.5f*d.y*ring[i].f));
        }
    }
    const auto base=closedEnds?rig.corner(bottom):Rig::Corner{};
    const auto cap=closedEnds?rig.corner(top):Rig::Corner{};
    for(int i=0;i<sides;i++){
        const int next=(i+1)%sides;
        const float light=(lights[i]+lights[next])*.5f;
        const float column=float((i+sides*3/4)%sides);
        const Color left=shade(cloth,lights[i]),rightColor=shade(cloth,lights[next]);
        for(int row=0;row<3;row++){
            const auto &a=points[row][i],&b=points[row][next],&c=points[row+1][next],&d=points[row+1][i];
            if(hero_paint::pattern(cell)){
                rig.attireQuad(a,b,c,d,left,rightColor,rightColor,left,cell,
                               .5f+.5f*ring[i].r,1-levels[row],.5f+.5f*ring[next].r,1-levels[row+1]);
                continue;
            }
            rig.surfaceQuad(a,b,c,d,left,rightColor,rightColor,left);
            if(frontCell>=0&&(ring[i].f+ring[next].f)>0){
                rig.decal(a,b,c,d,frontCell,.5f+.5f*ring[i].r,1-levels[row],
                          .5f+.5f*ring[next].r,1-levels[row+1],shade(WHITE,light));
            }else if(paint){
                rig.decal(a,b,c,d,cell,column/sides,1-levels[row],(column+1)/sides,
                          1-levels[row+1],shade(cloth,light));
            }
        }
        if(closedEnds){
            rig.face(base,points[0][next],points[0][i],base,cloth,.8f);
            rig.face(cap,points[3][i],points[3][next],cap,cloth);
        }
    }
}
#include "hero_boots.hpp"
inline void travelPauldron(Rig& rig,P3 shoulder,float side,Color shell,Color lining,
                           Color bronze,int shellCell,bool flash){
    // Three overlapping lames slope from the shoulder joint toward the
    // upper arm. Their cut edges remain readable even in a side view.
    constexpr int columns=12;
    const auto& circle=Rig::unitSphere<columns,2>()[1];
    const auto point=[&](int band,int column){
        constexpr float radiusR[]={5.9f,6.5f,6.8f,5.8f,3.2f};
        constexpr float radiusF[]={6.4f,7.3f,7.8f,7.2f,4.6f};
        constexpr float levels[]={-3.7f,-2.f,-.6f,1.3f,3.6f};
        const P3 n=circle[column];
        const float outer=.5f+.5f*side*n.r;
        return shoulder+P3{side*.45f+n.r*radiusR[band],n.f*radiusF[band],
                           levels[band]+1.1f-outer*(band<2?3.1f:1.6f)};
    };
    const P3 crown=shoulder+P3{-side*.75f,-.4f,5.3f};
    for(int i=0;i<columns;i++){
        const int j=(i+1)%columns;
        for(int band=0;band<4;band++){
            const P3 a=point(band,i),b=point(band,j),c=point(band+1,j),d=point(band+1,i);
            const float light=rig.surfaceLight({circle[i].r,circle[i].f,band>1?.45f:0.f});
            const Color color=band==0?lining:band==1?bronze:shell;
            rig.face(a,b,c,d,color,light);
            if(!flash&&band>=2)rig.decal(a,b,c,d,shellCell,float(i)/columns,
                (4-band)*.32f,float(i+1)/columns,(3-band)*.32f,shade(shellCell==6?WHITE:shell,light));
        }
        const auto a=point(4,i),b=point(4,j);
        rig.face(a,b,crown,crown,shell,1.04f);
    }
    const P3 rivet=shoulder+P3{side*4.4f,5.5f,-1.0f};
    rig.rounded(rivet,{1.65f,1.3f,1.6f},bronze);
}
// Skin bands share projected vertices at every seam, including on the
// moving arm. The same contour is used for picking and for the shadow.
struct SkinVertex{Rig::Corner point;Color color;};
using ShoulderSeam=std::array<SkinVertex,24>;
template<int N> struct SkinStrip {
    std::array<SkinVertex,N> prev{},next{};
    bool first=true;
    void finish(Rig& rig,bool armholes=false){
        if(!first)for(int i=0;i<N;++i){
            if(armholes&&(i%(N/2)<3||i%(N/2)>=N/2-3))continue;
            const int j=(i+1)%N;
            rig.surfaceQuad(prev[i].point,prev[j].point,next[j].point,next[i].point,
                            prev[i].color,prev[j].color,next[j].color,next[i].color);
        }
        first=false;
        prev.swap(next);
    }
};
inline void bareTorso(Rig& rig,Color skin,ShoulderSeam (&seams)[2]){
    // Waist, rib cage, collarbones and trapezius. Vary depth across each
    // side of the sternum so the highlights also read in profile.
    struct Band {float height,width,front,back,tone,relief;};
    constexpr Band bands[]={
        {31,10.6f,7,7.6f,.68f,0},{34,9.85f,7.2f,7,.82f,.1f},
        {36.6f,9.12f,7.1f,6.8f,.96f,.53f},{38.4f,9.24f,7.f,6.9f,.89f,.24f},
        {40.4f,9.64f,7.4f,7.1f,1.05f,.91f},{41.5f,10.2f,7.2f,7.4f,.91f,.28f},
        {43.7f,11.1f,7.6f,7.8f,1.05f,1.04f},{45.3f,11.7f,7.6f,8.2f,.89f,.34f},
        {46.4f,12.2f,7.8f,8.4f,.77f,.50f},{47.6f,12.7f,8.4f,8.6f,.94f,1.31f},
        {49.9f,13.4f,8.7f,8.7f,1.06f,1.74f},{52.1f,13.55f,8.4f,8.8f,1.08f,1.14f},
        {54,13.27f,7.3f,8.2f,.94f,.57f},{55.3f,12.42f,7.1f,8,1.16f,.61f},
        {56.8f,11.38f,6.4f,7.4f,1.06f,.34f},{57.65f,9.3f,5.95f,6.85f,1.04f,.27f},
        {58.6f,7.25f,5.35f,6.25f,.99f,.21f},{59.8f,5.2f,4.1f,5.3f,.93f,.14f},
        {61.1f,3.5f,3.45f,4,.83f,0}};
    constexpr int n=32;
    SkinStrip<n> strip;
    const auto& circle=Rig::unitSphere<n,2>()[1];
    // Eight bands to the armpit, another six to the top of the deltoid.
    // Keep the actual projected vertices, including shadow depth and light.
    for(int j=0;j<int(std::size(bands));++j){
        const auto b=bands[j];
        const bool chest=j>=8;
        const float clavicle=std::max(0.f,1-std::abs(b.height-55.3f)*.38f);
        const float scapula=std::max(0.f,1-std::abs(b.height-51.5f)*.13f);
        for(int i=0;i<n;++i){
            const auto v=circle[i];
            const bool front=v.f>0;
            const float across=std::abs(v.r);
            auto ridge=[&](float at,float spread){
                float k=std::max(0.f,1-std::abs(across-at)/spread);
                return k*k*(3-2*k);
            };
            const float groove=ridge(0,chest?.21f:.18f);
            const float rectus=ridge(.29f,.30f),oblique=ridge(.77f,.22f);
            const float pec=ridge(.45f,.48f),dorsal=ridge(.54f,.43f);
            // Both blades run obliquely from the spine to the shoulder.
            // Below them the latissimus narrows towards the pelvis.
            const float slopeDown=std::clamp((54-b.height)/14.f,0.f,1.f);
            const float flank=ridge(.82f-.47f*slopeDown,.34f)*(1-clavicle);
            const float spine=ridge(.19f,.23f);
            const float blade=std::max(0.f,1-std::abs(b.height-(48.2f+8.8f*across))*.33f)*dorsal;
            const float trap=ridge(.20f+.27f*clavicle,.34f)*scapula;
            const float plane=front?b.relief*((chest?pec:rectus)-.45f*groove):
                .55f*scapula*dorsal+.72f*spine+.92f*flank+.85f*blade+.56f*trap-.84f*groove;
            const float depth=(front?b.front:b.back)+plane;
            const float contour=chest?(across*1.72f-.64f)*clavicle-(1-clavicle)*pec*.83f:
                1.65f*across*across+.42f*oblique;
            const float fall=std::clamp((b.height-50.f)/6.f,0.f,1.f);
            const float lift=(front?contour:.66f*contour+scapula*across)
                             -fall*(1.9f*across*across+clavicle*across*.42f);
            // Keep the tendinous divisions local to the abdomen and avoid
            // painting horizontal bands around the ribs or across the back.
            const float muscle=front?(chest?pec:rectus):dorsal*scapula;
            const float high=front?b.tone:1.f+.10f*clavicle-.09f*scapula;
            float tone=.99f+(high-.99f)*(.23f+.82f*muscle);
            tone+=.080f*plane-.09f*groove-.055f*across*across;
            if(front&&!chest)tone+=.13f*oblique-.12f*ridge(.58f,.12f);
            if(front&&j==3)tone-=.24f*groove;
            if(!front){
                const float hollow=std::max(0.f,1-std::abs(b.height-46-8*across)*.40f)*dorsal;
                tone+=.15f*blade+.093f*trap+.07f*spine-.17f*hollow-.10f*scapula*ridge(.78f,.15f)
                      -.108f*ridge(.51f-.24f*slopeDown,.16f)*(1-clavicle)-.04f*groove;
            }
            const float slope=j==8&&front?-.52f*pec:j==9&&front?-.24f*pec:
                j>=14?.65f:j==13?.40f:j==12?.18f:0.f;
            const float key=rig.surfaceLight({v.r,v.f,slope});
            const float edge=chest?ridge(.96f,.34f):0.f;
            tone=key*tone*(1-edge*.37f)+.95f*edge*.37f;
            strip.next[i]={rig.corner(P3{b.width*v.r,depth*v.f,b.height+lift}),shade(skin,tone)};
        }
        if(j>=8&&j<=14)for(int side=0;side<2;++side){
            auto& rim=seams[side];
            auto at=[&](int offset){return strip.next[((side?0:16)+offset+n)%n];};
            // Trace the armpit, back, collar and front in continuous order.
            const int h=j-8;
            rim[3+h]=at(-3);rim[21-h]=at(3);
            if(!h||h==6)for(int k=-2;k<=2;++k)rim[h?12+k:(24-k)%24]=at(k);
        }
        strip.finish(rig,j>8&&j<=14);
    }
}
inline void bareArm(Rig& rig,P3 hand,P3 elbow,P3 shoulder,P3 collar,P3 down,Color skin,const ShoulderSeam& seam){
    struct Section{P3 center;float radius,light;};
    const P3 fore=elbow-hand,arm=shoulder-elbow,in=collar-shoulder;
    const Section sections[]={
        {hand,2.24f,.91f},{hand+fore*.24f,2.29f,.96f},{hand+fore*.62f,3.18f,1.03f},
        {elbow-fore*.16f,3.05f,.98f},{elbow,2.71f,.91f},{elbow+arm*.14f,2.89f,.95f},
        {elbow+arm*.40f,3.61f,1.04f},{elbow+arm*.62f,3.52f,.96f},
        // Follow a rounded deltoid into the collar instead of folding a
        // single wide ring through a right angle at the shoulder.
        {shoulder-arm*.29f,3.68f,.98f},{shoulder-arm*.20f,4.02f,1.02f},
        {shoulder-arm*.12f+in*.04f,4.28f,1.04f},
        {shoulder-arm*.066f+in*.13f,4.40f,1.03f},
        {shoulder-arm*.028f+in*.27f,4.47f,1.02f},
        {shoulder+in*.45f,4.54f,1.01f}};
    auto dot=[](P3 a,P3 b){return a.r*b.r+a.f*b.f+a.z*b.z;};
    auto unit=[&](P3 p){return p*(1/std::sqrt(std::max(.000001f,dot(p,p))));};
    auto cross=[](P3 a,P3 b){return P3{a.f*b.z-a.z*b.f,a.z*b.r-a.r*b.z,a.r*b.f-a.f*b.r};};
    constexpr int n=24;
    const auto& circle=Rig::unitSphere<n,2>()[1];
    // Transport the underside of the collar down the arm without a sudden
    // change of axis when the fist points at the camera.
    std::array<ShoulderSeam,std::size(sections)> rings;
    P3 axis=unit(in),radial=unit(down-axis*dot(down,axis));
    for(int k=int(std::size(sections))-1;k>=0;--k){
        const auto& s=sections[k];
        const P3 prev=sections[std::max(0,k-1)].center,after=k+1<int(std::size(sections))?sections[k+1].center:collar;
        const P3 next=unit(after-prev);
        const P3 bisector=axis+next;
        if(dot(bisector,bisector)>.0001f)radial=radial-bisector*(2*dot(radial,bisector)/dot(bisector,bisector));
        axis=next;
        const P3 tangent=unit(cross(axis,radial));
        radial=cross(tangent,axis);
        for(int i=0;i<n;++i){
            P3 normal=radial*circle[i].r+tangent*circle[i].f;
            const float outer=-circle[i].r,peak=std::max(0.f,outer);
            const float bulge=k==6?.40f*std::abs(circle[i].f):k>=8?.19f*peak:k==2?.21f*outer:0;
            const float blend=k>=10?.15f*(k-9):0.f;
            const float tone=rig.surfaceLight(normal)*s.light*(1.f-.055f*std::abs(normal.r));
            const Color tint=ColorLerp(shade(skin,tone),seam[i].color,blend);
            rings[k][i]={rig.corner(s.center+normal*(s.radius+bulge)),tint};
        }
    }
    SkinStrip<n> strip;
    for(const auto& ring:rings){strip.next=ring;strip.finish(rig);}
    strip.next=seam;strip.finish(rig);
}
inline void buildHero(Rig& rig,float lift,float stride,float cycle,float tuck,
                      bool helmet,bool shield,Kind weapon,bool flash,bool rolling,bool striking,
                      float strikeProgress,float bowDraw,int quiverArrows,float run,bool empowered,const AnimationState& state,float rollProgress,const HeroAppearance& appearance,float knockdown=-1,float fallR=0,float fallF=-1,
                      PowerStyle power=PowerStyle::Count,float powerAge=0,float windup=-1,HeroReaction reaction={},float bowRelease=-1,float bowPreparation=1.f,Kind ammunition=Kind::Arrow,float casting=-1){
    rig.reserve(1800);
    rig.setSmoothSurfaces();
    const auto& held=appearance[0];const auto& headwear=appearance[1];const auto& ward=appearance[2];
    const bool book=isGrimoire(ward.value.kind);
    shield=shield&&!book;
    const auto& armor=appearance[3];const auto& boots=appearance[4];const auto& jewel=appearance[5];
    auto paint=[&](unsigned color){return flash?Text:equipment_art::color(color);};
    const bool bare=appearance.explicitGear&&!armor.present();
    const bool travelCoat=!appearance.explicitGear&&(!armor.present()||armor.value.kind==Kind::Armor);
    const bool robe=armor.value.kind==Kind::SandRobe||armor.value.kind==Kind::WebRobe;
    const bool plated=armor.shape==Kind::Armor&&!travelCoat&&!robe;
    const Kind armorCut=gearCut(armor.value.kind);
    const bool realmArmor=additionalArmor(armorCut);
    const bool trailMantle=travelCoat||armor.value.kind==Kind::Armor;
    const bool cape=trailMantle||armor.shape==Kind::Cloak;
    const int material=armorMaterial(armorCut);
    const Color skin=flash?Text:(bare?rgb(196,143,108):rgb(202,158,121)),skinLight=flash?Text:(bare?rgb(214,161,122):rgb(227,186,148));
    const Color metal=plated?paint(armor.paint.primary):paint(0x657f79);
    const Color cloth=travelCoat?paint(0x354c62):armor.present()?paint(armor.paint.secondary):paint(0x454c55);
    const Color mantle=trailMantle?paint(0x387172):armor.present()?paint(armor.paint.primary):cloth,clothLight=shade(cloth,1.25f);
    const Color trim=armor.present()?paint(armor.paint.trim):paint(0xa49370);
    const hero_armor_variants::Finish armorFinish{plated?metal:mantle,cloth,trim,paint(armor.paint.accent),
        flash?-1:hero_armor_variants::fabric(armorCut)};
    const Color weaponTrim=held.present()?paint(held.paint.trim):Gold;
    const Color weaponGrip=held.present()?paint(held.paint.secondary):paint(0x60452e);
    const auto weaponFinish=hero_weapon_art::finish(held,flash);
    const Color leather=paint(0x744b38),pants=paint(0x5d5746);
    if(rolling||knockdown>=0){power=PowerStyle::Count;windup=-1;}
    const bool extraStow=weapon_stow::supported(weapon);
    const float guard=shield&&!rolling&&!striking&&knockdown<0?state.shieldRaise:0.f;
    const float carry=state.motionInitialized?state.swordStow:std::clamp(run,0.f,1.f);
    // The spear normally needs both hands. Seat it on the existing back mount before bracing.
    const float stowPhase=(weapon==Kind::Sword||extraStow)&&!striking?
        (rolling?1.f:weapon==Kind::Spear?std::max(carry,guard):carry):0;
    const bool charging=windup>=0;
    if(charging)power=powerStyle(weapon);
    const bool overhead=power_motion::usesOverheadGrip(power);
    const float powerProgress=charging?windup:powerAge;
    const auto powerKey=power_motion::sample(power,powerProgress,charging);
    if(power!=PowerStyle::Count)strikeProgress=powerKey.phase;
    if(power==PowerStyle::Sword)empowered=true;
    if(weapon==Kind::Dagger&&striking&&empowered&&power==PowerStyle::Count){
        const float first=float(DaggerImpactFrame)/DaggerAttackFrames;
        const float second=SkillDaggerSecond/DaggerAttackDuration;
        const float pullback=(first+second)*.5f;
        if(strikeProgress>first&&strikeProgress<pullback)
            strikeProgress=first-(strikeProgress-first)/(pullback-first)*.28f;
        else if(strikeProgress>=pullback&&strikeProgress<second)
            strikeProgress=first-.28f+(strikeProgress-pullback)/(second-pullback)*.28f;
        else if(strikeProgress>=second)
            strikeProgress=first+(1-first)*(strikeProgress-second)/(1-second);
    }
    const bool archer=weapon==Kind::Bow;
    const auto bowShot=archer?hero_bow::sampleShot(bowDraw,bowRelease,bowPreparation):hero_bow::Shot{};
    const auto bowProfile=weapon_profiles::bow(held.value.kind);
    const float brace=bowProfile.curve-bowProfile.recurve*.29f;
    const auto arrows=hero_quiver::stock(quiverArrows,archer&&bowDraw>=0&&bowPreparation>=hero_quiver::Pickup&&
                                         !rolling&&knockdown<0,bowRelease>=0);
    const bool spearing=weapon==Kind::Spear;
    const bool axeOrDagger=weapon==Kind::Axe||weapon==Kind::Dagger;
    const bool attackPose=striking||charging;
    const bool swordStrike=striking&&weapon==Kind::Sword&&!overhead;
    float moving=state.motionInitialized?state.moveBlend:(state.moving?1.f:0.f);
    const float sprintBlend=archer?state.runBlend*(1-bowShot.lift):attackPose?0.f:state.runBlend;
    if(archer&&!rolling)run=sprintBlend;
    auto pose=hero_motion::evaluate(state.phase,moving,sprintBlend,state.idleTime,swordStrike?strikeProgress:-1,empowered,rollProgress);
    if(power!=PowerStyle::Count&&!archer)power_motion::body(pose,powerKey);
    const bool freeHands=weapon==Kind::None&&!rolling&&knockdown<0;
    const bool jab=freeHands&&striking;
    const bool cast=casting>=0&&!rolling&&knockdown<0&&!attackPose;
    const auto motion=jab?scout_gesture::sample(scout_keys::jab,strikeProgress):
                      cast?scout_gesture::sample(scout_keys::cast,casting):scout_keys::Cast{};
    if(cast||jab)scout_gesture::body(pose,motion,jab);
    auto natural=pose;
    if(!rolling){
        if(archer&&bowShot.lift<1)hero_carry::bow(pose);
        if(axeOrDagger){
            if(attackPose&&!overhead&&stowPhase<=0)hero_weapon_motion::apply(pose,weapon,strikeProgress);
            else hero_weapon_motion::carry(pose,weapon);
        }
    }
    if(swordStrike)hero_carry::strikeGrip(pose,strikeProgress);
    const float spearSlide=spearing?spear_motion::apply(pose,held.value.kind,attackPose&&stowPhase<=0?strikeProgress:-1,moving,stride):0;
    auto stow=weapon==Kind::Sword&&(!swordStrike||stowPhase>0)?hero_sheath::apply(pose,stowPhase):sword_stow::sample(0);
    if(overhead)power_motion::overheadGrip(pose,power,powerProgress,charging,1-hero_motion::ease(stowPhase/(extraStow?.08f:.26f)));
    const bool reacting=!rolling&&knockdown<0&&reaction.progress>=0;
    if(knockdown>=0){
        pose=hero_knockdown::evaluate(pose,knockdown,{fallR,fallF,0});
        if(extraStow&&stowPhase>0)natural=hero_knockdown::evaluate(natural,knockdown,{fallR,fallF,0});
        if(weapon==Kind::Sword&&stowPhase>=.999f)stow=hero_sheath::apply(pose,1);
        if(knockdown>0&&knockdown<1)rig.setGroundBounded();
    }else if(reacting){
        hero_hit_reaction::apply(pose,reaction.progress,reaction.away);
        if((extraStow&&stowPhase>0)||(shield&&weapon==Kind::Sword))
            hero_hit_reaction::apply(natural,reaction.progress,reaction.away);
        if(weapon==Kind::Sword&&stowPhase>=.999f)stow=hero_sheath::apply(pose,1);
    }
    weapon_stow::Mount extra{};
    const float backDepth=cape?12.3f:realmArmor?
        hero_armor_variants::cuts[int(armorCut)-FirstAdditionalArmor].depth*.5f+1.4f:plated?11.85f:10.5f;
    if(extraStow&&stowPhase>0)extra=weapon_stow::apply(pose,natural,weapon,stowPhase,spearSlide,backDepth);
    float exposedBlade=weapon==Kind::Sword?sword_stow::visibleFraction(stow):extra.daggerVisible;
    if(archer&&!rolling&&knockdown<0)hero_bow::apply(pose,bowShot,brace);
    const bool shieldFixed=(archer||spearing||rolling)&&guard<=0;
    const float shieldPhase=shieldFixed?1.f:(archer||spearing?1.f:carry)*(1-guard);
    hero_motion::Transform shieldMount{};
    if(shield)shieldMount=shield_stow::apply(pose,weapon,shieldPhase,backDepth,!shieldFixed&&knockdown<0,
                                           weapon==Kind::Sword&&knockdown<0?&natural:nullptr,guard,state.shieldRecoil);
    auto rest=[](int bone){auto p=hero_motion::restHead(bone);return P3{p.x,p.y,p.z};};
    auto world=[](hero_motion::Vec p){return P3{p.x,p.y,p.z};};
    lift=0;stride*=moving;
    auto clothMotion=hero_secondary::evaluate(state.phase,moving,state.runBlend,state.idleTime,swordStrike?strikeProgress:-1,empowered,rollProgress);
    if(cape)hero_motion::mantleTension(clothMotion,pose);
    if(!rolling){
        const auto finishing=traveler_gesture::action(weapon,striking?strikeProgress:-1,power,powerAge,windup,bowDraw,
                                                      bowRelease,stowPhase,state.sprinting,reacting?reaction.progress:-1,knockdown);
        traveler_gesture::apply(pose,clothMotion,finishing,std::clamp(bowDraw,0.f,1.f));
    }
    // Keep the shaft axis independent of the reading hand between thrusts.
    auto spearGuide=pose.world[hero_motion::data::HandL].p;
    if(freeHands){
        scout_gesture::looseHand(pose,false,-stride,sprintBlend);
        if(!shield&&!book)scout_gesture::looseHand(pose,true,-stride,sprintBlend);
    }
    const auto pace=book?scout_gesture::sample(scout_keys::stride,state.phase-std::floor(state.phase)):scout_keys::Stride{};
    const float jogging=moving*sprintBlend;
    if(bare&&jogging>0&&!rolling&&knockdown<0&&!attackPose&&!reacting){
        // unarmedStance mirrors the hands after the pose is solved.
        const float free=freeHands?1.f:hero_motion::ease((stowPhase-.82f)/.18f);
        scout_gesture::runArm(pose,false,state.phase+(freeHands?0.f:.5f),jogging*free);
        if(!shield&&!book&&!archer)
            scout_gesture::runArm(pose,true,state.phase+(freeHands?.5f:0.f),jogging*free);
    }
    // A wide, palm-up grip in the chest frame. Both hands remain free for
    // a drawn bow or a spear thrust. In those poses strap the book to the hip.
    const bool reading=book&&!rolling&&knockdown<0&&!(archer&&(bowDraw>=0||bowRelease>=0))&&
                       !(spearing&&attackPose)&&!overhead;
    if(reading){
        using namespace hero_motion;
        if(spearing&&stowPhase<=0){
            // Carry upright outside the cover. A normal two-handed thrust
            // still uses the original two wrist anchors and blade reach.
            const auto grip=pose.point(data::Spine,{15.f,12.f+stride,42.f});
            hero_carry::placeGrip(pose,false,grip,pose.vector(data::Spine,{1,-.55f,-.5f}),pose.skin[data::Spine].q);
            spearGuide=pose.world[data::HandR].p+pose.vector(data::Spine,{.6f,3.8f,13.f});
        }
        // The elbow absorbs the stride, keeping the open pages clear of the chest.
        const Vec grip{-10.8f+pace.side*jogging,25.f+.34f*stride+(pace.reach-2.f)*jogging,
                       48.3f+(pace.lift+2.7f)*jogging+.28f*std::sin(cycle*2)*moving};
        hero_carry::placeGrip(pose,true,pose.point(data::Spine,grip),
                              pose.vector(data::Spine,{-1.f,-.62f,-1.45f}),pose.skin[data::Spine].q);
    }
    if(jab)scout_gesture::rightJab(pose,motion);
    if(cast){
        using namespace hero_motion;
        const auto& m=motion;
        // The right hand keeps the grip angle. Stored equipment stays on its
        // original mount throughout the transition to a running cast.
        const float carried=1-ease(stowPhase/.18f),stored=ease((stowPhase-.81f)/.19f);
        const auto mount=pose.world[data::Weapon];
        const Vec grip=pose.world[data::HandR].p;
        const float wave=m.weight*(carried+stored);
        scout_gesture::reach(pose,false,{m.rx,m.ry,m.rz},wave,held.present()?-m.tip*.62f:0.f,held.present()&&!stored);
        if(stored>0){
            // After release a blade belongs to its sheath, not the wrist.
            pose.world[data::Weapon]=mount;pose.bindBone(data::Weapon);
        }
        if(spearing&&stowPhase<=0){
            const auto upright=pose.vector(data::Spine,{.6f,3.8f,13.f});
            spearGuide=pose.world[data::HandR].p+(spearGuide-grip)*(1-wave)+upright*wave;
        }
        if(reading){
            scout_gesture::reach(pose,true,{-14.f+.35f*(m.lx+17.f),24.f,49.f+.58f*(m.lz-46.f)},m.weight,0,true);
        }else if(!shield||shieldPhase>.81f){
            const float free=shield?ease((shieldPhase-.81f)/.19f):1.f;
            scout_gesture::reach(pose,true,{m.lx,m.ly,m.lz},m.weight*free,-m.tip,false);
        }else if(shieldPhase<.18f){
            const auto before=pose.world[data::HandL];
            scout_gesture::reach(pose,true,{std::min(-18.f,m.lx),m.ly,m.lz-4},m.weight*.72f*(1-ease(shieldPhase/.18f)),-m.tip*.3f,true);
            const auto after=pose.world[data::HandL];
            const auto turn=mul(after.q,conjugate(before.q));
            shieldMount={after.p+rotate(turn,shieldMount.p-before.p),mul(turn,shieldMount.q)};
        }
    }
    const bool unarmed=weapon==Kind::None;
    if(unarmed)scout_gesture::unarmedStance(pose,shield?&shieldMount:nullptr);
    rig.setSkeleton(&pose);rig.setBone(-2);
    // Krita-painted panels conform to the existing joints. Item-specific
    // silhouettes, inlays and materials remain independent of this paint.
    auto panel=[&](P3 center,float width,float height,int cell,float radiusR,float radiusZ,Color tint=WHITE,bool back=false){
        if(flash)return;
        constexpr int cols=8,rows=6;
        auto point=[&](float u,float v){
            float r=(u-.5f)*width,z=(.5f-v)*height;
            float front=center.f*std::sqrt(std::max(.035f,1-r*r/(radiusR*radiusR)-z*z/(radiusZ*radiusZ)));
            return P3{center.r+r,front+(back?-.48f:.48f),center.z+z};
        };
        for(int y=0;y<rows;y++)for(int x=0;x<cols;x++){
            float u=x/float(cols),v=y/float(rows),uu=(x+1)/float(cols),vv=(y+1)/float(rows);
            rig.decal(point(u,v),point(uu,v),point(uu,vv),point(u,vv),cell,u,v,uu,vv,flash?Text:tint,back);
        }
    };
    // Cloth hangs in a curved sheet; its scalloped edge and folds move with
    // the walking cycle, while the roll rotates the entire sheet with the body.
    auto capePoint=[&](float u,float down){
        float edge=std::abs(u*2-1);
        float r=(u*2-1)*(trailMantle?11.7f+down*3.9f:7+down*11);
        float tip=down*down,fold=std::cos(u*5*PI)*(.55f+tip*1.8f);
        float sway=std::sin(cycle-down*2+u*3)*std::abs(stride)*tip*(1.3f+run);
        float length=trailMantle?32.f:45.f;
        float hem=trailMantle?std::sin(u*2*PI)*2.4f+std::abs(2*u-1)*4.f:
            edge<=.45f?-1.6f+edge*(3.7f/.45f):2.1f*(1-(edge-.45f)/.55f);
        if(regionalGear(armor.value.kind))hem=regionalHem(regionalRealm(armor.value.kind),u);
        // The yoke follows the collar in spine space. The hem can stream
        // behind the runner only below the shoulder blades.
        const float free=hero_motion::ease((down-.06f)/.46f);
        const float fall=hero_motion::ease((down-.03f)/.82f);
        const float nape=-6.1f+2.25f*edge*edge;
        const float cloth=-9.45f-3.55f*fall-run*9*fall-fold-clothMotion.capeLift*.50f*tip;
        float back=nape+(cloth-nape)*hero_motion::ease(down/.24f);
        if(weapon==Kind::Axe||spearing){
            const float contact=hero_motion::ease((stowPhase-.52f)/.2f);
            const auto mount=weapon_stow::socket(weapon,backDepth);
            const auto shaft=weapon_stow::storedAxis(weapon);
            const float restingLine=mount.x+(58-down*length-mount.z)*shaft.x/shaft.z;
            const float flatten=(1-hero_motion::ease((std::abs(r-restingLine)-5)/13))*contact*free;
            back=back+(1.1f-backDepth-back)*flatten;
        }
        return P3{r+sway+clothMotion.capeSway*.44f*tip,back,
                  58.35f-edge*edge*(1-free)+lift*free-down*(length-run*7-tuck*13)+hem*tip+clothMotion.capeLift*.25f*tip};
    };
    if(cape){
        // Fold the cloth over the two clasps. They share the top seam
        // with the cape even when leaning, rolling or drawing a bow.
        for(int side:{-1,1}){
            const auto inner=capePoint(.5f+side*.20f,0),outer=capePoint(.5f+side*.50f,0);
            const P3 neck{side*4.8f,-.5f,60.1f},rim{side*8.6f,.2f,58.4f};
            rig.face(inner,outer,rim,neck,mantle,1.08f);
            rig.face(neck,rim,outer,inner,mantle,1.08f);
            rig.tapered(outer,rim,1.55f,1.4f,shade(mantle,1.16f));
        }
        for(int row=0;row<7;row++)for(int col=0;col<12;col++){
            float a=col/12.f,b=(col+1)/12.f,top=row/7.f,bottom=(row+1)/7.f;
            P3 p=capePoint(a,top),q=capePoint(b,top),r=capePoint(b,bottom),s=capePoint(a,bottom);
            float light=.86f+.16f*std::cos((a+b)*2.5f*PI);
            rig.face(p,q,r,s,mantle,light);rig.face(s,r,q,p,mantle,light*.85f);
            if(!flash)rig.decal(p,q,r,s,trailMantle?7:material,a,top,b,bottom,shade(mantle,light),true);
        }
        for(int i=0;i<18;i++)rig.tapered(capePoint(i/18.f,1),capePoint((i+1)/18.f,1),.85f,.85f,trim);
        if(regionalGear(armor.value.kind)&&regionalGrade(armor.value.kind)>0)
            for(int i=0;i<12;i++)rig.tapered(capePoint(i/12.f,.90f),capePoint((i+1)/12.f,.90f),.65f,.65f,trim);
        for(float side:{0.f,1.f})for(int i=0;i<8;i++)rig.tapered(capePoint(side,i/8.f),capePoint(side,(i+1)/8.f),.85f,.85f,shade(mantle,1.3f));
    }
    for(int side=0;side<2;side++){
        int thigh=side?hero_motion::data::ThighR:hero_motion::data::ThighL;
        int shin=side?hero_motion::data::ShinR:hero_motion::data::ShinL;
        int ankle=side?hero_motion::data::FootR:hero_motion::data::FootL;
        P3 hip=rest(thigh),knee=rest(shin),foot=rest(ankle);
        rig.setBone(thigh);
        const bool barefoot=appearance.explicitGear&&!boots.present();
        if(barefoot){
            const auto hem=knee+(hip-knee)*.35f;
            fittedGarment(rig,knee,hem,{{{6.5f,6.6f},{7.4f,7.4f},{8.5f,8.9f},{8.8f,9.5f}}},skin,-1);
            rig.rounded(knee,{7,7.6f,7},skin);
            rig.rounded(knee+P3{0,2.4f,0},{4.8f,3.8f,4.7f},shade(skin,1.04f));
            fittedGarment(rig,hem,hip,{{{10,11},{10.5f,11.2f},{11,12},{10.3f,11.6f}}},pants,flash?-1:9,true);
            rig.tapered(hem,hem+(hip-knee)*.09f,10.5f,10.8f,shade(pants,.78f),1.08f);
        }else{
            fittedGarment(rig,knee,hip,{{{7.3f,7.4f},{9,9.6f},{10.7f,11.5f},{9.9f,10.5f}}},pants,flash?-1:9);
            rig.rounded(knee,{7.5f,7.8f,7.8f},pants);
        }
        if(plated&&!trailMantle)hero_armor_variants::tasset(rig,armorCut,hip,knee,armorFinish);
        if(trailMantle||robe){
            // The two coat panels follow their thighs, clearing the knees and
            // scabbard as the feet trade places.
            float sign=side?1.f:-1.f;
            auto hem=[&](float u,float down){
                float x=hip.r+(u-.5f)*(10+2.8f*down)+sign*down*1.3f;
                return P3{x,7.9f+down*1.4f-std::abs(u-.5f)*2,34-down*(15.5f+sign*(u-.5f)*4.8f)};
            };
            for(int row=0;row<3;row++)for(int col=0;col<4;col++){
                float u=col/4.f,v=row/3.f,uu=(col+1)/4.f,vv=(row+1)/3.f;
                P3 a=hem(u,v),b=hem(uu,v),c=hem(uu,vv),d=hem(u,vv);
                rig.face(a,b,c,d,cloth,.93f);rig.face(d,c,b,a,cloth,.65f);
                if(!flash)rig.decal(a,b,c,d,robe?material:8,u,v,uu,vv,robe?mantle:clothLight);
            }
            for(int i=0;i<4;i++)rig.tapered(hem(i/4.f,1),hem((i+1)/4.f,1),.7f,.7f,trim);
        }
        rig.setBone(shin);
        if(barefoot){
            fittedGarment(rig,foot,knee,{{{4.9f,5.1f},{5.1f,5.9f},{7.5f,8.4f},{6.4f,6.6f}}},skin,-1);
            rig.setBone(ankle);
            rig.rounded(foot,{5.5f,5.6f,5.3f},skin);
            fittedGarment(rig,foot+P3{0,-2.8f,-.5f},foot+P3{0,7.8f,-2.2f},
                          {{{5.2f,5.f},{6.25f,6.1f},{6.8f,4.1f},{7.2f,2.8f}}},skin,-1,true);
            for(int i=0;i<5;i++){
                const float size=1.94f-i*.18f;
                const P3 toe=foot+P3{(side?1.f:-1.f)*(-2.66f+i*1.35f),8.55f-.22f*i,-2.56f};
                rig.rounded(toe,{size,3.66f-.36f*i,size},shade(skin,1.035f));
            }
            continue;
        }
        if(boots.present()&&boots.value.kind!=Kind::ScoutBoots){
            hero_boots::draw(rig,boots,foot,knee,ankle,side?1.f:-1.f,flash);
            continue;
        }
        fittedGarment(rig,foot,knee,{{{6.5f,7.2f},{7.2f,8},{8.6f,9},{7.7f,7.6f}}},pants,flash?-1:9);
        fittedGarment(rig,foot+P3{0,0,.2f},foot+P3{0,1.6f,9.0f},
                      {{{6.4f,7.1f},{7.2f,7.7f},{7.7f,8.0f},{8.2f,8.5f}}},
                      leather,flash?-1:5);
        for(int row=0;row<2;row++){
            const float z=4.6f+2.7f*row;
            rig.tapered(foot+P3{-3.2f,3.2f,z-.8f},foot+P3{2.9f,4.6f,z+1.3f},
                        .85f,1.10f,shade(leather,1.24f));
        }
        rig.setBone(ankle);
        fittedGarment(rig,foot+P3{0,-3.8f,0},foot+P3{0,10.7f,-1.1f},
                      {{{6.2f,6.5f},{7.4f,8.2f},{8.2f,5.4f},{3.8f,2.7f}}},
                      leather,flash?-1:5,true);
        fittedGarment(rig,foot+P3{0,-3.9f,-2.9f},foot+P3{0,10.8f,-2.8f},
                      {{{6.1f,1.3f},{7.6f,1.7f},{8.1f,1.65f},{3.6f,1.1f}}},
                      shade(leather,.49f),-1,true);
    }
    rig.setBone(hero_motion::data::Pelvis);
    rig.rounded({0,0,31+lift},bare?P3{22.3f,16.3f,13.4f}:P3{24,17,15},bare?pants:cloth);
    rig.setBone(hero_motion::data::Spine);
    ShoulderSeam seams[2];
    if(bare){
        bareTorso(rig,skin,seams);
    }else if(travelCoat){
        rig.rounded({0,0,46},{25,17,27},cloth);
        panel({0,8.6f,46},23,25,3,12.5f,14,clothLight);
        panel({0,-8.6f,46},23,25,3,12.5f,14,clothLight,true);
    }else{
        hero_armor_variants::torso(rig,armorCut,armorFinish);
    }
    rig.setBone(hero_motion::data::Pelvis);
    rig.rounded({0,0,32+lift},bare?P3{22.9f,16.9f,3.5f}:P3{25,18,4},bare?shade(pants,.74f):leather);
    if(!bare){
        rig.rounded({0,9,32+lift},{5,2,4},Gold);rig.rounded({0,10,32+lift},{2.8f,1,2},leather);
    }
    rig.setBone(hero_motion::data::Spine);
    if(trailMantle){
        const float chest=plated?10.9f:8.8f;
        rig.tapered({-9,6.8f,55},{-1,chest,47},3.2f,1.35f,leather);
        rig.tapered({-1,chest,47},{9,6.1f,35.2f},3.1f,1.38f,leather);
        rig.tapered({1.1f,chest+.23f,44.6f},{3.6f,chest-.5f,46.6f},.96f,1.0f,trim);
    }
    P3 clasp=travelCoat?P3{-2,10.3f,50}:P3{0,plated?11.f:9.4f,54};
    if(!bare&&!plated){
        rig.rounded(clasp,{travelCoat?7.f:5.f,2,travelCoat?7.f:6.f},trim);
        rig.rounded(clasp+P3{0,1.2f,0},{3.2f,1,3.2f},travelCoat?paint(0x263b45):cloth);
    }
    if(travelCoat)for(int i=0;i<4;i++){
        P3 ray=i%2?P3{0,0,i==1?1.f:-1.f}:P3{i==0?1.f:-1.f,0,0};
        rig.tapered(clasp+P3{0,1.8f,0}+ray*1.25f,clasp+P3{0,1.5f,0}+ray*2.9f,.8f,.65f,trim);
    }
    rig.setBone(hero_motion::data::Pelvis);
    if(!bare){
        const P3 bag{10.5f,4,28};
        rig.rounded(bag,{8.8f,8.1f,10.5f},shade(leather,.84f));
        rig.rounded(bag+P3{0,1.4f,2.0f},{9.3f,7.6f,6.6f},leather,flash?-1:11);
        rig.tapered(bag+P3{0,5.1f,2.2f},bag+P3{0,4.7f,-2.0f},2.3f,1.f,shade(leather,.78f));
        rig.rounded(bag+P3{0,5.4f,-.7f},{1.9f,1.3f,1.8f},trim);
    }
    rig.setBone(hero_motion::data::Head);
    fittedGarment(rig,{0,-.8f,58.8f},{0,-1.1f,63.1f},
                  {{{7.0f,6.1f},{7.1f,6.3f},{6.7f,6.2f},{6.2f,5.8f}}},shade(skin,.81f),-1);
    // A softer collar and two shoulder plates attach to rounded upper arms.
    rig.setBone(hero_motion::data::Spine);
    if(!bare)fittedGarment(rig,{0,-1,55.0f},{0,-1.2f,61.5f},
                  {{{19.2f,13.5f},{19.3f,13.7f},{14.0f,11.8f},{11.8f,10.3f}}},
                  mantle,flash?-1:7,true);
    if(travelCoat||cape||robe)for(float side:{-1.f,1.f}){
        rig.tapered({side*5,-1,60},{side*8,7,54},4.2f,3,shade(mantle,1.2f));
        rig.tapered({side*8,7,54},{side*2,9,51},3.2f,2.4f,mantle);
    }
    if(jewel.shape==Kind::Amulet){
        Color chain=paint(jewel.paint.trim);
        rig.tapered({-6,7,58},{0,10.5f,48},.7f,.7f,chain);rig.tapered({6,7,58},{0,10.5f,48},.7f,.7f,chain);
        gearPlate(rig,equipment_shape::Pendant,equipment_shape::PendantTriangles,{0,11,51},{6,0,0},{0,0,6},{0,2,0},chain);
        gearPlate(rig,equipment_shape::Pendant,equipment_shape::PendantTriangles,{0,12.3f,50.2f},{4.2f,0,0},{0,0,4.2f},{0,1.2f,0},paint(jewel.paint.accent));
    }
    if(archer){
        hero_weapon_art::quiver(rig,leather,weaponTrim);
        const auto shaft=hero_quiver::Shaft,mouth=hero_quiver::Nock+shaft*hero_quiver::MouthDepth;
        for(int i=0;i<arrows.count;i++){
            const auto nock=hero_quiver::storedNock(i,arrows.inHand,bowRelease);
            hero_weapon_art::arrow(rig,world(nock),world(shaft),world(hero_quiver::featherAcross(shaft)),paint(0xaebbb8),
                                   hero_quiver::exposedLength(nock,mouth,shaft),ammunition);
        }
    }
    if(weapon==Kind::Sword){
        // The scabbard hangs from the belt at the left hip. Its body follows
        // the torso, never the pumping hand. A drawn blade leaves it empty.
        rig.setBone(hero_motion::data::Pelvis);
        P3 mouth=swordPoint(sword_stow::Mouth),axis=swordPoint(sword_stow::Axis),tip=mouth+axis*37;
        Color darkLeather=shade(weaponGrip,.62f);
        rig.tapered({-12,7,33+lift},mouth+P3{0,0,-4},2.1f,2.1f,leather);
        rig.tapered({-12,3,32+lift},mouth+axis*7,2,2,leather);
        rig.tapered(mouth+axis*1.2f,tip,5.7f,3.8f,darkLeather);
        rig.tapered(mouth, mouth+axis*2,6.6f,6.2f,weaponTrim);
        rig.tapered(mouth+axis*34.5f,tip,4.3f,3.8f,metal);
        rig.tapered(mouth+axis*9,mouth+axis*10,5.9f,5.9f,leather);
        rig.tapered(mouth+axis*23,mouth+axis*24,5.2f,5.2f,leather);
        rig.setBone(hero_motion::data::Spine);
    }else if(weapon==Kind::Dagger){
        rig.setBone(hero_motion::data::Pelvis);
        const P3 mouth=world(weapon_stow::DaggerMouth),axis=world(weapon_stow::storedAxis(weapon));
        rig.tapered({13,5,33},mouth+axis*6,2.2f,1.9f,leather);
        rig.tapered(mouth, mouth+axis*22,4.4f,2.5f,shade(weaponGrip,.63f));
        rig.tapered(mouth, mouth+axis*2,5.f,4.7f,weaponTrim);
        rig.tapered(mouth+axis*19,mouth+axis*22,3.15f,2.5f,metal);
    }
    for(float side:{-1.f,1.f}){
        int upper=side>0?hero_motion::data::UpperArmR:hero_motion::data::UpperArmL;
        int fore=side>0?hero_motion::data::ForearmR:hero_motion::data::ForearmL;
        int handBone=side>0?hero_motion::data::HandR:hero_motion::data::HandL;
        P3 shoulder=rest(upper),elbow=rest(fore),hand=rest(handBone);
        rig.setBone(upper);
        if(bare){
            rig.setBone(-1);
            bareArm(rig,world(pose.world[handBone].p),world(pose.world[fore].p),world(pose.world[upper].p),
                    world(pose.point(hero_motion::data::Spine,{side*10.6f,-.35f,53.f})),
                    world(pose.vector(hero_motion::data::Spine,{0,0,-1})),skin,seams[side>0]);
            rig.setBone(upper);
        }else{
            fittedGarment(rig,elbow,shoulder,{{{6.4f,7},{7.7f,8.5f},{9.5f,10.4f},{9,9.2f}}},
                          cloth,flash?-1:10);
            rig.rounded(shoulder,{9.2f,10.3f,6.7f},cloth);
        }
        if(travelCoat){
            travelPauldron(rig,shoulder,side,paint(0x995d36),leather,trim,6,flash);
        }
        if(plated){
            hero_armor_variants::shoulder(rig,armorCut,shoulder,side,armorFinish);
            if(!realmArmor&&(itemRarity(armor.value)>=Rarity::Rare||(armorCut==Kind::Armor&&armor.value.tier>=2)))
                hero_armor_variants::legacyCrest(rig,armorCut,shoulder+P3{side*.7f,0,1.8f},side,armorFinish);
        }
        rig.setBone(fore);
        if(!bare){
            rig.tapered(hand,elbow,6,7,cloth,1.15f);
            rig.rounded(elbow,{8,9,8},plated?metal:cloth);
        }
        P3 cuff=hand+(elbow-hand)*.42f;
        if(plated){
            const auto band=[&](float t){return hand+(elbow-hand)*t;};
            fittedGarment(rig,band(.13f),band(.72f),
                          {{{6.8f,7.2f},{7.25f,7.68f},{8.08f,8.4f},{8.52f,8.82f}}},
                          ColorLerp(metal,leather,.21f),armorFinish.cell,true);
            rig.tapered(band(.15f),band(.23f),7.64f,7.65f,trim);
            rig.tapered(band(.63f),band(.72f),8.94f,9.05f,trim);
        }else if(!bare)rig.rounded(cuff,{7.4f,8.2f,9.6f},leather,flash?-1:4,false,flash?-1:4,true);
        rig.setBone(handBone);
        const auto wrist=!archer&&!rolling?hand+(elbow-hand)*.18f:hand+P3{0,-.6f,3.8f};
        rig.rounded(wrist,{5.25f,5.7f,4.8f},bare?skin:shade(leather,.77f));
        rig.rounded(hand+P3{0,-.35f,.7f},{5.5f,4.7f,6.3f},bare?skin:leather,bare||flash?-1:4,false,bare||flash?-1:4,true);
        const bool primary=unarmed?side<0:side>0;
        const float fingers=cast&&((primary&&(!held.present()||stowPhase>=.999f))||
                                    (!primary&&!book&&(!shield||shieldPhase>=.999f)))?motion.weight:0.f;
        for(int i=0;i<4;i++){
            const float x=(i-1.5f)*1.33f*side,z=-std::abs(i-1.f)*.35f;
            const P3 knuckle=hand+P3{x,1.15f,.25f+z};
            const P3 joint=hand+P3{x*(1+.25f*fingers),2.0f+1.6f*fingers,-1.35f+z+1.9f*fingers};
            rig.tapered(knuckle,joint,1.40f,1.37f,bare?skin:shade(leather,1.08f),.91f);
            rig.tapered(joint,hand+P3{x*(1+.7f*fingers)-side*.16f,1.36f+4.5f*fingers,-2.82f+z+4.1f*fingers},1.24f,1.25f,skinLight,.82f);
        }
        rig.tapered(hand+P3{-side*2.35f,.15f,1.95f},hand+P3{-side*2.7f,2.3f,-.45f},
                    1.77f,1.64f,skin,.81f);
        if(primary&&jewel.shape==Kind::Ring){
            rig.rounded(hand+P3{1,2,1},{3.5f,5.5f,3},paint(jewel.paint.trim));
            rig.rounded(hand+P3{1,4.6f,1.5f},{3.5f,2.2f,3.5f},paint(jewel.paint.accent));
        }
        if(archer&&handBone==hero_quiver::BowHand){
            rig.setBone(-1);
            P3 grip=world(pose.world[hero_quiver::BowHand].p);
            P3 axis=world(pose.vector(hero_quiver::BowHand,{0,0,1}));
            P3 forward=world(pose.vector(hero_quiver::BowHand,{0,1,0}));
            const float tension=bowShot.tension*bowShot.stringContact;
            const float curve=bowProfile.curve*(1-.15f*tension)-bowProfile.recurve*.29f;
            P3 string=grip-forward*curve;
            if(bowDraw>=0&&!rolling)
                string=string*(1-bowShot.stringContact)+world(pose.world[hero_quiver::DrawHand].p)*bowShot.stringContact;
            hero_weapon_art::bow(rig,grip,axis,forward,string,weaponFinish,held.value.kind,bowDraw<0?-1.f:tension);
            if(arrows.inHand){
                const auto arrow=hero_quiver::carried(pose,bowShot.arrowAxis,bowShot.arrowGripOffset,bowPreparation);
                hero_weapon_art::arrow(rig,world(arrow.nock),world(arrow.axis),world(arrow.across),paint(0xaebbb8),arrow.exposed,ammunition);
            }
        }
        if(side>0&&spearing){
            rig.setBone(-1);
            if(stowPhase>0)hero_weapon_art::spear(rig,world(extra.grip),hero_weapon_art::basis(world(extra.axis),world(extra.across)),extra.spearSlide,weaponFinish,held.value.kind);
            else hero_weapon_art::spear(rig,world(pose.world[hero_motion::data::HandR].p),
                 world(spearGuide),spearSlide,weaponFinish,held.value.kind);
        }else if(side>0&&held.present()&&!archer){
            rig.setBone(hero_motion::data::Weapon);
            hero_weapon_art::melee(rig,hand,held.value.kind,exposedBlade,weaponFinish);
        }
        if(!primary&&book){
            // Two hinged leaves on the animated wrist, within the same depth
            // and shadow pass as the body. Stow flat when both hands work.
            const int anchor=reading?handBone:hero_motion::data::Pelvis;
            const auto center=reading?pose.world[anchor].p+pose.vector(hero_motion::data::Spine,{0,1.7f,0}):
                                      pose.point(anchor,{side*12,1,35});
            hero_motion::Transform binding{center,pose.skin[hero_motion::data::Spine].q};
            if(reading){
                using namespace hero_motion;
                const auto balance=mul(axisAngle({1,0,0},jogging*(pace.pitch+7.f)+motion.tip*.22f),
                                       axisAngle({0,1,0},pace.roll*jogging));
                binding.q=mul(binding.q,balance);
            }else binding.q=hero_motion::mul(pose.skin[anchor].q,hero_motion::axisAngle({0,1,0},-84));
            rig.setAttachment(&binding);
            const auto leatherCover=paint(ward.paint.primary),foil=paint(ward.paint.trim),paper=paint(0xecd29c);
            const float size=reading?1.f:.64f;
            auto leaf=[&](float x,float y,float z){
                return P3{size*x,y,(reading?2.45f:0.f)+std::abs(x)*.207f-y*.14f+z};
            };
            for(int i=0;i<2;++i){
                float a=i?0.f:-12.5f,b=i?12.5f:0.f;
                const auto edge=[&](P3 p,P3 q,P3 r,P3 t,Color col){
                    rig.face(p,q,r,t,col);rig.face(t,r,q,p,col);
                };
                edge(leaf(a,8,0),leaf(b,8,0),leaf(b,-8,0),leaf(a,-8,0),leatherCover);
                for(float y:{-8.f,8.f}){
                    edge(leaf(a,y,0),leaf(b,y,0),leaf(b,y,1),leaf(a,y,1),leatherCover);
                    edge(leaf(a,y,1),leaf(b,y,1),leaf(b,y,2.4f),leaf(a,y,2.4f),foil);
                }
                const float end=i?b:a;
                edge(leaf(end,-8,0),leaf(end,8,0),leaf(end,8,2.4f),leaf(end,-8,2.4f),leatherCover);
                rig.bookPage(bookIndex(ward.value.kind),i,{leaf(a,-8,2.4f),leaf(b,-8,2.4f),
                                   leaf(b,8,2.4f),leaf(a,8,2.4f)},paper,flash);
                for(float y:{-8.f,8.f})rig.tapered(leaf(end,y,.4f),leaf(end,y,2.7f),1.6f,1.8f,foil);
            }
            rig.tapered(leaf(0,-8,2.6f),leaf(0,8,2.6f),1,1,paint(ward.paint.secondary));
            rig.tapered(leaf(-1,7.8f,2),leaf(-1,10,-3.3f),1.7f,1.3f,paint(ward.paint.accent));
            rig.setAttachment(nullptr);
        }
        if(!primary&&shield){
            rig.setAttachment(&shieldMount);
            for(float z:{-3.3f,1.3f}){
                rig.tapered({0,-5,z},{0,-1.5f,z},1.7f,1.6f,leather);
            }
            if(round_shield_art::has(ward.value.kind))round_shield_art::draw(rig,ward,flash);
            else{
                gearPlate(rig,equipment_shape::Shield,equipment_shape::ShieldTriangles,{},{8.7f,0,0},{0,0,8.7f},{0,hero_carry::ShieldRimDepth,0},paint(ward.paint.trim));
                gearPlate(rig,equipment_shape::Shield,equipment_shape::ShieldTriangles,{0,2,0},{7.45f,0,0},{0,0,7.45f},{0,1.4f,0},paint(ward.paint.primary));
                for(float x:{-.6f,0.f,.6f}){rig.tapered({x*8.7f,3,8},{x*8.7f,3,0},.65f,.65f,paint(ward.paint.secondary));rig.tapered({x*8.7f,3,0},{x*3.9f,3,-10},.65f,.65f,paint(ward.paint.secondary));}
                rig.rounded({0,3.6f,1.3f},{5.5f,2.5f,5.5f},paint(ward.paint.trim));
                rig.rounded({0,5,1.3f},{2.4f,1.3f,2.4f},paint(ward.paint.accent));
            }
            rig.setAttachment(nullptr);
        }
    }
    rig.setBone(hero_motion::data::Head);
    float head=70+lift;
    const Kind headgear=headwear.value.kind;
    if(helmet&&hero_headwear::closed(headgear)){
        hero_headwear::drawClosed(rig,head,headwear,flash);
        rig.setSkeleton(nullptr);
        return;
    }
    if(hero_paint::headsLoaded&&hero_paint::atlas.id){
        rig.paintedHead({0,-.4f,head+1.3f},flash,helmet);
        if(helmet){
            if(hero_headwear::hood(headgear))hero_headwear::drawHood(rig,head,headwear,flash);
            else hero_headwear::drawOpen(rig,head,headwear,flash);
        }
        rig.setSkeleton(nullptr);
        return;
    }
    rig.rounded({0,0,head},{17,16,20},skin,flash?-1:0);
    for(float side:{-1.f,1.f}){
        rig.rounded({side*8.2f,-.1f,head-.8f},{2.8f,3.5f,5.3f},skin);
        if(!hero_paint::atlas.id){
        rig.rounded({side*4,7.7f,head+1.6f},{3.2f,1.6f,1.7f},rgb(235,229,208));
        rig.rounded({side*4,8.6f,head+1.6f},{1.4f,1,1.5f},Ink);
        rig.tapered({side*2.3f,8,head+4},{side*5.8f,7,head+4.4f},.7f,.7f,shade(leather,.7f));
        rig.rounded({side*4.8f,7,head-2},{4,2.5f,3},skinLight);
        }
    }
    if(!hero_paint::atlas.id){
    rig.rounded({0,8.1f,head-1},{3.4f,4,4.5f},skinLight);
    rig.tapered({-2.3f,8.3f,head-5},{2.3f,8.3f,head-5},.65f,.65f,rgb(134,88,78));
    rig.rounded({0,6.5f,head-8},{9,3,2.5f},shade(skin,.82f));
    }
    if(helmet&&hero_headwear::hood(headgear)){
        hero_headwear::drawHood(rig,head,headwear,flash);
        rig.setSkeleton(nullptr);
        return;
    }
    if(helmet){
        hero_headwear::drawOpen(rig,head,headwear,flash);
    }else{
        const Color hair=flash?Text:hero_paint::HairColor;
        rig.rounded({-.85f,-3.45f,head+4.2f},{19.5f,18,17.6f},hair,flash?-1:1,false,flash?-1:2);
        rig.rounded({-5.4f,3.6f,head+6.4f},{6.8f,8.1f,5.4f},hair,flash?-1:1);
    }
    rig.setSkeleton(nullptr);
}
