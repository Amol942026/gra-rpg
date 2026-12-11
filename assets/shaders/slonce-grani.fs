#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform float moment;
uniform float span;

void main(){
    float t=fragTexCoord.x, y=(fragTexCoord.y-.5)*60.;
    float meters=t*span;
    float spread=mix(10.5,23.,t), r=y/spread;
    // The solar disc illuminates a shaft of dusty air. Wider, lower-contrast
    // rays feather into the cold skylight beside the central reflection.
    float haze=exp(-2.8*r*r);
    float density=.82+.13*sin(meters*.023-moment*.64)+.09*sin(meters*.051+moment*.39+r*.8);
    float strand=r-.39-.04*sin(t*9.-moment*.32), second=r+.29;
    float filament=.13*exp(-35.*strand*strand)+.09*exp(-46.*second*second);
    float core=exp(-.75*y*y/(6.+5.*t));
    vec2 grid=vec2((meters-moment*4.)*.044,y*.16+moment*.07);
    vec2 id=floor(grid);
    float seed=fract(sin(dot(id,vec2(12.99,51.18)))*4567.);
    vec2 speck=(fract(grid)-vec2(.18+.64*seed,.22+.56*fract(seed*7.)))*vec2(18.,5.);
    float dust=step(.73,seed)*exp(-dot(speck,speck))*haze*.18;
    float energy=(.37*haze*density+filament+.36*core+dust)*mix(1.,.80,t);
    // At grazing incidence the illuminated snow takes over across a patch,
    // with the outer rays meeting the ground before the centre.
    float landing=13.+abs(y)*1.25;
    energy*=smoothstep(0.,landing,(1.-t)*span);
    vec3 tint=mix(vec3(1.,.73,.40),vec3(1.,.97,.83),core*.77+.16);
    finalColor=vec4(tint,energy*fragColor.a);
}
