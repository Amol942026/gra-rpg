#pragma once
#include <initializer_list>
#include <map>
#include <memory>
#include <string_view>

class Typography {
    std::map<std::pair<int,int>,Font> fonts;
    float pixelScale=1;
    static const char* path(bool title){return title?"assets/Cinzel-Bold.ttf":"assets/Lato-Bold.ttf";}
    Font& font(float logicalSize,bool title,std::string_view text,const unsigned char* data=nullptr,int bytes=0) {
        int pixels=std::max(10,int(std::round(logicalSize*pixelScale)));
        // Real bold outlines at every size. Body labels and prose share an
        // atlas, including callers that explicitly request bold nameplates.
        // The two large sizes only draw the title on the menu and the
        // first credit card. Keep their ink at native resolution without
        // allocating an entire alphabet at these sizes. A different label
        // still gets the complete face, even at the same pixel height.
        constexpr std::string_view logo=" ?EMBRFALembrfal"; // EMBERFALL and Emberfall
        const bool wordmark=title&&(logicalSize==76||logicalSize==92)&&
                            text.find_first_not_of(logo)==std::string_view::npos;
        int style=wordmark?2:title?1:0;
        auto key=std::make_pair(style,pixels);
        auto it=fonts.find(key);
        if(it==fonts.end()){
            std::vector<int> codes;
            if(wordmark)codes.assign(logo.begin(),logo.end());
            else{
                for(int c=32;c<384;c++)codes.push_back(c);
                // Dialogue, loot prompts and menu keys use punctuation beyond Latin Extended-A.
                for(char32_t c:std::u32string_view(U"—–„”…←↑→↓"))codes.push_back(int(c));
            }
            Font f=data&&bytes>0
                ?LoadFontFromMemory(".ttf",data,bytes,pixels,codes.data(),int(codes.size()))
                :LoadFontEx(path(title),pixels,codes.data(),int(codes.size()));
            // Coverage is antialiased in the glyph itself. Sample it one-to-one;
            // do not blur it a second time with bilinear texture filtering.
            SetTextureFilter(f.texture,TEXTURE_FILTER_POINT);
            it=fonts.emplace(key,f).first;
        }
        return it->second;
    }
    // Read each TTF once per scale change. Raylib owns the resulting
    // atlases and glyphs, so the file buffer can go away immediately.
    void prepare(bool title,std::initializer_list<float> sizes){
        int bytes=0;
        std::unique_ptr<unsigned char,decltype(&UnloadFileData)> data(LoadFileData(path(title),&bytes),UnloadFileData);
        for(float size:sizes)font(size,title,{},data.get(),bytes);
    }
public:
    void clear(){for(auto& entry:fonts)UnloadFont(entry.second);fonts.clear();}
    void setScale(float s){
        if(std::abs(s-pixelScale)>.0001f){clear();pixelScale=s;}
        // Font atlas creation and GPU upload happen before active rendering,
        // including sizes first used by combat, tooltips and modal menus.
        if(fonts.empty()){
            prepare(false,{14.f,15.f,16.f,17.f,18.f,19.f,20.f,21.f,22.f,23.f,24.f});
            prepare(true,{14.f,15.f,17.f,20.f,21.f,22.f,23.f,24.f,25.f,26.f,27.f,28.f,29.f,30.f,31.f,32.f,34.f,39.f,76.f,92.f});
        }
    }
    size_t atlasCount()const{return fonts.size();}
    float width(const std::string& text,float size,bool title,bool /*bold*/=false){
        Font& f=font(size,title,text);
        return MeasureTextEx(f,text.c_str(),float(f.baseSize),title?1.f:0.f).x/pixelScale;
    }
    void draw(const std::string& text,float x,float y,float size,Color color,bool title,bool /*bold*/=false){
        Font& f=font(size,title,text);
        Vector2 p{std::round(x*pixelScale)/pixelScale,std::round(y*pixelScale)/pixelScale};
        DrawTextEx(f,text.c_str(),p,f.baseSize/pixelScale,title?1.f/pixelScale:0.f,color);
    }
};
