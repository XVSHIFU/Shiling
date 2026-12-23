#include "companion.hpp"
#include "../core/companion_motion.h"
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shellscalingapi.h>
#include <windowsx.h>
#include <memory>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"shcore.lib")
#pragma comment(lib,"advapi32.lib")

namespace sl::buddy {
namespace {
namespace g=Gdiplus;
using Time=ULONGLONG;
struct Sprite { const wchar_t *key,*label,*group; int w,h,x,y,count; };
#include <companion.h>
constexpr int total=(int)std::size(sprites);
constexpr int sizes[]={93,124,186,248,310};
constexpr int fonts[]={13,15,17,20,22};
constexpr const wchar_t *places[]={L"跟随输入框",L"停在桌面",L"只在输入框旁"};
constexpr const wchar_t *groups[]={L"日常",L"表情",L"玩耍",L"工作",L"节令",L"进食",L"表演"};
constexpr const wchar_t *smallTalk[]={
    L"我在这儿，慢慢来。",L"今天也想在这里吹一会儿风。",L"给你留了一个靠窗的位置。",
    L"我去那边看看，马上回来。",L"有点困了，借你的窗沿靠一下。",L"今天的云有点像小鲸鱼。",
    L"刚才偷偷伸了个懒腰。",L"咕噜，给你吹个泡泡。"
};
struct Preferences {
    bool on=false,motion=true,roam=true,voice=true,sleep=false,model=false,dark=false;
    int size=124,font=15,place=0,rest=0,chatter=15,side=81;
    int px=INT_MIN,py=INT_MIN;
    int alarm=-1;
    Str note;
};
Preferences opt;
struct Due {Str id,title;long long stamp;};
std::vector<Due> todos;
std::map<Str,long long> announced;
Time nextReminderCheck=0;
Time since=0,until=0,nextScene=0,nextWord=0,nextBreak=0,walkStart=0;
HANDLE speaking=nullptr;
bool requesting=false;
HWND host=nullptr,pet=nullptr,balloon=nullptr;
ULONG_PTR token=0;
std::unique_ptr<g::Bitmap> sheet;
int lastSheet=-1,clip=0,lastDraw=-1,alarmStamp=0;
int x=0,y=0,freeX=0,freeY=0,roamOffset=0,walkFrom=0,walkTo=0;
float dpi=1;
bool floating=false,hasPosition=false,pressed=false,drag=false,menuOpen=false,caught=false;
POINT down{},pointer{};
shiling_motion::Body body;
double motionTime(){
    return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
bool moving(){return drag||caught||body.phase==shiling_motion::Placing||body.phase==shiling_motion::Flying;}
void setRate(){
    // A 12 fps sprite can move at display speed without decoding any extra frames.
    SetTimer(host,timer,(pressed||moving())?USER_TIMER_MINIMUM:opt.motion?1000/animationRate:200,nullptr);
}
Str speech;
int rnd(int max){
    static unsigned state=(unsigned)GetTickCount64()|1;
    state^=state<<13;state^=state>>17;state^=state<<5;
    return state%max;
}
int roundi(float f){return (int)std::lround(f);}
int bound(int v,int l,int r){return r<=l?l:std::clamp(v,l,r);}
int units(float v){return roundi(v*dpi);}
int lookupClip(const wchar_t* key){
    for(int i=0;i<total;i++)if(!wcscmp(key,sprites[i].key))return i;
    return 0;
}
struct Canvas {
    HDC dc=nullptr;
    HBITMAP bmp=nullptr;
    HGDIOBJ old=nullptr;
    BYTE *raw=nullptr;
    int w=0,h=0;
    void clear(){
        if(old)SelectObject(dc,old);
        if(bmp)DeleteObject(bmp);
        if(dc)DeleteDC(dc);
        dc=nullptr;bmp=nullptr;old=nullptr;raw=nullptr;w=h=0;
    }
    ~Canvas(){clear();}
    bool setup(int a,int b){
        if(a==w&&b==h&&raw)return true;
        clear();
        if(a<1||b<1||a>4096||b>2048)return false;
        BITMAPINFO fmt{};auto &ih=fmt.bmiHeader;
        ih.biSize=sizeof(ih);ih.biWidth=a;ih.biHeight=-b;
        ih.biPlanes=1;ih.biBitCount=32;ih.biCompression=BI_RGB;
        dc=CreateCompatibleDC(nullptr);
        bmp=CreateDIBSection(dc,&fmt,DIB_RGB_COLORS,(void**)&raw,nullptr,0);
        if(!bmp||!dc||!raw){clear();return false;}
        old=SelectObject(dc,bmp);w=a;h=b;return true;
    }
    void present(HWND target, int left,int top){
        POINT pos{left,top},at{};SIZE size{w,h};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        if(UpdateLayeredWindow(target,nullptr,&pos,&size,dc,&at,0,&blend,ULW_ALPHA)&&!IsWindowVisible(target))
            SetWindowPos(target,HWND_TOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    }
};
Canvas actor,bubble;
RECT monitor(POINT where,float& ratio){
    HMONITOR mon=MonitorFromPoint(where,MONITOR_DEFAULTTONEAREST);
    MONITORINFO m{sizeof(m)};GetMonitorInfoW(mon,&m);
    UINT h=96,v=96;
    if(FAILED(GetDpiForMonitor(mon,MDT_EFFECTIVE_DPI,&h,&v)))h=96;
    ratio=std::clamp(h/96.f,1.f,5.f);
    return m.rcWork;
}
void vanish(HWND wnd){if(wnd&&IsWindowVisible(wnd))ShowWindow(wnd,SW_HIDE);}
void select(int i){
    clip=(i<0||i>=total)?0:i;
    since=GetTickCount64();lastDraw=-1;
}
void cancelGesture(){
    bool active=moving();
    pressed=drag=caught=false;body.stop();
    if(GetCapture()==pet)ReleaseCapture();
    if(active)select(opt.sleep?3:0);
    setRate();
}
void land(){
    body.stop();roamOffset=0;walkStart=0;
    freeX=x;freeY=y;hasPosition=true;
    select(opt.sleep?3:0);setRate();
    nextScene=GetTickCount64()+26000+rnd(51000);
    // Commit exactly once, after settling. Other settings can change during a flight.
    Config c;
    if(c.patch({{L"buddyPlace",L"1"},{L"buddyX",std::to_wstring(x)},{L"buddyY",std::to_wstring(y)}})){
        opt.place=1;opt.px=x;opt.py=y;
        PostMessageW(host,Reload,0,0);
    }
}
void moveHand(POINT p){
    pointer=p;
    if(!drag&&(abs(down.x-p.x)>units(4)||abs(down.y-p.y)>units(4))){
        drag=true;walkStart=0;until=0;select(6);
        vanish(balloon);
    }
    if(drag)body.pull(float(p.x),float(p.y),motionTime());
}
void speak(const Str& words){
    speech=words;until=GetTickCount64()+std::clamp<Time>(3400+words.size()*196,4900,18000);
    bubble.clear();
}
void remember(const Str& key,int value){
    Config settings;
    if(settings.patch({{key,std::to_wstring(value)}}))PostMessageW(host,Reload,0,0);
}
void rest(bool nap){remember(L"buddySleep",nap?1:0);}
void blink(){
    if(opt.sleep){rest(false);return;}
    constexpr int clicks[]={1,7,8,10,14,9};
    walkStart=0;
    select(clicks[rnd((int)std::size(clicks))]);
    if(opt.voice)speak(smallTalk[rnd((int)std::size(smallTalk))]);
}
void choosePosition(int place){
    Config c;
    if(c.patch({{L"buddyPlace",std::to_wstring(place)},{L"buddyX",L""},{L"buddyY",L""}})){
        hasPosition=false;roamOffset=0;
        PostMessageW(host,Reload,0,0);
    }
}
// All pages use one ordinary popup. Destroy the previous page before creating
// the next one. No flyouts, no hover timers, and no second tray icon.
void showMenu(POINT at){
    if(menuOpen)return;menuOpen=true;
    int page=0,group=0,part=0;
    SetForegroundWindow(host);
    for(;;){
        HMENU m=CreatePopupMenu();
        auto add=[&](int n,const Str& text,bool checked=false){
            AppendMenuW(m,MF_STRING|(checked?MF_CHECKED:0),n,text.c_str());
        };
        auto line=[&](){AppendMenuW(m,MF_SEPARATOR,0,nullptr);};
        if(page!=0){add(1,L"‹  返回");line();}
        if(!page){
            add(2,L"和小鲸对话");add(3,opt.sleep?L"叫醒小鲸":L"休息一会儿");
            add(4,L"选个动作…");add(12,L"待办和笔记");line();
            add(5,L"伙伴大小   "+std::to_wstring(roundi(opt.size*100.f/124))+L"%");
            add(6,L"气泡字号   "+std::to_wstring(opt.font));
            add(7,L"停留位置…");
            add(8,L"自由漫游",opt.roam);add(9,L"主动说话",opt.voice);
            line();add(10,L"伙伴设置");add(11,L"隐藏伙伴");
        }else if(page==4){
            for(int i=0;i<(int)std::size(groups);i++)add(30+i,Str(groups[i])+L"…");
        }else if(page==5){
            for(int i=0;i<(int)std::size(sizes);i++)add(40+i,std::to_wstring(roundi(sizes[i]*100.f/124))+L"%"+(i==1?L"  默认":L""),opt.size==sizes[i]);
        }else if(page==6){
            for(int i=0;i<5;i++)add(50+i,std::to_wstring(fonts[i])+(i==1?L"  默认":L""),opt.font==fonts[i]);
        }else if(page==7){
            for(int i=0;i<3;i++)add(60+i,places[i],opt.place==i);
        }else{
            int n=0;
            if(part)add(21,L"上一页");
            for(int i=0;i<total;i++)if(!wcscmp(sprites[i].group,groups[group])){
                if(n>=part*8&&n<part*8+8)add(100+i,sprites[i].label,clip==i);
                n++;
            }
            if(n>part*8+8)add(22,L"下一页");
        }
        int r=TrackPopupMenuEx(m,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,at.x,at.y,host,nullptr);
        DestroyMenu(m);
        if(!r||!IsWindow(host))break;
        if(r==1){page=page==20?4:0;continue;}
        if(r==21||r==22){part+=r==21?-1:1;continue;}
        if(r>=4&&r<=7){page=r;continue;}
        if(r>=30&&r<37){part=0;group=r-30;page=20;continue;}
        if(r>=40&&r<45)remember(L"buddySize",sizes[r-40]);
        if(r>=50&&r<55)remember(L"buddyFont",fonts[r-50]);
        if(r>=60&&r<63)choosePosition(r-60);
        if(r>=100)play(r-100);
        if(r==2||r==10)PostMessageW(host,Friend,r==2?1:0,0);
        if(r==12)PostMessageW(host,Friend,2,0);
        if(r==3)rest(!opt.sleep);
        if(r==8)remember(L"buddyRoam",!opt.roam);
        if(r==9)remember(L"buddyVoice",!opt.voice);
        if(r==11)remember(L"buddy",0);
        break;
    }
    menuOpen=false;PostMessageW(host,WM_NULL,0,0);
}
void releaseHand(){
    bool moved=drag,grabbed=caught;
    pressed=drag=caught=false;
    if(moved)body.drop(motionTime(),opt.motion);
    else body.stop();
    if(GetCapture()==pet)ReleaseCapture();
    setRate();
    if(!moved){if(grabbed)land();else blink();}
}
LRESULT CALLBACK companionProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(h==balloon&&m==WM_NCHITTEST)return HTTRANSPARENT;
    if(h==pet)switch(m){
    case WM_RBUTTONUP:{
        if(pressed)return 0;
        if(moving())land();
        POINT pos{};GetCursorPos(&pos);showMenu(pos);return 0;
    }
    case WM_LBUTTONDBLCLK:
        if(moving()){cancelGesture();land();}
        else if(pressed)cancelGesture();
        PostMessageW(host,Friend,1,0);return 0;
    case WM_LBUTTONDOWN:
        if(pressed||!GetCursorPos(&down))return 0;
        pointer=down;caught=moving();pressed=true;
        body.grab(float(x),float(y),float(down.x),float(down.y),motionTime(),dpi);
        SetCapture(h);setRate();return 0;
    case WM_MOUSEMOVE:
        if(pressed){
            POINT p{};if(GetCursorPos(&p))moveHand(p);
        }
        return 0;
    case WM_LBUTTONUP:
        if(pressed){
            POINT p{};if(GetCursorPos(&p))moveHand(p);
            releaseHand();
        }
        return 0;
    case WM_CAPTURECHANGED:
    case WM_CANCELMODE:
        if(pressed)cancelGesture();
        return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
bool start(){
    if(token&&pet&&balloon)return true;
    g::GdiplusStartupInput input;
    if(!token&&g::GdiplusStartup(&token,&input,nullptr)!=g::Ok)return false;
    auto create=[](const wchar_t* cls,const wchar_t* title,bool pass){
        WNDCLASSW w{};w.hInstance=GetModuleHandleW(nullptr);w.lpszClassName=cls;w.style=CS_DBLCLKS;
        w.hCursor=LoadCursorW(nullptr,IDC_HAND);w.lpfnWndProc=companionProc;
        RegisterClassW(&w);
        return CreateWindowExW(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|(pass?WS_EX_TRANSPARENT:0),
            cls,title,WS_POPUP,0,0,1,1,nullptr,nullptr,w.hInstance,nullptr);
    };
    if(!pet)pet=create(L"Shiling.Buddy",L"时令 · 小鲸",false);
    if(!balloon)balloon=create(L"Shiling.Bubble",L"时令 · 小鲸气泡",true);
    return pet&&balloon;
}
void shape(g::GraphicsPath& p,float w,float h,float inset,float r,float shift=0){
    const float x=inset,y=inset+shift,d=r*2;
    p.AddArc(x,y,d,d,180,90);p.AddArc(w-x-d,y,d,d,270,90);
    p.AddArc(w-x-d,h-inset-d+shift,d,d,0,90);p.AddArc(x,h-inset-d+shift,d,d,90,90);
    p.CloseFigure();
}
// Letter sizes use monitor-independent units. The sprite scale never enters
// this function. Measure and draw using the same line breaking and font.
bool buildBubble(int available){
    g::Bitmap scratch(1,1,PixelFormat32bppPARGB);
    g::Graphics test(&scratch);test.SetTextRenderingHint(g::TextRenderingHintAntiAliasGridFit);
    g::Font font(L"Microsoft YaHei UI",dpi*opt.font,g::FontStyleRegular,g::UnitPixel);
    g::StringFormat fmt;fmt.SetTrimming(g::StringTrimmingEllipsisCharacter);
    fmt.SetAlignment(g::StringAlignmentNear);fmt.SetLineAlignment(g::StringAlignmentCenter);
    fmt.SetFormatFlags(g::StringFormatFlagsLineLimit);
    int side=units(12),vert=units(8),pad=units(6);
    int maxWidth=std::max(units(88),std::min(units(302),available-2*side-2*pad));
    int lineHeight=(int)std::ceil(font.GetHeight(&test));
    g::RectF region(0,0,(float)maxWidth,(float)lineHeight*5+units(3)),measure;
    test.MeasureString(speech.c_str(),-1,&font,region,&fmt,&measure);
    int tw=std::clamp((int)std::ceil(measure.Width)+units(3),units(12),maxWidth);
    region.Width=(float)tw;
    test.MeasureString(speech.c_str(),-1,&font,region,&fmt,&measure);
    int th=std::max(lineHeight,(int)std::ceil(measure.Height))+units(2);
    int w=tw+2*(side+pad),h=th+2*(vert+pad);
    if(!bubble.setup(w,h))return false;
    g::Bitmap output(w,h,4*w,PixelFormat32bppPARGB,bubble.raw);
    g::Graphics draw(&output);
    draw.Clear(g::Color(0,0,0,0));draw.SetSmoothingMode(g::SmoothingModeAntiAlias);
    draw.SetTextRenderingHint(g::TextRenderingHintAntiAliasGridFit);
    for(int i=4;i>=1;i--){
        g::GraphicsPath edge;shape(edge,(float)w,(float)h,pad-i*dpi,(11+i)*dpi,1.4f*dpi);
        g::SolidBrush shadow(g::Color(6,21,45,86));draw.FillPath(&shadow,&edge);
    }
    g::GraphicsPath outline;
    shape(outline,(float)w,(float)h,(float)pad,11*dpi);
    g::Pen pen(opt.dark?g::Color(236,73,91,124):g::Color(218,204,217,240),dpi*.88f);
    g::SolidBrush paper(opt.dark?g::Color(255,28,39,61):g::Color(255,254,254,255));
    g::SolidBrush ink(opt.dark?g::Color(255,241,246,255):g::Color(255,23,39,65));
    draw.FillPath(&paper,&outline);draw.DrawPath(&pen,&outline);
    draw.DrawString(speech.c_str(),-1,&font,g::RectF((float)(side+pad),(float)(vert+pad),(float)tw,(float)th),&fmt,&ink);
    return true;
}
bool intersects(RECT target,const RECT& frame,const Covers& covers,float ratio){
    if(floating)return false;
    RECT local=surfaceBounds(frame,ratio),found;
    OffsetRect(&target,-local.left,-local.top);
    for(int i=0;i<covers.n;i++)if(IntersectRect(&found,&target,&covers.rects[i]))return true;
    return false;
}
void present(const RECT& frame,const Covers& covers, float ratio,const RECT& work,Time now){
    const auto& s=sprites[clip];
    int n=opt.motion?(int)((now-since)*animationRate/1000%s.count):0;
    float factor=opt.size*dpi/(float)clipWidth;
    int w=std::max(1,roundi(factor*s.w)),h=std::max(1,roundi(factor*s.h));
    int left=x+roundi((s.x-clipWidth*.5f)*factor),top=y+roundi((s.y-149)*factor);
    const auto pose=body.pose();
    const bool deform=moving()&&(fabsf(pose.tilt)>.1f||pose.scaleX!=1||pose.scaleY!=1);
    int imageW=w,imageH=h;
    if(deform){
        const float radians=pose.tilt*.017453293f,cs=cosf(radians),sn=fabsf(sinf(radians));
        imageW=int(ceilf((cs*w+sn*h)*pose.scaleX));
        imageH=int(ceilf((cs*h+sn*w)*pose.scaleY));
        // Keep the compressed edge planted against the surface that it hit.
        left=bound(left+(w-imageW)/2,work.left,work.right-imageW);
        top=bound(top+(h-imageH)/2,work.top,work.bottom-imageH);
        if(pose.scaleY<1&&pose.y>work.bottom-units(opt.size*.08f))top=work.bottom-imageH;
        if(pose.scaleX<1&&pose.x>work.right-units(opt.size*.25f))left=work.right-imageW;
        if(pose.scaleX<1&&pose.x<work.left+units(opt.size*.25f))left=work.left;
    }
    if(!floating&&intersects({left,top,left+w,top+h},frame,covers,ratio)){suspend();return;}
    if(clip!=lastSheet){
        auto fn=folder()+L"网页扩展\\sprites\\"+s.key+L".png";
        sheet=std::make_unique<g::Bitmap>(fn.c_str(),FALSE);
        if(sheet->GetLastStatus()!=g::Ok||sheet->GetWidth()!=unsigned(clipColumns*s.w)||
           sheet->GetHeight()!=unsigned((s.count+clipColumns-1)/clipColumns*s.h)){
            sheet.reset();lastSheet=-1;suspend();return;
        }
        lastSheet=clip;lastDraw=-1;
    }
    if(deform||lastDraw!=n||imageW!=actor.w||imageH!=actor.h){
        if(!actor.setup(imageW,imageH)){suspend();return;}
        g::Bitmap target(imageW,imageH,4*imageW,PixelFormat32bppPARGB,actor.raw);
        g::Graphics draw(&target);
        draw.Clear(g::Color(0,0,0,0));draw.SetInterpolationMode(deform?g::InterpolationModeHighQualityBilinear:g::InterpolationModeHighQualityBicubic);
        draw.SetPixelOffsetMode(g::PixelOffsetModeHalf);
        if(deform){
            draw.TranslateTransform(imageW*.5f,imageH*.5f);
            draw.ScaleTransform(pose.scaleX,pose.scaleY);
            draw.RotateTransform(pose.tilt);
            draw.TranslateTransform(-w*.5f,-h*.5f);
        }
        draw.DrawImage(sheet.get(),g::Rect(0,0,w,h),(n%clipColumns)*s.w,(n/clipColumns)*s.h,s.w,s.h,g::UnitPixel);
        lastDraw=deform?-1:n;
    }
    actor.present(pet,left,top);
    if(!until||now>=until||moving()||menuOpen||speech.empty()){vanish(balloon);return;}
    if(!bubble.raw&&!buildBubble(width(work)-units(16)))return;
    int bx=bound(x-bubble.w/2,work.left+units(5),work.right-bubble.w-units(5)),by=top-bubble.h-units(1);
    if(by<work.top){
        by=work.top+units(3);
        if(left+w+bubble.w<work.right)bx=left+w;
        else if(left-bubble.w>=work.left)bx=left-bubble.w;
        else if(floating)by=top+h;
        else {vanish(balloon);return;}
    }
    if(intersects({bx,by,bx+bubble.w,by+bubble.h},frame,covers,ratio)){vanish(balloon);return;}
    bubble.present(balloon,bx,by);
}
bool desktopAvailable(){
#ifdef SHILING_TEST_DESKTOP
    return true;
#else
    // Secure desktops and locked sessions must never schedule new requests.
    HDESK current=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);
    if(!current)return false;
    wchar_t a[128]{},b[128]{};DWORD size=0;
    bool same=GetUserObjectInformationW(current,UOI_NAME,a,sizeof(a),&size)&&
        GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()),UOI_NAME,b,sizeof(b),&size)&&!_wcsicmp(a,b);
    CloseDesktop(current);return same;
#endif
}
void cancelSpeech(){
    if(speaking){
        // Only the short-lived, stateless --murmur request launched by us.
        if(WaitForSingleObject(speaking,0)==WAIT_TIMEOUT)TerminateProcess(speaking,0);
        CloseHandle(speaking);speaking=nullptr;
    }
    requesting=false;
}
bool beginSpeech(){
    if(speaking)return true;
    Str directory=folder()+L"runtime",file=directory+L"\\Panel.exe",args=L"\""+file+L"\" --murmur";
    STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
    si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;
    if(!CreateProcessW(file.c_str(),args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,directory.c_str(),&si,&pi))return false;
    CloseHandle(pi.hThread);speaking=pi.hProcess;requesting=true;return true;
}
void plan(Time now,bool quiet){
    if(speaking&&WaitForSingleObject(speaking,0)==WAIT_OBJECT_0){
        DWORD status=0;GetExitCodeProcess(speaking,&status);
        CloseHandle(speaking);speaking=nullptr;requesting=false;
        if(status!=0&&now>=until&&!opt.sleep&&opt.voice)speak(smallTalk[rnd((int)std::size(smallTalk))]);
    }
    if(moving()||pressed||menuOpen)return;
    if((clip!=0&&clip!=3)&&now-since>=Time(sprites[clip].count)*1000/animationRate)select(opt.sleep?3:0);
    if(opt.sleep)return;
    if(!todos.empty()&&now>=until&&now>=nextReminderCheck){
        nextReminderCheck=now+1000;
        const auto wall=std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        for(const auto& item:todos)if(wall>=item.stamp&&wall-item.stamp<=86400000&&announced[item.id]!=item.stamp){
            if(!desktopAvailable())return;
            announced[item.id]=item.stamp;
            speak(L"到时间了，"+item.title);until=now+15000;
            if(opt.motion)select(lookupClip(L"note"));break;
        }
    }
    SYSTEMTIME t{};GetLocalTime(&t);
    int clock=t.wHour*60+t.wMinute;
    if(opt.alarm>=0&&clock==opt.alarm&&alarmStamp!=day()){
        alarmStamp=day();speak(opt.note.empty()?L"到约好的时间啦。":opt.note);
        if(opt.motion)select(lookupClip(L"note"));
    }
    if(opt.rest&&now>=nextBreak&&now>=until){
        nextBreak=now+60000ull*opt.rest;
        speak(L"休息一小会儿吧。喝口水，也让眼睛看看远处。");
        if(opt.motion)select(10);
    }
    if(quiet||walkStart||clip!=0||now<until)return;
    if(opt.voice&&now>=nextWord){
        nextWord=now+60000ull*opt.chatter;
        if(opt.model&&desktopAvailable()&&beginSpeech())return;
        speak(smallTalk[rnd((int)std::size(smallTalk))]);
        if(opt.motion)select(lookupClip(L"say"));
    }else if(opt.motion&&now>=nextScene){
        nextScene=now+26000+rnd(51000);
        if(opt.roam&&rnd(3)!=0){
            int span=floating?185:46;
            walkFrom=roamOffset;walkTo=rnd(span*2)-span;
            if(abs(walkTo-walkFrom)<23)walkTo=walkFrom>0?-span:span;
            walkStart=now;select(2);
        }else{
            constexpr int choices[]={9,10,11,13,14,15,17,18,20,22,23,25};
            select(choices[rnd((int)std::size(choices))]);
        }
    }
}
bool browserFront(){
    static HWND prev=nullptr;
    static bool browser=false;
    HWND fg=GetForegroundWindow();if(prev==fg)return browser;
    prev=fg;browser=false;
    DWORD id=0;GetWindowThreadProcessId(fg,&id);
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,id);
    if(process){
        wchar_t path[2048]{};DWORD count=2048;
        if(QueryFullProcessImageNameW(process,0,path,&count)){
            auto p=wcsrchr(path,L'\\');if(p)browser=!_wcsicmp(p+1,L"chrome.exe")||!_wcsicmp(p+1,L"msedge.exe");
        }
        CloseHandle(process);
    }
    return browser;
}
bool yieldBrowser=false;
} // anonymous

