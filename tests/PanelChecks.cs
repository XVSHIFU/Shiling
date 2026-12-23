using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Shiling {
    partial class Panel {
        public static class Checks {
            static string dir;
            static void Click(Button b){b.RaiseEvent(new RoutedEventArgs(Button.ClickEvent,b));}
            static string SendPlot(string id,string message,bool rejected=false){
                var start=new System.Diagnostics.ProcessStartInfo(Path.Combine(Data.Root,"runtime",PlotLink.Host),PlotLink.Origin(id)){
                    UseShellExecute=false,CreateNoWindow=true,RedirectStandardInput=true,RedirectStandardOutput=true};
                using(var app=System.Diagnostics.Process.Start(start)){
                    using(var w=new BinaryWriter(app.StandardInput.BaseStream)){
                        var raw=Encoding.UTF8.GetBytes(message.StartsWith("{")?message:"{\"action\":"+message+"}");w.Write(raw.Length);w.Write(raw);
                    }
                    if(!app.WaitForExit(6000)){app.Kill();throw new Exception("link not one shot");}
                    if(rejected){
                        if(app.ExitCode!=2)throw new Exception("unpaired ID");
                        return null;
                    }
                    if(app.ExitCode!=0)throw new Exception("link transfer "+app.ExitCode);
                    using(var r=new BinaryReader(app.StandardOutput.BaseStream)){
                        int length=r.ReadInt32();
                        if(length>190)throw new Exception("unexpected payload");
                        return Encoding.UTF8.GetString(r.ReadBytes(length));
                    }
                }
            }
            static void CheckLink(Panel p){
                string id="abcdefghijklmnopabcdefghijklmnop";
                Directory.CreateDirectory(Path.Combine(Data.Root,"runtime"));
                File.Copy(@"tmp\GardenLinkQA.exe",Path.Combine(Data.Root,"runtime",PlotLink.Host));
                // No writes to the real registry or to a running desktop instance under QA.
                if(PlotLink.Valid(id+"!")||PlotLink.Valid("abcd")||PlotLink.Valid(id+"\n"))throw new Exception("host ID grammar");
                SendPlot(id,"\"read\"",true);
                LinkPreferences.Pair(id);
                if(LinkPreferences.Linked()!=id)throw new Exception("pair link");
                SendPlot(new string('a',32),"\"read\"",true);
                string before=File.ReadAllText(Data.Location);
                if(!SendPlot(id,"{\"action\":\"seed1\",\"extra\":1}").Contains("error")||
                    !SendPlot(id,"{\"action\":42}").Contains("error")||
                    !SendPlot(id,"\"read\"").Contains("\"crop\":2")||!SendPlot(id,"\"prop4\"").Contains("error")||
                    !SendPlot(id,"\"theme\"").Contains("error")||!SendPlot(id,"\"seed9\"").Contains("error")||
                    File.ReadAllText(Data.Location)!=before)throw new Exception("read-only link");
                if(!SendPlot(id,"\"chat\"").Contains("\"opened\":false")||!SendPlot(id,"\"seed2/\"").Contains("error"))
                    throw new Exception("unexpected chat command");
                var style=SendPlot(id,"\"style\"");
                if(!style.Contains("\"size\":")||style.Contains("crop")||style.Contains("key"))throw new Exception("style whitelist");
                var changed=SendPlot(id,"\"seed1\"");
                if(!changed.Contains("\"crop\":1")||changed.Contains("theme"))throw new Exception("link reply");
                if(!SendPlot(id,"\"prop2\"").Contains("\"prop\":2")||!SendPlot(id,"\"left\"").Contains("\"reverse\":false")||
                    SendPlot(id,"\"feed\"").Contains("\"fed\":0"))throw new Exception("link controls");
                var after=SendPlot(id,"\"read\"");
                if(after!=SendPlot(id,"\"begin\""))throw new Exception("overwrote existing crop");
                LinkPreferences.Unpair();
                if(LinkPreferences.Linked()!=""||File.Exists(PlotLink.FileName))throw new Exception("unpair");
                SendPlot(id,"\"read\"",true);
                Data.Load();
                if(Crop!=1||Prop!=2||Data.Flag("reverse")||Elapsed("fed")<0)throw new Exception("reload crop");
                p.pairing=true;p.Go(Farm);Capture(p,"link-before-scroll");
                p.scroll.ScrollToEnd();p.root.UpdateLayout();Capture(p,"link");p.pairing=false;
                Console.WriteLine("Farm ID, isolated stdio and split profiles OK");
            }
            static void Verify(Panel p){
                p.themeForce=false;p.Go(Home);
                Capture(p,"preview-input",1.5);
                var draft="本地测试 text";
                p.previewField.Text=draft;
                Click(p.dayCtrl);
                if(!p.Night||p.previewField.Text!=draft)throw new Exception("preview mode cleared input");
                Click(p.previewCtrl);if(!p.still)throw new Exception("preview pause");
                Click(p.previewCtrl);if(p.still)throw new Exception("preview restart");
                int previous=Data.Current;
                p.axisDragging=true;p.axisStart=previous;
                p.SlideTo(p.ticks.ActualWidth*.5);
                if(p.visibleTheme!=12||Data.Current!=previous)throw new Exception("preview must not write on drag");
                p.EndSlide(false);
                if(p.visibleTheme!=previous)throw new Exception("cancel preview");
                p.axisDragging=true;p.SlideTo(p.ticks.ActualWidth*.33);p.EndSlide(true);
                if(Data.Current!=7||Data.Follow)throw new Exception("release to save selection");
                Click(p.autoButton);if(!Data.Follow)throw new Exception("calendar switch");
                var t=p.Tune("速度","speed",20,200,x=>p.Speed=x);
                var slider=t.Children.OfType<Slider>().Single();
                slider.Value=125;
                if(p.Speed!=125||Data.Number("speed",0)!=125)throw new Exception("slider save");
                Click((Button)p.ticks.Children[20]);
                Data.Load();
                if(Data.Current!=20||File.ReadAllText(Data.Location).Contains(draft))throw new Exception("text isolation");
                if(!Data.Save("exe.custom1","LocalFixture.exe","manual.custom1","100,9900,2800,3800,1",
                   "enabled.custom1",1,"theme.custom1","tide"))throw new Exception("custom host");
                p.appGroup=0;p.Go(Apps);Capture(p,"custom-app");
                if(!Data.Hosts.Any(h=>h.Name=="LocalFixture"))throw new Exception("custom host display");
                if(!Data.Save("exe.custom1",null,"manual.custom1",null,"enabled.custom1",null,"theme.custom1",null))
                    throw new Exception("remove custom host");
                for(int i=0;i<Data.Themes.Count;i++){
                    Data.values["theme"]=Data.Themes[i].Key;
                    p.Go(Home);var size=new Size(1000,722);
                    p.root.Measure(size);p.root.Arrange(new Rect(size));p.root.UpdateLayout();p.Draw();
                    if(p.visibleTheme!=i||p.frame.Source==null)throw new Exception("render "+i);
                }
            }
            static void Capture(Panel p,string name,double scale=1){
                var size=new Size(p.Width,p.Height);
                p.root.Background=p.Background;
                p.root.Measure(size);p.root.Arrange(new Rect(size));p.root.UpdateLayout();p.Draw();
                p.root.Measure(size);p.root.Arrange(new Rect(size));p.root.UpdateLayout();
                if(p.frame!=null&&p.frame.Source==null)throw new Exception("No preview frame");
                var b=new RenderTargetBitmap((int)(size.Width*scale),(int)(size.Height*scale),scale*96,scale*96,PixelFormats.Pbgra32);
                b.Render(p.root);
                var pixel=new byte[4];b.CopyPixels(new Int32Rect(4,4,1,1),pixel,4,0);
                if(pixel[3]==0)throw new Exception("Empty capture");
                var enc=new PngBitmapEncoder();enc.Frames.Add(BitmapFrame.Create(b));
                using(var f=File.Create(Path.Combine(dir,name+".png")))enc.Save(f);
                Console.WriteLine("Rendered "+name);
            }
            static T Find<T>(DependencyObject node,string name) where T:Control {
                var c=node as T;
                if(c!=null&&(System.Windows.Automation.AutomationProperties.GetName(c)==name||
                    c is Button&&((Button)(object)c).Content as string==name))return c;
                for(int i=0;i<VisualTreeHelper.GetChildrenCount(node);i++){
                    var hit=Find<T>(VisualTreeHelper.GetChild(node,i),name);
                    if(hit!=null)return hit;
                }
                return null;
            }
            static void Toggle(Panel p,string name){
                var c=Find<CheckBox>(p.root,name);
                if(c==null)throw new Exception("switch not found "+name);
                c.IsChecked=c.IsChecked!=true;
                c.RaiseEvent(new RoutedEventArgs(CheckBox.ClickEvent,c));
            }
            static void CheckTray(){
                // Start with a new plot in the isolated QA profile regardless of prior form checks.
                if(!Data.Save("theme","snow","buddy",null,"paused",null,"pasture",null,"planted",null,
                   "fed",null,"crop",null,"corners",null,"interactive",null,"visitors",null,"holidays",null))
                    throw new Exception("tray fixture");
                var tray=new Panel(true,false,true);
                tray.themeForce=false;tray.Build();Capture(tray,"tray",1.5);
                if(tray.scroll.ScrollableHeight>0)throw new Exception("tray clipped");
                Toggle(tray,"显示桌面伙伴");Data.Load();
                if(!PetOn)throw new Exception("quick buddy");
                Toggle(tray,"显示窗沿牧场");Data.Load();
                var start=Data.Get("planted");
                if(!tray.FarmScene||Elapsed("planted")<0)throw new Exception("quick planting");
                tray.themeForce=true;tray.Build();Capture(tray,"tray-night",1.5);
                var feed=Find<Button>(tray.root,"喂小兔");
                if(feed==null||!feed.IsEnabled)throw new Exception("quick feed button");
                Click(feed);Data.Load();if(Elapsed("fed")<0)throw new Exception("quick feed");
                Toggle(tray,"启用桌面动效");Data.Load();
                if(!Data.Flag("paused",false))throw new Exception("quick pause");
                tray.Height=382;Capture(tray,"tray-short");
                if(tray.scroll.ScrollableHeight<=0||Find<Button>(tray.root,"喂小兔").IsEnabled)throw new Exception("short tray");
                Click(Find<Button>(tray.root,"初雪"));
                tray.Height=477;Capture(tray,"tray-winter");
                if(Data.Current!=27||Data.Flag("pasture",true)||Data.Flag("paused",true)||Data.Get("planted")!=start)
                    throw new Exception("quick theme changed crop");
                Click(Find<Button>(tray.root,"下一个主题"));tray.root.UpdateLayout();
                if(Data.Current!=28)throw new Exception("quick next");
                Capture(tray,"tray-sea");
                Click(Find<Button>(tray.root,"上一个主题"));Capture(tray,"tray-prev");
                if(Data.Current!=27)throw new Exception("quick previous");
                Click(Find<Button>(tray.root,"跟随节气"));tray.themeForce=false;tray.Build();
                Capture(tray,"tray-follow",1.5);
                if(!Data.Follow)throw new Exception("quick auto");
                foreach(string option in new[]{"边角装饰","鼠标互动","季节小动物","节日优先"})Toggle(tray,option);
                Data.Load();
                foreach(string key in new[]{"corners","interactive","visitors","holidays"})
                    if(Data.Flag(key))throw new Exception("quick option "+key);
                Data.Save("buddy",null,"visitors",null,"interactive",null,"corners",null,"holidays",null);
                tray.Close();
                Console.WriteLine("Tray controls and constrained tray height OK");
            }
            static void CheckFields(Panel p){
                var label="今天天气真好 🌿";
                var model=Find<TextBox>(p.root,"模型名");
                var secret=Find<PasswordBox>(p.root,"API Key");
                if(model==null||secret==null||model.Style!=FieldStyle||secret.Style!=FieldStyle||
                   model.ActualHeight!=secret.ActualHeight||secret.Tag==null)throw new Exception("model fields");
                secret.Password="local-test";if(secret.Tag!=null)throw new Exception("secret hint");
                model.Text="unsaved-model";
                Toggle(p,"显示桌面伙伴");
                if(Find<TextBox>(p.root,"模型名")!=model||model.Text!="unsaved-model")throw new Exception("buddy switch cleared model editor");
                Data.Save("paused",1,"buddy",1);p.RefreshPanel();
                using(var value=secret.SecurePassword){
                    if(p.master.IsChecked!=false||p.buddyMaster.IsChecked!=true||value.Length!=10||
                       Find<PasswordBox>(p.root,"API Key")!=secret)throw new Exception("tray refresh lost the editor");
                }
                Data.Save("paused",0);p.RefreshPanel();
                secret.Clear();if(secret.Tag==null)throw new Exception("secret reset");
                p.themeForce=true;p.FriendTo(4);Capture(p,"model-night");
                p.FriendTo(2);Capture(p,"chat-night");
                var chat=Find<TextBox>(p.root,"和小鲸对话");chat.Text=label;
                if(chat.Style!=FieldStyle||chat.Tag!=null||p.draft!=label)throw new Exception("chat edit");
                p.FriendTo(3);Capture(p,"reminders-night");
                var at=Find<TextBox>(p.root,"24 小时时间");var memo=Find<TextBox>(p.root,"提醒内容");
                if(at.Style!=FieldStyle||memo.Style!=FieldStyle)throw new Exception("reminder style");
                at.Text="25:01";memo.Text=label;Click(Find<Button>(p.root,"保存提醒"));
                if(Data.Number("buddyAlarm",-1)!=-1)throw new Exception("accepted invalid time");
                at.Text="09:32";Click(Find<Button>(p.root,"保存提醒"));Data.Load();
                if(Data.Number("buddyAlarm",-1)!=572||Data.Get("buddyMemo")!=label)throw new Exception("reminder save");
                Data.Save("buddyAlarm",null,"buddyMemo",null);
                p.draft="";p.themeForce=false;
                Console.WriteLine("Chat, model and reminder fields OK");
            }
            static Button CopyButton(DependencyObject node){
                var button=node as Button;
                if(button!=null&&System.Windows.Automation.AutomationProperties.GetName(button)=="复制扩展路径")return button;
                for(int i=0;i<VisualTreeHelper.GetChildrenCount(node);i++){
                    var result=CopyButton(VisualTreeHelper.GetChild(node,i));
                    if(result!=null)return result;
                }
                return null;
            }
            static void VerifyExtensionPath(Panel panel){
                if(Data.Hosts.Count(h=>h.Custom)!=8||Data.Hosts.Count(h=>!h.Custom)!=9||
                   Data.Hosts.Any(h=>h.Key=="pebrel"||h.Key=="terminal"||h.Key=="console"))
                    throw new Exception("unexpected host list");
                string root=Path.Combine(Data.Root,"时令 测试 & (便携版)");
                string folder=Path.Combine(root,"网页扩展"), value=null;
                Directory.CreateDirectory(folder);
                var message=CopyExtensionFolder(root,s=>value=s);
                if(value!=null||!message.Contains("找不到"))throw new Exception("missing extension");
                File.WriteAllText(Path.Combine(folder,"manifest.json"),"{}");
                message=CopyExtensionFolder(root,s=>value=s);
                if(value!=folder||!message.Contains("已复制"))throw new Exception("folder path");
                message=CopyExtensionFolder(root,s=>{throw new System.Runtime.InteropServices.COMException();});
                if(!message.Contains("剪贴板"))throw new Exception("clipboard busy");
                string moved=Path.Combine(Data.Root,"新 目录");
                Directory.Move(root,moved);
                if(!CopyExtensionFolder(moved,s=>value=s).Contains("已复制")||value!=Path.Combine(moved,"网页扩展"))
                    throw new Exception("moved folder");
                // Use a private Unicode data object so running tests never alters the user's clipboard.
                var button=CopyButton(panel.root);
                if(button==null)throw new Exception("missing copy button");
                var data=new DataObject();
                var prior=Data.Root;
                try{
                    Data.Root=moved;
                    panel.writeClipboard=s=>data.SetText(s,TextDataFormat.UnicodeText);
                    Click(button);
                    if(data.GetText(TextDataFormat.UnicodeText)!=Path.Combine(moved,"网页扩展")||
                       panel.toast.Visibility!=Visibility.Visible)throw new Exception("copy button did not produce the extension path");
                }finally{Data.Root=prior;}
                Capture(panel,"web-copied");
            }
            public static void Run(string directory){
                dir=directory;Directory.CreateDirectory(directory);
                Data.Root=Path.GetFullPath(Path.Combine("tmp","qa-panel",Guid.NewGuid().ToString("N")));Directory.CreateDirectory(Data.Root);
                Data.values.Clear();
                var p=new Panel(false,false,true);
                p.themeForce=false;p.Build();Capture(p,"panel");
                Data.values["theme"]="snow";p.Build();Capture(p,"snow");
                p.themeForce=true;p.Build();Capture(p,"night");
                Data.values["theme"]="sakura";p.themeForce=false;p.Build();Capture(p,"spring");
                p.Width=815;p.Height=560;p.Build();Capture(p,"compact");
                p.Width=1000;p.Height=722;
                p.Go(Library);Capture(p,"themes");
                p.libraryGroup=2;p.Build();Capture(p,"festivals");
                p.libraryGroup=3;p.Build();Capture(p,"stories");
                p.Width=812;p.Height=554;p.themeForce=true;p.Build();Capture(p,"stories-compact");
                p.Width=1000;p.Height=722;p.themeForce=false;
                p.Go(Apps);Capture(p,"apps");
                p.appGroup=1;p.Build();Capture(p,"web");
                VerifyExtensionPath(p);
                p.themeForce=true;p.Width=812;p.Height=554;p.Build();Capture(p,"web-compact-dark");
                p.themeForce=false;p.Width=1000;p.Height=722;
                p.Go(Options);Capture(p,"settings");
                p.themeForce=true;p.Build();Capture(p,"settings-night");
                CheckHabitat(p);
                p.Go(Guide);Capture(p,"help");
                CheckTray();
                if(Data.ByDate(new DateTime(2026,2,17),true)!=30)throw new Exception("calendar");
                if(!Data.Save("test","1","theme","snow","density",150,"birthday",1122))throw new Exception("settings");
                var path=Path.Combine(Data.Root,"saved.json");
                File.WriteAllText(path,Data.ExportText("试验"),new UTF8Encoding(false));
                if(Data.ReadPreset(path).theme!="snow"||Data.ReadPreset(path).density!=150)throw new Exception("preset");
                File.WriteAllText(path,Data.ExportText("试验").Replace("150","220"));
                try{Data.ReadPreset(path);throw new Exception("invalid preset accepted");}catch(FormatException){}
                Verify(p);
                Console.WriteLine("Panel model OK");
            }
            static void CheckHabitat(Panel p){
                foreach(Theme t in Data.Themes.Where(t=>t.Id>=29)){
                    if(!HasPhrase(t))throw new Exception("Missing holiday replay "+t.Name);
                }
                Data.values["visitors"]="0";Data.values["corners"]="0";
                if(HasPhrase(Data.Themes[27])||HasPhrase(Data.Themes[30])||Describe(Data.Themes[27]).Contains("山雀"))
                    throw new Exception("Hidden story offered");
                Data.values["visitors"]="1";Data.values["corners"]="1";
                Data.values["palette"]="warm";Data.values["theme"]="midautumn";p.themeForce=false;
                p.Go(Home);p.Replay();p.storyTime=10.95f;p.Draw();Capture(p,"moon");
                Data.values["palette"]="ice";Data.values["theme"]="yushui";p.Go(Home);
                p.storyTime=11.24f;Capture(p,"rain");
                Data.values["palette"]="celadon";p.themeForce=true;
                Data.values["theme"]="fireflies";p.Go(Home);p.storyTime=11;Capture(p,"cat");
                Data.values["palette"]="spectrum";p.themeForce=false;
                p.Go(Friend);Capture(p,"friend");
                if(PetSize!=124||PetFont!=15||p.petActor==null||p.petActor.Source==null||
                    p.petCaption.FontSize!=15||CatalogPet.frames.Length!=115)throw new Exception("small friend readable bubble");
                Data.values["buddySize"]="310";Data.values["buddy"]="1";p.Build();
                if(p.petCaption.FontSize!=15||p.petActor.Width<98)throw new Exception("independent scale");
                Data.values["buddyFont"]="22";p.Build();Capture(p,"friend-large");
                Data.values.Remove("buddySize");Data.values.Remove("buddyFont");
                p.FriendTo(1);Capture(p,"friend-actions");
                for(int i=0;i<115;i++){
                    p.PreviewPet(i);if(p.filmID!=i||p.film==null)throw new Exception("missing action "+i);
                    p.petFrame=CatalogPet.frames[i].count-1;p.StepPet();
                }
                p.FriendTo(2);Capture(p,"friend-chat");
                p.FriendTo(3);Capture(p,"friend-reminders");
                p.FriendTo(4);Capture(p,"friend-model");
                CheckFields(p);
                ModelChecks.Run();p.FriendTo(5);
                string todo=Journal.Prefix+"test-only";
                if(!Data.Save(todo,Journal.Record(false,UtcNow()+3600000,"试一下待办提醒 | 本机测试")))throw new Exception("todo not saved");
                if(Journal.Tasks().Count!=1||!Journal.Tasks()[0].title.EndsWith("本机测试"))throw new Exception("parse todo");
                p.Build();Capture(p,"friend-tasks");
                if(!Data.Save(todo,null)||Journal.Tasks().Count!=0)throw new Exception("remove todo");
                var demo=new Journal.Entry{id="test",title="窗沿笔记",text="只记在本机",pin=true,time=UtcNow()};
                Journal.Store(new System.Collections.Generic.List<Journal.Entry>{demo});
                if(Journal.Load().Single().text!=demo.text||Encoding.UTF8.GetString(File.ReadAllBytes(Journal.FileName)).Contains(demo.text))throw new Exception("local journal");
                p.notesTab=true;p.Build();Capture(p,"friend-notes");p.StartEntry(demo);Capture(p,"friend-writing");
                p.FriendTo(0);
                p.Go(Farm);Capture(p,"pasture-new");
                p.pendingSeed=2;p.Plant();Data.Load();
                if(Crop!=2||p.Stage()!=0||!Data.Flag("pasture",false))throw new Exception("not planted");
                p.frameRate=0;p.previewDark=false;p.PaintHeader();
                p.pendingSeed=1;var field=p.previewField;var t0=p.seconds;
                foreach(var elapsed in new[]{.51,6.01,24.01}){
                    int expected=elapsed<6?1:elapsed<24?2:3;
                    if(!Data.Save("planted",UtcNow()-(long)(elapsed*3600000)))throw new Exception("farm save");
                    Data.Load();if(p.Stage()!=expected)throw new Exception("offline growth");
                    p.nextGrowth=0;p.Animate();
                    if(p.lastGrowth!=expected||p.gardenLabel.Text!=p.GrowthNote()||p.heroNote.Text!=p.GrowthNote()||
                        p.seconds!=t0||p.previewField!=field||p.pendingSeed!=1)throw new Exception("static growth refresh");
                }
                p.previewDark=true;p.RefreshGrowth(true);
                if(!p.lastNight||p.seconds!=t0)throw new Exception("static night refresh");
                p.pendingSeed=-1;p.Go(Farm);
                p.Feed();Data.Load();if(Elapsed("fed")<0)throw new Exception("feed");
                Data.Save("prop",1,"reverse",1,"fed",null);
                p.previewDark=false;p.Go(Farm);Capture(p,"pasture-day",1.5);
                p.Width=812;p.Height=554;p.previewDark=true;p.themeForce=true;p.Go(Farm);Capture(p,"pasture-night");
                p.Go(Friend);Capture(p,"friend-night");
                p.Go(Home);Capture(p,"compact-farm");
                p.ToggleFarm(false);Data.Load();
                if(Crop!=2||Prop!=1||p.Stage()!=3||Data.Flag("pasture",true))throw new Exception("farm reset on close");
                Data.values["theme"]="snow";p.Go(Home);Capture(p,"compact-snow");
                p.Width=1000;p.Height=722;p.previewDark=null;
                CheckLink(p);
                var plant=Data.Get("planted");
                p.Go(Library);p.SelectTheme(27);
                if(p.FarmScene||Data.Get("planted")!=plant)throw new Exception("theme did not preserve crop");
                p.Go(Friend);p.FriendTo(4);
                p.Width=812;p.Height=554;Capture(p,"model-small");
            }
        }
    }
}
