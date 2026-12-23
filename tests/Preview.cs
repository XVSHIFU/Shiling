using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.IO;
using System.Text;
static class Samples
{
    [DllImport("Scene.dll",CallingConvention=CallingConvention.Cdecl)] static extern IntPtr PaintFrame(int w,int h,float dpi,int air,int theme,float r,float t,float density,float power,float mx,float my,int flags,uint rgb);
    [DllImport("Scene.dll",CallingConvention=CallingConvention.Cdecl)] static extern void Touch(float x,float t,float force);
    static GraphicsPath Frame(float x,float y,float w,float h,float r)
    {
        var p=new GraphicsPath();p.AddArc(x,y,r*2,r*2,180,90);p.AddArc(x+w-r*2,y,r*2,r*2,270,90);
        p.AddArc(x+w-r*2,y+h-r*2,r*2,r*2,0,90);p.AddArc(x,y+h-r*2,r*2,r*2,90,90);p.CloseFigure();return p;
    }
    static string[] themes=File.ReadAllLines("shared/themes.txt",Encoding.UTF8);
    static void Draw(Graphics g,int x,int y,int w,int theme,float time,bool dark,bool showName,float mx,float my)
    {
        var label=themes[theme].Split('|')[1];
        using(var body=Frame(x,y+110,w,85,20))
        using(var bg=new SolidBrush(dark?Color.FromArgb(30,31,34):Color.FromArgb(247,248,249)))
        using(var paper=new SolidBrush(dark?Color.FromArgb(44,46,50):Color.White))
        using(var outline=new Pen(dark?Color.FromArgb(77,79,83):Color.FromArgb(220,224,226),.9f))
        using(var ink=new SolidBrush(dark?Color.FromArgb(217,224,231):Color.FromArgb(100,111,126)))
        using(var text=new Font("Microsoft YaHei UI",13,FontStyle.Regular,GraphicsUnit.Pixel))
        using(var head=new Font("Microsoft YaHei UI",15,FontStyle.Bold,GraphicsUnit.Pixel))
        using(var pen=new Pen(ink,1.3f))
        {
            g.FillRectangle(bg,x-12,y,w+24,208);
            g.FillPath(paper,body);g.DrawPath(outline,body);
            g.DrawString("输入消息…",text,ink,x+12,y+124);
            g.DrawLine(pen,x+14,y+174,x+24,y+174);g.DrawLine(pen,x+19,y+169,x+19,y+179);
            g.FillEllipse(ink,x+w-36,y+160,26,26);pen.Color=paper.Color;
            g.DrawLine(pen,x+w-23,y+168,x+w-23,y+178);
            g.DrawLines(pen,new Point[]{new Point(x+w-28,y+173),new Point(x+w-23,y+168),new Point(x+w-18,y+173)});
            var ptr=PaintFrame(w,195,1,110,theme,20,time,1,1,mx,my,3,uint.MaxValue);
            using(var alpha=new Bitmap(w,195,w*4,PixelFormat.Format32bppPArgb,ptr))
                g.DrawImageUnscaled(alpha,x,y);
            if(showName)g.DrawString(label,head,ink,x+6,y+8);
        }
    }
    public static void Main(string[] args)
    {
        string dest=args[0];Directory.CreateDirectory(dest);
        for(int page=0;page<7;page++)
        using(var b=new Bitmap(1080,624))
        using(var g=Graphics.FromImage(b)){
            g.SmoothingMode=SmoothingMode.AntiAlias;
            for(int i=0;i<6;i++){
                int k=page*6+i;if(k==41)k=27;
                Draw(g,12+(i%2)*540,i/2*208,516,k,9.84f,i%2==1,true,-200,-200);
            }
            b.Save(Path.Combine(dest,"contact"+page+".png"));
        }
        if(args.Length>1){
            int[] ids={27,24,25,26};
            Directory.CreateDirectory(Path.Combine(dest,"sequence"));
            for(int i=0;i<144;i++)
            using(var b=new Bitmap(920,416))
            using(var g=Graphics.FromImage(b)){
                g.SmoothingMode=SmoothingMode.AntiAlias;
                float t=6+i/24f;
                float px=i>32&&i<61?85+(i-32)*9:-200;
                if(px>0&&i%3==0) Touch(px,t,1.14f);
                for(int j=0;j<4;j++)Draw(g,12+j%2*460,j/2*208,436,ids[j],t,j==2||j==1,true,px,0);
                b.Save(Path.Combine(dest,"sequence",i.ToString("D3")+".png"));
            }
        }
    }
}
