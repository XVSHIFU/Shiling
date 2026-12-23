using System;
using System.IO;
using System.Diagnostics;
using System.Linq;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Interop;
using System.Windows.Media;
using System.Windows.Threading;
using System.Windows.Input;
using System.Windows.Shell;
using System.Runtime.InteropServices;
using System.Reflection;

[assembly: AssemblyTitle("时令")]
[assembly: AssemblyDescription("时令 · 桌面动效设置")]
[assembly: AssemblyProduct("时令")]
#if STABLE
[assembly: AssemblyVersion("1.0.0.0")]
[assembly: AssemblyFileVersion("1.0.0.0")]
#else
[assembly: AssemblyVersion("0.0.0.0")]
[assembly: AssemblyFileVersion("0.0.0.0")]
#endif

namespace Shiling {
    partial class Panel : Window {
#if STABLE
        const string Edition="1.0.0";
#else
        const string Edition="开发预览";
#endif
        const int Home=0,Library=1,Apps=2,Options=3,Guide=4,Farm=5,Friend=6;
        readonly string[] headings={"动效预览","主题库","应用","设置","使用说明","窗沿牧场","桌面伙伴"};
        readonly string[] navGlyphs={"preview","themes","apps","settings","help","farm","friend"};
        bool quick,qa,seen;
        int page,libraryGroup,appGroup;
        bool? themeForce;
        DateTime saved;
        int today;
        Grid root;
        ScrollViewer scroll;
        StackPanel body;
        Border toast;
        CheckBox master;
        DispatcherTimer clock=new DispatcherTimer(DispatcherPriority.Background);
        DispatcherTimer toastClock=new DispatcherTimer();
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h,int attr,ref int val,int length);
        void FrameTheme(){
            var handle=new WindowInteropHelper(this).Handle;
            if(handle==IntPtr.Zero)return;
            int value=dark?1:0;DwmSetWindowAttribute(handle,20,ref value,4);
            int corner=2;DwmSetWindowAttribute(handle,33,ref corner,4);
        }
        Panel(bool tray,bool apps=false,bool testing=false,int buddy=-1,int section=-1){
            quick=tray;qa=testing;page=apps?Apps:Home;Title=tray?"时令 · 快捷菜单":"时令";
            if(buddy>=0){page=Friend;friendTab=buddy;}
            if(!quick&&section>=Home&&section<=Friend)page=section;
            SetupFriend();
            FontFamily=new FontFamily("Segoe UI Variable Text, Microsoft YaHei UI, Microsoft YaHei, Segoe UI");
            FontSize=14;Icon=Asset("mark");UseLayoutRounding=true;SnapsToDevicePixels=true;
            TextOptions.SetTextFormattingMode(this,TextFormattingMode.Display);
            TextOptions.SetTextRenderingMode(this,TextRenderingMode.Auto);
            WindowStyle=WindowStyle.None;
            WindowChrome.SetWindowChrome(this,new WindowChrome{CaptionHeight=0,CornerRadius=new CornerRadius(9),
                GlassFrameThickness=new Thickness(0),UseAeroCaptionButtons=false,ResizeBorderThickness=new Thickness(quick?0:5)});
            if(quick){
                ShowInTaskbar=false;Topmost=true;
                ResizeMode=ResizeMode.NoResize;Width=376;Height=477;
                WindowStartupLocation=WindowStartupLocation.Manual;
            }else{
                WindowStartupLocation=WindowStartupLocation.CenterScreen;
                MinWidth=Math.Min(812,SystemParameters.WorkArea.Width);MinHeight=Math.Min(554,SystemParameters.WorkArea.Height);
                Width=Math.Min(1000,SystemParameters.WorkArea.Width-32);Height=Math.Min(722,SystemParameters.WorkArea.Height-30);
                if(qa){Width=1000;Height=722;}
            }
            SourceInitialized+=delegate{FrameTheme();if(quick&&!qa)PlaceMenu();
                if(!quick&&!qa)HwndSource.FromHwnd(new WindowInteropHelper(this).Handle).AddHook(BuddyHook);};
            Activated+=delegate{
                seen=true;
                if((saved!=Stamp()||today!=Data.Today)&&!qa){
                    Data.Load();
                    RefreshPanel();
                }
                SetClock();StartPreview();
            };
            Deactivated+=delegate{clock.Stop();animation.Stop();if(quick&&seen&&!qa)Close();};
            Closed+=delegate{settled=true;if(sending!=null)sending.Cancel();clock.Stop();animation.Stop();toastClock.Stop();};
            StateChanged+=delegate{
                if(!quick&&root!=null)root.Margin=new Thickness(WindowState==WindowState.Maximized?7:0);
                SetClock();StartPreview();
            };
            PreviewKeyDown+=(o,e)=>{
                if(e.Key==Key.Escape&&(!axisDragging||quick)){Close();e.Handled=true;}
                else if(e.Key==Key.Escape&&axisDragging){EndSlide(false);e.Handled=true;}
                else if(!quick&&Keyboard.Modifiers==ModifierKeys.Control&&e.Key>=Key.D1&&e.Key<=Key.D6){
                    Go(new[]{Home,Library,Apps,Options,Farm,Friend}[(int)e.Key-(int)Key.D1]);e.Handled=true;
                }
            };
            clock.Tick+=delegate{Animate();};
            toastClock.Interval=TimeSpan.FromSeconds(2.6);
            toastClock.Tick+=delegate{toastClock.Stop();if(toast!=null)toast.Visibility=Visibility.Collapsed;};
            Build();
        }
        DateTime Stamp(){try{return File.GetLastWriteTimeUtc(Data.Location);}catch{return DateTime.MinValue;}}
        void RefreshPanel(){
            if(page!=Friend||friendTab<2){Build(true);return;}
            // Switches can change from the tray. Keep the current editor, selection
            // and unsaved password in place, and never mirror its contents in state.
            saved=Stamp();today=Data.Today;
            master.IsChecked=!Data.Flag("paused",false);
            buddyMaster.IsChecked=PetOn;
        }
        bool Save(params object[] pairs){
            bool ok=Data.Save(pairs);
            saved=Stamp();today=Data.Today;
            if(!ok){
                MessageBox.Show(this,"请将整个时令文件夹放在有写入权限的位置，再重新尝试。","设置没有保存",MessageBoxButton.OK,MessageBoxImage.Warning);
                Build();
            }
            return ok;
        }
        void Say(string text){
            if(toast==null)return;
            toast.Child=Label(text,13,"FFFFFF");toast.Visibility=Visibility.Visible;
            toastClock.Stop();toastClock.Start();
        }
        void Go(int id){
            page=id;Build();
        }
        void Build(bool retain=false){
            LeavePreview();
            var offset=retain&&scroll!=null?scroll.VerticalOffset:0;
            clock.Stop();frame=null;previewField=null;gardenNote=gardenLabel=null;buddyMaster=null;axisDragging=false;ResetScene();
            Palette(themeForce);FrameTheme();saved=Stamp();today=Data.Today;
            root=new Grid();Content=root;
            if(quick){QuickMenu();if(offset>0)scroll.ScrollToVerticalOffset(offset);return;}
            if(WindowState==WindowState.Maximized)root.Margin=new Thickness(7);
            var layout=Put(root,Columns(168,-1));
            var rail=Rows(78,-1,0);
            Put(layout,new Border{Background=Ink("Side")});
            AmbientLight(layout);
            Put(layout,rail);
            var logo=Put(rail,Stack(true));
            logo.Margin=Pad(22);logo.VerticalAlignment=VerticalAlignment.Center;
            Put(logo,new Image{Source=Asset("mark"),Width=32,Height=32});
            Put(logo,MarginOf(Label("时令",21,"Ink",650),10));
            Drag(logo);
            var nav=Put(rail,MarginOf(Stack(),13,5,13),0,1);
            foreach(int i in new[]{Home,Library,Farm,Friend,Apps,Options})Put(nav,Nav(i));
            var foot=Put(rail,MarginOf(Stack(),13,0,13,17),0,2);
            Put(foot,Nav(Guide));
            Put(foot,Rule(8,11));
            var ver=Put(foot,Columns(-1,0));
            Put(ver,MarginOf(Label(Edition=="开发预览"?Edition:"时令  "+Edition,12,"Mute"),12));
            Put(ver,MarginOf(IconButton("exit","退出时令",ExitAll),0,0,5),1);
            var content=Put(layout,Rows(72,-1),1);
            var title=Put(content,Columns(-1,0,0));
            var drag=Put(title,new Border{Background=Brushes.Transparent,Padding=Pad(30,0),Child=Label(headings[page],22,"Ink",650)});
            Drag(drag);
            master=Put(title,MarginOf(Switch("桌面动效","启用桌面动效",!Data.Flag("paused",false),OnMaster),0,0,20),1);
            var commands=Put(title,Stack(true),2);commands.Margin=Pad(0,0,14);
            Put(commands,IconButton("min","最小化",()=>WindowState=WindowState.Minimized,35,"Second",16));
            Put(commands,IconButton("max","最大化或还原",Maximize,35,"Second",15));
            Put(commands,IconButton("close","关闭面板，保留托盘",Close,35,"Second",16));
            scroll=Put(content,new ScrollViewer{VerticalScrollBarVisibility=ScrollBarVisibility.Auto,
                HorizontalScrollBarVisibility=ScrollBarVisibility.Disabled,Focusable=false,Padding=Pad(30,1,30,24)},0,1);
            body=Stack();body.MaxWidth=1070;scroll.Content=body;
            if(page==Home)HomePage();else if(page==Library)LibraryPage();
            else if(page==Apps)AppsPage();else if(page==Options)SettingsPage();
            else if(page==Farm)FarmPage();else if(page==Friend)FriendPage();else HelpPage();
            toast=Put(root,Box(null,"254343",8));
            toast.Visibility=Visibility.Collapsed;toast.Margin=Pad(158,0,0,24);toast.Padding=new Thickness(17,9,17,9);
            toast.HorizontalAlignment=HorizontalAlignment.Center;toast.VerticalAlignment=VerticalAlignment.Bottom;
            toast.IsHitTestVisible=false;
            if(offset>0)scroll.ScrollToVerticalOffset(offset);
            SetClock();
        }
        Button Nav(int id){
            string key=page==id?"Active":"Second";
            var b=ActionButton(LineLabel(headings[id],navGlyphs[id],key,14),()=>Go(id));
            b.Margin=Pad(0,0,0,5);b.Height=42;b.Padding=Pad(14);
            b.HorizontalContentAlignment=HorizontalAlignment.Left;
            if(id==page){b.Background=Ink("Paper");b.BorderThickness=new Thickness(1);b.BorderBrush=Ink("Line");}
            TitleOf(b,headings[id]);return b;
        }
        void Drag(FrameworkElement element){
            element.MouseLeftButtonDown+=(s,e)=>{
                if(e.ClickCount==2)Maximize();
                else if(e.LeftButton==MouseButtonState.Pressed)DragMove();
            };
        }
        void Maximize(){WindowState=WindowState==WindowState.Maximized?WindowState.Normal:WindowState.Maximized;}
        void OnMaster(bool on){
            if(!Save("paused",on?0:1))return;
            if(quick){Build(true);return;}
            Say(on?"桌面动效已开启":"桌面动效已暂停，面板仍可预览");
        }
        void ExitAll(){Data.Tell(Data.Exit);Close();}
        void PlaceMenu(){
            var point=System.Windows.Forms.Cursor.Position;
            var area=System.Windows.Forms.Screen.FromPoint(point).WorkingArea;
            var src=PresentationSource.FromVisual(this);
            if(src==null)return;
            var t=src.CompositionTarget.TransformFromDevice;
            var a=t.Transform(new Point(area.Left,area.Top));var b=t.Transform(new Point(area.Right,area.Bottom));
            var p=t.Transform(new Point(point.X,point.Y));
            Width=Math.Min(Width,Math.Max(1,b.X-a.X-12));
            Height=Math.Min(Height,Math.Max(1,b.Y-a.Y-12));
            Left=Math.Max(a.X+6,Math.Min(p.X-Width/2,b.X-Width-6));
            Top=Math.Max(a.Y+6,Math.Min(p.Y-Height-8,b.Y-Height-6));
        }
        [STAThread] static int Main(string[] args){
            try{
                // Let Windows negotiate the TLS version even when compiled by the legacy framework compiler.
                System.Net.ServicePointManager.SecurityProtocol=System.Net.SecurityProtocolType.SystemDefault;
                Data.Init();
                if(args.Contains("--murmur"))return Murmur();
                var app=new Application();
#if QA
                if(args.Length>1&&args[0]=="--qa"){Checks.Run(args[1]);return 0;}
#endif
                bool quick=args.Contains("--quick");
                int section=-1;
                foreach(var arg in args)if(arg.StartsWith("--page=",StringComparison.Ordinal)){
                    int n;if(Int32.TryParse(arg.Substring(7),out n)&&n>=Home&&n<=Friend)section=n;
                }
                bool owned;
                using(var guard=new Mutex(true,quick?@"Local\Shiling.Quick.1":@"Local\Shiling.Panel.1",out owned)){
                    if(!owned)return 0;
                    return app.Run(new Panel(quick,args.Contains("--apps"),false,args.Contains("--chat")?2:args.Contains("--journal")?5:args.Contains("--buddy")?0:-1,section));
                }
            }catch(Exception e){
#if QA
                Console.Error.WriteLine(e);return 1;
#else
                MessageBox.Show("请确认完整解压了时令，并保留 runtime 文件夹。\n\n"+e.Message,"时令",MessageBoxButton.OK,MessageBoxImage.Error);return 1;
#endif
            }
        }
    }
}
