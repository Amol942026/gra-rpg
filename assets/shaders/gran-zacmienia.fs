#version 330
in vec2 fragTexCoord;
in vec2 scenePixel;
out vec4 finalColor;
uniform sampler2D texture0;
uniform sampler2D mineral;
uniform sampler2D horizon;
uniform vec2 origin;
uniform vec2 cameraDrift;
uniform float moment;
uniform float extent;

float ridgeNoise(vec2 p){
 vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f);
 vec4 k=vec4(0.,1.,57.,58.)+dot(i,vec2(1.,57.));
 vec4 n=fract(sin(k)*43758.5453);
 return mix(mix(n.x,n.y,f.x),mix(n.z,n.w,f.x),f.y);
}
vec2 world(vec2 px){
 // Invert the same sloping isometric plane used by movement and sprite anchors.
 vec2 q=px-origin;
 float d=q.x/40.;
 float y=(q.y-(20.-32.*.011)*d)/(40.+32.*(.035-.011));
 return vec2(y+d,y);
}
vec4 field(vec2 p){return texture(texture0,clamp(p/extent,vec2(.001),vec2(.999)));}
void main(){
 vec2 p=world(scenePixel),uv=fragTexCoord;
 vec4 m=field(p);
 vec2 skyUv=clamp(uv*vec2(.78,.68)+vec2(.12,.22)+cameraDrift,0.,1.);
 vec3 sky=texture(horizon,skyUv).rgb;
 float mist=ridgeNoise(skyUv*vec2(16.,32.)+vec2(moment*.024,0.))*.65+
            ridgeNoise(skyUv*vec2(34.,56.)-vec2(moment*.033,0.))*.35;
 sky=mix(sky,vec3(.62,.69,.76),smoothstep(.36,.9,mist)*smoothstep(.28,.65,skyUv.y)*.19);
 float edge=(m.r-.5)*16.;
 vec2 tile=p*vec2(.158,.162);
 vec3 stone=texture(mineral,tile).rgb;
 float grit=dot(stone,vec3(.25,.55,.20));
 float drift=ridgeNoise(p*.31)*.55+ridgeNoise(p*.88)*.27+grit*.18;
 float path=m.g;
 float snow=smoothstep(.35,.68,drift+.09*(1.-path));
 vec3 schist=mix(vec3(.16,.18,.21),vec3(.44,.48,.53),grit);
 vec3 crust=mix(vec3(.43,.50,.58),vec3(.78,.81,.82),grit*.69+drift*.31);
 vec3 ground=mix(schist,crust,snow*(1.-path*.78));
 ground=mix(ground,vec3(.27,.29,.315)+stone*.33,path*.7);
 float seams=abs(fract((p.x+p.y*.27)*2.1+ridgeNoise(p*.7)*.36)-.5);
 ground*=1.-path*.14*(1.-smoothstep(.026,.078,seams));
 ground+=vec3(.033,.039,.043)*(ridgeNoise(p*7.7)-.5);
 ground=mix(ground,schist*.86,(1.-smoothstep(-.2,.9,edge))*.63);
 // Look upwards along the screen ray to find the underside of a near cliff.
 // Gaps under the open bridge transmit the valley all the way through.
 vec3 back=sky;
 if(edge<.4){
  float cover=0.,depth=0.;
  for(int j=1;j<=14;j++){
   float drop=float(j)*9.;vec2 above=world(scenePixel-vec2(0.,drop));
   vec4 cliff=field(above);
   if(cliff.r>.51&&cliff.b<.55){cover=1.;depth=drop;break;}
  }
  if(cover>0.){
   vec3 slab=texture(mineral,vec2((p.x-p.y)*.12,p.x*.09+depth*.009)).rgb;
   vec3 face=mix(vec3(.10,.125,.17),vec3(.30,.345,.39),slab.r);
   face*=.80+.20*ridgeNoise(vec2((p.x-p.y)*1.5,depth*.023));
   back=mix(face,sky,smoothstep(82.,135.,depth)*.85);
  }
 }
 float groundAlpha=smoothstep(-.23,.19,edge+(.10*(grit-.5)));
 groundAlpha*=1.-smoothstep(.48,.84,m.b);
 finalColor=vec4(mix(back,ground,groundAlpha),1.);
}
