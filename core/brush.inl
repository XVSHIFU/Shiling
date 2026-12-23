// Small local coordinate systems. A brush's origin is a joint, not the sprite's centre.
// Cubics are sampled only at the resolution required for the small on-screen silhouette.
inline float band(float x,float a,float b){return ease((x-a)/(b-a));}
inline float gesture(float x,float a,float b,float c,float d){return band(x,a,b)*(1-band(x,c,d));}
inline float lerp(float a,float b,float k){return a+(b-a)*k;}
inline float moment(){return habitat.clock<0?T:habitat.clock;}
inline bool visitor(){return !(mode&NoVisitors);}
inline bool outside(){return corners&&(mode&Outside)!=0;}
inline bool night(){return (mode&Night)!=0;}
// Jittered slots keep the long idle quiet. The first 9s are a stable pose for thumbnails.
// Neighbouring slots can never overlap. Hosts can replay one phrase without resetting snow.
float phrase(){
    if(mode&Calm)return -10;
    float t=moment()-9;
    if(t<0)return -10;
    int n=(int)(t/57);
    float past=t-57*n-(n?rand01(n*781+profile*59)*22:0);
    return past>=0&&past<=6?past:-10;
}
float blink(float offset=0){
    if(mode&Calm)return 0;
    float t=fmod1((moment()+offset)/13.7f)*13.7f;
    return gesture(t,1.3f,1.4f,1.47f,1.6f)+gesture(t,9.44f,9.53f,9.59f,9.71f);
}
struct Brush {
    Local m;
    float z;
    Brush(float x,float y,float zoom=1,float angle=0,bool mirror=false):
        m(x,y,angle,zoom,mirror?-1.f:1.f),z(zoom){}
    Point at(float x,float y)const{return m.pt(x,y);}
    void spot(float x,float y,float r,C c,float a=1)const{
        auto p=at(x,y);dot(p.x,p.y,r*z,c,a);
    }
    void egg(float x,float y,float rx,float ry,C c,float a=1,float tilt=0)const{
        Point p[24];float u=cs(tilt),v=sn(tilt);
        for(int i=0;i<24;i++){
            float s=pi*i/12,dx=rx*cs(s),dy=ry*sn(s);
            p[i]=at(x+dx*u-dy*v,y+dx*v+dy*u);
        }
        fill(c,a,p,24);
    }
    void pen(float x,float y,float x1,float y1,C c,float weight=1,float a=1)const{
        m.arm(x,y,x1,y1,c,a,weight*z);
    }
    void arc(Point f,Point b,Point d,Point l,C c,float w=1,float a=1)const{
        Point pts[13];
        for(int i=0;i<=12;i++){
            float t=i/12.f,u=1-t;
            pts[i]=at(u*u*u*f.x+3*t*u*(u*b.x+t*d.x)+t*t*t*l.x,u*u*u*f.y+3*t*u*(u*b.y+t*d.y)+t*t*t*l.y);
        }
        stroke(c,a,w*z,pts,13);
    }
    // First knot, then one pair of control points and a knot per segment.
    template<int N> void wash(const Point(&nodes)[N],C c,float a=1,C outline=0,float w=.76f)const{
        static_assert(N>=4&&(N-1)%3==0,"Expected cubic control triples");
        Point p[1+7*((N-1)/3)];int n=0;
        p[n++]=at(nodes[0].x,nodes[0].y);
        for(int i=0;i<N-1;i+=3){
            Point f=nodes[i],b=nodes[i+1],d=nodes[i+2],l=nodes[i+3];
            for(int j=1;j<=7;j++){
                float t=j/7.f,u=1-t;
                p[n++]=at(u*u*u*f.x+3*t*u*(u*b.x+t*d.x)+t*t*t*l.x,u*u*u*f.y+3*t*u*(u*b.y+t*d.y)+t*t*t*l.y);
            }
        }
        fill(c,a,p,n);
        if(outline)stroke(outline,a,w*z,p,n);
    }
    void eye(float x,float y,float r,float closed,C color=0x26222a)const{
        if(closed>.67f){arc({x-r,y},{x-r*.4f,y+r*.58f},{x+r*.48f,y+r*.64f},{x+r,y-.2f},color,.94f);return;}
        egg(x,y,r,r*(1.12f-closed),color);
        spot(x+r*.34f,y-r*.36f,r*.32f,white,.94f);
    }
};
void ribbonEdge(bool right,bool below,C tint,float length,float weight=1,float lag=0){
    if(!corners||!outside())return;
    float ext=low(length,high(2,H*.5f-R+5));
    for(int i=-5;i<17;i++){
        auto trace=[&](float n)->Point{
            float u=clip(n/12.f),a=pi*.5f*u;
            float extra=1.6f+lag+.85f*sn(.5f+n*.44f+T*.42f);
            float x=R-(R+extra)*sn(a)+high(0,-n)*6;
            float y=R-(R+extra)*cs(a)+high(0,n-12)*ext*.2f;
            return {right?W-x:x,below?H-y:y};
        };
        auto p=trace((float)i),q=trace(i+1.f);
        float life=sn(pi*(i+5.5f)/22);
        line(p.x,p.y,q.x,q.y,tint,life*.78f,weight*(.43f+life*.67f));
    }
}
void shimmer(float x,float y,float span,C c,float a,float kick=0){
    if(!outside()||!corners)return;
    for(int i=0;i<7;i++){
        float k=i/6.f,u=sn(T*.91f+i*5.7f),v=sn(i*2.13f+1.3f*T);
        float w=span*(1-.65f*k)*(.55f+.31f*u),dx=v*(2+kick*17);
        float yy=y+k*8+kick*sn(i+T)*2;
        line(x+dx-w,yy,x+dx+w,yy,c,a*(1-.85f*k),1.55f-.96f*k);
        line(x+dx+4+w,yy,x+dx+7+1.3f*w,yy,c,.54f*a*(1-.85f*k),.77f);
    }
}
