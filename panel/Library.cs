using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Windows;
using System.Windows.Media;
using System.Windows.Controls;
using System.Windows.Media.Imaging;
using System.Windows.Controls.Primitives;
using Microsoft.Win32;

namespace Shiling {
    partial class Panel {
        void LibraryPage(){
            var top=Put(body,Columns(-1,0,0));
            Put(top,Segment(new[]{"常用","节气","节日","小剧场"},libraryGroup,k=>{libraryGroup=k;Build();}));
            Put(top,ActionButton(LineLabel("导入主题","load","Active"),ImportPreset),1);
            Put(top,ActionButton(LineLabel("导出主题","save"),ExportPreset),2);
            if(libraryGroup==3){
                bool animals=Data.Flag("visitors"),motion=SystemParameters.ClientAreaAnimation&&Data.Number("fps",30)>0;
                var line=Put(body,MarginOf(Columns(-1,0),0,13,0,15));
                Put(line,Body(!animals?"季节小动物已关闭。可以在设置里重新打开。":
                    !motion?(SystemParameters.ClientAreaAnimation?"正在静态展示。可在设置里切换帧率。":"Windows 已关闭动画，当前展示静帧。"):
                    "选一幕，点「演一段」就能看到动作。日常使用时，它们会自己偶尔动一动。"));
                if(!animals||!motion)Put(line,ActionButton("设置",()=>Go(Options),"","outline"),1);
                var stories=Put(body,MarginOf(new UniformGrid{Columns=2},-6,0,-6));
                foreach(int i in new[]{27,1,25,35})Put(stories,Tile(i));
                return;
            }
            int start=libraryGroup==0?24:libraryGroup==1?0:29;
            int count=libraryGroup==0?5:libraryGroup==1?24:12;
            var note=Put(body,MarginOf(Body(libraryGroup==0?"选择一个主题，立即在预览中试写。导出的配色和动效参数也可在网页扩展中使用。":
                libraryGroup==1?"按当年的交节日期自动轮换。点选任意一项，固定使用这个节气。":
                "每个节日都有自己的边角装饰。跟随节气时，可在设置里开启「节日优先」。"),0,13,0,18));
            var tiles=Put(body,MarginOf(new UniformGrid{Columns=3},-6,0,-6));
            if(libraryGroup==0)Put(tiles,Tile(-1));
            for(int i=start;i<start+count;i++)Put(tiles,Tile(i));
        }
        Button Tile(int id){
            bool auto=id<0,chosen=!FarmScene&&(auto?Data.Follow:(!Data.Follow&&Data.Current==id));
            Theme t=Data.Themes[auto?Data.Today:id];
            bool story=libraryGroup==3;
            var col=Stack();var photo=Put(col,new Grid{Height=story?141:106});
            var picture=Put(photo,new Border{CornerRadius=new CornerRadius(8),Background=ViewBrush(t,story?t.Kind=="firefly"||t.Kind=="moon":dark)});
            if(!auto&&!story)picture.Opacity=.58;
            var cap=Put(photo,Box(null,"Paper",11,"Line"));
            cap.Height=story?39:29;cap.Margin=Pad(14,0,14,14);cap.VerticalAlignment=VerticalAlignment.Bottom;
            var image=Put(photo,new Image{Stretch=Stretch.Fill,Margin=Pad(2,0,2,-2),IsHitTestVisible=false});
            photo.SizeChanged+=delegate{
                if(photo.ActualWidth<100)return;
                image.Source=Snapshot(t.Id,(int)Math.Round((photo.ActualWidth-4)*2),(int)(photo.Height+2)*2,
                    (int)(photo.Height-cap.Height-14)*2,2,8.25f,11);
            };
            var row=Put(col,MarginOf(Columns(-1,0),4,9,5,2));
            Put(row,Label(auto?"跟随节气":t.Name,15,chosen?"Active":"Ink",600));
            if(chosen)Put(row,LineLabel("已选","tick","Active",12),1);
            else if(story&&Data.Flag("visitors"))Put(row,Label(id==27?"山雀抖雪":id==1?"檐下听雨":id==25?"猫爪接萤":"玉兔捞月",12,"Second"),1);
            else if(libraryGroup!=0)Put(row,Label(Data.DateOf(t).Split(' ')[0],12,"Second"),1);
            Put(col,MarginOf(Label(auto?"今天 · "+t.Name:Describe(t),12,"Second"),4,2,2,4));
            var b=ActionButton(col,()=>SelectTheme(id),auto?"自动切换节气和节日":t.Name+"  "+Describe(t),"outline");
            b.HorizontalContentAlignment=HorizontalAlignment.Stretch;b.Padding=new Thickness(8);b.Margin=new Thickness(6);
            if(chosen){b.BorderBrush=Ink("Accent");b.BorderThickness=new Thickness(1.6);}
            return b;
        }
        void ExportPreset(){
            string name=Data.Themes[Data.Current].Name;
            var dlg=new SaveFileDialog{FileName="时令 · "+name+".json",Filter="时令主题 (*.json)|*.json",OverwritePrompt=true,Title="导出当前主题"};
            if(dlg.ShowDialog(this)!=true)return;
            try{
                File.WriteAllText(dlg.FileName,Data.ExportText(name),new UTF8Encoding(false));Say("主题已导出");
            }catch(Exception){Say("没有写入文件，请选择可写的文件夹");}
        }
        void ImportPreset(){
            var dlg=new OpenFileDialog{Filter="时令主题 (*.json)|*.json",Title="导入时令主题"};
            if(dlg.ShowDialog(this)!=true)return;
            StylePreset p;
            try{p=Data.ReadPreset(dlg.FileName);}catch(Exception){Say("无法导入，请选择有效的时令主题文件");return;}
            if(MessageBox.Show(this,"将当前动效切换为「"+Data.Themes[Data.Index(p.theme)].Name+"」，使用文件中的配色、速度等参数。应用列表保持不变。",
                "应用这个主题？",MessageBoxButton.OKCancel,MessageBoxImage.Question)!=MessageBoxResult.OK)return;
            if(!Data.Apply(p)){Say("没有保存，请检查文件夹权限");return;}
            Go(Home);Say("主题已导入");
        }
    }
}
