using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;

class Brand
{
    static Color C(int rgb){return Color.FromArgb(rgb|unchecked((int)0xff000000));}
    static LinearGradientBrush Wash(int start,int end,float angle){
        return new LinearGradientBrush(new Rectangle(-1,-1,102,102),C(start),C(end),angle);
    }
    // 朝日、双峰和绕过山脚的溪流。小尺寸减少一层远山，给日轮和河道留出像素。
    static Bitmap Icon(int size) {
        int samples=size<64?8:4;
        bool small=size<=24;
        var result=new Bitmap(size,size,PixelFormat.Format32bppArgb);
        using(var source=new Bitmap(size*samples,size*samples,PixelFormat.Format32bppPArgb)){
            using(var g=Graphics.FromImage(source))
            using(var outline=new GraphicsPath()){
                g.SmoothingMode=SmoothingMode.AntiAlias;
                g.PixelOffsetMode=PixelOffsetMode.HighQuality;
                g.ScaleTransform(source.Width/100f,source.Width/100f);
                outline.AddArc(0,0,46,46,180,90);outline.AddArc(54,0,46,46,270,90);
                outline.AddArc(54,54,46,46,0,90);outline.AddArc(0,54,46,46,90,90);outline.CloseFigure();
                g.SetClip(outline);
                using(var sky=Wash(0x1252C1,0x66C3FF,74))g.FillRectangle(sky,-1,-1,102,102);
                using(var sun=Wash(0xFFF7A7,0xFFAF37,83)){
                    float r=small?17:15;
                    g.FillEllipse(sun,67-r,31-r,2*r,2*r);
                }
                if(!small)using(var far=new GraphicsPath()){
                    far.AddBezier(-3,61,28,65,43,32,53,43);
                    far.AddBezier(53,43,71,56,78,38,103,30);
                    far.AddLine(103,30,103,105);far.AddLine(103,105,-3,105);far.CloseFigure();
                    using(var haze=Wash(0xA1E1FF,0x8BEBDF,12))g.FillPath(haze,far);
                }
                using(var snow=new GraphicsPath()){
                    snow.AddBezier(-3,51,12,45,22,20,35,32);
                    snow.AddBezier(35,32,50,46,55,59,77,53);
                    snow.AddBezier(77,53,90,49,99,37,103,38);
                    snow.AddLine(103,38,103,104);snow.AddLine(103,104,-3,104);snow.CloseFigure();
                    using(var paper=new SolidBrush(C(0xFCFFFC)))g.FillPath(paper,snow);
                }
                using(var west=new GraphicsPath()){
                    west.AddBezier(-3,61,11,55,28,50,30,small?39:37);
                    west.AddBezier(30,small?39:37,43,50,47,55,60,58);
                    west.AddBezier(60,58,39,59,22,66,26,74);
                    west.AddBezier(26,74,29,82,53,80,48,88);
                    west.AddBezier(48,88,44,95,24,96,11,102);
                    west.AddLine(11,102,-3,102);west.CloseFigure();
                    using(var jade=Wash(0x4DEAD3,0x037C99,94))g.FillPath(jade,west);
                }
                using(var east=new GraphicsPath()){
                    east.AddBezier(103,36,84,38,84,55,57,62);
                    east.AddBezier(57,62,45,65,35,68,43,71);
                    east.AddBezier(43,71,57,75,94,78,64,103);
                    east.AddLine(64,103,103,103);east.CloseFigure();
                    using(var lake=Wash(0x237FFF,0x113995,62))g.FillPath(lake,east);
                }
                if(!small)using(var shore=new GraphicsPath()){
                    shore.AddBezier(103,58,82,57,75,71,54,73);
                    shore.AddBezier(54,73,83,78,81,91,64,103);
                    shore.AddLine(64,103,103,103);shore.CloseFigure();
                    using(var blue=Wash(0x06679E,0x102D85,60))g.FillPath(blue,shore);
                }
            }
            using(var g=Graphics.FromImage(result))
            using(var edges=new ImageAttributes()){
                edges.SetWrapMode(WrapMode.TileFlipXY);
                g.InterpolationMode=InterpolationMode.HighQualityBicubic;
                g.PixelOffsetMode=PixelOffsetMode.HighQuality;
                g.DrawImage(source,new Rectangle(0,0,size,size),0,0,source.Width,source.Height,GraphicsUnit.Pixel,edges);
            }
        }
        return result;
    }
    static void Main(string[] args){
        string folder=args[0];Directory.CreateDirectory(folder);
        int[] sizes={16,20,24,32,40,48,64,96,128,256};
        using(var file=new BinaryWriter(File.Create(Path.Combine(folder,"Shiling.ico")))){
            file.Write((ushort)0);file.Write((ushort)1);file.Write((ushort)sizes.Length);
            int offset=6+16*sizes.Length;
            byte[][] images=new byte[sizes.Length][];
            for(int i=0;i<sizes.Length;i++)using(var b=Icon(sizes[i]))using(var stream=new MemoryStream()){
                b.Save(stream,ImageFormat.Png);
                images[i]=stream.ToArray();
                File.WriteAllBytes(Path.Combine(folder,"mark"+sizes[i]+".png"),images[i]);
                file.Write((byte)sizes[i]);file.Write((byte)sizes[i]);file.Write((ushort)0);file.Write((ushort)1);file.Write((ushort)32);
                file.Write(images[i].Length);file.Write(offset);offset+=images[i].Length;
            }
            foreach(var bytes in images)file.Write(bytes);
        }
    }
}
