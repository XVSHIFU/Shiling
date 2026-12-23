using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;

namespace Shiling {
    partial class Panel {
        static readonly string[] Seeds={"胡萝卜","小萝卜","向日葵"};
        static readonly string[] Furniture={"木屋","风车","果树","草地"};
        static int Crop {get{return Math.Max(0,Math.Min(2,Data.Number("crop",0)));}}
        static int Prop {get{return Math.Max(0,Math.Min(3,Data.Number("prop",0)));}}
        static long UtcNow(){return (DateTime.UtcNow.Ticks-621355968000000000L)/TimeSpan.TicksPerMillisecond;}
        static long Elapsed(string key){
            long n;var now=UtcNow();
            return Int64.TryParse(Data.Get(key),out n)&&n>0&&n<=now?now-n:-1;
        }
        float AgeHours(){return Math.Max(0,Elapsed("planted"))/3600000f;}
        float FeedAge(){long delta=Elapsed("fed");return delta<0||delta>5500?-1:delta/1000f;}
        int pendingSeed=-1;
        long nextGrowth;
        int lastGrowth=-1;
        bool lastNight;
        TextBlock gardenNote,gardenLabel;
        int Stage(){var t=AgeHours();return t>=24?3:t>=6?2:t>=.5?1:0;}
        string GrowthNote(){
            if(Elapsed("planted")<0)return "种下一小畦菜，等小兔来做客";
            int stage=Stage();
            string label=new[]{"刚播种","已发芽","正在长叶",Crop==2?"花开了":"成熟了"}[stage];
            return Seeds[Crop]+"  ·  "+label;
        }
        void RefreshGrowth(bool force=false){
            if(!FarmScene||(!force&&watch.ElapsedMilliseconds<nextGrowth))return;
            nextGrowth=watch.ElapsedMilliseconds+15000;
            // Update in place so crossing a growth threshold keeps focus, draft and seed choice.
            if(lastGrowth!=Stage()||lastNight!=Night){
                PaintHeader();
                if(still||frameRate<=0)Draw();
            }
            if(gardenLabel!=null)gardenLabel.Text=GrowthNote();
            if(gardenNote!=null)gardenNote.Text=NextHarvest();
        }
        string NextHarvest(){
            if(Elapsed("planted")<0)return "播种半小时后发芽，6 小时长叶，24 小时后长成。";
            int s=Stage();
            if(s==3)return "已经长成。保留它，或再种一茬。";
            var next=new[]{.5,6.0,24.0}[s];
            int left=Math.Max(1,(int)Math.Ceiling((next-AgeHours())*60));
            string eta=left<60?left+" 分钟":left/60+" 小时"+(left%60>0?" "+(left%60)+" 分钟":"");
            return "再过 "+eta+new[]{" 发芽。"," 长叶。",Crop==2?" 开花。":" 成熟。"}[s];
        }
        void Feed(){
            if(!Save("fed",UtcNow()))return;
            still=false;quietUntil=0;storyTime=0;PaintHeader();Draw();SetClock();
            Say(frameRate==0?"给小兔放了一根胡萝卜":"小兔来吃胡萝卜了");
        }
        void Plant(){
            int seed=pendingSeed>=0?pendingSeed:Crop;
            if(!Save("crop",seed,"planted",UtcNow(),"pasture",1))return;
            pendingSeed=-1;Build(true);Say("已种下"+Seeds[seed]+"，牧场已开启");
        }
        void ToggleFarm(bool on){
            bool ok=on&&Elapsed("planted")<0?Save("pasture",1,"planted",UtcNow(),"crop",Crop):Save("pasture",on?1:0);
            if(ok){Build(true);Say(on?"已在输入框旁开启牧场":"已切回季节动效，作物会继续生长");}
        }
        void FarmPage(){
            HomePage();
            bool enabled=Data.Flag("pasture",false);
            var head=Put(body,MarginOf(Columns(-1,0),0,16,0,9));
            Put(head,Label("我的小田",16,"Ink",600));
            Put(head,Switch("显示在输入框","在输入框上显示牧场",enabled,ToggleFarm),1);
            var group=Group();
            var box=Put(group,MarginOf(Columns(-1,0),0,13,0,13));
            var status=Put(box,Stack());
            if(Elapsed("planted")<0)Put(status,Label("选择第一批种子",14,"Ink",500));
            else gardenLabel=Put(status,Label(GrowthNote(),14,"Ink",500));
            gardenNote=Put(status,MarginOf(Body(NextHarvest(),12,"Mute"),0,3));
            var controls=Put(box,Stack(true),1);
            Put(controls,Choice("选择种子",Seeds,pendingSeed<0?Crop:pendingSeed,i=>pendingSeed=i,113));
            var sow=Put(controls,MarginOf(ActionButton(Elapsed("planted")<0?"播种":"重新播种",Plant,
                "在这一块地上从头种植，播种后会切换到牧场","primary"),8));
            sow.MinWidth=83;sow.Height=33;
            Item(group,"布置","留出中间的位置，能看清工作状态。",
                Segment(Furniture,Prop,i=>{if(Save("prop",i))Build(true);}));
            Item(group,"菜畦位置","小兔在菜地边活动，另一侧留给小景。",
                Segment(new[]{"左边","右边"},Data.Flag("reverse",false)?1:0,i=>{if(Save("reverse",i))Build(true);}));
            Put(body,MarginOf(Body("关掉牧场后，作物照常生长。重新播种会替换当前作物。也可以在托盘图标上右击，随时喂小兔。",12,"Mute"),1,10));
            Put(body,Rule(14,14));
            SetupLink();
        }
    }
}
