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

void main(){
 vec2 s=fragTexCoord*vec2(1050.,900.)-origin;
 vec2 p=vec2(s.x/80.+s.y/40.,s.y/40.-s.x/80.);
 vec4 m=texture(texture0,p/mapSize);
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
 float basin=8.*(m.x-.5);
 float basinDepth=max(0.,-basin);
 float signedBank=basin+1.92*(grit-.30);
 float shoreDistance=min(signedBank,edge-.66);
 float depth=max(0.,-shoreDistance);
 float edgeWidth=min(.08,fwidth(basinDepth));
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
 float rippleTravel=mix(.36,1.,smoothstep(.25,2.85,depth));
 vec3 broad=textureGrad(waterDetail,macroUV+(swell*vec2(.018,.044)+vec2(.014*waterMotion.w,0.))*rippleTravel,macroDx,macroDy).rgb;
 vec3 fine=textureGrad(waterDetail,detailUV+chop*vec2(.024,.035)*rippleTravel,detailDx,detailDy).rgb;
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
 if(boundary>1.3&&depth>.08){
  vec3 breaker=breakingWave(s,p,basinDepth,edgeWidth,m.ba*4.-2.,fine);
  float wash=smoothstep(.10,.62,depth)*(1.-.52*bank);
  shore*=1.-.084*breaker.z*wash;
  shore+=vec3(.104,.145,.119)*breaker.x*wash;
  shore=mix(shore,vec3(.61,.70,.64),min(breaker.y,.47)*wash);
 }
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
