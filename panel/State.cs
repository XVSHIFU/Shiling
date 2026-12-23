using System;
using System.Text;
using System.IO;
using System.Collections.Generic;
using System.Reflection;
using System.Linq;
using System.Globalization;
using System.Threading;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;

namespace Shiling {
    public class Theme {
        public int Id;
        public string Key,Name,Season,Kind,Ink,Light,Description;
        public override string ToString(){return Name;}
    }
    class Host {
        public int Id;
        public string Key,Name,Executables;
        public bool Default;
        public bool Custom {get{return Key.StartsWith("custom",StringComparison.Ordinal);}}
    }
    public class StylePreset {
        public string format {get;set;}
        public string name {get;set;}
        public string theme {get;set;}
        public int density {get;set;}
        public int level {get;set;}
        public int speed {get;set;}
        public int opacity {get;set;}
        public string color {get;set;}
        public bool interactive {get;set;}
        public bool corners {get;set;}
    }
    static class Data {
        internal const int Reload=0x8000+91, Quick=Reload+1, Settings=Reload+2, Exit=Reload+3, Calibrate=Reload+4, Friend=Reload+9, Perform=Reload+10, Navigate=Reload+11;
        [DllImport("user32",CharSet=CharSet.Unicode)] internal static extern IntPtr FindWindow(string c,string title);
        [DllImport("user32",CharSet=CharSet.Unicode)] static extern bool PostMessage(IntPtr h,int m,IntPtr w,IntPtr l);
        public static bool Tell(int message,int n=0){
#if QA
            return false;
#else
            var w=FindWindow("Shiling.Desktop.Window.1",null);
            return w!=IntPtr.Zero&&PostMessage(w,message,new IntPtr(n),IntPtr.Zero);
#endif
        }
        public static string Root=Path.GetFullPath(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,".."));
        public static string Location {get{return Path.Combine(Root,"settings.ini");}}
        public static readonly List<Theme> Themes=new List<Theme>();
        public static readonly List<Host> Hosts=new List<Host>();
        public static readonly Dictionary<string,string> values=new Dictionary<string,string>();
        public static readonly Dictionary<int,int[]> Dates=new Dictionary<int,int[]>();
        public static string Read(string name){
            using(var r = new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream(name),Encoding.UTF8))
                return r.ReadToEnd();
        }
        static string[] Lines(string name){return Read(name).Split(new char[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries);}
        public static void Init(){
            foreach(string row in Lines("themes")){
                var c=row.Split('|');
                Themes.Add(new Theme {Id=Themes.Count,Key=c[0],Name=c[1],Season=c[2],Kind=c[3],Ink=c[4],Light=c[5],Description=c[6]});
            }
            foreach(string row in Lines("hosts")){
                var c=row.Split('|');
                Hosts.Add(new Host {Id=Hosts.Count,Key=c[0],Name=c[1],Executables=c[2],Default=c[4]=="1"});
            }
            foreach(string line in Lines("calendar")){
                var cols=line.Split(',').Select(x=>int.Parse(x)).ToArray();
                Dates[cols[0]]=cols.Skip(1).ToArray();
            }
            Load();
        }
        public static bool Load(){
            values.Clear();
            try{foreach(string line in File.ReadAllLines(Location,Encoding.UTF8)){
                int i=line.IndexOf('=');if(i>0)values[line.Substring(0,i)]=line.Substring(i+1);
            }}catch(FileNotFoundException){return true;}
            catch(IOException){return false;}catch(UnauthorizedAccessException){return false;}
            return true;
        }
        public static bool Save(params object[] kv){
            bool held=false;
            using(var guard=new Mutex(false,@"Local\Shiling.Settings.1")){
                try{
                    try{held=guard.WaitOne(1800);}catch(AbandonedMutexException){held=true;}
                    if(!held)return false;
                    if(!Load())return false;
                    for(int i=0;i<kv.Length;i+=2){
                        string key=kv[i].ToString();
                        if(kv[i+1]==null)values.Remove(key);
                        else values[key]=Convert.ToString(kv[i+1],CultureInfo.InvariantCulture);
                    }
                    string next=Location+".partial";
                    File.WriteAllLines(next,values.OrderBy(k=>k.Key).Select(k=>k.Key+"="+k.Value),new UTF8Encoding(false));
                    if(File.Exists(Location))File.Replace(next,Location,null);else File.Move(next,Location);
                    Tell(Reload);return true;
                }catch(IOException){Load();return false;}
                catch(UnauthorizedAccessException){Load();return false;}
                finally{if(held)guard.ReleaseMutex();}
            }
        }
        public static string Get(string k,string alt=""){
            string v;return values.TryGetValue(k,out v)?v:alt;
        }
        public static int Number(string key,int alt){
            int n;return Int32.TryParse(Get(key),out n)?n:alt;
        }
        public static bool Flag(string key,bool alt=true){return Number(key,alt?1:0)!=0;}
        public static int Index(string key){return Themes.FindIndex(t=>t.Key==key);}
        public static int[] Year(int year){return Dates[Math.Max(2000,Math.Min(2100,year))];}
        public static int ByDate(DateTime d,bool festival){
            int md=d.Month*100+d.Day;var row=Year(d.Year);
            if(festival){
                if(Number("birthday",0)==md)return 39;
                for(int i=0;i<12;i++)if(row[24+i]==md)return 29+i;
            }
            int term=21;
            for(int i=0;i<24;i++){int n=(22+i)%24;if(row[n]<=md)term=n;}
            return term;
        }
        public static bool Follow {get{return Get("theme","auto")=="auto";}}
        public static int Today {get{return ByDate(DateTime.Now,Flag("holidays"));}}
        public static int Current {get{int n=Index(Get("theme"));return n<0?Today:n;}}
        public static uint ColorID(){
            uint c;var s=Get("color");
            return s.Length==6&&UInt32.TryParse(s,NumberStyles.HexNumber,CultureInfo.InvariantCulture,out c)?c:UInt32.MaxValue;
        }
        static string ShortDate(int md){return (md/100)+"月"+(md%100)+"日";}
        public static string DateOf(Theme item){
            if(item.Id<24){
                var now=DateTime.Now;int k=item.Id;
                int startYear=k==21&&now.Month==1&&now.Day<Year(now.Year)[22]%100?now.Year-1:now.Year;
                var year=Year(startYear);
                int start=year[k];
                int next=Year(k==21?startYear+1:startYear)[(k+1)%24];
                DateTime end=new DateTime(k==21?startYear+1:startYear,next/100,next%100).AddDays(-1);
                return ShortDate(start)+" — "+ShortDate(end.Month*100+end.Day);
            }
            if(item.Id<29)return item.Id==28?"四季皆宜":new[]{"春日花信","夏夜微光","秋山红叶","冬日晴雪"}[item.Id-24];
            int date=item.Id==39?Number("birthday",0):Year(DateTime.Now.Year)[item.Id-5];
            return date>0?ShortDate(date):"自定义日期";
        }
        public static StylePreset Export(string name){
            return new StylePreset {format="shiling-1",name=name,theme=Themes[Current].Key,
                density=Number("density",100),level=Number("level",100),speed=Number("speed",100),opacity=Number("opacity",100),
                color=Get("color"),interactive=Flag("interactive"),corners=Flag("corners")};
        }
        public static string ExportText(string name){return new JavaScriptSerializer().Serialize(Export(name));}
        public static StylePreset ReadPreset(string path){
            if(new FileInfo(path).Length>8192)throw new FormatException();
            var serializer=new JavaScriptSerializer{MaxJsonLength=8192,RecursionLimit=3};
            var obj=serializer.DeserializeObject(File.ReadAllText(path,Encoding.UTF8)) as Dictionary<string,object>;
            if(obj==null||obj.Count!=10||!new[]{"format","name","theme","color"}.All(k=>obj.ContainsKey(k)&&obj[k] is string)||
               !new[]{"density","speed","level","opacity"}.All(k=>obj.ContainsKey(k)&&obj[k] is int)||
               !new[]{"interactive","corners"}.All(k=>obj.ContainsKey(k)&&obj[k] is bool))throw new FormatException();
            var p=serializer.ConvertToType<StylePreset>(obj);
            uint test;
            if(p==null||p.format!="shiling-1"||p.name==null||p.name.Length>32||p.name.Any(char.IsControl)||Index(p.theme)<0||
               p.density<0||p.density>200||p.level<0||p.level>180||p.speed<20||p.speed>200||p.opacity<20||p.opacity>100||
               (!string.IsNullOrEmpty(p.color)&&(p.color.Length!=6||!UInt32.TryParse(p.color,NumberStyles.AllowHexSpecifier,CultureInfo.InvariantCulture,out test))))
                throw new FormatException();
            return p;
        }
        public static bool Apply(StylePreset p){
            return Save("theme",p.theme,"density",p.density,"level",p.level,"speed",p.speed,"opacity",p.opacity,"color",p.color??"",
                "corners",p.corners?1:0,"interactive",p.interactive?1:0,"pasture",0);
        }
    }
}
