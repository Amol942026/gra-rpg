#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform sampler2D valley;
uniform vec3 eye;
uniform vec4 opening;
uniform vec3 tintLight;
uniform float moment;
out vec4 finalColor;

float randomCell(vec2 a){
    vec3 n=fract(a.xyx*vec3(.1031,.1030,.0973));
    n+=dot(n,n.yzx+33.33);return fract((n.x+n.y)*n.z);
}
float dust(vec2 uv,float seed){
    vec2 cell=floor(uv),f=fract(uv);
    vec2 star=.18+.64*vec2(randomCell(cell+seed),randomCell(cell-seed));
    float r=length(f-star);
    return (1.-smoothstep(.025,.16,r))*smoothstep(.66,.93,randomCell(cell+seed*3.));
}
void main(){
    float alpha=texture(texture0,fragTexCoord).r;
    if(alpha<.003)discard;
    vec2 p=(fragTexCoord-opening.xy)/opening.zw;
    vec2 g=p-vec2(.045*sin(moment*.42)-.06,-.07+.024*cos(moment*.57));
    float r=max(length(g),.008);
    float a=atan(g.y,g.x);
    float radius=r+.038*sin(3.*a-.72*moment+1.6*r)+.022*sin(5.*a+.46*moment);
    float depth=log(max(.10,radius));
    float eddy=sin(2.*a-3.1*depth-.86*moment+.6*sin(3.*a+.58*moment+2.*r));
    float veil=pow(.5+.5*eddy,3.)*smoothstep(.12,.52,r)*(1.-smoothstep(.80,1.34,r));
    float thread=pow(.5+.5*sin(3.*a-5.3*depth-1.10*moment+.73*eddy),16.);
    float rim=max(length(vec2(p.x,min(p.y,0.))),p.y);
    vec3 deep=vec3(.022,.035,.082);
    vec3 ink=deep+.095*tintLight*exp(-3.1*r)+vec3(.092,.044,.18)*smoothstep(.16,.88,r);
    // At the far end of the opening the valley moves much less than the luminous rim.
    float window=(1.-smoothstep(.26,.65,r))*(.88-.24*veil)*eye.z;
    if(window>.004){
        vec2 view=vec2(.51,.39)+g*vec2(.71,.61)+eye.xy;
        vec3 landscape=texture(valley,clamp(view,0.,1.)).rgb;
        ink=mix(ink,landscape*vec3(.58,.77,.94)+vec3(.018,.035,.075),window);
    }
    vec2 far=g/(.95+.13*r);
    float stars=.64*dust(far*8.+vec2(.07*moment,-.036*moment),13.)
                +.42*dust(far*4.+vec2(-.11*moment,.093*moment),39.);
    ink+=(.22+.60*veil)*tintLight*veil;
    ink+=tintLight*thread*(.10+.47*veil)*smoothstep(.26,.65,r);
    ink+=mix(vec3(.64,.74,1.),tintLight,.3)*stars*(1.-smoothstep(.55,1.13,r));
    float lip=exp(-8.*abs(rim-.98));
    ink+=tintLight*lip*(.22+.17*(.5+.5*sin(a*7.+moment*1.7)))+vec3(.22,.25,.40)*lip*lip;
    finalColor=vec4(ink*fragColor.rgb,alpha*fragColor.a);
}
