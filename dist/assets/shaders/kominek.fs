#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 breath;
uniform float flowTime;

vec4 tongue(float card, vec2 uv, vec2 foot, vec2 shape, float phase){
 float y=(foot.y-uv.y)/shape.y;
 if(y<-.035||y>1.)return vec4(0.);
 float top=smoothstep(.04,.90,y);
 float stretch=sin(y*11.+phase)*.075+sin(y*23.5+phase*2.)*.028;
 float x=(uv.x-foot.x)/shape.x+.5-top*(stretch+breath.z*.28);
 if(x<.015||x>.987)return vec4(0.);
 vec4 pigment=texture(texture0,vec2((card+x)/3.,(197.5-y*183.5)/208.));
 float ember=smoothstep(.05,.46,pigment.r-pigment.b);
 float alpha=pigment.a*(.46+.54*ember)*(.61+.39*breath.w);
 alpha*=(1.-smoothstep(.76,1.,y))*smoothstep(-.032,.065,y);
 vec3 paint=mix(pigment.rgb,vec3(1.,.52,.16),.14*top)*vec3(1.02,.92,.79);
 return vec4(min(paint,1.)*alpha,alpha);
}

void main(){
 vec2 p=fragTexCoord;
 float phase=flowTime*7.85398163;
 vec4 rear=tongue(2.,p,vec2(.55,.875),vec2(.44,.67*breath.x+.12),phase+1.9);
 vec4 middle=tongue(1.,p,vec2(.475,.885),vec2(.75*breath.y,.73*breath.x+.10),phase);
 vec4 near=tongue(2.,p,vec2(.322,.902),vec2(.32,.43+.14*breath.x),phase+.72);
 near*=.84;
 vec4 fire=near+middle*(1.-near.a)+rear*((1.-near.a)*(1.-middle.a));
 float rise=.88-p.y;
 float halfWidth=mix(.303,.222,smoothstep(.39,.82,rise));
 float opening=1.-smoothstep(halfWidth-.037,halfWidth,abs(p.x-(.468-.067*rise)));
 finalColor=fire*opening;
}
