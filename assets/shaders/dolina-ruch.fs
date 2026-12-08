#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0, effects;
uniform vec4 motion, clock;
const vec2 scenery = vec2(1050.,900.);
const vec2 atlas = vec2(1024.,576.);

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
   float crossRiver=water.r, farToNear=water.g;
   float ripple=sin(farToNear*62.831853-clock.z*3.14159265+1.9*sin(crossRiver*7.2));
   float broken=sin(crossRiver*19.+farToNear*11.-clock.w)*.5+.5;
   float run = sin(farToNear*125.663706-clock.z*6.2831853+crossRiver*4.5+ripple*.42);
   float midstream = smoothstep(.02,.30,crossRiver)*(1.-smoothstep(.72,.99,crossRiver));
   vec2 shift=vec2(ripple*1.65, run*1.3)*water.a*midstream*motion.z/scenery;
   vec3 surface=texture(texture0,fragTexCoord+shift).rgb;
   float light=(.011*ripple+.063*smoothstep(.70,1.,run)) * (.25+.75*broken) * (.5+.5*water.b);
   scene=mix(scene,surface+vec3(.62,.85,1.)*light*motion.w,water.a*(.37+.63*midstream));
  }
 }
 finalColor=vec4(scene,1.)*fragColor;
}
