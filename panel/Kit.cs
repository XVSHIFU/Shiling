using System;
using System.IO;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Automation;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;
using System.Windows.Markup;
using System.Collections.Generic;
using System.Reflection;
using Microsoft.Win32;


namespace Shiling {
    // All sizes in device independent pixels. Templates live in Controls.xaml.
    partial class Panel : Window {
        bool dark;
        static Dictionary<string,BitmapImage> cache=new Dictionary<string,BitmapImage>();
        static BitmapImage Asset(string name) {
            BitmapImage b;
            if(cache.TryGetValue(name,out b))return b;
            b=new BitmapImage();
            using(var stream=Assembly.GetExecutingAssembly().GetManifestResourceStream(name)){
                b.BeginInit();b.StreamSource=stream;b.CacheOption=BitmapCacheOption.OnLoad;b.EndInit();b.Freeze();
            }
            cache[name]=b;
            return b;
        }
        static Brush Hex(string hex){
            var b=new SolidColorBrush((Color)ColorConverter.ConvertFromString("#"+hex));b.Freeze();return b;
        }
        static Brush Ink(string s){return (Brush)Application.Current.Resources[s]??Hex(s);}
        void Palette(bool? force=null){
            string mode=Data.Get("mode","system");
            dark=force??(mode=="dark"||(mode=="system"&&
                Convert.ToInt32(Registry.GetValue(@"HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize","AppsUseLightTheme",1)??1)==0));
            var r=Application.Current.Resources;
            if(!r.Contains("KeyFocus"))Application.Current.Resources=r=(ResourceDictionary)XamlReader.Parse(Data.Read("controls"));
            string[] set={
                "Ink 192B30 EDF4F4","Second 57676D B1BEC2","Mute 63747A A4B5BB","Dim 93A3A8 687C83",
                "Paper FFFFFF 202B30","Soft F4F7F7 172126","Page FDFEFE 1C262B","Side EEF4F3 141E23",
                "Accent 10786F 339889","Active 09665E 8BE2CE","Tint DCEFEB 25413F","Line DFE7E7 354349",
                "Edge D3DFDF 43545A","Hover 130F6968 19C2FFF6","Press 23105F5E 2BC2FFF6"};
            foreach(string row in set){
                var parts=row.Split(' ');r[parts[0]]=Hex(parts[dark?2:1]);
            }
            Spectrum(r);
            Background=Ink("Page");Foreground=Ink("Ink");
        }
        static Thickness Pad(double x,double y=0,double r=0,double b=0){return new Thickness(x,y,r,b);}
        static T MarginOf<T>(T e,double l,double t=0,double r=0,double b=0)where T:FrameworkElement{e.Margin=Pad(l,t,r,b);return e;}
        static T Put<T>(System.Windows.Controls.Panel p,T e,int col=0,int row=0)where T:UIElement{
            if(col!=0)Grid.SetColumn(e,col);if(row!=0)Grid.SetRow(e,row);p.Children.Add(e);return e;
        }
        static GridLength SizeOf(double x){return x==0?GridLength.Auto:x<0?new GridLength(-x,GridUnitType.Star):new GridLength(x);}
        static Grid Columns(params double[] sizes){
            var g=new Grid();foreach(double width in sizes)g.ColumnDefinitions.Add(new ColumnDefinition{Width=SizeOf(width)});return g;
        }
        static Grid Rows(params double[] sizes){
            var g=new Grid();foreach(double height in sizes)g.RowDefinitions.Add(new RowDefinition{Height=SizeOf(height)});return g;
        }
        static StackPanel Stack(bool row=false){return new StackPanel{Orientation=row?Orientation.Horizontal:Orientation.Vertical};}
        static TextBlock Label(string str,double size=14,string key="Ink",int weight=400){
            var t=new TextBlock{Text=str,FontSize=size,Foreground=Ink(key),FontWeight=FontWeight.FromOpenTypeWeight(weight),
                TextTrimming=TextTrimming.CharacterEllipsis,VerticalAlignment=VerticalAlignment.Center};
            return t;
        }
        static TextBlock Body(string str,double size=13,string key="Second"){
            var text=Label(str,size,key);
            text.TextWrapping=TextWrapping.Wrap;text.LineHeight=size*1.68;text.TextTrimming=TextTrimming.None;return text;
        }
        static Border Box(UIElement child,string bg="Paper",double rad=10,string outline=null){
            return new Border{Background=Ink(bg),CornerRadius=new CornerRadius(rad),Child=child,
                BorderBrush=outline==null?null:Ink(outline),BorderThickness=new Thickness(outline==null?0:1)};
        }
        static Border Rule(double top=0,double bottom=0){return MarginOf(new Border{Background=Ink("Line"),Height=1},0,top,0,bottom);}
        static void TitleOf(FrameworkElement e,string a){AutomationProperties.SetName(e,a);}
        static Button ActionButton(object content,Action fn,string hint="",string kind="plain"){
            var b=new Button{Content=content,Background=Brushes.Transparent,Foreground=Ink("Ink"),HorizontalContentAlignment=HorizontalAlignment.Center,
                VerticalContentAlignment=VerticalAlignment.Center,FontSize=13,VerticalAlignment=VerticalAlignment.Center};
            if(kind=="outline"){b.Background=Ink("Paper");b.BorderThickness=new Thickness(1);}
            if(kind=="primary"){b.Background=Ink("Accent");b.Foreground=Ink("OnAccent");b.FontWeight=FontWeights.SemiBold;}
            if(kind=="active"){b.Background=Ink("Tint");b.Foreground=Ink("Active");b.FontWeight=FontWeights.SemiBold;}
            if(hint!=""){TitleOf(b,hint);b.ToolTip=hint;}
            if(fn!=null)b.Click+=delegate{fn();};return b;
        }
        static CheckBox Switch(string text,string a11y,bool on,Action<bool> f){
            var check=new CheckBox{IsChecked=on,Foreground=Ink("Second"),VerticalAlignment=VerticalAlignment.Center,FontSize=13};
            if(text!="")check.Content=text;
            TitleOf(check,a11y);
            check.Click+=delegate{f(check.IsChecked==true);};return check;
        }
        static readonly Dictionary<string,string> glyphs=new Dictionary<string,string>{
            {"preview","M3 13L3 11A9 9 0 1 1 12 21L10 21M4 20L9 15M7 17L4 14M6 18L9 19 M11 10Q15 11 16 6Q17 11 21 10Q17 11 16 15Q15 11 11 10"},
            {"themes","M4 3H10V12H4Z M14 3H20V8H14Z M4 16H10V21H4Z M14 12H20V21H14Z"},
            {"apps","M3 6Q3 4 5 4H19Q21 4 21 6V15Q21 17 19 17H5Q3 17 3 15Z M8 21H16 M12 17V21 M3 8H21"},
            {"settings","M3 6H7M11 6H21 M3 12H14M18 12H21 M3 18H6M10 18H21 M7 6A2 2 0 1 0 11 6A2 2 0 1 0 7 6 M14 12A2 2 0 1 0 18 12A2 2 0 1 0 14 12 M6 18A2 2 0 1 0 10 18A2 2 0 1 0 6 18"},
            {"help","M3 12A9 9 0 1 0 21 12A9 9 0 1 0 3 12M9 9C9 5 16 5 15 10C14 12 12 11 12 14 M12 17V17.3"},
            {"min","M5 12H19"},{"max","M5 5H19V19H5Z"},{"close","M5 5L19 19 M19 5L5 19"},
            {"exit","M12 2V11M7 5A8 8 0 1 0 17 5"},{"down","M6 10L12 16L18 10"},{"next","M10 6L16 12L10 18"},
            {"back","M14 6L8 12L14 18"},
            {"moon","M21 14A9 9 0 0 1 10 3A8 8 0 1 0 21 14Z"},
            {"sun","M7 12A5 5 0 1 0 17 12A5 5 0 1 0 7 12 M12 2V4 M12 20V22 M2 12H4 M20 12H22 M5 5L6.5 6.5 M17.5 17.5L19 19 M5 19L6.5 17.5 M17.5 6.5L19 5"},
            {"pause","M8 5V19 M16 5V19"},{"play","M7 4L19 12L7 20Z"},
            {"tick","M4 13L9 18L20 6"},{"reset","M4 4V10H10 M4 10A8 8 0 1 1 6 18"},
            {"save","M12 3V16M7 11L12 16L17 11 M4 15V20H20V15"},{"load","M12 16V3M7 8L12 3L17 8 M4 15V20H20V15"},
            {"edit","M4 16L4 20L8 20L21 7L17 3Z M14 6L18 10 M12 20H20"},
            {"link","M13 4H20V11 M20 4L10 14 M9 5H4V20H19V15"},
            {"pick","M4 9V4H9 M15 4H20V9 M20 15V20H15 M9 20H4V15 M12 9V15M9 12H15"},
            {"calendar","M5 5H19Q21 5 21 7V19Q21 21 19 21H5Q3 21 3 19V7Q3 5 5 5 M8 3V7 M16 3V7 M3 10H21 M8 15H11"},
            {"paint","M6 18Q-1 9 7 5C15 1 23 8 20 14Q19 16 15 15C11 14 15 21 10 20Q7 20 6 18 M8 10V10.5 M12 8V8.5 M16 10V10.5"},
            {"farm","M2 20H22 M12 20V13Q13 5 21 5Q21 14 12 14 M12 15Q4 16 3 8Q10 8 12 15Z M6 4V5"},
            {"friend","M3 12Q5 7 10 8Q14 8 17 13Q19 9 22 10Q22 14 18 15Q14 21 6 18Q2 16 3 12Z M7 12V12.6 M9 6Q8 3 6 3 M11 6Q12 3 15 3"},
            {"replay","M3 11A9 9 0 1 0 6 5L3 8 M3 3V8H8 M10 9V16L16 12Z"},
            {"clear","M3 6H21 M6 6L7 21H17L18 6M9 6V3H15V6M10 10V17M14 10V17"},
            {"dot","M12 7A5 5 0 1 0 12 17A5 5 0 1 0 12 7"},
            {"copy","M9 8H19Q21 8 21 10V19Q21 21 19 21H10Q8 21 8 19V10Q8 8 10 8Z M5 16Q3 16 3 14V5Q3 3 5 3H14Q16 3 16 5"},
            {"folder","M3 5H9L12 8H21V19H3Z M3 11H21"},
            {"snow","M12 2V22 M3 7L21 17 M3 17L21 7 M9 4L12 7L15 4 M9 20L12 17L15 20 M3 11L7 9L6 5 M18 19L17 15L21 13 M3 13L7 15L6 19 M18 5L17 9L21 11"}
        };
        static Viewbox Glyph(string key,string color="Second",double size=18){
            var g=new Grid{Width=24,Height=24};
            Put(g,new System.Windows.Shapes.Path{Data=Geometry.Parse(glyphs[key]),Stroke=Ink(color),StrokeThickness=key=="pause"?2.9:1.7,
                StrokeStartLineCap=PenLineCap.Round,StrokeEndLineCap=PenLineCap.Round,StrokeLineJoin=PenLineJoin.Round});
            return new Viewbox{Child=g,Width=size,Height=size,VerticalAlignment=VerticalAlignment.Center};
        }
        static Button IconButton(string key,string title,Action fn,double side=31,string color="Second",double size=17){
            var b=ActionButton(Glyph(key,color,size),fn,title);
            b.Height=b.Width=side;b.Padding=new Thickness(0);return b;
        }
        static StackPanel LineLabel(string name,string key,string color="Second",double size=13){
            var s=Stack(true);Put(s,Glyph(key,color,size+4));Put(s,MarginOf(Label(name,size,color),7));return s;
        }
        static FrameworkElement Choice(string name,string[] items,int n,Action<int> cb,double width=120){
            n=Math.Max(0,Math.Min(n,items.Length-1));
            var row=Columns(-1,0);
            var label=Put(row,Label(items[n],13));
            Put(row,MarginOf(Glyph("down","Second",14),6),1);
            var b=ActionButton(row,null,"","outline");
            b.Height=33;b.Width=width;b.HorizontalContentAlignment=HorizontalAlignment.Stretch;
            b.Padding=new Thickness(11,3,8,3);TitleOf(b,name);
            var p=new Popup{PlacementTarget=b,Placement=PlacementMode.Bottom,VerticalOffset=3,StaysOpen=false,AllowsTransparency=true};
            var list=new ListBox{BorderThickness=new Thickness(0),FontFamily=b.FontFamily,Background=Brushes.Transparent,FontSize=13,
                 Foreground=Ink("Ink"),ItemsSource=items,SelectedIndex=n,Padding=new Thickness(0),MaxHeight=270};
            ScrollViewer.SetHorizontalScrollBarVisibility(list,ScrollBarVisibility.Disabled);
            var border=Box(list,"Paper",8,"Edge");border.Width=Math.Max(width,104);border.Padding=new Thickness(4);p.Child=border;
            Action accept=delegate{
                int k=list.SelectedIndex;p.IsOpen=false;b.Focus();
                if(k>=0&&n!=k){label.Text=items[n=k];cb(k);}
            };
            list.PreviewKeyDown+=(s,e)=>{if(e.Key==Key.Escape){p.IsOpen=false;b.Focus();e.Handled=true;}
                if(e.Key==Key.Enter){accept();e.Handled=true;}};
            list.AddHandler(ListBoxItem.MouseLeftButtonUpEvent,new MouseButtonEventHandler((s,e)=>{
                if(ItemsControl.ContainerFromElement(list,e.OriginalSource as DependencyObject)!=null)accept();}),true);
            b.Click+=delegate{
                list.FontFamily=b.FontFamily;list.SelectedIndex=n;
                p.IsOpen=true;list.ScrollIntoView(list.SelectedItem);list.UpdateLayout();
                var el=list.ItemContainerGenerator.ContainerFromIndex(n) as FrameworkElement;
                if(el!=null)el.Focus();else list.Focus();
            };
            return b;
        }
        static Border Segment(string[] items,int current,Action<int> selected){
            var s=Stack(true);
            for(int i=0;i<items.Length;i++){
                int n=i;var b=Put(s,ActionButton(items[n],()=>selected(n)));
                b.Padding=new Thickness(14,5,14,5);b.Height=30;
                if(n==current){
                    b.Background=Ink("Paper");b.Foreground=Ink("Active");b.FontWeight=FontWeights.SemiBold;
                    b.BorderThickness=new Thickness(1);b.BorderBrush=Ink("Line");
                }else b.Foreground=Ink("Second");
            }
            var outer=Box(s,"Side",9);outer.Padding=new Thickness(3);outer.VerticalAlignment=VerticalAlignment.Center;
            outer.HorizontalAlignment=HorizontalAlignment.Left;return outer;
        }
    }
}
