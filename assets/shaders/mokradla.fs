#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0,peat,waterDetail,roadDetail;
uniform vec2 origin;
uniform vec4 waterMotion;
const int BreakerKeys=31;
uniform vec4 shoreBreaker[BreakerKeys];
uniform float mapSize;
float seed(vec2 tile){return fract(sin(dot(tile,vec2(37.13,91.7)))*4375.73);}

vec2 breakingWave(vec2 s,vec2 p,float depth,float aa,vec3 fine){
 if(depth<=.15||depth>=2.65)return vec2(0.);
 // Offset each part of the bank so the whole lake doesn't break at once.
 float phase=fract(waterMotion.z*.318309886+dot(p,vec2(.016,.022))
                  +.16*sin(p.x*.22+p.y*.145)+.11*sin(p.y*.316-p.x*.175));
 float key=phase*float(BreakerKeys-1);
 int i=min(int(key),BreakerKeys-2);
 vec4 wave=mix(shoreBreaker[i],shoreBreaker[i+1],key-float(i));
 float edge=abs(depth-wave.x+(fine.r-.5)*.13);
 float crest=wave.y*(1.-smoothstep(.027,.155+aa,edge))*(.58+.42*fine.b);
 if(wave.w<=.001)return vec2(crest,0.);

 // The leading edge collapses into a narrow lacy band. The wash spreads
 // onto the water again as the small pockets of foam lose their opacity.
 float backwash=smoothstep(.57,.98,phase);
 vec2 drift=vec2(5.,3.)*backwash;
 vec3 lace=textureLod(waterDetail,(s+drift)/vec2(139.,74.)+vec2(.23,.41),1.).rgb;
 float run=abs(depth-wave.z+(lace.b-.5)*.27+(fine.r-.5)*.11);
 float strip=1.-smoothstep(.035,.156+.09*backwash+aa,run);
 float fringe=1.-smoothstep(.093,.30+.17*backwash+aa,run);
 float threads=smoothstep(.23,.69,.66*lace.b+.44*lace.r+.30*lace.g);
 float segment=smoothstep(.22,.72,.51+.20*sin(p.x*.62-p.y*.29)+.30*(fine.b-.5));

 vec2 grid=(s+drift)/vec2(13.,8.);
 vec2 cell=floor(grid);
 float random=seed(cell+7.13);
 vec2 bubbleCenter=.22+.56*vec2(random,seed(cell.yx+11.7));
 float bubbleSize=.084+.094*random;
 float bubble=1.-smoothstep(bubbleSize*.64,bubbleSize,length(fract(grid)-bubbleCenter));
 bubble*=smoothstep(.59,.87,random);
 float foam=wave.w*segment*(strip*(.14+.59*threads)+fringe*(.07*threads+.28*bubble));
 return vec2(crest,foam*smoothstep(.15,.42,depth));
}

