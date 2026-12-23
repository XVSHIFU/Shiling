using System;
using System.IO;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;

namespace Shiling {
    // Only one unpacked extension ID can use a particular copy of this program.
    internal static class PlotLink {
        internal const string Name="org.shiling.window_garden";
        internal const string Host="GardenLink.exe";
        internal static string FileName {get{return Path.Combine(Data.Root,"牧场连接.json");}}
        internal static string Origin(string id){return "chrome-extension://"+id+"/";}
        internal static bool Valid(string id){return id!=null&&Regex.IsMatch(id,@"\A[a-p]{32}\z");}
        internal static string Manifest(string id){
            if(!Valid(id))throw new ArgumentException("扩展 ID 不正确");
            return new JavaScriptSerializer().Serialize(new{
                name=Name,description="时令 · 共享窗沿牧场",type="stdio",
                path=Path.GetFullPath(Path.Combine(Data.Root,"runtime",Host)),allowed_origins=new[]{Origin(id)}
            });
        }
        internal static string Paired(){
            try{
                var file=new FileInfo(FileName);
                if(!file.Exists||file.Length>4096)return "";
                string raw=File.ReadAllText(file.FullName);
                var m=Regex.Match(raw,@"chrome-extension://([a-p]{32})/");
                if(!m.Success)return "";
                string id=m.Groups[1].Value;
                return raw==Manifest(id)?id:"";
            }catch(IOException){return "";}catch(UnauthorizedAccessException){return "";}
        }
    }
}
