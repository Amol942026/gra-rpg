#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
in vec2 scenePixel;
out vec4 finalColor;
uniform sampler2D texture0,peat,waterDetail,roadDetail,mistBanks;
uniform int peatRelief;
// 0 direct, 1 bake a static strip, 2 read dry ground or the soil below the water.
uniform int soilLayer;
uniform vec3 scroll;
uniform int surfaceDetail;
uniform vec2 origin;
uniform vec4 waterMotion;
uniform vec4 mistMotion;
uniform vec3 mistColor;
uniform int waterfowlPass;
uniform sampler2D noiseLattice;
uniform int useLattice;
const int MaxGroundLamps=8;
uniform int groundLampCount;
uniform vec3 groundLamps[MaxGroundLamps];
uniform vec3 lanternPole;
uniform float lanternHeight;
uniform int lanternReceiverPass;
uniform vec2 receiverBase;
const int BreakerKeys=31;
uniform vec4 shoreBreaker[BreakerKeys];
uniform float mapSize;
float seed(vec2 tile){return fract(sin(dot(tile,vec2(37.13,91.7)))*4375.73);}

float lanternPostShade(vec2 ground){
 float along=dot(ground,lanternPole.xy);
 float across=abs(dot(ground,vec2(-lanternPole.y,lanternPole.x)));
 float behind=max(0.,along-lanternPole.z);
 // The lit pane is broad enough to soften and widen the post's penumbra.
 return smoothstep(lanternPole.z-.015,lanternPole.z+.036,along)
       *(1.-smoothstep(.030+.049*behind,.053+.155*behind,across));
}

vec2 lanternLight(vec2 point){
 vec2 light=vec2(0.);
 for(int i=0;i<groundLampCount;++i){
  vec3 source=groundLamps[i];
  vec2 ground=(point-source.xy)*source.z*vec2(1.,2.);
  float radius2=dot(ground,ground);
  if(radius2>=1.)continue;
  float taper=1.-smoothstep(.30,1.,radius2);
  // The source is raised above the peat. Include distance and the angle of incidence.
  float distanceFactor=1.+3.6*radius2;
  float direct=taper/(distanceFactor*sqrt(distanceFactor));
  light+=vec2(direct*(1.-.91*lanternPostShade(ground)),.28*taper/(1.+2.2*radius2));
 }
 return min(light,vec2(1.30,.64));
}

vec3 litGround(vec3 color,vec2 light){
 if(light.x+light.y<=0.)return color;
 // Apply the straw-colored flame and warmer bounce to linearized ground reflectance.
 vec3 exposure=light.x*vec3(1.95,1.12,.46)+light.y*vec3(.85,.40,.12);
 vec3 reflectance=color*color;
 return sqrt(reflectance+(reflectance+vec3(.006,.004,.002))*exposure);
}

vec2 lanternOnSprite(vec2 pixel,vec2 base){
 vec2 light=vec2(0.);
 for(int i=0;i<groundLampCount;++i){
  vec3 source=groundLamps[i];
  // Use the receiver's foot for depth and the drawn pixel for lateral position and height.
  vec2 foot=(base-source.xy)*source.z*vec2(1.,2.);
  float radius2=dot(foot,foot);
  if(radius2>=1.)continue;
  float reach=1.-smoothstep(.38,1.,radius2);
  vec2 surface=vec2((pixel.x-source.x)*source.z,foot.y);
  float height=(base.y-pixel.y)*source.z;
  float separation=height-lanternHeight;
  float dist=1.+2.85*dot(surface,surface)+3.6*separation*separation;
  float direct=reach/(dist*sqrt(dist));
  light+=vec2(direct*(1.-.84*lanternPostShade(surface)),.23*reach/dist);
 }
 return min(light,vec2(1.15,.55));
}

float wispNoise(vec2 p){
 ivec2 tile=ivec2(floor(p));
 vec2 f=fract(p);
 f=f*f*(3.-2.*f);
 vec4 knots;
 // One lookup holds all four corners, with the original interpolation below.
 // The unsigned bounds check also rejects negative texel coordinates.
 ivec2 at=tile+ivec2(112,16);
 if(useLattice!=0&&all(lessThan(uvec2(at),uvec2(256u))))
  knots=texelFetch(noiseLattice,at,0);
 else{
  uvec2 cell=uvec2(tile);
  // Adjacent cells must get identical corner values even after shader optimization.
  uvec4 x=cell.x+uvec4(0u,1u,0u,1u),y=cell.y+uvec4(0u,0u,1u,1u);
  uvec4 hash=(x*1597334677u)^(y*3812015801u);
  hash=(hash^(hash>>16u))*0x7feb352du;
  hash=(hash^(hash>>15u))*0x846ca68bu;
  knots=vec4((hash^(hash>>16u))>>8u)*(1./16777215.);
 }
 float low=mix(knots.x,knots.y,f.x),high=mix(knots.z,knots.w,f.x);
 return mix(low,high,f.y);
}

