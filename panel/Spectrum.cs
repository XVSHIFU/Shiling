using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;

namespace Shiling {
    partial class Panel {
        static readonly string[] Skins={"spectrum","ice","warm","celadon"};
        static readonly string[] SkinNames={"光谱","冰蓝","暖霞","青瓷"};
        int skin;
        static string[] Ribbon(int name,bool night){
            if(name==1)return night?new[]{"5EA2FF","38BDF8","22D3EE"}:new[]{"1A63DB","4285F4","38BDF8","136578"};
            if(name==2)return night?new[]{"FFE047","FF7847","F04C8A","B455F6"}:new[]{"7C3AED","E11D48","F97316","FBBC04"};
            if(name==3)return new[]{"0F716B","54BDAC","D6BC67"};
            return night?new[]{"FFE047","FF7847","F04C8A","A855F7","5EA2FF","34D399"}:
                new[]{"4285F4","7C3AED","EA4335","FBBC04","34A853","06B6D4"};
        }
        static LinearGradientBrush Band(int name,bool night){
            var cols=Ribbon(name,night);
            var brush=new LinearGradientBrush{StartPoint=new Point(0,.5),EndPoint=new Point(1,.5)};
            for(int j=0;j<cols.Length;j++)brush.GradientStops.Add(new GradientStop(
                (Color)ColorConverter.ConvertFromString("#"+cols[j]),(double)j/(cols.Length-1)));
            brush.Freeze();return brush;
        }
        void Spectrum(ResourceDictionary r){
            skin=Math.Max(0,Array.IndexOf(Skins,Data.Get("palette","spectrum")));
            r["OnAccent"]=Brushes.White;
            if(skin==3)return;
            string[] values={
                "Ink 171A21 E6ECF5","Second 525E73 A7B5CC","Mute 5C6678 9AA9C1","Dim 8995A8 63728D",
                "Paper FFFFFF 151A24","Soft F6F8FC 10151F","Page FBFCFE 0B0E14","Side F3F5F9 07090D",
                "Accent 1A63DB 5EA2FF","Active 164FB7 8DBAFF","Tint E4EEFF 172F52","Line E2E6EE 2A3242",
                "Edge CFD6E3 404C60","Hover 121A63DB 195EA2FF","Press 201A63DB 305EA2FF","OnAccent FFFFFF 09111F"
            };
            foreach(var row in values){var c=row.Split(' ');r[c[0]]=Hex(c[dark?2:1]);}
            if(skin==1){
                r["Accent"]=Hex(dark?"38BDF8":"1A63DB");r["Active"]=Hex(dark?"64D2FD":"0E637D");
                r["Tint"]=Hex(dark?"13374B":"DEF3FB");r["Side"]=Hex(dark?"07101D":"EEF6FB");
            }else if(skin==2){
                r["Page"]=Hex(dark?"130E16":"FDFAF6");r["Side"]=Hex(dark?"100C13":"F6F1EA");
                r["Paper"]=Hex(dark?"231B25":"FFFFFF");r["Line"]=Hex(dark?"413444":"E8DED8");
                r["Accent"]=Hex(dark?"FF7847":"B83B5E");r["Active"]=Hex(dark?"FFAB83":"AA3154");
                r["Tint"]=Hex(dark?"472437":"FCE6E5");r["Edge"]=Hex(dark?"5C4558":"DECFCE");
                r["Hover"]=Hex(dark?"1FFF7847":"15B83B5E");r["Press"]=Hex(dark?"2EFF7847":"21B83B5E");
            }
        }
        // Only the upper paper is tinted. No animated full-window opacity over the live bitmap.
        void AmbientLight(Grid layout){
            if(skin==3)return;
            string[] colors=skin==0?new[]{"8AB4F8","F8A599","FDE293","A8E6C1"}:
                skin==1?new[]{"8AB4F8","A5F3FC","BFDBFE","BAE6FD"}:new[]{"C4B5FD","FBA599","FDE082","FED7AA"};
            if(dark)colors=skin==0?new[]{"5EA2FF","B455F6","FFE047","34D399"}:
                skin==1?new[]{"5EA2FF","38BDF8","22D3EE","92D8FF"}:new[]{"B455F6","FF7847","FFE047","F04C8A"};
            double[] ux={.11,.86,.31,.73},uy={0,.01,.44,.31};
            var area=Put(layout,new Grid{Height=510,VerticalAlignment=VerticalAlignment.Top,IsHitTestVisible=false});
            Grid.SetColumnSpan(area,2);
            for(int i=0;i<4;i++){
                var c=(Color)ColorConverter.ConvertFromString("#"+colors[i]);
                var g=new RadialGradientBrush(c,Color.FromArgb(0,c.R,c.G,c.B)){
                    Center=new Point(ux[i],uy[i]),GradientOrigin=new Point(ux[i],uy[i]),
                    RadiusX=i==0?.47:.35,RadiusY=i==0?.71:.55,Opacity=(dark?.106:.23)*(i==0?1:.78)};
                Put(area,new Border{Background=g});
            }
        }
        Grid SkinPicker(){
            var g=Columns(-1,-1,-1,-1);
            for(int i=0;i<Skins.Length;i++){
                int n=i;
                var s=Stack();var ink=i==skin?"Active":"Second";
                Put(s,new Border{Height=5,CornerRadius=new CornerRadius(3),Background=Band(i,dark)});
                var caption=Put(s,MarginOf(Columns(-1,0),0,6));
                Put(caption,Label(SkinNames[i],13,ink,i==skin?650:400));
                if(i==skin)Put(caption,Glyph("tick","Active",15),1);
                var b=Put(g,ActionButton(s,()=>{if(Save("palette",Skins[n]))Build(true);},
                    SkinNames[n]+"界面配色","outline"),i);
                b.Margin=Pad(i==0?0:5,0,i==3?0:5);b.Padding=new Thickness(12,12,12,9);
                b.HorizontalContentAlignment=HorizontalAlignment.Stretch;
                if(i==skin){b.BorderBrush=Ink("Accent");b.Background=Ink("Tint");}
            }
            return g;
        }
    }
}
