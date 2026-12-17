#pragma once
#include <map>
#include <string_view>

class Typography {
    std::map<std::pair<int,int>,Font> fonts;
    float pixelScale=1;
    Font& font(float logicalSize,bool title,bool /*bold*/=false) {
        int pixels=std::max(10,int(std::round(logicalSize*pixelScale)));
        // Real bold outlines at every size. Body labels and prose share an
        // atlas, including callers that explicitly request bold nameplates.
        int style=title?1:0;
        auto key=std::make_pair(style,pixels);
        auto it=fonts.find(key);
        if(it==fonts.end()){
            std::vector<int> codes;
            for(int c=32;c<384;c++)codes.push_back(c);
            // Dialogue, loot prompts and menu keys use punctuation beyond Latin Extended-A.
            for(char32_t c:std::u32string_view(U"—–„”…←↑→↓"))codes.push_back(int(c));
            const char* path=title?"assets/Cinzel-Bold.ttf":"assets/Lato-Bold.ttf";
            Font f=LoadFontEx(path,pixels,codes.data(),int(codes.size()));
            // Coverage is antialiased in the glyph itself. Sample it one-to-one;
            // do not blur it a second time with bilinear texture filtering.
            SetTextureFilter(f.texture,TEXTURE_FILTER_POINT);
            it=fonts.emplace(key,f).first;
        }
        return it->second;
    }
public:
    void clear(){for(auto& entry:fonts)UnloadFont(entry.second);fonts.clear();}
    void setScale(float s){
        if(std::abs(s-pixelScale)>.0001f){clear();pixelScale=s;}
        // Font atlas creation and GPU upload happen before active rendering,
        // including sizes first used by combat, tooltips and modal menus.
        if(fonts.empty()){
            for(float size:{14.f,15.f,16.f,17.f,18.f,19.f,20.f,21.f,22.f,23.f,24.f})font(size,false);
            for(float size:{14.f,15.f,17.f,20.f,21.f,22.f,23.f,24.f,25.f,26.f,27.f,28.f,29.f,30.f,31.f,32.f,34.f,39.f,76.f,92.f})font(size,true);
        }
    }
    size_t atlasCount()const{return fonts.size();}
    float width(const std::string& text,float size,bool title,bool bold=false){
        Font& f=font(size,title,bold);
        return MeasureTextEx(f,text.c_str(),float(f.baseSize),title?1.f:0.f).x/pixelScale;
    }
    void draw(const std::string& text,float x,float y,float size,Color color,bool title,bool bold=false){
        Font& f=font(size,title,bold);
        Vector2 p{std::round(x*pixelScale)/pixelScale,std::round(y*pixelScale)/pixelScale};
        DrawTextEx(f,text.c_str(),p,f.baseSize/pixelScale,title?1.f/pixelScale:0.f,color);
    }
};
