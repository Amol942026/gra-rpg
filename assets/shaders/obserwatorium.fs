#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
in vec2 scenePixel;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 revealEllipse;

void main() {
    vec4 paint=texture(texture0,fragTexCoord)*fragColor;
    float r=length((scenePixel-revealEllipse.xy)/revealEllipse.zw);
    paint.a*=mix(.32,1.,smoothstep(.72,1.30,r));
    finalColor=paint;
}