// Each channel holds a different painted fog bank. The margins are transparent.
// Offset neighboring rows and change the scale, exposure and facing of each bank.
float mistBank(vec2 point,vec2 size,float offset){
 vec2 band=point/size+vec2(offset,offset*.61);
 band.x+=floor(band.y)*.413;
 vec2 cell=floor(band);
 float variant=fract(52.9829189*fract(dot(cell,vec2(.06711056,.00583715))+.13*offset));
 vec2 local=fract(band);
 vec2 edge=min(local,1.-local);
 vec2 uv=local-.5;
 uv.x*=variant>.5?-1.:1.;
 uv=uv*vec2(.98+.18*variant,.90+.25*variant)+vec2(.5,.53);
 uv=clamp(uv,0.,1.);
 vec2 body=textureLod(mistBanks,uv,4.85).rg;
 vec2 density=mix(body,textureLod(mistBanks,uv,3.8).rg,.30);
 float margin=smoothstep(0.,.11,edge.x)*smoothstep(0.,.18,edge.y);
 return mix(density.r,density.g,smoothstep(.23,.76,fract(variant*5.73)))*(.81+.19*variant)*margin;
}

vec4 floatingMist(vec2 s,vec2 tile,float basin,float boundary){
 if(mistMotion.w<=0.||basin>=2.95||boundary<=0.)return vec4(0.);
 vec2 rise=vec2(mistMotion.z/40.);
 float foot=textureLod(mistBanks,tile/mapSize,0.).b;
 if(foot==0.&&basin<-.60)return vec4(0.);
 if(surfaceDetail==1){
  float bank=mistBank(s+mistMotion.xy*vec2(16.,9.),vec2(405.,90.),.37);
  return vec4(mistColor,foot*(.24+.52*bank)*mistMotion.w*smoothstep(0.,2.1,boundary));
 }
 float middle=textureLod(mistBanks,(tile+rise*.46)/mapSize,0.).b;
 float upper=textureLod(mistBanks,(tile+rise)/mapSize,0.).b;
 if(foot+middle+upper<=0.)return vec4(0.);

 // Evaluate a traveling bend at each world position. Adjacent wisps curl and
 // unwind at different times while the base stays attached to its own water.
 vec2 wind=vec2(s.x+.17*s.y,s.y-.06*s.x);
 float phase=dot(wind,vec2(.013,.009));
 vec2 bend=vec2(cos(phase),sin(phase));
 vec2 current=vec2(dot(mistMotion.xy,bend),dot(mistMotion.xy,vec2(-bend.y,bend.x)));
 vec2 eddies=vec2(wispNoise(wind/vec2(138.,87.)+current*.23),
                  wispNoise(wind/vec2(95.,69.)-current.yx*.27+vec2(7.4,13.2)))-.5;
 vec2 lowAt=wind+vec2(16.,9.)*current+eddies*vec2(34.,20.);
 vec2 highAt=wind+vec2(-10.*current.y,12.*current.x+.45*mistMotion.z)+eddies.yx*vec2(48.,30.);
 float curl=surfaceDetail==2?0.:wispNoise((wind+16.*current.yx)/vec2(49.,37.))-.5;
 lowAt.y+=5.*curl;
 highAt.y+=9.*curl;
 // Let the higher banks cross the lower ribbons so their gaps fall in different places.
 float ribbon=mistBank(lowAt,vec2(405.,90.),.37);
 float plume=mistBank(highAt+vec2(0.,.065*wind.x),vec2(310.,101.),3.71);
 float veil=wispNoise(lowAt/vec2(234.,69.));
 float billow=surfaceDetail==2?veil:wispNoise(highAt/vec2(96.,48.)+vec2(.6,3.3));
 float haze=smoothstep(.22,.80,.72*veil+.28*billow);
 // Let the low veil connect neighboring banks while leaving wind-cut gaps between them.
 float low=foot*(.075+.45*haze+.18*ribbon);
 float body=middle*(.50*ribbon+.14*plume+.20*haze);
 float crown=upper*plume*(.45+.28*billow+.08*curl);
 float alpha=1.-(1.-low)*(1.-body)*(1.-crown);
 alpha*=mix(.78,1.,smoothstep(.0,.34,haze));
 float bankFade=(1.-smoothstep(.72,2.95,basin))*smoothstep(0.,2.1,boundary);
 // Cold, translucent vapor at the water, pearl highlights in raised curls.
 vec3 tint=mix(vec3(.46,.60,.66),mistColor,smoothstep(.18,.92,body+crown+.19*veil));
 return vec4(tint,alpha*bankFade*mistMotion.w);
}

