#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 eruption;
float hash(vec2 p){
 vec3 q=fract(p.xyx*vec3(.1031,.103,.0973));
 q+=dot(q,q.yzx+33.33);
 return fract((q.x+q.y)*q.z);
}
float plumeNoise(vec2 p){
 vec2 i=floor(p),u=fract(p);
 u=u*u*(3.-2.*u);
 return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),
            mix(hash(i+vec2(0,1)),hash(i+vec2(1)),u.x),u.y);
}
void main(){
 vec2 p=fragTexCoord;
 float t=eruption.x, seed=eruption.y;
 float h=1.-p.y;
 // Separate currents carry the painted flame and the finer edges upward.
 vec2 q=vec2(5.4*p.x+seed,4.7*h-9.2*t+.27*seed);
 float eddy=plumeNoise(q);
 float curl=plumeNoise(q*2.15+vec2(eddy,1.3*t));
 float fine=plumeNoise(q*4.8+vec2(curl,3.8*t));
 float plume=.56*eddy+.30*curl+.14*fine;
 float side=(eddy-.5)*.24+(curl-.5)*.081;
 vec2 flow=p+vec2(side*(.15+.93*h),(.5-plume)*(.055+.24*h));
 vec4 paint=texture(texture0,clamp(flow,.001,.999));
 float x=abs(2.*flow.x-1.);
 float fuel=paint.a*(.46+.55*paint.g)+.24*paint.r+.43*plume-.23*h;
 float core=1.-smoothstep(.06,.68,x+h*.62+.4*(.5-plume));
 float hot=smoothstep(.33,1.34,fuel+.38*core);
 vec3 c=mix(vec3(.64,.058,.018),vec3(1.,.352,.026),smoothstep(.1,.57,hot));
 c=mix(c,vec3(1.,.79,.16),smoothstep(.53,.88,hot));
 c=mix(c,vec3(1.,.98,.72),smoothstep(.72,1.26,hot+.24*core));
 c=mix(c,paint.rgb,.23);
 float border=smoothstep(.0,.09,min(min(p.x,p.y),min(1.-p.x,h)));
 float opening=1.-smoothstep(.14,.46,h-t*5.9-plume*.22);
 float dying=smoothstep(.14,.58,1.-t+h*.19+plume*.42);
 float density=smoothstep(.1,.52,fuel)*smoothstep(.012,.35,paint.a);
 finalColor=vec4(c,border*opening*dying*density)*fragColor;
}
