#version 330
in vec2 fragTexCoord;
in vec2 scenePixel;
out vec4 finalColor;
uniform sampler2D texture0;
uniform sampler2D mineral;
uniform sampler2D horizon;
uniform sampler2D weatherMask;
uniform vec2 origin;
uniform vec2 cameraDrift;
uniform float moment;
uniform float extent;
uniform vec3 iceToes[3];
// 0 draws directly, 1 stores just rock/snow/ice, 2 adds live weather.
uniform int layer;
uniform vec3 scroll;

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
// Cross-fade two advected copies of the painted cloud bank as each phase wraps.
// The registered matte keeps both samples clear of the mountain and tower silhouettes.
vec3 cloudBank(vec2 uv,vec2 flow,float t,vec3 still,float weight){
    float a=fract(t),b=fract(t+.5);
    vec3 ca=texture(horizon,uv+flow*(.5-a)).rgb;
    vec3 cb=texture(horizon,uv+flow*(.5-b)).rgb;
    return mix(still,mix(ca,cb,abs(2.*a-1.)),weight);
}
float lamp(vec2 uv,vec2 pixel,float seed){
    vec2 p=uv*vec2(1536.,1024.)-pixel;
    float r=dot(p,p);
    if(r>160.)return 0.;
    float light=.67+.17*sin(moment*2.7+seed)+.10*sin(moment*4.1+seed)+.06*sin(moment*1.13);
    return light*(.74*exp(-dot(p*p,vec2(.65,.22)))+.16*exp(-r*.036)+.032*exp(-r*.009));
}
float threadDist(vec2 p,vec2 a,vec2 b){
    vec2 v=b-a;return length(p-a-v*clamp(dot(p-a,v)/dot(v,v),0.,1.));
}
float flock(vec2 uv){
    float cycle=floor(moment/24.),t=mod(moment,24.)-3.;
    if(t<0.||t>13.5)return 0.;
    float side=mod(cycle,2.)<.5?1.:-1.;
    float x=mix(.06,.97,t/13.5);
    float y=.426+.036*sin(t*.34+cycle*.91)+.031*sin(cycle*2.03);
    vec2 d=(uv-vec2(side>0.?x:1.-x,y))*vec2(1536.,1024.);
    if(abs(d.x)>55.||abs(d.y)>26.)return 0.;
    float ink=0.;
    for(int i=0;i<4;i++){
        float n=float(i);
        vec2 p=(d-vec2(-side*n*14.,mod(n,2.)*9.+n*1.3))/ (1.-.10*n);
        if(abs(p.x)>8.||abs(p.y)>8.)continue;
        p.x=abs(p.x);float beat=t*6.4+n*2.15;
        vec2 wrist=vec2(3.1,-1.2-1.7*sin(beat));
        vec2 tip=vec2(6.7-.85*sin(beat),-1.5-3.8*sin(beat-.52));
        float line=min(threadDist(p,vec2(0,.8),wrist),threadDist(p,wrist,tip));
        ink=max(ink,(1.-smoothstep(.20,1.35,line))*(.74-.09*n));
    }
    return ink*smoothstep(0.,1.2,t)*(1.-smoothstep(12.1,13.5,t));
}
vec3 movingSky(vec2 uv){
    vec3 base=texture(horizon,uv).rgb;
    vec2 mask=texture(weatherMask,uv).rg;
    if(mask.r>.005){
        float streamline=sin(uv.y*19.+uv.x*6.);
        base=cloudBank(uv,vec2(.075+.012*streamline,-.010+.006*streamline),
                       moment/18.+uv.y*.43,base,mask.r);
    }
    if(mask.g>.005)base=cloudBank(uv,vec2(.050,-.002),moment/29.+uv.y*.18,base,mask.g);
    base+=vec3(.94,.48,.13)*(lamp(uv,vec2(195.6,318.),1.8)+lamp(uv,vec2(1308.6,242.2),.2)
                            +.29*lamp(uv,vec2(1330.3,241.6),.64));
    return mix(base,vec3(.09,.115,.14),flock(uv)*smoothstep(.04,.5,max(mask.r,mask.g)));
}
void main() {
    vec2 skyUv=clamp(fragTexCoord*vec2(.80,.72)+vec2(.10,.16)+cameraDrift,0.0,1.0);
    if(layer==2){
        ivec2 size=textureSize(texture0,0);
        ivec2 uv=ivec2(scroll.xy+floor(scenePixel*scroll.z));
        if(uv.x>=size.x)uv.x-=size.x;
        if(uv.y>=size.y)uv.y-=size.y;
        vec4 stone=texelFetch(texture0,ivec2(uv.x,size.y-1-uv.y),0);
        vec3 result=stone.rgb;
        if(stone.a<1.)result+=(1.-stone.a)*movingSky(skyUv);
        finalColor=vec4(result,1.);
        return;
    }
    vec2 p=world(layer==1?(floor(scenePixel)+.5+scroll.xy)*scroll.z:scenePixel);
    vec4 m=field(p);
    float edge=lip(m);
    float edgeAA=clamp(.62*fwidth(edge),.009,.055);
    vec3 sky=layer==0&&edge<.14?movingSky(skyUv):vec3(0.);
    if(edge<=-6.8){ finalColor=vec4(sky,layer==1?0.:1.); return; }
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
    float rim=edge+(grain-.48)*.055;
    ground=mix(ground,schist*.91,(1.-smoothstep(.06,.68,rim))*.36);
    ground+=vec3(.11,.12,.13)*(1.-smoothstep(.015,.095,rim))*(.35+.65*snow);
    if(abs(rim)<.28){
        // A narrow exposed stone edge under the snow catches the distant sky.
        // Its width follows the pixel footprint even on near-horizontal rims.
        float intoLand=smoothstep(.002,.09,lip(field(p+vec2(.12)))-edge);
        float bevel=rim*.62/edgeAA;
        ground=mix(ground,vec3(.116,.145,.171),intoLand*(1.-smoothstep(.65,1.8,bevel))*.79);
        ground+=vec3(.11,.13,.14)*intoLand*smoothstep(.55,1.45,bevel)*(1.-smoothstep(2.2,3.8,bevel));
    }

    vec3 back=sky;
    float opacity=0.;
    // The walkable wooden deck has no rock face. The red field contains only land.
    float previous=edge;
    if(rim<edgeAA) {
        // Every point directly above this pixel has the same world x-y.
        // Find the actual overhang in world space, including the stair slope.
        const float stepWorld=.245;
        float baseLift=stairLift(p);
        for(int j=1;j<=19;j++) {
            float run=float(j)*stepWorld;
            float current=lip(field(p-vec2(run)));
            if(current>0.) {
                run-=stepWorld*(1.-clamp(-previous/max(.0001,current-previous),0.,1.));
                vec2 top=p-vec2(run);
                float depth=max(0.,(40.+32.*.024)*run+stairLift(top)-baseLift);
                float x=top.x-top.y;
                float shelf=noiseAt(top*.27), fault=noiseAt(vec2(x*.71,3.8));
                float fracture=noiseAt(vec2(x*2.7,top.x*.13));
                float foot=72.+40.*shelf+21.*fault+11.*fracture+8.*smoothstep(.47,.56,fault);
                float strata=depth+8.*fault+4.*sin(x*.71)+x*.85;
                vec3 slab=textureLod(mineral,vec2(x*.12,strata*.016+top.x*.018),.35).rgb;
                float seam=fract(strata*.071+.22*slab.r);
                float crevice=(1.-smoothstep(.02,.17,seam))*(.30+.7*fault);
                vec3 face=mix(vec3(.115,.145,.173),vec3(.45,.475,.49),clamp(slab.r*.94+shelf*.10,0.,1.));
                face*=.94-.22*crevice+.12*smoothstep(.78,.97,seam);
                float split=noiseAt(vec2(x*.32+depth*.0024,4.7));
                split+=.052*(noiseAt(vec2(x*1.07,depth*.047))-.5);
                float joint=1.-smoothstep(.003,.019,abs(split-.48));
                float exposure=smoothstep(.22,.62,noiseAt(vec2(x*.53,depth*.019)));
                face*=1.-.22*joint*exposure*smoothstep(6.,25.,depth);
                face*=mix(1.,.72,depth/foot)*mix(.62,1.,smoothstep(.1,5.,depth));
                // Pressed ice continues over the same rock lip as the ridge-top seal.
                for(int k=0;k<3;k++){
                    vec2 offset=top-iceToes[k].xy;
                    if(iceToes[k].z<=0.||dot(offset,offset)>7.)continue;
                    float h=clamp(depth/foot,0.,1.);
                    float lateral=40.*(offset.x-offset.y)+3.*h*sin(x*2.7+1.6*h);
                    float cut=noiseAt(vec2(lateral*.063+float(k)*13.,depth*.026));
                    float width=mix(28.,15.,h)+5.*cut+3.*slab.r;
                    float coverage=1.-smoothstep(width-1.6,width+.6,abs(lateral));
                    float flow=noiseAt(vec2(lateral*.092+float(k)*2.1,2.4));
                    float runnel=1.-smoothstep(.24,.80,abs(lateral)*.051);
                    float reach=clamp(.65+.37*flow+.21*runnel,.67,1.05);
                    // Each stream recedes from the tip. Slender veins soften
                    // and break up sooner than the thick centre of the fall.
                    float melt=1.-iceToes[k].z;
                    float open=clamp(melt*(1.+(1.-melt)*(.65-.42*runnel-.48*flow)),0.,1.);
                    float tip=reach*foot*(1.-open);
                    coverage*=1.-smoothstep(tip-1.8-3.*melt,tip+1.0,depth);
                    coverage*=1.-smoothstep(.76,1.,open);
                    coverage*=1.-smoothstep(.52,1.,abs(lateral)/width)*(open*.94);
                    float vein=noiseAt(vec2(lateral*.056+float(k)*6.,depth*.017));
                    float plane=fract(lateral*.088+.83*vein+.22*slab.r+.10*sin(depth*.052+lateral*.15));
                    float glint=smoothstep(.72,.94,plane)*(1.-smoothstep(.96,1.,plane));
                    vec3 ice=mix(vec3(.20,.33,.41),vec3(.69,.80,.85),.21+.53*plane+.19*slab.r);
                    ice+=glint*vec3(.19,.20,.18)+smoothstep(.59,.87,cut)*.11;
                    float breakLine=fract(depth*.041+lateral*.074+1.18*vein);
                    ice+=vec3(.11,.12,.12)*(1.-smoothstep(.015,.068,breakLine))*smoothstep(.28,.65,cut);
                    ice+=vec3(.17,.18,.16)*melt*(1.-smoothstep(0.,3.5,abs(depth-tip)));
                    face=mix(face,ice*(1.-.33*h),coverage*.94);
                }
                opacity=1.-smoothstep(foot-.75,foot+.75,depth);
                back=mix(sky,face,opacity);
                break;
            }
            previous=current;
        }
    }
    float cover=smoothstep(-edgeAA,edgeAA,rim);
    finalColor=vec4(mix(back,ground,cover),layer==1?mix(opacity,1.,cover):1.);
}
