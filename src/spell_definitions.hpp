#pragma once
#include <array>
namespace ember {
// Append new IDs: selections and ownership bits are stored in player saves.
enum class Spell {None,Fireball,IceShard,LightningOrb,FireRain,StoneSkin,Fury,Count};
inline constexpr unsigned AllSpells=(1u<<(int(Spell::Count)-1))-1u;
inline constexpr int RainWaves=4;
inline constexpr double RainFirstHit=.50,RainInterval=.60;
inline constexpr double rainHitTime(int wave){return RainFirstHit+wave*RainInterval;}
inline constexpr float EnchantmentBonus=.20f;
inline constexpr double EnchantmentDuration=15;
struct SpellDefinition {
    const char* name;const char* description;int price;float mana,cooldown,speed,range,radius,multiplier,impactLife;
};
inline constexpr std::array<SpellDefinition,int(Spell::Count)-1> Spells={{
    {"Kula ognia","Płomień wybucha przy kontakcie i parzy pobliskich wrogów.",600,10,.8f,8,8,1.05f,1,.35f},
    {"Sopel lodu","Szybki lodowy grot rozpryskuje się w ostrych kryształach.",1500,20,1.8f,11,9,.55f,1.7f,.55f},
    {"Kulisty piorun","Potężna kula burzy razi przeciwników wokół miejsca trafienia.",3000,35,3.5f,6.5f,9,1.5f,3,.7f},
    {"Ognisty deszcz","Cztery fale ognia spadają na wskazane miejsce.",5200,55,10,0,10,3.2f,6,.45f},
    {"Kamienna Skóra","Wzmacnia pancerz noszony przez bohatera.",3600,30,45,0,0,0,0,0},
    {"Furia","Wzmacnia trafienia bronią i strzałami.",4200,35,45,0,0,0,0,0}
}};
inline constexpr bool validSpell(Spell spell){return spell>=Spell::Fireball&&spell<Spell::Count;}
inline constexpr const SpellDefinition& spellDefinition(Spell spell){return Spells[validSpell(spell)?int(spell)-1:0];}
inline constexpr bool projectileSpell(Spell spell){return spell>=Spell::Fireball&&spell<=Spell::LightningOrb;}
inline constexpr bool selfSpell(Spell spell){return spell==Spell::StoneSkin||spell==Spell::Fury;}
inline constexpr double RainEnd=rainHitTime(RainWaves-1)+spellDefinition(Spell::FireRain).impactLife;
inline constexpr unsigned spellBit(Spell spell){return validSpell(spell)?1u<<(int(spell)-1):0;}
enum class LearnSpellResult {Success,Unavailable,AlreadyKnown,NotEnoughGold,Invalid};
inline const char* learnSpellMessage(LearnSpellResult result){switch(result){
    case LearnSpellResult::Success:return "Lekcja ukończona. Zaklęcie zapisano w twojej księdze.";
    case LearnSpellResult::Unavailable:return "Po pokonaniu Kamiennego Strażnika porozmawiaj z Eldrinem w wieży.";
    case LearnSpellResult::AlreadyKnown:return "Znasz już to zaklęcie. Eldrin nie pobierze złota ponownie.";
    case LearnSpellResult::NotEnoughGold:return "Brakuje ci złota na tę lekcję.";
    case LearnSpellResult::Invalid:return "Wybierz jedno z zaklęć Eldrina.";
}return "";}
}
