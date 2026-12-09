#pragma once

namespace tower_paint {
constexpr int FirstStair=23;

// Swap the color art during startup. The decoded image remains the source for
// picking and hover outlines, so they use exactly the alpha drawn on screen.
inline bool apply(Texture2D texture,Image& source,int index,const char* dedicatedPaint=nullptr){
    const std::string path=dedicatedPaint&&FileExists(dedicatedPaint)?dedicatedPaint:
                           TextFormat("assets/sprites/tower-paint/%02d.png",index);
    if(!texture.id||!FileExists(path.c_str()))return false;
    Image painted=LoadImage(path.c_str());
    if(!painted.data)return false;
    if(painted.width!=texture.width||painted.height!=texture.height){
        UnloadImage(painted);
        return false;
    }
    ImageFormat(&painted,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    if(painted.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8){
        UnloadImage(painted);
        return false;
    }
    // FBO color attachments are drawn with an inverted source rectangle.
    ImageFlipVertical(&painted);
    UpdateTexture(texture,painted.data);
    ImageFlipVertical(&painted);
    UnloadImage(source);
    source=painted;
    return true;
}
}
