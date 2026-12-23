using System;
using System.IO;
using System.Linq;
using System.Collections.Generic;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;
using System.Windows.Interop;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;

namespace Shiling {
    partial class Panel {
        public class PetArt {
            public int width {get;set;} public int height {get;set;}
            public int columns {get;set;} public int rate {get;set;}
            public Clip[] frames {get;set;}
            public class Clip {
                public int w {get;set;} public int h {get;set;}
                public int x {get;set;} public int y {get;set;} public int count {get;set;}
                public string key {get;set;} public string label {get;set;} public string group {get;set;}
            }
        }
        static PetArt art;
        static PetArt CatalogPet {
            get{return art??(art=new JavaScriptSerializer().Deserialize<PetArt>(Data.Read("companion")));}
        }
        static string SpritesFolder {
            get {
#if QA
                return System.IO.Path.GetFullPath(@"build\friend\sprites");
#else
                return System.IO.Path.Combine(Data.Root,@"网页扩展\sprites");
#endif
            }
        }
        static readonly int[] PetSizes={93,124,186,248,310};
        static readonly int[] PetFonts={13,15,17,20,22};
        static readonly string[] PetTabs={"陪伴","动作","对话","提醒","模型","手记"};
        static readonly string[] PetGroups={"日常","表情","玩耍","工作","节令","进食","表演"};
        static int PickIndex(int[] values,int chosen,int alt=1){int n=Array.IndexOf(values,chosen);return n<0?alt:n;}
        static int PetSize {get{return PetSizes[PickIndex(PetSizes,Data.Number("buddySize",124))];}}
        static int PetFont {get{return PetFonts[PickIndex(PetFonts,Data.Number("buddyFont",15))];}}
        static bool PetOn {get{return Data.Flag("buddy",false);}}
        CheckBox buddyMaster;
        int friendTab=0,actionGroup=0,demoAction=0,petFrame;
        readonly DispatcherTimer animation=new DispatcherTimer(DispatcherPriority.Background);
        Image petActor;
        TextBlock petCaption;
        BitmapImage film;
        int filmID=-1;

