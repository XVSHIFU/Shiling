using System;
using System.IO;
using System.Text;
using System.Net.Http;
using System.Net.Http.Headers;
using System.Collections.Generic;
using System.Linq;
using System.Security.Cryptography;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

namespace Shiling {
    // Only this app's explicit model settings are used. The bridge, extension
    // and exported themes have no reference to this store.
    internal sealed class BuddyModel {
        internal const string DefaultUrl="https://api.deepseek.com";
        internal const string DefaultModel="deepseek-flash";
        internal const string DefaultRole="你是住在窗沿上的小鲸，温柔、机灵，喜欢观察四季。用简洁自然的中文回应，通常说一两句，不用表情包。";
        internal static string StorePath {get{return Path.Combine(Data.Root,"小鲸.dpapi");}}
        static readonly byte[] Tag=Encoding.ASCII.GetBytes("shiling.buddy.v1");
        public string url {get;set;}
        public string model {get;set;}
        public string key {get;set;}
        public string role {get;set;}
        public int memory {get;set;}
        public bool auto {get;set;}
        public BuddyModel(){url=DefaultUrl;model=DefaultModel;role=DefaultRole;key="";memory=3;}
        public bool Ready {get{return !String.IsNullOrWhiteSpace(key);}}
        public bool DeepSeek {get{return url==DefaultUrl+"/chat/completions"||url==DefaultUrl+"/v1/chat/completions";}}
        internal class Notice : Exception {public Notice(string text):base(text){}}
        internal static JavaScriptSerializer Json(){return new JavaScriptSerializer{MaxJsonLength=1024*1024,RecursionLimit=20};}
        public static string Endpoint(string input){
            Uri u;
            var raw=(input??"").Trim();
            if(raw.Length>450||!Uri.TryCreate(raw,UriKind.Absolute,out u)||
               !(u.Scheme=="https"||u.Scheme=="http"&&
                    (u.Host=="localhost"||u.Host=="127.0.0.1"||u.Host=="[::1]"))||
               String.IsNullOrEmpty(u.Host)||u.Query!=""||u.Fragment!=""||u.UserInfo!=""||
               raw.Contains("\\")||raw.Any(Char.IsControl))
                throw new Notice("请用 HTTPS 接口地址，不带账号、参数或片段。本机可用 http://127.0.0.1 加端口。");
            string address=u.AbsoluteUri.TrimEnd('/');
            if(!address.EndsWith("/chat/completions",StringComparison.Ordinal))address+="/chat/completions";
            return address;
        }
        public static BuddyModel Read(){
            if(!File.Exists(StorePath))return new BuddyModel();
            byte[] bytes=null;
            try{
                if(new FileInfo(StorePath).Length>32768)throw new InvalidDataException();
                bytes=ProtectedData.Unprotect(File.ReadAllBytes(StorePath),Tag,DataProtectionScope.CurrentUser);
                var data=Json().Deserialize<BuddyModel>(Encoding.UTF8.GetString(bytes));
                if(data==null||!data.Ready||Endpoint(data.url)!=data.url||String.IsNullOrWhiteSpace(data.model))throw new InvalidDataException();
                return data;
            }catch(Exception){throw new Notice("无法用当前 Windows 账号打开模型配置。可重新填写并保存。");}
            finally{if(bytes!=null)Array.Clear(bytes,0,bytes.Length);}
        }
        public static BuddyModel Save(string address,string name,string provided,string role,int rounds,bool proactive){
            var target=Endpoint(address);
            var token=provided.Trim();
            if(token==""){
                var current=Read();
                if(!current.Ready)throw new Notice("请填写 API Key。");
                if(!String.Equals(target,current.url,StringComparison.Ordinal))
                    throw new Notice("接口地址已变更，请为新地址重新填写 API Key。");
                token=current.key;
            }
            if(name.Trim()==""||name.Length>120||name.Any(Char.IsControl))throw new Notice("请填写服务商提供的模型名。");
            if(token.Length>2048||token.Any(c=>c<33||c>126))throw new Notice("请检查 API Key 中的空格或换行。");
            if(role.Length>500)throw new Notice("角色说明请控制在 500 字以内。");
            var config=new BuddyModel{url=target,model=name.Trim(),key=token,
                role=role.Trim()==""?DefaultRole:role.Trim(),memory=Math.Max(0,Math.Min(rounds,8)),auto=proactive};
            var bytes=Encoding.UTF8.GetBytes(Json().Serialize(config));
            try{
                string temp=StorePath+".new";
                var encrypted=ProtectedData.Protect(bytes,Tag,DataProtectionScope.CurrentUser);
                File.WriteAllBytes(temp,encrypted);
                if(File.Exists(StorePath))File.Replace(temp,StorePath,null);else File.Move(temp,StorePath);
                return config;
            }catch(Exception){throw new Notice("模型配置未保存，请检查目录写入权限及 Windows 账号。");}
            finally{Array.Clear(bytes,0,bytes.Length);}
        }
        public static void Forget(){File.Delete(StorePath);}
        public class Turn {
            public string role {get;set;}
            public string content {get;set;}
            public Turn(){}
            public Turn(string r,string s){role=r;content=s;}
        }
        public class Choice {public Turn message {get;set;}}
        public class Account {public string currency {get;set;} public string total_balance {get;set;}}
        public class Reply {public Choice[] choices {get;set;} public Account[] balance_infos {get;set;}}
        public async Task<string> Send(string text,IList<Turn> turns,CancellationToken stop,bool balance=false){
            if(!Ready)throw new Notice("先在「模型」里保存 API Key 和模型名。");
            if(balance&&!DeepSeek)throw new Notice("余额只支持 DeepSeek 官方接口。");
            string target=balance?DefaultUrl+"/user/balance":Endpoint(url);
            try{
                using(var handler=new HttpClientHandler{AllowAutoRedirect=false,UseCookies=false,UseDefaultCredentials=false})
                using(var client=new HttpClient(handler){Timeout=TimeSpan.FromSeconds(45),MaxResponseContentBufferSize=1024*1024})
                using(var request=new HttpRequestMessage(balance?HttpMethod.Get:HttpMethod.Post,target)){
                    request.Headers.Authorization=new AuthenticationHeaderValue("Bearer",key);
                    if(!balance){
                        var messages=new List<Turn>{new Turn("system",role)};
                        messages.AddRange(turns.Skip(Math.Max(0,turns.Count-2*memory)));
                        messages.Add(new Turn("user",text));
                        var payload=Json().Serialize(new {model=model,messages=messages,stream=false,max_tokens=1024});
                        request.Content=new StringContent(payload,Encoding.UTF8,"application/json");
                    }
                    using(var response=await client.SendAsync(request,stop).ConfigureAwait(false)){
                        int code=(int)response.StatusCode;
                        if(code==401||code==403)throw new Notice("服务商拒绝授权，请检查 API Key 和模型权限。");
                        if(code==402)throw new Notice("服务商提示余额不足。");
                        if(code==429)throw new Notice("请求过于频繁或已达限额，请稍后再试。");
                        if(code>=300&&code<400)throw new Notice("服务商返回了重定向。请直接填写最终接口地址。");
                        if(!response.IsSuccessStatusCode)throw new Notice("服务商返回 HTTP "+code+"，请检查接口地址和模型名。");
                        var raw=await response.Content.ReadAsStringAsync().ConfigureAwait(false);
                        var data=Json().Deserialize<Reply>(raw);
                        if(balance){
                            if(data!=null&&data.balance_infos!=null){
                                var info=String.Join("  ·  ",data.balance_infos.Where(a=>a!=null&&(a.currency=="CNY"||a.currency=="USD")&&
                                    !String.IsNullOrEmpty(a.total_balance)&&a.total_balance.Length<20&&a.total_balance.All(c=>Char.IsDigit(c)||c=='.'||c=='-'))
                                    .Select(a=>a.total_balance+" "+a.currency));
                                if(info!="")return "可用余额  "+info;
                            }
                            throw new Notice("服务商未返回可用余额。");
                        }
                        if(data==null||data.choices==null||data.choices.Length==0||data.choices[0]==null||
                            data.choices[0].message==null||String.IsNullOrWhiteSpace(data.choices[0].message.content))
                            throw new Notice("没有收到可显示的回复，请检查模型兼容性。");
                        var reply=data.choices[0].message.content.Trim();
                        if(reply.Length>12000)reply=reply.Substring(0,12000)+"…";
                        return reply.Replace(key,"••••");
                    }
                }
            }catch(Notice){throw;}
            catch(OperationCanceledException){throw new Notice(stop.IsCancellationRequested?"已停止。":"等了 45 秒，服务商还没有回复。");}
            catch(HttpRequestException){throw new Notice("无法连接模型服务，请检查网络、地址及证书。");}
            catch(Exception){throw new Notice("服务商的返回内容不符合 Chat Completions 格式。");}
        }
    }
}
