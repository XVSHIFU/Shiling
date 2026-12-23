#pragma once
// The desktop and web renderers use the same pointer and collision model.
// Tuning and release estimator adapted from PC2005-cloud/dsh-pet v0.4.14
// (MIT, see docs/dsh-pet-LICENSE.txt). Positions are in host pixels, time in ms.
#if defined(__wasm__)
extern "C" float sqrtf(float);
extern "C" float expf(float);
#else
#include <cmath>
#endif

namespace shiling_motion {
struct Bounds { float left,top,right,bottom; };
struct Pose { float x,y,scaleX,scaleY,tilt; };
enum Phase { Still, Held, Placing, Flying };
inline float clamp(float x,float a,float b){return x<a?a:x>b?b:x;}
inline float mag(float x){return x<0?-x:x;}
inline float length(float x,float y){return sqrtf(x*x+y*y);}

class Body {
    struct Point { double time;float x,y; };
    // Bounded even with high polling rate mice. Four samples per 8 ms segment.
    Point trail[96];
    int count=0,head=0;
    double lastFrame=0;
    float targetX=0,targetY=0,dx=0,dy=0,unit=1;
    float hitAge=1,impact=0;
    bool wall=false;
    void record(float x,float y,double now){
        if(count){
            auto &last=trail[(head+95)%96];
            if((last.x==x&&last.y==y)||now<last.time)return;
            if(now-last.time<2)return;
        }
        trail[head]={now,x,y};head=(head+1)%96;
        if(count<96)count++;
    }
    bool velocity(double now){
        // Ignore pauses, shaky clicks, and stale travel before a change of direction.
        const Point *first=nullptr,*prev=nullptr,*last=nullptr;
        float initial=0,peak=0,end=0;
        double firstEnd=0;
        for(int i=0;i<count;i++){
            auto &p=trail[(head+96-count+i)%96];
            if(now-p.time>150)continue;
            last=&p;
            if(!first){first=prev=&p;continue;}
            if(p.time-prev->time<8)continue;
            end=length(p.x-prev->x,p.y-prev->y)*1000.f/(unit*float(p.time-prev->time));
            if(firstEnd==0){initial=end;firstEnd=p.time;}
            if(end>peak)peak=end;
            prev=&p;
        }
        if(!first||last->time-first->time<20)return false;
        float ax=last->x-first->x,ay=last->y-first->y;
        float dist=length(ax,ay);
        if(dist<4*unit)return false;
        float average=1000.f*dist/(unit*float(last->time-first->time));
        float span=float(prev->time-firstEnd);
        float gain=1+.6f*clamp((end-initial)/(8*(span<20?20:span)),0,1);
        float speed=3600*(1-expf(-.5f*(average+peak)*gain/3600));
        if(speed<500)return false;
        vx=ax*speed*unit/dist;vy=ay*speed*unit/dist;
        return true;
    }
    void hit(float &normal,float &tangent,bool side,float dt){
        float speed=mag(normal)/unit;
        normal=speed<40?0:-normal*.78f;
        tangent*=1-2.5f*dt;
        if(speed>=110){
            float force=.10f+.23f*clamp((speed-160)/1300,0,1);
            if(hitAge>.08f||force>=impact){
                hitAge=0;impact=force;wall=side;
            }
        }
    }
    void step(float dt,const Bounds &b,bool animate){
        hitAge+=dt;
        if(phase==Flying){
            vy+=1400*unit*dt;
            x+=vx*dt;y+=vy*dt;
            if((x<=b.left&&vx<0)||(x>=b.right&&vx>0))hit(vx,vy,true,dt);
            if((y<=b.top&&vy<0)||(y>=b.bottom&&vy>0))hit(vy,vx,false,dt);
            if(y>=b.bottom&&vy==0&&mag(vx)<15*unit&&hitAge>=.22f)phase=Still;
        }else if(phase!=Still){
            float tx=clamp(targetX,b.left,b.right),ty=clamp(targetY,b.top,b.bottom);
            // Overdamped while held. A gentle release finishes at the exact pointer target.
            const float k=phase==Held?200.f:576.f,c=phase==Held?30.f:48.f;
            vx+=((tx-x)*k-vx*c)*dt;vy+=((ty-y)*k-vy*c)*dt;
            x+=vx*dt;y+=vy*dt;
            if(!animate||(phase==Placing&&mag(x-tx)+mag(y-ty)<.45f*unit&&mag(vx)+mag(vy)<12*unit)){
                x=tx;y=ty;vx=vy=0;
                if(phase==Placing)phase=Still;
            }
        }
        x=clamp(x,b.left,b.right);y=clamp(y,b.top,b.bottom);
        const float lean=phase==Flying?clamp(vx/(65*unit),-28,28):
                         phase==Held?clamp(-vx/(100*unit),-14,14):0;
        tilt+=(lean-tilt)*clamp(dt*18,0,1);
        if(phase==Still||!animate)tilt=0;
    }
public:
    Phase phase=Still;
    float x=0,y=0,vx=0,vy=0,tilt=0;
    void grab(float atX,float atY,float pointerX,float pointerY,double now,float density=1){
        phase=Held;unit=density;lastFrame=now;
        targetX=x=atX;targetY=y=atY;dx=atX-pointerX;dy=atY-pointerY;
        head=count=0;vx=vy=tilt=impact=0;hitAge=1;
        record(pointerX,pointerY,now);
    }
    void pull(float px,float py,double now){
        if(phase!=Held)return;
        record(px,py,now);targetX=px+dx;targetY=py+dy;
    }
    void drop(double now,bool animate=true){
        if(phase!=Held)return;
        vx=vy=0;
        phase=animate&&velocity(now)?Flying:Placing;
        lastFrame=now;
    }
    void stop(){phase=Still;vx=vy=tilt=impact=0;}
    void advance(double now,Bounds b,bool animate=true){
        if(phase==Still)return;
        if(b.right<b.left)b.left=b.right=(b.left+b.right)*.5f;
        if(b.bottom<b.top)b.top=b.bottom=(b.top+b.bottom)*.5f;
        if(!animate&&phase==Flying){stop();return;}
        float dt=clamp(float(now-lastFrame)*.001f,0,.05f);
        lastFrame=now;
        // Small advances avoid tunnelling and make floor friction independent of frame rate.
        float steps=dt*120,travel=dt*length(vx,vy)/(8*unit);
        int n=1+(int)clamp(steps>travel?steps:travel,0,63);
        for(int i=0;i<n&&phase!=Still;i++)step(dt/n,b,animate);
    }
    Pose pose() const {
        float s=0;
        if(hitAge<.22f){
            // Initial compression, a small overshoot, then a quiet return.
            float u=hitAge/.22f;
            if(u<.2f)s=u*5;
            else if(u<.65f)s=1-1.23f*(u-.2f)/.45f;
            else s=-.23f*(1-u)/.35f;
        }
        s*=impact;
        return {x,y,1+(wall?-s:s*.48f),1+(wall?s*.48f:-s),tilt};
    }
};
}