vec3 breakingWave(vec2 s,vec2 p,float depth,float aa,vec2 slope,vec3 fine){
 float slope2=dot(slope,slope);
 if(depth<=.07||depth>=3.15||slope2<.08)return vec3(0.);
 float inverseSlope=inversesqrt(slope2);
 vec2 inward=slope*inverseSlope;
 // A strip of water approaching the same piece of bank shares one clock.
 vec2 edge=p+inward*min(3.3,depth*inverseSlope);
 float clock=waterMotion.z*.318309886+dot(edge,vec2(.032,-.026))
             +.10*sin(dot(edge,vec2(.29,.11)))+.055*cos(dot(edge,vec2(.13,-.37)));
 float phase=fract(clock);
 float lapSize=mix(.88,1.08,mod(floor(clock),2.));
 float exposure=.76+.24*abs(dot(inward,vec2(.8,.6)));
 float key=phase*float(BreakerKeys-1);
 int i=min(int(key),BreakerKeys-2);
 vec4 wave=mix(shoreBreaker[i],shoreBreaker[i+1],key-float(i));
 float front=depth-wave.x*lapSize+(fine.r-.35)*.12;
 float gaps=smoothstep(.19,.62,.60*fine.b+.40*fine.g+.16*sin(dot(edge,vec2(.94,-.57))));
 // A steep leading face and a longer, darker wake read as one small wave.
 float crest=wave.y*smoothstep(-.17-aa,-.018,front)*(1.-smoothstep(.035,.21+.09*gaps+aa,front));
 crest*=exposure*(.25+.75*gaps);
 float wake=wave.y*smoothstep(.13,.34,front)*(1.-smoothstep(.35,.68,front))*(.48+.52*gaps);
 float washDistance=depth-wave.z*lapSize;
 if(wave.w<=.001||abs(washDistance)>.75)return vec3(crest,0.,wake);

 // Carry the broken film away from the bank along its own normal.
 vec2 acrossBank=vec2(40.*(inward.x-inward.y),20.*(inward.x+inward.y));
 vec2 drift=acrossBank*(wave.z-.40)*lapSize;
 vec3 lace=textureLod(waterDetail,(s+drift)/vec2(154.,81.)+vec2(.23,.41),1.).rgb;
 float run=washDistance+(lace.r-.35)*.32;
 float spread=smoothstep(.45,1.05,wave.z);
 float sheet=smoothstep(-.18-aa,-.025,run)*(1.-smoothstep(.05,.24+.17*spread+aa,run));
 float loose=smoothstep(-.25,-.08,run)*(1.-smoothstep(.17,.48+.16*spread,run));
 float threads=smoothstep(.27,.64,.64*lace.b+.44*lace.r+.32*lace.g);
 float foam=wave.w*exposure*(sheet*(.17+.56*threads)*gaps+.18*loose*threads*threads);
 return vec3(crest,foam,wake);
}

// Shade mist only once the visible surface is known. Carrying its color
// and intermediate values across both the soil and wave passes is costly.
vec4 finishSurface(vec3 pigment,vec2 light,vec2 s,vec2 p,float basin,float boundary){
 vec4 vapor=floatingMist(s,p,basin,boundary);
 return vec4(mix(litGround(pigment,light),vapor.rgb,vapor.a),1.);
}

