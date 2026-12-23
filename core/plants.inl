void petal(float x,float y,float size,float turn,float tilt,C c,float alpha){
    Local o(x,y,turn,size,tilt);
    const Point shape[]={{0,.84f},{-.36f,.53f},{-.58f,.12f},{-.57f,-.29f},{-.45f,-.57f},{-.23f,-.68f},{0,-.48f},
        {.2f,-.75f},{.45f,-.63f},{.56f,-.36f},{.6f,-.12f},{.48f,.28f},{.22f,.65f}};
    const Point glint[]={{0,.84f},{.12f,.09f},{.2f,-.75f},{.47f,-.53f},{.55f,-.12f},{.42f,.25f}};
    o.shape(shape,c,alpha);o.shape(glint,gradient(c,white,.51f),alpha*.8f);
    if(size>3)o.arm(0,.7f,-.12f,-.2f,gradient(c,0xa43150,.28f),alpha*.56f,.49f);
}

void leaf(float x,float y,float size,float turn,float tilt,C c,float alpha){
    Local o(x,y,turn,size,tilt);
    const Point maple[]={{0,.65f},{-.38f,.69f},{-.33f,.49f},{-1,.19f},{-.75f,.05f},{-.9f,-.34f},
        {-.58f,-.16f},{-.57f,-.46f},{-.24f,-.16f},{-.37f,-.78f},{-.17f,-.62f},{0,-1.14f},
        {.17f,-.62f},{.37f,-.78f},{.24f,-.16f},{.57f,-.46f},{.58f,-.16f},{.9f,-.34f},{.75f,.05f},
        {1,.19f},{.33f,.49f},{.38f,.69f}};
    const Point gingko[]={{0,.54f},{-.78f,-.08f},{-.95f,-.32f},{-.86f,-.59f},{-.56f,-.76f},{-.51f,-.67f},
        {-.41f,-.85f},{-.22f,-.89f},{0,-.5f},{.15f,-.9f},{.34f,-.88f},{.45f,-.79f},{.56f,-.83f},
        {.81f,-.62f},{.95f,-.36f},{.88f,-.14f}};
    if(kind==K::ginkgo)o.shape(gingko,c,alpha);
    else if(kind==K::leaf)blade(x,y+size*.3f,turn,1.45f*size,c,alpha,1.35f);
    else o.shape(maple,c,alpha);
    C vein=gradient(c,0x884023,.54f);
    o.arm(0,.44f,.05f,1.08f,vein,alpha,.56f);
    if(size>=4){
        o.arm(0,.52f,0,-.44f,vein,alpha*.6f,.52f);
        for(int direction=-1;direction<=1;direction+=2)
            o.arm(0,.45f,.68f*direction,kind==K::ginkgo?-.52f:0,gradient(c,white,.58f),alpha*.8f,.5f);
    }
}
void bloom(float x,float y,float size,C c,float a){
    for(int i=0;i<5;i++){
        float angle=i*1.25664f+x;
        petal(x+size*.62f*sn(angle),y-size*.62f*cs(angle),size,angle,1,c,a);
    }
    dot(x,y,size*.32f,gold,a);
}
void butterfly(float x,float y,float s,float a,bool dragonfly=false){
    float open=.22f+.78f*absf(sn(T*6+x*.006f));
    for(int sign=-1;sign<2;sign+=2){
        float dx=sign*s*open;
        if(dragonfly){
            line(x,y,x+1.45f*dx,y-s*.66f,lit,a,1.56f);
            line(x,y,x+dx,y+s*.41f,ink,a,1.16f);
            line(x,y,x+.32f*s,y+s*1.38f,ink,a,.87f);
        }else{
            oval(x+.49f*dx,y-.36f*s,absf(.49f*dx),.5f*s,ink,a);
            oval(x+.32f*dx,y+.24f*s,absf(.32f*dx),.31f*s,gradient(ink,lit,.23f),a);
            dot(x+.6f*dx,y-.52f*s,.13f*s,white,.78f*a);
            line(x,y-s*.18f,x+.28f*s*sign,y-s*.72f,0x653e54,a,.56f);
        }
    }
    oval(x,y,.59f,s*.47f,0x5e4c55,a);
}
void gardenEdge(){
    if(!corners||A<.01f)return;
    bool wheat=kind==K::grain||kind==K::wheat;
    bool branch=kind==K::petal||kind==K::butterfly||kind==K::shower;
    float adjust=clip(.58f+.42f*A,.42f,1.35f);
    for(int side=0;side<2;side++){
        float dir=side?-1.f:1.f;
        float origin=side?W-R:R, length=low(W*.32f,(side?.76f:1.f)*(branch?127.f:90.f)*adjust);
        if(branch){
            Point twig[22];
            for(int i=0;i<22;i++){
                float u=i/21.f;twig[i]={origin+dir*u*length,-.5f-13*sn(u*pi*.78f)-u*1.2f*sn(8*u+T*.33f)};
            }
            stroke(0x985f52,.75f,1.17f,twig,22);
            for(int i=1;i<=7;i++){
                Point p=twig[i*3]; float x=p.x+dir*8,y=p.y+(i%2?-7.f:5.f);
                line(p.x,p.y,x,y,0x985f52,.74f,.73f);
                if(i%2||kind!=K::butterfly)bloom(x,y,2.68f+1.51f*rand01(i+side*15),gradient(ink,white,rand01(i+2)*.44f),.94f);
                blade(p.x,p.y,dir*.98f,5.2f,green,.76f);
            }
            continue;
        }
        for(int i=0;i<(wheat?6:15);i++){
            float u=rand01(18*i+1+side*49),x=origin+dir*(1+u*length);
            float sway=.29f*sn(T*1.44f+u*2.7f+side)+.61f*near(x,38);
            float len=(5+13*rand01(4+i*6))*(1-u*.45f)*adjust;
            C c=gradient(ink,lit,rand01(i*32+74));
            if(wheat){
                Local o(x,0,sway*.65f+dir*.17f,1);
                float tip=-len-6;
                o.arm(0,0,0,tip,c,.92f);
                for(int n=0;n<8;n++){
                    int d=n%2?-1:1;
                    Point at=o.pt(0,tip+n*1.52f);
                    blade(at.x,at.y,.7f*d+sway,4.7f,c,.94f);
                    line(at.x+2*d,at.y-2.88f,at.x+3*d,at.y-6.5f,c,.62f,.37f);
                }
            }else{
                float angle=dir*.82f*sn(i*47.f)+sway;
                blade(x,0,angle,len,c,.77f);
                if(kind==K::dew||kind==K::mist){
                    dot(x+sn(angle)*len,-cs(angle)*len,1.66f,ink,.74f);
                    dot(x+sn(angle)*len-.44f,-cs(angle)*len-.59f,.61f,white,.87f);
                }else if(kind==K::sprout||kind==K::vine){
                    blade(x+2,0,-dir*.82f+sway*.61f,.68f*len,green,.78f);
                }
            }
        }
    }
}
void airborne(bool petals,bool leaves){
    int n=(int)clip((W/37+2)*D*(kind==K::leaf?.49f:1),0,65);
    for(int i=0;i<n;i++){
        int seed=65+i*43;
        float z=rand01(seed),l=fmod1(T*(.058f+z*.095f)+rand01(seed+2));
        float base=fmod1(.63f*i+.11f*rand01(seed+4)), angle=i+T*(1.2f+z);
        float x=12+(W-24)*base+sn(angle*.57f)*17+(l-.5f)*39;
        float y=-95+l*92+sn(angle*1.3f)*3;
        if(l>.93f)y=-2;
        float kick=near(x,55)*ease((y+52)/48);
        y-=kick*21;x+=kick*14*sn(i*12.5f);
        float a=ease(l*4)*mask(x)*ease((1-l)*21)*(.58f+z*.38f);
        if(a<.02f)continue;
        float r=2.45f+z*3.8f,turn=angle+.83f*sn(angle*.61f)+kick,tilt=.31f+.69f*absf(sn(angle*.65f));
        C c=gradient(ink,lit,rand01(seed+19)*.86f);
        if(petals)petal(x,y,r,turn,tilt,c,a);
        else if(leaves)leaf(x,y,r,turn,tilt,c,a);
    }
}
void garden(){
    bool leaves=kind==K::maple||kind==K::leaf||kind==K::ginkgo||kind==K::frostmaple;
    if(kind==K::frostmaple)rime(1,false);
    if(leaves||kind==K::petal){
        if(leaves){
            if(corners)for(int side=0;side<2;side++)for(int i=0;i<6;i++){
                float t=rand01(i*11+side*21+2), dx=R+low(W*.27f,109.f)*t;
                float x=side?W-dx:dx,u=near(x,30);
                leaf(x+u*7,-3-u*9,3+rand01(i+2)*3.4f,1.8f*i+u*.71f,.81f,gradient(ink,lit,t),.76f);
            }
        }else gardenEdge();
        airborne(!leaves,leaves);return;
    }
    if(kind==K::sun){
        float x=W-R-42,y=-28;
        glow(x,y,40,ink,.2f);dot(x,y,9,lit,.95f);
        for(int i=0;i<12;i++){
            float p=T*.13f+i*pi/6;
            line(x+cs(p)*12,y+sn(p)*12,x+cs(p)*16,y+sn(p)*16,ink,.66f,.84f);
        }
    }else gardenEdge();
    if(profile==11&&corners){
        float x=W-R-48;
        glow(x,-53,27,lit,.33f);dot(x,-53,6.7f,0xffdc83,.97f);
    }
    if(kind==K::butterfly&&particles)
        for(int i=0;i<3;i++)butterfly(W*(.21f+.3f*i)+18*sn(i*7+T),-32-19*cs(i*3+T*.91f),5+i*1.6f,.91f);
    int n=(int)clip((W/29+1)*D,0,86);
    for(int i=0;i<n;i++){
        float seed=rand01(i*41+2),z=rand01(i*19+1),l=fmod1(T*.063f+z);
        float x=12+(W-24)*seed+15*sn(T*.82f+i*.87f),y=-6-83*l;
        float fade=mask(x)*ease(l*8)*ease((1-l)*4);
        float s=.46f+1.25f*z,pulse=.5f+.5f*sn(T*1.83f+i*4.1f);
        if(kind==K::firefly||kind==K::spark){
            y=-38+22*cs(.86f*T+i*8)-15*sn(.45f*T+seed*17);
            float attraction=.36f*near(x,146);
            x+=(Mx-x)*attraction;y+=(My-y)*attraction;
            y=low(-2,y);
            C c=gradient(ink,lit,.23f+.77f*pulse);
            glow(x,y,7+10*pulse,c,mask(x)*(.17f+.29f*pulse));
            dot(x,y,s+.29f,ink,mask(x)*(.29f+.68f*pulse));
            dot(x-.3f,y-.3f,s*.64f,0xfff3a3,pulse);
            if(i%7==0)shine(x,y,3.8f,lit,pulse*mask(x));
        }else if(kind==K::seed){
            line(x,y,x+3,y+5,ink,fade*.65f,.71f);
            for(int k=-2;k<=2;k++)line(x,y,x+k*1.64f,y-3+absf((float)k),lit,fade*.8f,.69f);
            dot(x+3,y+5,.9f,ink,fade);
        }else if(kind==K::grain||kind==K::wheat)
            blade(x,y,T+i,4+s,lit,fade*.85f);
        else if(kind==K::sun&&i%4==0)shine(x,y,2.5f+pulse,ink,fade*.92f);
        else dot(x,y,s,ink,fade*(.42f+.34f*pulse));
    }
}

