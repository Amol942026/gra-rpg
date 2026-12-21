#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 breath;
uniform float flowTime;
const vec2 atlas=vec2(768.,288.);
const float tau=6.28318530718;
vec2 pixelStep;

vec4 over(vec4 ink,vec4 under){return ink+under*(1.-ink.a);}
vec4 lit(vec3 color,float strength){return vec4(color*strength,strength);}

float randCell(vec2 p,float repeatY){
 p.y=mod(p.y,repeatY);
 vec3 h=fract(vec3(p.xyx)*.1031);
 h+=dot(h,h.yzx+33.33);
 return fract((h.x+h.y)*h.z);
}

float flowNoise(vec2 p,float repeatY){
 vec2 cell=floor(p),f=fract(p);
 f=f*f*(3.-2.*f);
 return mix(mix(randCell(cell,repeatY),randCell(cell+vec2(1.,0.),repeatY),f.x),
            mix(randCell(cell+vec2(0.,1.),repeatY),randCell(cell+vec2(1.),repeatY),f.x),f.y);
}

vec4 risingFlame(vec2 p,vec2 start,float reach,float baseWidth,float seed){
 float y=(start.y-p.y)/reach;
 if(y<-.035||y>1.17||abs(p.x-start.x)>baseWidth*2.8)return vec4(0.);
 float rise=smoothstep(.03,.91,y);
 float drift=flowNoise(vec2(seed+y*1.52,y*5.7-flowTime*3.),144.)-.5;
 float curls=flowNoise(vec2(seed+2.35+(p.x-start.x)*19.,y*10.4-flowTime*5.),240.);
 float folds=flowNoise(vec2(seed*.71+(p.x-start.x)*54.,y*16.8-flowTime*7.),336.);
 float width=baseWidth*mix(1.05,.37,rise)*(1.+rise*(.42*curls-.14));
 float sway=rise*(drift*.23+breath.z*.115);
 float crossFlame=(p.x-start.x-sway)/width;
 float dist=abs(crossFlame);
 float rim=dist+(curls-.42)*rise*.58+(folds-.47)*(.17+.37*rise);
 // Keep the outside about one drawable pixel wide, even when the camera is scaled.
 float aa=clamp(.72*pixelStep.x/width,.035,.28);
 float surface=1.-smoothstep(.755-aa,.755+aa,rim);
 float front=smoothstep(-.024,.050,y);
 float tipHeight=.89-.135*min(dist,1.)*rise;
 float tipAA=max(.035,1.05*pixelStep.y/reach);
 float tip=1.-smoothstep(tipHeight-tipAA,tipHeight+tipAA,
                        y+(curls-.48)*.27+drift*.30+.13*(folds-.5));
 float breathHoles=smoothstep(.15,.43,folds+curls*.34);
 float sheet=surface*front*tip*mix(.73+.27*breathHoles,1.,1.-rise);
 // Cooler, translucent fringes wrap a compact hot core above the fuel.
 float spine=abs(crossFlame+.18+.40*(curls-.5)-.28*(folds-.5));
 float hotVein=(1.-smoothstep(.13+aa,.42+aa,spine))*(1.-smoothstep(.38,.84,y));
 float heat=(1.-smoothstep(.10,.92,y))*(1.-.53*min(dist,1.))+.16*hotVein+.12*(folds-.5);
 vec3 orange=mix(vec3(.83,.145,.018),vec3(1.,.43,.050),smoothstep(.08,.75,sheet));
 vec3 core=mix(orange,vec3(1.,.84,.39),smoothstep(.40,.79,heat));
 core=mix(core,vec3(1.,.94,.63),hotVein*smoothstep(.57,.89,heat)*.65);
 return lit(core,sheet*(.68+.26*surface));
}

