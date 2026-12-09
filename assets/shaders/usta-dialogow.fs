#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 tile, mouth, pose;

void main(){
 vec2 p=(fragTexCoord-tile.xy)/tile.zw;
 float dx=p.x-mouth.x;
 // The relaxed seam is slightly curved or slanted in the source portraits.
 float x=dx/mouth.z;
 float seam=mouth.y+dx*mouth.w+.0055*min(x*x,1.);
 float y=p.y-seam;
 if(abs(x)>1.65||abs(y)>.10){
  finalColor=texture(texture0,fragTexCoord)*fragColor;
  return;
 }
 float influence=(1.-smoothstep(.59,1.65,abs(x)))*(1.-smoothstep(.017,.10,abs(y)));
 float spread=1.+pose.y-.13*pose.z*pose.x;
 float u=x/spread;
 float bow=pow(max(0.,1.-u*u),.69);
 float halfGap=.024*pose.x*bow;
 float top=-halfGap*(.28+.11*pose.z);
 float bottom=halfGap*(.93+.13*pose.z);
 float shift=y<(top+bottom)*.5?top:bottom;
 vec2 sampleAt=p-vec2(dx*(spread-1.)*.65*influence,shift*influence);
 vec3 skin=texture(texture0,tile.xy+sampleAt*tile.zw).rgb;
 float gap=smoothstep(top-.0014,top+.0016,y)*(1.-smoothstep(bottom-.0013,bottom+.0016,y));
 gap*=smoothstep(.0012,.0038,halfGap);
 float depth=clamp((y-top)/max(bottom-top,.001),0.,1.);
 vec3 cavity=mix(vec3(.096,.038,.033),vec3(.243,.086,.073),smoothstep(.63,1.,depth)*(1.-.44*abs(u)));
 float teeth=pose.w*smoothstep(.002,.012,halfGap)*(1.-smoothstep(.14,.46,depth))
              *(1.-smoothstep(.42,.89,abs(u)));
 float teethShade=.48+.11*cos(u*3.1)+.07*sin(23.*u);
 vec3 inside=mix(cavity,vec3(.84,.72,.56)*teethShade,teeth);
 finalColor=vec4(mix(skin,inside,gap),1.)*fragColor;
}
