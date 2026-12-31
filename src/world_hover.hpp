#pragma once
#include "sprite_outline.hpp"

std::array<std::vector<unsigned char>,PropTypeCount> propMasks;
// Moving plants need the original fractional coverage, in addition to
// the binary silhouette from which the gold outline is built.
std::array<std::vector<unsigned char>,PropTypeCount> movingPropAlpha;
std::array<Texture2D,PropTypeCount> propOutlines{};

void initHoverArt(){
 nearby_portraits::init();
 plant_filter::load();
 for(int type=0;type<PropTypeCount;type++){
  Image source=LoadImageFromTexture(propArt[type].texture);
  if(!source.data)continue;
  ImageFormat(&source,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  const auto* pixels=static_cast<const Color*>(source.data);
  const int w=source.width,h=source.height,radius=int(3*w/(180*propArtScale(type)));
  auto& mask=propMasks[type];mask.resize(w*h);
  auto& alpha=movingPropAlpha[type];
  if(tree_wind::moves(type)){
   prop_coverage::profiles[type].prepare(propArt[type].texture,pixels,true);
   alpha.resize(w*h);
  }
  for(int y=0;y<h;y++){
   const Color* row=pixels+(h-1-y)*w;
   for(int x=0;x<w;x++){
    mask[y*w+x]=row[x].a>=160?255:0;
    if(!alpha.empty())alpha[y*w+x]=row[x].a;
   }
  }
  UnloadImage(source);
  Image border=GenImageColor(w,h,BLANK);auto* out=static_cast<Color*>(border.data);
  sprite_outline::paint(out,w,w,h,{radius,1,1,0,1},[&](int i){return mask[i];});
  propOutlines[type]=sprite_outline::uploadMask(border);UnloadImage(border);SetTextureFilter(propArt[type].texture,TEXTURE_FILTER_BILINEAR);SetTextureFilter(propOutlines[type],TEXTURE_FILTER_BILINEAR);
 }
}
void unloadHoverArt(){nearby_portraits::unload();for(auto texture:propOutlines)if(texture.id)UnloadTexture(texture);}

// Reject distant objects before evaluating terrain height, animation, sorting
// or hit masks. The flat envelope includes the full relief and pixel snapping.
// Shadows keep a wider envelope than the drawing and mouse passes.
struct WorldView {
    Vector2 origin=screenFlat({0,0});
    float left=0,right=WorldW,top=0,bottom=WorldH;
    float rise=game.inRidge()?300.f:terrain_height::MaxPixels;
    explicit WorldView(const Vector2* pointer=nullptr){
        if(pointer){left=right=pointer->x;top=bottom=pointer->y;}
    }
    bool nearPoint(V at,float half,float above,float below)const{
        const float x=origin.x+(at.x-at.y)*40;
        if(x<left-half-3||x>right+half+3)return false;
        const float y=origin.y+(at.x+at.y)*20;
        return y>=top-below-60&&y<=bottom+above+rise+3;
    }
    bool prop(const Prop& p,bool shadows=false)const{
        const float s=std::max(1.f,propArtSize(p));
        return nearPoint(p.pos,(shadows?265.f:135.f)*s,235*s,85*s);
    }
    bool actor(const Enemy& e)const{
        // Include grounded remains, airborne bosses, smoke and long casts.
        const float margin=enemyBoss(e.type)||!e.alive?360.f:275.f;
        return nearPoint(e.pos,margin,margin,margin);
    }
};
// Anchors are at the feet. A large body, an airborne owl or the end of a
// swing can still occupy the screen after its anchor has crossed the edge.
// This is only a broad phase. The cursor still tests the painted body.
inline Rectangle liveEnemyBounds(const Enemy& e,Vector2 p){
 const bool boss=enemyBoss(e.type);
 const float half=boss?224.f:170.f;
 const float above=e.type==CopperOwl?e.owlFlightHeight()+155.f:
                   std::max(boss?230.f:177.f,enemyInfo(e.type).visualHeight+68.f);
 const float below=boss?120.f:85.f;
 return {p.x-half,p.y-above,2*half,above+below};
}
inline Rectangle fallenEnemyBounds(const Enemy& e,Vector2 p){
 if(e.corpseGrounded()&&fallen_art::cachedBody(e.type))return cachedCorpseBounds(e,p);
 // The owl's release follows its own altitude curve. A falling treant
 // spreads its branches and Varkhor's dust continues past his shoulders.
 auto area=liveEnemyBounds(e,p);
 if(e.type==CopperOwl)return {area.x,p.y-350,area.width,470};
 if(e.type==VolcanoBossType&&!e.corpseGrounded())return {p.x-300,area.y,600,area.height};
 return area;
}
std::vector<DrawObject> worldDrawOrder(bool includeAmbient=false,const Vector2* pointer=nullptr) {
    std::vector<DrawObject> objects;
    if(game.inTower()){
        for(int i=0;i<int(towerFurnishings(game.towerFloor).size());i++){V p=towerFurnishings(game.towerFloor)[i].pos;objects.push_back({p.x+p.y,7,i});}
        if(game.towerFloor==0)objects.push_back({MagePosition.x+MagePosition.y,6,0});
        if(game.stairPresent(1))objects.push_back({TowerStairUp.x+TowerStairUp.y,8,1});
        if(game.stairPresent(-1))objects.push_back({TowerStairDown.x+TowerStairDown.y,8,-1});objects.push_back({game.player.x+game.player.y,2,0});
        std::stable_sort(objects.begin(),objects.end(),[](const auto& a,const auto& b){return a.depth<b.depth;});return objects;
    }
    const WorldView view(pointer);
    objects.reserve((pointer?16:128)+game.duneDust.size()+game.boulderImpacts.size()*guardian_break::Pieces);
    for(int i=0;i<int(game.props.size());i++)if(view.prop(game.props[i]))objects.push_back({game.props[i].pos.x+game.props[i].pos.y,0,i});
    for(int i=0;i<int(game.enemies.size());i++){
        const auto& enemy=game.enemies[i];
        if(!view.actor(enemy))continue;
        const float depth=enemy.alive?(enemy.owlOverhead()?.20f:0.f):-.03f;
        objects.push_back({enemy.pos.x+enemy.pos.y+depth,enemy.alive?1:4,i});
    }
    objects.push_back({game.player.x+game.player.y,2,0});
    for(int i=0;i<TreasureCount;i++)if(game.chests[i].location==game.location)objects.push_back({game.chests[i].pos.x+game.chests[i].pos.y,9,i});
    for(int k=0;k<Game::ShrineCount;k++)if(const auto* s=game.shrine(k);s&&view.nearPoint(s->pos,55,155,25))
        objects.push_back({s->pos.x+s->pos.y,shrine_art::DrawType,k});
    if(game.hasFountains())for(int i=0;i<FountainCount;i++)objects.push_back({game.fountains()[i].x+game.fountains()[i].y,12,i});
    for(int i=0;i<int(game.fireballs.size());i++)objects.push_back({game.fireballs[i].pos.x+game.fireballs[i].pos.y,3,i});
    for(int i=0;i<int(game.cinders.size());i++)objects.push_back({game.cinders[i].pos.x+game.cinders[i].pos.y,14,i});
    for(int i=0;i<int(game.venomGlobs.size());i++)objects.push_back({game.venomGlobs[i].pos.x+game.venomGlobs[i].pos.y,15,i});
    for(int i=0;i<int(game.enemies.size());i++)if(marsh_roots_art::visibleMiss(game.enemies[i])){
        const auto at=game.enemies[i].keeperRootsTarget;
        objects.push_back({at.x+at.y+game.elevation(at)*.8f,MarshRootPatchDrawType,i});
    }
    if(game.marshRootsRemaining>0&&!game.rootBound()){
        const auto at=game.marshRootsAnchor;
        objects.push_back({at.x+at.y+game.elevation(at)*.8f,MarshRootPatchDrawType,-1});
    }
    for(int i=0;i<int(game.duneDust.size());i++){
        const V at=game.duneDust[i].center();
        objects.push_back({at.x+at.y+game.elevation(at)*.8f,16,i});
    }
    for(int i=0;i<int(game.arrows.size());i++)objects.push_back({game.arrows[i].pos.x+game.arrows[i].pos.y,5,i});
    for(int i=0;i<int(game.boulders.size());i++)objects.push_back({game.boulders[i].pos.x+game.boulders[i].pos.y,10,i});
    for(int i=0;i<int(game.boulderImpacts.size());i++)for(int piece=0;piece<guardian_break::Pieces;piece++){
        const auto& impact=game.boulderImpacts[i];auto q=guardian_break::sample(piece,impact.progress());
        if(q.alpha>0)objects.push_back({impact.pos.x+impact.pos.y+q.y/20,11,i*guardian_break::Pieces+piece});
    }
    for(auto& object:objects){V p{};bool grounded=true;
        switch(object.type){case 0:p=game.props[object.index].pos;break;case 1:case 4:p=game.enemies[object.index].pos;break;case 2:p=game.player;break;
        case shrine_art::DrawType:p=game.shrine(object.index)->pos;break;
        case 9:p=game.chests[object.index].pos;break;case 12:p=game.fountains()[object.index];break;
        case 3:p=game.fireballs[object.index].pos;break;case 5:p=game.arrows[object.index].pos;break;case 14:p=game.cinders[object.index].pos;break;
        case 15:p=game.venomGlobs[object.index].pos;break;
        case 10:p=game.boulders[object.index].pos;break;case 11:p=game.boulderImpacts[object.index/guardian_break::Pieces].pos;break;default:grounded=false;}
        if(grounded)object.depth+=game.elevation(p)*.8f;
    }
    if(includeAmbient){
        ridge_art::appendPorchWalls(objects);
        ridge_art::appendBridgePosts(objects);
        forest_squirrels::appendVisible(objects);
        desert_tumbleweeds::appendVisible(objects);
        marsh_pond_life::appendVisible(objects);
    }
    std::stable_sort(objects.begin(),objects.end(),[](const auto& a,const auto& b){return a.depth<b.depth;});
    return objects;
}

bool worldPointerAllowed(Vector2 p) {
    if(!gameplayInputAllowed())return false;
    if(!CheckCollisionPointRec(p,{0,116,WorldW,WorldH-222.f}))return false;
    if(archetype(game.equipment[0].kind)==Kind::Bow&&CheckCollisionPointRec(p,{195,112,515,36}))return false;
    if(shrine_art::overTimer(p))return false;
    if(minimapPan.held||overMinimap(p))return false;
    if(developerSummonHudHit(p))return false;
    if(CheckCollisionPointRec(p,journalRect()))return false;
    if(game.messageTime>0&&!weaponWheelOpen&&CheckCollisionPointRec(p,messageRect()))return false;
    return true;
}

struct PropMaskRow {
    const unsigned char* pixels=nullptr;
    float left=0,pixelsPerPoint=0;
    int width=0;
    const unsigned char* lower=nullptr;
    float fraction=0;
    plant_filter::Axis axis{};
    int shift=0,weight=0;
    plant_filter::View camera{};
    plant_filter::Roots roots{};
    const unsigned char* image=nullptr;
    int v=0,height=0;
    int coverage(float x)const{
        if(axis.step){
            const int u=axis.at(camera.column(x))-shift-128;
            if(u<-128||u>=width*256-128)return 0;
            const int at=std::clamp(u,0,(width-1)*256);
            const int i=at>>8,j=std::min(i+1,width-1),t=at&255;
            auto sample=[&](const unsigned char* row){return row[i]*(256-t)+row[j]*t;};
            if(image){
                const int fy=std::clamp(roots.source(u+128,v)-128,0,(height-1)*256);
                const auto* row=image+(fy>>8)*width;
                const auto* next=row+((fy>>8)+1<height?width:0);
                return (sample(row)*(256-(fy&255))+sample(next)*(fy&255)+32768)>>16;
            }
            return (sample(pixels)*(256-weight)+sample(lower)*weight+32768)>>16;
        }
        const float local=(x-left)*pixelsPerPoint;
        if(!pixels||local<0||local>=width)return 0;
        if(!lower)return pixels[int(local)];
        // Approximate the native sampler on drivers without the shared filter.
        const float u=std::clamp(local-.5f,0.f,float(width-1));
        const int i=int(u),j=std::min(i+1,width-1);
        auto sample=[&](const unsigned char* row){return row[i]+(row[j]-row[i])*(u-i);};
        const float top=sample(pixels);
        return int(top+(sample(lower)-top)*fraction+.5f);
    }
    bool contains(float x)const{return coverage(x)>=160;}
};
PropMaskRow propMaskRow(const Prop& prop,Vector2 base,float worldY){
    const float size=propArtSize(prop);
    const float sourceY=(worldY-base.y)/size+propFootRow(prop.type);
    const auto texture=propArt[prop.type].texture;
    const auto& pixels=propMasks[prop.type];
    if(pixels.empty())return {};
    const auto& alpha=movingPropAlpha[prop.type];
    if(!alpha.empty()&&plant_filter::shader.id){
        const int step=graphicsQuality.detail().plantStep;
        const auto view=plant_filter::view;
        const plant_filter::Grid grid(view,base,size,texture,step);
        const int v=grid.y.at(view.row(worldY));
        if(v<0||v>=grid.height)return {};
        const int y=v/grid.band*step,end=std::min(230,y+step);
        const auto& wind=tree_wind::samples(prop,game.time);
        auto bend=[&](int row){return grid.bend(tree_wind::cached?wind.bends[row/5]:treeBend(prop,float(row),game.time));};
        const int at=std::clamp(v-128,0,(texture.height-1)*256);
        const int i=at>>8,j=std::min(i+1,texture.height-1);
        PropMaskRow result{alpha.data()+i*texture.width,0,0,texture.width,alpha.data()+j*texture.width,0,
                grid.x,grid.shift(v,bend(y),bend(end)),at&255,view};
        if(v>176*grid.density*plant_filter::Subtexel){
            result.roots=plant_filter::Roots::at(prop,size,grid.density);
            result.image=alpha.data();result.v=v;result.height=texture.height;
        }
        return result;
    }
    if(sourceY<0||sourceY>=230)return {};
    const int row=int(sourceY*texture.height/230);
    if(prop.type==RidgeMirror){
        const int index=game.ridgeMirrorAt(prop.pos,.01f);
        if(index>=0){
            const float width=180*size*ridge_art::mirrorWidth(index,sourceY);
            return {pixels.data()+row*texture.width,base.x-width*.5f,texture.width/width,texture.width};
        }
    }
    if(!alpha.empty()){
        const float shift=treeShift(prop,sourceY,game.time);
        const float v=std::clamp(sourceY*texture.height/230-.5f,0.f,float(texture.height-1));
        const int first=int(v),second=std::min(first+1,texture.height-1);
        return {alpha.data()+first*texture.width,base.x+(shift-90)*size,texture.width/(180*size),texture.width,
                alpha.data()+second*texture.width,v-first};
    }
    return {pixels.data()+row*texture.width,base.x-90*size,texture.width/(180*size),texture.width};
}
bool calderaTreeContains(const caldera_tree_fit::Mount& mount,Vector2 point){
    const auto pixel=mount.local(point);
    const auto texture=propArt[mount.type].texture;
    const auto& mask=propMasks[mount.type];
    if(pixel.x<0||pixel.x>=180||pixel.y<0||pixel.y>=230||mask.empty())return false;
    const int x=int(pixel.x*texture.width/180),y=int(pixel.y*texture.height/230);
    return mask[y*texture.width+x];
}
bool propContains(const Prop& prop,Vector2 point) {
    if(prop.type==13&&volcano_art::gateFrame().id)return volcano_art::portalContains(prop,point);
    if(volcanoSceneryProp(prop.type))return volcano_art::propContains(prop,point);
    if(caldera_tree_fit::supports(prop.type))return calderaTreeContains(caldera_tree_fit::mount(prop,screen(prop.pos)),point);
    return propMaskRow(prop,screen(prop.pos),point.y).contains(point.x);
}
template<class Row,class Pixel>
float occluderOpacity(Rectangle art,Vector2 player,actor_art::Silhouette& silhouette,Row startRow,Pixel contains){
    const Rectangle heroBounds={player.x-actor_art::Silhouette::Width,player.y-156,
                                actor_art::Silhouette::Width*2,actor_art::Silhouette::Height*2};
    if(!CheckCollisionRecs(art,heroBounds))return 1.f;
    if(!silhouette.ready){
        const auto heroRig=std::find_if(actor_art::frameRigs.begin(),actor_art::frameRigs.end(),
                                       [](const auto& entry){return entry.first==0;});
        if(heroRig==actor_art::frameRigs.end()||!heroRig->second.overlapsArt(art))return 1.f;
        heroRig->second.rasterize(silhouette);
    }
    // Incidental contact with a leaf or a weapon tip does not hide the hero.
    const int hidden=std::max(12,(silhouette.count+9)/10);
    int covered=0;
    for(int row=silhouette.top;row<=silhouette.bottom;row++){
        const float y=silhouette.point(0,row).y;
        if(y<art.y||y>=art.y+art.height)continue;
        if(!startRow(y))continue;
        for(int col=silhouette.left;col<=silhouette.right;col++){
            if(!silhouette.has(col,row))continue;
            const Vector2 point=silhouette.point(col,row);
            if(contains(point)&&++covered>=hidden)return .38f;
        }
    }
    return 1.f;
}
float propOpacity(const Prop& prop,Vector2 base,Vector2 player,bool inFront,actor_art::Silhouette& silhouette){
    if(!inFront)return 1.f;
    const float size=propArtSize(prop);
    const bool settled=caldera_tree_fit::supports(prop.type);
    const Rectangle art={base.x-110*size,base.y-propFootRow(prop.type)*size,220*size,(settled?260:230)*size};
    const bool atlas=(prop.type==13&&volcano_art::gateFrame().id)||volcanoSceneryProp(prop.type);
    const auto fit=settled?caldera_tree_fit::mount(prop,base):caldera_tree_fit::Mount{};
    PropMaskRow mask{};
    return occluderOpacity(art,player,silhouette,[&](float y){
        if(atlas||settled)return true;
        mask=propMaskRow(prop,base,y);
        return mask.pixels!=nullptr;
    },[&](Vector2 point){
        if(settled&&atlas)return volcano_art::propMask(prop,fit.local(point));
        return settled?calderaTreeContains(fit,point):atlas?propContains(prop,point):mask.contains(point.x);
    });
}

WorldHover pickWorld(Vector2 point) {
    WorldHover hit;
    if(!worldPointerAllowed(point))return hit;
    PlayClock::View view(playClock,game,PlayClock::Pass::Pointer);
    V world=toWorld(point);
    hit.tile={std::round(world.x),std::round(world.y)};
    hit.tileValid=hit.tile.x>=0&&hit.tile.x<MapSize&&hit.tile.y>=0&&hit.tile.y<MapSize;
    if(game.inTower())hit.tileValid=game.walkable(hit.tile);
    // Reverse of the actual drawing order: never select an enemy through a tree.
    auto objects=worldDrawOrder(false,&point);
    for(auto it=objects.rbegin();it!=objects.rend();++it){
        if(it->type==10||it->type==11||it->type==16||it->type==MarshRootPatchDrawType)continue; // Effects do not obstruct inspection.
        if(it->type==3||it->type==5||it->type==14||it->type==15)continue; // Projectiles do not obstruct mouse inspection.
        V position{};bool touched=false;HoverKind kind=HoverKind::None;int id=it->index;
        if(it->type==shrine_art::DrawType){
            position=game.shrine(id)->pos;kind=HoverKind::Shrine;
            touched=shrine_art::contains(id,screen(position),point);
        }else if(it->type==12){
            position=game.fountains()[it->index];kind=HoverKind::Fountain;touched=fountain_art::contains(it->index,point);
        }else if(it->type==9){
            const auto& chest=game.chests[it->index];position=chest.pos;id=chest.id;kind=HoverKind::Chest;
            touched=treasureContains(chest,point);
        }else if(it->type==6){
            position=MagePosition;Vector2 p=screen(position);kind=HoverKind::Mage;
            touched=eldrin_art::contains(p,point,game.time);
        }else if(it->type==7){
            position=towerFurnishings(game.towerFloor)[it->index].pos;Vector2 p=screen(position);int type=towerFurnishings(game.towerFloor)[it->index].type;
            kind=HoverKind::TowerObject;
            touched=tower_furniture::contains(type,p,point,game.time,game.towerFloor);
        }else if(it->type==8){
            position=it->index==1?TowerStairUp:TowerStairDown;Vector2 p=screen(position);kind=HoverKind::TowerStair;
            touched=tower_stairs::contains(it->index,p,point);
        }else if(it->type==0){
            const Prop& prop=game.props[it->index];position=prop.pos;
            touched=propContains(prop,point);kind=HoverKind::Prop;
        }else if(it->type==1){
            const Enemy& e=game.enemies[it->index];position=e.pos;
            Vector2 p=livingEnemyScreen(e);kind=HoverKind::Enemy;id=e.id;
            if(CheckCollisionPointRec(point,liveEnemyBounds(e,p))){
                touched=actor_art::drawEnemy(e,p.x,p.y,BLANK,&point);
            }
        }else if(it->type==4){
            const Enemy& e=game.enemies[it->index];position=e.pos;kind=HoverKind::Corpse;id=e.id;
            Vector2 p=screen(position);
            const CorpseSupport support(e,p);
            if(CheckCollisionPointRec(point,support.bounds(fallenEnemyBounds(e,p))))touched=support.draw(e,BLANK,&point);
        }else{
            position=game.player;Vector2 p=screen(position);
            if(CheckCollisionPointRec(point,{p.x-112,p.y-140,224,182})){
                touched=actor_art::drawPlayer(game,p.x,p.y,1,nullptr,&point);
            }
        }
        if(touched){
            hit.tile={std::round(position.x),std::round(position.y)};hit.tileValid=true;
            hit.kind=kind;hit.index=kind==HoverKind::None?-1:id;return hit;
        }
    }
    for(auto it=game.ground.rbegin();it!=game.ground.rend();++it){
        if(!game.groundVisible(*it))continue;
        Vector2 p=screen(it->pos);
        if(!it->value.empty()&&CheckCollisionPointRec(point,{p.x-16,p.y-30,32,34})){
            hit.kind=HoverKind::Ground;hit.index=it->id;
            hit.tile={std::round(it->pos.x),std::round(it->pos.y)};hit.tileValid=true;return hit;
        }
    }
    for(auto it=game.forage.rbegin();it!=game.forage.rend();++it){
        if(game.inTower())break;
        Vector2 p=screen(it->pos);
        if(!it->value.empty()&&wildMushroomContains(p,point)){
            hit.kind=HoverKind::Forage;hit.index=it->id;hit.tile={std::round(it->pos.x),std::round(it->pos.y)};hit.tileValid=true;return hit;
        }
    }
    return hit;
}

// E acts on one nearest target. A mouse click can still reach a second
// object when their interaction circles overlap.
const char* towerActionKeys(WorldHover hit){
    const bool ready=hit.kind==HoverKind::TowerStair?game.stairReachable(hit.index):
                     hit.kind==HoverKind::TowerObject&&game.towerObjectReachable(hit.index);
    if(!ready)return nullptr;
    const auto target=nearestTowerTarget();
    return target.kind==hit.kind&&target.index==hit.index?"E / LPM / PPM":"LPM / PPM";
}

// The cursor and inspection panel describe the same action, including
// temporary locks. Avoid advertising a use that the input handler rejects.
struct FieldHint {
 const char* suffix;
 const char* detail;
};
inline const char* fieldWaitHint(){
 if(game.rolling())return "Poczekaj na koniec uniku.";
 if(game.heroImmobilized())return "Poczekaj na uwolnienie.";
 return "Poczekaj, aż odzyskasz kontrolę.";
}
inline FieldHint shrineOrFountainHint(WorldHover hit){
 const bool shrine=hit.kind==HoverKind::Shrine;
 const int i=hit.index;
 const auto* gift=shrine?game.shrine(i):nullptr;
 if(shrine){
  if(!gift)return {"",""};
  if(gift->spent)return {" · wygasła",""};
 }else{
  if(!game.hasFountains()||i<0||i>=FountainCount)return {"",""};
  if(game.fountainSpent(i))return {" · wyczerpane","Moc źródła została wykorzystana."};
 }
 if(!game.canUseFieldObject())return {"",fieldWaitHint()};
 if(gift&&game.shrineSeconds(i)>0)
  return {" · dar wciąż działa","Poczekaj, aż poprzedni dar wygaśnie."};
 const V at=gift?gift->pos:game.fountains()[i];
 if(distance(game.player,at)>(gift?Game::ShrineRange:FountainUseRange))
  return {" · podejdź bliżej","Podejdź bliżej (maks. 2,5 pola)."};
 if(!gift&&game.fountainResourceFull(i))
  return i==0?FieldHint{" · pełna mana","Mana jest pełna. Źródło zachowuje moc."}
             :FieldHint{" · pełne zdrowie","Zdrowie jest pełne. Źródło zachowuje moc."};
 return {" · E / LPM / PPM","Użyj E / LPM / PPM."};
}

void drawHoveredName() {
    if(hovered.kind!=HoverKind::Prop&&hovered.kind!=HoverKind::Corpse&&hovered.kind!=HoverKind::Forage&&hovered.kind!=HoverKind::Mage&&hovered.kind!=HoverKind::TowerObject&&hovered.kind!=HoverKind::TowerStair&&hovered.kind!=HoverKind::Chest&&hovered.kind!=HoverKind::Fountain&&hovered.kind!=HoverKind::Shrine)return;
    std::string name;Color color=Gold;
    if(hovered.kind==HoverKind::Shrine){
        const auto* s=game.shrine(hovered.index);if(!s)return;
        name=std::string(Game::ShrineTypes[hovered.index].name)+shrineOrFountainHint(hovered).suffix;
        color=s->spent?Muted:shrine_art::accent(hovered.index);
    }else if(hovered.kind==HoverKind::Fountain){
        if(!game.hasFountains()||hovered.index<0||hovered.index>=FountainCount)return;
        name=std::string(game.fountainLabel(hovered.index))+shrineOrFountainHint(hovered).suffix;
        color=hovered.index==0?Blue:rgb(238,123,123);
    }
    else if(hovered.kind==HoverKind::TowerStair||hovered.kind==HoverKind::TowerObject){
        const bool stair=hovered.kind==HoverKind::TowerStair;
        const auto& room=towerFurnishings(game.towerFloor);
        if(!game.inTower()||(!stair&&(hovered.index<0||hovered.index>=int(room.size()))))return;
        const int type=stair?-1:room[hovered.index].type;
        name=stair?(hovered.index==1?"Schody w górę":"Schody w dół"):towerObjectName(type);
        if(stair||towerInteractive(type)){
            if(const auto* keys=towerActionKeys(hovered))name+=" · "+std::string(keys);
            else if(game.towerUseAllowed())name+=" · podejdź bliżej";
        }
    }
    else if(hovered.kind==HoverKind::Chest){
        const auto* c=game.findChest(hovered.index);if(!c)return;
        name="Skrzynia skarbów";
        if(c->opened&&!Game::lootCount(c->loot))name+=" · pusta";
        else if(game.canUseFieldObject()&&game.openedChest!=c->id)name+=game.chestReachable(c->id)?" · E / LPM / PPM":" · podejdź bliżej";
    }
    else if(hovered.kind==HoverKind::Mage){name=game.mageReachable()?"Eldrin · E / PPM: porozmawiaj":"Eldrin · podejdź bliżej";}
    else if(hovered.kind==HoverKind::Corpse){
        Enemy* e=game.findCorpse(hovered.index);if(!e)return;
        name=e->type==CopperOwl?std::string("Miedziana Sowa"):std::string("Ciało: ")+enemyInfo(e->type).name;
        if(e->type==CopperOwl&&e->dying())name+=" · zaczekaj na lądowanie";
        else if(!Game::lootCount(e->loot))name+=e->type==CopperOwl?" · odpoczywa":" · brak łupu";
        else if(game.canUseFieldObject()&&game.openedCorpse!=e->id)name+=game.corpseReachable(e->id)?" · PPM":" · podejdź bliżej";
    }else if(hovered.kind==HoverKind::Forage){
        name="Borowik · pospolity · +10 HP";color=WHITE;
    }else{
        const auto& prop=game.props[hovered.index];
        name=propInfo(prop.type).name;
        if(prop.type==13&&game.canUseFieldObject())name+=game.portalReachable(prop.pos)?" · E / PPM":" · podejdź bliżej";
    }
    float width=textWidth(name,14)+24;
    float x=std::clamp(mouse.x+18,8.f,WorldW-width-8),y=std::clamp(mouse.y+18,118.f,WorldH-172.f);
    panel({x,y,width,30},rgb(12,22,25,248));txt(name,x+12,y+7,14,color);
}