// A bank of combustion along the slope of the logs joins the roots of the
// flames. The gaps between the individual tips remain above this layer.
vec4 fuelBed(vec2 p){
 float span=(p.x-.476)/.305;
 float height=.816+(p.x-.476)*.14-p.y;
 if(abs(span)>=1.||height<-.018||height>.27)return vec4(0.);
 float fuel=1.-span*span;
 float eddy=flowNoise(vec2(7.7+p.x*22.,height*11.-flowTime*3.),144.);
 float depth=height/(.025+fuel*(.10+.055*breath.y+.086*eddy));
 float body=(1.-smoothstep(.44,.94,depth))*smoothstep(-.018,.024,height)
            *smoothstep(0.,.26,fuel);
 vec3 color=mix(vec3(.94,.25,.031),vec3(1.,.72,.24),
                smoothstep(.16,.88,body)*(.64+.30*eddy));
 return lit(color,body*.84);
}

void main(){
 vec2 p=fragTexCoord;
 pixelStep=fwidth(p);
 // Clip every ember, spark, and patch of light to the painted chamber.
 float aperture=texture(texture0,(vec2(584.,8.)+p*vec2(160.,262.))/atlas).a;
 // The painted stone arch is lower on the right in isometric projection.
 // Fade the last tongues inside the recess, before they reach the voussoirs.
 float dx=p.x*80.-39.;
 float arch=35.+max(-.26*dx,.72*dx)+.015*dx*dx;
 aperture*=smoothstep(arch,arch+7.,p.y*131.)*smoothstep(1.,4.,34.-abs(dx));
 if(aperture<.004)discard;

 float phase=flowTime*tau/48.;
 vec2 chamber=(p-vec2(.466,.744))*vec2(3.2,2.38);
 float ambient=max(0.,1.-dot(chamber,chamber));
 float warmth=ambient*ambient*(.112+.083*breath.w);
 vec4 fire=lit(vec3(.88,.365,.095),warmth);
 float spread=.70+.30*breath.y;
 fire=over(risingFlame(p,vec2(.301,.768),.28+.069*sin(phase*23.+3.6),.084*spread,76.8),fire);
 fire=over(risingFlame(p,vec2(.643,.810),.34+.076*sin(phase*31.+1.2),.103*spread,21.),fire);
 fire=over(risingFlame(p,vec2(.535,.785),.40+.21*breath.x,.132*spread,14.2),fire);
 fire=over(risingFlame(p,vec2(.463,.800),.43+.068*sin(phase*29.+.4),.101*spread,57.4)*.82,fire);
 fire=over(risingFlame(p,vec2(.385,.790),.48+.085*sin(phase*37.)+.041*breath.y,.134*spread,4.7),fire);
 fire=over(fuelBed(p),fire);

 vec2 timber=vec2((p.x-.455)/.69+.5,.944+(p.y-.853-(p.x-.455)*.12)*2.95);
 if(timber.x>0.&&timber.x<1.&&timber.y>.48&&timber.y<.99){
  vec4 logPaint=texture(texture0,timber*vec2(192.,208.)/atlas);
  float ember=smoothstep(.17,.61,logPaint.r-logPaint.b);
  float pulse=.51+.23*sin(phase*41.+23.*p.x)+.16*breath.w;
  vec3 logs=mix(logPaint.rgb*vec3(.86,.76,.70),vec3(.99,.44,.10),ember*pulse);
  fire=over(lit(logs,logPaint.a),fire);
 }
 fire=over(risingFlame(p,vec2(.412,.814),.27+.066*sin(phase*47.+1.7),.110,31.9),fire);
 fire=over(risingFlame(p,vec2(.582,.836),.24+.055*sin(phase*53.+4.4),.095,43.2),fire);

 for(int i=0;i<5;++i){
  float n=float(i);
  float age=fract(flowTime*(22.+n*3.)/48.+n*.381966);
  vec2 seed=vec2(.354+n*.050+sin(age*4.4+n*1.9)*(.018+.028*age),
                 .823-(.34+.048*n)*age);
  vec2 d=(p-seed)*vec2(80.,131.);
  float radius=mix(1.02,.52,age);
  float life=smoothstep(0.,.16,age)*(1.-age)*(1.-age);
  float alpha=(1.-smoothstep(.10,radius*radius,dot(d,d)))*life*(.63+.32*breath.w);
  fire=over(lit(vec3(1.,.59,.23),alpha),fire);
 }
 finalColor=fire*aperture;
}
