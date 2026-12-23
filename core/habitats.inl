// Silent phrases. The subjects take only a short shoulder of the frame. Reflections
// are separate strokes outside the editor, with no fill across the writing surface.
void flakesOnFeet(float anchor,float p){
    if(!outside())return;
    for(int i=0;i<5;i++){
        float x=anchor+12*i,y=H+3.8f+(i%2)*2.1f;
        for(int j=-1;j<=1;j++)line(x,y,x+2.68f,y-1.8f*j,ink,.38f-i*.05f,.81f);
    }
    shimmer(anchor+16,H+2,39,lit,.36f,0);
    if(p>1.12f&&p<3.41f){
        for(int j=0;j<5;j++){
            float t=clip((p-1.12f-j*.13f)/1.6f);
            dot(anchor+j*8.f+sn(float(j))*5,H+3+9*t*t,1.34f,lit,ease(1-t));
        }
    }
}
void winterGarden(){
    if(!visitor())return;
    float p=phrase(),k=W<335?.70f:W<450?.88f:1;
    float x=R+low(85.f,W*.141f)+8;
    float tremor=gesture(p,.89f,1.11f,1.72f,2.17f);
    float turn=gesture(p,2.7f,3.26f,3.85f,4.46f)-.35f*gesture(p,.08f,.41f,.59f,1);
    float shake=tremor*(1.62f*sn(31*p)+.62f*sn(23*p));
    flakesOnFeet(x-24,p);
    tit(x,-2.42f,k,shake,sn(T*1.98f),turn);
    // One crystalline flake settles, then three separate arcs follow the shake.
    if(p>=0&&p<2.95f){
        float t=band(p,0,.71f);
        crystal(x+3+4*sn(pi*t),-2-k*(53-20*t),3,-t,.98f*(1-band(p,.96f,1.11f)),lit);
        for(int i=0;i<11;i++){
            float q=(p-1-i*.036f)/1.32f;
            if(q<0||q>1)continue;
            float dx=(i%2?-1.f:1.f)*(5+rand01(i*53+1)*27)*q;
            float y=-30-(18+rand01(i*37)*45)*q;
            y+=(28+18+rand01(i*37)*45)*q*q;
            dot(x+(i%2?9:-9)+dx,-2+y*k,1+rand01(i+2)*1.3f,gradient(lit,white,rand01(i+25)),.98f*ease((1-q)*6));
        }
    }
}
void bead(float x,float y,float r,float a){
    dot(x,y,r,0x4ba6bd,.51f*a);
    oval(x,y,r,r,0x3288a5,.84f*a,.67f);
    dot(x-.33f*r,y-.32f*r,.4f*r,white,a);
}
void rainEaves(){
    float p=phrase(),k=W<350?.74f:1,x=R+40*k;
    float bend=gesture(p,.87f,1.12f,1.39f,1.92f),lean=gesture(p,.42f,.98f,1.64f,2.56f);
    float tilt=sn(.86f*T)*.018f+.046f*bend;
    Brush b(x,-1,k,tilt);
    // Celadon eave ending in three hand glazed tiles.
    for(int i=0;i<5;i++){
        float u=i*16.f-35;
        b.pen(u-4,0,u+13,0,0x335c60,2.3f);
        b.egg(u+2,-.6f,7,2.02f,0x6e9a92);
        b.pen(u-2,-1.5f,u+6,-1.5f,0xc9e6d4,.9f);
    }
    b.arc({41,0},{35,-34},{19,-31},{2,-36},0x416958,1.6f);
    b.wash({{31,-27},{20,-44},{-11,-46},{-25,-33},{-16,-34},{4,-26},{31,-27}},0x467d67,1,0x3d645b);
    b.wash({{22,-32},{11,-38},{-1,-45},{-23,-34},{-6,-35},{8,-32},{22,-32}},0x93b591,.94f);
    b.arc({-23,-33},{-2,-36},{12,-33},{29,-28},0xd5dba4,.95f);
    b.wash({{39,-9},{36,-18},{43,-23},{47,-24},{47,-13},{43,-12},{39,-9}},0x75a289);
    if(visitor())snail(x,-2.5f,k,bend*3,lean*1.5f);
    ribbonEdge(false,false,0x4ca0ae,30,1.63f);ribbonEdge(false,true,0x75b8b1,28,.93f);
    shimmer(R+14,H+3,25,0x42a3c6,.56f);
    auto top=b.at(-24,-33);
    float g=gesture(p,0,.5f,.53f,.72f);
    bead(top.x,top.y+1,g*1.6f+1.73f,1-band(p,.54f,.68f)+band(p,4,5));
    if(p>.53f&&p<3.57f){
        float t=band(p,.53f,.94f),q=band(p,.94f,1.54f);
        float xx=lerp(top.x,x-k*(17+lean*2),t)-10*q,yy=lerp(top.y+2,-(23-bend*3)*k-2,t*t)+q*q*21*k;
        if(p>1.54f){
            float d=band(p,1.54f,1.84f);xx=lerp(x-29*k,R,d);yy=-2;
        }
        if(p>1.84f){
            float u=band(p,1.84f,2.39f)*pi*.5f;
            xx=R-(R+2)*sn(u);yy=R-(R+2)*cs(u);
        }
        if(p>2.39f){xx=-2;yy=R+(H-2*R)*band(p,2.39f,2.91f);}
        if(p>2.91f){
            float u=band(p,2.91f,3.57f)*pi*.5f;
            xx=R-(R+2)*cs(u);yy=H-R+(R+2)*sn(u);
        }
        bead(xx,yy,2.97f,p>1.84f&&!outside()?0.f:1.f);
    }
    if(outside()&&p>3.49f)for(int i=0;i<2;i++){
        float l=clip((p-3.49f-i*.32f)/1.37f);
        oval(R+1+l*5,H+4,1+l*23,.4f+3.25f*l,0x4aa4bf,.9f*ease(1-l),.83f);
    }
}
void firelight(float x,float y,float a,float r){
    glow(x,y,r*10,0xe0cd43,.23f*a);glow(x,y,r*5,0xe6f343,.58f*a);
    oval(x-1.14f*r,y-r*.91f,r,1.22f*r,0x8baf64,.76f*a);
    oval(x+r*.51f,y-r*1.35f,r*.73f,r*1.22f,0xa5bb6d,.73f*a);
    dot(x,y,r*1.35f,0xa2a93c,a);dot(x,y,r,0xffff9b,a);
}
void summerPier(){
    float p=phrase(),k=W<360?.74f:1;
    float x=W-(W<360?R+14:26*k);
    float start=W-low(W*.38f,163.f);
    Brush plank(start,-1);
    float span=W-start-R*.51f;
    plank.wash({{0,0},{9,-4},{56,-4},{span-6,-4},{span,-3},{span+2,-2},{span+5,2},
                {span-12,1},{17,1},{0,0}},0xa66b47,.92f);
    plank.arc({4,0},{45,0},{span-13,0},{span,-.3f},0x6f4138,1.2f);
    plank.pen(14,-2,span-9,-2,0xf7bd7e,.78f);
    ribbonEdge(true,false,0x988069,19,1.24f);
    ribbonEdge(false,true,0x639e91,21,.9f);
    if(outside()){
        Brush vine(-2,H-R);
        vine.arc({0,4},{-4,13},{8,R+6},{R+32,R+4},0x4a8878,.95f);
        for(int i=0;i<7;i++){
            float u=i*.22f;
            float xx=R-(R+3.2f)*cs(u),yy=H-R+(R+3)*sn(u);
            blade(xx,yy,-1.33f-u*.84f+.19f*sn(i+T),6.9f,i%2?0x6c9d75:0x4f927a,.9f,1.5f);
        }
    }
    float paw=gesture(p,1.47f,1.94f,2.4f,3.21f),ear=gesture(p,.81f,.96f,1.09f,1.22f);
    float wave=gesture(p,2.29f,2.82f,3.12f,4.21f);
    if(visitor())kitten(x,-4,k,ear,paw,wave);
    for(int i=0;i<(int)clip((1+W/160)*D,0,17);i++){
        float u=fmod1(rand01(i+62)+T*.021f),xx=gap()+u*(W-2*gap());
        float drift=.4f+.29f*sn(i+T*1.89f);
        float yy=-35-24*sn(i*5.91f+T*.71f);
        yy-=17*near(xx,55);
        firelight(xx,yy,drift*mask(xx),1.31f+.61f*rand01(i+388));
    }
    float land=gesture(p,.23f,1.44f,2.47f,3.61f);
    float fx=x-k*(30+(1-land)*(60+7*sn(T))),fy=-13-(1-land)*(26+11*sn(T*1.77f));
    firelight(fx,fy,.88f+.11f*sn(T*2.6f),1.87f);
    shimmer(fx,H+3,18,0xb5c753,.58f,land*.4f);
    shimmer(W*.49f,H+2,38,0x578fa3,.48f);
}
void moonGarden(){
    float p=phrase(),k=W<340?.7f:W<480?.85f:1;
    float x=W-R-56*k,moon=x-44*k;
    float lean=gesture(p,.4f,1.57f,2.12f,3.18f),reach=gesture(p,1.08f,1.68f,1.96f,2.44f);
    float wave=gesture(p,1.72f,2.16f,2.67f,4.86f);
    float mx=moon+11*k*lean,my=-k*(16+4*sn(.65f*T)+7*(1-lean));
    if(!visitor()) {mx=moon+18*k;my=-22*k;}
    ribbonEdge(true,false,0xaa7622,27,1.2f);
    for(int i=0;i<2;i++){
        float u=W-R-2-i*9.f;
        Brush twig(u,0,k);
        twig.arc({0,0},{-13,-9},{-19,-12},{-21,-20-i*4.f},0x80532e,.93f);
        for(int j=0;j<3;j++){
            float dx=-5-j*6.f,dy=-4-j*5.f,turn=.59f+sn(.39f*T+i)*.13f;
            blade(u+dx*k,dy*k,j%2?turn:-1.48f,10*k,i?0x55846c:0x718650,1,1.21f);
            bloom(u+(dx+2)*k,(dy-2)*k,(2.68f+.24f*i)*k,i?0xe3a82a:0xf49e38,1);
        }
    }
    C moonInk=gradient(ink,0xf3ae38,.54f);
    glow(mx,my,42*k,moonInk,.56f);
    dot(mx,my,13.7f*k,moonInk,.95f);dot(mx-.77f*k,my,12.59f*k,0xffe5a4,1);
    dot(mx-2*k,my-1.34f*k,10.88f*k,0xfff6cf,.88f);
    oval(mx-5*k,my-3*k,3.13f*k,1.6f*k,0xe8b766,.31f);
    oval(mx+5*k,my+6*k,2.4f*k,2.11f*k,0xe8b766,.42f);
    line(moon-24*k,-.56f,W-R,-.56f,moonInk,.63f,1.05f);
    if(visitor())hare(x,-1.2f,k,lean,reach,.56f*sn(p*6)*gesture(p,2.15f,2.38f,2.88f,3.6f));
    shimmer(mx,H+2.36f,27*k,moonInk,.94f,wave);
    if(outside()){
        for(int i=0;i<3;i++){
            float life=clip((p-1.68f-.29f*i)/2.02f);
            oval(mx,H+6,(7+36*life)*k,1+4*life,moonInk,gesture(life,0,.14f,.38f,1),.96f);
        }
        ribbonEdge(false,true,0xc3924b,17,.9f);
        for(int i=0;i<3;i++)bloom(R+8+i*6.f,H+3+(i%2)*3.f,2.65f,moonInk,.9f);
    }
    for(int i=0;i<(int)clip(W*D/89,0,23);i++){
        float t=fmod1(rand01(i+5)+T*.11f),xo=R+(W-2*R)*rand01(i+61)+9*sn(T+i);
        if(i%3)shine(xo,-61+sn(float(i))*23,2.5f,lit,mask(xo)*(.41f+.31f*sn(T+i)));
        else bloom(xo,-81+78*t,2.44f,moonInk,mask(xo)*sn(pi*t));
    }
}
void habitats(){
    switch(kind){
        case K::snow:case K::lanternsnow:winterGarden();return;
        case K::rain:rainEaves();return;
        default:break;
    }
    if(!outside())return;
    // Family-specific edge vignettes. Keep one diagonal empty for focus and action icons.
    if(profile>=29){holidayEdge();return;}
    float q=phrase(),fp=band(q,.37f,3.51f),sw=gesture(q,0,.46f,3.41f,4.88f);
    switch(kind){
        case K::firstfrost:case K::flurry:case K::icicle:case K::blizzard:
            ribbonEdge(false,true,lit,31,1.32f);ribbonEdge(true,false,lit,32,.96f,1);
            for(int i=0;i<6;i++)crystal(R+4+i*8.f,H+4+2*sn(i*2.f),1.6f+i*.39f,T*.07f+i,.74f,lit);
            break;
        case K::petal:case K::shower:case K::butterfly:
            ribbonEdge(false,false,0x9a725c,29,.94f);
            for(int i=0;i<6;i++)petal(W-R-4-i*8.f,H+3+2*sn(i*2.f),3.4f+i*.32f,i*.71f,.83f,gradient(ink,lit,.21f*i),.88f);
            if(sw>.01f)petal(-4-2*sn(fp*11),R+(H-2*R)*fp,4.63f,8*fp,.86f,ink,sw);
            break;
        case K::tide:case K::mist:case K::pond:case K::willow:case K::dew:
            ribbonEdge(true,false,ink,29,.97f);ribbonEdge(false,true,lit,18,1.35f);
            shimmer(R+23,H+2,26,ink,.68f,.26f*sw);
            for(int i=0;i<4;i++)bead(W+3+2*sn(i*11.f),R+5+6.f*i,1.97f-.19f*i,.72f);
            break;
        case K::leaf:case K::ginkgo:case K::maple:case K::frostmaple:case K::seed:
            ribbonEdge(false,true,ink,31,.92f);
            for(int i=0;i<6;i++)leaf(R+3+i*6.f,H+5+1.6f*sn(i*3.f),5+i*.24f,i*3.7f,.86f,gradient(ink,lit,.2f*i),.86f);
            if(sw>.01f)leaf(-4-2*sn(fp*10),R+(H-R)*fp,6,fp*7,.87f,ink,sw);
            break;
        default:
            ribbonEdge(true,false,green,20,1.08f);ribbonEdge(false,true,ink,23,.93f);
            for(int i=0;i<7;i++){
                float u=i*.23f;
                blade(W-R+(R+3)*sn(u),R-(R+3)*cs(u),.5f+u+sn(i+T)*.19f,6+2*sn(float(i)),i%2?ink:green,.82f,1.25f);
            }
            break;
    }
}
