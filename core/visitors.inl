// Long-tailed tit. Toes stay planted while the knees fold and the feathers lift.
void tit(float x,float y,float k,float shake,float breathe,float turn,bool flip=false) {
    const C inkline=0x474553,down=0xfffdf7,shade=0xd9dce5;
    float p=phrase(),fluff=gesture(p,.53f,1.16f,2.45f,3.74f);
    float bow=gesture(p,.21f,.62f,.69f,.99f);
    Brush feet(x,y,k,0,flip);
    for(int j=-1;j<=1;j+=2){
        float u=j*4.f;
        feet.pen(u-1,-7,u,-1.1f,inkline,1.21f);
        feet.pen(u,-1.1f,u+3,.2f,inkline,1.03f);
        feet.pen(u,-1.1f,u-1.65f,-.1f,inkline,.93f);
    }
    Point o=feet.at(shake*.86f,-5+bow*2.1f-fluff*1.9f-breathe*.58f);
    Brush b(o.x,o.y,k*(1+.1f*fluff),(.05f*turn+shake*.085f)*(flip?-1:1),flip);
    Point root=b.at(-10,-4);
    Brush tail(root.x,root.y,k,(flip?-1:1)*(.19f*bow+.1f*sn(moment()*4)*fluff+.056f*breathe),flip);
    tail.wash({{5,-4},{-3,-2},{-15,3},{-24,6},{-20,8},{-3,4},{6,2}},inkline);
    tail.arc({-21,6},{-17,6},{-6,2},{2,-1},0xecf3f8,1.04f);
    b.wash({{-16,-5},{-15,-12},{-4,-24},{4,-24},{16,-26},{21,-8},{9,0},{3,4},{-11,1},{-16,-5}},down,1,inkline,1.05f);
    b.wash({{-15,-5},{-7,4},{8,4},{12,-4},{3,0},{0,-4},{-2,-10}},shade,.85f);
    b.wash({{-16,-6},{-12,-14},{-5,-20},{1,-18},{2,-12},{-1,-6},{-15,-4}},0x514f59);
    b.wash({{-14,-7},{-13,-12},{-6,-18},{0,-17},{0,-12},{-4,-9},{-14,-7}},0x988784);
    b.arc({-15,-6},{-11,-7},{-6,-8},{-1,-13},down,1.06f,.94f);
    b.arc({-13,-5},{-10,-6},{-7,-6},{-5,-8},0xc3c8d1,.8f);
    for(int j=0;j<4;j++)b.pen(1+j*2.f,0,2+j*2.f,1.45f-absf(j-1.5f),0xb3b8c4,.67f);
    auto h=b.at(5,-17+bow*1.38f-fluff*.5f);
    Brush f(h.x,h.y,k*(1+.054f*fluff),(.21f*turn+shake*.16f)*(flip?-1:1),flip);
    f.wash({{-9,-1},{-9,-13},{7,-16},{10,-4},{13,7},{2,9},{-5,6}},down);
    f.arc({-9,-3},{-6,-15},{8,-13},{10,-3},inkline,.92f);
    f.arc({-8,-2},{-8,1},{-6,3},{-5,3},0xabb0bf,.86f);
    f.egg(6,2,3,1.7f,0xf6c1b5,.55f);
    f.eye(4,-3.2f,1.52f,high(blink(2),gesture(p,.8f,.99f,2.02f,2.17f)));
    f.wash({{8,-2},{10,-4},{13,-2},{14,-.5f},{12,0},{11,0},{8,-2}},0x252633);
    f.pen(9,-1.8f,11,-1.8f,0xeac681,.64f);
    f.pen(-3,-10,-1,-12,0x888693,.78f);
    f.pen(-.5f,-10.7f,1.4f,-11.5f,0xa8a7ad,.72f);
}

