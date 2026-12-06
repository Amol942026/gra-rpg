#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0,peat,waterDetail,roadDetail;
uniform vec2 origin;
uniform vec4 waterMotion;
uniform vec4 mistMotion;
uniform vec3 mistColor;
const int BreakerKeys=31;
uniform vec4 shoreBreaker[BreakerKeys];
uniform float mapSize;
float seed(vec2 tile){return fract(sin(dot(tile,vec2(37.13,91.7)))*4375.73);}

float wispNoise(vec2 p){
 uvec2 cell=uvec2(ivec2(floor(p)));
 vec2 f=fract(p);
 f=f*f*(3.-2.*f);
 // Adjacent cells must get identical corner values even after shader optimization.
 uvec4 x=cell.x+uvec4(0u,1u,0u,1u),y=cell.y+uvec4(0u,0u,1u,1u);
 uvec4 hash=(x*1597334677u)^(y*3812015801u);
 hash=(hash^(hash>>16u))*0x7feb352du;
 hash=(hash^(hash>>15u))*0x846ca68bu;
 vec4 knots=vec4((hash^(hash>>16u))>>8u)*(1./16777215.);
 float low=mix(knots.x,knots.y,f.x),high=mix(knots.z,knots.w,f.x);
 return mix(low,high,f.y);
}

float fogWater(float packedDepth){
 return smoothstep(.28,2.35,8.*(.5-packedDepth));
}

float floatingMist(vec2 s,vec2 tile,float packedDepth,float basin,float boundary){
 if(mistMotion.w<=0.||basin>=2.95||boundary<=0.)return 0.;
 // Trace downward from the visible fog into the lake at three heights.
 vec2 rise=vec2(mistMotion.z/40.);
 float foot=fogWater(packedDepth);
 float middle=fogWater(textureLod(texture0,(tile+rise*.48)/mapSize,0.).r);
 float upper=fogWater(textureLod(texture0,(tile+rise)/mapSize,0.).r);
 if(foot+middle+upper<=0.)return 0.;

 vec2 at=s+vec2(.24,.54)*mistMotion.z-mistMotion.xy;
 vec2 wind=vec2(at.x+.24*at.y,at.y-.085*at.x);
 vec2 billow=wind/vec2(206.,65.);
 float eddy=wispNoise((wind+1.55*mistMotion.xy)/vec2(126.,74.)+vec2(13.2,23.1));
 billow.y+=(eddy-.5)*.52;
 float body=wispNoise(billow);
 float tendrils=wispNoise(billow*vec2(1.69,1.66)+vec2(1.4,-5.7));
 float cloud=smoothstep(.22,.80,.62*body+.24*eddy+.14*tendrils);
 float crest=smoothstep(.31,.77,.45*body+.19*eddy+.36*tendrils);

 float low=foot*(.18+.16*cloud);
 float core=middle*(.22+.38*cloud);
 float high=upper*(.08+.31*crest);
 float density=1.-(1.-low)*(1.-core)*(1.-high);
 float shoreFade=(1.-smoothstep(.72,2.95,basin))*smoothstep(0.,2.1,boundary);
 return mistMotion.w*shoreFade*density;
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

void main(){
 vec2 s=fragTexCoord*vec2(1050.,900.)-origin;
 vec2 p=vec2(s.x/80.+s.y/40.,s.y/40.-s.x/80.);
 vec4 m=texture(texture0,p/mapSize);
 vec2 paint=s/vec2(538.,308.);
 vec2 crossPaint=mat2(.80,-.60,.60,.80)*paint+vec2(.37,.61);
 float peatPatch=sin(dot(p,vec2(.34,.15)))+.67*sin(dot(p,vec2(-.14,.42))+.9);
 vec3 peatColor=mix(texture(peat,paint).rgb,texture(peat,crossPaint).rgb,smoothstep(-.36,.41,peatPatch));
 float grit=dot(peatColor,vec3(.25,.58,.17));
 float grain=dot(texture(peat,mat2(.90,-.43,.43,.90)*paint*.58+.27,2.).rgb,vec3(.27,.55,.18));
 float mottling=clamp((grit-.23)*2.9+(grain-.26)*.7+.5,0.,1.);
 vec3 mud=peatColor*(.95+.17*grain)+vec3(.035,.044,.023)*(grain-.26);
 vec2 trackUV=s/vec2(482.,265.);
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
 vec3 haze=vec3(.65,.92,.80)*(.010+.007*sin((p.x+p.y)*.51+sin(p.y*.25)+waterMotion.w*.44));
 float vapor=floatingMist(s,p,m.x,basin,boundary);
 if(bank>=1.){
  finalColor=vec4(mix(shoreSoil+haze,mistColor,vapor),1.);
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
 finalColor=vec4(mix(shore+haze,mistColor,vapor),1.);
}
