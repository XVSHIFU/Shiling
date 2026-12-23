using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Threading;
using System.Threading.Tasks;
namespace Shiling {
    static class ModelChecks {
        static void Reject(Action act){
            try{act();}catch(BuddyModel.Notice){return;}
            throw new Exception("Expected model configuration rejection");
        }
        public static void Run(){
            if(BuddyModel.Read().Ready)throw new Exception("API without configuration");
            foreach(var bad in new[]{"http://example.com","https://account@example.com","ftp://localhost","https://localhost/?secret=x",
                "http://localhost.example.net/","http://127.0.0.2","http://localhost@service.example.test"})
                Reject(()=>BuddyModel.Endpoint(bad));
            if(BuddyModel.Endpoint("https://api.deepseek.com/v1/")!="https://api.deepseek.com/v1/chat/completions")
                throw new Exception("wrong endpoint");
            var tcp=new TcpListener(IPAddress.Loopback,0);tcp.Start();
            try{
                var endpoint="http://127.0.0.1:"+((IPEndPoint)tcp.LocalEndpoint).Port+"/v1";
                const string dummy="test-local-dummy-key-724";
                var cfg=BuddyModel.Save(endpoint,"test-local",dummy,"测试角色",1,false);
                cfg=BuddyModel.Read();
                if(!cfg.Ready||cfg.key!=dummy||cfg.auto||cfg.memory!=1||
                    Encoding.UTF8.GetString(File.ReadAllBytes(BuddyModel.StorePath)).Contains(dummy)||
                    Data.ExportText("a").Contains(dummy)||Data.values.Any(k=>k.Value.Contains(dummy)))throw new Exception("key isolation");
                Reject(()=>BuddyModel.Save("https://other.example.test","other","","",0,false));
                Reject(()=>BuddyModel.Save(endpoint,"test","bad\nkey","",1,false));
                var previous=new[]{new BuddyModel.Turn("user","never-send-this"),new BuddyModel.Turn("assistant","omit-me"),
                    new BuddyModel.Turn("user","prior"),new BuddyModel.Turn("assistant","previous")};
                for(int i=0;i<4;i++){
                    int n=i;
                    var serve=Task.Run(delegate{
                        using(var socket=tcp.AcceptTcpClient())
                        using(var stream=socket.GetStream())
                        using(var r=new StreamReader(stream,new UTF8Encoding(false))){
                            socket.ReceiveTimeout=5000;int len=0;string line;bool token=false;
                            if(r.ReadLine()!="POST /v1/chat/completions HTTP/1.1")throw new Exception("chat path");
                            while(!String.IsNullOrEmpty(line=r.ReadLine())){
                                if(line.StartsWith("Content-Length:",StringComparison.OrdinalIgnoreCase))len=int.Parse(line.Split(':')[1].Trim());
                                if(line=="Authorization: Bearer "+dummy)token=true;
                                if(line.StartsWith("Expect: 100")){var ack=Encoding.ASCII.GetBytes("HTTP/1.1 100 Continue\r\n\r\n");stream.Write(ack,0,ack.Length);}
                            }
                            if(len==0||len>1500||!token)throw new Exception("chat headers");
                            string body="";
                            while(Encoding.UTF8.GetByteCount(body)<len){int ch=r.Read();if(ch<0)throw new EndOfStreamException();body+=(char)ch;}
                            if(body.Contains("never-send-this")||body.Contains("omit-me")||body.Contains(dummy)||
                                !body.Contains("previous")||!body.Contains("测试角色")||!body.Contains("问候"))throw new Exception("chat context");
                            var reply=n==0?"{\"choices\":[{\"message\":{\"role\":\"assistant\",\"content\":\"窗边见。\"}}]}":"{}";
                            var status=n==1?"302 Found\r\nLocation: http://127.0.0.1:1/refuse":n==2?"401 Unauthorized":"200 OK";
                            byte[] b=Encoding.UTF8.GetBytes("HTTP/1.1 "+status+"\r\nContent-Type: application/json;charset=utf-8\r\nConnection: close\r\nContent-Length: "+
                                Encoding.UTF8.GetByteCount(reply)+"\r\n\r\n"+reply);
                            stream.Write(b,0,b.Length);
                        }
                    });
                    using(var stop=new CancellationTokenSource(TimeSpan.FromSeconds(6))){
                        try{
                            var reply=cfg.Send("问候",previous,stop.Token).GetAwaiter().GetResult();
                            if(i!=0||reply!="窗边见。")throw new Exception("bad reply");
                        }catch(BuddyModel.Notice e){
                            if(i==0||!e.Message.Contains(i==1?"重定向":i==2?"拒绝":"可显示"))throw;
                        }
                    }
                    if(!serve.Wait(5000)||tcp.Pending())throw new Exception("test response pending");
                }
            }finally{tcp.Stop();BuddyModel.Forget();}
            if(File.Exists(BuddyModel.StorePath))throw new Exception("did not clear API key");
            Console.WriteLine("Model settings, local request/response, history, errors and redirects OK");
        }
    }
}