void close(){
    cancelSpeech();
    body.stop();pressed=drag=caught=false;
    if(host)KillTimer(host,timer);
    if(pet)DestroyWindow(pet);
    if(balloon)DestroyWindow(balloon);
    pet=balloon=nullptr;
    sheet.reset();lastDraw=lastSheet=-1;actor.clear();bubble.clear();
    if(token){g::GdiplusShutdown(token);token=0;}
    until=0;walkStart=0;roamOffset=0;
    speech.clear();
}
void suspend(){
    if(pressed||moving())cancelGesture();
    vanish(pet);vanish(balloon);
}
void configure(HWND owner,const Config& settings,bool animate){
    host=owner;
    auto before=opt;
    opt.on=settings.num(L"buddy",0)!=0;
    if(!opt.on){if(pet||token)close();return;}
    opt.size=std::clamp(settings.num(L"buddySize",124),sizes[0],sizes[4]);
    opt.font=std::clamp(settings.num(L"buddyFont",15),13,22);
    auto mode=settings.get(L"mode",L"system");
    DWORD light=1,bytes=sizeof(light);
    if(mode==L"system")
        RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"AppsUseLightTheme",
            RRF_RT_REG_DWORD,nullptr,&light,&bytes);
    opt.dark=mode==L"dark"||(mode==L"system"&&!light);
    if(before.dark!=opt.dark)bubble.clear();
    opt.place=std::clamp(settings.num(L"buddyPlace",0),0,2);
    opt.side=std::clamp(settings.num(L"buddySide",81),13,87);
    opt.roam=settings.num(L"buddyRoam",1)!=0;opt.voice=settings.num(L"buddyVoice",1)!=0;
    opt.sleep=settings.num(L"buddySleep",0)!=0;opt.motion=animate;
    opt.px=settings.num(L"buddyX",INT_MIN);opt.py=settings.num(L"buddyY",INT_MIN);
    opt.model=settings.num(L"buddyAuto",0)!=0;
    opt.chatter=std::clamp(settings.num(L"buddyTalk",15),opt.model?15:5,180);
    if(!opt.model||!opt.voice||opt.sleep||settings.num(L"paused",0))cancelSpeech();
    opt.rest=std::clamp(settings.num(L"buddyRest",0),0,180);
    opt.alarm=std::clamp(settings.num(L"buddyAlarm",-1),-1,1439);
    opt.note=settings.get(L"buddyMemo").substr(0,80);
    todos.clear();
    for(auto &entry:settings.entries){
        if(entry.first.rfind(L"todo.",0)!=0||entry.second.rfind(L"0|",0)!=0)continue;
        auto mark=entry.second.find(L'|',2);if(mark==Str::npos)continue;
        auto due=_wtoi64(entry.second.substr(2,mark-2).c_str());
        if(due>0&&due<253402300799000ll)todos.push_back({entry.first,entry.second.substr(mark+1,60),due});
    }
    std::sort(todos.begin(),todos.end(),[](const Due& a,const Due& b){return a.stamp<b.stamp;});
    yieldBrowser=settings.num(L"buddyBrowser",0)!=0;
    if(!before.on||before.place!=opt.place||before.px!=opt.px||before.py!=opt.py){
        if(pressed||moving())cancelGesture();
        hasPosition=opt.px!=INT_MIN&&opt.py!=INT_MIN;
        if(hasPosition){freeX=opt.px;freeY=opt.py;}
        walkStart=0;roamOffset=0;
    }
    if(!start()){close();return;}
    Time now=GetTickCount64();
    if(!before.on||before.sleep!=opt.sleep||before.motion!=opt.motion){
        until=walkStart=0;select(opt.sleep?(before.on&&opt.motion?4:3):before.sleep?5:0);
        nextScene=now+23000+rnd(28000);
        if(!before.on&&!opt.sleep&&opt.voice)speak(L"我在这儿，慢慢来。");
    }
    if(!opt.roam&&walkStart){walkStart=0;select(0);}
    if(!before.on||before.rest!=opt.rest)nextBreak=now+60000ull*opt.rest;
    if(!before.on||before.chatter!=opt.chatter||before.voice!=opt.voice||before.sleep!=opt.sleep||before.model!=opt.model)
        nextWord=now+60000ull*opt.chatter;
    if(opt.alarm!=before.alarm)alarmStamp=0;
    if(before.font!=opt.font){
        bubble.clear();
        if(before.on&&!opt.sleep)speak(L"这个字号看得清吗？");
    }
    setRate();
}
void tick(const RECT& frame,const Covers& covers,float ratio,bool hide,bool typing){
    if(!opt.on||!pet||!token||menuOpen)return;
    if(hide){suspend();return;}
    if(pressed){
        // A non-activating tool window may lose mouse messages beyond its
        // own rectangle. Poll only while the user has grabbed this pet.
        POINT p{};if(GetCursorPos(&p))moveHand(p);
        if(!(GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON)&0x8000))releaseHand();
    }
    bool dock=!IsRectEmpty(&frame)&&opt.place!=1&&!moving();
    if(!moving()&&((!dock&&opt.place==2)||(yieldBrowser&&browserFront()))){suspend();return;}
    Time now=GetTickCount64();
    if(floating==dock){
        floating=!dock;roamOffset=0;
        if(walkStart){walkStart=0;select(opt.sleep?3:0);}
    }
    if(dock&&width(frame)<ratio*(opt.size*.62f+196.f)){suspend();return;}
    POINT point=moving()?pointer:dock?POINT{(frame.left+frame.right)/2,frame.top}:hasPosition?POINT{freeX,freeY}:POINT{0,0};
    auto prev=dpi;
    RECT work=monitor(point,dpi);
    if(dock)dpi=ratio;
    if(prev!=dpi){bubble.clear();lastDraw=-1;}
    if(!hasPosition&&!dock&&!moving()){
        freeX=work.right-units(104);freeY=work.bottom-units(28);hasPosition=true;
    }
    plan(now,typing);
    if(walkStart){
        float t=std::min(1.f,(now-walkStart)/4400.f);
        roamOffset=roundi(walkFrom+(walkTo-walkFrom)*t*t*(3.f-2.f*t));
        if(t>=1){walkStart=0;select(0);}
    }
    if(moving()){
        float size=dpi*opt.size;
        body.advance(motionTime(),{work.left+.20f*size,work.top+.49f*size,
                                   work.right-.215f*size,work.bottom-.012f*size},opt.motion);
        x=roundi(body.x);y=roundi(body.y);
        if(body.phase==shiling_motion::Still)land();
    }else if(dock){
        int middle=(frame.left+frame.right)/2;
        int center=frame.left+width(frame)*opt.side/100+units((float)roamOffset);
        int outer=units(47+opt.size*.22f),inner=units(86+opt.size*.20f);
        x=opt.side<50?bound(center,frame.left+outer,middle-inner):bound(center,middle+inner,frame.right-outer);
        y=frame.top-units(2);
        if(y-units(opt.size*.48f)<work.top){suspend();return;}
    }else{
        const auto &s=sprites[clip];
        float scale=opt.size/(float)clipWidth;
        x=bound(freeX+units((float)roamOffset),work.left+units((clipWidth*.5f-s.x)*scale),
            work.right-units((s.x+s.w-clipWidth*.5f)*scale));
        y=bound(freeY,work.top+units((149-s.y)*scale),work.bottom-units(std::max(.012f*opt.size,(s.y+s.h-149)*scale)));
    }
    present(frame,covers,ratio,work,now);
}
void play(int i){
    if(!opt.on||!pet)return;
    if(i==120){speak(L"休息一小会儿吧。喝口水，也让眼睛看看远处。");return;}
    if(i==121){speak(opt.note.empty()?L"到约好的时间啦。":opt.note);return;}
    if(i<0||i>=total)return;
    walkStart=0;until=0;select(i);
    if(i==1)speak(L"我在这儿，慢慢来。");
    if(i==3&&!opt.sleep)rest(true);
    if(opt.sleep&&i!=3)rest(false);
}
bool receive(HWND sender,const COPYDATASTRUCT* packet){
    if(!opt.on||!packet||packet->dwData!=0x534C4255||!packet->lpData||
        packet->cbData<sizeof(wchar_t)||packet->cbData>160*sizeof(wchar_t)||packet->cbData%sizeof(wchar_t))return false;
    DWORD pid=0;GetWindowThreadProcessId(sender,&pid);
    HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    wchar_t path[4096]{};DWORD size=4096;
    bool valid=p&&QueryFullProcessImageNameW(p,0,path,&size)&&!_wcsicmp(path,(folder()+L"runtime\\Panel.exe").c_str());
    if(p)CloseHandle(p);
    if(!valid||opt.sleep||!IsWindowVisible(pet))return false;
    if(requesting&&speaking&&pid==GetProcessId(speaking)&&(!opt.model||!opt.voice||GetTickCount64()<until))return false;
    speak(Str((wchar_t*)packet->lpData,packet->cbData/sizeof(wchar_t)));
    if(opt.motion&&!opt.sleep)select(lookupClip(L"say"));
    return true;
}
} // namespace sl::buddy
