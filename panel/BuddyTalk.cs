using System;
using System.IO;
using System.Collections.Generic;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Interop;
using System.Runtime.InteropServices;
using System.Threading;
using System.Threading.Tasks;

namespace Shiling {
    partial class Panel {
        readonly List<BuddyModel.Turn> conversation=new List<BuddyModel.Turn>();
        string draft="",pending="",chatNote="";
        CancellationTokenSource sending;
        bool settled;
        [StructLayout(LayoutKind.Sequential)]
        struct CopyText {public IntPtr tag;public int length;public IntPtr buffer;}
        [DllImport("user32.dll",CharSet=CharSet.Unicode)]
        static extern IntPtr SendMessageTimeout(IntPtr hwnd,int msg,IntPtr from,ref CopyText data,int flags,int delay,out IntPtr result);
        static bool SpeakText(IntPtr from,string words){
#if QA
            return false;
#else
            var target=Data.FindWindow("Shiling.Desktop.Window.1",null);
            if(target==IntPtr.Zero||from==IntPtr.Zero)return false;
            // Do not send a reply to a foreign window using the same class.
            uint id;BuddyWindowId(target,out id);
            try{
                using(var p=System.Diagnostics.Process.GetProcessById((int)id))
                    if(!String.Equals(p.MainModule.FileName,System.IO.Path.Combine(Data.Root,"时令.exe"),StringComparison.OrdinalIgnoreCase))return false;
            }catch{return false;}
            string line=String.Join(" ",words.Split(new[]{'\r','\n','\t'},StringSplitOptions.RemoveEmptyEntries));
            if(line.Length>104)line=line.Substring(0,Char.IsHighSurrogate(line[102])?102:103)+"…";
            var packet=new CopyText{tag=new IntPtr(0x534C4255),length=line.Length*2,buffer=Marshal.StringToHGlobalUni(line)};
            IntPtr result;
            try{return SendMessageTimeout(target,0x004A,from,ref packet,2,600,out result)!=IntPtr.Zero&&result!=IntPtr.Zero;}
            finally{Marshal.FreeHGlobal(packet.buffer);}
#endif
        }
        [DllImport("user32.dll",EntryPoint="GetWindowThreadProcessId")]
        static extern uint BuddyWindowId(IntPtr h,out uint id);
        static int Murmur(){
            // Invoked at the user's chosen interval only with the separate
            // opt-in in both the DPAPI record and the desktop settings.
            try{
                if(!PetOn||!Data.Flag("buddyAuto",false)||!Data.Flag("buddyVoice")||Data.Flag("buddySleep",false)||Data.Flag("paused",false))return 0;
                var model=BuddyModel.Read();
                if(!model.Ready||!model.auto)return 0;
                bool owned;
                using(var guard=new Mutex(true,@"Local\Shiling.Murmur.1",out owned)){
                    if(!owned)return 0;
                    using(var timer=new CancellationTokenSource(TimeSpan.FromSeconds(32))){
                        var reply=model.Send("在窗沿上偶尔说一句俏皮温和、没有打扰感的短句，最多 24 个字。不要说你看到了我做的事情。",
                            new BuddyModel.Turn[0],timer.Token).GetAwaiter().GetResult();
                        if(!Data.Load()||!Data.Flag("buddyAuto",false)||Data.Flag("buddySleep",false))return 0;
                        using(var hidden=new HwndSource(new HwndSourceParameters("时令 · 短句"){ParentWindow=new IntPtr(-3),WindowStyle=0,Width=0,Height=0})){
                            return SpeakText(hidden.Handle,reply)?0:1;
                        }
                    }
                }
            }catch{return 1;}
        }

