using System;
using System.IO;
using System.Text;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using Microsoft.Win32;

namespace Shiling {
    static class LinkPreferences {
        // Edge also checks the Chrome user key. Nothing is registered on app startup.
        const string Key=@"Software\Google\Chrome\NativeMessagingHosts\"+PlotLink.Name;
        static string Registered(){
#if QA
            return qaRegistration;
#else
            using(var key=Registry.CurrentUser.OpenSubKey(Key)){
                if(key==null)return "";
                var value=key.GetValue(null,null,RegistryValueOptions.DoNotExpandEnvironmentNames) as string;
                if(value==null||key.ValueCount!=1||key.SubKeyCount!=0)
                    throw new InvalidOperationException("注册信息已更改，请先检查旧版时令");
                return value;
            }
#endif
        }
#if QA
        static string qaRegistration="";
#endif
        static void Register(bool enable){
#if QA
            qaRegistration=enable?PlotLink.FileName:"";
#else
            if(enable){
                using(var key=Registry.CurrentUser.CreateSubKey(Key))key.SetValue("",PlotLink.FileName,RegistryValueKind.String);
            }else if(String.Equals(Registered(),PlotLink.FileName,StringComparison.OrdinalIgnoreCase)){
                Registry.CurrentUser.DeleteSubKey(Key,false);
            }
#endif
        }
        public static string Linked(){
            try{return String.Equals(Registered(),PlotLink.FileName,StringComparison.OrdinalIgnoreCase)?PlotLink.Paired():"";}
            catch(Exception){return "";}
        }
        public static void Pair(string id){
            if(!PlotLink.Valid(id))throw new InvalidOperationException("请粘贴「时令」扩展的 32 位 ID");
            var path=Registered();
            if(path!=""&&!String.Equals(path,PlotLink.FileName,StringComparison.OrdinalIgnoreCase)&&File.Exists(path))
                throw new InvalidOperationException("另一份时令已连接，请先在原目录断开");
            if(File.Exists(PlotLink.FileName)){
                if(PlotLink.Paired()!=id)throw new InvalidOperationException("已存在连接文件，请先断开旧连接");
            }else{
                using(var f=new FileStream(PlotLink.FileName,FileMode.CreateNew,FileAccess.Write))
                using(var writer=new StreamWriter(f,new UTF8Encoding(false)))writer.Write(PlotLink.Manifest(id));
            }
            try{Register(true);}
            catch{if(PlotLink.Paired()==id)File.Delete(PlotLink.FileName);throw;}
        }
        public static void Unpair(){
            Register(false);
            if(PlotLink.Paired()!="")File.Delete(PlotLink.FileName);
        }
    }

    partial class Panel {
        bool pairing;
        void SetupLink(){
            var group=Group();
            string linked=LinkPreferences.Linked();
            if(linked!=""){
                Item(group,"已允许时令扩展共享","扩展 ID  "+linked+"。回到扩展的「窗沿」页点「连接」。移动或删除时令前请先断开。",ActionButton("断开",()=>{
                    try{LinkPreferences.Unpair();pairing=false;Build(true);Say("已撤销网页访问，桌面作物保留");}
                    catch(Exception){Say("未能移除连接，请检查目录权限");}
                },"","outline"));
                return;
            }
            if(!pairing){
                Item(group,"连接时令扩展","共用本机牧场，网页伙伴还可以套用桌面尺寸、打开时令对话。网页原有的田单独保留。",ActionButton("连接扩展",()=>{
                    pairing=true;Build(true);Dispatcher.BeginInvoke(new Action(()=>scroll.ScrollToEnd()));
                },"","outline"));
                return;
            }
            var col=Put(group,MarginOf(Stack(),0,13,0,13));
            Put(col,Label("连接自己的时令扩展",14,"Ink",500));
            Put(col,MarginOf(Body("在浏览器中打开时令，点「窗沿 → 复制 ID」。只粘贴自己的时令扩展 ID。允许后再回到扩展中点「连接」。",12,"Mute"),0,4));
            var row=Put(col,MarginOf(Columns(-1,0,0),0,9));
            var id=new TextBox{Background=Brushes.Transparent,Foreground=Ink("Ink"),BorderThickness=new Thickness(0),
                FontFamily=new FontFamily("Consolas"),CaretBrush=Ink("Ink"),FontSize=14,Padding=new Thickness(9,6,9,6),
                VerticalContentAlignment=VerticalAlignment.Center,MinWidth=220,MaxLength=128};
            TitleOf(id,"时令扩展 ID");Put(row,Box(id,"Side",7,"Edge"));
            Put(row,MarginOf(ActionButton("允许连接",()=>{
                try{LinkPreferences.Pair(id.Text.Trim());pairing=false;Build(true);Say("请回到浏览器扩展的「窗沿」页点「连接」");}
                catch(InvalidOperationException e){Say(e.Message);}
                catch(Exception){Say("连接失败，请检查当前文件夹与用户权限");}
            },"","primary"),8),1);
            Put(row,MarginOf(ActionButton("取消",()=>{pairing=false;Build(true);}),4),2);
            Put(col,MarginOf(Body("允许后会在当前 Windows 用户下登记本机通信程序，供扩展共享牧场、读取伙伴尺寸与位置偏好、打开时令对话。不会共享 API Key 或聊天内容。断开时移除登记。",12,"Mute"),0,7));
        }
    }
}
