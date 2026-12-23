#include "locator.h"
#include "painter.h"
#include "pick.h"
#include "companion.hpp"
#include "../core/scene.h"
#include <shellapi.h>
#include <windowsx.h>

namespace sl {
HWND broker=nullptr,overlay=nullptr;
UINT trayRestore=0;
NOTIFYICONDATAW tray{};
Config config;
Profile pref;
Picker picker;
Painter paint;
HWINEVENTHOOK focusHook=nullptr;
HWINEVENTHOOK menusHook=nullptr,visibilityHook=nullptr;
int pickApp=-1,actual=-1;
ULONGLONG pickLimit=0,nextCheck=0,idleStart=0;
bool shown=false,motionOK=true,hideNext=false;
UINT delay=0;
float seconds=0,mouseLast=-1,lastImpact=-2;
float storyTime=0;
long long lastFarmMinute=-1;
// Infer sustained activity from timing alone. Never hook the keyboard or ask
// the application which key was pressed. Pointer sweeps still move the snow.
bool busyAtDesk(ULONGLONG now){
    static ULONGLONG check=0,recent=0,until=0;
    static DWORD last=0;
    static POINT old{};
    static int streak=0;
    if(now<check)return now<until;
    check=now+100;
    LASTINPUTINFO info{sizeof(info),0};POINT pt{};
    if(!GetLastInputInfo(&info)||!GetCursorPos(&pt))return false;
    if(info.dwTime!=last){
        if(pt.x==old.x&&pt.y==old.y&&now-recent<710)streak=std::min(3,streak+1);
        else streak=0;
        if(streak>=2)until=now+1350;
        last=info.dwTime;recent=now;old=pt;
    }
    return now<until;
}
long long wallMillis(){
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}
RECT lastBox{};
float lastDpi=1;
Covers lastCovers;
Str caption;
using Clock=std::chrono::steady_clock;
Clock::time_point lastTime=Clock::now(),began=lastTime;
double elapsed(Clock::time_point now,Clock::time_point prev){return std::chrono::duration<double>(now-prev).count();}

void schedule(UINT interval){
    if(delay!=interval){delay=interval;SetTimer(broker,1,delay,nullptr);}
}
void hide(){
    if(shown){ShowWindow(overlay,SW_HIDE);shown=false;}
    if(!idleStart)idleStart=GetTickCount64();
    if(idleStart&&GetTickCount64()-idleStart>5500)paint.release();
    lastBox={};mouseLast=-1;
}
void status(const Str& value){
    if(value==caption)return;
    caption=value;
    wcsncpy_s(tray.szTip,value.c_str(),_TRUNCATE);
    tray.uFlags=NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY,&tray);
}
void notify(const Str& msg){
    tray.uFlags=NIF_INFO;
    wcscpy_s(tray.szInfoTitle,L"时令");wcsncpy_s(tray.szInfo,msg.c_str(),_TRUNCATE);
    tray.dwInfoFlags=NIIF_INFO|NIIF_RESPECT_QUIET_TIME;
    Shell_NotifyIconW(NIM_MODIFY,&tray);
}
void addIcon(){
    tray.cbSize=sizeof(tray);tray.hWnd=broker;tray.uID=1;
    tray.hIcon=static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101),IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED));
    if(!tray.hIcon)tray.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    wcscpy_s(tray.szTip,L"时令");
    tray.uCallbackMessage=Tray;tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
    Shell_NotifyIconW(NIM_ADD,&tray);caption.clear();
}
HWND ourPanel(const wchar_t* title){
    HWND w=FindWindowW(nullptr,title);
    if(!w)return nullptr;
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    wchar_t exe[4096];DWORD size=4096;
    bool same=p&&QueryFullProcessImageNameW(p,0,exe,&size)&& !_wcsicmp(exe,(folder()+L"runtime\\Panel.exe").c_str());
    if(p)CloseHandle(p);
    return same?w:nullptr;
}
void openPanel(bool quick=false,bool apps=false,int friendPage=-1,int section=-1){
    if(!quick)if(auto prior=ourPanel(L"时令")){
        if(IsIconic(prior))ShowWindow(prior,SW_RESTORE);
        if(friendPage>=0)PostMessageW(prior,Friend,friendPage,0);
        else if(section>=0||apps)PostMessageW(prior,Navigate,apps?2:section,0);
        SetForegroundWindow(prior);return;
    }
    if(quick)if(auto prior=ourPanel(L"时令 · 快捷菜单")){PostMessageW(prior,WM_CLOSE,0,0);return;}
    Str dir=folder()+L"runtime",exe=dir+L"\\Panel.exe";
    Str args=L"\""+exe+L"\""+(quick?L" --quick":apps?L" --apps":friendPage==1?L" --chat":friendPage==2?L" --journal":friendPage==0?L" --buddy":L"");
    if(section>=0)args+=L" --page="+std::to_wstring(section);
    STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
    if(!CreateProcessW(exe.c_str(),args.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&pi)){
        notify(L"无法打开设置。请将时令和 runtime 文件夹一起解压。");return;
    }
    AllowSetForegroundWindow(pi.dwProcessId);
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
}
void closePanels(){
    for(const auto title:{L"时令",L"时令 · 快捷菜单"})if(auto w=ourPanel(title))PostMessageW(w,WM_CLOSE,0,0);
}
void refresh(){
    config.load();pref=config.profile();extras.load(config);
    BOOL on=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&on,0);
    motionOK=on!=FALSE;
    buddy::configure(broker,config,motionOK&&pref.fps!=0);
    setPolicy(pref,pickApp>=0);
    nextCheck=GetTickCount64()+3000;
    hide();actual=-1;sh_reset();schedule(48);
}
void update(const Str& k,const Str& value){
    if(!config.patch({{k,value}}))notify(L"无法保存，请将时令移到可写的文件夹。");
    refresh();
}
void beginPick(int id){
    if(id<0||id>=hostCount||pickApp>=0)return;
    pickApp=id;pickLimit=GetTickCount64()+45000;refresh();
    auto label=id<extraStart?Str(hosts[id].label):config.get(L"exe."+Str(hosts[id].key));
    notify(Str(L"请在 45 秒内切到 ")+label+L"。出现半透明遮罩后，拖动框选输入框。");
}
void finishPick(bool ok){
    if(pickApp<0)return;
    Str key=hosts[pickApp].key;
    if(ok){
        auto value=serializeMark(picker.area,picker.result,picker.zoom);
        if(!value.empty()&&config.patch({{L"manual."+key,value},{L"enabled."+key,L"1"},{L"paused",L"0"}}))
            notify(L"已保存边界。需要重新定位时，请在「应用」中清除或重新框选。");
        else notify(L"没有保存。请确认选区足够大，且程序目录可写。");
    }else notify(L"本次框选已取消，原位置不变。");
    picker.cancel();pickApp=-1;refresh();
}
void tick(){
    ULONGLONG now=GetTickCount64();
    if(pickApp>=0){
        if(now>=pickLimit&&!picker.dragging){finishPick(false);return;}
        if(!picker.win){
            HWND w=GetForegroundWindow();
            if(canTrack(w)&&hostFor(w)==pickApp&&!picker.start(broker,w))finishPick(false);
        }else if(!IsWindow(picker.host)||IsIconic(picker.host))finishPick(false);
        schedule(140);status(L"时令 · 正在等待框选");return;
    }
    if(now>=nextCheck){
        nextCheck=now+5000;
        if(pref.date!=day()){refresh();return;}
    }
    auto loc=location();
    RECT frame{};
    if(pref.paused||!loc.valid(frame)||!pref.enabled[loc.app]){
        hide();schedule(pref.paused?1200:300);
        status(pref.paused?L"时令 · 已暂停":Str(L"时令 · ")+((pref.flags&scene::Pasture)?L"窗沿牧场":themeNames[pref.theme])+L"   |   单击切换，右击更多");return;
    }
    float s=loc.dpi;
    auto canvas=surfaceBounds(frame,s);
    int w=width(frame),air=frame.top-canvas.top,cw=width(canvas),ch=height(canvas);
    int id=pref.themeByApp[loc.app];
    bool playing=(pref.fps!=0&&motionOK);
    auto moment=Clock::now();
    if(id!=actual){
        actual=id;sh_reset();storyTime=0;seconds=playing?.1f:8.f;lastImpact=-1;mouseLast=-1;lastBox={};
    }
    if(!shown)began=moment;
    bool quiet=playing&&busyAtDesk(now);
    if(playing){
        float dt=(float)std::min(.090,elapsed(moment,lastTime));
        if(!quiet)storyTime+=dt;
        seconds+=dt*pref.speed*(quiet?.34f:1.f);
    }
    lastTime=moment; idleStart=0;
    schedule(!playing?120:(quiet||pref.fps==15?64:pref.fps==60?15:31));
    int flags=pref.flags|(playing?0:scene::Calm);
    bool farm=(flags&scene::Pasture)!=0;
    auto utc=farm?wallMillis():0;
    if(!playing&&shown&&EqualRect(&lastBox,&frame)&&lastCovers==loc.covers&&lastFarmMinute==utc/60000)return;
    lastFarmMinute=utc/60000;
    if(farm){
        SYSTEMTIME local{};GetLocalTime(&local);
        if(local.wHour>=19||local.wHour<6)flags|=scene::Night;
    }
    // Invalid / future timestamps are inert. Storing the planting instant makes offline growth free.
    float age=pref.planted>0&&utc>pref.planted?(utc-pref.planted)/3600000.f:0;
    float fed=pref.fed>0&&utc>=pref.fed?(utc-pref.fed)/1000.f:-1.f;
    sh_life(storyTime,age,fed,pref.crop,pref.prop,pref.reverse);
    float mx=-1000,my=-1000; POINT pt{};
    if(playing&&(pref.flags&2)&&GetCursorPos(&pt)&&!loc.covers.underPointer(pt,frame,s)){
        mx=(pt.x-frame.left)/s; my=(pt.y-frame.top)/s;
        if(mx<1||mx>w/s-1||my<-18||my>16)mouseLast=-1;
        else{
            auto diff=mouseLast<0?28.f:std::abs(mx-mouseLast);
            if(seconds-lastImpact>.12f&&diff>=5){
                sh_touch(mx,seconds,std::min(1.3f,.42f+diff*.017f));mouseLast=mx;lastImpact=seconds;
            }
        }
    }
    // Clip anything above the client, e.g. a short window or a split view near the title bar.
    int cut=std::max(0,int(loc.outer.top-frame.top)+air);
    auto ptr=paint.draw(cw,ch,s,air,id,(float)hosts[loc.app].radius,seconds,pref.density,
        pref.level,mx,my,flags,pref.color,cut);
    loc.covers.clearPixels(ptr,cw,ch);
    if(ptr){
        // Only the new outer gutters may fall outside a tightly fitted app window.
        for(int y=std::max(cut,0);y<ch;y++){
            auto row=static_cast<unsigned*>(ptr)+size_t(y)*cw;
            if(canvas.top+y>=loc.outer.bottom){std::fill(row,row+cw,0);continue;}
            if(canvas.left<loc.outer.left)std::fill(row,row+std::min(cw,int(loc.outer.left-canvas.left)),0);
            if(canvas.right>loc.outer.right)std::fill(row+std::max(0,int(loc.outer.right-canvas.left)),row+cw,0);
        }
    }
    float fade=playing?1-(float)std::pow(1-std::clamp(elapsed(moment,began)/.26,0.,1.),3.):1.f;
    if(!ptr||GetForegroundWindow()!=loc.handle||!paint.present(overlay,canvas.left,canvas.top,(BYTE)lround(2.55f*pref.opacity*fade))){
        hide();schedule(290);return;
    }
    lastBox=frame;lastCovers=loc.covers;lastDpi=s;
    if(!shown){
        shown=SetWindowPos(overlay,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW|SWP_NOOWNERZORDER)!=FALSE;
        status(Str(L"时令 · ")+(farm?L"窗沿牧场":themeNames[id])+L"  /  "+hosts[loc.app].label+(loc.calibrated?L"（框选）":L""));
    }
}
void menu(){
    HMENU m=CreatePopupMenu();POINT cursor{};GetCursorPos(&cursor);
    AppendMenuW(m,MF_STRING,1,L"打开时令");
    AppendMenuW(m,MF_STRING,7,L"伙伴设置与对话");
    AppendMenuW(m,MF_STRING|(config.num(L"buddy",0)?MF_CHECKED:0),8,L"桌面伙伴");
    AppendMenuW(m,MF_STRING,2,pref.paused?L"继续显示":L"暂停所有桌面特效");
    if(pickApp>=0)AppendMenuW(m,MF_STRING,4,L"取消框选");
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,MF_STRING|((pref.flags&scene::Pasture)?MF_CHECKED:0),5,L"窗沿牧场");
    if(pref.flags&scene::Pasture)AppendMenuW(m,MF_STRING,6,L"喂小兔");
    auto key=config.get(L"theme",L"auto");
    if(pref.flags&scene::Pasture)key=L"";
    AppendMenuW(m,MF_STRING|(key==L"auto"?MF_CHECKED:0),10,L"跟随节气");
    for(int i=24;i<=28;i++)AppendMenuW(m,MF_STRING|(key==themeKeys[i]?MF_CHECKED:0),100+i,themeNames[i]);
    AppendMenuW(m,MF_SEPARATOR,0,nullptr);
    AppendMenuW(m,MF_STRING,3,L"退出时令");
    SetMenuDefaultItem(m,1,FALSE);
    SetForegroundWindow(broker);
    int item=TrackPopupMenu(m,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON|TPM_BOTTOMALIGN,cursor.x,cursor.y,0,broker,nullptr);
    DestroyMenu(m);PostMessageW(broker,WM_NULL,0,0);
    if(item==1)openPanel();
    if(item==7)openPanel(false,false,0);
    if(item==8)update(L"buddy",config.num(L"buddy",0)?L"0":L"1");
    if(item==2)update(L"paused",pref.paused?L"0":L"1");
    if(item==3)PostMessageW(broker,Exit,0,0);
    if(item==4)finishPick(false);
    if(item==5){
        if(pref.flags&scene::Pasture)update(L"pasture",L"0");
        else if(pref.planted>0)update(L"pasture",L"1");
        else if(config.patch({{L"pasture",L"1"},{L"planted",std::to_wstring(wallMillis())}}))refresh();
        else notify(L"牧场保存失败。");
    }
    if(item==6)update(L"fed",std::to_wstring(wallMillis()));
    if(item==10||item>=124){
        if(!config.patch({{L"theme",item==10?L"auto":themeKeys[item-100]},{L"paused",L"0"},{L"pasture",L"0"}}))notify(L"主题保存失败。");
        refresh();
    }
}
LRESULT CALLBACK surfaceProc(HWND h,UINT message,WPARAM w,LPARAM l){
    if(message==WM_NCHITTEST)return HTTRANSPARENT;
    if(message==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    return DefWindowProcW(h,message,w,l);
}
LRESULT CALLBACK controllerProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==trayRestore&&trayRestore){addIcon();return 0;}
    switch(m){
        case WM_TIMER:
            if(w==1)tick();
            else if(w==buddy::timer)buddy::tick(lastBox,lastCovers,lastDpi,pickApp>=0||pref.paused,busyAtDesk(GetTickCount64()));
            return 0;
        case Friend:openPanel(false,false,w==1?1:w==2?2:0);return 0;
        case Navigate:if(w<=6)openPanel(false,false,-1,(int)w);return 0;
        case Perform:buddy::play((int)w);return 0;
        case WM_COPYDATA:return buddy::receive((HWND)w,(COPYDATASTRUCT*)l);
        case WM_TIMECHANGE:case WM_SETTINGCHANGE:case WM_DISPLAYCHANGE:case Reload:if(broker)refresh();return 0;
        case WM_POWERBROADCAST:if(w==PBT_APMSUSPEND){hide();buddy::suspend();}else if(w==PBT_APMRESUMEAUTOMATIC)refresh();return TRUE;
        case Wakeup:hide();ping();schedule(55);return 0;
        case Quick:openPanel(true);return 0;
        case Settings:openPanel();return 0;
        case Toggle:update(L"paused",pref.paused?L"0":L"1");return 0;
        case Calibrate:beginPick((int)w);return 0;
        case Calibrated:finishPick(w!=0);return 0;
        case Tray:
            if(l==WM_LBUTTONUP||l==WM_RBUTTONUP||l==NIN_KEYSELECT){
                if(l==WM_RBUTTONUP&&(pickApp>=0||(GetKeyState(VK_SHIFT)&0x8000)))menu();
                else openPanel(true);
            }
            return 0;
        case WM_CLOSE:case Exit:buddy::close();closePanels();DestroyWindow(h);return 0;
        case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
void CALLBACK onFocus(HWINEVENTHOOK,DWORD,HWND,LONG,LONG,DWORD,DWORD){
    if(broker)PostMessageW(broker,Wakeup,0,0);
}
void CALLBACK onPanelChange(HWINEVENTHOOK,DWORD e,HWND w,LONG object,LONG,DWORD,DWORD){
    if(!broker||!w||w==overlay||w==broker||object==OBJID_CURSOR||object==OBJID_CARET)return;
    auto fg=GetForegroundWindow();
    if(!fg||(w!=fg&&GetAncestor(w,GA_ROOTOWNER)!=fg))return;
    if(e==EVENT_OBJECT_SHOW||e==EVENT_OBJECT_HIDE){
        if(object!=OBJID_WINDOW&&object!=OBJID_CLIENT&&object!=OBJID_MENU)return;
    }
    if(shown&&!pref.paused)popupChanged();
}
} // namespace sl

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int){
    using namespace sl;
    const bool quiet=!_wcsicmp(args,L"--background"),quit=!_wcsicmp(args,L"--exit");
    const bool quick=!_wcsicmp(args,L"--quick"),toggle=!_wcsicmp(args,L"--toggle");
    HANDLE singleton=CreateMutexW(nullptr,FALSE,L"Local\\Shiling.Desktop.Instance.1");
    if(!singleton)return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        HWND first=nullptr;
        for(int tries=0;!first&&tries<20;tries++){first=FindWindowW(controllerClass,nullptr);if(!first)Sleep(35);}
        if(first&&!quiet){
            DWORD pid=0;GetWindowThreadProcessId(first,&pid);AllowSetForegroundWindow(pid);
            PostMessageW(first,quit?Exit:quick?Quick:toggle?Toggle:Settings,0,0);
        }
        CloseHandle(singleton);return first?0:2;
    }
    if(quit){CloseHandle(singleton);return 0;}
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    WNDCLASSW c{};c.hInstance=instance;c.lpfnWndProc=controllerProc;c.lpszClassName=controllerClass;
    RegisterClassW(&c);
    broker=CreateWindowExW(WS_EX_TOOLWINDOW,c.lpszClassName,L"时令控制器",WS_POPUP,0,0,0,0,nullptr,nullptr,instance,nullptr);
    c.lpfnWndProc=surfaceProc;c.lpszClassName=L"Shiling.Surface";RegisterClassW(&c);
    overlay=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED,c.lpszClassName,L"时令 · 输入框动效",
        WS_POPUP,0,0,1,1,nullptr,nullptr,instance,nullptr);
    if(!broker||!overlay)return 3;
    trayRestore=RegisterWindowMessageW(L"TaskbarCreated");
    addIcon();startWorker();refresh();
    focusHook=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,onFocus,0,0,WINEVENT_OUTOFCONTEXT);
    menusHook=SetWinEventHook(EVENT_SYSTEM_MENUSTART,EVENT_SYSTEM_MENUPOPUPEND,nullptr,onPanelChange,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
    visibilityHook=SetWinEventHook(EVENT_OBJECT_SHOW,EVENT_OBJECT_HIDE,nullptr,onPanelChange,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
    if(!quiet)openPanel(quick);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    if(focusHook)UnhookWinEvent(focusHook);
    if(menusHook)UnhookWinEvent(menusHook);
    if(visibilityHook)UnhookWinEvent(visibilityHook);
    picker.cancel();hide();DestroyWindow(overlay);
    Shell_NotifyIconW(NIM_DELETE,&tray);stopWorker();paint.release();
    CoUninitialize();CloseHandle(singleton);return 0;
}
