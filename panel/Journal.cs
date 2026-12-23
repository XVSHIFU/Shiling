using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Security.Cryptography;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;

namespace Shiling {
    // The native timer needs only short, single-line tasks. Private notes are
    // separate from the shared ini and are never part of a model request.
    internal static class Journal {
        internal const string Prefix="todo.";
        internal static string FileName{get{return Path.Combine(Data.Root,"小鲸笔记.dpapi");}}
        static readonly byte[] Tag=Encoding.ASCII.GetBytes("shiling.journal.v1");
        public class Entry {
            public string id {get;set;}
            public string title {get;set;}
            public string text {get;set;}
            public long time {get;set;}
            public bool pin {get;set;}
        }
        internal static string Record(bool done,long when,string title){
            title=title.Trim();
            if(title.Length<1||title.Length>60||title.Any(Char.IsControl))throw new FormatException("请写一条不超过 60 字的待办。");
            return (done?"1|":"0|")+when.ToString(CultureInfo.InvariantCulture)+"|"+title;
        }
        internal static List<Entry> Tasks(){
            var data=new List<Entry>();
            foreach(var pair in Data.values.Where(x=>x.Key.StartsWith(Prefix,StringComparison.Ordinal))){
                long when;var parts=pair.Value.Split(new[]{'|'},3);
                if(parts.Length==3&&Int64.TryParse(parts[1],out when)&&when>=0&&when<253402300799000)
                    data.Add(new Entry{id=pair.Key,title=parts[2],time=when,pin=parts[0]=="1"});
            }
            return data.OrderBy(e=>e.pin).ThenBy(e=>e.time==0?long.MaxValue:e.time).ToList();
        }
        internal static List<Entry> Load(){
            if(!File.Exists(FileName))return new List<Entry>();
            if(new FileInfo(FileName).Length>1000000)throw new InvalidDataException();
            var bytes=ProtectedData.Unprotect(File.ReadAllBytes(FileName),Tag,DataProtectionScope.CurrentUser);
            try{
                var notes=BuddyModel.Json().Deserialize<List<Entry>>(Encoding.UTF8.GetString(bytes));
                if(notes==null||notes.Any(n=>n==null||n.title==null||n.text==null))throw new InvalidDataException();
                return notes.OrderByDescending(n=>n.pin).ThenByDescending(n=>n.time).ToList();
            }finally{Array.Clear(bytes,0,bytes.Length);}
        }
        internal static void Store(List<Entry> notes){
            var bytes=Encoding.UTF8.GetBytes(BuddyModel.Json().Serialize(notes));
            try{
                if(bytes.Length>950000)throw new InvalidDataException("手记空间已满，请精简后再试。");
                var data=ProtectedData.Protect(bytes,Tag,DataProtectionScope.CurrentUser);
                File.WriteAllBytes(FileName+".new",data);
                if(File.Exists(FileName))File.Replace(FileName+".new",FileName,null);
                else File.Move(FileName+".new",FileName);
            }finally{Array.Clear(bytes,0,bytes.Length);}
        }
    }

