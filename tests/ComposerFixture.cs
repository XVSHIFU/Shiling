using System;
using System.Windows;
using System.Windows.Automation.Peers;
using System.Windows.Controls;
using System.Windows.Interop;
using System.Windows.Media;

// A fake, empty composer with a menu in the same window, matching the geometry
// and control types seen in the desktop client. Runs on a private desktop.
class FixturePeer : FrameworkElementAutomationPeer {
    string className;
    AutomationControlType type;
    internal FixturePeer(FrameworkElement owner,string name,AutomationControlType kind):base(owner){
        className=name;type=kind;
    }
    protected override string GetClassNameCore(){return className;}
    protected override AutomationControlType GetAutomationControlTypeCore(){return type;}
    protected override bool IsContentElementCore(){return true;}
    protected override bool IsControlElementCore(){return true;}
}

class FixturePanel : Canvas {
    internal string Role;
    internal AutomationControlType Kind;
    protected override AutomationPeer OnCreateAutomationPeer(){return new FixturePeer(this,Role,Kind);}
}
class ComposerFixture : Window {
    FixturePanel menu;
    Expander trigger;
    const int Mode = 0x8000+231;
    void Place(FrameworkElement node,Canvas canvas,double x,double y,double w,double h){
        node.Width=w;node.Height=h;Canvas.SetLeft(node,x);Canvas.SetTop(node,y);
        canvas.Children.Add(node);
    }
    ComposerFixture(){
        WindowStyle=WindowStyle.None;ResizeMode=ResizeMode.NoResize;ShowActivated=false;ShowInTaskbar=false;
        WindowStartupLocation=WindowStartupLocation.Manual;Left=8;Top=8;Width=908;Height=570;
        Canvas root=new Canvas();Content=root;
        var panel=new FixturePanel{Role="ComposerLayoutBody",Kind=AutomationControlType.Group,Background=Brushes.White};
        Place(panel,root,64,416,736,98);
        Place(new FixturePanel{Role="ProseMirror",Kind=AutomationControlType.Edit,Background=Brushes.White},panel,14,8,695,34);
        trigger=new Expander();
        Place(trigger,panel,502,62,155,28);
        menu=new FixturePanel{Role="TestMenu",Kind=AutomationControlType.Menu,Background=Brushes.Gray,Visibility=Visibility.Collapsed};
        Place(menu,root,465,374,255,97);
        SourceInitialized+=(s,e)=>HwndSource.FromHwnd(new WindowInteropHelper(this).Handle).AddHook(Hook);
    }
    IntPtr Hook(IntPtr h,int msg,IntPtr w,IntPtr l,ref bool handled){
        if(msg!=Mode)return IntPtr.Zero;
        int state=w.ToInt32();
        trigger.IsExpanded=state!=0;
        // state 4 = opening transition with no menu bounds yet.
        menu.Visibility=(state==0||state==4)?Visibility.Collapsed:Visibility.Visible;
        Canvas.SetTop(menu,state==3?120:374);
        Canvas.SetLeft(menu,state==2?44:465);
        UpdateLayout();handled=true;
        return new IntPtr(1);
    }
    [STAThread] static void Main(){new Application().Run(new ComposerFixture());}
}
