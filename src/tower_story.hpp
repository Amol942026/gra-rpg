#pragma once
#include <vector>
#include "intro_story.hpp"

namespace ember {
inline constexpr std::array<StoryLine,8> TowerReturnDialogue={{
    {false,"Mam pierwszy odłamek. Mogłeś mnie uprzedzić, Eldrinie, jak daleko sięga pięść Kamiennego Strażnika."},
    {true,"Daj no, obejrzę cię. Spod tego pyłu ledwie cię poznaję."},
    {false,"Pył jest ze Strażnika. Ze mną wszystko dobrze. Tylko… skoro mam odłamek w dłoni, to co tam lśni nad runami?"},
    {true,"Jego odbicie. Ten prawdziwy zatrzymaj przy sobie. Kiedy zbierzesz wszystkie pięć, złożymy tu Serce Świtu."},
    {false,"To dokąd teraz?"},
    {true,"Na pustynię. Najpierw obmyj się w źródle. Odzyskasz siły. Po zapasy zajrzyj do Mirona na trzecim piętrze."},
    {false,"Wiesz, co by mi się przydało bardziej niż zapasy? Ta sztuczka z ogniem, której nigdy nie chciałeś mi pokazać."},
    {true,"Sztuczka? Jedna kula ci wystarczy czy od razu sprowadzamy deszcz ognia? Do walki z bliska polecam Kamienną Skórę i Furię. Zostaw trochę złota na runy."}
}};
inline constexpr std::array<StoryLine,5> TowerTalkDialogue={{
    {true,"Umiesz czytać tropy w lesie. A jak sobie radzisz na piasku?"},
    {false,"Zależy, co tropię."},
    {true,"Żywą Wydmę. Ma swój tron na południowy wschód od Bramy Piasków. Strzeże tam drugiego odłamka, czasem pod postacią olbrzyma."},
    {false,"A kiedy zniknie mi z oczu?"},
    {true,"Wtedy pewnie masz ją pod stopami. Potrafi uwięzić człowieka w piasku. Tam, gdzie cię przeniosę, zostawię otwartą bramę do wieży."}
}};
inline constexpr std::array<StoryLine,5> DesertRevisitTalk={{
    {true,"No i jak się czyta tropy na pustyni?"},
    {false,"Tuż za bramą miałem ich ze sto. Po pierwszym podmuchu ani jednego."},
    {true,"Zostaw tropy. Od Bramy Piasków idź na południowy wschód, do Tronu Żywej Wydmy."},
    {false,"A jeśli i ten tron zacznie się ruszać?"},
    {true,"Wtedy będziesz wiedział, że dobrze trafiłeś."}
}};

inline constexpr std::array<StoryLine,6> DesertReturnDialogue={{
    {false,"Kiedy Żywa Wydma się rozsypała, odłamek z Kniei zaczął drżeć. Im bliżej byłem drugiego, tym mocniej. O, teraz też to czuć."},
    {true,"Przyłóż je do ucha. Słyszysz? Tyle razy czytałem o tym w kronikach… Aż do dziś nie wiedziałem, jak to brzmi."},
    {false,"Słyszę. A gdyby ci kiedyś zabrakło piasku do klepsydry, zajrzyj do moich butów."},
    {true,"Zostaw je przy kominku. Niech odpoczną, bo zaraz poniosą cię do Varkhora. Zwą go Sercem Kaldery. To on ma trzeci odłamek."},
    {false,"To tam, gdzie podobno rzeki płoną?"},
    {true,"Tak. W Kalderze Popiołu zamiast wody płynie lawa. Ale są tam jeszcze mosty. Odpocznij, a potem powiem ci, którędy iść."}
}};
inline constexpr std::array<StoryLine,3> DesertCompletedTalk={{
    {true,"Znowu spoglądasz w stronę pustyni. Przecież odłamek Wydmy już masz."},
    {false,"Owszem. Ale za oazą został jeszcze kawałek szlaku, na którym nie postawiłem stopy."},
    {true,"Domyślałem się, że nie dasz mu spokoju. Mogę cię tam przenieść. Przejście do wieży zostawię otwarte."}
}};
inline constexpr std::array<StoryLine,3> VolcanoTalkDialogue={{
    {true,"Od Bramy Popiołu idź na północny wschód. Tam, za rzekami lawy, Varkhor strzeże trzeciego odłamka."},
    {false,"I jak mam się przedostać na drugi brzeg?"},
    {true,"Po bazaltowych mostach. Pod samym tronem Varkhora uważaj na ziemię. Gdy pod stopami rozżarzy się szczelina, uskocz, zanim buchnie ogień."}
}};
inline constexpr std::array<StoryLine,3> VolcanoRevisitTalk={{
    {true,"Co tak zgrzyta pod twoimi butami?"},
    {false,"Szkło. Widziałem, jak w jednej chwili stopił się piasek. Jak ja mam tamtędy dotrzeć do Varkhora?"},
    {true,"Zostań na bazaltowych mostach, póki się da. U stóp Tronu Serca Kaldery wypatruj pęknięć. Gdy zaczynają świecić, uskocz."}
}};

inline constexpr std::array<StoryLine,4> VolcanoReturnDialogue={{
    {false,"Varkhor rozsypał się w popiół. Został po nim ten odłamek. I jeszcze coś, czego za nic nie rozumiem."},
    {true,"Pokaż. Trzy odłamki, trzy głosy… Co cię tak zaniepokoiło?"},
    {false,"Usłyszałem dzwon. Tak głośny, że aż poczułem go w zębach. A wokół, jak okiem sięgnąć, tylko popiół i lawa."},
    {true,"Ten dzwon zwoływał niegdyś ludzi z całej osady. Woda zabrała ich domy, a on wciąż bije. Czwarty odłamek wzywa nas na Mokradła Cichych Dzwonów."}
}};
inline constexpr std::array<StoryLine,3> VolcanoCompletedTalk={{
    {true,"Na Mokradłach Cichych Dzwonów trzymaj się grobli. Za zatopioną osadą stoi dzwonnica. Dzwonnik Topieli nosi odłamek pod kloszem dzwonu."},
    {false,"Jak się zbliżyć do Dzwonnika, zanim ogłuchnę?"},
    {true,"Wypatruj kręgów na wodzie. Uskocz, nim fala cię dosięgnie. A gdy uniesie obie ręce, ruszaj się. Korzenie zacisną się tam, gdzie stałeś."}
}};
inline constexpr std::array<StoryLine,3> MarshRevisitTalk={{
    {true,"Nawet tutaj czuję zapach tataraku. Daleko zaprowadziła cię grobla?"},
    {false,"Zgubiłem ją we mgle. Dźwięk dzwonu niesie się po wodzie ze wszystkich stron. Którędy iść?"},
    {true,"Od Przystani Przewoźnika idź przez Zatopioną Osadę. Za domami zobaczysz Dzwonnicę Topieli."}
}};

inline constexpr std::array<StoryLine,5> MarshReturnDialogue={{
    {false,"Dzwonnik padł. Wyjąłem odłamek spod klosza i po wodzie przeszła jeszcze jedna fala. A potem… żaby."},
    {true,"Po tylu latach jeszcze je tam słychać?"},
    {false,"Cały staw. Jedna głośniejsza od drugiej. A tu taka cisza… Cztery odłamki i żaden się nie odzywa."},
    {true,"Spójrz w górę, ponad chmury. Widzisz ten błysk na Grani Zaćmienia? Tak astronomowie z dawnego obserwatorium odpowiadali na nasze sygnały."},
    {false,"Widziałem! Jakby ktoś na chwilę otworzył okiennicę. A myślałem, że tam od lat nie ma żywej duszy."}
}};
inline constexpr std::array<StoryLine,4> MarshCompletedTalk={{
    {false,"Eldrinie, kto nam odpowiedział z Grani Zaćmienia?"},
    {true,"Miedziana Sowa, ostatnia strażniczka. Włada nią cień. Zwab ją w promień zwierciadła, kiedy zanurkuje. Na chwilę straci siły."},
    {false,"A jak się dostać do obserwatorium? Z tej odległości widzę tylko śnieg."},
    {true,"Za schroniskiem znajdziesz pierwsze zwierciadło. Skieruj blask na oblodzone schody. Drugim, na tarasie, otworzysz bramę obserwatorium."}
}};
inline constexpr std::array<StoryLine,2> RidgeStairsTalk={{
    {false,"Na Grani Zaćmienia nawet kamienie są pod lodem. Jak dawni astronomowie wchodzili po tych schodach?"},
    {true,"Czekali na słońce. Obróć zwierciadło u stóp Schodów Astronomów. Odrobina światła wystarczy, żeby lód puścił."}
}};
inline constexpr std::array<StoryLine,2> RidgeGateTalk={{
    {false,"Schody już odmarzły. Jak astronomowie otwierali bramę obserwatorium?"},
    {true,"Kluczem też było światło. Z Tarasu Zwierciadeł skieruj promień na bramę. Możesz nim otworzyć również boczne przejście do skarbca."}
}};
inline constexpr std::array<StoryLine,2> RidgeOwlTalk={{
    {false,"Brama otwarta. Została Sowa. Jak mam jej dosięgnąć, kiedy wzbije się tak wysoko?"},
    {true,"Gdy przyzywa wicher, sięgniesz jej tylko z łuku. A kiedy zanurkuje, zwab ją w promień zwierciadła przy kopule."}
}};

inline constexpr std::array<StoryLine,10> RidgeReturnDialogue={{
    {false,"Eldrinie! Widziałem twoją lampę aż z Grani.\nSowa jest wolna. Mam ostatni odłamek."},
    {true,"Dałem ci słowo. Połóż odłamki na runach,\ntam, gdzie widzisz ich odbicia. I posłuchaj."},
    {false,"Pięć głosów… A teraz słyszę tylko bicie serca."},
    {true,"Spójrz przez okno, Wędrowcze.\nWidzisz jeszcze te czerwone rysy nad doliną?"},
    {false,"Właśnie zgasła ostatnia. A tam, pod lasem…\nTo moja wieś! W naszym oknie pali się światło."},
    {true,"Uratowałeś naszą krainę, Wędrowcze.\nPieczęć Popiołu znów jest cała."},
    {false,"A jeśli demony wrócą?"},
    {true,"Dzięki Sercu Świtu odeprzemy siły zła,\nchoćby ruszyła na nas cała Otchłań."},
    {false,"To co, Eldrinie? Zgasić lampę?"},
    {true,"Zostawmy ją jeszcze. Może ktoś szuka drogi do domu."}
}};
namespace dawn_finale {
    // Numbered dialogue beats also identify the shot after loading a save.
    constexpr size_t Join=2,Window=3,Village=4,Return=5;
    constexpr float Contact=2.3f;
    constexpr float SealStart=1.06f,SealStep=.65f,SealDuration=1.38f;
    constexpr float SealClosed=SealStart+2*SealStep+SealDuration;
    constexpr int CreditCards=7;
    constexpr float CardTime=6.f,CreditsTime=CreditCards*CardTime;
}
inline constexpr std::array<StoryLine,2> RidgeCompletedTalk={{
    {false,"Słyszysz, Eldrinie? Wilki wyją. Daleko, w głębi Kniei. Wreszcie wróciły do siebie."},
    {true,"Dawno nie słyszałem równie dobrej nowiny. Usiądź, jeśli masz chwilę. A jeśli już cię nosi, bramy wciąż są otwarte."}
}};

inline constexpr std::array<StoryLine,3> DesertShardPendingTalk={{
    {true,"Wydma się rozsypała, a nad runami wciąż widzę tylko blask z Kniei. Co z drugim odłamkiem?"},
    {false,"Został w piasku, tam, gdzie padła. Wrócę po niego."},
    {true,"Otworzę ci drogę do Morza Piasków. Przejście do Kaldery też już stoi otworem. Pamiętaj tylko, gdzie szukać szczątków Wydmy."}
}};
inline constexpr std::array<StoryLine,3> VolcanoShardPendingTalk={{
    {true,"Znad tronu Varkhora nie bije już żar, ale w popiele wciąż coś się tli. Widziałeś to?"},
    {false,"Po walce ledwie widziałem własne dłonie. Myślisz, że to odłamek?"},
    {true,"Tak. Odpocznij chwilę przy źródle, a potem wróć do Kaldery. Przeszukaj prochy Varkhora."}
}};
inline constexpr std::array<StoryLine,3> DesertAndVolcanoPendingTalk={{
    {true,"Wydma i Varkhor pokonani, a na runach wciąż widzę tylko blask z Kniei. Gdzie pozostałe dwa odłamki?"},
    {false,"Zostały tam, gdzie padli strażnicy. Po który wrócić najpierw?"},
    {true,"Po ten z Morza Piasków. Przeszukaj szczątki Żywej Wydmy, a potem popioły Varkhora w Kalderze."}
}};
inline constexpr std::array<StoryLine,6> DesertReturnAfterVarkhorDialogue={{
    {false,"Tym razem przetrząsnąłem każdy skrawek piasku. Mam odłamek Żywej Wydmy."},
    {true,"Przyłóż go do tego z Kniei. Słyszysz, jak sobie odpowiadają?"},
    {false,"Tak. Podobny dźwięk słyszałem w Kalderze, kiedy rozsypał się Varkhor."},
    {true,"Więc wiesz już, gdzie szukać trzeciego odłamka."},
    {false,"A ja myślałem, że po prostu dzwoni mi w uszach."},
    {true,"Słuch masz dobry. Wróć pod tron w Kalderze i przeszukaj prochy Varkhora. Usłyszysz wszystkie trzy głosy."}
}};
inline constexpr std::array<StoryLine,4> VolcanoReturnMissingDesertDialogue={{
    {false,"Varkhor padł. Oto jego odłamek. Kiedy wyjąłem go z popiołu, usłyszałem bicie dzwonu."},
    {true,"A ja widzę nad runami dwa światła. Z Kniei i z Kaldery. Odłamek Żywej Wydmy wciąż leży w piasku."},
    {false,"Wrócę po niego. A ten dzwon?"},
    {true,"To Dzwonnik Topieli. Strzeże czwartego odłamka na Mokradłach Cichych Dzwonów. Mogę cię tam przenieść, ale najpierw zajrzałbym na pustynię."}
}};
inline constexpr std::array<StoryLine,3> VolcanoMissingDesertTalk={{
    {true,"Słyszysz, jak dzwon woła z mokradeł? A mnie wciąż martwi ta ciemna runa. Brakuje nam odłamka z pustyni."},
    {false,"Pamiętam, gdzie rozsypała się Żywa Wydma. Znajdę go."},
    {true,"Mogę cię przenieść do Bramy Piasków. Gdy znajdziesz odłamek wśród szczątków Wydmy, wróć przez moje przejście."}
}};

inline constexpr std::array<StoryLine,2> MarshShardPendingTalk={{
    {false,"Dzwonnik już nikogo nie zatrzyma na grobli. Tylko jak mam teraz odnaleźć odłamek, skoro dzwon umilkł?"},
    {true,"Wróć pod Dzwonnicę Topieli. Znajdź wśród szczątków dzwon i zajrzyj pod klosz. Tam go ukryto."}
}};
inline constexpr std::array<StoryLine,2> DesertAndMarshPendingTalk={{
    {false,"Dzwonnik umilkł. A na runach wciąż widzę tylko odłamki z Kniei i Kaldery."},
    {true,"Wróć po odłamek Żywej Wydmy na pustynię. Drugi znajdziesz pod kloszem przy szczątkach Dzwonnika na mokradłach."}
}};
inline constexpr std::array<StoryLine,5> MarshReturnMissingDesertDialogue={{
    {false,"Dzwonnik padł. Pod kloszem znalazłem ten odłamek. Dlaczego na runach wciąż tyle ciemnych miejsc?"},
    {true,"Masz trzy części. Z Kniei, z Kaldery i z mokradeł. Jedna wciąż leży w piasku przy szczątkach Wydmy. Chodź na balkon."},
    {false,"A ostatnia? Zdołasz ją odnaleźć bez tej z pustyni?"},
    {true,"Spójrz na Grań Zaćmienia. Tam, nad chmurami! Zwierciadło astronomów właśnie odpowiedziało."},
    {false,"Widziałem. Najpierw więc wrócę po odłamek Wydmy. Potem na grań."}
}};
inline constexpr std::array<StoryLine,2> MarshMissingDesertTalk={{
    {false,"Widzisz jeszcze ten błysk nad granią? Możesz mnie tam przenieść?"},
    {true,"Widzę, ale brakuje mi światła z Morza Piasków. Przynieś odłamek ze szczątków Żywej Wydmy, a otworzę ci drogę na Grań Zaćmienia."}
}};
inline constexpr std::array<StoryLine,2> RidgeShardPendingTalk={{
    {false,"Sowa jest wolna. Widziałem, jak cień z niej uchodzi. A jednak nad runami wciąż brakuje jednego światła."},
    {true,"Wróć pod kopułę. Podejdź do Sowy i zajrzyj pod skrzydło. Tam czeka na ciebie ostatni odłamek."}
}};

struct StoryDialogueView {const StoryLine* lines;size_t size;};
template<size_t N>constexpr StoryDialogueView storyDialogue(const std::array<StoryLine,N>& lines){return {lines.data(),N};}

enum class TowerPhase {Finished,FadeOut,Opening,Dialogue,Closing,Reveal,Choice,TravelOut,TravelIn};
// Wskazówki wynikają z przebytych tras i ustawienia zwierciadeł w zapisanym świecie.
enum class TowerVisit {First,Repeat,Stairs,Gate,Owl,Shard};
struct TowerSequence {
    TowerVisit visit=TowerVisit::First;
    TowerPhase phase=TowerPhase::Finished;
    size_t line=0;float age=0,time=0;
    bool returning=false,revealed=false,arrivalPending=false,completionPending=false,offerDesert=false,desertArrivalPending=false;int fragments=1;bool offerVolcano=false,travelVolcano=false,offerMarsh=false,travelMarsh=false,missingMarshShard=false;
    static constexpr float FadeTime=.9f,OpeningTime=1.4f,ClosingTime=.45f,RevealTime=.7f;
    void enter(TowerPhase next){phase=next;age=0;revealed=false;}
    bool missingDesertShard=false,missingVolcanoShard=false,offerRidge=false,travelRidge=false;
    std::vector<std::string> finaleSpeech;
    void beginReturn(int parts=1,bool missingDesert=false,bool missingVolcano=false,const std::string& name=DefaultHeroName){
        *this={};fragments=parts;missingDesertShard=missingDesert;missingVolcanoShard=missingVolcano;
        returning=true;enter(TowerPhase::FadeOut);
        addressHero(name);
    }
    void addressHero(const std::string& name){
        finaleSpeech.clear();
        if(finale()&&name!=DefaultHeroName){
            const auto script=dialogue();
            for(size_t i=0;i<script.size;++i)finaleSpeech.push_back(addressedTo(script.lines[i].text,name));
        }
    }
    void beginTalk(bool offer=false,int parts=1,bool volcano=false,bool missingDesert=false,bool missingVolcano=false,bool marsh=false,bool missingMarsh=false,bool ridgeAvailable=false){*this={};offerRidge=ridgeAvailable;offerMarsh=marsh;missingMarshShard=missingMarsh;offerDesert=offer;offerVolcano=volcano;fragments=parts;missingDesertShard=missingDesert;missingVolcanoShard=missingVolcano;enter(TowerPhase::Dialogue);}
    bool chooseRidge(){if(phase!=TowerPhase::Choice||!offerRidge)return false;travelRidge=true;enter(TowerPhase::TravelOut);return true;}
    bool chooseMarsh(){if(phase!=TowerPhase::Choice||!offerMarsh)return false;travelMarsh=true;enter(TowerPhase::TravelOut);return true;}
    bool chooseVolcano(){if(phase!=TowerPhase::Choice||!offerVolcano)return false;travelVolcano=true;enter(TowerPhase::TravelOut);return true;}
    bool chooseDesert(){if(phase!=TowerPhase::Choice||!offerDesert)return false;travelVolcano=false;enter(TowerPhase::TravelOut);return true;}
    bool takeDesertArrival(){bool value=desertArrivalPending;desertArrivalPending=false;return value;}
    bool active()const{return phase!=TowerPhase::Finished;}
    // Reveal is already saved with its own clock. Only the fifth return
    // reveals the credits instead of the playable tower.
    bool credits()const{return finale()&&phase==TowerPhase::Reveal;}
    bool chamber()const{return returning&&(phase==TowerPhase::Opening||phase==TowerPhase::Dialogue||phase==TowerPhase::Closing||credits());}
    StoryDialogueView dialogue()const{
        // Numer ostatniego strażnika nie zawsze odpowiada liczbie zebranych odłamków.
        if(returning){
            if(fragments>=5)return storyDialogue(RidgeReturnDialogue);
            if(fragments==4)return missingDesertShard?storyDialogue(MarshReturnMissingDesertDialogue):storyDialogue(MarshReturnDialogue);
            if(fragments==3)return missingDesertShard?storyDialogue(VolcanoReturnMissingDesertDialogue):storyDialogue(VolcanoReturnDialogue);
            if(fragments==2)return missingVolcanoShard?storyDialogue(DesertReturnAfterVarkhorDialogue):storyDialogue(DesertReturnDialogue);
            return storyDialogue(TowerReturnDialogue);
        }
        if(fragments>=5)return storyDialogue(RidgeCompletedTalk);
        if(missingDesertShard){
            if(missingMarshShard)return storyDialogue(DesertAndMarshPendingTalk);
            if(missingVolcanoShard)return storyDialogue(DesertAndVolcanoPendingTalk);
            if(fragments==4)return storyDialogue(MarshMissingDesertTalk);
            return fragments==3?storyDialogue(VolcanoMissingDesertTalk):storyDialogue(DesertShardPendingTalk);
        }
        if(missingMarshShard)return storyDialogue(MarshShardPendingTalk);
        if(missingVolcanoShard)return storyDialogue(VolcanoShardPendingTalk);
        if(fragments==4){
            switch(visit){
                case TowerVisit::Shard:return storyDialogue(RidgeShardPendingTalk);
                case TowerVisit::Owl:return storyDialogue(RidgeOwlTalk);
                case TowerVisit::Gate:return storyDialogue(RidgeGateTalk);
                case TowerVisit::Stairs:return storyDialogue(RidgeStairsTalk);
                default:return storyDialogue(MarshCompletedTalk);
            }
        }
        if(fragments==3)return visit==TowerVisit::Repeat?storyDialogue(MarshRevisitTalk):storyDialogue(VolcanoCompletedTalk);
        if(offerVolcano)return visit==TowerVisit::Repeat?storyDialogue(VolcanoRevisitTalk):storyDialogue(VolcanoTalkDialogue);
        if(fragments==2)return storyDialogue(DesertCompletedTalk);
        return visit==TowerVisit::Repeat?storyDialogue(DesertRevisitTalk):storyDialogue(TowerTalkDialogue);
    }
    size_t lineCount()const{return dialogue().size;}
    StoryLine current()const{
        auto cue=dialogue().lines[line];
        if(finale()&&line<finaleSpeech.size())cue.text=finaleSpeech[line].c_str();
        return cue;
    }
    bool finale()const{return returning&&fragments==5;}
    float readingTime()const{
        const float speech=story_speech::duration(current().text);
        if(finale())return std::max(3.2f,speech+2.35f);
        return std::max(5.f,speech+2.8f);
    }
    bool textComplete()const{return revealed||age>=story_speech::duration(current().text);}
    std::string visibleText()const{return revealed?current().text:story_speech::visible(current().text,age);}
    void nextLine(){if(line+1<lineCount()){line++;enter(TowerPhase::Dialogue);}else enter(returning?TowerPhase::Closing:(offerDesert||offerVolcano||offerMarsh||offerRidge)?TowerPhase::Choice:TowerPhase::Finished);}
    void advance(){
        if(phase==TowerPhase::Opening){enter(TowerPhase::Dialogue);return;}
        if(phase!=TowerPhase::Dialogue||age<.15f)return;
        if(!textComplete())revealed=true;else nextLine();
    }
    void completeReturn(){enter(TowerPhase::Finished);completionPending=true;}
    void skip(){
        if(credits()){
            if(age>=.65f)completeReturn();
            return;
        }
        if(phase!=TowerPhase::Opening&&phase!=TowerPhase::Dialogue&&phase!=TowerPhase::Choice)return;
        // Skipping the conversation and skipping the credits are separate actions.
        if(finale())enter(TowerPhase::Reveal);
        else enter(returning?TowerPhase::Closing:TowerPhase::Finished);
    }
    float summitLookTime()const{return finale()?2.45f:0.f;}
    void update(float dt){
        if(!active()||!std::isfinite(dt)||dt<=0)return;
        age+=std::min(dt,.1f);time+=std::min(dt,.1f);
        if(phase==TowerPhase::FadeOut&&age>=summitLookTime()+FadeTime){enter(TowerPhase::Opening);arrivalPending=true;}
        else if(phase==TowerPhase::Opening&&age>=OpeningTime)enter(TowerPhase::Dialogue);
        else if(phase==TowerPhase::Dialogue&&age>=readingTime())nextLine();
        else if(phase==TowerPhase::TravelOut&&age>=FadeTime){enter(TowerPhase::TravelIn);desertArrivalPending=true;}
        else if(phase==TowerPhase::TravelIn&&age>=1.2f)enter(TowerPhase::Finished);
        else if(phase==TowerPhase::Closing&&age>=ClosingTime)enter(TowerPhase::Reveal);
        else if(phase==TowerPhase::Reveal&&age>=(credits()?dawn_finale::CreditsTime:RevealTime))completeReturn();
    }
    bool takeArrival(){bool value=arrivalPending;arrivalPending=false;return value;}
    bool takeCompletion(){bool value=completionPending;completionPending=false;return value;}
    float fade()const{
        if(phase==TowerPhase::TravelOut)return storyEase(age/FadeTime);
        if(phase==TowerPhase::TravelIn)return 1-storyEase(age/1.2f);
        if(phase==TowerPhase::FadeOut)return storyEase(std::max(0.f,age-summitLookTime())/FadeTime);
        if(phase==TowerPhase::Opening)return 1-storyEase(age/.8f);
        if(phase==TowerPhase::Closing)return storyEase(age/ClosingTime);
        if(credits())return std::max(1-storyEase(age/1.1f),storyEase((age-dawn_finale::CreditsTime+1.4f)/1.4f));
        if(phase==TowerPhase::Reveal)return 1-storyEase(age/RevealTime);
        return 0;
    }
};
}
