#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0, effects;
uniform vec4 motion, riverMotion;
uniform vec3 clock;
const vec2 scenery = vec2(1050.,900.);
const vec2 atlas = vec2(1024.,576.);
const float tau=6.28318530718;

vec4 cloud(vec2 pos, vec4 cell, float travel, float repeatWidth, float ceiling){
 vec2 p = vec2(mod(pos.x-travel,repeatWidth),pos.y-ceiling);
 if(any(lessThan(p,vec2(0.)))||any(greaterThanEqual(p,cell.zw)))return vec4(0.);
 return texture(effects,(cell.xy+p)/atlas);
}

void main(){
 vec2 p=fragTexCoord*scenery;
 vec3 scene=texture(texture0,fragTexCoord).rgb;
 if(p.y<148.){
  float skyline=(1.-smoothstep(133.,145.,p.y))*
                (1.-(1.-smoothstep(25.,40.,p.x))*smoothstep(115.,132.,p.y));
  vec4 farCloud=cloud(p,vec4(680,16,300,53),clock.y,1184.,80.+motion.x*3.6);
  vec4 nearCloud=cloud(p,vec4(8,8,655,144),clock.x,1370.,-3.+motion.y*6.);
  scene=mix(scene,farCloud.rgb,farCloud.a*skyline*.84);
  scene=mix(scene,nearCloud.rgb,nearCloud.a*skyline*.93);
 }
 if(p.x>=350.&&p.x<858.&&p.y>=500.){
  vec4 water=texture(effects,(p-vec2(350.,500.)+vec2(8.,164.))/atlas);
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
   float crest=.102*smoothstep(.38,.96,swell)*seams;
   float fine=.051*smoothstep(.55,1.,ripple)*smoothstep(-.18,1.,flecks)*riverMotion.w;
   float shade=.019*min(swell,0.)*(.42+.58*seams);
   float reflection=(.45+.55*smoothstep(.07,.32,dot(scene,vec3(.22,.6,.18))))*riverMotion.x;
   scene=mix(scene,surface+vec3(.57,.81,.95)*(crest+fine+shade)*reflection,mask);
  }
 }
 finalColor=vec4(scene,1.)*fragColor;
}
