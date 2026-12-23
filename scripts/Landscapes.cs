using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Linq;
using System.IO;

// Prints are generated at build time. Coordinates are in a 900 x 330 open scroll.
// The middle is deliberately misty so the animated particles have their own plane.
class Landscapes {
    static Random dice;
    static Graphics g;
    static int season;
    static bool night;
    static float U(){return (float)dice.NextDouble();}
    static float J(float w){return (2*U()-1)*w;}
    static Color C(int v){return Color.FromArgb(255,(v>>16)&255,(v>>8)&255,v&255);}
    static Color A(Color c,int a){return Color.FromArgb(Math.Min(255,Math.Max(0,a)),c);}
    static Color Mix(Color c,Color d,double t){
        t=Math.Min(1,Math.Max(0,t));
        return Color.FromArgb((int)(c.R+(d.R-c.R)*t),(int)(c.G+(d.G-c.G)*t),(int)(c.B+(d.B-c.B)*t));
    }
    static Color sky,mist,mountain,ink,sun,tree,leaf;
    static int[][] palettes={
        new[]{0xf2e1df,0xfff6e7,0x92b5af,0x305a56,0xf39074,0xd65f79,0xfbb6b4},
        new[]{0xc3e5e6,0xfaffec,0x4aaca2,0x0c5455,0xffb659,0x328063,0xadc761},
        new[]{0xfad4ae,0xfff3d9,0xc79977,0x503c34,0xeb6732,0xbf4429,0xfda62c},
        new[]{0xc2d9ea,0xf4f8f8,0x7098b5,0x203c58,0xf99769,0x3f6879,0xb8d9ec},
    };
    static void Choose(){
        var v=palettes[season];
        sky=C(v[0]);mist=C(v[1]);mountain=C(v[2]);ink=C(v[3]);sun=C(v[4]);tree=C(v[5]);leaf=C(v[6]);
        if(night){
            sky=Mix(C(0x0b1b2c),mountain,.095);
            mist=Mix(C(0x253958),mountain,.4);
            mountain=Mix(C(0x142d42),mountain,.29);
            ink=C(0x081a26);sun=C(0xffe4b3);
            tree=Mix(tree,ink,.43);leaf=Mix(leaf,ink,.33);
        }
    }
    static void Dot(Color c,float x,float y,float rx,float ry){
        using(var brush=new SolidBrush(c))g.FillEllipse(brush,x-rx,y-ry,rx*2,ry*2);
    }
    static void Line(Color c,float w,float x,float y,float x1,float y1){
        using(var pen=new Pen(c,w))g.DrawLine(pen,x,y,x1,y1);
    }
    static void Triangle(Color c,float x,float y,float x1,float y1,float x2,float y2){
        using(var brush=new SolidBrush(c))g.FillPolygon(brush,new[]{new PointF(x,y),new PointF(x1,y1),new PointF(x2,y2)});
    }
    static void Pine(float x,float y,float h,Color body,bool snow){
        Line(body,h/53,x,y,x+.35f,y-h);
        for(int i=0;i<9;i++){
            float r=h*(.025f+i*.016f), yy=y-h+i*h*.094f;
            float tip=yy+r*.65f+h*.12f;
            for(int j=-1;j<=1;j+=2){
                float xx=x+j*r*(1+J(.32f)),end=tip+J(h*.04f);
                Triangle(body,x,yy,xx,end,x,tip+r*.05f);
                if(snow){
                    var cap=A(Mix(mist,C(0xf9fdff),night?.24:.85),201);
                    Triangle(cap,x,yy,xx,end,x+r*j*.22f,tip-r*.39f);
                }
            }
        }
    }
    static void Tree(float x,float y,float h,Color c){
        Line(ink,.49f,x,y,x,y-h*.78f);
        for(int i=0;i<11;i++){
            float u=J(1),bx=x+u*h*.28f,by=y-h*(.68f+J(.25f)-u*u*.16f);
            var foliage=Mix(c,leaf,U()*.83);
            Dot(A(foliage,186),bx,by,h*(.066f+U()*.123f),h*(.11f+U()*.04f));
            for(int n=0;n<5;n++)Dot(A(Mix(c,leaf,U()),190),bx+J(.17f*h),by+J(h*.14f),h*.054f,h*.046f);
        }
    }
    // Displaced midpoints leave distinct peaks even in the far plane.
    static void Ridge(float[] arr,int left,int right,float a,float b,float amp){
        arr[left]=a;arr[right]=b;
        if(right-left<2)return;
        int mid=(left+right)/2;float center=(a+b)/2+J(amp);
        Ridge(arr,left,mid,a,center,amp*.62f);
        Ridge(arr,mid,right,center,b,amp*.62f);
    }
    static void Mountains(int layer,float[] knots,float floor){
        var heights=new float[901];
        for(int i=0;i<knots.Length-2;i+=2)
            Ridge(heights,(int)knots[i],(int)knots[i+2],knots[i+1],knots[i+3],Math.Min(16,(knots[i+2]-knots[i])*.115f));
        var hill=new PointF[903];for(int j=0;j<=900;j++)hill[j]=new PointF(j,Math.Min(floor,heights[j]));
        hill[901]=new PointF(900,floor);hill[902]=new PointF(0,floor);
        float min=heights.Min();
        Color crest=layer<3?Mix(mist,mountain,new[]{.36,.67,.98}[layer]):Mix(mountain,ink,layer==3?.44:.87);
        using(var slope=new LinearGradientBrush(new RectangleF(0,min-1,905,floor-min+2),crest,Mix(mist,crest,layer<2?.025:layer==2?.2:.49),90))
            g.FillPolygon(slope,hill);
        using(var clip=new GraphicsPath()){
            var old=g.Save();
            clip.AddPolygon(hill);g.SetClip(clip);
            for(int i=0;i<900;i+=2){
                float y=heights[i],dx=heights[i]-heights[Math.Max(0,i-11)];
                float length=(floor-y)*(.3f+U()*.9f);
                if(dx<0&&layer<3)
                    Triangle(A(mist,12+(int)(U()*21)),i,y-4,i-length*.46f,y+length,i-length*.33f-1,y+length*.83f);
                if(layer<2&&season==3&&y<floor-68){
                    float cap=Math.Min(19,(floor-68-y)*.59f);
                    var white=Mix(mist,C(0xfafefe),night?.13:.52);
                    Triangle(A(white,159),i-3,y-6,i+4,y-2,i-cap*.76f,y+cap*(1+J(.47f)));
                }
                if(i%4==0)Line(A(ink,10),U()*.65f+.1f,i,y,i+length*.42f,y+length*.63f);
            }
            g.Restore(old);
        }
        if(layer>1){
            for(int i=0;i<900;i+=dice.Next(1,4)){
                if(heights[i]>=floor-.5f)continue;
                float size=(float)(.22+.78*Math.Pow(Math.Abs(i-433)/467d,3))*(layer==2?10:layer==3?23:42);
                var c=Mix(crest,ink,U()*.37);
                Pine(i,heights[i]+1,(.25f+.86f*U())*size,A(c,(int)(U()*55+167)),season==3&&size>14);
            }
        }
    }
    static bool clearSky;
    static void Light(){
        float x=580+season*16,y=60,r=night?19:21;
        if(!clearSky){
            for(int i=34;i>0;i--)Dot(A(sun,night?1:2),x,y,r+2.3f*i,r+2.3f*i);
            Dot(sun,x,y,r,r);
        }
        if(night)for(int i=0;i<102;i++){
            float d=.27f+U()*.62f;Dot(A(C(0xffffff),dice.Next(56,188)),U()*900,101*U(),d,d);
        }
        for(int i=0;i<16;i++){
            float by=69+J(25);
            Dot(A(mist,56),540+J(140),by,13+U()*55,U()*1.4f);
        }
        for(int i=0;i<7;i++){
            float bx=401+J(54),by=63+J(18),w=U()*4+2;
            using(var p=new Pen(A(night?sun:ink,172),w*.143f)){
                g.DrawBezier(p,bx-w,by-w*.36f,bx-w*.5f,by-w*.34f,bx-w*.32f,by,bx,by);
                g.DrawBezier(p,bx,by,bx+w*.26f,by-w*.49f,bx+w*.68f,by-w*.78f,bx+w,by-w*.67f);
            }
        }
    }
    static void Draw(){
        using(var wash=new LinearGradientBrush(new Rectangle(0,0,900,173),sky,mist,90))g.FillRectangle(wash,0,0,900,173);
        Light();
        Mountains(0,new float[]{0,98,167,136,304,111,337,119,470,85,510,106,541,83,660,115,748,39,811,86,900,58},173);
        Mountains(1,new float[]{0,90,163,150,234,126,315,139,405,107,432,115,475,127,561,105,609,139,683,94,703,104,795,61,860,107,900,82},173);
        Mountains(2,new float[]{0,98,42,119,90,140,164,145,232,141,343,164,433,137,558,168,624,146,727,119,772,143,858,105,900,100},173);
        using(var sea=new LinearGradientBrush(new Rectangle(0,171,900,162),mist,Mix(mist,mountain,.83),90))g.FillRectangle(sea,0,171,900,165);
        for(int i=0;i<1940;i++){
            float x=U()*900,y=171+U()*164;
            var highlight=Math.Abs(x-(580+season*16))<U()*63&&!clearSky;
            Line(A(highlight?sun:(i%3==0?mountain:mist),dice.Next(12,84)),.14f+U()*.73f,x,y,x+.4f+U()*U()*46,y);
        }
        Mountains(3,new float[]{0,134,61,148,96,159,113,166,223,186,346,193,509,194,637,187,682,169,785,156,825,132,900,108},194);
        for(int i=0;i<22;i++)Dot(A(mist,24),U()*900,191+J(3),22+U()*95,U()*4);
        Mountains(4,new float[]{0,151,39,161,84,197,130,207,198,224,322,230,506,232,632,223,782,192,840,183,900,133},234);
        for(int i=0;i<46;i++){
            float x=i%2==0?900-U()*112:U()*100;
            float a=1-Math.Min(1,Math.Min(x,900-x)/115);
            float y=280+J(25)-69*a;
            float h=(.27f+.83f*U())*(a*109+7);
            if(season==3) Pine(x,y,h,Mix(ink,mountain,U()*.46),true);
            else Tree(x,y,h,Mix(ink,tree,.6+U()*.4));
        }
        if(season==3){
            using(var snow=new SolidBrush(Mix(mist,sky,.68))){
                g.FillClosedCurve(snow,new[]{new PointF(-25,248),new PointF(21,251),new PointF(108,302),new PointF(429,340),new PointF(727,310),new PointF(904,246),new PointF(967,363),new PointF(-74,373)});
            }
            using(var snow=new SolidBrush(Mix(mist,C(0xffffff),night?.06:.65))){
                g.FillClosedCurve(snow,new[]{new PointF(-32,274),new PointF(60,278),new PointF(182,330),new PointF(515,355),new PointF(716,328),new PointF(920,268),new PointF(990,395),new PointF(-74,360)});
            }
        }
        else for(int i=0;i<97;i++){
            float x=i%2==0?U()*U()*209:900-U()*U()*179;
            float r=11+U()*32;
            float y=329-Math.Max(0,65-Math.Min(x,900-x)*.4f)+J(23);
            Color shade=Mix(ink,season==3?sky:tree,U()*.84);
            Dot(shade,x,y,r,r*.6f);
            for(int j=0;j<47;j++)Dot(A(Mix(shade,leaf,U()),215),x+J(r*.94f),y+J(r*.49f)-r*.22f,.4f+U()*2,.5f+U());
        }
        // The quiet area on the left carries the active season name.
        using(var mask=new LinearGradientBrush(new Rectangle(0,0,436,333),A(night?sky:mist,247),A(mist,0),0f))
            g.FillRectangle(mask,0,0,436,330);
    }
    static void Main(string[] args){
        Directory.CreateDirectory(args[0]);
        var jpeg=ImageCodecInfo.GetImageEncoders().Single(c=>c.MimeType=="image/jpeg");
        using(var opt=new EncoderParameters(1)){
            opt.Param[0]=new EncoderParameter(Encoder.Quality,93L);
            for(int k=0;k<10;k++){
                // Mid-Autumn has its own moving moon and reflection on the input.
                clearSky=k>=8;season=clearSky?2:k%4;night=clearSky?k==9:k>=4;
                dice=new Random(1801+season);Choose();
                using(var img=new Bitmap(1800,660))using(g=Graphics.FromImage(img)){
                    g.ScaleTransform(2,2);g.SmoothingMode=SmoothingMode.AntiAlias;g.PixelOffsetMode=PixelOffsetMode.HighQuality;
                    Draw();img.Save(Path.Combine(args[0],"view"+k+".jpg"),jpeg,opt);
                }
            }
        }
    }
}
