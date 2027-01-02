#pragma once

// Keep the cast and the ground shadow pass on the same foot pivots.
struct ChamberCast {
    Vector2 hero{510,532},mage{930,505};
    float heroSize=2.5f,mageSize=2.7f;
    AnimationState pose{};
    explicit ChamberCast(float t){
        pose.direction=Direction::E;
        pose.idleTime=t;
        if(intro.chamber()){mageSize=1.94f;return;}
        if(!towerStory.finale())return;
        hero={462,511};mage={975,511};
        heroSize=3.12f;mageSize=2.53f;
        pose.motionInitialized=true;
        pose.swordStow=1;
        pose.facingInitialized=true;
        const auto turn=[&](size_t line){
            if(towerStory.line!=line)return towerStory.line>line?1.f:0.f;
            return storyEase(towerStory.age/.83f);
        };
        pose.facingAngle=pose.targetAngle=.15f-.96f*(turn(dawn_finale::Window)-turn(dawn_finale::Return));
    }
};