// A few loose tufts between the painted moss tussocks. Work in the same
// projected world pixels as the peat cache, even when only a strip is dirty.
vec3 sedge(vec3 under,vec2 s,float strength,float light){
 vec2 cell=vec2(19.,15.);
 vec2 site=s/cell;
 site.x+=.39*floor(site.y);
 vec2 id=floor(site);
 vec3 h=fract(id.xyx*vec3(.1031,.1030,.0973));
 h+=dot(h,h.yzx+33.33);
 vec3 rnd=fract((h.xxy+h.yzz)*h.zyx);
 if(rnd.x>strength)return under;
 vec2 p=(fract(site)-vec2(.5,.71))*cell;
 p-=(rnd.yz-.5)*vec2(6.7,2.4);
 float len=4.5+4.4*rnd.z;
 float lean=(rnd.y-.5)*4.2;
 vec2 q=vec2((p.x-1.6)*.27,(p.y-.35)*.63);
 vec3 color=under*(1.-.33*max(0.,1.-dot(q,q)));
 float opacity=0.;
 float shine=0.;
 for(int i=-2;i<=2;++i){
  float n=float(i);
  float blade=len*(1.-.146*abs(n))*(.81+.21*fract(17.3*rnd.y+n*.63));
  float t=clamp(-p.y/blade,0.,1.);
  float x=p.x-t*lean-n*(.51+1.24*t*t);
  float edge=(1.-smoothstep(.14,1.02,abs(x)+t*.33))
           *smoothstep(-.4,.85,-p.y)*(1.-smoothstep(blade-1.04,blade,-p.y));
  opacity=max(opacity,edge);
  shine=max(shine,edge*t*(1.-n*.11));
 }
 vec3 tips=mix(vec3(.34,.44,.185),vec3(.64,.59,.276),rnd.z)*(.79+.31*light);
 color=mix(color,vec3(.085,.116,.048),opacity*.91)+tips*shine;
 return mix(under,color,smoothstep(0.,.16,strength-rnd.x));
}