// Shell and belly move at different rates. The stalks bend before the water is released.
void snail(float x,float y,float k,float bend,float lean){
    Brush b(x,y,k);
    C edgeInk=0x405b54;
    b.wash({{-16,-1},{-18,-5},{-15,-7-bend},{-16,-12+bend},{-13,-16+bend},{-8,-14+bend},{-9,-8+bend},
            {-6,-3},{11,-5},{18,-1},{6,1},{-9,1},{-16,-1}},0xf4c08a,1,edgeInk,.98f);
    b.pen(-12,-1,10,-1,0xffedd1,1.3f);
    for(int j=0;j<2;j++){
        float x0=-15+j*4.f,u=x0-3+6*j-lean,v=-20+bend+2*j;
        b.arc({x0,-11+bend},{x0,-15+bend},{u,-17+bend},{u,v},0x70564c,1.28f);
        b.eye(u,v,1.37f,blink(.4f));
    }
    b.arc({-15,-10+bend},{-14,-8+bend},{-13,-8+bend},{-12,-10+bend},0x925640,.83f);
    auto center=b.at(4-lean*.62f,-12+.34f*bend);
    Brush s(center.x,center.y,k,-.12f*lean);
    s.spot(0,0,11.4f,edgeInk);s.spot(0,0,10.35f,0x78a59b);
    s.egg(-2,-3,7.5f,6,0xb7d6b6,.83f);
    s.egg(1,1,7.5f,7,0x397979,.84f);
    Point swirl[42];
    for(int i=0;i<42;i++){
        float t=i/41.f,ph=1.54f+12.9f*t,r=9.4f*(1-t)+.21f;
        swirl[i]=s.at(r*cs(ph),r*sn(ph));
    }
    stroke(0xf6dd9c,.97f,1.32f*k,swirl,42);
    s.arc({-7,-6},{-4,-9},{-1,-9},{2,-9},0xffffe8,1.04f);
}

// Sleeping charcoal cat on a low beam. The tip of the tail follows the wrist with delay.
void kitten(float x,float y,float k,float ear,float paw,float follow){
    const C edgeInk=0x252635,fur=0x444456,mid=0x515262,light=0x74778b;
    float breath=sn(.052f+T*1.95f)*.56f,back=-18.6f-breath;
    Brush b(x,y,k);
    b.egg(1,-.8f,27,2.1f,0x161724,.29f);
    b.wash({{-12,-8},{-8,back-4},{11,back-6},{19,-16},{25,-13},{25,-5},{17,-1},
            {7,1},{-6,0},{-12,-8}},fur,1,edgeInk,1.2f);
    b.arc({-9,-13},{-2,back-4},{12,back-3},{18,-16},0x9e96aa,.98f,.94f);
    for(int j=0;j<3;j++)b.arc({j*4.f,back-2},{2+j*4.f,back},{2+j*4.f,back+1},{3+j*4.f,back+3},edgeInk,1.62f,.71f);
    // The tail rolls around the outside of the top corner when space permits.
    Point tail[19],rim[19];
    for(int i=0;i<19;i++){
        float t=i/18.f,d=sn(T*1.05f-2.5f*t)*.8f;
        float u=18+13*sn(t*2.03f)-t*t*(4-d+11*follow);
        float v=-13+21*ease(t)+7*t-(11*follow*t*t);
        if(W<365||!outside())v=low(-1.9f,v*.45f-5);
        tail[i]=b.at(u,v);rim[i]=b.at(u+2,v-1.36f);
    }
    stroke(edgeInk,1,6.7f*k,tail,19);stroke(fur,1,4.52f*k,tail,19);stroke(light,.86f,.72f*k,rim,19);
    b.egg(8,-6,8,5,mid);b.egg(4,-2.5f,7.9f,2.53f,edgeInk);
    b.egg(-13,-3,10,3.3f,edgeInk);
    float reach=-22-8*paw,up=-2-6*paw;
    b.arc({-8,-5},{-13,-3},{-17,-2},{reach,up},edgeInk,6.1f);
    b.arc({-8,-5},{-13,-3},{-17,-2},{reach,up},mid,4.4f);
    b.egg(reach,up,3.65f,2.42f,0xf0ded2);
    auto p=b.at(-14-1.7f*paw,-11+.24f*breath-3*paw);
    Brush h(p.x,p.y,k,-.19f+.18f*paw);
    for(int j=-1;j<=1;j+=2){
        float u=j*8.f,v=j<0?ear:0;
        h.wash({{u-4,-3},{u-3,-6},{u+j*1.8f-3*v,-11+4*v},{u+j*2-3*v,-12+4*v},
                {u+j*3.f,-10},{u+4,-4},{u+4,0}},fur,1,edgeInk,1);
        h.pen(u+j-1.4f*v,-8+2*v,u,-5,0xe6a7a7,1.8f);
    }
    h.wash({{-11,-1},{-9,-9},{7,-11},{10,-2},{14,8},{-8,13},{-11,-1}},mid);
    h.arc({-11,-1},{-11,10},{8,11},{10,1},edgeInk,1.05f);
    h.egg(-2,4,4.2f,2.3f,0x898391,.66f);
    for(int j=-1;j<=1;j+=2){
        float u=-1+4.9f*j;
        h.arc({u-2,.4f},{u-1,1.9f},{u+1,1.7f},{u+2,.2f},edgeInk,1.18f);
        if(paw>.08f)h.egg(u,.6f,1.62f,paw,0xffd277,paw);
        for(int i=0;i<2;i++)h.pen(u+j,3+i*1.3f,u+7*j,2.8f+i*2,0xddd8df,.66f,.81f);
    }
    h.egg(-1.6f,3.1f,1.33f,.84f,0xf2b7a3);
    h.pen(-2,4,-2.5f,5,edgeInk,.7f);
}

