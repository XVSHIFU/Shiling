// The same drawing instructions run on Windows and in the generated browser renderer.
// No heap, filesystem, clock or network. Hosts choose when to render and send geometry only.
#include "scene.h"
#include "themes.h"
#if defined(__wasm__)
extern "C" float sinf(float);
extern "C" float sqrtf(float);
#else
#include <cmath>
#endif

namespace scene {
using K=Kind;
using C=unsigned;
constexpr C white=0xffffff, gold=0xffc44c, green=0x449477;
constexpr float pi=3.14159265f;
constexpr int limit=65536;
float out[limit]; int pos;
struct Wake{float x,start,force;};
Wake wakes[14]; int slot;
float W,H,R,T,D,A,Mx,My;
C ink,lit; K kind; int profile; bool corners,interactive,particles;
int mode;
struct Habitat {
    float clock=-1, age=0, fed=-1;
    int seed=0, prop=0, reverse=0;
};
Habitat habitat;
inline float low(float a,float b){return a<b?a:b;}
inline float high(float a,float b){return a>b?a:b;}
inline float absf(float a){return a>0?a:-a;}
inline float clip(float a,float l=0,float h=1){return high(l,low(a,h));}
inline float ease(float x){ x=clip(x); return x*x*(3-2*x); }
inline float fmod1(float a){float q=a-(int)a;return q<0?q+1:q;}
inline float sn(float x){return sinf(x);}
inline float cs(float x){return sinf(x+pi*.5f);}
inline float rand01(int seed){
    unsigned a=(unsigned)seed*0x9e3779b9u;
    a^=a>>16; a*=0x7feb352du; a^=a>>15; a*=0x846ca68bu; a^=a>>16;
    return (a&0xffffff)*(1.f/16777216.f);
}
inline C gradient(C a,C b,float t){
    t=clip(t);
    C r=0;
    for(int i=0;i<24;i+=8)r|=(C)(((a>>i)&255)*(1-t)+((b>>i)&255)*t+.5f)<<i;
    return r;
}
struct Point{float x,y;};
inline void emit(int op, C color, float alpha, float width, const Point* p,int n){
    // Strength affects fine strokes, glows and particle contrast independently
    // from the final layer opacity. At 100% preserve the authored palette.
    if(A!=1.f){
        float a=clip(alpha);
        float gain=.25f+.75f*A;
        alpha=a*gain/(1.f+(gain-1.f)*a);
        if(A<1.f)alpha*=.58f+.42f*A;
    }
    if(alpha<.007f||n<2||pos+5+2*n>limit)return;
    out[pos++]=(float)op; out[pos++]=(float)n;out[pos++]=(float)color;
    out[pos++]=low(alpha,1); out[pos++]=width;
    for(int i=0;i<n;i++){out[pos++]=p[i].x;out[pos++]=p[i].y;}
}
inline void stroke(C c,float a,float weight,const Point* p,int n){emit(0,c,a,weight,p,n);}
inline void fill(C c,float a,const Point* p,int n){emit(1,c,a,0,p,n);}
inline void line(float x,float y,float x2,float y2,C c,float a,float weight=.8f){
    Point p[]={{x,y},{x2,y2}};stroke(c,a,weight,p,2);
}
inline void oval(float x,float y,float rx,float ry,C c,float a,float border=0){
    if(rx<.08f||ry<.08f)return;
    Point p[]={{x,y},{rx,ry}};emit(border==0?2:3,c,a,border,p,2);
}
inline void dot(float x,float y,float r,C c,float a){oval(x,y,r,r,c,a);}
inline void glow(float x,float y,float r,C c,float a){
    Point p[]={{x,y},{r,r}}; emit(4,c,a,0,p,2);
}
inline void shine(float x,float y,float r,C c,float a){
    Point p[]={{x,y-r},{x+.19f*r,y-.22f*r},{x+.82f*r,y},{x+.18f*r,y+.2f*r},{x,y+r},
               {x-.18f*r,y+.2f*r},{x-.82f*r,y},{x-.19f*r,y-.22f*r}};
    fill(c,a,p,8);
}
struct Local{
    float x,y,u,v,sx,sy;
    Local(float x_,float y_,float angle,float zoom=1,float width=1):x(x_),y(y_),u(cs(angle)),v(sn(angle)),sx(zoom*width),sy(zoom){}
    Point pt(float x1,float y1)const{return {x+u*x1*sx-v*y1*sy,y+v*x1*sx+u*y1*sy};}
    void arm(float x0,float y0,float x1,float y1,C c,float a,float thick=.7f)const{
        Point p[]={pt(x0,y0),pt(x1,y1)};stroke(c,a,thick,p,2);
    }
    template<int N> void shape(const Point(&path)[N],C c,float a)const{
        Point p[N];for(int i=0;i<N;i++)p[i]=pt(path[i].x,path[i].y);fill(c,a,p,N);
    }
};
inline void blade(float x,float y,float dir,float r,C c,float a,float width=1){
    Local o(x,y,dir,r,width);
    const Point leaf[]={{0,0},{-.19f,-.23f},{-.22f,-.48f},{-.17f,-.70f},{0,-1},{.15f,-.77f},{.2f,-.5f},{.16f,-.25f}};
    o.shape(leaf,c,a);
    if(r>5)o.arm(0,0,0,-.89f,gradient(c,white,.7f),.7f*a,.52f);
}
inline float gap(){return low(R*.88f, W*.20f);}
inline float mask(float x){return ease((low(x,W-x)-gap())/15);}
inline float edge(float x){
    float t=high(0,R-low(x,W-x));return R-sqrtf(high(0,R*R-t*t));
}
inline float near(float x,float width){
    if(!interactive||My>26||My<-70||Mx<0||Mx>W)return 0;
    return ease(1-absf(x-Mx)/width)*ease((My+70)/55);
}
inline float disturb(float x,bool waves){
    if(!interactive)return 0;
    float sum=0;
    for(const auto &p:wakes){
        float age=T-p.start;if(p.force<=0||age<0||age>4.1f)continue;
        float d=absf(x-p.x);
        if(waves&&age<1.65f){
            float k=(d-90*age)/(13+11*age);
            if(absf(k)<2)sum+=cs(3.05f*k)*ease(1-absf(k)*.5f)*ease(1-age/1.65f)*p.force;
        }else if(!waves&&d<31)sum=high(sum,ease(1-d/31)*ease(1-age/4.1f));
    }
    return sum;
}

#include "winter.inl"
#include "plants.inl"
#include "brush.inl"
#include "holiday.inl"
#include "holiday_edges.inl"
#include "visitors.inl"
#include "habitats.inl"
#include "pasture.inl"

void draw(){
    if(mode&Pasture){pasture();return;}
    // Winter, rain and the lantern retain their original snow and water response.
    // The new autumn moon and summer embankment own the entire silhouette.
    if(kind==K::moon&&(corners||visitor())&&W>=200){moonGarden();return;}
    if(kind==K::firefly&&(corners||visitor())&&W>=200){summerPier();return;}
    switch(kind){
        case K::snow:case K::blizzard:case K::flurry:case K::icicle:case K::firstfrost:
        case K::xmas:case K::lanternsnow: snow(); break;
        case K::tide:case K::rain:case K::willow:case K::pond:case K::boat:case K::shower:
        case K::mist:case K::dew: water();break;
        case K::moon:case K::ghost:case K::fireworks:case K::heart:case K::festival:
        case K::lanterns:case K::galaxy:case K::balloon: celebration();break;
        default:garden();break;
    }
    if(kind==K::xmas||kind==K::lanternsnow||kind==K::boat)festivalDetail();
    if((corners||visitor())&&W>=200)habitats();
}
}
extern "C" const float* sh_data(){return scene::out;}
extern "C" void sh_reset(){
    scene::slot=0;for(auto& wake:scene::wakes)wake.force=0;
    scene::habitat=scene::Habitat{};
}
extern "C" void sh_life(float clock,float age,float fed,int seed,int prop,int reverse){
    scene::habitat={clock,age,fed,seed,prop,reverse};
}
extern "C" void sh_touch(float x,float time,float force){
    using namespace scene;
    wakes[slot]={x,time,clip(force,.05f,1.6f)};slot=(slot+1)%14;
}
extern "C" int sh_scene(int theme,float w,float h,float radius,float time,float density,float strength,
                        float pointerX,float pointerY,int features,unsigned color){
    using namespace scene;
    pos=0;if(theme<0||theme>=themeCount||w<80||h<18||w>10000||h>10000)return 0;
    W=w;H=h;R=clip(radius,2,low(h*.5f,50));T=time;D=clip(density,0,2.5f);A=clip(strength,0,2.2f);
    Mx=pointerX;My=pointerY;corners=(features&1)!=0;interactive=(features&2)!=0;particles=D>.01f;
    profile=theme;mode=features;
    const Theme& selected=themes[theme];kind=selected.kind;ink=color<=0xffffff?color:selected.ink;
    lit=color<=0xffffff?gradient(color,selected.light,.54f):selected.light;
    draw();
    return pos;
}