// Shade land and water first so cached and uncached pixels share one mist pass.
vec4 groundColor(vec2 s,vec2 p,vec4 m,float basin,float boundary,out vec2 lamp){
 float basinDepth=max(0.,-basin);
 float edgeWidth=min(.08,fwidth(basinDepth));
 vec2 macroUV=s/vec2(545.,258.);
 vec2 detailUV=mat2(.97,-.24,.24,.97)*macroUV*1.87+vec2(.31,.17);
 vec2 macroDx=dFdx(macroUV),macroDy=dFdy(macroUV);
 vec2 detailDx=dFdx(detailUV),detailDy=dFdy(detailUV);
 vec2 paint=s/vec2(538.,308.);
 vec2 bladeDx=dFdx(paint)*.63,bladeDy=dFdy(paint)*.63;
 vec2 crossPaint=mat2(.80,-.60,.60,.80)*paint+vec2(.37,.61);
 vec2 grainUV=mat2(.90,-.43,.43,.90)*paint*.58+.27;
 vec2 fineDx=dFdx(paint),fineDy=dFdy(paint);
 vec2 crossDx=dFdx(crossPaint),crossDy=dFdy(crossPaint);
 vec2 grainDx=dFdx(grainUV)*4.,grainDy=dFdy(grainUV)*4.;
 vec3 haze=vec3(0.);
 // RGBA16F alpha 1 marks dry ground. On the other pixels store
 // luminance relative to wet peat to keep detail around its mean.
 // The interval [-.26, .74] cannot collide with the dry marker.
 const float peatCentre=.26;
 vec4 soil=vec4(0.);
 lamp=vec2(0.);
 if(soilLayer!=1){
  haze=vec3(.65,.92,.80)*(.010+.007*sin((p.x+p.y)*.51+sin(p.y*.25)+waterMotion.w*.44));
  if(m.x>.34)lamp=lanternLight(s)*smoothstep(.34,.54,m.x);
 }
 if(soilLayer==2){
  // Keep the four extra texture units. The baked layer replaces the road
  // sampler in this pass. A water pixel still needs the animated shoreline.
  ivec2 size=textureSize(roadDetail,0);
  ivec2 uv=ivec2(scroll.xy+floor(scenePixel*scroll.z));
  if(uv.x>=size.x)uv.x-=size.x;
  if(uv.y>=size.y)uv.y-=size.y;
  soil=texelFetch(roadDetail,ivec2(uv.x,size.y-1-uv.y),0);
  if(soil.a==1.){
   return vec4(soil.rgb+haze,1.);
  }
 }
 // Reuse both peat samples from the cache even on the moving
 // waterline. The direct path also covers unsupported cache formats.
 vec4 peatBroad=vec4(0.);
 float patchBlend=0.;
 vec3 peatColor=vec3(0.);
 float grit=soil.a+peatCentre;
 if(soilLayer!=2){
  float peatPatch=sin(dot(p,vec2(.34,.15)))+.67*sin(dot(p,vec2(-.14,.42))+.9);
  vec4 peatFine=textureGrad(peat,paint,fineDx,fineDy);
  peatBroad=textureGrad(peat,crossPaint,crossDx,crossDy);
  patchBlend=smoothstep(-.36,.41,peatPatch);
  peatColor=mix(peatFine.rgb,peatBroad.rgb,patchBlend);
  grit=dot(peatColor,vec3(.25,.58,.17));
 }
 float grain=dot(textureGrad(peat,grainUV,grainDx,grainDy).rgb,vec3(.27,.55,.18));
 float mottling=clamp((grit-.23)*2.9+(grain-.26)*.7+.5,0.,1.);
 vec3 mud=peatColor*(.95+.17*grain)+vec3(.035,.044,.023)*(grain-.26);
 vec2 trackUV=s/vec2(482.,265.);
 vec2 gravelUV=1.86*mat2(.96,-.27,.27,.96)*trackUV+vec2(.31,.43);
 vec2 trackDx=dFdx(trackUV),trackDy=dFdy(trackUV);
 vec2 gravelDx=dFdx(gravelUV),gravelDy=dFdy(gravelUV);
 vec3 land=soilLayer==2?soil.rgb:mud;
 if(soilLayer!=2&&m.y>.015){
  vec3 earth=textureGrad(roadDetail,trackUV,trackDx,trackDy).rgb;
  vec3 grains=textureGrad(roadDetail,gravelUV,gravelDx,gravelDy).rgb;
  float moisture=mix(earth.b,grains.b,.42);
  float shoulder=3.*(1.-m.y)+.46*(moisture-.5)+.44*(mottling-.5)+.34*(grains.r-.32);
  float cover=1.-smoothstep(.72,2.39,shoulder);
  float verge=smoothstep(.68,1.32,shoulder)*(1.-smoothstep(1.74,2.39,shoulder));
  float turf=smoothstep(.40,.81,.56*mottling+.61*grains.r);
  cover*=1.-.43*turf*verge;
  float tone=clamp(.29+.27*moisture+.25*mottling,0.,1.);
  vec3 track=mix(vec3(.218,.190,.141),vec3(.416,.360,.259),tone);
  // The keyed ridge and pigment describe the same stone or reed at the same UV.
  track+=(earth.r-.39)*vec3(.228,.209,.166)+(earth.g-.50)*vec3(.123,.117,.094);
  track+=(grains.r-.39)*vec3(.046,.044,.034);
  float pebbles=smoothstep(.66,.95,earth.g)*smoothstep(.42,.78,earth.r);
  track+=vec3(.050,.052,.044)*pebbles;
  float damp=(1.-smoothstep(.45,.88,m.x))*(1.-smoothstep(.15,.55,moisture));
  track*=1.-.13*damp;
  float trodden=1.-smoothstep(.92,2.10,shoulder);
  land=mix(mud,track,cover*(.61+.39*trodden));
 }
 float edge=boundary+.26*sin(p.x+p.y*.41);
 float signedBank=basin+1.92*(grit-.30);
 float shoreDistance=min(signedBank,edge-.66);
 float depth=max(0.,-shoreDistance);
 // Wet peat carries the same terrain grain through both sides of the waterline.
 float feather=shoreDistance/mix(.93,1.14,mottling)+(grain-.28)*.48;
 float bank=smoothstep(-1.68,.92,feather);
 float wetness=1.-smoothstep(.08,1.62,feather);
 // Alpha carries painted blade relief separately from the peat pixels that
 // determine the wet shoreline, ripples and the verge of the causeway.
 if(soilLayer!=2&&peatRelief!=0&&feather>.93&&m.y<.53){
  float density=smoothstep(.93,1.79,feather)*(1.-smoothstep(.13,.53,m.y));
  // The atlas reserves the top of the height channel for painted leaf
  // edges. Both bands share the same camera-stable mip footprint.
  const float matHeight=229./255.;
  vec2 bevel=vec2(.0028,.0042);
  float painted=textureGrad(peat,paint,bladeDx,bladeDy).a;
  float height=min(painted/matHeight,1.);
  float nearEdge=min(textureGrad(peat,paint-bevel,bladeDx,bladeDy).a/matHeight,1.);
  float farEdge=min(textureGrad(peat,paint+bevel,bladeDx,bladeDy).a/matHeight,1.);
  float broad=min(peatBroad.a/matHeight,1.);
  float crease=clamp(height-.5*(nearEdge+farEdge),-.17,.17);
  float tips=clamp(mix(height,broad,.06*patchBlend)+.93*crease,0.,1.);
  float face=clamp((farEdge-nearEdge)*.93+.47*crease,-.36,.36);
  float canopy=smoothstep(.18,.79,tips);
  float intactEdge=smoothstep(matHeight,.963,painted);
  vec3 moss=mix(vec3(.108,.124,.074),vec3(.282,.331,.185),canopy);
  moss+=face*vec3(.286,.315,.199);
  moss+=vec3(.063,.075,.034)*smoothstep(.72,.95,tips);
  moss+=intactEdge*vec3(.058,.063,.029);
  float litter=mix(.49,.87,smoothstep(.12,.83,broad));
  // Light from the upper left catches the crests. Taller fibres occlude
  // neighbours at two depths, leaving a soft wet shadow between clumps.
  float overhang=textureGrad(peat,paint-3.1*bevel,bladeDx*1.6,bladeDy*1.6).a/matHeight;
  float shelter=clamp(.65*(nearEdge-height)+.86*(overhang-height)-.032,0.,.70);
  float light=clamp(.56*canopy+.44*broad,0.,1.);
  moss*=1.-shelter*.67;
  moss+=vec3(.073,.075,.032)*(max(face,0.)+intactEdge*.58)*light;
  vec3 turf=mix(land,moss,density*max(litter,.91*intactEdge));
  float cover=density*smoothstep(.11,.64,broad*.58+grain*.89+mottling*.39);
  // A second pitch breaks up the rows on lush, well-lit patches only.
  turf=sedge(turf,s,.87*cover,light);
  land=cover>.46?sedge(turf,s*.83+vec2(.31*s.y,76.),.71*(cover-.46),light):turf;
 }
 vec3 wetSoil=land*vec3(.79,.85,.82)+vec3(.010,.012,.010);
 vec3 shoreSoil=mix(land,wetSoil,wetness);
 if(soilLayer==1){
  return bank>=1.?vec4(shoreSoil,1.):vec4(land,grit-peatCentre);
 }
 if(bank>=1.){
  return vec4(shoreSoil+haze,1.);
 }
 vec2 swell=vec2(sin(s.y*.018-waterMotion.x),cos(s.x*.012+s.y*.021-waterMotion.x));
 vec2 chop=vec2(cos(dot(s,vec2(.014,-.023))+waterMotion.y),sin(s.x*.018+waterMotion.y));
 float rippleTravel=mix(.36,1.,smoothstep(.25,2.85,depth));
 vec3 broad=textureGrad(waterDetail,macroUV+(swell*vec2(.018,.044)+vec2(.014*waterMotion.w,0.))*rippleTravel,macroDx,macroDy).rgb;
 vec3 fine=surfaceDetail==1?broad:textureGrad(waterDetail,detailUV+chop*vec2(.024,.035)*rippleTravel,detailDx,detailDy).rgb;
 float deep=smoothstep(.30,3.8,depth);
 float longWave=sin(dot(s,vec2(.016,.047))+(broad.r-.5)*3.2-waterMotion.x);
 float shortWave=sin(dot(s,vec2(-.031,.083))+(fine.r-.5)*2.6+waterMotion.y);
 float swellLight=.5+.5*longWave;
 float pigment=clamp(.24+.54*broad.b+.20*swellLight,0.,1.);
 vec3 reflection=mix(vec3(.058,.136,.143),vec3(.147,.256,.230),pigment);
 vec3 silt=mix(vec3(.121,.185,.146),vec3(.257,.285,.184),mottling);
 vec3 bottom=mix(wetSoil,silt,smoothstep(.18,2.45,depth));
 vec3 water=mix(bottom,reflection,mix(.07,1.,deep));
 float surface=mix(.22,1.,smoothstep(.18,2.60,depth));
 water+=surface*((broad.r-.21)*vec3(.106,.150,.137)+(fine.r-.21)*vec3(.020,.034,.033));
 float ridge=smoothstep(.50,.90,.70*broad.g+.30*fine.g);
 float gleam=ridge*(.20+.80*smoothstep(-.35,.90,.62*longWave+.38*shortWave));
 water+=vec3(.125,.162,.137)*gleam*surface;
 vec3 shore=mix(water,shoreSoil,bank);
 // Break only inside the meres, and let the wet peat swallow the last wash.
 if(surfaceDetail!=1&&boundary>1.3&&depth>.08){
  vec3 breaker=breakingWave(s,p,basinDepth,edgeWidth,m.ba*4.-2.,fine);
  float wash=smoothstep(.10,.62,depth)*(1.-.52*bank);
  shore*=1.-.084*breaker.z*wash;
  shore+=vec3(.104,.145,.119)*breaker.x*wash;
  shore=mix(shore,vec3(.61,.70,.64),min(breaker.y,.47)*wash);
 }
 // Small rafts of duckweed only grow where there is shallow, sheltered water.
 vec2 plantCell=floor(p*.84);
 // A pad centre lies within .29. Its radius is at most .079
 // horizontally and .079/1.4 vertically. Reject empty margins.
 if(m.x>.08 && m.x<.53&&all(lessThan(abs(fract(p*.84)-.5),vec2(.370,.347)))){
  float cluster=seed(plantCell);
  if(cluster>.54){
   vec2 uv=fract(p*.84)-.5;
   for(int i=0;i<4;i++){
    float id=float(i);vec2 offset=vec2(seed(plantCell+id+2.),seed(plantCell.yx+id+4.))*.58-.29;
    vec2 leaf=(uv-offset)*vec2(1.,1.4);
    float radius=.032+.047*seed(plantCell+id+9.);
    float pad=1.-smoothstep(radius*.74,radius,length(leaf));
    shore=mix(shore,mix(vec3(.21,.27,.14),vec3(.36,.39,.19),cluster),pad*.88*(1.-bank));
   }
  }
 }
 return vec4(shore+haze,1.);
}

