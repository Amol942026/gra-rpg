#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0, effects;
uniform vec4 motion, riverMotion;
uniform vec3 clock;
const vec2 scenery = vec2(1050.,900.);
const vec2 atlas = vec2(1024.,768.);
const float tau=6.28318530718;

vec4 cloud(vec2 pos, vec4 cell, float travel, float repeatWidth, float ceiling){
 vec2 p = vec2(mod(pos.x-travel,repeatWidth),pos.y-ceiling);
 if(any(lessThan(p,vec2(0.)))||any(greaterThanEqual(p,cell.zw)))return vec4(0.);
 return texture(effects,(cell.xy+p)/atlas);
}

void main(){
 vec2 p=fragTexCoord*scenery;
 vec3 scene=texture(texture0,fragTexCoord).rgb;
 vec2 q=fragTexCoord*vec2(1354.,1161.);
 float phase=clock.z*tau;
 // A glint at a painted star is stationary. Only the vapour drifts.
 if(q.y<140.){
  float star=smoothstep(.35,.82,scene.r);
  scene+=star*.13*cos(phase*9.+q.x*.42);
 }
 if(p.y<148.){
  float skyline=(1.-smoothstep(133.,145.,p.y))*
                (1.-(1.-smoothstep(25.,40.,p.x))*smoothstep(115.,132.,p.y));
  vec4 farCloud=cloud(p,vec4(680,16,300,53),clock.y,1184.,80.+motion.x*3.6);
  vec4 nearCloud=cloud(p,vec4(8,8,655,144),clock.x,1370.,-3.+motion.y*6.);
  skyline*=smoothstep(80.,128.,q.x)*(1.-smoothstep(100.,123.,q.y)*smoothstep(957.,1026.,q.x)*(1.-smoothstep(1028.,1100.,q.x)));
  scene=mix(scene,farCloud.rgb+vec3(.09,.08,.075),farCloud.a*skyline*.59);
  scene=mix(scene,nearCloud.rgb+vec3(.05,.074,.09),nearCloud.a*skyline*.70);
 }
 if(q.y>366.&&q.y<599.){
  float valley=smoothstep(366.,438.,q.y)*(1.-smoothstep(550.,599.,q.y));
  float blueMist=smoothstep(.13,.41,scene.b)*smoothstep(.043,.13,scene.b-scene.r);
  float veil=sin(q.x*.019+phase*2.+q.y*.046+motion.z*.41)*.32
           +cos(q.y*.092+sin(q.x*.011+phase)*1.6+motion.z*.62)*.29;
  scene+=vec3(.155,.204,.221)*(.54+veil)*valley*blueMist;
  if(q.x>280.&&q.x<373.&&q.y>461.&&q.y<590.){
   float h=588.-q.y;
   float x=q.x-344.+h*.31+sin(h*.11-phase*6.)*h*.055;
   float a=1.-smoothstep(.0,4.+h*.16,abs(x));
   scene+=vec3(.54,.65,.69)*a*.26*smoothstep(0.,14.,h)*(1.-smoothstep(51.,119.,h))*(.71+.28*sin(h*.16-phase*11.));
  }
  float lamp=1.-smoothstep(0.,19.,length(q-vec2(1093.,390.)));
  scene+=vec3(.39,.17,.04)*lamp*lamp*motion.w;
 }
 if(q.x>=420.&&q.x<1020.&&q.y>=608.){
  vec4 water=texture(effects,(q-vec2(420.,608.)+vec2(8.,164.))/atlas);
  if(water.a>.003){
   float crossRiver=water.r;
   // Follow the painted channel in travel-time coordinates. All terms repeat
   // when the phase wraps; bright crests move from the distance to the foreground.
   float along=tau*(water.g-clock.z);
   float braid=sin(3.*along+crossRiver*9.3)+.49*sin(7.*along-crossRiver*22.2);
   float swell=sin(8.*along+crossRiver*11.6+braid*riverMotion.y);
   float ripple=sin(17.*along-crossRiver*18.7+swell*.68);
   float flecks=sin(11.*along+crossRiver*34.7)+.62*sin(6.*along-crossRiver*52.7);
   float seams=smoothstep(-.86,1.28,flecks);
   float middle=smoothstep(.018,.28,crossRiver)*(1.-smoothstep(.70,.985,crossRiver));
   float mask=water.a*middle;
   vec2 downstream=normalize(vec2((water.b-.5)/.13,1.));
   vec2 crosswise=vec2(downstream.y,-downstream.x);
   vec2 shift=(downstream*(1.9*swell)+crosswise*(.81*ripple))*mask*riverMotion.z/scenery;
   vec3 surface=texture(texture0,fragTexCoord+shift).rgb;
   float crest=.17*smoothstep(.38,.96,swell)*seams;
   float fine=.095*smoothstep(.55,1.,ripple)*smoothstep(-.18,1.,flecks)*riverMotion.w;
   float shade=.019*min(swell,0.)*(.42+.58*seams);
   float reflection=(.45+.55*smoothstep(.07,.32,dot(scene,vec3(.22,.6,.18))))*riverMotion.x;
   scene=mix(scene,surface+vec3(.57,.81,.95)*(crest+fine+shade)*reflection,mask);
  }
 }
 finalColor=vec4(scene,1.)*fragColor;
}
