#version 330
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 breath;
uniform float flowTime;
const vec2 atlas=vec2(768.,288.);
const float tau=6.28318530718;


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

// The atlas contains two different paintings. The broad bed supplies the
// interlaced hot curls, the narrow one supplies individual tongues over logs.
// Transport the fine folds upwards, keeping their roots on the fuel.
vec4 paintedFire(vec2 p,vec2 base,vec2 span,float seed,bool broad,bool mirror){
 vec2 q=vec2((p.x-base.x)/span.x,(base.y-p.y)/span.y);
 if(abs(q.x)>.74||q.y<-.03||q.y>1.17)return vec4(0.);
 float rise=smoothstep(.02,.92,q.y);
 float wave=flowNoise(vec2(seed+q.x*.83,q.y*3.1-flowTime*1.5),72.)-.5;
 float fold=flowNoise(vec2(seed+q.x*3.6+wave,q.y*6.4-flowTime*3.),144.)-.5;
 float grain=flowNoise(vec2(seed*1.23+q.x*9.,q.y*11.-flowTime*5.),240.)-.5;
 q.x+=(.035+.235*rise)*wave+(.024+.079*rise)*fold+.019*grain+.065*breath.z*rise;
 q.y+=q.y*(.15*wave+.105*fold)+.019*grain;
 if(mirror)q.x=-q.x;
 q.x+=.5;
 if(q.y<=0.||q.y>=1.||q.x<=0.||q.x>=1.)return vec4(0.);
 vec2 uv=broad?vec2(203.+q.x*173.,205.-q.y*202.):vec2(428.+q.x*101.,205.-q.y*202.);
 vec4 paint=texture(texture0,uv/atlas);
 float alive=smoothstep(0.,.077,q.y)*(1.-smoothstep(.88,1.,q.y));
 float gas=smoothstep(.10,.91,paint.a);
 float ember=smoothstep(.48,.97,paint.r+.14*fold+.055*grain);
 float temperature=clamp(.105+paint.g*.91+.35*(paint.g-paint.b)+.11*fold+.08*grain-.135*rise,0.,1.);
 vec3 color=mix(vec3(.79,.124,.014),vec3(1.,.51,.045),smoothstep(.18,.68,temperature));
 color=mix(color,vec3(1.,.93,.54),smoothstep(.57,.98,temperature));
 color+=vec3(0.,.045,.18)*smoothstep(.91,1.,paint.g);
 float coverage=alive*gas*(.32+.68*ember)*mix(.99,.69,rise);
 return lit(color,coverage);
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
 return lit(color,body*.77);
}

void main(){
 vec2 p=fragTexCoord;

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
 float warmth=ambient*ambient*(.245+.108*breath.w);
 vec4 fire=lit(vec3(.88,.365,.095),warmth);
 float spread=.94+.085*breath.y;
 fire=over(paintedFire(p,vec2(.315,.774),vec2(.30*spread,.38+.065*sin(phase*23.+3.6)),76.8,false,true),fire);
 fire=over(paintedFire(p,vec2(.619,.807),vec2(.34*spread,.44+.076*sin(phase*31.+1.2)),21.,false,false),fire);
 fire=over(paintedFire(p,vec2(.470,.814),vec2(.78*spread,.492+.087*breath.x+.044*sin(phase*37.)),14.2,true,false),fire);
 fire=over(fuelBed(p),fire);

 vec2 timber=vec2((p.x-.455)/.69+.5,.944+(p.y-.853-(p.x-.455)*.12)*2.95);
 if(timber.x>0.&&timber.x<1.&&timber.y>.48&&timber.y<.99){
  vec4 logPaint=texture(texture0,timber*vec2(192.,208.)/atlas);
  float ember=smoothstep(.17,.61,logPaint.r-logPaint.b);
  float pulse=.51+.23*sin(phase*41.+23.*p.x)+.16*breath.w;
  vec3 logs=mix(logPaint.rgb*vec3(.86,.76,.70),vec3(.99,.44,.10),ember*pulse);
  fire=over(lit(logs,logPaint.a),fire);
 }
 fire=over(paintedFire(p,vec2(.390,.831),vec2(.305,.288+.068*sin(phase*47.+1.7)),31.9,false,false),fire);
 fire=over(paintedFire(p,vec2(.546,.841),vec2(.264,.248+.055*sin(phase*53.+4.4)),43.2,false,true),fire);

 for(int i=0;i<8;++i){
  float n=float(i);
  float age=fract(flowTime*(22.+n*3.)/48.+n*.381966);
  vec2 seed=vec2(.289+n*.046+sin(age*4.4+n*1.9)*(.018+.028*age),
                 .823-(.31+.035*n)*age);
  vec2 d=(p-seed)*vec2(80.,131.);
  float radius=mix(1.02,.52,age);
  float life=smoothstep(0.,.16,age)*(1.-age)*(1.-age);
  float alpha=(1.-smoothstep(.10,radius*radius,dot(d,d)))*life*(.63+.32*breath.w);
  fire=over(lit(vec3(1.,.59,.23),alpha),fire);
 }
 finalColor=fire*aperture;
}
