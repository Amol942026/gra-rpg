#pragma once

// Private to the five-fragment return. The observatory in the prologue,
// the other tower visits and the playable balcony keep their own art.
namespace ember::dawn_finale {
inline Texture2D gallery{},land{},jewel{};
inline void loadPaint(){
    auto plate=[](const char* path){
        Texture2D tex=LoadTexture(path);
        if(tex.id){
            GenTextureMipmaps(&tex);
            SetTextureFilter(tex,TEXTURE_FILTER_TRILINEAR);
            SetTextureWrap(tex,TEXTURE_WRAP_CLAMP);
        }
        return tex;
    };
    gallery=plate("assets/media/serce-switu-scena/observatory.png");
    land=plate("assets/media/serce-switu-scena/valley.png");
    jewel=plate("assets/media/serce-switu-scena/heart.png");
}
inline void unloadPaint(){
    for(auto* tex:{&gallery,&land,&jewel}){
        if(tex->id)UnloadTexture(*tex);
        *tex={};
    }
}
}
