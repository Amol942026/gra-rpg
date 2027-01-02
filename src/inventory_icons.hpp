#pragma once
#include "items.hpp"
#include "raylib.h"

// Preloaded 2D item illustrations. Each atlas follows stable Kind ordering;
// the equipment cells stay fixed as the remaining item art is introduced.
namespace inventory_icons {
inline Texture2D shard{},scoutAtlas{},bookAtlas{},atlas{},lootAtlas{},ammoAtlas{},trophyAtlas{};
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
inline constexpr int LegacyEquipmentCount=ember::EquipmentKindCount-ember::BookCount-ember::ProtectiveGearCount-ember::RegionalGearCount;
inline constexpr int Height=(LegacyEquipmentCount+Columns-1)/Columns*Cell;
inline constexpr int GearColumns=ember::ProtectiveGearCount+ember::OpenHelmetKinds.size();
inline constexpr int RegionalWeapons=5,RegionalWear=ember::SetWidth-RegionalWeapons;
inline constexpr int GearCells=GearColumns+RegionalWear*ember::RegionalGearCount/ember::SetWidth+1;
inline constexpr int GearWidth=Cell*GearColumns,GearHeight=Cell*((GearCells+GearColumns-1)/GearColumns);
static_assert(GearWidth<=2048&&GearHeight<=2048&&WeaponCell*((ember::WeaponKindCount+WeaponColumns-1)/WeaponColumns)<=2048);
inline constexpr int gearCell(ember::Kind kind){
    if(kind==ember::Kind::ScoutBoots)return GearCells-1;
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
    if(!scoutAtlas.id){
        Image set=LoadImage("assets/media/zestaw-zwiadowcy/wyprawa.png");
        if(set.data&&set.width==1536&&set.height==1024){
            ImageAlphaPremultiply(&set);
            scoutAtlas=LoadTextureFromImage(set);
        }
        if(set.data)UnloadImage(set);
        if(scoutAtlas.id){
            GenTextureMipmaps(&scoutAtlas);
            SetTextureFilter(scoutAtlas,TEXTURE_FILTER_TRILINEAR);
            SetTextureWrap(scoutAtlas,TEXTURE_WRAP_CLAMP);
        }
    }
    if(!bookAtlas.id){
        loadAtlas(bookAtlas,"assets/media/grimuar/codices.png",512,512);
        if(bookAtlas.id){
            GenTextureMipmaps(&bookAtlas);
            SetTextureFilter(bookAtlas,TEXTURE_FILTER_TRILINEAR);
            SetTextureWrap(bookAtlas,TEXTURE_WRAP_CLAMP);
        }
    }
    loadAtlas(atlas,"assets/sprites/equipment-icons.png",Width,Height);
    if(!lootAtlas.id){
        Image loot=LoadImage("assets/sprites/loot-icons.png");
        if(loot.data&&loot.width==LootWidth&&loot.height==LootHeight){
            lootAtlas=LoadTextureFromImage(loot);
            if(lootAtlas.id)SetTextureFilter(lootAtlas,TEXTURE_FILTER_BILINEAR);
        }
        // Filter the isolated shard before releasing the CPU copy of the atlas.
        const int i=lootCell(ember::Kind::DawnShard);
        if(lootAtlas.id&&!shard.id&&i>=0){
            ImageCrop(&loot,{float(i%LootColumns*Cell),float(i/LootColumns*Cell),Cell,Cell});
            ImageAlphaPremultiply(&loot);
            shard=LoadTextureFromImage(loot);
            if(shard.id){
                GenTextureMipmaps(&shard);
                SetTextureFilter(shard,TEXTURE_FILTER_TRILINEAR);
                SetTextureWrap(shard,TEXTURE_WRAP_CLAMP);
            }
        }
        if(loot.data)UnloadImage(loot);
    }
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
    if(value.kind==ember::Kind::DawnShard&&shard.id){
        const auto a=Fade(WHITE,alpha).a;
        BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
        DrawTexturePro(shard,{0,0,Cell,Cell},{x-24*scale,y-24*scale,48*scale,48*scale},{},0,{a,a,a,a});
        native_world::endBlendMode();
        return true;
    }
    if(scoutAtlas.id){
        using ember::Kind;
        int cell=-1;
        switch(value.kind){
        case Kind::Sword:cell=0;break;
        case Kind::Armor:cell=1;break;
        case Kind::ScoutBoots:cell=2;break;
        case Kind::Shield:cell=3;break;
        case Kind::Boots:cell=4;break;
        case Kind::Bow:cell=5;break;
        default:break;
        }
        if(cell>=0){
            const auto opacity=Fade(WHITE,alpha).a;
            const float size=scale*((cell==0||cell==5)?45.f:42.f);
            BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
            DrawTexturePro(scoutAtlas,{float(cell%3*512),float(cell/3*512),512,512},
                           {x-size*.5f,y-size*.5f,size,size},{},0,{opacity,opacity,opacity,opacity});
            native_world::endBlendMode();
            return true;
        }
    }
    if(ember::isGrimoire(value.kind)){
        if(!bookAtlas.id)return false;
        int n=ember::bookIndex(value.kind);
        DrawTexturePro(bookAtlas,{float(n%2*256),float(n/2*256),256,256},
                       {x-23*scale,y-23*scale,46*scale,46*scale},{},0,Fade(WHITE,alpha));
        return true;
    }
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
    if(shard.id)UnloadTexture(shard);
    shard={};
    if(scoutAtlas.id)UnloadTexture(scoutAtlas);
    scoutAtlas={};
    if(bookAtlas.id)UnloadTexture(bookAtlas);
    bookAtlas={};
    if(atlas.id)UnloadTexture(atlas);
    if(lootAtlas.id)UnloadTexture(lootAtlas);
    if(trophyAtlas.id)UnloadTexture(trophyAtlas);
    if(ammoAtlas.id)UnloadTexture(ammoAtlas);
    if(weaponAtlas.id)UnloadRenderTexture(weaponAtlas);
    if(gearAtlas.id)UnloadRenderTexture(gearAtlas);
    atlas={};lootAtlas={};ammoAtlas={};trophyAtlas={};weaponAtlas={};gearAtlas={};
}
}
