// One drifting flake. Alternating arms carry forked tips, so the silhouette survives at 125%.
void crystal(float x,float y,float r,float angle,float a,C c){
    if(r<1.6f){dot(x,y,r*.72f,c,a);return;}
    float weight=clip(.44f+.085f*r,.6f,1.12f);
    if(r>3.4f)glow(x,y,r*1.6f,c,a*.16f);
    for(int i=0;i<6;i++){
        float phi=angle+pi*i/3,dx=cs(phi)*r,dy=sn(phi)*r;
        line(x,y,x+dx,y+dy,c,a,weight);
        if(r>3.2f){
            Point branch[]={{x+dx*.8f+dy*.24f,y+dy*.8f-dx*.24f},
                            {x+dx*.55f,y+dy*.55f},
                            {x+dx*.8f-dy*.24f,y+dy*.8f+dx*.24f}};
            stroke(gradient(c,lit,.32f),a,weight*.82f,branch,3);
        }
    }
    dot(x,y,r*.15f,white,a);
}

void rime(float opacity,bool spikes){
    if(!corners||H<44)return;
    for(int side=0;side<2;side++){
        float sign=side?1.f:-1.f,base=side?0.f:W,by=side?H:0;
        float length=low((side?66.f:128.f),.32f*W);
        for(int i=0;i<78;i++){
            int id=17*i+side*983;
            float t=rand01(id+60),v=rand01(id+52);
            float lx=R+length*t*t;
            float d=1+(1-t)*v*v*(side?9:10);
            if(i<17){
                float z=i*pi/32.f;
                lx=R-(R-1)*cs(z); d=R-(R-1)*sn(z)+v*6;
            }
            float x=base+lx*sign,y=by-sign*d;
            float a=(.1f+.27f*v)*opacity;
            if(i<37&&lx>R*.75f){
                float span=high(0,d-(lx<R?edge(x):.5f));
                if(spikes&&side==0&&i%3==0){
                    float height=low(11.f,span*1.14f);
                    Point ice[]={{x-2,-.5f},{x+1.2f,height},{x+2.9f,0}};
                    fill(lit,.28f*opacity,ice,3);
                    line(x-1.4f,0,x+1.2f,height,ink,.49f*opacity,.6f);
                }
                line(x+3*t,y+sign*span,x,y,ink,a,.58f);
                line(x+1.2f*t,y+.4f*sign*span,x+3,y+.15f*sign*span,ink,a*.8f,.5f);
            }
            dot(x,y,.36f+.48f*v,ink,a*(.84f+.16f*sn(2*T+i)));
        }
        for(int i=0;i<6;i++){
            float ang=(.15f+i*.19f)*pi*.42f;
            float x=base+sign*(R-(R-3)*cs(ang));
            float y=by-sign*(R-(R-3)*sn(ang));
            crystal(x,y,2.3f+rand01(i+3)*2.2f,ang,.32f*opacity,ink);
        }
    }
}

void mantle(bool ice){
    if(A<=.001f)return;
    int steps=(int)clip(W/2.1f,40,790);
    Point hull[794],bevel[791];
    float start=gap();
    float layer=kind==K::flurry||kind==K::firstfrost?.57f:kind==K::blizzard?1.3f:1;
    for(int i=0;i<=steps;i++){
        float x=start+(W-2*start)*i/steps;
        float bank=ice ?
            3.45f+.88f*sn(.056f*x)+.74f*sn(.14f*x+2)+.42f*sn(.297f*x+T*.35f)+.27f*sn(.52f*x)+.21f*sn(.79f*x)
            : 3.85f+.58f*sn(.042f*x+1.76f*T)+.44f*sn(.121f*x-2.35f*T)+.42f*sn(.279f*x+3.24f*T)
             +.37f*sn(.411f*x-2.97f*T)+.22f*sn(.627f*x+3.88f*T)+.14f*sn(.946f*x-3.16f*T);
        if(ice){
            float grow=.55f+.45f*ease(T/6);
            bank*=grow*(1-.91f*high(near(x,27),disturb(x,false)));
        }else bank+=clip(disturb(x,true)*3.8f,-2.55f,6);
        float z=low(14.f,high(.36f,bank)*A*layer)*mask(x);
        hull[i]={x,edge(x)-z+.12f};
        bevel[i]={x,edge(x)-z*(ice?.57f:.53f)+.06f};
    }
    hull[steps+1]={W-R,.2f};hull[steps+2]={R,.2f};
    fill(ink,ice?.31f:.39f,hull,steps+3);
    stroke(ink,ice?.57f:.52f,.74f,hull,steps+1);
    if(ice){
        stroke(gradient(lit,white,.73f),.94f,1.3f,bevel,steps+1);
        for(int i=0;i<steps;i+=6){
            if(rand01(i)<.45f)continue;
            dot(hull[i].x,hull[i].y+.6f,.67f,white,.84f);
        }
    }
    else stroke(ink,.28f,.55f,bevel,steps+1);
}

void snow(){
    bool storm=kind==K::blizzard;
    rime(storm?1.22f:.95f,kind==K::icicle);
    mantle(true);
    int count=(int)clip((W/20+4)*D*(storm?1.65f:kind==K::flurry?.63f:profile==20?1.34f:1.f),0,127);
    for(int i=0;i<count;i++){
        int id=i*19+74;
        float size=rand01(id),base=rand01(id+2);
        float rate=(.071f+rand01(id+9)*.106f+size*.035f)*(storm?1.85f:1);
        float life=fmod1(base+T*rate);
        float x0=fmod1(.32f+i*.618034f+.075f*rand01(id+1));
        float drift=(sn(i+T*.87f)*7+sn(.32f*T+i*2.3f)*4+(storm?92:16)*(life-.5f));
        float x=gap()+5+x0*(W-2*gap()-10)+drift;
        float fade=ease(life*4.6f)*mask(x)*ease((1-life)*12);
        float y=-103+101*life;
        float nearX=near(x,47)*ease((y+68)/64);
        x+=nearX*9*(x>Mx?1:-1); y-=nearX*12;
        if(fade<.03f||x<0||x>W)continue;
        float r=.62f+size*size*1.05f;
        if(i%4==1&&kind!=K::firstfrost)r+=2.85f+size*2.48f;
        C c=gradient(ink,kind==K::lanternsnow?0xC2DBFF:lit,.15f+rand01(id+8)*.42f);
        if(kind==K::lanternsnow&&i%6==4)c=lit;
        crystal(x,y,r,i+T*(.21f+rand01(id+5)*.74f),fade*(.43f+size*.47f),c);
    }
    if(!interactive||!particles)return;
    for(const auto &p:wakes){
        float life=(T-p.start)*1.63f;if(p.force<=0||life<0||life>1)continue;
        for(int i=0;i<4;i++){
            float x=p.x+(i-1.5f)*life*18,y=-4-(i+3)*11*life*(1-life);
            dot(x,y,.65f+.18f*i,ink,(1-life)*.78f);
        }
    }
}
