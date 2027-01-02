#pragma once
#include <algorithm>
#include <string>
#include <array>
#include "entity_info.hpp"
namespace ember {
enum class Kind { None,Sword,Axe,Helmet,Armor,Shield,Boots,Ring,Health,Mana,Crystal,Gold,
 WolfFang,WolfFur,BoarTusk,BoarHide,SpiderSilk,VenomSac,BoneShard,SlimeGel,AncientBark,ForestEssence,BanditBadge,RuneStone,Dagger,Cloak,Amulet,Mushroom,Bow,Arrow,DawnShard,ScorpionSting,ScarabShell,CobraScale,SandEssence,WolfKnife,WolfCloak,MoonBow,BoarArmor,TuskAxe,SilkBoots,VenomRing,WebCowl,BoneHelmet,CryptSword,BanditBow,BanditBoots,RootShield,GroveAmulet,GelAmulet,GuardianSword,GuardianArmor,GuardianHelmet,EchoRing,StingDagger,ScarabHelmet,ScarabArmor,CobraBoots,MirageBow,SunAmulet,DuneBlade,SandRobe,DuneShield,SlimeBlade,SlimeCowl,SlimeRing,WolfHood,WolfBoots,WolfHeartAmulet,BoneShield,BoneArmor,GraveBow,GuardianBoots,GuardianShield,GuardianAxe,BoarBoots,BoarShield,BoarHelm,SpiderDagger,WebRobe,NightSilkCloak,BanditSword,BanditHelm,OutlawRing,BarkHelm,RootBoots,GroveBow,ScorpionAxe,StingShield,AmberRing,ScarabBoots,ScarabAxe,ScarabRing,CobraCloak,ScaleShield,SerpentAmulet,DuneBoots,DuneHelmet,DawnBow,
 TrailFalchion,BirchBow,CopperHatchet,FlintDagger,DewSword,SunTrailSword,BasaltCleaver,GlassDagger,OasisBow,AshBow,
 BanditJack,SporeHarness,GroveBarkArmor,DuneLamellar,ScorpionCarapace,SunwardCuirass,
 AshBrigandine,CinderhornMail,ObsidianPlate,RiftCarapace,
 BriarSword,SporeDagger,OathAxe,ReedBow,MirageSword,SunDagger,AshHookAxe,CinderBow,EmberSword,RiftBow,
 Spear,BriarSpear,OasisSpear,BasaltSpear,DawnSpear,
 IronwoodRoundshield,SunwheelShield,ObsidianRoundshield,RivetedGreathelm,SunwardHelm,AshenVisor,
#define REGIONAL_ITEM(id,shape,rarity,power,name,description) id,
#include "regional_gear.inc"
#undef REGIONAL_ITEM
 ThornArrow,MoonArrow,PhoenixArrow,
 // Append only. The order follows the six columns of the trophy atlas.
 SlimePearl,GuardianCore,SporePod,DuneLens,JackalTail,ReaperGlass,
 DesertRose,SlagPlate,LavaScale,ImpHorn,WraithVeil,ObsidianMask,
 DrakeClaw,EmberAntler,VarkhorHeart,ToadSkin,LeechSucker,ReedLantern,
 SunkenBell,IbexHorn,MothWing,LynxTuft,CrystalQuills,OwlFeather,
 DawnHeart, // Complete DEV artefact, independent of the five campaign shards.
 SunPrimer,GroveCodex,LunarAtlas,EclipseTome,
 ScoutBoots,
 Count };
inline constexpr bool dawnArtifact(Kind k){return k==Kind::DawnShard||k==Kind::DawnHeart;}
constexpr int ItemKindCount=int(Kind::Count);
constexpr int FirstAdditionalArmor=int(Kind::BanditJack);
constexpr int FirstRealmWeapon=int(Kind::BriarSword);
constexpr int FirstSpear=int(Kind::Spear);
constexpr int FirstProtectiveGear=int(Kind::IronwoodRoundshield);
constexpr int AdditionalArmorCount=FirstRealmWeapon-FirstAdditionalArmor;
constexpr int RealmWeaponCount=FirstSpear-FirstRealmWeapon;
constexpr int SpearCount=FirstProtectiveGear-FirstSpear;
constexpr int FirstRegionalGear=int(Kind::AlderSword);
constexpr int ProtectiveGearCount=FirstRegionalGear-FirstProtectiveGear;
constexpr int FirstSpecialArrow=int(Kind::ThornArrow);
constexpr int FirstTrophyIcon=int(Kind::SlimePearl);
constexpr int TrophyIconCount=int(Kind::OwlFeather)+1-FirstTrophyIcon;
inline constexpr bool hasTrophyIcon(Kind k){return k>=Kind::SlimePearl&&k<=Kind::OwlFeather;}
// One distinct trophy per species. Reuse existing item IDs so old stacks
// of fangs, bones, etc. still merge with the new guaranteed drops.
inline constexpr Kind EnemyTrophies[]={
 Kind::SlimePearl,Kind::WolfFang,Kind::BoneShard,Kind::GuardianCore,
 Kind::BoarTusk,Kind::SpiderSilk,Kind::BanditBadge,Kind::AncientBark,
 Kind::ScorpionSting,Kind::ScarabShell,Kind::CobraScale,Kind::DesertRose,
 Kind::SlagPlate,Kind::LavaScale,Kind::ImpHorn,Kind::WraithVeil,
 Kind::ObsidianMask,Kind::DrakeClaw,Kind::VarkhorHeart,Kind::SporePod,
 Kind::DuneLens,Kind::EmberAntler,Kind::JackalTail,Kind::ReaperGlass,
 Kind::ToadSkin,Kind::LeechSucker,Kind::ReedLantern,Kind::SunkenBell,
 Kind::IbexHorn,Kind::MothWing,Kind::OwlFeather,Kind::LynxTuft,Kind::CrystalQuills
};
static_assert(std::size(EnemyTrophies)==EnemyTypeCount);
inline constexpr auto TrophyOwners=[]{
 std::array<int,ItemKindCount> owners{};
 for(int& owner:owners)owner=-1;
 for(int t=0;t<EnemyTypeCount;t++)owners[int(EnemyTrophies[t])]=t;
 return owners;
}();
inline constexpr int trophyOwner(Kind k){return k>Kind::None&&k<Kind::Count?TrophyOwners[int(k)]:-1;}
inline constexpr bool isTrophy(Kind k){return trophyOwner(k)>=0;}
static_assert([]{
 for(int t=0;t<EnemyTypeCount;t++)if(trophyOwner(EnemyTrophies[t])!=t)return false;
 for(int i=0;i<TrophyIconCount;i++)if(!isTrophy(Kind(FirstTrophyIcon+i)))return false;
 return true;
}(),"Every trophy has exactly one source");
constexpr int RegionalGearCount=FirstSpecialArrow-FirstRegionalGear;
inline constexpr std::array RegionalTypes{Kind::Sword,Kind::Axe,Kind::Dagger,Kind::Bow,Kind::Spear,Kind::Helmet,
                                          Kind::Shield,Kind::Armor,Kind::Cloak,Kind::Boots,Kind::Ring,Kind::Amulet};
constexpr int SetWidth=int(RegionalTypes.size()),SetsPerRealm=3,ItemsPerRealm=SetWidth*SetsPerRealm;
static_assert(FirstRegionalGear==140&&RegionalGearCount==5*ItemsPerRealm);
inline constexpr bool regionalGear(Kind k){return k>=Kind::AlderSword&&k<Kind::ThornArrow;}
inline constexpr int regionalSet(Kind k){return (int(k)-FirstRegionalGear)/SetWidth;}
inline constexpr int regionalRealm(Kind k){return regionalSet(k)/SetsPerRealm;}
inline constexpr int regionalGrade(Kind k){return regionalSet(k)%SetsPerRealm;}
inline constexpr Kind regionalKind(int region,int grade,int type){
 return Kind(FirstRegionalGear+region*ItemsPerRealm+grade*SetWidth+type);
}
inline constexpr bool additionalArmor(Kind kind){return kind>=Kind::BanditJack&&kind<Kind::BriarSword;}
inline constexpr bool realmWeapon(Kind kind){return kind>=Kind::BriarSword&&kind<Kind::Spear;}
inline constexpr bool protectiveGear(Kind kind){return kind>=Kind::IronwoodRoundshield&&kind<Kind::AlderSword;}
inline constexpr std::array<Kind,7> OpenHelmetKinds{Kind::Helmet,Kind::BoneHelmet,Kind::GuardianHelmet,
 Kind::ScarabHelmet,Kind::BoarHelm,Kind::BarkHelm,Kind::DuneHelmet};
inline constexpr bool openHelmetKind(Kind kind){
 for(Kind helmet:OpenHelmetKinds)if(helmet==kind)return true;
 return false;
}
inline constexpr std::array<Kind,2> DefaultPotions{{Kind::Health,Kind::Mana}};
struct PotionType { Kind kind; int slot; };
inline constexpr PotionType PotionTypes[]={{Kind::Health,0},{Kind::Mana,1}};
inline constexpr int potionSlotFor(Kind kind){
 for(const auto& type:PotionTypes)if(type.kind==kind)return type.slot;
 return -1;
}
enum class Rarity { Common, Rare, VeryRare, ExtremelyRare };
struct AmmoType {
 Kind kind;
 const char* name;
 const char* label;
 Rarity rarity;
 int bonus,bundle;
};
inline constexpr std::array<AmmoType,4> AmmoTypes{{
 {Kind::Arrow,"Strzały","ZWYKŁE",Rarity::Common,0,0},
 {Kind::ThornArrow,"Strzały cierniowe","CIERNIOWE",Rarity::Rare,4,5},
 {Kind::MoonArrow,"Strzały księżycowe","KSIĘŻYCOWE",Rarity::VeryRare,8,3},
 {Kind::PhoenixArrow,"Strzały feniksa","FENIKSA",Rarity::ExtremelyRare,14,2},
}};
inline constexpr bool specialArrow(Kind k){return k>=Kind::ThornArrow&&k<=Kind::PhoenixArrow;}
inline constexpr bool isAmmo(Kind k){return k==Kind::Arrow||specialArrow(k);}
inline constexpr int ammoIndex(Kind k){return specialArrow(k)?1+int(k)-FirstSpecialArrow:0;}
inline constexpr const AmmoType& ammoType(Kind k){return AmmoTypes[ammoIndex(k)];}
static_assert(FirstTrophyIcon-FirstSpecialArrow==int(AmmoTypes.size())-1);
struct GearDefinition { const char* name; Kind shape; Rarity rarity; int basePower; const char* description; };
inline constexpr std::array<GearDefinition,105+RegionalGearCount> BeastGear{{
 {"Sztylet wilczego kła",Kind::Dagger,Rarity::Rare,12,"Ostrze oprawione w srebrzysty wilczy kieł."},
 {"Płaszcz tropiciela",Kind::Cloak,Rarity::Rare,7,"Ciepły płaszcz z futra leśnych wilków."},
 {"Łuk księżycowego łowcy",Kind::Bow,Rarity::VeryRare,19,"Łuk z jasnego drewna i wilczej cięciwy."},
 {"Pancerz dziczej skóry",Kind::Armor,Rarity::Rare,8,"Skórzany pancerz wzmocniony dziczymi kłami."},
 {"Topór dziczego kła",Kind::Axe,Rarity::VeryRare,17,"Ciężkie ostrze z okuciem w kształcie kła."},
 {"Buty pajęczego szlaku",Kind::Boots,Rarity::Rare,5,"Lekkie buty obszyte mocną pajęczą nicią."},
 {"Pierścień jadowitego splotu",Kind::Ring,Rarity::VeryRare,7,"Srebrny pierścień z zielonym kamieniem."},
 {"Kaptur pajęczej nici",Kind::Helmet,Rarity::Rare,6,"Kaptur tkany z nici leśnych pająków."},
 {"Hełm kościanej straży",Kind::Helmet,Rarity::Rare,6,"Stalowy hełm z rzeźbionymi okuciami."},
 {"Miecz zapomnianej krypty",Kind::Sword,Rarity::VeryRare,17,"Stare ostrze pokryte błękitnymi runami."},
 {"Łuk leśnego rozbójnika",Kind::Bow,Rarity::Rare,17,"Krótki łuk ze skóry i ciemnego drewna."},
 {"Buty cichego kroku",Kind::Boots,Rarity::Rare,6,"Wysokie buty z miękkiej leśnej skóry."},
 {"Tarcza prastarych korzeni",Kind::Shield,Rarity::Rare,7,"Splecione korzenie chronią przed ciosami."},
 {"Amulet serca kniei",Kind::Amulet,Rarity::VeryRare,8,"Bursztyn zamknięty w żywych korzeniach."},
 {"Amulet szmaragdowej kropli",Kind::Amulet,Rarity::Rare,5,"Zastygła kropla esencji leśnego szlama."},
 {"Runiczne ostrze strażnika",Kind::Sword,Rarity::VeryRare,19,"Kamienny strażnik chronił runy tego miecza."},
 {"Zbroja kamiennego strażnika",Kind::Armor,Rarity::VeryRare,12,"Płyty pancerza z pradawnego kamienia."},
 {"Hełm mchu i kamienia",Kind::Helmet,Rarity::Rare,8,"Kamienne okucia oplecione zielonym mchem."},
 {"Pierścień pradawnego echa",Kind::Ring,Rarity::ExtremelyRare,11,"Fioletowy kryształ pamięta dawne ruiny."},
 {"Sztylet bursztynowego żądła",Kind::Dagger,Rarity::Rare,14,"Smukłe ostrze w kształcie żądła skorpiona."},
 {"Hełm miedzianego skarabeusza",Kind::Helmet,Rarity::Rare,8,"Miedziany hełm z ornamentem skarabeusza."},
 {"Zbroja pustynnego skarabeusza",Kind::Armor,Rarity::VeryRare,11,"Miedziane płytki zachodzą na siebie jak łuski."},
 {"Buty piaskowej kobry",Kind::Boots,Rarity::Rare,7,"Giętkie buty ze złocistych łusek kobry."},
 {"Łuk pustynnego mirażu",Kind::Bow,Rarity::VeryRare,22,"Złocisty łuk zdobiony pustynnymi runami."},
 {"Amulet palącego słońca",Kind::Amulet,Rarity::VeryRare,9,"Bursztynowe słońce w miedzianej oprawie."},
 {"Ostrze żywej wydmy",Kind::Sword,Rarity::ExtremelyRare,25,"Piasek krąży wokół klingi pustynnego bossa."},
 {"Płaszcz piaskowej burzy",Kind::Cloak,Rarity::ExtremelyRare,16,"Złote nici migoczą jak nawiewany piasek."},
 {"Tarcza pustynnego monolitu",Kind::Shield,Rarity::VeryRare,10,"Kamienna tarcza z ornamentem wydmy."},
 {"Ostrze zielonej kropli",Kind::Sword,Rarity::Common,7,"Proste ostrze pokryte zaschniętą esencją."},
 {"Kaptur mglistego runa",Kind::Helmet,Rarity::Rare,5,"Kaptur chroniący przed leśną wilgocią."},
 {"Pierścień bursztynowego żelu",Kind::Ring,Rarity::VeryRare,6,"Przejrzysta kropla w bursztynowej oprawie."},
 {"Kaptur szarego wilka",Kind::Helmet,Rarity::Common,3,"Szare futro chroni głowę wędrowca."},
 {"Buty srebrnego tropu",Kind::Boots,Rarity::Rare,5,"Srebrzysta sierść osłania skórzane cholewy."},
 {"Amulet wilczego serca",Kind::Amulet,Rarity::ExtremelyRare,10,"Księżycowy kamień w oprawie z kłów."},
 {"Tarcza kościanych odłamków",Kind::Shield,Rarity::Common,4,"Dębowa tarcza wzmocniona białą kością."},
 {"Pancerz strażnika grobów",Kind::Armor,Rarity::Rare,7,"Kościane płytki na ciemnej kolczudze."},
 {"Łuk milczącej krypty",Kind::Bow,Rarity::VeryRare,18,"Kościane ramiona zdobione zimnymi runami."},
 {"Nagolenniki omszałych ruin",Kind::Boots,Rarity::Rare,8,"Kamienne okucia oplecione młodym mchem."},
 {"Tarcza pieczęci strażnika",Kind::Shield,Rarity::VeryRare,10,"Runiczna płyta z dawnej bramy ruin."},
 {"Topór przebudzonej skały",Kind::Axe,Rarity::ExtremelyRare,24,"W kamiennej głowicy pulsuje pradawny żar."},
 {"Buty dziczej skóry",Kind::Boots,Rarity::Common,3,"Gruba skóra i mocne rzemienie."},
 {"Tarcza leśnego odyńca",Kind::Shield,Rarity::Rare,6,"Zaokrąglona tarcza okutą parą kłów."},
 {"Hełm odyńca",Kind::Helmet,Rarity::VeryRare,9,"Dwa jasne kły chronią skronie wojownika."},
 {"Sztylet leśnego pająka",Kind::Dagger,Rarity::Common,8,"Lekkie ostrze oplecione mocną nicią."},
 {"Szata tkacza pajęczyn",Kind::Armor,Rarity::Rare,8,"Gęsta pajęcza tkanina i srebrne przeszycia."},
 {"Płaszcz nocnego jedwabiu",Kind::Cloak,Rarity::ExtremelyRare,14,"Ciemne nici migoczą fioletowym blaskiem."},
 {"Szabla leśnego rabusia",Kind::Sword,Rarity::Common,9,"Wyszczerbiona klinga z ciemną rękojeścią."},
 {"Hełm z leśnej zasadzki",Kind::Helmet,Rarity::Rare,6,"Ciemna stal skryta pod skórzanym kapturem."},
 {"Sygnet króla bezdroży",Kind::Ring,Rarity::VeryRare,7,"Sygnet z bursztynem znalezionym w łupach."},
 {"Hełm starej kory",Kind::Helmet,Rarity::Common,4,"Twarda kora spięta miedzianymi obręczami."},
 {"Buty splecionych korzeni",Kind::Boots,Rarity::Rare,6,"Elastyczne korzenie osłaniają stopy."},
 {"Łuk przebudzonej kniei",Kind::Bow,Rarity::ExtremelyRare,23,"Żywe drewno przechowuje światło starego lasu."},
 {"Topór pustynnego żądła",Kind::Axe,Rarity::Common,11,"Bursztynowa głowica z twardego pancerza."},
 {"Tarcza bursztynowego żądła",Kind::Shield,Rarity::Rare,7,"Wygięte płyty osłaniają przed ciosami."},
 {"Pierścień pustynnego bursztynu",Kind::Ring,Rarity::VeryRare,8,"W złotym bursztynie zastygła kropla jadu."},
 {"Buty miedzianego szlaku",Kind::Boots,Rarity::Common,4,"Miedziane blaszki na piaskowej skórze."},
 {"Topór pancernej skorupy",Kind::Axe,Rarity::Rare,16,"Miedziany skarabeusz zdobi szerokie ostrze."},
 {"Sygnet słonecznego skarabeusza",Kind::Ring,Rarity::ExtremelyRare,10,"Złoty owad strzeże fioletowego kryształu."},
 {"Płaszcz piaskowych łusek",Kind::Cloak,Rarity::Common,6,"Piaskowa tkanina z warstwą drobnych łusek."},
 {"Tarcza złocistej kobry",Kind::Shield,Rarity::Rare,8,"Złociste łuski zachodzą na siebie jak płytki."},
 {"Amulet władcy węży",Kind::Amulet,Rarity::ExtremelyRare,11,"Oko kobry lśni w oprawie z łusek."},
 {"Buty wędrującej wydmy",Kind::Boots,Rarity::Rare,10,"Piaskowe okucia chronią przed gorącem."},
 {"Hełm serca pustyni",Kind::Helmet,Rarity::VeryRare,12,"Kamienna korona z rozżarzonym bursztynem."},
 {"Łuk ostatniej jutrzenki",Kind::Bow,Rarity::ExtremelyRare,27,"Złociste ramiona rozświetla chłodny żar."},
 {"Tasak starego traktu",Kind::Sword,Rarity::Common,10,"Szerokie stalowe ostrze z rękojeścią z orzecha."},
 {"Łuk brzozowej polany",Kind::Bow,Rarity::Common,15,"Jasne brzozowe drewno spięte zieloną owijką."},
 {"Miedziany toporek",Kind::Axe,Rarity::Common,10,"Miedziane ostrze osadzone na krótkim trzonku."},
 {"Krzemienny sztylet",Kind::Dagger,Rarity::Common,10,"Ciemny krzemień w chwycie owiniętym nicią."},
 {"Miecz porannej rosy",Kind::Sword,Rarity::Rare,14,"Smukła klinga o srebrzystym, chłodnym blasku."},
 {"Miecz słonecznego szlaku",Kind::Sword,Rarity::Rare,18,"Polerowana stal z mosiężnym znakiem słońca."},
 {"Topór bazaltowej kuźni",Kind::Axe,Rarity::Rare,20,"Ciemną głowicę rozjaśniają miedziane żyły."},
 {"Sztylet szklistego żaru",Kind::Dagger,Rarity::Rare,16,"Czarne szkliwo odbija czerwony blask."},
 {"Łuk bursztynowej oazy",Kind::Bow,Rarity::Rare,18,"Miedziane okucia i bursztynowe groty ramion."},
 {"Łuk popielnego wiatru",Kind::Bow,Rarity::Rare,20,"Długie popielate ramiona z ognistą inkrustacją."},
 {"Przeszywanica rozbójników",Kind::Armor,Rarity::Common,5,"Pikowane płótno spięte zielonym pasem leśnej bandy."},
 {"Pancerz zarodnikowej kniei",Kind::Armor,Rarity::Rare,7,"Skórę pokrywają miękkie łuski grzybni o fioletowych brzegach."},
 {"Kiryś żywej kory",Kind::Armor,Rarity::VeryRare,10,"Sękate płyty dębu wciąż wypuszczają drobne pędy mchu."},
 {"Pancerz łuskowy wydm",Kind::Armor,Rarity::Common,7,"Mosiężne łuski naszyte na lekką piaskową tkaninę."},
 {"Pancerz bursztynowego żądła",Kind::Armor,Rarity::Rare,10,"Wypolerowany pancerz skorpiona zachował wygięte ostrogi."},
 {"Kiryś Słonecznej Pieczęci",Kind::Armor,Rarity::ExtremelyRare,14,"Złote promienie otaczają turkusową pieczęć pustynnego słońca."},
 {"Brygantyna popielna",Kind::Armor,Rarity::Common,9,"Pod czerwonym płótnem kryją się płyty hartowane w popiele."},
 {"Pancerz Rogacza Żaru",Kind::Armor,Rarity::Rare,12,"Warstwowe płyty rogacza wieńczą dwa osmalone rogi."},
 {"Zbroja obsydianowej straży",Kind::Armor,Rarity::VeryRare,14,"Kanciaste płyty czarnego szkliwa przecinają miedziane żyły."},
 {"Pancerz Serca Rozłamu",Kind::Armor,Rarity::ExtremelyRare,17,"Fioletowy kryształ pulsuje między żebrami demonicznej skorupy."},
 {"Miecz cierniowego szlaku",Kind::Sword,Rarity::Common,15,"Na smukłej stali wyryto cierń. Chwyt owinięto zieloną skórą."},
 {"Sztylet fioletowej grzybni",Kind::Dagger,Rarity::Rare,16,"W ciemnym ostrzu tkwią fioletowe zarodniki."},
 {"Topór kamiennej przysięgi",Kind::Axe,Rarity::ExtremelyRare,23,"Zielona runa spaja kamienną głowicę ze starym dębowym drzewcem."},
 {"Łuk trzcinowej oazy",Kind::Bow,Rarity::Common,16,"Jasne ramiona z oazowej trzciny spięto lnianą nicią."},
 {"Szabla pękniętego mirażu",Kind::Sword,Rarity::VeryRare,24,"Na złocistym ostrzu migocze turkusowy wzór pękniętego mirażu."},
 {"Sztylet słonecznego szkła",Kind::Dagger,Rarity::Rare,19,"Bursztynowe szkło łapie światło na każdej krawędzi."},
 {"Topór żużlowego haka",Kind::Axe,Rarity::Common,19,"Głowicę ze zwęglonego żużlu mocują miedziane nity."},
 {"Łuk Rogacza Żaru",Kind::Bow,Rarity::Rare,24,"Czerwone ramiona kończą się osmalonymi rogami bestii."},
 {"Miecz lawowej żyły",Kind::Sword,Rarity::VeryRare,27,"Wzdłuż obsydianowej klingi płonie wąska żyła lawy."},
 {"Łuk Serca Kaldery",Kind::Bow,Rarity::ExtremelyRare,32,"Fioletowy kryształ w chwycie rozświetla żebrowane ramiona."},
 {"Włócznia jesionowa",Kind::Spear,Rarity::Common,13,"Prosty stalowy grot osadzony na jesionowym drzewcu."},
 {"Włócznia cierni kniei",Kind::Spear,Rarity::Rare,18,"Zielony grot wyrasta z drzewca oplecionego żywym korzeniem."},
 {"Włócznia bursztynowej oazy",Kind::Spear,Rarity::Rare,21,"Grot z bursztynowego szkła lśni nad turkusową owijką."},
 {"Włócznia bazaltowego grotu",Kind::Spear,Rarity::VeryRare,25,"Obsydianowy grot przecina wąska, pomarańczowa żyła."},
 {"Włócznia Ostatniego Świtu",Kind::Spear,Rarity::ExtremelyRare,31,"Jasny grot i runy wokół oprawy mienią się fioletem."},
 {"Krąg żelaznego drewna",Kind::Shield,Rarity::Rare,7,"Drewniany krąg spięty stalową obręczą i nitami."},
 {"Słoneczny dysk wydm",Kind::Shield,Rarity::VeryRare,11,"Mosiężne promienie zbiegają się przy turkusowym umbie."},
 {"Obsydianowy krąg kuźni",Kind::Shield,Rarity::ExtremelyRare,15,"Ciemny dysk wzmocniony miedzianymi okuciami."},
 {"Hełm nitowanej straży",Kind::Helmet,Rarity::Rare,7,"Nitowana stal osłania głowę i twarz dawnego strażnika."},
 {"Przyłbica słonecznej warty",Kind::Helmet,Rarity::VeryRare,11,"Mosiężna przyłbica z wąską szczeliną do patrzenia."},
 {"Hełm popielnej kuźni",Kind::Helmet,Rarity::ExtremelyRare,15,"Ciemna przyłbica z okuciami kutymi w ogniu Kaldery."},
#define REGIONAL_ITEM(id,shape,rarity,power,name,description) {name,Kind::shape,Rarity::rarity,power,description},
#include "regional_gear.inc"
#undef REGIONAL_ITEM
}};
static_assert(BeastGear.size()==FirstSpecialArrow-int(Kind::WolfKnife));
inline constexpr bool beastGear(Kind k){return k>=Kind::WolfKnife&&k<Kind::ThornArrow;}
struct Grimoire {
 Kind kind;const char* name;int mana;Rarity rarity;const char* lore;
};
inline constexpr std::array Grimoires{
 Grimoire{Kind::SunPrimer,"Elementarz Słońca",20,Rarity::Common,"Pierwsze zaklęcia uczniów Eldrina, spisane złotym atramentem."},
 Grimoire{Kind::GroveCodex,"Kodeks Korzeni",35,Rarity::Rare,"Żyłki liści odprowadzają magię ku korzeniom starego dębu."},
 Grimoire{Kind::LunarAtlas,"Atlas Półksiężyca",55,Rarity::VeryRare,"Każdej nocy na tych kartach wschodzi inna konstelacja."},
 Grimoire{Kind::EclipseTome,"Księga Zaćmienia",80,Rarity::ExtremelyRare,"Splot księżyca i słońca więzi w pergaminie światło Grani."}
};
inline constexpr int BookCount=int(Grimoires.size());
inline constexpr int bookIndex(Kind k){return int(k)-int(Kind::SunPrimer);}
inline constexpr bool isGrimoire(Kind k){return k>=Kind::SunPrimer&&k<=Kind::EclipseTome;}
static_assert(bookIndex(Kind::EclipseTome)+1==BookCount);
inline constexpr int bookMana(Kind k){return isGrimoire(k)?Grimoires[bookIndex(k)].mana:0;}
inline std::string bookBonus(Kind k){return "Maks. mana +"+std::to_string(bookMana(k));}
inline constexpr int EquipmentKindCount=12+int(BeastGear.size())+BookCount;
inline constexpr Kind archetype(Kind k){return k==Kind::ScoutBoots?Kind::Boots:beastGear(k)?BeastGear[int(k)-int(Kind::WolfKnife)].shape:specialArrow(k)?Kind::Arrow:k;}
inline constexpr bool spearVariant(Kind kind){return archetype(kind)==Kind::Spear;}
// Regional spears retain their own blade profile and use one of the five
// existing grips, thrust animations and paired sound cues.
inline constexpr Kind spearModel(Kind k){
 if(!regionalGear(k))return k;
 constexpr Kind families[]{Kind::Spear,Kind::BriarSpear,Kind::BriarSpear,
  Kind::Spear,Kind::OasisSpear,Kind::OasisSpear, Kind::Spear,Kind::BasaltSpear,Kind::BasaltSpear,
  Kind::BriarSpear,Kind::OasisSpear,Kind::BriarSpear, Kind::BasaltSpear,Kind::Spear,Kind::DawnSpear};
 static_assert(std::size(families)*SetWidth==RegionalGearCount);
 return families[regionalSet(k)];
}
inline constexpr int WeaponKindCount=[]{
 int count=0;
 for(int k=1;k<ItemKindCount;++k){
  auto shape=archetype(Kind(k));
  count+=shape==Kind::Sword||shape==Kind::Axe||shape==Kind::Dagger||shape==Kind::Bow||shape==Kind::Spear;
 }
 return count;
}();
inline constexpr Rarity itemRarity(Kind k){
 if(isGrimoire(k))return Grimoires[bookIndex(k)].rarity;
 if(isAmmo(k))return ammoType(k).rarity;
 if(beastGear(k))return BeastGear[int(k)-int(Kind::WolfKnife)].rarity;
 switch(k){
 case Kind::DawnShard:case Kind::DawnHeart:return Rarity::ExtremelyRare;
 case Kind::GuardianCore:case Kind::DesertRose:case Kind::VarkhorHeart:
 case Kind::SunkenBell:case Kind::OwlFeather:return Rarity::Rare;
 case Kind::Ring:case Kind::RuneStone:case Kind::SandEssence:return Rarity::VeryRare;
 case Kind::Axe:case Kind::Helmet:case Kind::Dagger:case Kind::Cloak:case Kind::Amulet:
 case Kind::Crystal:case Kind::VenomSac:case Kind::ForestEssence:case Kind::BanditBadge:return Rarity::Rare;
 default:return Rarity::Common;
 }
}
static_assert([]{
 for(int i=0;i<RegionalGearCount;++i){
  auto k=Kind(FirstRegionalGear+i);
  if(archetype(k)!=RegionalTypes[i%SetWidth]||int(itemRarity(k))!=regionalGrade(k))return false;
 }
 return true;
}(),"Regional items must keep the same type order and rarity in every set");
inline constexpr const char* rarityName(Rarity r){switch(r){case Rarity::Common:return "Pospolity";case Rarity::Rare:return "Rzadki";case Rarity::VeryRare:return "Bardzo rzadki";case Rarity::ExtremelyRare:return "Niezwykle rzadki";}return "";}
inline constexpr int rarityDropChance(Rarity r){switch(r){case Rarity::Common:return 60;case Rarity::Rare:return 15;case Rarity::VeryRare:return 4;case Rarity::ExtremelyRare:return 1;}return 0;}

struct Item {
 Kind kind=Kind::None;
 int tier=0,count=0,shieldWear=0;
 bool empty()const{return kind==Kind::None||count<=0;}
};
inline int shieldCapacity(Kind kind){
 return archetype(kind)==Kind::Shield?10*(1+int(itemRarity(kind))):0;
}
inline int shieldDurability(Item value){
 return value.empty()?0:std::max(0,shieldCapacity(value.kind)-value.shieldWear);
}
inline std::string shieldCondition(Item value){
 return "Wytrzymałość "+std::to_string(shieldDurability(value))+"/"+std::to_string(shieldCapacity(value.kind));
}
inline Item item(Kind k,int tier=0,int count=1){return{k,tier,count};}
inline bool material(Kind k){return isTrophy(k)||(k>=Kind::WolfFang&&k<=Kind::RuneStone)||(k>=Kind::ScorpionSting&&k<=Kind::SandEssence);}
inline constexpr int gearSlot(Kind k){if(isGrimoire(k))return 2;switch(archetype(k)){case Kind::Sword:case Kind::Axe:case Kind::Dagger:case Kind::Bow:case Kind::Spear:return 0;case Kind::Helmet:return 1;case Kind::Shield:return 2;case Kind::Armor:case Kind::Cloak:return 3;case Kind::Boots:return 4;case Kind::Ring:case Kind::Amulet:return 5;default:return -1;}}
inline int supplyDropChance(Kind k){return k==Kind::None||k==Kind::DawnHeart||gearSlot(k)>=0?0:k==Kind::DawnShard||isTrophy(k)?100:rarityDropChance(itemRarity(k));}
inline bool stackable(Kind k){return isAmmo(k)||k==Kind::Mushroom||material(k)||k==Kind::Health||k==Kind::Mana||k==Kind::Crystal||k==Kind::Gold;}
inline std::string itemName(Item i){
 if(i.kind==Kind::ScoutBoots)return "Buty zwiadowcy";
 static constexpr const char* trophies[]={
  "Perła szlama","Rdzeń Kamiennego Strażnika","Zarodnia kniei","Soczewka Oka Wydm","Ogon szakala","Odłamek sierpa żniwiarza",
  "Róża Żywej Wydmy","Płytka żużlowego pełzacza","Łuska salamandry","Różek chochlika","Całun upiora","Maska obsydianowego wojownika",
  "Szpon żarowego draka","Poroże Rogacza Żaru","Serce Varkhora","Skóra ropuchy","Przyssawka pijawki","Latarenka błędnika",
  "Pęknięty dzwon Dzwonnika","Róg kozioroga","Skrzydło ćmy zaćmieniowej","Kępka futra rysia","Kolce jeża odłamkowego","Pióro Miedzianej Sowy"
 };
 static_assert(std::size(trophies)==TrophyIconCount);
 if(isGrimoire(i.kind))return Grimoires[bookIndex(i.kind)].name;
 if(i.kind==Kind::DawnHeart)return "Serce Świtu";
 if(hasTrophyIcon(i.kind))return trophies[int(i.kind)-FirstTrophyIcon];
 static constexpr const char* names[]={"","Miecz wędrowca","Topór strażnika","Żelazny hełm","Zbroja zwiadowcy","Tarcza dębowa","Buty podróżnika","Pierścień żaru","Mikstura zdrowia","Mikstura many","Odłamek echa","Złote monety",
 "Kieł wilka","Sierść wilka","Kieł dzika","Skóra dzika","Pajęcza nić","Woreczek jadu","Kość szkieletu","Śluz szlama","Prastara kora","Esencja kniei","Odznaka rozbójnika","Kamień runiczny","Sztylet łowcy","Płaszcz z wilczej skóry","Bursztynowy amulet","Borowik","Łuk podróżnika","Strzały","Część Serca Świtu","Żądło skorpiona","Pancerz skarabeusza","Łuska kobry","Esencja piasku"};
 if(isAmmo(i.kind))return ammoType(i.kind).name;
 if(beastGear(i.kind))return BeastGear[int(i.kind)-int(Kind::WolfKnife)].name;
 int k=int(i.kind);return k>=0&&k<int(std::size(names))?names[k]:"Nieznany przedmiot";
}
inline const char* itemShortName(Kind k){if(isGrimoire(k))return "księga";switch(archetype(k)){case Kind::DawnHeart:return "Serce Świtu";case Kind::ScorpionSting:return "żądło";case Kind::ScarabShell:return "pancerz";case Kind::CobraScale:return "łuska";case Kind::SandEssence:return "piasek";case Kind::Bow:return "łuk";case Kind::Arrow:return "strzały";case Kind::Sword:return "miecz";case Kind::Spear:return "włócznia";case Kind::Axe:return "topór";case Kind::Mushroom:return "borowik";case Kind::WolfFang:return "kieł";case Kind::WolfFur:return "sierść";case Kind::BoarTusk:return "kieł";case Kind::BoarHide:return "skóra";case Kind::SpiderSilk:return "nić";case Kind::VenomSac:return "jad";case Kind::BoneShard:return "kość";case Kind::SlimeGel:return "śluz";case Kind::AncientBark:return "kora";case Kind::ForestEssence:return "esencja";case Kind::BanditBadge:return "odznaka";case Kind::RuneStone:return "runa";case Kind::Crystal:return "odłamek";case Kind::Health:return "mikstura HP";case Kind::Mana:return "mikstura MP";case Kind::Dagger:return "sztylet";case Kind::Cloak:return "płaszcz";case Kind::Amulet:return "amulet";default:return "sprzęt";}}
inline Rarity itemRarity(Item value){return itemRarity(value.kind);}
inline int power(Item i){if(i.kind==Kind::ScoutBoots)return i.tier*3;if(isGrimoire(i.kind)||i.empty()||gearSlot(i.kind)<0)return 0;if(beastGear(i.kind))return BeastGear[int(i.kind)-int(Kind::WolfKnife)].basePower+i.tier*3;return (i.kind==Kind::Bow?14:i.kind==Kind::Axe?8:i.kind==Kind::Sword?6:i.kind==Kind::Dagger?9:i.kind==Kind::Ring?2:i.kind==Kind::Amulet?4:i.kind==Kind::Cloak?5:3)+i.tier*3;}
inline std::string gearDescription(Kind k){
 if(k==Kind::ScoutBoots)return "Miękkie buty ze skóry, wiązane na krzyż.";
 if(isGrimoire(k))return Grimoires[bookIndex(k)].lore;return beastGear(k)?BeastGear[int(k)-int(Kind::WolfKnife)].description:"";}
inline std::string materialDescription(Kind k){switch(k){
 case Kind::WolfFang:return "Ostry kieł upolowanego wilka.";case Kind::WolfFur:return "Gęsta, srebrzysta sierść wilka.";
 case Kind::BoarTusk:return "Zakrzywiony kieł leśnego dzika.";case Kind::BoarHide:return "Wytrzymała skóra dzika.";
 case Kind::SpiderSilk:return "Mocna nić leśnego pająka.";case Kind::VenomSac:return "Zamknięty woreczek z jadem.";
 case Kind::BoneShard:return "Kość pokonanego nieumarłego.";case Kind::SlimeGel:return "Lepki materiał ze śluzowca.";
 case Kind::AncientBark:return "Kora ożywionego drzewa.";case Kind::ForestEssence:return "Magiczna esencja starego lasu.";
 case Kind::BanditBadge:return "Trofeum leśnych rozbójników.";case Kind::RuneStone:return "Kamień z dawną leśną runą.";
 case Kind::ScorpionSting:return "Bursztynowe żądło pustynnego skorpiona.";case Kind::ScarabShell:return "Twardy pancerz miedzianego skarabeusza.";case Kind::CobraScale:return "Złocista łuska kobry piaskowej.";case Kind::SandEssence:return "Magiczny piasek z serca żywej wydmy.";default:return "Materiał znaleziony podczas wyprawy.";}}
}
