using System;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;

namespace Shiling {
    partial class Panel {
        // The tray is a short-lived view of the same settings. Only open the
        // full panel for editing, without making a second copy of user data.
        void OpenFromTray(int message,int target=0){
            if(Data.Tell(message,target))Close();
        }
        void QuickSelect(string key){
            if(Save("theme",key,"pasture",0,"paused",0))Build(true);
        }
        void NextTheme(int step){
            int n=Data.Themes.Count;
            QuickSelect(Data.Themes[(Data.Current+step+n)%n].Key);
        }
        Grid QuickLandscape(){
            var t=Data.Themes[Data.Current];
            var hero=new Grid();
            bool night=Night;
            string ink=night?"F3F8FF":"142C41";
            string detail=night?"D5E5F7":"314E63";
            Put(hero,new Border{Background=ViewBrush(t,night,FarmScene),CornerRadius=new CornerRadius(12)});
            var shade=(Color)ColorConverter.ConvertFromString(night?"#0B1D35":"#FFFEF9");
            var wash=new LinearGradientBrush{StartPoint=new Point(0,.5),EndPoint=new Point(.68,.5)};
            wash.GradientStops.Add(new GradientStop(Color.FromArgb(196,shade.R,shade.G,shade.B),0));
            wash.GradientStops.Add(new GradientStop(Color.FromArgb(0,shade.R,shade.G,shade.B),1));
            Put(hero,new Border{Background=wash,CornerRadius=new CornerRadius(12)});
            var info=Stack();
            var line=Put(info,Stack(true));
            var name=Put(line,Label(FarmScene?"窗沿牧场":t.Name,26,ink,650));
            name.FontFamily=new FontFamily("华文中宋, STZhongsong, SimSun, Microsoft YaHei UI");
            var seal=Put(line,MarginOf(Box(Label(FarmScene?"田":t.Season,11,"FFFFFF",500),"B34E38",4),7,3));
            seal.Padding=new Thickness(4,1,4,2);
            seal.VerticalAlignment=VerticalAlignment.Top;
            string desc=FarmScene?GrowthNote():(Data.Follow?"跟随节气":"固定主题")+"  ·  "+Data.DateOf(t);
            if(Data.Flag("paused",false))desc="已暂停  ·  "+(FarmScene?GrowthNote():Data.DateOf(t));
            Put(info,MarginOf(Label(desc,12,detail),0,5));
            var title=Put(hero,ActionButton(info,()=>OpenFromTray(Data.Navigate,FarmScene?Farm:Library),FarmScene?"打理牧场":"打开主题库"));
            title.HorizontalAlignment=HorizontalAlignment.Left;
            title.Padding=new Thickness(16,9,11,9);title.MaxWidth=245;
            var cycle=Stack(true);
            Put(cycle,IconButton("back","上一个主题",()=>NextTheme(-1),30,ink,17));
            Put(cycle,IconButton("next","下一个主题",()=>NextTheme(1),30,ink,17));
            var arrows=Put(hero,MarginOf(Box(cycle,night?"DE15273D":"EAFDFFFF",8),0,0,11,11));
            arrows.VerticalAlignment=VerticalAlignment.Bottom;arrows.HorizontalAlignment=HorizontalAlignment.Right;
            return hero;
        }
        Grid QuickThemes(){
            var bar=Columns(-1,-1,-1,-1,-1,-1);
            for(int i=0;i<6;i++){
                bool auto=i==0;
                var t=Data.Themes[auto?Data.Current:23+i];
                bool selected=!FarmScene&&(auto?Data.Follow:!Data.Follow&&t.Id==Data.Current);
                string name=auto?"跟随":t.Name;
                string hint=auto?(selected?"锁定当前主题":"跟随节气"):name;
                var content=Stack();
                var mark=auto?(FrameworkElement)new Grid{Height=23,Children={Glyph("calendar","Active",20)}}:SmallSymbol(t);
                mark.HorizontalAlignment=HorizontalAlignment.Center;Put(content,mark);
                var label=Put(content,MarginOf(Label(name,13,selected?"Active":"Ink",selected?600:400),0,3));
                label.HorizontalAlignment=HorizontalAlignment.Center;
                var b=Put(bar,ActionButton(content,()=>QuickSelect(auto&&!selected?"auto":t.Key),hint,selected?"active":"plain"),i);
                b.Margin=Pad(1,0,1);b.Height=56;b.Padding=new Thickness(0);
                AutomationProperties.SetItemStatus(b,selected?"已选":"未选");
            }
            return bar;
        }
        CheckBox QuickOption(string label,string key,string hint){
            var check=Switch("",label,Data.Flag(key),on=>{
                if(Save(key,on?1:0)&&key=="holidays"&&Data.Follow)Build(true);
            });
            // Make the label clickable as well as the track.
            check.Content=Label(label,13,"Ink");check.ToolTip=hint;
            return check;
        }
        Border QuickOptions(){
            var grid=Columns(-1,1,-1);
            grid.RowDefinitions.Add(new RowDefinition());grid.RowDefinitions.Add(new RowDefinition());
            var divider=Put(grid,MarginOf(new Border{Background=Ink("Line")},0,5,0,5),1);
            Grid.SetRowSpan(divider,2);
            Put(grid,MarginOf(QuickOption("节日优先","holidays","跟随节气时，节日当天自动换装"),0,0,14));
            Put(grid,MarginOf(QuickOption("边角装饰","corners","在输入框圆角显示枝叶、霜花等细节"),14),2);
            Put(grid,MarginOf(QuickOption("鼠标互动","interactive","沿输入框上沿拨开雪花或水波"),0,0,14),0,1);
            Put(grid,MarginOf(QuickOption("季节小动物","visitors","在季节主题里显示小动物，牧场小兔不受影响"),14),2,1);
            var pane=Box(grid,"Paper",11,"Line");pane.Padding=new Thickness(14,4,14,4);
            return pane;
        }
        static Button QuickLink(string text,Action action){
            var b=ActionButton(text,action);b.Foreground=Ink("Active");b.Height=30;b.Padding=new Thickness(7,0,7,0);
            return b;
        }
        Border QuickCompanions(){
            var group=Rows(-1,1,-1);
            var pet=Put(group,Columns(-1,0,0,0));
            var open=Put(pet,ActionButton(LineLabel("桌面伙伴","friend","Ink",14),()=>OpenFromTray(Data.Friend),"伙伴大小、漫游与提醒"));
            open.HorizontalAlignment=HorizontalAlignment.Left;open.Padding=new Thickness(2,5,5,5);
            Put(pet,QuickLink("对话",()=>OpenFromTray(Data.Friend,1)),1);
            Put(pet,QuickLink("手记",()=>OpenFromTray(Data.Friend,2)),2);
            Put(pet,MarginOf(Switch("","显示桌面伙伴",PetOn,on=>Save("buddy",on?1:0)),12),3);
            Put(group,Rule(),0,1);
            var farm=Put(group,Columns(-1,0,0,0),0,2);
            var land=Put(farm,ActionButton(LineLabel("窗沿牧场","farm","Ink",14),()=>OpenFromTray(Data.Navigate,Farm),"种植与共享牧场"));
            land.HorizontalAlignment=HorizontalAlignment.Left;land.Padding=open.Padding;
            Button feed=null;
            feed=Put(farm,QuickLink("喂小兔",()=>{
                if(!Save("fed",UtcNow()))return;
                feed.Content="喂好了";feed.IsEnabled=false;
                var timer=new System.Windows.Threading.DispatcherTimer{Interval=TimeSpan.FromSeconds(2.4)};
                timer.Tick+=delegate{timer.Stop();feed.Content="喂小兔";feed.IsEnabled=true;};timer.Start();
            }),1);
            feed.IsEnabled=FarmScene&&!Data.Flag("paused",false);
            if(!feed.IsEnabled){
                feed.ToolTip=FarmScene?"先打开桌面动效":"先开启窗沿牧场";
                ToolTipService.SetShowOnDisabled(feed,true);
            }
            Put(farm,QuickLink("布置",()=>OpenFromTray(Data.Navigate,Farm)),2);
            Put(farm,MarginOf(Switch("","显示窗沿牧场",FarmScene,ToggleFarm),12),3);
            var pane=Box(group,"Paper",11,"Line");pane.Padding=new Thickness(12,0,14,0);
            return pane;
        }
        void QuickMenu(){
            var layout=Put(root,Rows(53,-1,52));
            layout.Margin=Pad(16,0,16);
            var title=Put(layout,Columns(0,-1,0));
            Put(title,new Image{Source=Asset("mark"),Width=25,Height=25});
            Put(title,MarginOf(Label("时令",17,"Ink",650),9),1);
            master=Put(title,Switch("桌面动效","启用桌面动效",!Data.Flag("paused",false),OnMaster),2);
            scroll=Put(layout,new ScrollViewer{VerticalScrollBarVisibility=ScrollBarVisibility.Auto,
                HorizontalScrollBarVisibility=ScrollBarVisibility.Disabled,Focusable=false},0,1);
            var sheet=Rows(100,74,84,11,103);scroll.Content=sheet;
            Put(sheet,QuickLandscape());
            Put(sheet,QuickThemes(),0,1);
            Put(sheet,QuickOptions(),0,2);
            Put(sheet,QuickCompanions(),0,4);
            var foot=Put(layout,Columns(-1,34,34,34),0,2);
            var full=Put(foot,ActionButton(LineLabel("打开主面板","apps","Active",13),()=>OpenFromTray(Data.Settings)));
            full.HorizontalAlignment=HorizontalAlignment.Left;full.Padding=new Thickness(2,5,5,5);
            Put(foot,IconButton("themes","主题库",()=>OpenFromTray(Data.Navigate,Library)),1);
            Put(foot,IconButton("settings","设置",()=>OpenFromTray(Data.Navigate,Options)),2);
            Put(foot,IconButton("exit","退出时令",ExitAll),3);
        }
    }
}