    partial class Panel {
        bool notesTab;
        Journal.Entry editing;
        string journalFilter="",deadline="";
        void JournalPage(){
            var head=Put(body,MarginOf(Columns(-1,0),0,3,0,12));
            if(editing!=null){
                Put(head,Label(notesTab?"写笔记":"编辑待办",17,"Ink",600));
                Put(head,ActionButton("取消",()=>{editing=null;Build();},"","outline"),1);
                JournalEdit();return;
            }
            Put(head,Segment(new[]{"待办","笔记"},notesTab?1:0,i=>{notesTab=i==1;journalFilter="";Build();}));
            Put(head,ActionButton(notesTab?"新建笔记":"添加待办",()=>StartEntry(new Journal.Entry{title="",text=""}),"","primary"),1);
            List<Journal.Entry> rows;
            try{rows=notesTab?Journal.Load():Journal.Tasks();}
            catch{Put(body,Body("当前 Windows 账号无法打开这份笔记，已保留原文件。"));return;}
            var search=BuddyField("搜索标题和正文",journalFilter,80);
            if(rows.Count>1||journalFilter.Length>0){
                var bar=Put(body,MarginOf(Columns(0,-1),0,0,0,11));
                Put(bar,MarginOf(Label("搜索",13,"Second"),0,0,12));Put(bar,search,1);
            }
            var group=Group();
            Action draw=()=>{
                group.Children.Clear();
                foreach(var entry in rows.Where(n=>journalFilter==""||((n.title??"")+"\n"+n.text).IndexOf(journalFilter,StringComparison.CurrentCultureIgnoreCase)>=0)){
                    var e=entry;
                    string label=notesTab?e.text.Trim().Replace("\n"," ").Replace("\r"," "):
                        (e.time>0?DateTimeOffset.FromUnixTimeMilliseconds(e.time).LocalDateTime.ToString("yyyy-MM-dd HH:mm"):"无截止时间");
                    if(label.Length>63)label=label.Substring(0,62)+"…";
                    if(notesTab&&label=="")label="空白笔记";
                    if(!notesTab&&e.time>0&&e.time<UtcNow()&&!e.pin)label+="  ·  已到期";
                    var actions=Stack(true);
                    Put(actions,ActionButton(notesTab?(e.pin?"取消置顶":"置顶"):e.pin?"恢复":"完成",()=>{
                        if(notesTab){e.pin=!e.pin;WriteNotes(rows);}
                        else if(Save(e.id,Journal.Record(!e.pin,e.time,e.title)))Build(true);
                    },"",e.pin?"active":"plain"));
                    Put(actions,ActionButton(notesTab?"查看":"编辑",()=>StartEntry(e),"","outline"));
                    Put(actions,MarginOf(IconButton("clear",notesTab?"删除笔记":"删除待办",()=>{
                        if(MessageBox.Show(this,"确定要删除这一条吗？","小鲸手记",MessageBoxButton.OKCancel,MessageBoxImage.Question)!=MessageBoxResult.OK)return;
                        if(notesTab){rows.Remove(e);WriteNotes(rows);}
                        else if(Save(e.id,null))Build(true);
                    }),5));
                    if(group.Children.Count>0)Put(group,Rule());
                    var row=Put(group,MarginOf(Columns(-1,0),0,12,0,12));
                    var detail=Put(row,MarginOf(Stack(),0,0,12));
                    var title=Put(detail,Body((e.pin&&notesTab?"置顶  ·  ":"")+e.title,15,e.pin?"Active":"Ink"));
                    if(e.pin&&!notesTab)title.TextDecorations=TextDecorations.Strikethrough;
                    Put(detail,MarginOf(Body(label,13,"Mute"),0,3));
                    Put(row,actions,1);
                }
                if(group.Children.Count==0)Item(group,journalFilter==""?(notesTab?"还没有笔记":"还没有待办"):"没找到匹配的内容",
                    journalFilter==""?(notesTab?"记录想法，常看的内容可以置顶。":"添加一件事，选填截止时间，让小鲸在桌面提醒你。"):"试试更短的词。",null);
            };
            search.TextChanged+=delegate{journalFilter=search.Text;draw();};draw();
            Put(body,MarginOf(Body(notesTab?"笔记由当前 Windows 账号加密保存在本机，不会发给模型或网页。":
                "待办保存在本机 settings.ini。小鲸醒着且可见时会显示到期内容，不适合记录敏感信息。",13,"Mute"),1,10));
        }
        void StartEntry(Journal.Entry e){
            editing=new Journal.Entry{id=e.id,pin=e.pin,title=e.title,text=e.text??"",time=e.time};
            deadline=notesTab||e.time==0?"":DateTimeOffset.FromUnixTimeMilliseconds(e.time).LocalDateTime.ToString("yyyy-MM-dd HH:mm");
            Build();
        }
        void WriteNotes(List<Journal.Entry> notes){
            try{Journal.Store(notes);editing=null;Build();Say("笔记已保存");}
            catch(InvalidDataException){Say("笔记空间已满，请精简后再试");}
            catch{Say("笔记保存失败，原文件仍保留");}
        }
        void JournalEdit(){
            var group=Group();var e=editing;
            Put(group,MarginOf(Label(notesTab?"标题":"待办内容",14,"Ink",500),0,14,0,7));
            var title=Put(group,BuddyField("标题",e.title,60));title.TextChanged+=delegate{e.title=title.Text;};
            if(notesTab){
                Put(group,MarginOf(Label("正文",14,"Ink",500),0,13,0,7));
                var text=Put(group,BuddyField("笔记正文",e.text,12000,0,true));text.Height=Math.Max(130,Height-448);text.FontSize=PetFont;
                text.TextChanged+=delegate{e.text=text.Text;};
            }else{
                Put(group,MarginOf(Label("截止时间（可选）",14,"Ink",500),0,12,0,7));
                var line=Put(group,Columns(-1,0,0));
                var when=Put(line,BuddyField("年-月-日 时:分",deadline,16));
                when.TextChanged+=delegate{deadline=when.Text;};
                Put(line,MarginOf(ActionButton("一小时后",()=>when.Text=DateTime.Now.AddHours(1).ToString("yyyy-MM-dd HH:mm"),"","outline"),8),1);
                Put(line,MarginOf(ActionButton("明天上午",()=>when.Text=DateTime.Today.AddDays(1).AddHours(9).ToString("yyyy-MM-dd HH:mm"),"","outline"),8),2);
                Put(group,MarginOf(Body("按本机时间填写，例如 "+DateTime.Today.AddDays(1).ToString("yyyy-MM-dd")+" 14:30。留空则不提醒。",13,"Mute"),0,7));
            }
            var footer=Put(group,MarginOf(Columns(-1,0),0,13,0,14));
            if(notesTab)Put(footer,Switch("置顶","置顶笔记",e.pin,v=>e.pin=v));
            Put(footer,ActionButton("保存",()=>{
                if(String.IsNullOrWhiteSpace(e.title)){Say("请先填标题或待办内容");return;}
                journalFilter="";
                if(notesTab){
                    List<Journal.Entry> list;
                    try{list=Journal.Load();}catch{Say("未能打开原笔记，已停止写入");return;}
                    if(e.id==null)e.id=Guid.NewGuid().ToString("N");
                    list.RemoveAll(n=>n.id==e.id);e.time=UtcNow();list.Add(e);WriteNotes(list);
                }else{
                    long due=0;
                    if(!String.IsNullOrWhiteSpace(deadline)){
                        DateTime local;
                        if(!DateTime.TryParseExact(deadline.Trim(),"yyyy-MM-dd HH:mm",CultureInfo.InvariantCulture,
                           DateTimeStyles.AssumeLocal,out local)||TimeZoneInfo.Local.IsInvalidTime(local)){
                            Say("请检查截止时间，格式为 yyyy-MM-dd HH:mm");return;
                        }
                        due=new DateTimeOffset(local).ToUnixTimeMilliseconds();
                        if(due<=UtcNow()&&due!=e.time){Say("请选择未来的时间");return;}
                    }
                    if(e.id==null&&Journal.Tasks().Count>=40){Say("最多保留 40 项待办，请先清理已完成的条目");return;}
                    try{
                        var id=e.id??Journal.Prefix+Guid.NewGuid().ToString("N");
                        if(Save(id,Journal.Record(e.pin,due,e.title))){editing=null;Build();Say("待办已保存");}
                    }catch(FormatException ex){Say(ex.Message);}
                }
            },"","primary"),1);
        }
    }
}
