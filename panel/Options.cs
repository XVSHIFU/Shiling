using System;
using System.Linq;
using System.IO;
using System.Diagnostics;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Interop;
using System.Runtime.InteropServices;
using System.Text;
using System.Collections.Generic;

namespace Shiling {
    partial class Panel {
        void Subhead(string name,double margin=20){Put(body,MarginOf(Label(name,16,"Ink",600),0,margin,0,10));}
        StackPanel Group(){
            var group=Stack();
            var strip=Put(body,Box(group,"Paper",11,"Line"));
            strip.Padding=new Thickness(17,1,17,1);return group;
        }
        void Item(StackPanel group,string name,string note,FrameworkElement action){
            if(group.Children.Count>0)Put(group,Rule());
            var row=Put(group,MarginOf(Columns(-1,0),0,13,0,13));
            var text=Put(row,MarginOf(Stack(),0,0,22));text.VerticalAlignment=VerticalAlignment.Center;
            Put(text,Label(name,14,"Ink",500));
            if(!string.IsNullOrEmpty(note))Put(text,MarginOf(Body(note,12,"Mute"),0,3));
            if(action!=null)Put(row,action,1);
        }
        void Setting(StackPanel group,string title,string desc,string key){
            Item(group,title,desc,Switch("",title,Data.Flag(key),v=>Save(key,v?1:0)));
        }
        void SettingsPage(){
            Subhead("界面配色",0);
            Put(body,MarginOf(SkinPicker(),0,0,0,16));
            var group=Group();
            string[] modes={"system","light","dark"};
            Item(group,"面板外观","可单独切换预览区的明暗。",Segment(new[]{"跟随系统","浅色","深色"},
                Array.IndexOf(modes,Data.Get("mode","system")),k=>{Save("mode",modes[k]);themeForce=null;Build(true);}));
            int[] rates={0,15,30,60};
            Item(group,"帧率",SystemParameters.ClientAreaAnimation?"降低帧率可减少用电。静态模式保留边缘装饰。":"Windows 已关闭动画，当前只显示静态装饰。",
                Segment(new[]{"静态","15","30","60"},Array.IndexOf(rates,Data.Number("fps",30)),k=>{Save("fps",rates[k]);Build(true);}));
            Setting(group,"鼠标互动","沿输入框上边缘划过，拨开积雪或泛起涟漪。","interactive");
            Setting(group,"边角装饰","在留白处显示霜花、枝叶等细节。","corners");
            Setting(group,"季节小动物","在初雪、雨水、流萤和中秋等场景里，动物会偶尔演一小段。","visitors");
            var slider=Tune("不透明度","opacity",20,100,x=>OpacityFactor=x);slider.Width=207;
            Item(group,"整体透明度","只改变特效，输入框保持原样。",slider);
            Subhead("自动切换");
            group=Group();
            Setting(group,"节日优先","跟随节气时，节日当天优先使用节日主题。","holidays");
            int md=Data.Number("birthday",0),m=Math.Min(12,Math.Max(0,md/100));
            var birth=Stack(true);
            Put(birth,Choice("生日月份",new[]{"未设置"}.Concat(Enumerable.Range(1,12).Select(x=>x+" 月")).ToArray(),m,k=>{
                int day=Math.Max(1,md%100);
                Save("birthday",k==0?null:(object)(100*k+Math.Min(day,DateTime.DaysInMonth(2000,k))));Build(true);
            },105));
            if(m>0)Put(birth,MarginOf(Choice("生日日期",Enumerable.Range(1,DateTime.DaysInMonth(2000,m)).Select(x=>x+" 日").ToArray(),
                md%100-1,k=>Save("birthday",m*100+k+1),88),8));
            Item(group,"生日","只在本机保存月和日。设为「未设置」即可清除。",birth);
            Subhead("文件");
            group=Group();
            Item(group,"便携设置","配置保存在时令同目录的 settings.ini。关闭面板后，特效继续在托盘运行。",
                ActionButton(LineLabel("打开目录","folder"),()=>Open(""),"","outline"));
        }
        void AppsPage(){
            var tabs=Put(body,Columns(-1,0));
            Put(tabs,Segment(new[]{"桌面","网页"},appGroup,k=>{appGroup=k;Build();}));
            if(appGroup==1){WebPage();return;}
            Put(tabs,ActionButton(LineLabel("添加应用","apps","Active"),AddClient,"","outline"),1);
            const string text="只有前台窗口显示特效。自动定位不准时，点「框选」，在 45 秒内切到对应应用，沿输入框外沿拖动。按 Esc 取消。";
            Put(body,MarginOf(Body(text),0,13,0,15));
            var group=Group();
            foreach(var h in Data.Hosts){
                if(h.Custom){
                    string exe=Data.Get("exe."+h.Key);
                    if(exe.Length<=4||!exe.EndsWith(".exe",StringComparison.OrdinalIgnoreCase))continue;
                    h.Name=exe.Substring(0,exe.Length-4);h.Executables=exe;
                }
                HostLine(group,h);
            }
        }
        void AddClient(){
            var available=Data.Hosts.FirstOrDefault(t=>t.Custom&&Data.Get("exe."+t.Key)=="");
            if(available==null){Say("已保存 8 个自选应用。先移除一项再添加。");return;}
            var dlg=new Microsoft.Win32.OpenFileDialog{Filter="Windows 应用 (*.exe)|*.exe",CheckFileExists=true,
                Title="选择客户程序，只记录文件名，不会运行"};
            if(dlg.ShowDialog(this)!=true)return;
            string exe=dlg.SafeFileName;
            if(exe.Length<=4||!exe.EndsWith(".exe",StringComparison.OrdinalIgnoreCase)){Say("请选择有效的 exe 文件");return;}
            if(Data.Hosts.Any(t=>(t.Custom?new[]{Data.Get("exe."+t.Key)}:t.Executables.Split(',')).Contains(exe,StringComparer.OrdinalIgnoreCase))){
                Say("这个程序已在应用名单中");return;
            }
            if(!Save("exe."+available.Key,exe))return;
            Build();scroll.ScrollToEnd();Say("已添加 "+exe+"。打开它后，点「框选」定位输入区。");
        }
        void RemoveClient(Host host){
            if(MessageBox.Show(this,"从时令中移除 "+host.Name+" 的主题和框选记录？原程序不会改动。","移除自选应用",
                MessageBoxButton.OKCancel,MessageBoxImage.Question)!=MessageBoxResult.OK)return;
            Save("exe."+host.Key,null,"theme."+host.Key,null,"enabled."+host.Key,null,"manual."+host.Key,null);
            Build(true);
        }
        [DllImport("shell32.dll",CharSet=CharSet.Unicode)]static extern uint ExtractIconEx(string path,int i,IntPtr[] big,IntPtr[] small,uint n);
        [DllImport("user32.dll")]static extern bool DestroyIcon(IntPtr h);
        static readonly Dictionary<string,BitmapSource> logos=new Dictionary<string,BitmapSource>();
        static BitmapSource AppImage(Host h){
            BitmapSource img;
            if(logos.TryGetValue(h.Key,out img))return img;
            if(h.Custom)return null;
            foreach(var filename in h.Executables.Split(',')){
                string name=System.IO.Path.GetFileNameWithoutExtension(filename);
                var candidates=Process.GetProcessesByName(name);
                try{
                    foreach(var p in candidates)try{
                        var path=p.MainModule.FileName;
                        if(path.StartsWith(@"\\"))continue;
                        var handles=new IntPtr[1];
                        if(ExtractIconEx(path,0,handles,null,1)==0||handles[0]==IntPtr.Zero)continue;
                        try{
                            img=Imaging.CreateBitmapSourceFromHIcon(handles[0],Int32Rect.Empty,BitmapSizeOptions.FromEmptyOptions());
                            img.Freeze();logos[h.Key]=img;return img;
                        }finally{DestroyIcon(handles[0]);}
                    }catch(System.ComponentModel.Win32Exception){}catch(InvalidOperationException){}catch(NotSupportedException){}
                }finally{foreach(var p in candidates)p.Dispose();}
            }
            return null;
        }
        void HostLine(StackPanel group,Host h){
            if(group.Children.Count>0)Put(group,Rule());
            bool manual=Data.Get("manual."+h.Key)!="";
            var row=Put(group,MarginOf(Columns(0,-1,0,0,0,0,0),0,9,0,9));
            var source=AppImage(h);
            var mark=Box(null,source==null?"Tint":"Paper",8);
            if(source==null){
                var initial=Label(h.Name.Substring(0,1),14,"Active",600);
                initial.HorizontalAlignment=HorizontalAlignment.Center;mark.Child=initial;
            }else mark.Child=new Image{Source=source,Width=25,Height=25};
            mark.Width=mark.Height=32;
            Put(row,MarginOf(mark,0,0,11));
            var meta=Put(row,MarginOf(Stack(),0,0,8),1);meta.VerticalAlignment=VerticalAlignment.Center;
            Put(meta,Label(h.Name,14,"Ink",550));
            string desc=manual?"已保存边界":h.Custom||h.Key=="buddy"?"建议手动框选":"自动定位";
            Put(meta,MarginOf(Label(desc,11.5,"Mute"),0,2));
            if(manual){
                Put(row,MarginOf(IconButton("reset","清除已保存的边界",()=>{
                    Save("manual."+h.Key,null);Build(true);Say("已清除 "+h.Name+" 的框选边界");
                }),0,0,5),2);
            }
            var themes=new[]{"全局主题"}.Concat(Data.Themes.Select(t=>t.Name)).ToArray();
            int choice=Data.Index(Data.Get("theme."+h.Key))+1;
            Put(row,Choice(h.Name+" 的主题",themes,choice,k=>Save("theme."+h.Key,k>0?Data.Themes[k-1].Key:null),124),3);
            var pick=Put(row,MarginOf(ActionButton(LineLabel(manual?"重选":"框选","pick","Active"),()=>Calibrate(h)),9,0,11),4);
            TitleOf(pick,"框选 "+h.Name+" 输入区");pick.ToolTip="在 45 秒内切换到 "+h.Name+"，框选后将自动启用";
            Put(row,Switch("","启用 "+h.Name,Data.Flag("enabled."+h.Key,h.Default),on=>{
                if(on&&h.Custom&&!manual){Calibrate(h);return;}
                Save("enabled."+h.Key,on?1:0);
            }),5);
            if(h.Custom)Put(row,MarginOf(IconButton("clear","移除自选应用",()=>RemoveClient(h),27),6),6);
        }
        void Calibrate(Host h){
            if(Data.Tell(Data.Calibrate,h.Id))Close();
            else Say("请从时令主程序打开面板");
        }
        // Resolve against the executable on every click. The portable folder may have moved.
        Action<string> writeClipboard=value=>Clipboard.SetText(value,TextDataFormat.UnicodeText);
        internal static string CopyExtensionFolder(string basePath,Action<string> writeText){
            try{
                var path=System.IO.Path.GetFullPath(System.IO.Path.Combine(basePath,"网页扩展"));
                if(!File.Exists(System.IO.Path.Combine(path,"manifest.json")))
                    return "找不到网页扩展，请完整解压时令后再试";
                writeText(path);
                return "已复制扩展路径，可在选择文件夹时粘贴";
            }catch(ExternalException){return "剪贴板正忙，请重试或点「打开目录」";}
            catch(System.Threading.ThreadStateException){return "暂时无法复制，请点「打开目录」";}
            catch(IOException){return "无法打开网页扩展，请检查解压目录";}
            catch(UnauthorizedAccessException){return "无法访问网页扩展，请检查文件夹权限";}
            catch(ArgumentException){return "扩展路径无效，请重新解压";}
            catch(NotSupportedException){return "扩展路径无效，请重新解压";}
        }
        void WebPage(){
            Put(body,MarginOf(Body("网页动效由独立浏览器扩展绘制。每个站点单独授权，桌面程序关闭后也能使用。"),0,14,0,17));
            var group=Group();
            var setup=Put(group,MarginOf(Stack(),0,13,0,14));
            Put(setup,Label("1    加载网页扩展",14,"Ink",500));
            Put(setup,MarginOf(Body("在 Chrome 或 Edge 的扩展管理页开启开发者模式。点「加载已解压的扩展程序」，粘贴路径并选定文件夹。",12,"Mute"),0,3));
            var actions=Put(setup,MarginOf(Stack(true),0,10));
            Put(actions,ActionButton(LineLabel("复制扩展路径","copy","Active"),
                ()=>Say(CopyExtensionFolder(Data.Root,writeClipboard)),
                "复制扩展路径","active"));
            Put(actions,MarginOf(ActionButton(LineLabel("打开目录","folder","Active"),()=>Open("网页扩展"),"打开网页扩展所在目录","outline"),8));
            Item(group,"2    选择网站","点浏览器工具栏的时令图标，只为你使用的网站授权。若网页已经打开，刷新一次即可。",null);
            Item(group,"3    网页伙伴","扩展的「伙伴」页可以单独打开小鲸。想在网页上打开对话或套用桌面尺寸，请先在「窗沿牧场」允许扩展连接。",
                ActionButton("查看连接",()=>{Go(Farm);Dispatcher.BeginInvoke(new Action(()=>scroll.ScrollToEnd()));},"","outline"));
            Item(group,"4    使用相同主题","在这里导出主题，再到扩展中导入。两边独立保存，之后可以分别调整。",
                ActionButton(LineLabel("导出主题","save","Active"),ExportPreset,"","outline"));
            Subhead("可选网站");
            group=Group();
            string[] names={"ChatGPT","Gemini","Claude","DeepSeek"};
            string[] sites={"chatgpt.com","gemini.google.com","claude.ai","chat.deepseek.com"};
            for(int i=0;i<names.Length;i++)Item(group,names[i],"",Label(sites[i],13,"Second"));
        }
        void HelpPage(){
            var t=Data.Themes[Data.Current];var top=Stack();
            Put(top,Label("时令",25,"Ink",650));
            Put(top,MarginOf(Label(Edition+"   ·   Windows x64",13,"Second"),0,7));
            var cover=Put(body,new Border{Background=ViewBrush(t,dark),CornerRadius=new CornerRadius(12),Padding=new Thickness(24),Child=top});
            Subhead("从这里开始");
            var group=Group();
            Item(group,"切换主题","打开动效预览，沿着节气轴拖动。松开鼠标应用，拖动中按 Esc 放弃。点「跟随节气」按本机日期自动更换。",ActionButton("预览",()=>Go(Home),"","outline"));
            Item(group,"看一段小剧场","选初雪、雨水、流萤或中秋，点「演一段」立即预览。平时它们会自己活动。想只看风景，可在设置里关闭季节小动物。",
                ActionButton("小剧场",()=>{libraryGroup=3;Go(Library);},"","outline"));
            Item(group,"窗沿牧场","半小时发芽，6 小时长叶，24 小时长成。切回季节主题或退出程序，已种的作物仍会生长。桌面和网页可在本机共用一块田。",
                ActionButton("牧场",()=>Go(Farm),"","outline"));
            Item(group,"桌面伙伴","在时令里调节大小和气泡字号，双击小鲸打开对话。休息提醒和动作可离线使用。模型对话需要自己的 API Key。",
                ActionButton("伙伴",()=>Go(Friend),"","outline"));
            Item(group,"定位输入框","在应用页给每个客户端指定主题。框选只记住相对位置和尺寸，输入框换行或侧栏改动后可能需要重选。",
                ActionButton("应用",()=>Go(Apps),"","outline"));
            Item(group,"托盘快捷面板","单击或右击托盘图标，可以切换主题、开关动效、与小鲸对话、喂小兔。点右下角的电源图标退出时令。按住 Shift 右击可使用系统菜单。",null);
            Item(group,"快捷键","Ctrl + 1 至 Ctrl + 4 打开预览、主题库、应用和设置。Ctrl + 5 打开牧场，Ctrl + 6 打开伙伴。按 Esc 关闭面板。",null);
            Subhead("关于");
            group=Group();
            Item(group,"数据保存在本机","桌面悬浮层不记录输入内容，不修改客户端文件。网页扩展按站点授权，关闭后可在浏览器中撤销。",null);
            Item(group,"开源说明与使用指南","农历和节气日期在构建时离线生成，覆盖 2000 至 2100 年。",ActionButton("查看文件",()=>Open(""),"","outline"));
        }
        void Open(string folder){
            try{
                string path=System.IO.Path.Combine(Data.Root,folder);
                if(!Directory.Exists(path)){Say("请确认已完整解压时令");return;}
                Process.Start(new ProcessStartInfo(path){UseShellExecute=true});
            }catch{Say("无法打开文件夹");}
        }
    }
}