void water(){
    if(kind==K::dew||kind==K::mist)gardenEdge();
    if(kind==K::tide)rime(.84f,false);
    else if(kind!=K::dew) {if(kind==K::shower)gardenEdge();}
    if(kind!=K::dew)mantle(false);
    if(kind==K::pond){
        if(corners)for(int i=0;i<6;i++){
            float x=i%2?W-R-8-i*7:R+5+i*8;
            oval(x,-3.4f,12,3,gradient(green,lit,i*.2f),.92f);
            if(i==3)bloom(x,-9,4.4f,0xe37997,.97f);
        }
        if(particles)butterfly(W*(.48f+.22f*sn(T*.47f)),-22+14*sn(1.9f*T),7.6f,.94f,true);
    }
    if(kind==K::willow&&corners){
        for(int i=0;i<6;i++){
            float origin=R+i*13.f;Point branch[16];
            for(int j=0;j<16;j++){
                float t=j/15.f,x=origin+t*(12*sn(T+i*.43f)+13);
                float y=-1-t*(38+12*sn(i*3.f));branch[j]={x,y};
                if(j%3==1)blade(x,y,2.48f+sn(i+T)*.16f,8,ink,.74f,.55f);
            }
            stroke(ink,.47f,.79f,branch,16);
        }
    }
    bool rain=kind==K::rain||kind==K::shower||kind==K::willow;
    int n=(int)clip(W/(rain?18.f:29.f)*D,0,105);
    for(int i=0;i<n;i++){
        float z=rand01(49*i+4),phase=rand01(55*i+6);
        float life=fmod1(phase+T*(rain?.44f+.4f*z:.064f+.09f*z));
        float x=13+rand01(i*31+12)*(W-26);
        float a=mask(x);
        if(rain){
            a*=ease(life*4);
            float y=-90+life*101;
            if(kind==K::shower&&i%5==2)
                petal(x+sn(i+T)*11,low(y,-3),4.48f,T+i,.94f,ink,a*.81f);
            else if(y<-5)line(x+8*life,y-7,x+8*life+1,y,kind==K::rain?ink:lit,a*(.3f+.45f*z),.55f+.43f*z);
            else oval(x+8,-3.3f,2+(y+5)*.59f,1.33f,lit,a*clip((11-y)/16),.72f);
        }else{
            x+=(2+7*z)*sn(6.28f*life+i)+life*2;
            float y=-5-91*life;
            float r=.52f+z*z*1.14f;a*=ease(life*7)*ease((1-life)*3.8f)*(.38f+rand01(i+34)*.45f);
            if(kind==K::mist&&i%3==1)glow(x,-10-6*sn(i+T),40,ink,.22f);
            if(kind==K::tide&&i%5==1){
                float size=1.75f+z*2.07f;
                dot(x,y,size,lit,a*.22f);
                oval(x,y,size,size,ink,a*.89f,.64f);
                dot(x-size*.32f,y-size*.34f,size*.28f,white,a*.97f);
                dot(x+size*.45f,y+size*.35f,size*.19f,lit,a*.86f);
            }else if(i%6==0&&kind!=K::tide){
                dot(x,y,r*1.9f,ink,a*.34f);oval(x,y,r*1.9f,r*1.9f,ink,a,.56f);dot(x-.45f,y-.45f,r*.5f,white,a);
            }else dot(x,y,r,ink,a*(.85f+.15f*sn(i+2*T)));
        }
    }
    if(interactive&&particles)for(const auto& p:wakes){
        float l=T-p.start;if(p.force<=0||l<0||l>.96f)continue;
        for(int i=0;i<4;i++)dot(p.x+(i-1.5f)*l*21,-4-l*(15+6*i)+l*l*3,i==1?1.37f:.81f,ink,ease((1-l)*1.6f)*.73f);
    }
}
