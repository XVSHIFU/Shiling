using System;
using System.Windows;
using System.Windows.Media;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Shapes;
using System.Linq;

namespace Shiling {
    partial class Panel {
        Grid ticks;
        Border[] marks=new Border[24];
        Border[] strips=new Border[24];
        TextBlock[] captions=new TextBlock[24];
        string[] SeasonInk {get{return dark?new[]{"95D996","5FD5C4","F3B477","8BC1FC"}:new[]{"438049","0D7871","A15F1F","386BA3"};}}
        string[] SeasonTint {get{return dark?new[]{"254836","174847","503828","25425C"}:new[]{"DBF2DE","D2F2EA","FFE9D3","DFEDFF"};}}
        void AxisSection(){
            var row=Put(body,MarginOf(Columns(0,0,-1,0),0,17,0,9));
            Put(row,Label("二十四节气",16,"Ink",600));
            Put(row,MarginOf(Label("拖动或点选预览",12,"Mute"),12,2),1);
            autoButton=Put(row,ActionButton(null,()=>SelectTheme(Data.Follow?Data.Current:-1)),3);
            autoButton.Padding=new Thickness(10,6,10,6);
            UpdateMode();
            var bands=Put(body,Columns(-1,-1,-1,-1));
            string[] names={"春","夏","秋","冬"};
            for(int i=0;i<4;i++){
                var line=Put(bands,MarginOf(Columns(-1,0,-1),6,0,6),i);
                Put(line,new Border{Height=1,Background=Hex(SeasonInk[i]),Opacity=.39});
                Put(line,MarginOf(Label(names[i],12,SeasonInk[i],600),8,0,8),1);
                Put(line,new Border{Height=1,Background=Hex(SeasonInk[i]),Opacity=.39},2);
            }
            ticks=Put(body,MarginOf(Columns(Enumerable.Repeat(-1d,24).ToArray()),0,5));
            ticks.Background=Brushes.Transparent;
            for(int i=0;i<24;i++){
                var t=Data.Themes[i];
                var holder=Stack();
                marks[i]=Put(holder,MarginOf(new Border{Width=3,Height=7,CornerRadius=new CornerRadius(1.5)},0,4,0,4));
                captions[i]=Put(holder,MarginOf(Label(t.Name[0]+"\n"+t.Name[1],13),0,0,0,5));captions[i].TextAlignment=TextAlignment.Center;
                strips[i]=Box(holder,"Page",7);
                var b=Put(ticks,ActionButton(strips[i],()=>SelectTheme(t.Id),t.Name+"    "+Data.DateOf(t)),i);
                b.Padding=new Thickness(0);b.HorizontalContentAlignment=HorizontalAlignment.Stretch;
                b.KeyDown+=(o,e)=>{
                    if(e.Key==Key.Right||e.Key==Key.Left){
                        int next=(t.Id+(e.Key==Key.Right?1:23))%24;
                        CommitSlide(next);((Button)ticks.Children[next]).Focus();e.Handled=true;
                    }
                };
                b.MouseEnter+=delegate{if(!axisDragging&&visibleTheme!=t.Id)strips[t.Id].Background=Ink("Soft");};
                b.MouseLeave+=delegate{if(!axisDragging)PaintTicks();};
            }
            PaintTicks();
            ticks.PreviewMouseLeftButtonDown+=(o,e)=>{
                axisStart=visibleTheme;axisDragging=true;ticks.CaptureMouse();
                SlideTo(e.GetPosition(ticks).X);e.Handled=true;
            };
            ticks.PreviewMouseMove+=(o,e)=>{if(axisDragging)SlideTo(e.GetPosition(ticks).X);};
            ticks.PreviewMouseLeftButtonUp+=(o,e)=>{if(axisDragging){EndSlide(true);e.Handled=true;}};
            ticks.LostMouseCapture+=delegate{if(axisDragging)EndSlide(false);};
        }
        void SlideTo(double x){
            int n=Math.Min(23,Math.Max(0,(int)(24*x/Math.Max(1,ticks.ActualWidth))));
            if(n==visibleTheme)return;
            RefreshHero(n);PaintTicks();
        }
        void EndSlide(bool commit){
            axisDragging=false;ticks.ReleaseMouseCapture();
            if(commit)CommitSlide(visibleTheme);else{RefreshHero(axisStart);PaintTicks();}
        }
        void CommitSlide(int id){
            bool farm=Data.Flag("pasture",false);
            if(!Save("theme",Data.Themes[id].Key,"pasture",0))return;
            if(farm||id!=visibleTheme)RefreshHero(id);
            if(farm)Say("已切回节气，牧场继续生长");
            PaintTicks();UpdateMode();
        }
        void UpdateMode(){
            bool auto=Data.Follow;
            autoButton.Content=LineLabel("跟随节气",auto?"tick":"calendar",auto?"Active":"Second");
            autoButton.BorderThickness=new Thickness(auto?0:1);
            autoButton.Background=Ink(auto?"Tint":"Paper");
            TitleOf(autoButton,auto?"已跟随节气，点击固定当前主题":"恢复自动切换");
            autoButton.ToolTip=auto?"点击固定为当前主题":"按日期切换节气和节日";
        }
        void PaintTicks(){
            if(ticks==null)return;
            var ink=SeasonInk;var tint=SeasonTint;
            int now=Data.ByDate(DateTime.Today,false);
            for(int i=0;i<24;i++){
                bool active=i==visibleTheme;
                strips[i].Background=active?Hex(tint[i/6]):Brushes.Transparent;
                marks[i].Background=Hex(ink[i/6]);marks[i].Opacity=active||i==now?1:.36;
                marks[i].Width=active?5:2;
                captions[i].Foreground=active?Hex(ink[i/6]):Ink("Second");
                captions[i].FontWeight=active?FontWeights.Bold:FontWeights.Normal;
            }
        }
        void SelectTheme(int id){
            if(!Save("theme",id<0?"auto":Data.Themes[id].Key,"pasture",0))return;
            if(page!=Home){Go(Home);return;}
            RefreshHero(Data.Current);PaintTicks();UpdateMode();
        }
        void AjustSection(){
            Put(body,Rule(19,12));
            var head=Put(body,Columns(0,-1,0,0));
            Put(head,Label("动效调节",16,"Ink",600));
            Put(head,ActionButton(LineLabel("恢复默认","reset"),()=>{
                if(!Save("density",100,"speed",100,"level",100,"opacity",100,"color",null,"interactive",1,"corners",1))return;
                Build(true);Say("已恢复默认动效参数");
            }),2);
            Put(head,ActionButton(LineLabel("更多设置","settings","Active"),()=>Go(Options)),3);
            var grid=Put(body,MarginOf(Columns(-1,36,-1,36,-1),0,12));
            Put(grid,Tune("密度","density",0,200,x=>Density=x));
            Put(grid,Tune("速度","speed",20,200,x=>Speed=x),2);
            Put(grid,Tune("强度","level",0,180,x=>Level=x),4);
            var row=Put(body,MarginOf(Columns(0,0,-1,0),0,12));
            Put(row,MarginOf(Label("动效颜色",13,"Second"),0,0,14));
            var colors=Put(row,Stack(true),1);
            string[] vals={"","488FE1","32A98B","E8A037","D96255","CE689A","936DD6"};
            string[] names={"主题原色","晴蓝","竹青","琥珀","朱砂","海棠","紫藤"};
            for(int i=0;i<vals.Length;i++){
                var value=vals[i];bool on=Data.Get("color").Equals(value,StringComparison.OrdinalIgnoreCase);
                FrameworkElement dot;
                if(value=="")dot=Label("原色",12,on?"Active":"Second");
                else dot=new Ellipse{Fill=Hex(value),Width=17,Height=17};
                var ring=new Border{Child=dot,Width=i==0?44:26,Height=26,CornerRadius=new CornerRadius(i==0?6:14),
                    BorderThickness=new Thickness(on?1.6:1),BorderBrush=on?Ink("Active"):i==0?Ink("Edge"):Brushes.Transparent};
                if(i==0)dot.HorizontalAlignment=HorizontalAlignment.Center;
                var btn=Put(colors,ActionButton(ring,()=>{Save("color",value);Build(true);},names[i]));
                btn.Padding=Pad(4,2,4,2);
            }
            var chosen=Data.ColorID()!=UInt32.MaxValue&&!vals.Contains(Data.Get("color"));
            var picker=Put(colors,MarginOf(IconButton("paint","自选颜色",PickColor,30,chosen?Data.Get("color"):"Second",19),4));
            if(chosen)picker.Background=Ink("Tint");
            Put(row,ActionButton(LineLabel("导出主题","save","Second"),ExportPreset),3);
        }
        StackPanel Tune(string label,string k,int low,int high,Action<double> use){
            var panel=Stack();
            var head=Put(panel,Columns(-1,0));
            var v=Math.Min(high,Math.Max(low,Data.Number(k,100)));
            Put(head,Label(label,13,"Second"));
            var value=Put(head,Label(v+"%",13,"Active",600),1);
            var control=Put(panel,new Slider{Minimum=low,Maximum=high,Value=v,SmallChange=5,LargeChange=10,
                TickFrequency=5,IsSnapToTickEnabled=true,Margin=Pad(0,3)});
            TitleOf(control,label);
            bool dirty=false;
            Action flush=()=>{if(dirty){dirty=false;Save(k,(int)Math.Round(control.Value));}};
            control.ValueChanged+=(s,e)=>{
                dirty=true;value.Text=Math.Round(control.Value)+"%";use(control.Value);
                if(page==Home)Draw();
                if(!control.IsMouseCaptureWithin&&Mouse.LeftButton!=MouseButtonState.Pressed)flush();
            };
            control.LostMouseCapture+=delegate{flush();};
            control.AddHandler(Mouse.PreviewMouseUpEvent,new MouseButtonEventHandler((o,e)=>flush()),true);
            control.LostKeyboardFocus+=delegate{flush();};
            return panel;
        }
        void PickColor(){
            using(var dlg=new System.Windows.Forms.ColorDialog()){
                dlg.FullOpen=true;dlg.AnyColor=true;
                var t=Data.Themes[Data.Current];
                dlg.Color=System.Drawing.ColorTranslator.FromHtml("#"+(Data.ColorID()==UInt32.MaxValue?t.Ink:Data.Get("color")));
                if(dlg.ShowDialog()==System.Windows.Forms.DialogResult.OK){
                    Save("color",(dlg.Color.ToArgb()&0xffffff).ToString("X6"));Build(true);
                }
            }
        }
    }
}
