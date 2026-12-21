#pragma once
template<class Check>void verifyFallenArt(Check check){
 fs::create_directories("qa-v39");check(fallen_art::prepared==fallen_art::CachedSpriteCount,"legacy and directional corpse textures and pointer masks are prepared before combat starts");
 int prepared=fallen_art::prepared;
 // Allow the whole painted cell above the feet, including a rolled boss on its side.
 // Keep the original amount of test space on either side and below the pivot.
 int above=151;
 for(int s=0;s<=BellKeeper-PeatToad;s++)
  above=std::max(above,int(std::ceil(marsh_turn_frames::AnchorY[s]*marsh_art::actorScale(s)))+4);
 const Vector2 pivot{135.f,float(above)};
 RenderTexture2D sample=LoadRenderTexture(270,above+79);
 for(int type=0;type<EnemyTypeCount;type++)for(int direction=0;direction<8;direction++){
  Enemy e{100+type,type,{},{},0,100};e.alive=false;e.animation.direction=Direction(direction);
  BeginTextureMode(sample);ClearBackground(BLANK);corpseArt(e,pivot.x,pivot.y);EndTextureMode();
  Image im=LoadImageFromTexture(sample.texture);ImageFlipVertical(&im);Color* pixels=LoadImageColors(im);int opaque=0,clipped=0,bad=0,probes=0;
  const auto area=fallenEnemyBounds(e,pivot);
  int outside=0;
  for(int y=0;y<im.height;y++)for(int x=0;x<im.width;x++){
   const auto a=pixels[y*im.width+x].a;
   opaque+=a>=240;clipped+=a>=240&&(x<3||y<3||x>=im.width-3||y>=im.height-3);
   outside+=a>=80&&!CheckCollisionPointRec({x+.5f,y+.5f},area);
  }
  for(int y=5;y<im.height-5;y+=5)for(int x=5;x<im.width-5;x+=5){
   bool solid=true,empty=true;for(int dy:{-2,0,2})for(int dx:{-2,0,2}){int alpha=pixels[(y+dy)*im.width+x+dx].a;solid&=alpha>=240;empty&=alpha<4;}
   if(!solid&&!empty)continue;Vector2 point{x+.5f,y+.5f};bool picked=corpseArt(e,pivot.x,pivot.y,BLANK,&point);bad+=solid?!picked:picked;probes++;
  }
  const std::string pose=" · "+std::to_string(type)+"/"+std::to_string(direction);
  check(!outside,("camera and cursor bounds include the fallen silhouette"+pose).c_str());
  check(opaque>100&&clipped==0,("detailed fallen body stays complete and visible"+pose+" (clipped "+std::to_string(clipped)+")").c_str());
  check(probes>900&&bad==0,("actual corpse pixels agree with physical hover and looting geometry"+pose).c_str());
  UnloadImageColors(pixels);UnloadImage(im);
 }
 UnloadRenderTexture(sample);check(fallen_art::prepared==prepared,"drawing and probing corpses never rebuilds meshes or uploads textures during combat");
 RenderTexture2D gallery=LoadRenderTexture(1400,860);BeginTextureMode(gallery);ClearBackground(Ink);
 txt("POKONANE BESTIE — NOWE POZY I SZCZEGÓŁY",24,20,27,Gold);
 for(int type=0;type<LegacyEnemyTypeCount;type++){
  float x=25+(type%4)*345.f,y=87+(type/4)*247.f;panel({x,y,330,227},Panel);
  center(enemyInfo(type).name,x+165,y+15,17,Gold);
  Enemy body{};body.alive=false;body.type=type;body.animation.direction=Direction::SE;
  rlPushMatrix();rlTranslatef(x+165,y+126,0);rlScalef(1.8f,1.8f,1);restingCorpseArt(body,0,0);rlPopMatrix();
  center("Ciało pozostaje źródłem łupu",x+165,y+191,14,Muted);
 }
 EndTextureMode();saveTexture(gallery,"qa-v39/fallen-bestiary.png");UnloadRenderTexture(gallery);
}
