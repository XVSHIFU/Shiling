using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Input;
using System.Windows.Shapes;
using System.Runtime.InteropServices;
using System.Diagnostics;

namespace Shiling {
    partial class Panel {
        [DllImport("Scene.dll",CallingConvention=CallingConvention.Cdecl)] static extern IntPtr PaintFrame(int w,int h,float dpi,int air,int theme,float r,float t,float density,float level,float mx,float my,int flags,uint rgb);
        [DllImport("Scene.dll",CallingConvention=CallingConvention.Cdecl)] static extern void Touch(float x,float t,float force);
        [DllImport("Scene.dll",CallingConvention=CallingConvention.Cdecl)] static extern void ResetScene();
        [DllImport("Scene.dll",CallingConvention=CallingConvention.Cdecl)] static extern void HabitatFrame(float clock,float age,float fed,int seed,int prop,int reverse);
        Image frame;
        TextBox previewField;
        TextBlock heroName,heroSeal,heroDate,heroNote;
        Border scene;
        Button previewCtrl,dayCtrl,autoButton,phraseCtrl;
        float storyTime=7.2f;
        long quietUntil;
        bool FarmScene {get{return page==Farm||(!axisDragging&&Data.Flag("pasture",false));}}
        Grid canvas;
        Border field;
        bool still,axisDragging;
        bool? previewDark;
        bool Night {get{return previewDark??(FarmScene?DateTime.Now.Hour>=19||DateTime.Now.Hour<6:dark);}}
        int visibleTheme,axisStart;
        float seconds=7,pointer=-1,impact=-2;
        long then;
        Stopwatch watch=Stopwatch.StartNew();
        WriteableBitmap surface;
        int frameRate;
        string sample="";
        double Density,Speed,Level,OpacityFactor;
        static int Season(Theme t){
            if(t.Id<28)return t.Id>23?t.Id-24:t.Id/6;
            if(t.Id==28)return 1;
            return new[]{3,0,0,0,1,1,2,2,2,3,0,3}[t.Id-29];
        }
        static ImageBrush ViewBrush(Theme t,bool dark,bool garden=false){
            int id=!garden&&t.Kind=="moon"?(dark?9:8):Season(t)+(dark?4:0);
            return new ImageBrush(Asset("view"+id)){Stretch=Stretch.UniformToFill,
                AlignmentX=AlignmentX.Center,AlignmentY=AlignmentY.Top};
        }
        static BitmapSource Snapshot(int id,int w,int h,int air,float scale,float t,float radius=15){
            HabitatFrame(0,0,-1,0,0,0);
            int flags=4|(Data.Flag("corners")?1:0)|(Data.Flag("visitors")?0:8);
            var ptr=PaintFrame(w,h,scale,air,id,radius,t,1,1,-200,-200,flags,UInt32.MaxValue);
            if(ptr==IntPtr.Zero)return null;
            var key=BitmapSource.Create(w,h,96*scale,96*scale,PixelFormats.Pbgra32,null,ptr,4*w*h,4*w);
            key.Freeze();return key;
        }
        static FrameworkElement SmallSymbol(Theme t){
            var g=new Grid{Width=29,Height=23};
            string[] forms={"M12 12C1 13 2 1 12 9C21 1 23 12 12 12C21 23 7 23 12 12C1 21 1 10 12 12Z",
                "M11 3Q12 11 20 11Q12 12 11 20Q10 12 2 11Q10 10 11 3Z M19 3V8M16.5 5.5H21.5",
                "M4 19C4 5 11 8 20 3C20 17 13 20 4 19L14 10",null,
                "M3 14A6 6 0 1 0 15 14A6 6 0 1 0 3 14 M14 6A3 3 0 1 0 20 6A3 3 0 1 0 14 6"};
            int i=t.Id-24;
            var art=i==3?Glyph("snow",t.Ink,21):new Viewbox{Width=19,Height=19,Child=new System.Windows.Shapes.Path{
                Data=Geometry.Parse(forms[i]),Stroke=Ink(t.Ink),StrokeThickness=1.6,StrokeLineJoin=PenLineJoin.Round}};
            Put(g,art);return g;
        }
        void HomePage(){
            visibleTheme=Data.Current;
            Density=Data.Number("density",100);Speed=Data.Number("speed",100);
            Level=Data.Number("level",100);OpacityFactor=Data.Number("opacity",100);
            frameRate=SystemParameters.ClientAreaAnimation?Data.Number("fps",30):0;
            canvas=new Grid{Height=286};
            canvas.SizeChanged+=delegate{
                if(canvas!=null)canvas.Height=Math.Max(273,Math.Min(322,canvas.ActualWidth*.37));
            };
            scene=Put(body,new Border{Child=canvas,CornerRadius=new CornerRadius(15)});
            var top=Put(canvas,Stack());
            top.VerticalAlignment=VerticalAlignment.Top;top.Margin=Pad(28,21);
            var header=Put(top,Stack(true));
            heroName=Put(header,Label("",36,"Ink",650));
            heroName.FontFamily=new FontFamily("华文中宋, STZhongsong, SimSun, Microsoft YaHei UI");
            heroSeal=Label("",12,"FFFFFF",500);
            var seal=Put(header,MarginOf(Box(heroSeal,"BC503B",4),10,5));seal.Padding=new Thickness(4,2,4,2);
            seal.VerticalAlignment=VerticalAlignment.Top;
            heroDate=Put(header,MarginOf(Label("",13),14,9));
            heroNote=Put(top,MarginOf(Label("",13),1,9));
            var tools=Put(canvas,Stack(true));tools.HorizontalAlignment=HorizontalAlignment.Right;
            tools.VerticalAlignment=VerticalAlignment.Top;tools.Margin=Pad(0,15,15);
            phraseCtrl=Put(tools,MarginOf(ActionButton(null,Replay,"在预览里立即演一段"),0,0,6));
            phraseCtrl.Height=31;
            previewCtrl=Put(tools,IconButton("pause","暂停预览",()=>{
                still=!still;PaintHeader();SetClock();
            }));
            dayCtrl=Put(tools,MarginOf(IconButton("moon","切换预览明暗",()=>{
                previewDark=!Night;PaintHeader();Draw();
            }),6));
            var plate=Put(canvas,new Grid{VerticalAlignment=VerticalAlignment.Bottom,Margin=Pad(56,0,56,31),Height=200});
            var entry=Rows(-1,29);
            field=Put(plate,Box(entry,"Paper",19,"Line"));field.Height=90;
            field.VerticalAlignment=VerticalAlignment.Bottom;
            field.Padding=new Thickness(17,9,14,10);
            field.Effect=new System.Windows.Media.Effects.DropShadowEffect{BlurRadius=17,ShadowDepth=3,Direction=270,Opacity=.12,Color=Color.FromRgb(20,41,54)};
            var hint=Put(entry,Label("在这里试写，只作预览",14,"Mute"));
            hint.Margin=Pad(2,2);hint.VerticalAlignment=VerticalAlignment.Top;
            hint.Visibility=sample==""?Visibility.Visible:Visibility.Hidden;
            hint.IsHitTestVisible=false;
            var input=previewField=Put(entry,new TextBox{Background=Brushes.Transparent,BorderThickness=new Thickness(0),Text=sample,
                FocusVisualStyle=null,FontSize=14,MaxLength=500,VerticalContentAlignment=VerticalAlignment.Top,Padding=Pad(0,2),
                AcceptsReturn=true,TextWrapping=TextWrapping.Wrap,VerticalScrollBarVisibility=ScrollBarVisibility.Hidden});
            TitleOf(input,"本地试写，内容不会发送或保存");
            input.TextChanged+=delegate{sample=input.Text;quietUntil=watch.ElapsedMilliseconds+1400;hint.Visibility=sample==""?Visibility.Visible:Visibility.Hidden;};
            var toolbar=Put(entry,Columns(-1,0),0,1);
            var action=Put(toolbar,ActionButton(null,()=>{if(page==Farm)Feed();else Go(FarmScene?Farm:Library);}));
            action.HorizontalAlignment=HorizontalAlignment.Left;action.Padding=Pad(2,4,5,4);
            var erase=Put(toolbar,IconButton("clear","清空试写",()=>{input.Clear();input.Focus();},28),1);
            frame=Put(plate,new Image{Stretch=Stretch.Fill,Margin=Pad(-12,0,-12,-16),IsHitTestVisible=false,SnapsToDevicePixels=true});
            var mask=new LinearGradientBrush{StartPoint=new Point(0,0),EndPoint=new Point(0,1)};
            mask.GradientStops.Add(new GradientStop(Colors.Transparent,.06));
            mask.GradientStops.Add(new GradientStop(Colors.White,.308));
            frame.OpacityMask=mask;
            plate.SizeChanged+=delegate{Draw();};
            input.GotKeyboardFocus+=delegate{field.BorderBrush=Ink("Accent");};
            input.LostKeyboardFocus+=delegate{field.BorderBrush=Hex(Night?"52636F":"D3DFE2");};
            RefreshHero(Data.Current);
            // Text and controls retain native focus behavior under the transparent motion layer.
            if(page==Farm)return;
            AxisSection();
            AjustSection();
        }
        void PaintHeader(){
            var t=Data.Themes[visibleTheme];
            scene.Background=ViewBrush(t,Night,FarmScene);
            heroName.Text=t.Name;heroSeal.Text=t.Season;heroDate.Text=Data.DateOf(t);heroNote.Text=Describe(t);
            if(FarmScene){
                heroName.Text="窗沿牧场";heroSeal.Text="田";heroDate.Text=t.Name;
                heroNote.Text=GrowthNote();
                lastGrowth=Stage();lastNight=Night;
            }
            heroName.Foreground=Hex(Night?"F2F7FA":"172F35");heroNote.Foreground=heroDate.Foreground=Hex(Night?"DAE5E9":"3B535B");
            field.Background=Hex(Night?"233039":"FEFFFF");field.BorderBrush=Hex(Night?"52636F":"D3DFE2");
            previewField.Foreground=Hex(Night?"F5FAFF":"1B3037");previewField.CaretBrush=previewField.Foreground;
            var stack=(Grid)field.Child;var hint=(TextBlock)stack.Children[0];
            hint.Foreground=Hex(Night?"B6C4CA":"63767E");
            var toolbar=(Grid)stack.Children[2];
            string accent=skin==2?(Night?"FFAB83":"A23052"):skin==3?(Night?"8BE2CE":"09665E"):(Night?"8DBAFF":"164FB7");
            ((Button)toolbar.Children[0]).Content=LineLabel(page==Farm?"喂小兔":FarmScene?"打理牧场":"换个主题",FarmScene?"farm":"themes",accent,12);
            ((Button)toolbar.Children[1]).Content=Glyph("clear",Night?"BCCBD2":"5A7078",16);
            string ink=Night?"F2F7FA":"294959";
            dayCtrl.Content=Glyph(Night?"sun":"moon",ink,17);
            previewCtrl.Content=Glyph(still?"play":"pause",ink,17);
            phraseCtrl.Content=LineLabel("演一段","replay",ink,12);
            phraseCtrl.Background=previewCtrl.Background=dayCtrl.Background=Hex(Night?"BC253844":"D9FFFFFF");
            phraseCtrl.Visibility=frameRate>0&&(FarmScene||HasPhrase(t))?Visibility.Visible:Visibility.Collapsed;
            previewCtrl.Visibility=frameRate>0?Visibility.Visible:Visibility.Collapsed;
            TitleOf(previewCtrl,still?"继续预览":"暂停预览");previewCtrl.ToolTip=still?"继续预览":"暂停预览";
        }
        void RefreshHero(int id){
            visibleTheme=id;seconds=storyTime=7.2f;impact=-1;pointer=-1;ResetScene();
            PaintHeader();Draw();
        }
        static bool HasPhrase(Theme t){
            if(t.Kind=="rain"||t.Kind=="moon"||t.Kind=="firefly")return Data.Flag("corners")||Data.Flag("visitors");
            if(t.Kind=="snow"||t.Kind=="lanternsnow")return Data.Flag("visitors");
            return Data.Flag("corners")&&(t.Id>=29||t.Kind=="petal"||t.Kind=="maple"||t.Kind=="leaf");
        }
        static string Describe(Theme t){
            if(t.Id>=29&&!Data.Flag("corners")&&t.Kind!="moon")
                return "已关闭节日边角，保留空中的动效";
            if(Data.Flag("visitors"))return t.Description;
            switch(t.Kind){
                case "rain":return Data.Flag("corners")?"一滴雨绕过屋檐，落到水里":"细雨落在输入框上沿";
                case "snow":return "雪花在上沿慢慢积成一道白边";
                case "lanternsnow":return Data.Flag("corners")?"冬夜雪落，檐边灯火微明":"冬夜雪落，白雪积在窗沿";
                case "firefly":return Data.Flag("corners")?"萤火掠过木板，光点倒映在水里":"流萤在夜色里忽明忽暗";
                case "moon":return Data.Flag("corners")?"桂花落下，水里的月亮碎了又圆":"一轮明月，零星桂花";
                default:return t.Description;
            }
        }
        void Replay(){
            if(frameRate<=0)return;
            storyTime=9;quietUntil=0;still=false;PaintHeader();Draw();SetClock();
        }
        void SetClock(){
            clock.Stop();
            if(qa||frame==null||!IsActive||WindowState==WindowState.Minimized)return;
            if(still||frameRate<=0){
                if(!FarmScene)return;
                RefreshGrowth(true);
                clock.Interval=TimeSpan.FromSeconds(15);
            }else{
                then=watch.ElapsedMilliseconds;clock.Interval=TimeSpan.FromMilliseconds(1000.0/Math.Min(60,frameRate)-.5);
            }
            clock.Start();
        }
        void Animate(){
            RefreshGrowth();
            if(still||frameRate<=0)return;
            var now=watch.ElapsedMilliseconds;
            float dt=Math.Min(100,now-then)*.001f;then=now;
            if(now>=quietUntil)storyTime+=dt;
            seconds+=dt*(float)Speed*.01f*(now<quietUntil?.34f:1);
            Draw();
        }
        void Draw(){
            if(frame==null)return;
            var plate=(Grid)frame.Parent;
            if(plate.ActualWidth<90||plate.ActualHeight<100)return;
            var screen=PresentationSource.FromVisual(this);
            float scale=screen==null?1:(float)screen.CompositionTarget.TransformToDevice.M11;
            int w=(int)Math.Round(plate.ActualWidth*scale)+2*(int)Math.Ceiling(12*scale);
            int h=(int)Math.Round(plate.ActualHeight*scale)+(int)Math.Ceiling(16*scale),air=(int)Math.Round(110*scale);
            if(surface==null||surface.PixelWidth!=w||surface.PixelHeight!=h)
                surface=new WriteableBitmap(w,h,scale*96,scale*96,PixelFormats.Pbgra32,null);
            bool moving=Data.Flag("interactive")&&!still&&frameRate!=0&&!qa;
            var p=moving?Mouse.GetPosition(field):new Point(-500,-500);
            if(!moving||p.X<0||p.X>field.ActualWidth||p.Y<-18||p.Y>16)pointer=-1;
            else{
                float x=(float)p.X,delta=pointer<0?28:Math.Abs(x-pointer);
                if(seconds-impact>.12f&&delta>=5){Touch(x,seconds,Math.Min(1.3f,.42f+delta*.017f));pointer=x;impact=seconds;}
            }
            int flags=(Data.Flag("corners")?1:0)|(moving?2:0)|4|(Data.Flag("visitors")?0:8)|
                (FarmScene?16:0)|(Night?32:0)|(frameRate==0?64:0);
            HabitatFrame(storyTime,FarmScene?AgeHours():0,FeedAge(),Crop,Prop,Data.Flag("reverse",false)?1:0);
            var ptr=PaintFrame(w,h,scale,air,visibleTheme,19,seconds,(float)Density/100,(float)Level/100,
                (float)p.X,(float)p.Y,flags,Data.ColorID());
            if(ptr==IntPtr.Zero)return;
            surface.WritePixels(new Int32Rect(0,0,w,h),ptr,w*h*4,w*4);
            if(frame.Source!=surface)frame.Source=surface;
            frame.Opacity=Math.Max(.2,Math.Min(1,OpacityFactor/100));
        }
    }
}
