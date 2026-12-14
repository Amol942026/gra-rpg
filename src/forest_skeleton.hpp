#pragma once
// The living actor and the settled corpse share the same landmarks and paint.
// Local coordinates follow the original walk, melee and collapse tracks.
namespace skeleton_art {
struct Bones {
    Rig& r;
    bool flash;
    float life;
    const Color ivory{210,198,161,255},ochre{143,112,74,255},shadow{71,55,43,255};
    const Color iron{75,84,86,255},bronze{170,112,53,255},hide{80,48,33,255};
    const Color cloth{43,81,80,255},cavity{31,27,28,255};
    Color color(Color c)const{return flash?Text:c;}
    int paint(int n)const{return flash?-1:n;}
    void bone(P3 p,P3 size){surface(r,p,size,ivory,creature_paint::OldBone,flash);}
    void plate(P3 p,P3 size){surface(r,p,size,iron,creature_paint::OldIron,flash);}
    void bulb(P3 p,P3 size,Color c){r.rounded(p,size,color(c));}
    void bar(P3 a,P3 b,float w,float d,Color c,float taper=1){r.tapered(a,b,w,d,color(c),taper);}
    // The shafts narrow towards the middle, widening again at the joint.
    void shaft(P3 a,P3 b,float w){
        const P3 mid=a+(b-a)*.53f;
        const int cell=paint(creature_paint::OldBone);
        r.tapered(a,mid,w,w*.91f,color(ivory),.70f,cell);
        r.tapered(mid,b,.70f*w,.64f*w,color(ivory),1.26f,cell);
    }
    void skull(P3 o,float open){
        const auto p=[&](float x,float y,float z){return o+P3{x,y,z};};
        bone(p(0,-1.4f,1.35f),{19.4f,17.4f,17.3f});
        bone(p(0,3.8f,1.15f),{17.2f,11.4f,13.8f});
        bulb(p(0,5.75f,-5.95f-open*.30f),{12.2f,6.1f,4.7f},cavity);
        bone(p(0,6.3f,-8.4f-open),{10.5f,5.8f,3.65f});
        for(float s:{-1.f,1.f}){
            // Under-cut temples and cheek bones leave a shadow behind the jaw.
            bulb(p(s*7.11f,2.8f,-2.09f),{2.55f,5.88f,5.15f},shadow);
            bar(p(s*7.4f,1.1f,-3.85f),p(s*4.4f,5.65f,-8.22f-open),2.52f,2.66f,ivory,.82f);
            bulb(p(s*4.33f,7.53f,.12f),{7.5f,4.32f,6.84f},shade(ochre,.58f));
            bulb(p(s*4.18f,8.22f,.04f),{6.5f,3.54f,5.33f},cavity);
            bar(p(s*1.04f,9.12f,2.45f),p(s*6.28f,7.19f,4.3f),2.07f,2.42f,ivory,1.16f);
            bar(p(s*6.1f,7.22f,4.35f),p(s*8.15f,4.55f,1.2f),2.85f,2.2f,ivory,.7f);
            bone(p(s*6.42f,6.91f,-2.72f),{4.27f,4.9f,2.99f});
            bar(p(s*6.35f,6.92f,-2.8f),p(s*3.1f,7.83f,-4.47f),2.44f,2.53f,ivory,.76f);
            if(life>.03f&&!flash){
                const Color ember=ColorLerp(cavity,rgb(246,126,37),life);
                bulb(p(s*4.01f,9.86f,-.05f),{2.63f,1.14f,1.95f},ember);
                bulb(p(s*3.9f,10.28f,.03f),{1.21f,.9f,1.25f},ColorLerp(ember,rgb(255,235,144),life));
            }
        }
        bone(p(0,7.8f,-3.66f),{8.8f,4.1f,4.4f});
        r.spike(p(0,9.94f,-3.8f),p(0,9.53f,.4f),3.7f,1.73f,color(cavity));
        for(int i=-2;i<=2;i++){
            const float edge=std::abs(i)*.27f;
            bar(p(i*1.84f,9.06f-edge,-4.54f),p(i*1.81f,9.32f-edge,(i==1?-5.7f:-6.39f)),1.54f,1.68f,ivory,.76f);
            if(i!=-2)bar(p(i*1.78f,8.34f-edge,-8-open),p(i*1.78f,8.9f-edge,-6.8f-open),1.55f,1.41f,ivory,.76f);
        }
        // Split across the frontal bone continues over the crown.
        r.tube({p(-4.6f,-.2f,8.95f),p(-2,1.7f,9.32f),p(-2.87f,3.82f,7.97f),
                p(-.98f,6.4f,6.49f),p(-1.78f,7.66f,5.2f)},.81f,.86f,color(shadow));
    }
    void leg(const grounded_gait::Leg& pose,float s,float hipZ){
        const P3 hip{s*6.8f,0,hipZ},knee{s*6.48f,pose.joint.forward,pose.joint.height};
        const P3 heel{s*6.84f,pose.forward,pose.height};
        shaft(hip,knee,4.7f);
        bone(knee,{5.5f,5.25f,4.73f});
        bulb(knee+P3{0,2.1f,.45f},{3.74f,1.9f,3.8f},shade(ivory,1.12f));
        shaft(knee+P3{-.55f*s,0,-1},heel,3.73f);
        // The narrow fibula remains separate from the shin.
        bar(knee+P3{2.1f*s,-.6f,-.95f},heel+P3{1.84f*s,-.15f,.23f},1.42f,1.51f,shade(ivory,.77f),.88f);
        if(s<0){
            const auto leg=knee-heel;
            bar(heel+leg*.16f,heel+leg*.39f,5.45f,4.1f,hide,1.03f);
            bar(heel+leg*.31f,heel+leg*.37f,5.7f,4.4f,bronze);
        }
        bone(heel+P3{0,0,-.8f},{5.9f,6.45f,5.0f});
        for(int i=-1;i<=1;i++){
            const P3 root=heel+P3{1.27f*i,1.4f,-.87f},tip=heel+P3{1.84f*i,6.2f-.54f*std::abs(i),-2.94f};
            bar(root,tip,1.94f,2.11f,ivory,.74f);
            bulb(tip,{1.71f,2.43f,1.48f},ivory);
        }
    }
    void pelvis(float z){
        bone({0,-1.7f,z+1},{9.5f,7.1f,7.9f});
        for(float s:{-1.f,1.f}){
            bone({s*6.45f,0,z+1},{8.9f,10.4f,8.2f});
            bulb({s*5.7f,4.52f,z-.21f},{4.32f,2.16f,3.2f},shadow);
            bar({s*8.15f,3.49f,z-.55f},{s*2.9f,5.3f,z-2.95f},2.12f,2.21f,ivory);
        }
        // Split teal strips hang off the old leather girdle.
        for(int i=-1;i<=1;i++){
            const float x=3.54f*i;
            const P3 start{x,6.12f,z+3.4f};
            const P3 end{x+i*.58f,7.4f,z-(i==0?10.3f:i<0?6.7f:4.65f)};
            bar(start,end,4.35f,1.72f,shade(cloth,1+.28f*i),.76f);
            r.spike(end,end+P3{.63f,.2f,-2.36f},3.29f,1.27f,color(shade(cloth,.83f)));
        }
        bar({0,.12f,z+1.57f},{0,.12f,z+5.33f},22.8f,15.2f,hide,.89f);
        bar({0,.1f,z+4.18f},{0,.1f,z+5.19f},21.8f,15.3f,shade(ochre,.93f));
        bulb({0,7.86f,z+3.22f},{6.67f,2.9f,5.13f},bronze);
        bulb({0,9.12f,z+3.22f},{3.69f,1.05f,2.81f},cavity);
        bulb({-.3f,9.62f,z+3.36f},{1.6f,.87f,1.62f},shade(bronze,1.46f));
        for(float s:{-1.f,1.f})bulb({s*6.73f,6.12f,z+3.45f},{1.49f,1.36f,1.48f},bronze);
    }
    void ribcage(float z,float lean){
        // Taper at both ends. The lower floating ribs leave a visible arch.
        constexpr float span[]{8.15f,10.23f,11.1f,10.24f,7.83f};
        for(int i=0;i<8;i++){
            const float f=lean*(i/7.f)-3.58f;
            bulb({0,f,z+4.4f+i*3.13f},{4.68f,5.02f,3.46f},shade(ivory,.86f));
            bar({0,f-.68f,z+4.54f+i*3.13f},{0,f-3.72f,z+3.8f+i*3.13f},2.8f,2.76f,ivory,.51f);
        }
        for(float s:{-1.f,1.f}){
            for(int j=0;j<5;j++){
                const float f=lean*(j+2)*.16f,h=z+8.8f+j*3.49f,w=span[j];
                const bool broken=(j==0||(s<0&&j==2));
                const P3 end=broken?P3{s*w*.53f,f+6.53f,h-2.37f}:P3{s*.93f,f+8.36f,h+.78f};
                r.tube({{s*1.53f,f-3.74f,h+.95f},{s*w*.66f,f-4.19f,h+1.27f},
                       {s*w*.95f,f-1.82f,h+.51f},{s*w,f+1.57f,h-.69f},
                       {s*w*.87f,f+4.54f,h-1.84f},{s*w*.69f,f+6.64f,h-1.97f},end},
                       1.94f,1.82f,color(shade(ivory,.81f+j*.047f)));
            }
            // Shoulder blades contour the upper back without filling the chest.
            bar({s*8.41f,lean*.81f-4.1f,z+22.9f},{s*6.34f,lean*.68f-5.22f,z+14.88f},
                7.59f,2.43f,shade(ivory,.8f),.37f);
            bar({0,lean+6.5f,z+23.4f},{s*13.4f,lean*.73f,z+22.5f},3.07f,2.86f,ivory,.72f);
        }
        bar({0,lean*.45f+8.2f,z+12.02f},{0,lean+8.1f,z+22.5f},1.98f,2.32f,ivory,1.83f);
        bar({0,lean-1.5f,z+22.5f},{0,lean,z+32.8f},5.48f,5.68f,shade(ivory,.8f),.71f);
        // A torn cloth collar and bronze brooch link the mantle to the ribs.
        bulb({0,lean,z+26.12f},{18.f,14.4f,5.45f},cloth);
        bar({-8.67f,lean+3.82f,z+26.4f},{3.5f,lean+6.72f,z+24.14f},3.8f,3.44f,shade(cloth,1.27f),.84f);
        bulb({-6.3f,lean+6.75f,z+24.36f},{4.16f,2.1f,4.53f},bronze);
        bulb({-6.3f,lean+7.61f,z+24.36f},{2.5f,1.22f,2.6f},shade(cloth,.72f));
    }
    void arm(float s,float z,float lean,const Motion& motion){
        const P3 shoulder{s*13.3f,lean*.73f,z+22};
        const float reach=(s>0?1:.43f)*motion.action.reach;
        const auto joints=sword_pose::solveArm({shoulder.r,shoulder.f,shoulder.z},
            {s*17,3+s*motion.gait.reach+reach,z+2+motion.action.rise},s);
        const P3 elbow=swordPoint(joints.elbow),hand=swordPoint(joints.hand),forearm=elbow-hand;
        bone(shoulder,{6.8f,6.65f,6.7f});
        shaft(shoulder,elbow,4.35f);
        bone(elbow,{4.57f,4.65f,4.82f});
        bar(elbow+P3{1.31f*s,0,0},hand+P3{.95f*s,0,0},2.12f,2.38f,ivory,.74f);
        bar(elbow-P3{1.1f*s,0,0},hand-P3{1.32f*s,0,0},1.66f,1.98f,shade(ivory,.84f),1.1f);
        bar(hand+forearm*.11f,hand+forearm*.38f,5.46f,5.36f,hide,1.08f);
        bar(hand+forearm*.33f,hand+forearm*.4f,6.12f,5.89f,bronze);
        bone(hand,{5.43f,4.79f,5.39f});
        for(int i=0;i<4;i++){
            P3 n=hand+P3{(i-1.5f)*1.23f,1.66f,-.89f};
            bar(n,n+P3{s*.33f,s<0?1.12f:.57f,(s<0?-3.41f:-1.85f)+std::abs(i-1)*.32f},1.34f,1.52f,ivory,.72f);
        }
        if(s<0){
            // A single dented, riveted pauldron leaves the ribcage exposed.
            plate(shoulder+P3{-.55f,0,1.7f},{13.52f,15.82f,11.44f});
            bar(shoulder+P3{-.52f,0,-.55f},shoulder+P3{-.5f,0,.79f},14.35f,16.75f,bronze,.98f);
            for(float angle:{-.79f,0.f,.79f,1.58f,2.37f,3.16f}){
                const P3 stud=shoulder+P3{-.6f-6.46f*std::sin(angle),7.42f*std::cos(angle),2.87f};
                bulb(stud,{1.9f,1.94f,1.87f},shade(bronze,1.36f));
            }
        }else{
            const P3 blade=swordPoint(sword_pose::blade(-motion.action.reach*.032f,1.30f-motion.action.reach*.074f));
            const P3 guard=hand+blade*.15f;
            bar(hand-blade*.1f,guard,2.66f,2.68f,hide);
            bulb(hand-blade*.11f,{3.28f,3.4f,3.25f},bronze);
            bar(guard-P3{5.34f,0,0},guard+P3{5.34f,0,0},2.04f,1.96f,bronze);
            r.tapered(guard,hand+blade,4.73f,2.14f,color(iron),.18f,paint(creature_paint::OldIron));
            bar(guard+P3{1.64f,.38f,0},hand+blade+P3{.21f,.1f,0},1.16f,1.04f,rgb(187,194,176),.34f);
        }
    }
};
}
inline void skeleton(Rig& r,const AnimationState& s,float walk,float hit,bool flash,float vitality=1){
    r.setEdgeCoverage();
    const auto m=motion(forest_motion::skeleton,s,walk,hit,.37f);
    const auto gait=grounded_gait::fromStanding(s,walk,forest_gait::Skeleton,-std::abs(m.action.squash)*16);
    const float z=gait.hip+m.gait.rise,lean=m.gait.lean+m.action.lean;
    skeleton_art::Bones model{r,flash,std::clamp(vitality,0.f,1.f)};
    for(float side:{-1.f,1.f})model.leg(gait.legs[side>0],side,gait.hip);
    model.pelvis(gait.hip);
    model.ribcage(z,lean);
    for(float side:{-1.f,1.f})model.arm(side,z,lean,m);
    model.skull({m.gait.twist*.5f,lean,z+36.75f+m.action.rise*.12f},std::max(0.f,m.action.rise)*.22f);
}
