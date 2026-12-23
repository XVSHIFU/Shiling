// Window pasture. All plants grow by elapsed wall time, even when the app is shut.
// Stepped silhouettes are authored at their final resolution. No per-pixel allocations.
struct Plot {
    float x,y,s,dir;
    Plot(float u,float v,float scale=1):x(u),y(v),s(scale),dir(habitat.reverse?-1.f:1.f){}
    float X(float u)const{return dir==1?x+u*s:W-x-u*s;}
    float Y(float v)const{return y+v*s;}
    Plot here(float u,float v)const{return Plot(x+u*s,y+v*s,s);}
    void box(float u,float v,float w,float h,C c,float a=1)const{
        Point p[]={{X(u),Y(v)},{X(u+w),Y(v)},{X(u+w),Y(v+h)},{X(u),Y(v+h)}};
        fill(c,a,p,4);
    }
};
constexpr C bean=0x553e45,clay=0xad6251,terra=0xcc7556,cream=0xffe7af,grass=0x659851,sprig=0xa8c85c;
void hut(Plot p,bool dusk,int season){
    p.box(-17,-22,34,22,bean);p.box(-16,-19,31,18,0xe5a975);p.box(-14,-17,28,15,0xffdfaa);
    p.box(6,-33,6,13,bean);p.box(7,-33,3,10,terra);p.box(5,-35,8,3,bean);
    float z=fmod1(.25f*T);
    if(dusk||season==3)for(int i=0;i<3;i++){
        float f=fmod1(z+i*.33f);
        p.box(8+6*ease(f),-37-15*f,3+f*4,2+f*2,0xada3b1,.72f*(1-f));
    }
    for(int i=0;i<8;i++){
        float u=20-2.f*i;
        p.box(-u,-20-i*2.f,u*2,3,bean);
        p.box(1-u,-20-i*2.f,2*u-3,2,i%3?0xd36e55:0xe69065);
        p.box(1-u,-20-i*2.f,u,1,season==3?0xe3f2f4:0xffb67a);
    }
    p.box(-5,-35,10,3,bean);p.box(-4,-35,8,2,season==3?white:terra);
    p.box(-8,-20,16,3,bean,.53f);p.box(-13,-17,26,1,0xca8066);
    p.box(-5,-12,10,12,bean);p.box(-3,-14,6,3,bean);
    p.box(-3,-11,6,11,clay);p.box(-2,-12,4,1,clay);p.box(1,-6,1.8f,1.8f,0xffce6d);
    for(int j=-1;j<=1;j+=2){
        float x=j*10.f;
        p.box(x-3,-12,6,7,bean);p.box(x-2,-11,4,5,dusk?0xffd663:0x82bac5);
        p.box(x-2,-11,2,2,0xfff8cc);p.box(x-4,-6,8,1.85f,terra);
        if(dusk)glow(p.X(x),p.Y(-9),12*p.s,0xffb74a,.53f);
    }
    p.box(-7,-1,14,2,0x93716b);p.box(-6,-1,12,1,0xeac28d);
}
void mill(Plot p,bool dusk){
    for(int i=0;i<4;i++){
        float u=10.f-i;
        p.box(-u,-8-i*7.f,u*2,9,bean);
        p.box(1-u,-7-i*7.f,u*2-2,7,i%2?0xebc38b:cream);
    }
    p.box(-4,-9,8,9,clay);p.box(-3,-7,6,7,bean);
    p.box(-10,-27,20,3,bean);
    for(int i=0;i<4;i++)p.box(-9+i*2.f,-29-i*2.f,18-4.f*i,2,terra);
    for(int i=0;i<4;i++){
        float theta=i*pi*.5f+T*.56f;
        Local a(p.X(0),p.Y(-24),theta,p.s);
        a.arm(0,0,0,18,bean,1,1.6f*p.s);
        a.shape({{0,6},{-3,7},{-5,18},{0,18}},0xffeabd,1);
        a.arm(-4,18,-2,7,clay,1,1.1f*p.s);
        a.arm(-4,14,0,14,0xb4674e,1,1.01f*p.s);
    }
    p.box(-3,-27,6,6,bean);p.box(-2,-26,4,4,0xffbe53);
    p.box(5,-16,2,3,dusk?0xffb950:0x638a8c);
}
void fruitTree(Plot p,bool dusk,int season){
    p.box(-4,-21,7,22,bean);p.box(-2,-21,3,21,0x9e5741);
    p.box(2,-14,5,3,bean);p.box(6,-20,3,8,bean);
    C deep=season==2?0xb56036:0x487a57,light=season==2?0xffc45b:season==3?0xe6f3f6:0x9cc957;
    for(int i=0;i<5;i++){
        auto leaf=p.here(i<3?i*11.f-11:i*13.f-46,i<3?-22.f:-33.f);
        leaf.box(-9,-5,18,10,deep);leaf.box(-6,-8,12,16,deep);
        leaf.box(-8,-5,15,8,light);leaf.box(-5,-7,10,12,light);
        leaf.box(-6,-4,4,2,0xf4eb9d);leaf.box(1,1,4,4,season==3?white:season==0?0xffaaa6:0xd5433c);
        leaf.box(1,1,2,1,0xffedb1);
    }
    if(dusk)firelight(p.X(14),p.Y(-13+3*sn(T)),.72f,1.62f);
}
void crops(Plot p,int seed,int step,int n){
    C root=seed==1?0xbf3246:0xe78337;
    p.box(-9,-2,18,3,0x925239);
    p.box(-8,-2,16,1,0xf1b470);
    float sway=sn(T*.98f+n)*.99f;
    if(!step){
        p.box(-2,-4,5,2,0x784f32);
        p.box(-1,-5,3,2,cream);return;
    }
    float h=step==1?5.f:step==2?10.f:seed==2?19.f:13.f;
    p.box(-1,-h,2,h-2,0x49894d);
    for(int j=-1;j<=1;j+=2){
        float y=-h-(j==1?2.f:0);
        p.box(j>0?0.f:-6.f,y,6,3,grass);
        p.box(j>0?3+sway:-7+sway,y-2,5,3,sprig);
        p.box(j>0?3.f:-6.f,y-1,3,1,0xefec98);
    }
    if(step>=3){
        if(seed==2){
            p.box(-6,-h-6,12,7,0xec952c);p.box(-4,-h-9,8,13,0xffd45e);
            p.box(-6,-h-5,12,5,0xffda5d);p.box(-3,-h-5,6,5,0x8d4f32);
            p.box(-2,-h-4,2,1,cream);
        }else{
            p.box(-5,-9,10,5,root);p.box(-3,-10,6,8,root);p.box(-2,-9,3,2,0xffce8b);
            if(seed==1){p.box(-2,-4,4,2,0xfff0d1);p.box(-4,-5,7,1,0xffb8ab);}
            else p.box(1,-6,3,1,0xcb5f32);
        }
    }
}
void bun(Plot p,float sit,float tick,float nibble,bool dusk){
    const C fur=0xfff3d9,shade=0xf0c5b2;
    float tail=sn(T*4.33f)*.77f;
    p.box(9,-8+tail,5,5,bean);p.box(9,-7+tail,4,3,fur);
    p.box(-6,-12,16,12,bean);p.box(-4,-14,12,14,bean);p.box(-4,-12,12,10,fur);p.box(6,-10,4,7,shade);
    p.box(-8,-3,8,3,bean);p.box(-7,-3,6,2,fur);p.box(1,-3,6,2,fur);
    auto h=p.here(-6,-11+sit*4+nibble);
    for(int j=0;j<2;j++){
        float x=-3+j*6.f,u=j?tick*3:0;
        h.box(x-2,-14+u,5,10-u,bean);h.box(x-1,-15+u,3,1,bean);
        h.box(x-1,-14+u,3,9-u,fur);h.box(x,-13+u,1.52f,6-u,0xf6a096);
    }
    h.box(-6,-5,13,11,bean);h.box(-8,-3,17,7,bean);
    h.box(-5,-5,11,10,fur);h.box(-7,-3,15,6,fur);
    h.box(-8,2,2,1.6f,0xcf7368);
    bool closed=tick>.5f||(dusk&&sit>.84f);
    h.box(-4,-1,closed?3.f:2.f,closed?1.f:3.f,0x363643);h.box(-1,1,3,2,0xe99586);
    if(!closed)h.box(-4,-1,1,1,white);
}
void pasture(){
    bool dusk=night(),compact=W-2*R<218;
    int season=profile<24?profile/6:profile<28?profile-24:profile==35||profile==36||profile==37?2:
        profile==28||profile==33||profile==34?1:profile==30||profile==31||profile==32?0:3;
    float p=phrase(),k=compact?.73f:W-2*R<300?.8f:W>730?1.18f:1;
    int stage=habitat.age>=24?3:habitat.age>=6?2:habitat.age>=.5f?1:0;
    float origin=R+5;
    Plot land(origin,0,k);
    C turf=season==2?0xcd8942:dusk?0x477f65:grass,top=season==3?0xe0f2ff:season==2?0xf7cf65:sprig;
    float size=low(145,(W-2*origin)/k*.72f);
    // A small island at each end leaves the status bubble and the space above text free.
    for(int j=0;j<(compact?1:2);j++){
        Plot patch=j?Plot(W-origin-82*k,0,k):land;
        float span=j?82:size;
        patch.box(-2,-1,span+3,2,0x8a5e45);
        patch.box(0,-3,span-2,3,turf);patch.box(3,-4,span-10,2,top);
        for(int i=0;i<(int)(span/4);i++){
            float u=i*4.f;
            if(i%2==1)patch.box(u,-5,3,2,top);
            if(rand01(414+i)>.67f){
                patch.box(u,-7,1.74f,3,turf);patch.box(u+2,-8,1.66f,3,top);
                if(i%3==0)patch.box(u,-9,2.1f,2.1f,season==0?0xf89098:cream);
            }
        }
    }
    if(!compact&&habitat.prop!=3){
        Plot cabin(W-origin-39*k,-4*k,k);
        for(int i=0;i<2;i++){
            auto fence=cabin.here(i==0?-39.f:20.f,0);
            for(int j=0;j<3;j++)fence.box(j*7.f,-9,3,9,0xae6341);
            fence.box(0,-6,18,3,0xe8ac76);
        }
        if(habitat.prop==1)mill(cabin,dusk);
        else if(habitat.prop==2)fruitTree(cabin,dusk,season);
        else hut(cabin,dusk,season);
        if(corners&&outside())shimmer(cabin.X(0),H+3,21,dusk?0xe49445:0x81adc2,.58f);
    }
    if(corners&&outside()){
        bool rev=habitat.reverse!=0;
        ribbonEdge(rev,false,turf,19,1.39f);
        ribbonEdge(!rev,true,turf,18,1.11f);
        for(int i=0;i<5;i++){
            float a=i*.25f;
            float u=R-(R+2.7f)*sn(a),v=R-(R+2.7f)*cs(a);
            Plot(u,v,1).box(-2,-2,5,3,i%2?turf:top);
        }
        shimmer(land.X(30),H+3,24,0x609eae,.64f);
    }
    int count=compact?1:3;
    for(int i=0;i<count;i++)crops(land.here(13+20.f*i,-3),habitat.seed,stage,i);
    float who=compact?36.f:69.f;
    float feed=mode&Calm?-1:habitat.fed;
    bool feeding=feed>=0&&feed<5.2f;
    float time=feeding?feed:p,approach=gesture(time,.15f,1.48f,3.03f,4.41f);
    float l=gesture(time,1.46f,1.94f,2.78f,3.08f),arc=absf(sn(approach*pi*2));
    float mid=low(size-16,who+(compact?22:36));
    float u=lerp(mid,who+5,approach);
    float nibble=l*sn(time*15)*.95f;
    if(feeding){
        float drop=ease(feed*1.6f);
        auto treat=land.here(who-10,-5-28*(1-drop*drop));
        float shrink=1-ease((feed-1.62f)/1.31f);
        if(shrink>.05f){
            treat.box(-5,-5*shrink,10*shrink,5*shrink,0xff8d38);treat.box(-6,-7*shrink,3,5*shrink,grass);
        }
        float burst=band(feed,2.62f,3.86f);
        if(burst>0&&burst<1){
            auto happy=land.here(u+5,-27-burst*15);
            happy.box(-3,-3,6,3,0xe45765,1-burst);happy.box(-1,0,2,2,0xe45765,1-burst);
            happy.box(-3,-5,2,2,0xe45765,1-burst);happy.box(1,-5,2,2,0xe45765,1-burst);
        }
    }
    float sit=dusk&&!feeding&&p<0?.98f:l;
    bun(land.here(u,-3-arc*7),sit,blink(.35f),nibble,dusk);
    if(dusk&&D>0)for(int i=0;i<(int)clip(W*D/206.f,0,8);i++){
        float x=R+(W-2*R)*rand01(16*i+62)+sn(.7f*T+i)*6;
        firelight(x,-29-12*sn(T*.91f+i*17),.52f+.26f*sn(i+T),1.31f);
    }
}
