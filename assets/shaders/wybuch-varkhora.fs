#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 eruption;
void main(){
 vec2 p=fragTexCoord;
 float t=eruption.x, seed=eruption.y;
 float h=1.-p.y;
 // A hot, steady footprint. The edge currents carry the wisps upwards.
 float front=sin(21.*h-17.*t+seed+3.*p.x)+.42*sin(35.*h-31.*t-6.*p.x);
 vec2 flow=p+vec2(.031*h*front,.012*h*sin(21.*p.x+seed-19.*t));
 vec4 fire=texture(texture0,clamp(flow,.001,.999));
 float knots=.52+.23*front+.23*sin(19.*p.x+31.*h-25.*t);
 float border=smoothstep(.00,.09,min(min(p.x,p.y),min(1.-p.x,1.-p.y)));
 float opening=1.-smoothstep(.10,.39,h-t*5.7-knots*.17);
 float dying=smoothstep(.22,.63,1.23-t+h*.21+knots*.22);
 float rim=mix(.16,1.,smoothstep(.04,.44,fire.g+fire.b*.25));
 vec3 c=fire.rgb*vec3(1.18,.92,.75);
 c+=vec3(.11,.12,.065)*knots*smoothstep(.2,.8,fire.g);
 finalColor=vec4(c,fire.a*border*opening*dying*rim)*fragColor;
}
