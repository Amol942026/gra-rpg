#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>
#include "story_speech.hpp"
#include "hero_name.hpp"

namespace ember {
enum class IntroPhase { Finished, Opening, Dialogue, Charging, Departing, Arriving };
struct StoryLine {bool mage;const char* text;};
inline constexpr std::array<StoryLine,12> IntroDialogue={{
    {true,"Podejdź do okna, Wędrowcze. Widzisz te szczeliny nad doliną? Wczoraj była tylko jedna."},
    {false,"Widać je nawet z mojej wsi. O świcie wilki z Kniei wpadły między domy. Pierwszy raz widziałem, żeby to one się bały."},
    {true,"Mają czego. Te czerwone rysy to pęknięcia w Pieczęci Popiołu. Jeśli puści, demony z Otchłani zejdą prosto w dolinę."},
    {false,"Utrzymasz ją, Eldrinie?"},
    {true,"Wczoraj wystarczyło jedno zaklęcie. Dziś rzuciłem już trzy. Tylko moc, która stworzyła Pieczęć, może ją odnowić."},
    {false,"Gdzie jej szukać?"},
    {true,"W Sercu Świtu. Dawno temu podzielono je na pięć części i rozesłano do różnych krain. Każda ma swojego strażnika. Musimy odzyskać wszystkie."},
    {false,"Ty pilnuj Pieczęci. Ja zajmę się strażnikami. Który jest najbliżej?"},
    {true,"Kamienny Strażnik. Znajdziesz go w Ruinach Mchu na północy Wielkiej Kniei. Gdy tylko weźmiesz odłamek, przywołam cię do wieży."},
    {false,"I zostaw mi światło w oknie. Dobrze czasem spojrzeć z drogi i wiedzieć, że ktoś czeka."},
    {true,"Ta lampa będzie płonąć, aż przyniesiesz ostatni odłamek. Masz moje słowo."},
    {true,"Ruszaj więc."}
}};

// Reveal complete UTF-8 characters, including Polish letters, never half a glyph.
inline size_t storyGlyphCount(std::string_view text){
    size_t count=0;for(unsigned char c:text)if((c&0xc0)!=0x80)count++;return count;
}
inline std::string storyPrefix(std::string_view text,size_t glyphs){
    size_t at=0,count=0;
    while(at<text.size()&&count<glyphs){at++;while(at<text.size()&&(static_cast<unsigned char>(text[at])&0xc0)==0x80)at++;count++;}
    return std::string(text.substr(0,at));
}
inline float storyEase(float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);}
struct IntroSequence {
    IntroPhase phase=IntroPhase::Finished;
    size_t line=0;
    float age=0,time=0;
    bool revealed=false,arrivalPending=false;
    static constexpr float OpeningTime=1.8f,ChargeTime=1.6f,DepartTime=.9f,ArrivalTime=2.f;
    std::string greeting;
    void begin(const std::string& name=DefaultHeroName){
        greeting=addressedTo(IntroDialogue[0].text,name);
        phase=IntroPhase::Opening;line=0;age=time=0;revealed=arrivalPending=false;}
    bool active()const{return phase!=IntroPhase::Finished;}
    bool chamber()const{return active()&&phase!=IntroPhase::Arriving;}
    StoryLine current()const{
        auto cue=IntroDialogue[line];
        if(!line&&!greeting.empty())cue.text=greeting.c_str();
        return cue;
    }
    float readingTime()const{return std::max(5.f,story_speech::duration(current().text)+2.8f);}
    bool textComplete()const{return revealed||age>=story_speech::duration(current().text);}
    std::string visibleText()const{return revealed?current().text:story_speech::visible(current().text,age);}
    void enter(IntroPhase next){phase=next;age=0;revealed=false;}
    void nextLine(){if(line+1<IntroDialogue.size()){line++;enter(IntroPhase::Dialogue);}else enter(IntroPhase::Charging);}
    void advance(){
        if(phase==IntroPhase::Opening){enter(IntroPhase::Dialogue);return;}
        if(phase!=IntroPhase::Dialogue||age<.15f)return;
        if(!textComplete())revealed=true;else nextLine();
    }
    void skip(){
        if(phase!=IntroPhase::Opening&&phase!=IntroPhase::Dialogue)return;
        line=IntroDialogue.size()-1;enter(IntroPhase::Charging);
    }
    void update(float dt){
        if(!active()||!std::isfinite(dt)||dt<=0)return;
        dt=std::min(dt,.1f);age+=dt;time+=dt;
        if(phase==IntroPhase::Opening&&age>=OpeningTime)enter(IntroPhase::Dialogue);
        else if(phase==IntroPhase::Dialogue&&age>=readingTime())nextLine();
        else if(phase==IntroPhase::Charging&&age>=ChargeTime)enter(IntroPhase::Departing);
        else if(phase==IntroPhase::Departing&&age>=DepartTime){enter(IntroPhase::Arriving);arrivalPending=true;}
        else if(phase==IntroPhase::Arriving&&age>=ArrivalTime)enter(IntroPhase::Finished);
    }
    bool takeArrival(){bool pending=arrivalPending;arrivalPending=false;return pending;}
    float fade()const{
        if(phase==IntroPhase::Departing)return storyEase(age/DepartTime);
        if(phase==IntroPhase::Arriving)return 1-storyEase(age/.45f);
        if(phase==IntroPhase::Opening)return 1-storyEase(age/.8f);
        return 0;
    }
};
}
