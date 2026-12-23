// A thread follows the true radius, unrolling into either adjoining straight.
// Distances are along the sill (rather than angles) so stitches stay recognisable
// on everything from a square editor to a single-line capsule.
struct Hem {
    bool right,below;
    float turn;
    Hem(bool r,bool b):right(r),below(b),turn((R+3)*pi*.5f){}
    Point at(float s,float d)const{
        float a=clip(s/turn)*pi*.5f;
        float x=R-(R+d)*cs(a)+high(0,s-turn);
        float y=R-(R+d)*sn(a)+high(0,-s);
        return {right?W-x:x,below?H-y:y};
    }
    void thread(float start,float end,float d,C c,float width,float a)const{
        Point v[25];
        for(int i=0;i<=24;i++)v[i]=at(lerp(start,end,i/24.f),d);
        stroke(c,a,width,v,25);
    }
    void light(float s,float d,C c,float a)const{
        if(a<.01f)return;
        auto tip=at(s,d);glow(tip.x,tip.y,8.4f,c,.48f*a);shine(tip.x,tip.y,3.52f,c,a);
    }
};
void turnPage(float p){
    // A loose sheet folds up from one corner and leaves the first day behind.
    Hem binding(false,false);
    float a=gesture(p,.1f,.58f,1.02f,2.2f),u=band(p,.62f,2.25f);
    binding.thread(-4,binding.turn+29,1.5f,ink,1.12f,.66f);
    Brush page(R+17,-2);
    C edge=gradient(ink,0x432158,.37f);
    Point paper[]={{-10,0},{-10,-17},{10,-17},{10,-4},{6,0}};
    page.m.shape(paper,0xfff8e2,1);
    page.pen(-10,-16,-10,0,edge,.84f);
    page.pen(10,-16,10,-4,edge,.84f);
    page.pen(-10,0,6,0,edge,.84f);
    page.pen(6,0,10,-4,edge,.84f);
    page.pen(-10,-15,10,-15,ink,4);
    for(int side=-1;side<=1;side+=2)page.pen(side*5.f,-14.5f,side*5.f,-19,edge,1.4f);
    page.pen(-2.7f,-8,.4f,-10,edge,1.63f);
    page.pen(.4f,-10,.4f,-3,edge,1.76f);
    page.pen(-2.2f,-3,3,-3,edge,1.63f);
    Point flap[]={{6,0},{6,-4},{10,-4}};
    page.m.shape(flap,lit,.91f);
    if(a>.01f){
        Brush curl(R+23+37*u,-3-24*sn(u*2.72f),1-.3f*u,-u*1.2f);
        Point sheet[]={{-13,-8},{0,-9},{2,-4},{6,0},{-9,1},{-12,-1}};
        curl.m.shape(sheet,0xfff1cd,.94f*a);
        curl.arc({-13,-8},{-11,-1},{-9,2},{6,0},lit,1.1f,a);
        curl.pen(-7,-4,.2f,-4.3f,ink,1.02f,a);
    }
    binding.light(lerp(2,binding.turn,.5f+.5f*sn(3*p)),3.5f,lit,a);
    Hem foot(true,true);
    for(int i=0;i<7;i++)foot.light(foot.turn-13+8*i,4.5f, i&1?ink:lit,.42f+.5f*gesture(p,i*.19f,.3f+i*.19f,.53f+i*.19f,1.66f+i*.19f));
}
void redKnot(float p){
    // One continuous cord from the lantern, doubled back through a diamond.
    Hem cord(false,false);
    cord.thread(-2,cord.turn+24,3.7f,ink,1.32f,.92f);
    float j=gesture(p,.15f,.53f,.6f,2.44f)*sn(6.6f*(p-.16f));
    float lag=gesture(p,.35f,.81f,.94f,2.85f)*sn(6.6f*(p-.39f));
    float z=low(1,(H-R+7)/25.f);
    Brush bow(-4.7f,R+1.2f,z,j*.137f);
    for(int i=-1;i<=1;i+=2){
        bow.arc({0,4},{i*8.6f,-1},{i*6.4f,10},{0,6},ink,1.36f);
        bow.arc({0,6},{i*7.5f,11},{i*3.7f,14},{0,9},ink,1.31f);
        bow.pen(0,1.6f,i*3.6f,6,lit,1.1f);
        bow.pen(i*3.6f,6,0,10.5f,lit,1.1f);
    }
    bow.spot(0,6,1.77f,ink);bow.spot(0,6,.84f,0xffed97);
    auto tip=bow.at(0,10.8f);
    Brush tassel(tip.x,tip.y,z,.18f*lag+.052f*sn(T*.8f));
    for(int i=-2;i<=2;i++)tassel.pen(i*.38f,1.9f,i*1.02f,13-.4f*absf(float(i)),ink,.91f,.87f);
    tassel.spot(0,2,1.87f,lit);tassel.pen(-1.55f,4,1.55f,4,lit,1.14f);
    Hem end(true,true);
    end.thread(-1,end.turn+25,1.57f,ink,1.36f,.74f);
    for(int i=0;i<5;i++){
        auto q=end.at(end.turn*.32f+6*i,5);
        Brush stamp(q.x,q.y,.94f,pi*.25f);
        Point diamond[]={{-1.64f,-1.64f},{1.64f,-1.64f},{1.64f,1.64f},{-1.64f,1.64f}};
        stamp.m.shape(diamond,i%2?lit:ink,.8f);
        stamp.spot(0,0,.75f,0xffefa7);
    }
}
void lanternFish(float p){
    Hem cord(true,true);
    float t=gesture(p,.2f,1.84f,2.36f,4.88f),swing=sn(T*1.74f)*.14f-.3f*t;
    float x=W-R-25-low(38,W*.1f)*t;
    cord.thread(-4,cord.turn+14,2.23f,ink,1.2f,.57f);
    Brush fish(x,H+6.8f+sn(t*5)*1.28f,1,.092f*sn(t*6));
    fish.arc({8,0},{18,4},{(W-R-x)*.85f,-3},{W-R-x-14,-3.88f},lit,.87f,.83f);
    Brush fin(x+6,H+6.4f,.97f,swing+t*.31f*sn(9*p));
    Point fan[]={{0,0},{7,-5},{6,-.2f},{9,4},{4,3}};
    fin.m.shape(fan,ink,.91f);
    glow(x,H+6,12,lit,.33f);
    fish.egg(0,0,8.4f,4.75f,ink);fish.egg(-.6f,-.2f,7,3.87f,lit);
    fish.egg(-4,0,3.8f,3.22f,0xffea9e);
    for(int j=0;j<3;j++)fish.arc({j*2.f-2,-3.6f},{j*2.f+1,-1.7f},{j*2.f+1,1.7f},{j*2.f-2,3.6f},ink,.91f);
    fish.spot(-5,-.4f,1,0x652a2a);
    fish.pen(-6,3,-7,6,lit,.85f);
    for(int j=0;j<3;j++)dot(x-12-j*5.f,H+4+1.78f*sn(T+j),.9f+.2f*j,lit,.55f+t*.4f);
    Hem other(false,false);
    other.thread(0,other.turn+19,2,lit,1.07f,.6f);
    for(int i=0;i<3;i++){
        auto at=other.at(other.turn+i*7.f,3+3.f*i);
        glow(at.x,at.y,6,lit,.34f);
        dot(at.x,at.y,1.74f,lit,.82f);
    }
}
void paperLetter(float p){
    Hem edge(true,false);
    edge.thread(-7,edge.turn+25,2.1f,ink,1,.74f);
    float open=gesture(p,.25f,.92f,2.84f,3.54f),rise=gesture(p,.79f,1.63f,2.41f,3.12f);
    Brush a(W-R-20,-2,1,.046f*sn(2*pi*open));
    C fold=gradient(ink,0x993445,.22f);
    Point outer[]={{-13,0},{-13,-13},{13,-13},{13,0}};
    Point flap[]={{-13,-13},{0,-5-16*open},{13,-13}};
    a.m.shape(outer,0xf7a8b2,1);
    if(open>.5f)a.m.shape(flap,fold,1);
    Brush card(W-R-20+1.11f*rise,-2-13*rise,1,-.083f*rise);
    Point note[]={{-10,0},{-10,-11},{10,-11},{10,0}};
    card.m.shape(note,0xfff6e7,1);
    card.pen(-9.8f,-10.65f,9.8f,-10.65f,lit,1);
    card.spot(-1.48f,-7.8f,1.92f,ink);card.spot(1.48f,-7.8f,1.92f,ink);
    Point heart[]={{-3.28f,-7.27f},{3.28f,-7.27f},{0,-3.33f}};
    card.m.shape(heart,ink,1);
    Point front[]={{-13,0},{-13,-13},{0,-5},{13,-13},{13,0}};
    a.m.shape(front,lit,1);
    for(int i=-1;i<=1;i+=2){
        a.pen(i*13.f,0,0,-7,fold,.88f);
        a.pen(i*13.f,-13,0,-5,fold,1);
        a.pen(i*13.f,-13,i*13.f,0,fold,1);
    }
    a.pen(-13,0,13,0,fold,1);
    if(open<.5f)a.m.shape(flap,0xffc6c6,1);
    a.pen(-13,-13,13,-13,fold,.86f,1-open);
    a.spot(0,-5.4f,2.6f,fold);a.spot(-.64f,-6,.91f,0xffd3a5);
    Hem reply(false,true);
    reply.thread(-4,reply.turn+21,1.8f,lit,1,.82f);
    for(int i=0;i<4;i++)
        petal(R+10+10.f*i,H+5+sn(i+T)*1.37f,4.5f,.34f+1.9f*i+.58f*rise,.88f,i%2?ink:lit,.86f);
}
void dragonWake(float p){
    // The paddles send three wakes round the bend. Below, two bamboo-leaf parcels
    // barely lift as each bow wave passes. The centre stays free all the way across.
    Hem bend(false,true);
    bend.thread(-3,bend.turn+60,2.33f,ink,1.12f,.61f);
    float lift=0;
    for(int i=0;i<3;i++){
        float t=p-.31f*i,fade=gesture(t,.15f,.57f,1.88f,2.84f);
        float f=band(t,.17f,2.93f);
        float u=lerp(-7,bend.turn+72,f);
        lift+=gesture(t,.85f,1.18f,1.32f,1.76f)*.88f;
        if(fade>.004f){
            auto q=bend.at(u,5.5f);
            bend.thread(u-13,u,5.5f,ink,1.23f,fade*.88f);
            dot(q.x,q.y,1.87f,ink,fade*.77f);
            dot(q.x-.32f,q.y-.52f,.88f,white,fade);
        }
    }
    for(int i=0;i<2;i++){
        Brush wrap(R+16+16.f*i,H+11-lift,.95f-.19f*i,.082f*lift,i==1);
        Point leaf1[]={{-7,0},{-2,-9},{1,-10},{8,-1},{4,1}};
        Point leaf2[]={{-7,0},{-3,-7},{8,-1},{4,1}};
        wrap.m.shape(leaf1,ink,1);wrap.m.shape(leaf2,0x417952,1);
        wrap.pen(-2,-9,4,1,0xa1c174,1.46f);
        wrap.pen(-5,-4,5,-4,lit,1.3f);wrap.pen(-1,-8,-2,.4f,0xffdc89,.94f);
    }
    Hem line2(true,false);
    line2.thread(-5,line2.turn+23,2,ink,.91f,.66f);
    for(int i=0;i<3;i++){
        auto tip=line2.at(.71f*line2.turn+i*6,5);
        blade(tip.x,tip.y,-.39f-i*.42f+.12f*sn(T+i),10,ink,.82f,.91f);
    }
}
void weavingStar(float p){
    Hem cloth(true,true);
    float sew=band(p,.2f,2.56f),tight=gesture(p,.93f,1.81f,2.26f,3.65f);
    C thread=gradient(lit,0xfe83b3,.47f),metal=0x988aac;
    for(float s=-4;s<cloth.turn+25;s+=5.8f)
        cloth.thread(s,s+3,1.61f,ink,1.17f,.74f);
    cloth.thread(-5,cloth.turn+4,5,thread,.89f,.82f);
    Brush needle(W-R-27,H+6);
    needle.arc({24,-1},{7,8-6*tight},{-2,-7+5*tight},{-12,0},thread,1.11f,.94f);
    needle.arc({-12,0},{-21,8},{-21,-8},{-11,0},metal,1.37f);
    needle.pen(-18.5f,-.34f,-16.6f,-1.98f,0xffd789,1.12f);
    needle.pen(-11,0,-1,0,metal,1.3f);needle.pen(-1,0,13,0,metal,.82f);
    needle.arc({-15,1},{-28,-6+6*tight},{-34,7-6*tight},{-48,1},thread,1.06f,.97f);
    if(p>=0&&p<3.9f){
        float h=gesture(p,.13f,.46f,2.21f,3.35f);
        auto q=needle.at(lerp(24,-46,sew),sn(4*pi*sew)*(2-tight));
        glow(q.x,q.y,7.2f,gold,h*.7f);shine(q.x,q.y,3.64f,gold,h);
    }
    Hem stitch(false,false);
    for(float s=-2;s<stitch.turn;s+=6.f){
        stitch.thread(s,s+3.65f,2.4f,ink,.92f,.74f);
        stitch.thread(s-1.32f,s+2.33f,5.4f,thread,.93f,.69f);
    }
}
void foldedWing(float p){
    Hem paper(false,false);
    paper.thread(-5,paper.turn+37,2.1f,ink,2.21f,.87f);
    paper.thread(-5,paper.turn+26,4.3f,lit,.82f,.78f);
    float fly=gesture(p,.3f,1.94f,2.41f,4.51f);
    float u=fly*sn(8*p+.31f);
    Brush d(R+26+28*fly,-4-19*fly,1.24f,-.12f*fly+.06f*u);
    C edge=0xb97348;
    Point tail[]={{-3,0},{-15,-6},{-12,-1},{-14,2}};
    Point back[]={{1,-1},{1,-15-4*u},{7,-5},{8,-2}};
    Point body[]={{-9,-1},{-1,-4},{6,-7},{11,-5},{7,-5},{2,-.3f}};
    Point wing[]={{0,-.48f},{-12,-13-8*u},{-3,-10-6*u},{3,-3}};
    d.m.shape(tail,0xe7a069,1);d.m.shape(back,lit,1);
    d.m.shape(body,0xffedcf,1);d.m.shape(wing,0xfff9e4,1);
    d.pen(-9,-1,0,-.48f,edge,.84f);d.pen(0,-.48f,7,-5,edge,.82f);
    d.pen(0,-.48f,-12,-13-8*u,edge,.87f);d.pen(-12,-13-8*u,3,-3,lit,.84f);
    d.pen(6,-7,11,-5,edge,.85f);d.spot(6.1f,-5.4f,.65f,edge);
    Hem finish(true,true);
    for(int i=0;i<3;i++)finish.thread(i*4.f,finish.turn+41-8*i,1.7f+2.5f*i,i==1?lit:ink,1.41f,.7f);
    finish.light(finish.turn+30,5.5f,lit,.57f+fly*.43f);
}
void silkCorner(float p){
    // The two outer threads join on a tip just above the arc, inside the allowed gutter.
    Hem corner(true,false);
    float k=low(1,(H-R+9)/31);
    float down=gesture(p,.15f,1.48f,2.7f,4.26f);
    float slope=gesture(p,.34f,.92f,2.34f,3.52f)*sn(p*4.44f);
    Point tip={W+5.8f,-11.2f};
    auto fan=[&](int i,float depth){
        auto q=corner.at(lerp(-6,corner.turn+14,i*.2f),.86f);
        return Point{lerp(tip.x,q.x,depth),lerp(tip.y,q.y,depth)};
    };
    for(int i=0;i<6;i++){
        Point q=fan(i,1);
        line(tip.x,tip.y,q.x,q.y,ink,.68f,.82f);
        if(i>0)for(int j=1;j<=3;j++){
            auto prev=fan(i-1,j*.27f),next=fan(i,j*.27f);
            float x=(prev.x+next.x)*.5f+.86f,y=(prev.y+next.y)*.5f-1;
            line(prev.x,prev.y,x,y,ink,.6f,.8f);line(x,y,next.x,next.y,ink,.6f,.8f);
        }
    }
    float x=W+5+1.25f*slope,y=R+3+18*k*down;
    line(tip.x,tip.y,x,y,ink,.74f,.75f);
    Brush bug(x,y,k,.13f*slope);
    if(!visitor())shine(x,y,3.1f,lit,.91f);
    else{
        for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j++)
            bug.arc({0,j*.7f},{4.f*i,-1.2f+1.6f*j},{4.26f*i,-.72f+2.56f*j},{5.f*i,.6f+2.56f*j},0x9155ae,.93f);
        bug.egg(0,0,3.64f,3.9f,0xb489cd);bug.egg(0,0,3.12f,3.34f,0x4a315d);
        bug.spot(1,1,.85f,gold);bug.spot(-1,1,.85f,gold);
    }
    Hem other(false,true);
    other.thread(0,other.turn+24,1.6f,ink,.95f,.66f);
    for(int i=0;i<4;i++){
        auto q=other.at(other.turn+6+i*7,5.24f);
        blade(q.x,q.y,-.8f+.2f*i,5+i*.47f,i%2?lit:ink,.8f,1.46f);
    }
}
void winterBell(float p){
    Hem pine(false,true);
    pine.thread(-4,pine.turn+47,3.11f,0x795b40,1.14f,.82f);
    for(int i=0;i<11;i++){
        float s=lerp(-2,pine.turn+17,i*.1f);
        auto place=pine.at(s,3.27f);
        float theta=clip(s/pine.turn)*pi*.5f;
        for(int j=0;j<3;j++)
            blade(place.x,place.y,pi*.57f-theta+.68f*j,5.8f+1.68f*sn(i*2.f+j),
                  j==0?green:ink,.87f,.87f);
        if(i==2||i==6||i==7)dot(place.x,place.y,1.9f,lit,.98f);
    }
    float wave=gesture(p,.21f,.73f,.96f,3.71f)*sn((p-.28f)*7.6f);
    Brush bell(R+31,H+1,1,.36f*wave);
    Point metal[]={{-5,8},{-3,6},{-3,2},{-1,0},{1,0},{3,2},{3,6},{5,8},{5,9},{-5,9}};
    bell.m.shape(metal,0xf6b548,1);
    bell.pen(-1.6f,3,-1.6f,5,0xffefa0,1.3f);
    bell.pen(-5,9,5,9,0xb47026,1.12f);
    bell.spot(wave*.63f,10.52f,1.25f,0xb47026);
    bell.egg(-2.36f,.66f,3,1.31f,lit,1,.31f);
    bell.egg(2.36f,.66f,3,1.31f,lit,1,-.31f);
    for(int j=1;j<=2;j++){
        float w=5+3.4f*j;
        bell.arc({w,1},{w+2,3},{w+2,6},{w,8},gold,.95f,.87f*absf(wave));
    }
    Hem ice(true,false);
    ice.thread(0,ice.turn,2.4f,ink,.87f,.61f);
}
void icing(float p){
    Hem frosting(true,true);
    float puff=gesture(p,.24f,.89f,1.11f,2.86f);
    frosting.thread(-2,frosting.turn+54,2.4f,ink,2.42f,.8f);
    for(float s=1.3f;s<frosting.turn+53;s+=7.2f){
        float spl=.93f*gesture(p,.33f+s*.015f,.64f+s*.015f,.69f+s*.015f,1.04f+s*.015f);
        auto q=frosting.at(s,3.3f+spl);
        dot(q.x,q.y,3.89f,ink,.69f);dot(q.x,q.y-.5f,3.47f,0xffeadb,1);
        dot(q.x,q.y,1.13f,sn(s*2.f)>.22f?lit:ink,.88f);
    }
    Hem ribbon(false,false);
    ribbon.thread(-5,ribbon.turn+20,2.2f,ink,1.28f,.8f);
    Brush candle(R+17,-2);
    Point stick[]={{-3,0},{-3,-13},{3,-13},{3,0}};
    candle.m.shape(stick,lit,.99f);
    for(int i=0;i<3;i++)candle.pen(-3,-1-i*4.f,3,-4-i*4.f,0xfff7e4,1.41f);
    candle.pen(0,-13,0,-16,0x693535,1);
    auto fire=candle.at(2.36f*puff,-18);
    glow(fire.x,fire.y,12,gold,.42f-.22f*puff);
    Brush flame(fire.x,fire.y,1-.23f*puff,puff*.68f+.07f*sn(2.7f*T));
    flame.egg(0,0,2.64f,4.42f,0xef8a40);flame.egg(0,.95f,1.56f,3,gold);
}
void watchNight(float p){
    // A single row of lights. The last window lingers as its neighbours go dark.
    Hem edge(false,false);
    edge.thread(-3,edge.turn+68,1.7f,ink,1.45f,.74f);
    C timber=gradient(ink,0x391c2c,.71f);
    for(int i=0;i<3;i++){
        float delay=.14f+.81f*i;
        float on=gesture(p,delay,delay+.41f,3.76f+.35f*i,4.64f+.42f*i);
        float y=i==1?-1.52f:-.5f;
        Brush w(R+13+20.f*i,y,.98f);
        float lamp=(i==0?.69f:.21f)+on*(i==0?.31f:.79f);
        Point outer[]={{-10,0},{-10,-14},{10,-14},{10,0}};
        Point glass[]={{-8,-2},{-8,-12},{8,-12},{8,-2}};
        w.m.shape(outer,timber,1);w.m.shape(glass,gradient(0x493443,0xffc65e,lamp),1);
        for(int j=-1;j<=1;j++)w.pen(j*4.1f,-13,j*4.1f,-1,timber,1);
        w.pen(-8,-8,8,-8,timber,1.3f);
        Point roof[]={{-12,-15},{-7,-16},{-4,-18},{4,-18},{7,-16},{12,-15},{10,-13},{-10,-13}};
        w.m.shape(roof,timber,1);w.pen(-10,-13,10,-13,ink,1.34f);
        auto center=w.at(0,-6);
        glow(center.x,center.y,15,lit,.42f*lamp);
        for(int j=0;j<3;j++){
            float span=7-j*1.4f,dy=H+2+2.13f*j,mid=center.x+.88f*sn(T+i+j);
            line(mid-span,dy,mid+span,dy,lit,lamp*(.72f-j*.16f),1.1f);
        }
    }
    Hem red(true,true);
    red.thread(0,red.turn+17,2,ink,1.08f,.73f);
    red.thread(5,red.turn+7,4,lit,.84f,.72f);
}
void holidayEdge(){
    float p=phrase();
    switch(profile){
        case 29:turnPage(p);break;
        case 30:redKnot(p);break;
        case 31:lanternFish(p);break;
        case 32:paperLetter(p);break;
        case 33:dragonWake(p);break;
        case 34:weavingStar(p);break;
        // 35 is handled together with the moon's reflection in moonGarden.
        case 36:foldedWing(p);break;
        case 37:silkCorner(p);break;
        case 38:winterBell(p);break;
        case 39:icing(p);break;
        case 40:watchNight(p);break;
    }
}