// Jade rabbit bends from its haunches; the ears and near paw settle after the nose.
void hare(float x,float y,float k,float lean,float reach,float sway,bool flip=false){
    const C edgeInk=0x845e59,shadow=0xe6cacc,cream=0xfff9ed;
    Brush b(x,y,k,0,flip);
    b.spot(17,-8,4.55f,edgeInk);b.spot(17,-8,3.81f,cream);
    b.wash({{-10,-2},{-8,-15},{-2,-21},{7,-19},{18,-17},{21,0},{10,0},{6,1},{-7,1},{-10,-2}},cream,1,edgeInk,1);
    b.egg(4,-4,9,4,shadow,.84f);b.egg(8,-8,6.7f,6.5f,0xfff0dc);
    b.arc({9,-12},{4,-14},{0,-8},{4,-5},0xb68c82,.8f);
    b.egg(5,-2,5,1.9f,cream);
    auto q=b.at(-8-4*lean,-15+5*lean+.51f*sn(1.89f*T));
    Brush head(q.x,q.y,k,-(flip?-1.f:1.f)*.34f*lean,flip);
    for(int j=1;j>=0;j--){
        auto p=head.at(1+j*4.f,-5);
        float a=.17f+j*.56f+.24f*sway+j*.16f*lean;
        Brush e(p.x,p.y,k,flip?-a:a,flip);
        e.wash({{-2,0},{-5,-8},{-5,-19},{0,-18},{5,-17},{3,-6},{2,0}},j?0xf7e7d7:cream,1,edgeInk,.89f);
        e.egg(-.45f,-9,1.54f,6.8f,0xf3adab,.9f);
    }
    head.wash({{-9,0},{-8,-9},{1,-11},{8,-5},{13,8},{-7,11},{-9,1}},cream);
    head.arc({-9,0},{-9,-5},{-5,-9},{-1,-8},edgeInk,1);
    head.arc({-9,0},{-10,6},{-2,8},{3,7},edgeInk,.88f);
    head.eye(-4,-1,1.49f,blink(3.3f));head.egg(-8.9f,1.9f,1.21f,.94f,0xbb746d);
    head.egg(-1.3f,2.1f,2.55f,1.52f,0xf0b0a4,.69f);
    head.pen(-8,3,-13,2,edgeInk,.52f,.83f);head.pen(-7,3.5f,-12,4.5f,edgeInk,.5f,.77f);
    float u=-10-11*reach,v=-2+3*reach;
    b.arc({-4,-6},{-6,-2},{u+1,v-1},{u,v},edgeInk,5.5f);
    b.arc({-4,-6},{-6,-2},{u+1,v-1},{u,v},cream,3.88f);
}