void main(){
 if(lanternReceiverPass!=0){
  vec4 pigment=texture(texture0,fragTexCoord);
  if(pigment.a<=.001)discard;
  vec3 base=clamp(pigment.rgb/pigment.a,0.,1.);
  vec3 gain=litGround(base,lanternOnSprite(scenePixel-origin,receiverBase))-base;
  vec3 headroom=max(1.-base,vec3(.006));
  // Keep the detail in bright metal and preserve the original edge coverage.
  finalColor=vec4((base+gain*headroom/(headroom+gain))*pigment.a,pigment.a);
  return;
 }
 if(waterfowlPass!=0){
  vec4 pigment=texture(texture0,fragTexCoord,waterfowlPass==2?-.30:0.)*fragColor;
  if(pigment.a<.002)discard;
  vec2 s=scenePixel-origin;
  vec2 p=vec2(s.x/80.+s.y/40.,s.y/40.-s.x/80.);
  // The peat texture unit holds the terrain depth map during the wildlife pass.
  float depth=textureLod(peat,p/mapSize,0.).r;
  float boundary=min(min(p.x,p.y),mapSize-1.-max(p.x,p.y));
  vec4 vapor=floatingMist(s,p,8.*(depth-.5),boundary);
  if(waterfowlPass==2){
   // The atlas waterline is at 65/88 of each species row. Head and back
   // emerge from the lowest vapor while the hull and wake sit in it.
   float elevation=1.-smoothstep(.15,65./88.,fract(fragTexCoord.y*3.));
   vapor.a*=1.-.38*elevation;
  }
  if(waterfowlPass==3)vapor.a*=.74;
  finalColor=vec4(mix(pigment.rgb,vapor.rgb,vapor.a),pigment.a);
  return;
 }
 vec2 s=soilLayer==1?(floor(scenePixel)+.5+scroll.xy)*scroll.z:scenePixel-origin;
 vec2 p=vec2(s.x/80.+s.y/40.,s.y/40.-s.x/80.);
 vec4 m=texture(texture0,p/mapSize);
 float boundary=min(min(p.x,p.y),mapSize-1.-max(p.x,p.y));
 float basin=8.*(m.x-.5);
 vec2 lamp;
 vec4 ground=groundColor(s,p,m,basin,boundary,lamp);
 if(soilLayer==1)finalColor=ground;
 else finalColor=finishSurface(ground.rgb,lamp,s,p,basin,boundary);
}
