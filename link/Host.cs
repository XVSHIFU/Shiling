using System;
using System.IO;
using System.Reflection;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;

[assembly: AssemblyTitle("时令 · 牧场连接")]
[assembly: AssemblyProduct("时令")]
#if STABLE
[assembly: AssemblyVersion("1.0.0.0")]
[assembly: AssemblyFileVersion("1.0.0.0")]
#else
[assembly: AssemblyVersion("0.0.0.0")]
[assembly: AssemblyFileVersion("0.0.0.0")]
#endif

namespace Shiling {
    // One short message from the extension, one small reply. No loop, network,
    // path arguments, free-form JSON settings, clipboard or browser data.
    static class GardenLink {
        static long Stamp(string key,long now){
            long n;return Int64.TryParse(Data.Get(key),out n)&&n>0&&n<=now?n:0;
        }
        static object Apply(string message){
            var now=(DateTime.UtcNow.Ticks-621355968000000000L)/TimeSpan.TicksPerMillisecond;
            if(message=="chat"||message=="buddy")
                    return new {opened=Data.Tell(Data.Friend,message=="chat"?1:0)};
            bool ok=true;
            using(var m=new Mutex(false,@"Local\Shiling.Settings.1")){
                try{if(!m.WaitOne(1800))return null;}catch(AbandonedMutexException){}
                try{
                    if(!Data.Load())return null;
                    if(message=="style")
                        return new {size=Data.Number("buddySize",124),font=Data.Number("buddyFont",15),side=Data.Number("buddySide",81)};
                    switch(message){
                        case "read":break;
                        case "feed":ok=Data.Save("fed",now);break;
                        case "begin":
                            if(Stamp("planted",now)==0)ok=Data.Save("planted",now,"crop",0);
                            break;
                        case "seed0":case "seed1":case "seed2":
                            ok=Data.Save("crop",message[4]-'0',"planted",now);break;
                        case "prop0":case "prop1":case "prop2":case "prop3":
                            ok=Data.Save("prop",message[4]-'0');break;
                        case "left":case "right":
                            ok=Data.Save("reverse",message=="right"?1:0);break;
                        default:return null;
                    }
                    if(!ok)return null;
                    return new {planted=Stamp("planted",now),fed=Stamp("fed",now),
                        crop=Math.Min(2,Math.Max(0,Data.Number("crop",0))),
                        prop=Math.Min(3,Math.Max(0,Data.Number("prop",0))),
                        reverse=Data.Flag("reverse",false)};
                }finally{m.ReleaseMutex();}
            }
        }
        public static int Main(string[] args){
            try{
                string id=PlotLink.Paired();
                if(id==""||args.Length==0||args[0]!=PlotLink.Origin(id))return 2;
                using(var input=new BinaryReader(Console.OpenStandardInput()))
                using(var output=new BinaryWriter(Console.OpenStandardOutput())){
                    int n=input.ReadInt32();
                    if(n<2||n>100)return 3;
                    byte[] data=input.ReadBytes(n);
                    if(data.Length!=n)return 3;
                    var json=new JavaScriptSerializer{MaxJsonLength=100,RecursionLimit=2};
                    var request=json.DeserializeObject(Encoding.ASCII.GetString(data)) as System.Collections.Generic.Dictionary<string,object>;
                    object action;
                    var reply=request!=null && request.Count==1 && request.TryGetValue("action",out action)
                        ? Apply(action as string) : null;
                    var bytes=Encoding.UTF8.GetBytes(new JavaScriptSerializer().Serialize(reply??new {error=true}));
                    output.Write(bytes.Length);output.Write(bytes);
                }
                return 0;
            }catch(Exception){return 1;}
        }
    }
}
