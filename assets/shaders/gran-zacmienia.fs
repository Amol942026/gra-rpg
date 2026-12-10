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

// Each corner is fetched by its absolute lattice coordinate. Adjacent patches
// share the exact same values, including on drivers with approximate sin().
float corner(ivec2 cell) {
    uint h = uint(cell.x)*1597334677u ^ uint(cell.y)*3812015801u;
    h ^= h >> 16u; h *= 2246822519u; h ^= h >> 13u;
    return float(h >> 8u)*(1.0/16777216.0);
}
float noiseAt(vec2 p) {
    ivec2 i=ivec2(floor(p));
    vec2 f=fract(p); f=f*f*(3.0-2.0*f);
    return mix(mix(corner(i),corner(i+ivec2(1,0)),f.x),
               mix(corner(i+ivec2(0,1)),corner(i+ivec2(1,1)),f.x),f.y);
}
float stairLift(vec2 p) {
    vec2 d=p-vec2(39.,98.);
    float u=(dot(d,vec2(9.,-13.))/250.+.025)/1.05;
    float h=5.6*dot(clamp((vec3(u)-vec3(.092,.337,.615))/vec3(.156,.18,.207),0.,1.),vec3(5.,6.,7.));
    return h*(1.-smoothstep(1.02,1.64,u))*(1.-smoothstep(2.55,8.6,abs(dot(d,vec2(13.,9.)))/15.8113883));
}
vec2 world(vec2 px) {
    vec2 q=px-origin;
    float d=q.x/40.0, y=(q.y-(20.0-32.0*.011)*d)/(40.0+32.0*(.035-.011));
    vec2 p=vec2(y+d,y);
    if(p.x>=27.&&p.x<=65.&&p.y>=62.&&p.y<=106.){
        // Four fixed-point refinements are sufficient at the sampled hillside slopes.
        vec2 base=p;
        for(int i=0;i<4;i++)p=base+vec2(stairLift(p)/(40.+32.*.024));
    }
    return p;
}
vec4 field(vec2 p) { return textureLod(texture0,clamp(p/extent,0.0,1.0),0.0); }
float lip(vec4 m) { return (m.r-.5)*16.0; }
void main() {
    vec2 p=world(scenePixel);
    vec2 skyUv=clamp(fragTexCoord*vec2(.78,.68)+vec2(.12,.22)+cameraDrift,0.0,1.0);
    vec3 sky=texture(horizon,skyUv).rgb;
    float mist=noiseAt(skyUv*vec2(9.,19.)+vec2(moment*.018,0.));
    sky=mix(sky,vec3(.62,.69,.76),smoothstep(.32,.85,mist)*smoothstep(.32,.68,skyUv.y)*.105);

    vec4 m=field(p);
    float edge=lip(m);
    if(edge<=-5.5){ finalColor=vec4(sky,1.); return; }
    vec2 distort=vec2(noiseAt(p*.17), noiseAt(p*.19+vec2(4.,17.)))-.5;
    vec2 uv=p*.139+distort*.18;
    // Both material reads use continuous world UVs (no fract/rotations per tile).
    vec3 closeRock=texture(mineral,uv).rgb;
    vec3 farRock=texture(mineral,mat2(.91,.42,-.42,.91)*uv*.61+vec2(.57,.21)).rgb;
    float grain=dot(mix(closeRock,farRock,.32),vec3(.26,.54,.20));
    float drift=noiseAt(p*vec2(.21,.32)+distort)*.66+noiseAt(p*.77+distort)*.34;
    float path=smoothstep(.04,.98,m.g);
    float snow=smoothstep(.19,.82,drift*.75+grain*.25-.23*path);
    vec3 schist=mix(vec3(.175,.199,.224),vec3(.46,.48,.50),grain);
    vec3 crust=mix(vec3(.41,.47,.54),vec3(.79,.82,.83),grain*.52+drift*.48);
    vec3 ground=mix(schist,crust,snow);
    ground=mix(ground,vec3(.245,.263,.277)+closeRock*.30,path*.34);
    ground+=(noiseAt(p*6.8)-.5)*vec3(.024,.027,.028);
    ground=mix(ground,schist*.86,(1.-smoothstep(-.25,1.1,edge))*.55);

    vec3 back=sky;
    // The walkable wooden deck has no rock face. The red field contains only land.
    float previous=edge;
    if(previous<.24) {
        vec2 up=world(scenePixel-vec2(0.,1.))-p;
        // Interpolate the signed boundary between samples. First-hit row
        // numbers must never become texture coordinates or opacity bands.
        for(int j=1;j<=14;j++) {
            float drop=float(j)*9.0;
            float current=lip(field(p+up*drop));
            if(current>0.) {
                float depth=max(0.,drop-9.+9.*clamp(-previous/max(.0001,current-previous),0.,1.));
                vec2 faceUV=vec2((p.x-p.y)*.071,depth*.006+dot(p,vec2(.028,.021)));
                vec3 slab=textureLod(mineral,faceUV,1.0).rgb;
                float folds=noiseAt(vec2((p.x-p.y)*.41,depth*.023));
                vec3 face=mix(vec3(.095,.12,.155),vec3(.33,.37,.405),slab.r*.78+folds*.22);
                back=mix(face,sky,smoothstep(42.,123.,depth));
                break;
            }
            previous=current;
        }
    }
    float cover=smoothstep(-.22,.19,edge+(grain-.5)*.11);
    finalColor=vec4(mix(back,ground,cover),1.);
}
