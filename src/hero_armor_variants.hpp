#pragma once

// Worn surfaces share the hero's torso and arm transforms.
namespace hero_armor_variants {
struct Finish {Color shell,cloth,trim,accent;int cell;};
struct Cut {float width,depth,shoulder;};
inline constexpr std::array<Cut,AdditionalArmorCount> cuts{{
 {24,18,9}, {25,20,12}, {29,22,13}, {26,20,11}, {27,21,13},
 {28,22,13}, {26,20,11}, {29,22,14}, {28,22,14}, {29,23,14}
}};

inline void seam(Rig& rig,P3 a,P3 b,float width,Color color){
    rig.tapered(a,b,width,width,color);
}
inline int fabric(Kind kind){
    using namespace hero_paint;
    switch(kind){
        case Kind::Armor:case Kind::GuardianArmor:return Fluted;
        case Kind::BoarArmor:case Kind::BanditJack:case Kind::AshBrigandine:return Quilt;
        case Kind::GroveBarkArmor:return Veined;
        case Kind::ScarabArmor:case Kind::ScorpionCarapace:case Kind::CobraCloak:return Scutes;
        case Kind::BoneArmor:case Kind::RiftCarapace:return Chevrons;
        case Kind::SunwardCuirass:return Sunburst;
        case Kind::DuneLamellar:case Kind::CinderhornMail:return Lamellar;
        case Kind::SporeHarness:return Leaves;
        case Kind::ObsidianPlate:return Facets;
        case Kind::WolfCloak:return Pelt;
        default:return Weave;
    }
}
// One continuous strip per joint. Positive drop gives a pointed lower edge
// at the centre, so each lip casts a narrow dark line over the next plate.
struct Edge {
    P3 center;
    float width,depth,drop=0;
    P3 at(P3 n) const {
        return center+P3{width*n.r,depth*n.f,-drop*(1-std::abs(n.r))};
    }
};
inline void strip(Rig& rig,Edge bottom,Edge top,Color color,int cell=-1,float lower=1,float upper=0){
    constexpr int count=16;
    const auto& ring=Rig::unitSphere<count,2>()[1];
    const float slope=std::clamp((bottom.width-top.width)/std::max(.65f,top.center.z-bottom.center.z),-.62f,.9f);
    auto lit=[&](P3 n){return shade(color,rig.surfaceLight({n.r,n.f,slope}));};
    for(int i=0;i<count;i++){
        const auto a=ring[i],b=ring[(i+1)%count];
        Color ca=lit(a),cb=lit(b);
        rig.attireQuad(bottom.at(a),bottom.at(b),top.at(b),top.at(a),ca,cb,cb,ca,
                       cell,.5f+.5f*a.r,lower,.5f+.5f*b.r,upper,
                       bottom.width>0?1.f:0.f,top.width>0?1.f:0.f);
    }
}
inline void piping(Rig& rig,Edge edge,Color rim,float height){
    Edge lip=edge,top=edge;
    lip.center.z+=height*.35f;lip.width+=.25f;lip.depth+=.25f;
    top.center.z+=height;
    strip(rig,edge,lip,shade(rim,.46f));
    strip(rig,lip,top,shade(rim,1.26f));
}
inline void badge(Rig& rig,P3 pivot,float w,float h,const Finish& f){
    const P3 r{w,0,0},z{0,0,h};
    const P3 a=pivot+z,b=pivot+r,c=pivot-z,d=pivot-r;
    const P3 tip=pivot+P3{0,1.1f,0};
    rig.face(a,b,c,d,shade(f.trim,1.22f));
    const auto inset=[&](P3 p){return p*.70f+tip*.30f;};
    rig.face(inset(a),inset(b),tip,tip,shade(f.accent,1.15f));
    rig.face(inset(b),inset(c),tip,tip,shade(f.accent,.56f));
    rig.face(inset(c),inset(d),tip,tip,shade(f.accent,.79f));
    rig.face(inset(d),inset(a),tip,tip,ColorLerp(f.accent,WHITE,.49f));
}
inline void torso(Rig& rig,Kind kind,const Finish& f){
    const auto cut=additionalArmor(kind)?cuts[int(kind)-FirstAdditionalArmor]:Cut{27.f,21.f,13.f};
    const bool soft=kind==Kind::BanditJack||kind==Kind::BoarArmor||kind==Kind::AshBrigandine;
    const bool robe=kind==Kind::SandRobe||kind==Kind::WebRobe||archetype(kind)==Kind::Cloak;
    const float w=robe?12.4f:cut.width*.5f,d=robe?9.0f:cut.depth*.5f;
    const int cell=f.cell;
    const Color rim=ColorLerp(f.trim,f.shell,.17f);
    const Edge waist{{0,0,32},10.6f,8.35f},rib{{0,0,41},w*.90f,d*.87f};
    const Edge chest{{0,0,49},w,d},shoulders{{0,0,55},w*.94f,d*.86f};
    const Edge collar{{0,0,59},8.3f,6.6f,1.3f};
    strip(rig,waist,rib,f.shell,cell,1,.72f);
    strip(rig,rib,chest,f.shell,cell,.72f,.41f);
    strip(rig,chest,shoulders,f.shell,cell,.41f,.15f);
    strip(rig,shoulders,collar,f.shell,cell,.15f,0);
    if(!robe){
        Edge gorget{{0,0,56.9f},w*.84f,d*.82f,1.6f};
        strip(rig,gorget,collar,shade(f.shell,.78f));
        piping(rig,gorget,rim,.95f);
    }
    if(!soft&&!robe){
        const int rows=kind==Kind::DuneLamellar||kind==Kind::BoneArmor||kind==Kind::ScorpionCarapace?3:2;
        for(int i=0;i<rows;i++){
            const float t=float(i)/rows;
            Edge lip{{0,0,35.6f+t*8},11.45f+(w-11)*.87f*t,9.12f+(d-8.4f)*t,1.55f+t};
            Edge bevel=lip;bevel.center.z+=8.f/rows+.9f;
            bevel.width-=.18f;bevel.depth-=.38f;
            strip(rig,lip,bevel,shade(f.shell,.82f+i*.08f),cell,.98f,.77f);
            piping(rig,lip,rim,.86f);
        }
    }
    // A fitted pair of closures on the outer ribs, clear of the pendant.
    for(float side:{-1.f,1.f}){
        P3 a{side*w*.67f,d*.65f,55},b{side*w*.77f,d*.68f,50},c{side*w*.71f,d*.64f,44};
        if(!robe){
            seam(rig,a,b,soft?2.45f:1.04f,soft?shade(f.cloth,.67f):rim);
            seam(rig,b,c,soft?1.9f:.84f,soft?shade(f.cloth,.75f):rim);
            const P3 offset{side*.20f,soft?1.12f:.55f,0};
            rig.rounded(b+offset,{1.9f,1.7f,1.9f},shade(f.trim,1.23f));
            rig.rounded(c+offset,{1.53f,1.45f,1.53f},rim);
        }
        if(kind==Kind::SporeHarness||kind==Kind::RiftCarapace){
            for(int j=0;j<3;j++){
                P3 inner{side*1.35f,d+.12f-j*.37f,48.5f-j*2.9f};
                P3 outer{side*(8.9f-j*.42f),d*.76f-j*.21f,52.4f-j*2.9f};
                rig.tapered(inner,outer,1.45f,1.25f,f.trim,.68f);
                if(kind==Kind::SporeHarness)rig.rounded(outer,{2.7f,2.1f,2.7f},f.accent);
            }
        }
    }
    if(kind==Kind::BanditJack||kind==Kind::BoarArmor){
        P3 buckle{-1,d+.32f,48};
        seam(rig,{-9,d*.64f,55},buckle,3.35f,f.cloth);
        seam(rig,buckle,{8,d*.65f,38},3.3f,f.cloth);
        badge(rig,buckle+P3{0,1.4f,0},2.1f,2.8f,f);
    }else if(!robe&&kind!=Kind::DuneLamellar&&kind!=Kind::AshBrigandine){
        badge(rig,{0,d+.24f,49},kind==Kind::SunwardCuirass?3.1f:2.1f,kind==Kind::RiftCarapace?4.6f:2.95f,f);
    }
}
// Each skirt panel rides its own thigh, so the two can separate on a long step.
inline void tasset(Rig& rig,Kind kind,P3 hip,P3 knee,const Finish& f){
    const bool soft=kind==Kind::BoarArmor||kind==Kind::BanditJack||kind==Kind::AshBrigandine;
    const P3 thigh=knee-hip;
    const Edge belt{hip+P3{0,.4f,.55f},5.65f,7.85f,.86f};
    const Edge seamEdge{hip+thigh*.29f,6.12f,7.4f,1.44f};
    const Edge hem{hip+thigh*(soft?.40f:.55f),6.02f,6.98f,1.74f};
    strip(rig,hem,seamEdge,shade(f.shell,.73f),f.cell,.93f,.62f);
    strip(rig,seamEdge,belt,shade(f.shell,.89f),f.cell,.62f,.35f);
    piping(rig,hem,ColorLerp(f.trim,f.shell,.30f),.92f);
    if(!soft)piping(rig,seamEdge,shade(f.trim,.73f),.77f);
}
inline void shoulder(Rig& rig,Kind kind,P3 pivot,float side,const Finish& f){
    const float width=additionalArmor(kind)?cuts[int(kind)-FirstAdditionalArmor].shoulder:kind==Kind::BoarArmor?11.2f:13.f;
    const P3 p=pivot+P3{side*.65f,.25f,1.8f};
    const bool soft=kind==Kind::BanditJack||kind==Kind::BoarArmor;
    const Color shell=kind==Kind::SporeHarness?f.trim:kind==Kind::AshBrigandine?f.cloth:f.shell;
    const int cell=f.cell;
    const float w=width*.51f,d=soft?6.6f:7.7f;
    const Edge base{p+P3{side*1.45f,0,-5.7f},w-.52f,d-.52f,1.2f};
    const Edge lip{p+P3{side*.82f,0,-2.62f},w+.22f,d,1.95f};
    const Edge ridge{p+P3{0,0,1.18f},w,d-.52f,.8f};
    const Edge crown{p+P3{-side*.78f,0,4.35f},w*.50f,d*.49f};
    const Edge tip{p+P3{-side*1.2f,0,4.93f},0,0};
    strip(rig,base,lip,shade(shell,.78f),cell,.99f,.64f);
    piping(rig,base,ColorLerp(f.trim,shell,.54f),.88f);
    strip(rig,lip,ridge,shell,cell,.88f,.52f);
    strip(rig,ridge,crown,shell,cell,.52f,.08f);
    strip(rig,crown,tip,shell,cell,.08f,0);
    piping(rig,lip,f.trim,1.22f);
    for(float facing:{-1.f,1.f})
        rig.rounded(p+P3{side*1.55f,facing*(d-.18f),-1.6f},{1.76f,1.6f,1.76f},shade(f.trim,1.33f));
    switch(kind){
    case Kind::SporeHarness:
        for(int i=0;i<3;i++){
            const P3 stalk=p+P3{side*(3.f+i*.9f),4.f-i*4,3.1f+i*.6f};
            rig.tapered(stalk,stalk+P3{side*1.2f,0,3.7f},2.4f,1.9f,f.shell);
            rig.rounded(stalk+P3{side*1.2f,0,4.4f},{5.7f,4.7f,2.7f},i==1?f.accent:f.trim);
        }
        break;
    case Kind::GroveBarkArmor:
        for(float fwd:{-1.f,1.f}){
            const P3 root=p+P3{side*3,fwd*3,2.5f};
            const P3 joint=root+P3{side*3,fwd*1.7f,3.6f};
            rig.tapered(root,joint,4.2f,3.1f,f.shell,.7f);
            rig.spike(joint,joint+P3{side*2,fwd*3.9f,3.8f},3.3f,2.3f,f.trim);
        }
        break;
    case Kind::ScorpionCarapace:
    case Kind::CinderhornMail: {
        const bool cinder=kind==Kind::CinderhornMail;
        const P3 root=p+P3{side*3,1,2.8f},bend=p+P3{side*7.1f,-1.7f,5.2f};
        const Color horn=cinder?f.accent:f.trim;
        rig.tapered(root,bend,5.f,3.6f,horn,.72f);
        rig.tapered(bend,p+P3{side*8.8f,cinder?-4.f:-6.f,cinder?10.f:7.7f},3.5f,1.9f,horn,.69f);
        rig.spike(p+P3{side*8.8f,cinder?-4.f:-6.f,cinder?10.f:7.7f},
                  p+P3{side*(cinder?8.6f:7.4f),cinder?-5.8f:-8.f,cinder?12.5f:10.f},2.2f,1.9f,horn);
        break;
    }
    case Kind::SunwardCuirass:
        for(int i=-1;i<=1;i++){
            const P3 root=p+P3{side*4.6f,i*4.0f,2.9f};
            rig.spike(root,root+P3{side*(5.2f-std::abs(i)),i*3.0f,7.4f-std::abs(i)*2.f},4.7f,2.8f,f.trim);
        }
        break;
    case Kind::ObsidianPlate:
    case Kind::RiftCarapace:
        for(int i=0;i<2;i++){
            const bool rift=kind==Kind::RiftCarapace;
            const P3 root=p+P3{side*(3.1f+i*2.f),3.f-i*7.f,2.4f};
            const P3 tip=root+P3{side*(4.4f+i),-1.f-i*3.f,6.1f+i*3.f};
            rig.spike(root,tip,rift?5.7f:6.8f,4.7f,shade(f.shell,1.28f));
            seam(rig,root+P3{0,.8f,1.8f},tip*.76f+root*.24f,.95f,rift?f.accent:f.trim);
        }
        break;
    default:break;
    }
}
inline void legacyCrest(Rig& rig,Kind kind,P3 p,float side,const Finish& f){
    if(kind==Kind::BoarArmor||kind==Kind::BoneArmor){
        const P3 root=p+P3{side*3,-1,2.4f},bend=root+P3{side*4.3f,1.3f,3.7f};
        rig.tapered(root,bend,4.9f,3.1f,f.trim,.70f);
        rig.spike(bend,bend+P3{side*1.1f,kind==Kind::BoarArmor?4.f:-4.f,3.4f},3.2f,2.4f,f.accent);
        return;
    }
    const bool stone=kind==Kind::GuardianArmor;
    const P3 root=p+P3{side*3.3f,0,2.9f};
    rig.form(root+P3{side*2.8f,0,1.1f},{7.6f,stone?13.f:10.f,6.2f},f.shell);
    rig.spike(root+P3{side*4.5f,-2,2},root+P3{side*8.4f,-4,stone?7.7f:5.f},5.f,4.5f,f.trim);
    if(stone)rig.form(root+P3{side*4.4f,1.3f,5.f},{4,3.7f,5.9f},f.accent);
}
}
