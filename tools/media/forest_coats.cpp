// Offline conversion of the four painted Krita swatches. The game reads only
// the finished atlas. Fur runs from neck to tail, or down the leg for joints.
#include "raylib.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace {
constexpr int Size=256,Pad=24,Span=Size-2*Pad;
using Tile=std::array<float,Span*Span>;
unsigned char channel(float c){return (unsigned char)std::clamp(int(c+.5f),0,255);}
float value(Color c){return c.r*.299f+c.g*.587f+c.b*.114f;}
struct Tint {float r,g,b,contrast;};
constexpr Tint colors[]={
    {116,117,114,1.f},{106,77,56,1.f},{196,181,146,1.32f},{89,96,98,1.40f},
    {175,171,153,.65f},{141,102,76,.73f},{112,111,105,.83f},{101,75,56,.82f}
};

// Keep the actual fine fibres from the painting. Subtract the local average
// before adding coat colour, so the swatch's broader shadows cannot form bands.
void fibres(Tile& v,bool boar){
    const Tile raw=v;
    constexpr int radius=9;
    for(int y=0;y<Span;y++)for(int x=0;x<Span;x++){
        float local=0,weight=0;
        for(int j=-radius;j<=radius;j++)for(int i=-radius;i<=radius;i++){
            const float k=float((radius+1-std::abs(i))*(radius+1-std::abs(j)));
            local+=raw[std::clamp(y+j,0,Span-1)*Span+std::clamp(x+i,0,Span-1)]*k;
            weight+=k;
        }
        const float grain=raw[y*Span+x]-local/weight;
        v[y*Span+x]=82.f*std::tanh(grain*(boar?3.20f:2.44f)/82.f);
    }
}

float sampleHair(const Tile& tile,float u,float v){
    const float x=std::clamp(u,0.f,1.f)*(Span-1),y=std::clamp(v,0.f,1.f)*(Span-1);
    const int i=std::min(int(x),Span-2),j=std::min(int(y),Span-2);
    const auto row=[&](int r){return tile[r*Span+i]*(1-(x-i))+tile[r*Span+i+1]*(x-i);};
    return row(j)*(1-(y-j))+row(j+1)*(y-j);
}
float smooth(float t){
    t=std::clamp(t,0.f,1.f);
    return t*t*(3-2*t);
}
Color hair(const Tile& tile,int cell,float u,float v){
    const Tint tint=colors[cell];
    const bool boar=cell%2==1;
    float grain,light=0,warmth=0;
    if(cell<2){
        // u runs from rump to neck, v from the spine to the belly. Fan the
        // hairs over the shoulder and haunch without repeating the texture.
        const float shoulder=std::exp(-35.f*(u-.71f)*(u-.71f));
        const float hip=std::exp(-44.f*(u-.21f)*(u-.21f));
        const float x=u+.08f*std::sin(PI*u)*std::sin(PI*v);
        const float y=v+.075f*std::sin(PI*v)*(shoulder+hip);
        grain=sampleHair(tile,x,y);
        // A few sunlit tips of the guard coat survive the final minification.
        // Use the lightest fibres from the painting and let them cross the
        // softer undercoat, with a denser ruff at the base of the neck.
        const float tips=sampleHair(tile,.10f+.61f*u-.09f*v,.03f+.25f*u+.64f*v);
        const float highlight=smooth((tips-12.f)/45.f);
        grain+=(highlight-.08f)*(boar?43.f:55.f+29.f*shoulder);
        const float flank=smooth((v-.09f-.09f*hip+.08f*shoulder)*1.48f);
        if(boar){
            light=-19.f+27.f*flank+7.f*hip+7.f*shoulder-24.f*smooth((v-.65f)*3.f);
            warmth=4.f*flank;
        }else{
            const float ruff=smooth((u-.61f)*3.2f)*smooth((v-.22f)*2.5f);
            light=-31.f+70.f*flank+34.f*ruff+11.f*shoulder+6.f*hip;
            warmth=12.f*flank-3.f;
        }
    }else{
        // Rotate a continuous patch of the fine hair down the leg or muzzle.
        // Mirroring about the centre here would give each limb a chevron.
        const float across=(u-.5f)*.33f,along=(v-.5f)*.40f;
        grain=sampleHair(tile,.51f+across-along,.44f+across+along)*tint.contrast;
        if(!boar)grain+=25.f*(smooth((grain-5.f)/28.f)-.22f);
    }
    const float d=light+grain;
    return {channel(tint.r+d+warmth),channel(tint.g+d*.97f),
            channel(tint.b+d*(boar?.72f:.97f)-warmth),255};
}
void prepare(Color* dest,const Color* src,int patch){
    Tile v{};
    float sum=0;
    for(int y=0;y<Span;y++)for(int x=0;x<Span;x++){
        const int ox=(patch%2)*1024+15+x*994/Span,oy=(patch/2)*1024+15+y*994/Span;
        float sample=0;
        for(int j=0;j<4;j++)for(int i=0;i<4;i++)sample+=value(src[(oy+j)*2048+ox+i]);
        v[y*Span+x]=sample/16;
        sum+=sample/16;
    }
    const float mean=sum/v.size();
    if(patch<2)fibres(v,patch==1);
    for(int cell:{patch,patch+4,patch+6}){
        if(cell>=4&&patch>=2)continue;
        const Tint c=colors[cell];
        for(int y=0;y<Size;y++)for(int x=0;x<Size;x++){
            const int u=std::clamp(x-Pad,0,Span-1),t=std::clamp(y-Pad,0,Span-1);
            Color& out=dest[((cell/4)*Size+y)*4*Size+(cell%4)*Size+x];
            if(patch<2){
                out=hair(v,cell,u/float(Span-1),t/float(Span-1));
            }else{
                const float d=(v[t*Span+u]-mean)*c.contrast;
                out={channel(c.r+d*(patch==3?1.08f:.98f)),channel(c.g+d*.99f),
                     channel(c.b+d*(patch==3?.82f:1.f)),255};
            }
        }
    }
}
}
int main(int argc,char** argv){
    if(argc!=4||std::string_view(argv[1])!="--no-audio"||FileExists(argv[3]))return 2;
    SetTraceLogLevel(LOG_ERROR);
    Image src=LoadImage(argv[2]);
    if(!src.data||src.width!=2048||src.height!=2048)return 3;
    ImageFormat(&src,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Image output=GenImageColor(Size*4,Size*2,BLANK);
    for(int tile=0;tile<4;tile++)prepare((Color*)output.data,(const Color*)src.data,tile);
    bool ok=ExportImage(output,argv[3]);
    UnloadImage(src);UnloadImage(output);
    return ok?0:4;
}
