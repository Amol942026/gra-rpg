#pragma once
#include "items.hpp"
#include "raylib.h"

// Preloaded 2D item illustrations. Each atlas follows stable Kind ordering;
// the equipment cells stay fixed as the remaining item art is introduced.
namespace inventory_icons {
inline Texture2D atlas{},lootAtlas{},ammoAtlas{},trophyAtlas{};
inline constexpr int TrophyColumns=6,TrophyRows=4;
static_assert(TrophyColumns*TrophyRows==ember::TrophyIconCount);
inline constexpr int AmmoCell=256,AmmoColumns=2,AmmoRows=2;
static_assert(AmmoColumns*AmmoRows==ember::AmmoTypes.size());
inline RenderTexture2D weaponAtlas{},gearAtlas{};
inline constexpr int WeaponCell=96,WeaponColumns=8;
inline const auto weaponCells=[](){
    std::array<int,ember::ItemKindCount> result{};result.fill(-1);
    int cell=0;
    for(int kind=1;kind<ember::ItemKindCount;kind++)if(ember::gearSlot(ember::Kind(kind))==0)result[kind]=cell++;
    return result;
}();
inline int weaponCell(ember::Kind kind){
    const int id=int(kind);
    return id>=0&&id<ember::ItemKindCount?weaponCells[id]:-1;
}
inline constexpr int Cell=128,Columns=12,Width=Columns*Cell;
inline constexpr int LegacyEquipmentCount=ember::EquipmentKindCount-ember::ProtectiveGearCount-ember::RegionalGearCount;
inline constexpr int Height=(LegacyEquipmentCount+Columns-1)/Columns*Cell;
inline constexpr int GearColumns=ember::ProtectiveGearCount+ember::OpenHelmetKinds.size();
inline constexpr int RegionalWeapons=5,RegionalWear=ember::SetWidth-RegionalWeapons;
inline constexpr int GearCells=GearColumns+RegionalWear*ember::RegionalGearCount/ember::SetWidth;
inline constexpr int GearWidth=Cell*GearColumns,GearHeight=Cell*((GearCells+GearColumns-1)/GearColumns);
static_assert(GearWidth<=2048&&GearHeight<=2048&&WeaponCell*((ember::WeaponKindCount+WeaponColumns-1)/WeaponColumns)<=2048);
inline constexpr int gearCell(ember::Kind kind){
    if(ember::regionalGear(kind)){
        const int offset=(int(kind)-ember::FirstRegionalGear)%ember::SetWidth-RegionalWeapons;
        return offset<0?-1:GearColumns+ember::regionalSet(kind)*RegionalWear+offset;
    }
    if(ember::protectiveGear(kind))return int(kind)-ember::FirstProtectiveGear;
    for(size_t i=0;i<ember::OpenHelmetKinds.size();i++)
        if(ember::OpenHelmetKinds[i]==kind)return ember::ProtectiveGearCount+int(i);
    return -1;
}
inline constexpr int LootColumns=8,LootWidth=1024,LootHeight=384;
inline const auto cells=[](){
    std::array<int,ember::ItemKindCount> result{};result.fill(-1);int cell=0;
    for(int kind=1;kind<ember::ItemKindCount;kind++)if(ember::gearSlot(ember::Kind(kind))>=0)result[kind]=cell++;
    return result;
}();
inline int cell(ember::Kind kind){int id=int(kind);return id>=0&&id<ember::ItemKindCount?cells[id]:-1;}
inline const auto lootCells=[](){
    std::array<int,ember::ItemKindCount> result{};result.fill(-1);int cell=0;
    for(int kind=1;kind<ember::FirstSpecialArrow;kind++)if(ember::gearSlot(ember::Kind(kind))<0)result[kind]=cell++;
    return result;
}();
inline int lootCell(ember::Kind kind){int id=int(kind);return id>=0&&id<ember::ItemKindCount?lootCells[id]:-1;}
inline void loadAtlas(Texture2D& texture,const char* path,int width,int height){
    if(texture.id||!FileExists(path))return;
    texture=LoadTexture(path);
    if(texture.id&&(texture.width!=width||texture.height!=height)){UnloadTexture(texture);texture={};return;}
    if(texture.id)SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
}
inline void load(){
    loadAtlas(atlas,"assets/sprites/equipment-icons.png",Width,Height);
    loadAtlas(lootAtlas,"assets/sprites/loot-icons.png",LootWidth,LootHeight);
    if(!trophyAtlas.id){
        loadAtlas(trophyAtlas,"assets/media/trofea/trophies.png",Cell*TrophyColumns,Cell*TrophyRows);
        if(trophyAtlas.id){
            GenTextureMipmaps(&trophyAtlas);
            SetTextureFilter(trophyAtlas,TEXTURE_FILTER_TRILINEAR);
        }
    }
    if(!ammoAtlas.id){
        // Filter feather tips and thin shafts against transparent pixels, including at merchant size.
        Image arrows=LoadImage("assets/media/hud-wedrowca/strzaly.png");
        if(arrows.data&&arrows.width==AmmoColumns*AmmoCell&&arrows.height==AmmoRows*AmmoCell){
            ImageAlphaPremultiply(&arrows);
            ammoAtlas=LoadTextureFromImage(arrows);
        }
        if(arrows.data)UnloadImage(arrows);
        if(ammoAtlas.id){
            GenTextureMipmaps(&ammoAtlas);
            SetTextureFilter(ammoAtlas,TEXTURE_FILTER_TRILINEAR);
            SetTextureWrap(ammoAtlas,TEXTURE_WRAP_CLAMP);
        }
    }
}
inline bool draw(ember::Item value,float x,float y,float scale,float alpha,float pixelsPerUnit=1){
    if(value.empty())return false;
    if(ember::isAmmo(value.kind)){
        if(!ammoAtlas.id)return false;
        const int index=ember::ammoIndex(value.kind);
        // Most arrows sample the 32-pixel mip exactly in the bag. Give the
        // phoenix a longer, shallower flight so its two wings read separately
        // from the upright crescent, even without the red and blue colours.
        const bool phoenix=value.kind==ember::Kind::PhoenixArrow;
        const float side=std::round((phoenix?44:41)*scale*pixelsPerUnit)/pixelsPerUnit;
        const float left=std::round((x-side*.5f)*pixelsPerUnit)/pixelsPerUnit;
        const float top=std::round((y-side*.5f)*pixelsPerUnit)/pixelsPerUnit;
        const Rectangle source{float(index%AmmoColumns*AmmoCell),float(index/AmmoColumns*AmmoCell),AmmoCell,AmmoCell};
        const auto opacity=Fade(WHITE,alpha).a;
        BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
        DrawTexturePro(ammoAtlas,source,{left+side*.5f,top+side*.5f,side,side},{side*.5f,side*.5f},
                       phoenix?13.f:0.f,{opacity,opacity,opacity,opacity});
        native_world::endBlendMode();
        return true;
    }
    const int gear=gearCell(value.kind);
    if(gear>=0){
        if(!gearAtlas.id)return false;
        const Rectangle source{float(gear%GearColumns*Cell),float(GearHeight-(gear/GearColumns+1)*Cell),float(Cell),-float(Cell)};
        DrawTexturePro(gearAtlas.texture,source,{x-24*scale,y-24*scale,48*scale,48*scale},{},0,Fade(WHITE,alpha));
        return true;
    }
    const int weapon=weaponCell(value.kind);
    if(weapon>=0&&weaponAtlas.id){
        const auto texture=weaponAtlas.texture;
        const Rectangle source{float(weapon%WeaponColumns*WeaponCell),
            float(texture.height-(weapon/WeaponColumns+1)*WeaponCell),float(WeaponCell),-float(WeaponCell)};
        DrawTexturePro(texture,source,{x-24*scale,y-24*scale,48*scale,48*scale},{},0,Fade(WHITE,alpha));
        return true;
    }
    if(ember::regionalGear(value.kind))return false;
    int index=cell(value.kind),columns=Columns;Texture2D texture=atlas;
    if(ember::hasTrophyIcon(value.kind)){
        index=int(value.kind)-ember::FirstTrophyIcon;columns=TrophyColumns;texture=trophyAtlas;
    }else if(index<0){index=lootCell(value.kind);columns=LootColumns;texture=lootAtlas;}
    if(!texture.id||index<0)return false;
    Rectangle source{float(index%columns*Cell),float(index/columns*Cell),float(Cell),float(Cell)};
    const bool vial=ember::potionSlotFor(value.kind)>=0;
    const float halfW=(vial?14.f:24.f)*scale,halfH=(vial?18.f:24.f)*scale;
    DrawTexturePro(texture,source,{x-halfW,y-halfH,2*halfW,2*halfH},{0,0},0,Fade(WHITE,alpha));
    return true;
}
inline void unload(){
    if(atlas.id)UnloadTexture(atlas);
    if(lootAtlas.id)UnloadTexture(lootAtlas);
    if(trophyAtlas.id)UnloadTexture(trophyAtlas);
    if(ammoAtlas.id)UnloadTexture(ammoAtlas);
    if(weaponAtlas.id)UnloadRenderTexture(weaponAtlas);
    if(gearAtlas.id)UnloadRenderTexture(gearAtlas);
    atlas={};lootAtlas={};ammoAtlas={};trophyAtlas={};weaponAtlas={};gearAtlas={};
}
}
