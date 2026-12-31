#version 330
// Crystal-fed pool. Coordinates are expressed in the 128 x 160 masonry cell.
in vec2 fragTexCoord;
out vec4 finalColor;
uniform vec4 flow; // time, blood, fill, intensity

float ribbon(float d, float width) {
    return 1.0 - smoothstep(0.0, width, abs(d));
}
void main() {
    vec2 p = fragTexCoord * vec2(128.0,160.0);
    float t = flow.x, red = flow.y, fill = flow.z;
    float speed = mix(1.0,0.67,red);
    float wave = t * speed;
    float fall = 1.0-fill;
    float radius = 1.0-0.18*fall;
    vec2 q = (p-vec2(64.0,108.25+3.1*fall)) / (vec2(42.15,17.92)*radius);
    float r = length(q);
    float cover = 1.0-smoothstep(0.952,1.012,r);
    vec3 deep = mix(vec3(0.022,0.085,0.205),vec3(0.17,0.018,0.047),red);
    vec3 base = mix(vec3(0.016,0.35,0.62),vec3(0.60,0.042,0.083),red);
    vec3 fire = mix(vec3(0.20,0.83,0.99),vec3(1.0,0.225,0.105),red);
    vec3 white = mix(vec3(0.82,1.,1.),vec3(1.,0.78,0.51),red);
    float power = smoothstep(0.,0.12,fill);
    float jet = smoothstep(0.76,1.,fill);
    float pulse = 0.88+0.12*flow.w;

    vec3 light = vec3(0.0);
    if(cover>0.) {
        vec2 d = q+vec2(0.,0.24);
        float a = length(d);
        vec2 n = d/max(0.002,a);
        float ripples = a*21.-wave*9.5+sin(7.*q.x+wave)*.36;
        float rip = cos(ripples);
        vec2 v = q+0.043*n*rip + vec2(0.018,0.029) * sin(q.yx*14.+wave*2.7);
        float eddy = sin(8.*v.x+5.*v.y+wave*1.6)+cos(11.*v.y-6.*v.x-wave*.93)+
                     .44*sin(17.*v.x+13.*v.y+wave*1.2);
        float sheen = (1.-.84*r*r)*.52+.22*q.y+.10*eddy;
        light = mix(deep,base,clamp(.19+sheen,0.,1.));
        light += fire*(.17+.24*sheen)*pulse;
        light += fire*ribbon(eddy,.38)*.17*(1.-r*r);
        // Lit inner lip, reflected spout, rings and a broken band of sky.
        light += fire*ribbon(r-.885,.059)*(.23+.14*q.y);
        light += white*pow(max(0.,rip),7.)*(.30-.16*r)*(.5+.5*abs(n.y));
        light += fire*ribbon(v.x,.17)*(.32-.16*q.y)*jet;
        light += white*ribbon(v.y+.52+.1*sin(v.x*6.+wave),.057)*(.37+.18*sin(12.*v.x));
        light += mix(fire,white,.6)*ribbon(a,.157)*jet;
        for(int i=0;i<7;i++){
            float f = float(i);
            float life = fract(wave*(.46+.085*sin(f))+f*.381);
            float angle = 5.38*f+life*.35;
            vec2 b = vec2(cos(angle),sin(angle))*(.23+.6*life);
            float dist = length((q-b)*vec2(1.,.51));
            light += white*ribbon(dist,.042)*(.52*pow(sin(3.14159*life),3.));
        }
        light *= 1.-.33*smoothstep(.88,1.,r);
    }
    // A narrow strand leaves the spout and cuts off before the pool drains.
    float y = clamp((p.y-66.)/38.,0.,1.);
    float x = p.x-64.-.32*sin(p.y*.38-wave*8.)*y;
    float strand = jet*smoothstep(65.,70.,p.y)*(1.-smoothstep(102.,105.,p.y));
    float foam = ribbon(x,1.3+2.25*y*y)*strand;
    vec3 stream = mix(fire,white,.6*ribbon(x+.35,.89)+.18*sin(25.*y-wave*14.));
    float shine = ribbon(length((p-vec2(64.,44.))*vec2(1.,.73)),10.)*pulse*jet;
    float halo = strand*ribbon(x,5.)*.26+shine*.62;
    vec3 fluid = mix(light,stream,foam)+halo*fire;
    float alpha = max(max(cover,foam),halo)*power;
    if(alpha<.003)discard;
    finalColor=vec4(fluid/max(max(cover,foam),.9)+fire*halo*(1.-cover),alpha);
}
