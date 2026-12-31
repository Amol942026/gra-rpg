#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
out vec4 finalColor;

void main(){
 vec2 uv=fragTexCoord;
 if(uv.x<.25){
  vec2 q=vec2(uv.x*4.,uv.y);
  vec2 d=(q-.5)*2.;
  float fleck=texture(texture0,vec2(.756+.234*q.x,.12+q.y*.74)).r;
  float bed=length(d)+(fleck-.45)*.49;
  float occlusion=1.-smoothstep(.24,.79,bed);
  float snow=(1.-smoothstep(.45,1.02,bed))*(.34+.17*fleck);
  vec3 tone=mix(vec3(.44,.55,.64)+.5*(fleck-.38),vec3(.11,.18,.24),occlusion*.87);
  finalColor=vec4(tone,snow+.19*occlusion);
  return;
 }
 vec4 ice=texture(texture0,vec2(uv.x,min(.993,uv.y)));
 if(uv.y<.775){finalColor=ice;return;}
 // Use the stone grain in the fourth atlas cell to break up the contact.
 // Sample in the painted cell's coordinates so no details move with the camera.
 float u=fract(uv.x*4.);
 vec3 rock=texture(texture0,vec2(.756+.234*u,.21+.61*(uv.y-.77))).rgb;
 float ridge=texture(texture0,vec2(.761+.21*u,.65+.12*sin(12.*u))).r;
 float grit=dot(rock,vec3(.27,.58,.15))-.45;
 float edge=abs(u*2.-1.);
 float spread=1.-smoothstep(.55,1.,edge);
 float h=uv.y+.095*(ridge-.46)+.153*grit+.035*edge*edge;
 float drift=spread*smoothstep(.86,.95,h)*(1.-smoothstep(.963,1.14,h));
 float packedSnow=spread*smoothstep(.91,.982,h)*(1.-smoothstep(.98,1.078,h));
 float alpha=ice.a*(1.-smoothstep(.838,1.003,h));
 vec3 crystal=mix(ice.rgb,ice.rgb*vec3(.67,.74,.78),smoothstep(.78,.97,h));
 vec3 powder=vec3(.59,.66,.72)+grit*.64+(ridge-.46)*.18;
 vec3 bed=mix(vec3(.115,.17,.22),powder,.28+.60*packedSnow);
 float cover=drift*(.36+.31*packedSnow);
 float total=alpha+cover*(1.-alpha);
 if(total<.003)discard;
 finalColor=vec4((crystal*alpha+bed*cover*(1.-alpha))/total,total);
}