void main(){
 vec2 s=fragTexCoord*vec2(1050.,900.)-origin;
 vec2 p=vec2(s.x/80.+s.y/40.,s.y/40.-s.x/80.);
 vec2 m=texture(texture0,p/mapSize).rg;
 vec2 paint=vec2(s.x*.0018,s.y*.0029);
 float grit=dot(texture(peat,paint).rgb,vec3(.25,.58,.17));
 float grain=dot(texture(peat,paint*3.37+.27).rgb,vec3(.27,.55,.18));
 float mottling=clamp((grit-.23)*2.9+(grain-.26)*.7+.5,0.,1.);
 vec3 mud=mix(vec3(.15,.17,.11),vec3(.35,.36,.225),mottling);
 vec2 trackUV=s/vec2(438.,232.);
 vec2 gravelUV=1.86*mat2(.96,-.27,.27,.96)*trackUV+vec2(.31,.43);
 vec2 trackDx=dFdx(trackUV),trackDy=dFdy(trackUV);
 vec2 gravelDx=dFdx(gravelUV),gravelDy=dFdy(gravelUV);
 vec3 land=mud;
 if(m.y>.015){
  vec3 earth=textureGrad(roadDetail,trackUV,trackDx,trackDy).rgb;
  vec3 grains=textureGrad(roadDetail,gravelUV,gravelDx,gravelDy).rgb;
  float moisture=mix(earth.b,grains.b,.42);
  float shoulder=3.*(1.-m.y)+.46*(moisture-.5)+.44*(mottling-.5)+.34*(grains.r-.32);
  float cover=1.-smoothstep(.72,2.39,shoulder);
  float verge=smoothstep(.68,1.32,shoulder)*(1.-smoothstep(1.74,2.39,shoulder));
  float turf=smoothstep(.40,.81,.56*mottling+.61*grains.r);
  cover*=1.-.43*turf*verge;
  float tone=clamp(.35+.22*moisture+.32*mottling,0.,1.);
  vec3 track=mix(vec3(.218,.190,.141),vec3(.416,.360,.259),tone);
  track+=(earth.r-.32)*vec3(.139,.128,.110)+(grains.g-.30)*vec3(.074,.071,.062);
  float pebbles=smoothstep(.62,.95,earth.g)*smoothstep(.30,.67,earth.r);
  track+=vec3(.083,.084,.069)*pebbles;
  float damp=(1.-smoothstep(.45,.88,m.x))*(1.-smoothstep(.15,.55,moisture));
  track*=1.-.13*damp;
  float trodden=1.-smoothstep(.92,2.10,shoulder);
  land=mix(mud,track,cover*(.61+.39*trodden));
 }
 float boundary=min(min(p.x,p.y),mapSize-1.-max(p.x,p.y));
 float edge=boundary+.26*sin(p.x+p.y*.41);
 float signedBank=8.*(m.x-.5+(grit-.30)*.24);
 float shoreDistance=min(signedBank,edge-.66);
 float depth=max(0.,-shoreDistance);
 float edgeWidth=min(.08,fwidth(depth));
 // Wet peat carries the same terrain grain through both sides of the waterline.
 float feather=shoreDistance/mix(.93,1.14,mottling)+(grain-.28)*.48;
 float bank=smoothstep(-1.68,.92,feather);
 float wetness=1.-smoothstep(.08,1.62,feather);
 vec3 wetSoil=land*vec3(.79,.85,.82)+vec3(.010,.012,.010);
 vec3 shoreSoil=mix(land,wetSoil,wetness);
 // Keep both scales attached to the ground plane as the camera moves.
 vec2 macroUV=s/vec2(545.,258.);
 vec2 detailUV=mat2(.97,-.24,.24,.97)*macroUV*1.87+vec2(.31,.17);
 vec2 macroDx=dFdx(macroUV),macroDy=dFdy(macroUV);
 vec2 detailDx=dFdx(detailUV),detailDy=dFdy(detailUV);
 vec3 mist=vec3(.65,.92,.80)*(.010+.007*sin((p.x+p.y)*.51+sin(p.y*.25)+waterMotion.w*.44));
 if(bank>=1.){
  finalColor=vec4(shoreSoil+mist,1.);
  return;
 }
 vec2 swell=vec2(sin(s.y*.018-waterMotion.x),cos(s.x*.012+s.y*.021-waterMotion.x));
 vec2 chop=vec2(cos(dot(s,vec2(.014,-.023))+waterMotion.y),sin(s.x*.018+waterMotion.y));
 vec3 broad=textureGrad(waterDetail,macroUV+swell*vec2(.018,.044)+vec2(.014*waterMotion.w,0.),macroDx,macroDy).rgb;
 vec3 fine=textureGrad(waterDetail,detailUV+chop*vec2(.024,.035),detailDx,detailDy).rgb;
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
 // Breaking waves ride on the surface above the translucent shallows.
 vec2 breaker=breakingWave(s,p,depth,edgeWidth,fine);
 float wash=smoothstep(-.10,.85,depth);
 shore+=vec3(.082,.117,.103)*breaker.x*wash;
 shore=mix(shore,vec3(.69,.78,.73),min(breaker.y,.70)*wash);
 // Small rafts of duckweed only grow where there is shallow, sheltered water.
 vec2 plantCell=floor(p*.84);
 float cluster=seed(plantCell);
 if(m.x>.08 && m.x<.53 && cluster>.54){
  vec2 uv=fract(p*.84)-.5;
  for(int i=0;i<4;i++){
   float id=float(i);vec2 offset=vec2(seed(plantCell+id+2.),seed(plantCell.yx+id+4.))*.58-.29;
   vec2 leaf=(uv-offset)*vec2(1.,1.4);
   float radius=.032+.047*seed(plantCell+id+9.);
   float pad=1.-smoothstep(radius*.74,radius,length(leaf));
   shore=mix(shore,mix(vec3(.21,.27,.14),vec3(.36,.39,.19),cluster),pad*.88*(1.-bank));
  }
 }
 finalColor=vec4(shore+mist,1.);
}