        void BubbleReply(string reply){
            if(Data.Flag("buddyBubble",false)&&PetOn&&!Data.Flag("buddySleep",false))
                SpeakText(new WindowInteropHelper(this).Handle,reply);
        }
        void ConversationRow(StackPanel container,string text,bool me){
            var line=Body(text,Math.Max(15,PetFont),me?"Active":"Ink");
            var box=Put(container,Box(line,me?"Tint":"Soft",12));
            box.Padding=new Thickness(13,8,13,8);box.Margin=Pad(me?40:0,5,me?0:40,5);
            box.HorizontalAlignment=me?HorizontalAlignment.Right:HorizontalAlignment.Left;
            var menu=new ContextMenu();var copy=new MenuItem{Header="复制这条消息"};
            copy.Click+=delegate{try{Clipboard.SetText(text);}catch{Say("暂时无法使用剪贴板");}};
            menu.Items.Add(copy);box.ContextMenu=menu;
        }
        void ChatPage(){
            BuddyModel options; string warning="";
            try{options=BuddyModel.Read();}catch(BuddyModel.Notice e){options=new BuddyModel();warning=e.Message;}
            var block=Stack();
            var surround=Put(body,Box(block,"Paper",14,"Line"));surround.Padding=new Thickness(19,14,19,14);
            var header=Put(block,Columns(0,-1,0,0));
            var portrait=Put(header,Box(BuddyPortrait(),"Tint",19));portrait.Width=portrait.Height=38;
            var details=Put(header,MarginOf(Stack(),10),1);
            Put(details,Label("小鲸",17,"Ink",600));
            Put(details,MarginOf(Label(options.Ready?options.model+"  ·  "+new Uri(options.url).Host:"尚未连接模型",12,"Mute"),0,3));
            if(conversation.Count>0){
                var clear=Put(header,ActionButton("清空对话",()=>{conversation.Clear();chatNote="";Build();}),2);
                clear.IsEnabled=sending==null;
            }
            if(options.Ready)Put(header,MarginOf(ActionButton("模型设置",()=>FriendTo(4),"","outline"),8),3);
            Put(block,Rule(12,0));
            var view=Put(block,new ScrollViewer{Height=Math.Max(141,Math.Min(400,Height-462)),VerticalScrollBarVisibility=ScrollBarVisibility.Auto,
                HorizontalScrollBarVisibility=ScrollBarVisibility.Disabled,Padding=new Thickness(0,10,4,10)});
            var messages=Stack();view.Content=messages;
            if(conversation.Count==0&&pending==""){
                ConversationRow(messages,warning!=""?warning:options.Ready?"我在，今天想聊点什么？":"在「模型」里填好 API Key 和模型名，就能和我聊天了。",false);
            }
            foreach(var turn in conversation)ConversationRow(messages,turn.content,turn.role=="user");
            if(pending!=""){ConversationRow(messages,pending,true);ConversationRow(messages,"让我想想…",false);}
            view.Loaded+=delegate{view.ScrollToBottom();};
            if(chatNote!="")Put(block,MarginOf(Body(chatNote,13,"Active"),0,0,0,9));
            var editor=Put(block,BuddyField("和小鲸对话",draft,4000,0,true,"和小鲸说点什么…"));
            editor.Height=Math.Max(82,PetFont*3+23);editor.FontSize=Math.Max(15,PetFont);
            editor.Padding=new Thickness(13,10,13,10);
            editor.TextChanged+=delegate{draft=editor.Text;};
            editor.IsEnabled=sending==null;
            editor.PreviewKeyDown+=(o,e)=>{
                if(e.Key==Key.Enter&&Keyboard.Modifiers==ModifierKeys.Control&&options.Ready){e.Handled=true;SendChat(options);}
            };
            var foot=Put(block,MarginOf(Columns(-1,0),0,11));
            Put(foot,Body(options.Ready?"Ctrl + Enter 发送，Enter 换行。关闭面板后清空对话。":"可以先写下想说的话，配置模型后再发送。",12,"Mute"));
            var button=Put(foot,ActionButton(sending!=null?"停止":options.Ready?"发送":"配置模型",()=>{
                if(sending!=null){sending.Cancel();return;}
                if(!options.Ready)FriendTo(4);else SendChat(options);
            },"","primary"),1);button.MinWidth=86;
            if(options.Ready&&sending==null)editor.Loaded+=delegate{editor.Focus();editor.CaretIndex=editor.Text.Length;};
            var toggles=Put(body,MarginOf(Columns(-1,0),1,13));
            string text=options.Ready?"发送会调用所选服务商，可能计费。"+(options.memory==0?"仅发送当前消息和角色说明。":"附带最近 "+options.memory+" 轮对话和角色说明。"):
                "网页伙伴也可以打开这个窗口。网页和扩展不会收到你的密钥。";
            Put(toggles,MarginOf(Body(text,12,"Mute"),0,0,17));
            Put(toggles,Switch("在桌面显示回复","允许将回复显示在桌面气泡中",Data.Flag("buddyBubble",false),
                v=>Save("buddyBubble",v?1:0)),1);
        }
        async void SendChat(BuddyModel options){
            if(sending!=null)return;
            string text=draft.Trim();if(text==""){Say("先写一句想说的话");return;}
            var cancel=sending=new CancellationTokenSource();
            chatNote="";pending=text;draft="";Build();
            if(PetOn&&!Data.Flag("buddySleep",false))Data.Tell(Data.Perform,18);
            try{
                string reply=await options.Send(text,conversation,cancel.Token);
                if(settled||cancel.IsCancellationRequested)return;
                conversation.Add(new BuddyModel.Turn("user",text));conversation.Add(new BuddyModel.Turn("assistant",reply));
                if(conversation.Count>100)conversation.RemoveRange(0,2);
                if(PetOn&&!Data.Flag("buddySleep",false))Data.Tell(Data.Perform,19);
                BubbleReply(reply);
            }catch(BuddyModel.Notice e){chatNote=e.Message;draft=text;}
            catch{chatNote="没有收到回复。消息已放回输入框。";draft=text;}
            finally{
                if(cancel.IsCancellationRequested){draft=text;chatNote="已停止，消息已放回输入框。";}
                sending=null;cancel.Dispose();pending="";
                if(!settled&&page==Friend&&friendTab==2)Build(true);
            }
        }
        void ModelPage(){
            BuddyModel current;string warning="";
            try{current=BuddyModel.Read();}catch(BuddyModel.Notice e){current=new BuddyModel();warning=e.Message;}
            var head=Put(body,MarginOf(Columns(-1,0),0,4,0,11));
            var title=Put(head,Stack());
            Put(title,Label("对话模型",18,"Ink",600));
            Put(title,MarginOf(Body("支持 DeepSeek 和兼容 Chat Completions 的接口。",13,"Second"),0,3,8));
            if(current.Ready&&current.DeepSeek){
                var query=Put(head,ActionButton("查询余额",null,"使用已保存的 DeepSeek API Key 查询余额","outline"),1);
                query.Click+=async delegate{
                    query.IsEnabled=false;query.Content="正在查询";
                    try{query.Content=await current.Send("",new BuddyModel.Turn[0],CancellationToken.None,true);}
                    catch(BuddyModel.Notice e){Say(e.Message);query.Content="查询余额";}
                    finally{query.IsEnabled=true;}
                };
            }
            if(warning.Length!=0)Put(body,MarginOf(Body(warning,13,"Active"),0,0,0,9));
            var box=Group();
            var url=BuddyField("接口地址",current.url.Replace("/chat/completions",""),450);
            var name=BuddyField("模型名",current.model,120);
            string hint=current.Ready?"已保存，留空沿用原密钥":"输入服务商提供的 API Key";
            var pass=new PasswordBox{Style=FieldStyle,MaxLength=2048,Height=36,CaretBrush=Ink("Active"),Tag=hint};
            pass.PasswordChanged+=delegate{using(var secret=pass.SecurePassword)pass.Tag=secret.Length==0?hint:null;};
            TitleOf(pass,"API Key");
            var row1=Put(box,MarginOf(Columns(-3,13,-2),0,12,0,12));
            var service=Put(row1,Stack());Put(service,MarginOf(Label("接口地址",14,"Ink",500),0,0,0,6));Put(service,url);
            var model=Put(row1,Stack(),2);Put(model,MarginOf(Label("模型名",14,"Ink",500),0,0,0,6));Put(model,name);
            var row2=Put(box,MarginOf(Columns(0,-1),0,0,0,6));
            Put(row2,Label("API Key",14,"Ink",500));
            Put(row2,MarginOf(Label(current.Ready?"更换接口地址时需要重新填写。":"由当前 Windows 账户加密，扩展无法读取。",12,"Mute"),10),1);
            Put(box,pass);
            Put(box,MarginOf(Label("小鲸的说话方式",14,"Ink",500),0,13,0,6));
            var role=Put(box,BuddyField("小鲸的说话方式",current.role,500,0,true));role.Height=66;
            var prefs=Put(box,MarginOf(Columns(-1,0,0),0,11,0,12));
            int rounds=current.memory;
            Put(prefs,Label("附带的对话记录",14,"Ink",500));
            Put(prefs,Choice("对话记忆",Enumerable.Range(0,9).Select(n=>n==0?"不附带":n+" 轮").ToArray(),rounds,i=>rounds=i,95),1);
            bool auto=current.auto&&Data.Flag("buddyAuto",false);
            var automatic=Put(prefs,MarginOf(Switch("用模型主动说话","允许小鲸定时调用模型生成短句",auto,v=>auto=v),18),2);
            var alert=Put(body,MarginOf(Body("保存不会发起请求。发送对话和模型主动说话可能计费。主动说话默认使用本地短句，启用模型后至少间隔 15 分钟，每次只发送角色说明和固定提示。",13,"Second"),0,10));
            var actions=Put(body,MarginOf(Columns(-1,0,0),0,12,0,10));
            if(File.Exists(BuddyModel.StorePath)){
                var forget=Put(actions,ActionButton("清除配置",()=>{
                    if(sending!=null){Say("请先停止当前对话");return;}
                    if(MessageBox.Show(this,"移除本机保存的 API Key、模型设置和当前对话？","清除模型配置",MessageBoxButton.OKCancel,MessageBoxImage.Question)!=MessageBoxResult.OK)return;
                    try{BuddyModel.Forget();Save("buddyAuto",null);conversation.Clear();draft=chatNote="";Build();Say("已清除配置");}
                    catch(Exception){Say("无法移除配置，请检查写入权限");}
                }));forget.HorizontalAlignment=HorizontalAlignment.Left;
            }
            Put(actions,MarginOf(ActionButton("返回对话",()=>FriendTo(2),"","outline"),0,0,9),1);
            Put(actions,ActionButton("保存并去对话",()=>{
                if(sending!=null){Say("请先停止当前对话");return;}
                try{
                    var next=BuddyModel.Save(url.Text,name.Text,pass.Password,role.Text,rounds,auto);pass.Clear();
                    if(!Save("buddyAuto",auto?1:0))return;
                    if(current.url!=next.url||current.key!=next.key||current.model!=next.model)conversation.Clear();
                    chatNote="";FriendTo(2);Say("模型已保存。发送第一条消息开始聊天");
                }catch(BuddyModel.Notice e){alert.Text=e.Message;alert.Foreground=Ink("Active");alert.BringIntoView();}
            },"","primary"),2);
        }
    }
}
