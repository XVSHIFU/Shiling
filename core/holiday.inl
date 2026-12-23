void lantern(float x,float y,float r,float a,bool round){
    float pulse=.94f+.06f*sn(x+T);
    C c=round?ink:lit;
    glow(x,y,r*2.51f,0xffae50,.43f*pulse*a);
    if(round){
        line(x,y-r*.83f,x,y-r*1.7f,c,a,.9f);
        oval(x,y,r,.89f*r,c,a);
        oval(x,y,r*.58f,.89f*r,lit,.57f*a,.76f);
        line(x,y+r*.89f,x,y+r*1.61f,lit,a,1.81f);
    }else{
        Point body[]={{x-r*.54f,y-r*.9f},{x+r*.54f,y-r*.9f},{x+r*.79f,y-r*.56f},{x+r*.44f,y+r*.7f},
            {x-r*.44f,y+r*.7f},{x-r*.79f,y-r*.56f}};
        fill(c,.93f*a,body,6);stroke(gradient(c,0x983a13,.47f),a,.57f,body,6);
    }
    oval(x,y+r*.12f,.36f*r,.61f*r,0xffefb5,.69f*a*pulse);
    for(int i=-1;i<=1;i+=2)line(x-r*.38f,y+i*r*.78f,x+r*.38f,y+i*r*.78f,0xb5552c,a,1.37f);
}
void festivalDetail(){
    if(!corners||W<180)return;
    if(kind==K::lanternsnow){
        lantern(W-R-27+1.91f*sn(T*.73f),-18,8.5f,1,false);
        line(W-R-27,-10,W-R-27,0,0xa25420,.97f,1);
    }else if(kind==K::xmas){
        for(int d=-1;d<=1;d+=2)for(int i=0;i<6;i++){
            float x=(d>0?R:W-R)+d*(9.f*i+9),y=-5-7*i*.14f;
            for(int j=-2;j<=2;j++)blade(x,y,.57f*j,8.2f,ink,.93f,.68f);
            C c=i%2?gold:lit;glow(x,y-2,6,c,.7f);dot(x,y-2,2.3f,c,.91f+.09f*sn(T*2+i));
        }
        float x=W-R-74;
        Point box[]={{x-6,-4},{x-6,-14},{x+6,-14},{x+6,-4}};
        fill(lit,1,box,4);line(x-7,-13,x+7,-13,gold,1,2);
        line(x,-16,x,-4,gold,1,1.53f);
        for(int i=-1;i<=1;i+=2)oval(x+i*2.3f,-16,2.71f,1.6f,gold,1,.97f);
    }else if(kind==K::boat){
        float x=W*.5f+sn(.35f*T)*W*.28f, y=-5+sn(T*3.7f)*.9f;
        Local boat(x,y,.07f*sn(T*3.7f),1.f,cs(T*.35f)>0?1.f:-1.f);
        const Point hull[]={{-29,-10},{-15,-6},{18,-6},{22,-12},{19,-15},{27,-14},{30,-11},
            {25,-10},{22,-3},{17,0},{-16,0},{-23,-3}};
        boat.shape(hull,ink,.96f); boat.arm(-21,-4,21,-4,lit,.95f,2);
        boat.arm(19,-18,24,-14,lit,1,1.82f);boat.arm(25,-13,26,-13,0x17272b,1,1.1f);
        for(int i=-1;i<=1;i++){
            Point p=boat.pt(i*10.f,-9);dot(p.x,p.y,2.91f,0xdf8e37,.98f);
            boat.arm(i*10.f,-8,i*10.f+7*sn(3.7f*T),1,0xb77535,.98f,1.21f);
        }
    }
}
void celebration(){
    if(kind==K::moon&&corners){
        float x=W-R-57,y=-32;
        glow(x,y,46,ink,.39f);dot(x,y,16,0xffce79,.91f);dot(x-2,y-1,13.9f,0xffe5a3,.84f);
        if(!(mode&NoVisitors)){
            oval(x+19,-5,7.2f,5.6f,lit,.94f);dot(x+15,-10,5.15f,lit,1);
            oval(x+15,-15,1.55f,5.6f,lit,.91f);oval(x+19,-15,1.92f,5.6f,lit,.93f);
            dot(x+13,-11,.8f,0x60385b,1);dot(x+26,-7,2.72f,lit,.91f);
        }
    }
    if(kind==K::festival&&corners)for(int i=0;i<((profile==40&&outside())?1:2);i++){
        float x=i?R+24:W-R-24;
        lantern(x+1.6f*sn(T+i*3),-22,10.6f,1,true);
        lantern(x+(i?20:-20)+2.1f*sn(T+.8f),-14,6.7f,.94f,true);
    }
    if(kind==K::ghost&&corners){
        float x=R+16;
        for(int j=-1;j<=1;j++)oval(x+j*5,-6,5.92f,6.14f,lit,.98f);
        line(x,-12,x+2,-16,green,1,1.5f);
        for(int i=-1;i<=1;i++)dot(x+i*3,-8,1.36f,0x602b47,.95f);
        line(x-2,-4,x+2,-4,0x763831,.94f,1.27f);
    }
    int n=(int)clip((W/28+1)*D,0,82);
    if(kind==K::fireworks||profile==40){
        for(int i=0;i<(int)clip(W*D/215,0,8);i++){
            float l=fmod1(T*.31f+.29f*i),y=-36-rand01(i+86)*33;
            float x=R+23+(W-2*R-46)*rand01(i+33);
            C c=i%2?ink:lit;
            if(l<.25f){dot(x,y*l*4,1.66f,c,.93f);line(x,y*l*4,x,y*l*4+9,c,.6f);continue;}
            float age=(l-.25f)/.75f,alpha=ease((1-age)*1.3f);
            glow(x,y,24,c,alpha*.22f);
            for(int k=0;k<20;k++){
                float a=k*pi/10+i*.73f,r=(1-(1-age)*(1-age))*(20+rand01(i+k+5)*26)*(.71f+.29f*A);
                float dx=cs(a),dy=sn(a),py=y+dy*r+age*age*9;
                if(py<-2)line(x+dx*r,py,x+dx*r*.81f,py-dy*r*.19f,k%3?c:ink,alpha,.97f);
            }
        }
    }
    if(kind==K::galaxy&&corners){
        Point bridge[81];
        for(int i=0;i<=80;i++){
            float f=i/80.f;bridge[i]={R+f*(W-2*R),-27*sn(pi*f)};
            if(i%4==0)shine(bridge[i].x,bridge[i].y,2.45f,lit,.74f+.18f*sn(T+i));
        }
        stroke(ink,.48f,.88f,bridge,81);
    }
    for(int i=0;i<n;i++){
        float z=rand01(17*i+21),l=fmod1(T*(.064f+z*.11f)+rand01(i*18+2));
        float x=11+rand01(i*31+22)*(W-22)+sn(i+1.17f*T)*9;
        float a=ease(l*7)*ease((1-l)*5)*mask(x),y=-5-91*l;
        if(a<.03f)continue;
        C c=i%3==1?ink:lit;
        if(kind==K::lanterns&&i%3==0)lantern(x,y,4+6*z,a,false);
        else if(kind==K::ghost&&i%5==1){
            Local o(x,y,.09f*sn(T*2.6f+i),.77f+.59f*z);
            const Point ghost[]={{-6,5},{-6,-2},{-5,-5},{-3,-7},{0,-8},{3,-7},{5,-5},{6,-2},
              {6,5},{4,3},{2,6},{0,4},{-2,6},{-4,3}};
            o.shape(ghost,ink,a*.83f);for(int j=-1;j<=1;j+=2)dot(x+2*j,y-2,1.21f,white,a);
        }else if(kind==K::heart&&i%3!=1){
            float r=1.66f+3.27f*z;
            dot(x-r*.54f,y,r*.62f,c,a);dot(x+r*.54f,y,r*.62f,c,a);
            Point p[]={{x-r*1.1f,y+r*.21f},{x,y+r*1.47f},{x+r*1.1f,y+r*.21f},{x,y}};
            fill(c,a,p,4);
        }else if(kind==K::balloon&&i%4==0){
            float r=4+4.1f*z;y-=4;
            line(x,y+r,x+sn(T+i)*3,low(-1,y+r*2.8f),ink,.54f*a,.66f);
            oval(x,y,r,r*1.22f,c,a);oval(x-r*.4f,y-r*.39f,.18f*r,.3f*r,white,.65f*a);
        }else if(kind==K::festival||kind==K::balloon||kind==K::heart){
            y=-98-y;
            if(kind==K::heart)petal(x,y,4,T+i,.74f,c,a);
            else blade(x,y,T*2+i,4+3*z,c,a,.8f);
        }else if(kind==K::moon&&i%4==1)bloom(x,y,2.66f,ink,a);
        else if(kind==K::galaxy&&i%6==3){
            x-=l*58;y=-100-y;line(x,y,x+16,y-9,lit,a*.7f);
            dot(x,y,1.6f,ink,a);
        }else shine(x,y,1.57f+2.23f*z,c,a*(.7f+.28f*sn(T+i)));
    }
}