        void SetupFriend(){
            animation.Interval=TimeSpan.FromMilliseconds(1000.0/CatalogPet.rate);
            animation.Tick+=delegate{StepPet();};
        }
        void StartPreview(){
            animation.Stop();
            if(!qa&&IsActive&&WindowState!=WindowState.Minimized&&petActor!=null&&film!=null&&
                Data.Number("fps",30)!=0&&SystemParameters.ClientAreaAnimation)animation.Start();
        }
        void LeavePreview(){
            animation.Stop();petActor=null;petCaption=null;
            if(page!=Friend||friendTab>1){film=null;filmID=-1;}
        }
        void StepPet(){
            if(petActor==null||film==null||filmID<0)return;
            var cp=CatalogPet.frames[filmID];
            var index=petFrame%cp.count;petFrame=(index+1)%cp.count;
            petActor.Source=new CroppedBitmap(film,new Int32Rect(index%CatalogPet.columns*cp.w,index/CatalogPet.columns*cp.h,cp.w,cp.h));
        }
        static BitmapSource portraitSource;
        static FrameworkElement BuddyPortrait(){
            if(portraitSource==null){
                try{
                    var cp=CatalogPet.frames[0];
                    using(var input=File.OpenRead(System.IO.Path.Combine(SpritesFolder,cp.key+".png"))){
                        var img=new BitmapImage();
                        img.BeginInit();img.StreamSource=input;img.CacheOption=BitmapCacheOption.OnLoad;
                        img.SourceRect=new Int32Rect(0,0,cp.w,cp.h);img.DecodePixelWidth=72;img.EndInit();img.Freeze();
                        portraitSource=img;
                    }
                }catch(Exception){return Glyph("friend","Active",24);}
            }
            var face=new Image{Source=portraitSource,Height=34,Stretch=Stretch.Uniform};
            RenderOptions.SetBitmapScalingMode(face,BitmapScalingMode.HighQuality);
            return face;
        }
        void PreviewPet(int id){
            if(petActor==null)return;
            var cp=CatalogPet.frames[id];
            try{
                if(film==null||filmID!=id){
                    var img=new BitmapImage();
                    using(var input=File.OpenRead(System.IO.Path.Combine(SpritesFolder,cp.key+".png"))){
                        img.BeginInit();img.StreamSource=input;img.CacheOption=BitmapCacheOption.OnLoad;img.EndInit();img.Freeze();
                    }
                    film=img;filmID=id;
                }
                double f=PetSize/(double)CatalogPet.width;
                petActor.Width=cp.w*f;petActor.Height=cp.h*f;
                Canvas.SetLeft(petActor,PetSize*.5+(cp.x-CatalogPet.width*.5)*f);
                Canvas.SetBottom(petActor,(149-cp.h-cp.y)*f);
                petFrame=0;StepPet();StartPreview();
            }catch(Exception){film=null;filmID=-1;petCaption.Text="请保留网页扩展内的 sprites 文件夹";}
        }
        void FriendTo(int id){
            friendTab=id;
            if(page!=Friend)page=Friend;
            Build();
        }
        IntPtr BuddyHook(IntPtr hwnd,int msg,IntPtr w,IntPtr l,ref bool handled){
            if(msg==Data.Navigate&&!quick&&w.ToInt64()>=Home&&w.ToInt64()<=Friend){
                handled=true;
                Dispatcher.BeginInvoke(new Action(()=>{Data.Load();Go(w.ToInt32());Activate();}));
            }else if(msg==Data.Friend&&!quick){
                handled=true;
                Dispatcher.BeginInvoke(new Action(()=>{
                    Data.Load();FriendTo(w.ToInt32()==1?2:w.ToInt32()==2?5:0);Activate();
                }));
            }
            return IntPtr.Zero;
        }
        void Perform(int action){
            if(!PetOn||Data.Flag("paused",false)){Say("已在这里预览。开启桌面动效和伙伴后也会同步表演");return;}
            if(!Data.Tell(Data.Perform,action)&&!qa)Say("请从时令托盘打开伙伴");
        }
        void FriendPage(){
            var head=Put(body,MarginOf(Columns(-1,0),0,0,0,14));
            Put(head,Segment(PetTabs,friendTab,FriendTo));
            buddyMaster=Put(head,Switch("显示小鲸","显示桌面伙伴",PetOn,on=>{
                if(Save("buddy",on?1:0)){
                    if(friendTab<2)Build(true);
                    if(on&&Data.Flag("paused",false))Say("桌面动效已暂停。请打开右上角的总开关");
                }
            }),1);
            if(friendTab==2){ChatPage();return;}
            if(friendTab==3){ReminderPage();return;}
            if(friendTab==4){ModelPage();return;}
            if(friendTab==5){JournalPage();return;}
            bool gallery=friendTab==1;
            var backdrop=Put(body,new Border{CornerRadius=new CornerRadius(15),Background=ViewBrush(Data.Themes[28],dark),
                Height=Math.Max(167,PetSize*.53+78),ClipToBounds=true});
            var scene=Columns(-1,Math.Max(244,PetSize+17));backdrop.Child=scene;
            var copy=Put(scene,MarginOf(Stack(),24,0,0,0));copy.VerticalAlignment=VerticalAlignment.Center;
            string ink=dark?"F7FAFF":"142F43",small=dark?"F1F5FF":"25465A";
            bool nap=Data.Flag("buddySleep",false);
            Put(copy,Label(gallery?CatalogPet.frames[demoAction].label:"小鲸",26,ink,650));
            Put(copy,MarginOf(Body(gallery?"点一个动作，看看小鲸会怎么做。":"轻点打招呼，双击聊天。右键可以换动作。",13,small),0,4));
            var tools=Put(copy,MarginOf(Stack(true),0,13));
            if(gallery){
                Put(tools,ActionButton(LineLabel("再演一次","replay","OnAccent"),()=>{PreviewPet(demoAction);Perform(demoAction);},"","primary"));
            }else{
                Put(tools,ActionButton("和我聊聊",()=>FriendTo(2),"","primary"));
                Put(tools,MarginOf(ActionButton(nap?"叫醒小鲸":"休息一会儿",()=>{if(Save("buddySleep",nap?0:1))Build(true);},"","outline"),9));
            }
            var anchor=Put(scene,Stack(),1);
            anchor.VerticalAlignment=VerticalAlignment.Bottom;anchor.Margin=Pad(0,0,17,18);
            petCaption=Label(gallery?"看好了哦。":nap?"晚安。":"我在这儿，慢慢来。",PetFont,dark?"F1F6FF":"182943",500);
            petCaption.TextWrapping=TextWrapping.Wrap;
            var words=Put(anchor,Box(petCaption,dark?"1C273D":"FFFDFEFF",11,dark?"495B7C":"D6E1F1"));
            words.HorizontalAlignment=HorizontalAlignment.Center;words.Padding=new Thickness(12,7,12,7);
            var actorBox=Put(anchor,new Canvas{Width=PetSize,Height=PetSize*.47,Margin=Pad(0,4)});
            actorBox.HorizontalAlignment=HorizontalAlignment.Center;
            petActor=Put(actorBox,new Image{Stretch=Stretch.Fill,Cursor=Cursors.Hand});
            RenderOptions.SetBitmapScalingMode(petActor,BitmapScalingMode.HighQuality);
            petActor.MouseLeftButtonUp+=delegate{PreviewPet(gallery?demoAction:1);Perform(gallery?demoAction:1);};
            PreviewPet(gallery?demoAction:nap?3:0);
            if(gallery){ActionPage();return;}

            Subhead("大小与位置",16);
            var group=Group();
            Item(group,"伙伴大小","默认 100%，只改变角色。",Segment(new[]{"75%","100%","150%","200%","250%"},
                PickIndex(PetSizes,PetSize),i=>{if(Save("buddySize",PetSizes[i]))Build(true);}));
            Item(group,"气泡字号","随系统缩放，长句会自动换行。",Segment(PetFonts.Select(a=>a.ToString()).ToArray(),
                PickIndex(PetFonts,PetFont),i=>{if(Save("buddyFont",PetFonts[i]))Build(true);}));
            var pos=Data.Number("buddyPlace",0);
            Item(group,"停留位置",pos==0?"找不到输入框时，在桌面右下角等你。":pos==1?"轻放或甩出，停稳后记住落点。":"离开输入框后自动隐藏。",
                Segment(new[]{"自动跟随","停在桌面","仅输入框"},pos,i=>{
                    if(Save("buddyPlace",i,"buddyX",null,"buddyY",null))Build(true);
                }));
            if(pos!=1)Item(group,"输入框一侧","中间留给工作状态。",Segment(new[]{"左侧","右侧"},
                Data.Number("buddySide",81)<50?0:1,i=>{if(Save("buddySide",i==0?19:81))Build(true);}));
            else Item(group,"位置复原","将小鲸放回主屏幕右下角。",ActionButton("回到角落",()=>{
                if(Save("buddyX",null,"buddyY",null))Say("已恢复默认位置");},"","outline"));
            Setting(group,"自由漫游","偶尔走一小段。慢拖可轻放，快速甩出会弹跳。","buddyRoam");
            Item(group,"浏览器里只显示网页伙伴","使用 Chrome 或 Edge 时隐藏桌面上的小鲸。请先在扩展「伙伴」里开启。",
                Switch("","浏览器让位",Data.Flag("buddyBrowser",false),v=>Save("buddyBrowser",v?1:0)));
            Setting(group,"季节小动物","关掉后小鲸可以独享窗沿，牧场里的小兔会保留。","visitors");
            Put(body,MarginOf(Body("角色动画来自 PC2005-cloud / dsh-pet。形象采用 CC BY-NC-SA 4.0，仅限非商业使用。",12,"Mute"),1,10));
        }
        void ActionPage(){
            var head=Put(body,MarginOf(Columns(-1,0),0,18,0,11));
            Put(head,Label("动作库   "+CatalogPet.frames.Length,16,"Ink",600));
            Put(head,Choice("动作分类",PetGroups,actionGroup,i=>{actionGroup=i;
                demoAction=Array.FindIndex(CatalogPet.frames,a=>a.group==PetGroups[i]);Build(true);},115),1);
            var list=Put(body,new System.Windows.Controls.Primitives.UniformGrid{Columns=4,Margin=Pad(-4,0,-4)});
            for(int i=0;i<CatalogPet.frames.Length;i++){
                int k=i;var cp=CatalogPet.frames[i];if(cp.group!=PetGroups[actionGroup])continue;
                var b=Put(list,ActionButton(cp.label,()=>{demoAction=k;Build(true);Perform(k);},cp.label,k==demoAction?"active":"outline"));
                b.Height=38;b.Margin=new Thickness(4);b.Padding=Pad(4,0,4);
            }
        }
        static Style FieldStyle {get{return (Style)Application.Current.Resources["Field"];}}
        TextBox BuddyField(string title,string value,int limit,double width=0,bool multi=false,string hint=null){
            var input=new TextBox{Style=FieldStyle,AcceptsReturn=multi,
                TextWrapping=multi?TextWrapping.Wrap:TextWrapping.NoWrap,MaxLength=limit,
                VerticalContentAlignment=multi?VerticalAlignment.Top:VerticalAlignment.Center,
                CaretBrush=Ink("Active"),Text=value,
                VerticalScrollBarVisibility=multi?ScrollBarVisibility.Auto:ScrollBarVisibility.Hidden};
            if(!multi)input.Height=36;
            if(width>0)input.Width=width;
            input.Tag=String.IsNullOrEmpty(value)?hint??title:null;
            input.TextChanged+=delegate{input.Tag=input.Text.Length==0?hint??title:null;};
            TitleOf(input,title);return input;
        }
        void ReminderPage(){
            var group=Group();
            Setting(group,"主动说话","默认用本地短句。锁屏、休息或暂停时不主动打扰。","buddyVoice");
            bool automatic=Data.Flag("buddyAuto",false);
            int[] intervals=automatic?new[]{15,30,60,120}:new[]{5,10,15,30,60,120};
            Item(group,"说话间隔","输入时稍等一会儿再开口。",
                Choice("说话间隔",intervals.Select(v=>v+" 分钟").ToArray(),PickIndex(intervals,Data.Number("buddyTalk",15),automatic?0:2),
                    i=>Save("buddyTalk",intervals[i])));
            int[] rest={0,20,30,45,60,90,120};
            Item(group,"休息提醒","定时起身、喝水、看看远处。",Choice("休息提醒",rest.Select(v=>v==0?"关闭":v+" 分钟").ToArray(),
                PickIndex(rest,Data.Number("buddyRest",0),0),i=>Save("buddyRest",rest[i])));
            Item(group,"试读气泡","大小和字号可以在「陪伴」里分别调节。",ActionButton("读一句",()=>Perform(120),"","outline"));
            Subhead("每日提醒",17);
            var form=Group();
            int alarm=Data.Number("buddyAlarm",-1);
            int t=alarm<0?18*60:alarm;
            var at=BuddyField("24 小时时间",String.Format("{0:00}:{1:00}",t/60,t%60),5,94,false,"时:分");
            at.TextAlignment=TextAlignment.Center;
            Item(form,"本地时间","按 24 小时制填写，例如 18:30。",at);
            var caption=Put(form,MarginOf(Columns(-1,0),0,0,0,7));
            Put(caption,Label("提醒内容",14,"Ink",500));
            var count=Put(caption,Label("",12,"Mute"),1);
            var memo=Put(form,MarginOf(BuddyField("提醒内容",Data.Get("buddyMemo","起来活动一下，给自己倒杯水。"),80,0,false,"写下一句给自己的提醒"),0,0,0,12));
            count.Text=memo.Text.Length+" / 80";
            memo.TextChanged+=delegate{count.Text=memo.Text.Length+" / 80";};
            var row=Put(form,MarginOf(Columns(-1,0,0),0,0,0,14));
            Put(row,Body(alarm<0?"还没设置提醒":"每天 "+at.Text+" 用气泡提醒",13,"Second"));
            if(alarm>=0)Put(row,MarginOf(ActionButton("关闭提醒",()=>{if(Save("buddyAlarm",null))Build(true);},"","outline"),0,0,9),1);
            Put(row,ActionButton("保存提醒",()=>{
                TimeSpan next;
                if(!TimeSpan.TryParseExact(at.Text.Trim(),new[]{@"h\:mm",@"hh\:mm"},System.Globalization.CultureInfo.InvariantCulture,out next)||next.TotalMinutes>=1440){
                    Say("请输入有效时间，例如 18:30");return;}
                string msg=memo.Text.Trim();
                if(msg.Length==0||msg.Any(Char.IsControl)){Say("请填写一行提醒内容");return;}
                if(Save("buddyAlarm",(int)next.TotalMinutes,"buddyMemo",msg)){Build(true);Say("已保存每日提醒");}
            },"","primary"),2);
            Put(body,MarginOf(Body("提醒只在小鲸醒着、桌面动效开启且能看见它时出现。内容保存在本机设置文件里。",12,"Mute"),0,10));
        }
    }
}
