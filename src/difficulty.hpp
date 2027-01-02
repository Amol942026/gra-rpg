#pragma once
#include <algorithm>
#include <cmath>

namespace ember {
// Stable save identifiers. The expedition, not the current map, owns the choice.
enum class Difficulty { Easy, Normal, Hard };

struct DifficultyRules {
 const char* name;
 int healthPercent,damagePercent,defensePercent,rarePercent;
 float health(float base)const{return std::round(base*healthPercent/100.f);}
 float damage(float amount)const{return amount*(damagePercent*.01f);}
 int defense(int base)const{
  // Round the modifier away from zero so the first Caldera enemies still
  // outlast the strongest ordinary desert enemy under the same damage.
  // -1 is a small vulnerability (0.45 extra damage), never a multiplier.
  if(defensePercent==100)return base;
  const int change=std::max(1,(base*std::abs(defensePercent-100)+99)/100);
  return base+(defensePercent>100?change:-change);
 }
 constexpr int rareChance(int base)const{return (base*rarePercent+50)/100;}
};
inline constexpr DifficultyRules difficultyRules(Difficulty choice){
 switch(choice){
  case Difficulty::Easy: return {"Łatwy",80,80,80,120};
  case Difficulty::Hard: return {"Trudny",125,120,120,80};
  default: return {"Normalny",100,100,100,100};
 }
}
}
