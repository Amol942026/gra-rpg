#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform float warden;
void main(){
 vec4 c=texture(texture0,fragTexCoord)*fragColor;
 float l=dot(c.rgb,vec3(.27,.53,.20));
 float lit=smoothstep(.15,.83,l);
 vec3 fur=mix(c.rgb*.84,vec3(.84,.89,.92),lit*.50);
 fur+=vec3(.008,.025,.048)*(1.-lit);
 vec3 patina=mix(c.rgb*.78+vec3(.015,.037,.04),vec3(.72,.67,.55),lit*.34);
 // Warm metal, eyes and the hover outline keep their painted hue.
 float warm=smoothstep(.12,.28,c.r-c.b);
 finalColor=vec4(mix(mix(fur,patina,warden),c.rgb,warm*.65),c.a);
}
