#pragma once
#include <algorithm>

namespace ember {
constexpr int ForestEnemyTypeCount=8,ForestPropTypeCount=7,LegacyEnemyTypeCount=12,LegacyPropTypeCount=14;
constexpr int StoneGuardianType=3;
constexpr int CopperScarabType=9,SandCobraType=10;
constexpr int VolcanoFirstType=12,VolcanoBossType=18;
inline constexpr float LargeBossMeleeReach=2.15f,VarkhorFissureReach=1.35f;
inline constexpr float VarkhorFirstFissure=.95f,VarkhorEruptionGesture=1.37f;
constexpr int SlagCrawlerType=VolcanoFirstType,LavaSalamanderType=13,FireImpType=14,EmberDrakeType=17;
constexpr int AshWraithType=15,ObsidianSentinelType=16;
inline constexpr float SentinelArtScale=1.30f;
constexpr int SporekinType=19,DuneEyeType=20,CinderhornType=21;
constexpr int DuneJackalType=22,GlassReaperType=23;
constexpr int PeatToad=24,MarshLeech=25,MarshLight=26,BellKeeper=27;
// Preserve the two resident slots in existing fifth-realm saves and developer summons.
constexpr int SlateIbex=28,EclipseMoth=29,CopperOwl=30,FrostLynx=31,ShardHedgehog=32,EnemyTypeCount=33;
constexpr bool highlandBeast(int type){return type==FrostLynx||type==ShardHedgehog;}
constexpr bool ridgeResident(int type){return type==SlateIbex||type==EclipseMoth||highlandBeast(type);}
inline constexpr float PeatToadHopCycle=60.f;
inline constexpr float MarshLeechCrawlCycle=34.f,MarshLeechVisualHeight=50.f;
inline constexpr float BellKeeperWalkCycle=83.f,BellKeeperTurnRate=2.8f;
constexpr bool marshEnemy(int type){return type>=PeatToad&&type<=BellKeeper;}
constexpr int marshMotionFamily(int type){return type==PeatToad?0:type==MarshLeech?10:type==MarshLight?15:type==BellKeeper?7:type;};
constexpr bool newDesertEnemy(int type){return type==DuneJackalType||type==GlassReaperType;}
constexpr bool smoothEnemyTurn(int type){
 return type==SporekinType||type==SlagCrawlerType||type==LavaSalamanderType||type==EmberDrakeType||type==FireImpType||type==AshWraithType||
        type==VolcanoBossType||type==ObsidianSentinelType||type==CinderhornType||ridgeResident(type)||type==CopperOwl||newDesertEnemy(type)||marshEnemy(type);
}
constexpr int ForestDecorationStart=18,DesertDecorationStart=23,VolcanoDecorationStart=28;
constexpr int DecorationsPerRealm=5,VolcanoLandmarkCount=4;
constexpr int VolcanoLandmarkStart=VolcanoDecorationStart+DecorationsPerRealm;
constexpr int MarshPropStart=VolcanoLandmarkStart+VolcanoLandmarkCount;
constexpr int MarshFishingHut=MarshPropStart+2;
constexpr int MarshSilentBell=MarshPropStart+3;
constexpr int MarshFerryBoat=MarshPropStart+4;
constexpr int MarshFishTrap=MarshPropStart+8,MarshPeatCart=MarshPropStart+9;
constexpr int MarshCausewayLantern=MarshPropStart+10,MarshSluice=MarshPropStart+11,RidgePropStart=MarshSluice+1;
constexpr int RidgeRefuge=RidgePropStart,RidgeDome=RidgePropStart+1,RidgePine=RidgePropStart+2,
 RidgeMirror=RidgePropStart+3,RidgeSchist=RidgePropStart+4,RidgeGate=RidgePropStart+5,RidgeCairn=RidgePropStart+6,RidgeJuniper=RidgePropStart+7,RidgeMeridian=RidgePropStart+8,PropTypeCount=RidgeMeridian+1;
inline constexpr bool volcanoLandmark(int type){return type>=VolcanoLandmarkStart&&type<MarshPropStart;}
inline constexpr bool volcanoSceneryProp(int type){return type>=LegacyPropTypeCount&&type<ForestDecorationStart;}
constexpr int RegionalEnemyTypeCount=CinderhornType-SporekinType+1;
inline constexpr bool regionalEnemy(int type){return type>=SporekinType&&type<=GlassReaperType;}
constexpr float RegionalEnemyFallTime=.48f;
enum class WorldLocation {Forest,MageTower,Desert,Volcano,Swamp,Ridge};
enum class DamageType { Physical, Magic };
struct EnemyInfo {
    const char* name;
    const char* kind;
    WorldLocation realm;
    float health,speed;
    int attack,defense;
    int magicDefense=0;
    DamageType attackType=DamageType::Physical;
    float radius=.48f;
    int experience=25;
    float cooldown=1.2f,visualHeight=86,attackReach=1.25f;
};
inline const EnemyInfo& enemyInfo(int type) {
    static constexpr EnemyInfo entries[]={
        {"Szlam","Śluzowiec",WorldLocation::Forest,36,1.85f,9,0,0,DamageType::Physical,.48f,25,1.2f,45},
        {"Wilk","Bestia",WorldLocation::Forest,55,2.6f,12,1,0,DamageType::Physical,.8f,35,1.2f,76},
        {"Szkielet","Nieumarły",WorldLocation::Forest,80,1.85f,15,4,0,DamageType::Physical,.46f,45,1.2f,86},
        {"Kamienny Strażnik","Konstrukt · boss",WorldLocation::Forest,240,1.35f,23,8,6,DamageType::Magic,.84f,120,1.5f,126},
        {"Dzik","Bestia",WorldLocation::Forest,86,2.25f,16,4,1,DamageType::Physical,.8f,42,1.25f,69},
        {"Leśny pająk","Jadowita bestia",WorldLocation::Forest,53,2.8f,13,1,3,DamageType::Magic,.86f,38,1.1f,55},
        {"Leśny rozbójnik","Człowiek",WorldLocation::Forest,101,1.85f,18,4,3,DamageType::Physical,.48f,55,1.1f,92},
        {"Ożywione drzewo","Duch kniei",WorldLocation::Forest,112,1.45f,19,6,4,DamageType::Physical,.94f,65,1.6f,164},
        {"Skorpion bursztynowy","Pustynny pajęczak",WorldLocation::Desert,122,2.35f,20,5,5,DamageType::Magic,.85f,48,1.35f,93},
        {"Skarabeusz miedziany","Pustynny owad",WorldLocation::Desert,138,2.1f,22,9,4,DamageType::Physical,.72f,52,1.2f,67},
        {"Kobra piaskowa","Pustynny gad",WorldLocation::Desert,132,2.7f,22,4,7,DamageType::Magic,.64f,56,1.35f,112},
        {"Żywa Wydma","Duch piasku · boss",WorldLocation::Desert,530,1.45f,34,12,9,DamageType::Magic,1.45f,220,1.8f,190},
        {"Żużlowy pełzacz","Pancernik kaldery",WorldLocation::Volcano,189,1.9f,29,12,7,DamageType::Physical,.68f,72,1.4f,66},
        {"Salamandra lawowa","Ognisty gad",WorldLocation::Volcano,171,2.9f,27,7,10,DamageType::Magic,.68f,76,1.3f,70},
        {"Ognisty chochlik","Demon żaru",WorldLocation::Volcano,168,2.35f,27,6,12,DamageType::Magic,.46f,82,2.1f,119},
        {"Popielny upiór","Duch pogorzeliska",WorldLocation::Volcano,202,1.75f,29,7,15,DamageType::Magic,.5f,90,2.5f,129},
        {"Obsydianowy wojownik","Strażnik kuźni",WorldLocation::Volcano,221,1.65f,34,15,9,DamageType::Physical,.62f,100,1.55f,109*SentinelArtScale},
        {"Żarowy drak","Skrzydlata bestia",WorldLocation::Volcano,200,2.65f,30,9,12,DamageType::Magic,.83f,96,1.35f,126},
        {"Varkhor, Serce Kaldery","Władca wulkanu · boss",WorldLocation::Volcano,800,1.3f,44,17,14,DamageType::Magic,1.3f,390,1.85f,205},
        {"Zarodnik kniei","Zarodnikowiec",WorldLocation::Forest,61,2.2f,13,1,4,DamageType::Magic,.55f,39,1.45f,92,1.45f},
        {"Oko Wydm","Konstrukt piaskowca",WorldLocation::Desert,148,1.65f,24,7,9,DamageType::Magic,.64f,62,1.7f,112,2.05f},
        {"Rogacz Żaru","Bestia wulkaniczna",WorldLocation::Volcano,214,1.95f,33,13,10,DamageType::Physical,.75f,95,1.65f,145,1.55f},
        {"Szakal wydmowy","Bestia pustyni",WorldLocation::Desert,124,2.65f,20,5,4,DamageType::Physical,.64f,57,1.35f,82,1.60f},
        {"Szklany żniwiarz","Widmo mirażu",WorldLocation::Desert,159,1.78f,26,10,7,DamageType::Physical,.54f,76,1.55f,115,1.95f},
        {"Ropucha torfowa","Płaz mokradeł",WorldLocation::Swamp,270,2.15f,41,16,12,DamageType::Physical,.76f,111,1.45f,66,1.5f},
        {"Pijawka denna","Pasożyt moczarów",WorldLocation::Swamp,237,2.05f,40,12,10,DamageType::Physical,.57f,104,1.02f,MarshLeechVisualHeight,1.35f},
        {"Błędnik trzcinowy","Bagienny ognik",WorldLocation::Swamp,291,2.05f,43,11,21,DamageType::Magic,.49f,120,2.1f,97,3.6f},
        {"Dzwonnik Topieli","Strażnik dzwonnicy · boss",WorldLocation::Swamp,1040,1.38f,55,21,18,DamageType::Magic,1.2f,500,1.9f,175,1.72f},
        {"Kozioróg łupkowy","Rogata bestia grani",WorldLocation::Ridge,340,2.45f,49,22,17,DamageType::Physical,.8f,140,1.3f,107,1.55f},
        {"Ćma zaćmieniowa","Ćma księżycowa",WorldLocation::Ridge,394,2.12f,48,18,25,DamageType::Magic,.49f,155,1.55f,102,1.55f},
        {"Miedziana Sowa","Strażniczka obserwatorium · boss",WorldLocation::Ridge,1280,1.5f,68,35,32,DamageType::Physical,1.05f,660,1.7f,145,2.1f},
        {"Ryś szronny","Drapieżnik śnieżnych półek",WorldLocation::Ridge,367,2.92f,52,19,19,DamageType::Physical,.66f,150,1.2f,78,1.48f},
        {"Jeż odłamkowy","Bestia kryształowych piargów",WorldLocation::Ridge,376,1.84f,52,25,18,DamageType::Physical,.58f,162,1.4f,62,1.32f}
    };
    static_assert(sizeof(entries)/sizeof(entries[0])==EnemyTypeCount);
    return entries[std::clamp(type,0,EnemyTypeCount-1)];
}
inline float enemySpeed(int type){return enemyInfo(type).speed;}
inline float damageAfterArmor(float amount,float defense){return std::max(2.f,amount-defense*.45f);}
inline float encounterRating(int type){
 const auto& e=enemyInfo(type);
 // HP against equal physical and magical 40-power hits, plus burst and sustained attack.
 constexpr float hit=40;
 const float endurance=.5f*e.health*(hit/damageAfterArmor(hit,e.defense)+hit/damageAfterArmor(hit,e.magicDefense));
 return endurance+2.f*e.attack+1.5f*e.attack/e.cooldown;
}
struct PropInfo {const char* name;const char* kind;};
inline const PropInfo& propInfo(int type) {
    static constexpr PropInfo entries[]={
        {"Sosna","Drzewo iglaste"},
        {"Omszała skała","Skała"},
        {"Leśny krzew","Roślinność"},
        {"Kamienna kolumna","Ruina · budowla"},
        {"Brzoza","Drzewo liściaste"},
        {"Dąb","Drzewo liściaste"},
        {"Leśne grzyby","Grzyby"},
        {"Kaktus świecznikowy","Kaktus"},{"Opuncja kwitnąca","Kaktus"},
        {"Warstwowy piaskowiec","Skała pustynna"},{"Obelisk Słońca","Ruina pustynna"},
        {"Suchy krzew","Roślinność pustynna"},{"Palma oazy","Drzewo pustynne"},{"Brama Eldrina","Portal do wieży"},
        {"Bazaltowe formacje","Skała wulkaniczna"},{"Zwęglone pogorzelisko","Pogorzelisko"},
        {"Siarkowy wyziew","Wulkaniczny wyziew"},{"Obsydianowe formacje","Skała wulkaniczna"},
        {"Omszała kłoda","Martwe drewno"},{"Kępa paproci","Leśne runo"},
        {"Łuk opleciony bluszczem","Ruina · budowla"},{"Spróchniały pień","Martwe drewno"},{"Krzew jarzębiny","Roślinność"},
        {"Zagrzebane amfory","Ślad dawnej osady"},{"Żebra pustynnej bestii","Szczątki"},
        {"Rozeta agawy","Roślinność pustynna"},{"Płyta Słońca","Ruina pustynna"},{"Porzucony wóz","Ślad karawany"},
        {"Kryształy żaru","Skała wulkaniczna"},{"Zwęglone drzewko","Martwe drewno"},
        {"Skorupa siarki","Naciek wulkaniczny"},{"Kowadło obsydianowej kuźni","Ruina kuźni"},{"Pęknięta brama bazaltowa","Ruina · budowla"},
        {"Lawa poduszkowa","Skała wulkaniczna"},{"Zastygła kaskada","Zastygła lawa"},
        {"Skamieniały pancerz","Skamieniałość"},{"Latarnia górnicza","Ślad dawnej kopalni"},
        {"Wierzba rosochata","Drzewo mokradeł"},{"Pałka wodna","Roślinność szuwarowa"},
        {"Chata na palach","Zatopiona osada"},{"Niemy dzwon","Ruina dzwonnicy"},
        {"Łódź przewoźnika","Przystań"},{"Suszarnia sieci","Sprzęt rybacki"},
        {"Koło dawnego młyna","Ruina młyna"},{"Kapliczka wotywna","Miejsce pamięci"},
        {"Wiklinowy więcierz","Pułapka rybacka"},{"Wózek torfiarza","Wózek do przewozu torfu"},
        {"Latarnia groblowa","Oświetlenie szlaku"},{"Stary upust","Budowla przy młynie"},
        {"Schronisko graniowe","Dawna stacja astronomów"},{"Obserwatorium Zaćmienia","Kopuła heliografu"},
        {"Sosna wiatrowa","Kosodrzewina na łupku"},{"Zwierciadło słoneczne","Obrotowy heliostat"},
        {"Skała łupkowa","Skała graniowa"},{"Brama słoneczna","Rozłupany dysk słońca"},
        {"Kopiec szlakowy","Znak wędrowców"},{"Jałowiec graniowy","Zarośla wysokogórskie"},{"Południk astronomów","Instrument pomiarowy"}
    };
    static_assert(sizeof(entries)/sizeof(entries[0])==PropTypeCount);
    return entries[std::clamp(type,0,PropTypeCount-1)];
}
inline bool treeProp(int type){return type==0||type==4||type==5||type==12;}
inline float propRadius(int type){
    static constexpr float decorations[]={.65f,.32f,.74f,.49f,.35f,.42f,.60f,.32f,.54f,.75f,.56f,.49f,.46f,.59f,.73f,
                                          .78f,.91f,.69f,.34f,.68f,.25f,1.85f,1.2f,.67f,.54f,.79f,.45f,.47f,.83f,.43f,1.17f,1.7f,2.25f,.54f,.56f,.58f,.78f,.48f,.36f,.42f};
    static_assert(sizeof(decorations)/sizeof(*decorations)==PropTypeCount-ForestDecorationStart);
    if(type>=ForestDecorationStart&&type<PropTypeCount)return decorations[type-ForestDecorationStart];
    return type==14?.82f:type==15?.45f:type==16?.75f:type==17?.62f:type==13?.78f:type==9?.65f:type==7||type==8?.58f:type==11?.28f:treeProp(type)?.52f:type==6?.27f:.4f;
}
}

namespace ember { inline bool enemyBoss(int type){return type==StoneGuardianType||type==11||type==VolcanoBossType||type==BellKeeper||type==CopperOwl;} }
