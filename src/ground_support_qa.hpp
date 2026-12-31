#pragma once
// Run with the existing shrine review, including the final game camera,
// pointer, animation clock and native readback.
template<class Check,class Capture>
inline void reviewFoundations(const fs::path& out,std::ostream& log,Check check,Capture capture){
 using namespace caldera_tree_fit;
 const auto before=game;
 constexpr int W=232,H=196;
 Image pools=GenImageColor(2*W,3*H,BLACK),slopes=GenImageColor(5*W,2*H,BLACK);
 check(fountain_art::flow>=0,"animated restoration pool shader links");
 auto record=[&](Image& sheet,int x,int y,V pos){
  auto im=capture();
  const auto point=screen(pos);
  if(im.data){
   ImageDraw(&sheet,im,{point.x-W/2,point.y-146,W,H},{float(x*W),float(y*H),W,H},WHITE);
   UnloadImage(im);
  }else check(false,"read scene");
 };
 auto stand=[](V pos){
  for(V offset:{V{1.46f,-1.46f},V{-1.46f,1.46f},V{1.95f,0},V{-1.95f,0},V{0,1.95f},V{0,-1.95f}}){
   if(game.walkable(pos+offset)){game.player=pos+offset;return;}
  }
  game.player=pos+V{1.46f,-1.46f};
 };
 int row=0;
 for(auto realm:FieldRealms){
  game=Game(19334);game.activateField(realm);game.messageTime=0;
  game.time=2.21f;mouse={};hovered={};
  const int index=regionIndex(realm);
  int samples=0,mounted=0,inclined=0,chests=0,shrines=0;
  float error=0,maskError=0,largest=-1;
  int logPoints=0;float logError=0,logSlope=0;
  V worst{},example{};
  const auto measure=[&](const Mount& fit,V pos){
   for(int i=1;i<Mount::Cols-1;i++){
    const float px=fit.xs[i],dx=(px-fit.foot.x)*fit.size;
    const bool trunk=fit.type==ForestDecorationStart;
    const float bearing=trunk?logFeet[i-1].y:fit.foot.y;
    const float pier=fit.type==VolcanoDecorationStart+4?-.28f*dx:0.f;
    const float dy=(bearing-fit.foot.y)*fit.size+pier;
    const auto ref=ground_support::Surface(pos,fit.base).sample(dx,dy);
    const auto actual=fit.vertex(px,bearing);
    const float gap=std::hypot(actual.x-ref.x,actual.y+pier-ref.y);
    error=std::max(error,gap);
    if(trunk){
     logError=std::max(logError,gap);
     logSlope=std::max(logSlope,std::abs(ref.y-fit.base.y-dy));
     const auto hit=fit.local(actual);
     maskError=std::max(maskError,std::hypot(hit.x-logFeet[i-1].x,hit.y-bearing));
     logPoints++;
    }
    for(float a:{-.88f,-.27f,.16f,.67f}){
     const float x=px+7,y=fit.foot.y+a*(fit.height-fit.foot.y);
     const auto v=fit.local(fit.vertex(x,y));
     maskError=std::max(maskError,std::hypot(x-v.x,y-v.y));samples++;
    }
   }
  };
  const auto examine=[&](const Foundation& f,V pos){if(f.raised)measure(f.m,pos);};
  for(const auto& prop:game.props){
   const auto at=screen(prop.pos);const float size=propArtSize(prop);
   const ground_support::Surface foot(prop.pos,at);
   const float span=std::abs(foot.sample(-35*size,0).y-foot.sample(35*size,0).y);
   inclined+=span>1;
   if(supports(prop.type)){
    measure(mount(prop,at),prop.pos);mounted++;
    if(span>largest){largest=span;worst=prop.pos;}
   }else if(largest<0){worst=prop.pos;largest=span;}
   const auto center=foot.sample(0,0);
   error=std::max(error,std::abs(center.y-at.y));
  }
  for(const auto& c:game.chests)if(c.location==realm){
   const auto at=screen(c.pos);
   examine({c.pos,at,treasure_art::bounds(c,at),23},c.pos);chests++;
  }
  for(int i=0;i<Game::ShrineCount;i++)if(auto* s=game.shrine(i)){
   const auto at=screen(s->pos);
   examine({s->pos,at,shrine_art::bounds(at),30},s->pos);shrines++;
   if(i==0)example=s->pos;
  }
  if(realm==WorldLocation::Forest){
   log<<"Sloping logs: contacts "<<logPoints<<" max rise "<<logSlope<<" max error "<<logError<<'\n';
   check(logPoints>=int(std::size(logFeet))&&logSlope>1&&logError<.01f,"both ends of fallen logs rest on the terrain at their own depth");
  }
  check(shrines==Game::ShrineCount&&chests>0,"all interactive pedestals and chests are present");
  stand(worst);record(slopes,index,0,worst);
  stand(example);record(slopes,index,1,example);
  if(game.hasFountains()){
   for(int id=0;id<FountainCount;id++){
    const V pos=game.fountains()[id];stand(pos);
    const auto at=screen(pos);
    const auto base=fountain_art::support(id,at);
    examine(base,pos);
    game.hp=12;game.mana=5;game.messageTime=0;
    record(pools,id,row,pos);
    const auto poolPixels=[&](){
     auto frame=capture();
     std::array<Color,35*13> pixels{};
     for(int y=0;y<13;y++)for(int x=0;x<35;x++)
      pixels[y*35+x]=GetImageColor(frame,int(at.x)-17+x,int(at.y)-31+y);
     UnloadImage(frame);return pixels;
    };
    const auto lit=poolPixels();game.time+=.21f;
    const auto ripples=poolPixels();
    int moved=0,wet=0;
    for(int k=0;k<int(lit.size());k++){
     const Color v=lit[k];
     wet+=id?v.r>v.b+35:v.b>v.r+35;
     moved+=std::abs(int(v.r)-ripples[k].r)+std::abs(int(v.b)-ripples[k].b)>7;
    }
    check(wet>330&&moved>110,"the filled bowl has moving ripples and the correct resource colour");
    const auto hit=pickWorld({at.x,at.y-27});
    check(hit.kind==HoverKind::Fountain&&hit.index==id,"the visible pool selects its own fountain");
    check(game.useFountain(id)&&game.fountainDraining(id)>0&&
          (id?game.hp==game.maxHp():game.mana==game.maxMana()),"a full bowl restores its resource once");
    // Run the clock of the level, including the shrinking fluid and the dry pose.
    for(int n=0;n<27;n++)game.update(.05f,{},false);
    const auto dry=poolPixels();
    int changed=0;
    for(int k=0;k<int(dry.size());k++)changed+=std::abs(int(lit[k].b)-dry[k].b)+std::abs(int(lit[k].r)-dry[k].r)>30;
    check(changed>340,"draining exposes the bottom of the bowl");
    check(game.fountainSpent(id)&&game.fountainDraining(id)==0&&!game.useFountain(id),"the empty fountain cannot be used twice");
   }
   ++row;
  }
  log<<"Footprints "<<index<<" props "<<game.props.size()<<" tilted "<<inclined<<" fitted "<<mounted
     <<" widestDelta "<<largest<<" at "<<worst.x<<","<<worst.y<<" samples "<<samples<<" contactError "<<error<<" pointerError "<<maskError<<'\n';
  check(error<.01f&&maskError<.02f,"ground samples match the bases and their inverse UVs");
 }
 check(row==3&&ExportImage(pools,(out/"fontanny.png").string().c_str()),"export six filled bowls");
 check(ExportImage(slopes,(out/"zbocza.png").string().c_str()),"export supports on five maps");
 UnloadImage(pools);UnloadImage(slopes);
 game=before;
}
