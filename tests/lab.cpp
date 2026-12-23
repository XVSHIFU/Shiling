#include "../desktop/config.h"
#include <windowsx.h>
#include <psapi.h>
#include <UIAutomation.h>
#include <wrl/client.h>
#include <cstdio>
using namespace sl;

// Start the application and a synthetic client together on a private,
// non-input desktop. No keyboard, mouse or focus changes in the user's desktop.
namespace {
HWND testWindow=nullptr,broker=nullptr,layer=nullptr;
HANDLE program=nullptr;
int errors=0;
void expect(bool success,const char* text){
    printf("%s %s\n",success?"ok":"FAIL",text);fflush(stdout);if(!success)errors++;
}
void pump(int ms){
    auto end=GetTickCount64()+ms;
    while(GetTickCount64()<end){
        MSG m;
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
        Sleep(8);
    }
}
template<class F>bool until(F predicate,int limit=3500){
    auto end=GetTickCount64()+limit;
    do{pump(35);if(predicate())return true;}while(GetTickCount64()<end);
    return false;
}
double cpu(HANDLE p){
    FILETIME start,end,k,u;GetProcessTimes(p,&start,&end,&k,&u);
    ULARGE_INTEGER a{ k.dwLowDateTime,k.dwHighDateTime },b{u.dwLowDateTime,u.dwHighDateTime};
    return double(a.QuadPart+b.QuadPart)*1e-7;
}
void metrics(const char* phase,HANDLE p,int ms){
    double c=cpu(p);auto t=GetTickCount64();pump(ms);
    auto used=cpu(p)-c;auto interval=(GetTickCount64()-t)/1000.;
    PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);
    GetProcessMemoryInfo(p,(PROCESS_MEMORY_COUNTERS*)&m,sizeof(m));
    SYSTEM_INFO si;GetSystemInfo(&si);DWORD handles;GetProcessHandleCount(p,&handles);
    printf("%s visible=%d RSS=%.1f MiB private=%.1f MiB cpu=%.3f s/%.2f s (%.2f%% total on %lu logical) handles=%lu gdi=%lu\n",phase,IsWindowVisible(layer)!=0,
        m.WorkingSetSize/1048576.,m.PrivateUsage/1048576.,used,interval,100*used/(interval*si.dwNumberOfProcessors),si.dwNumberOfProcessors,handles,GetGuiResources(p,0));fflush(stdout);
}
bool shown(){return IsWindowVisible(layer)!=FALSE;}
void inspect(){
    DWORD style=GetWindowLongW(layer,GWL_EXSTYLE);
    const DWORD flags=WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_LAYERED;
    expect((style&flags)==flags,"click through layered styles");
    expect(SendMessageW(layer,WM_NCHITTEST,0,0)==HTTRANSPARENT,"transparent hit test");
    expect(GetForegroundWindow()==testWindow,"activation stays on client");
}
void calibrate(int app,bool cancel){
    PostMessageW(broker,Calibrate,app,0);
    HWND pick=nullptr;
    bool ready=until([&](){return (pick=FindWindowW(L"Shiling.Selection",nullptr))&&IsWindowVisible(pick);});
    expect(ready,"picker active");
    if(!ready)return;
    if(cancel)PostMessageW(pick,WM_KEYDOWN,VK_ESCAPE,0);
    else{
        PostMessageW(pick,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(96,537));
        PostMessageW(pick,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(1200,684));
        PostMessageW(pick,WM_LBUTTONUP,0,MAKELPARAM(1200,684));
    }
    expect(until([=](){return !IsWindow(pick);}),"picker closed");
    SetForegroundWindow(testWindow);pump(320);
}
void testPopup(){
    auto mask=[](){return (int)(ULONG_PTR)GetPropW(layer,L"Shiling.LabMask")-1;};
    expect(until([&](){return mask()==3;}),"decor visible on both sides");
    RECT r=box(layer);
    int w=width(r),h=height(r);
    auto menu=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"",WS_POPUP,
        r.left+w/2,r.top,w*4/10,h,testWindow,nullptr,GetModuleHandleW(nullptr),nullptr);
    expect(menu!=nullptr,"owned popup created");
    if(!menu)return;
    SetWindowPos(menu,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    expect(until([&](){return mask()==1&&shown();}),"popup clips right, keeps left");
    SetWindowPos(menu,HWND_TOPMOST,r.left+w/20,r.top,0,0,SWP_NOSIZE|SWP_NOACTIVATE);
    expect(until([&](){return mask()==2&&shown();}),"moving the popup switches the visible side");
    DestroyWindow(menu);
    expect(until([&](){return mask()==3;}),"both sides restored on dismiss");
    inspect();
}
struct ActiveMenu {HWND hwnd=nullptr;int count=0;};
BOOL CALLBACK scanMenus(HWND h,LPARAM ptr){
    DWORD pid=0;GetWindowThreadProcessId(h,&pid);
    if(pid!=GetProcessId(program)||!IsWindowVisible(h))return TRUE;
    wchar_t cls[64]{};GetClassNameW(h,cls,64);if(wcscmp(cls,L"#32768"))return TRUE;
    auto found=(ActiveMenu*)ptr;found->hwnd=h;found->count++;return TRUE;
}
ActiveMenu openMenus(){
    ActiveMenu found;EnumDesktopWindows(GetThreadDesktop(GetCurrentThreadId()),scanMenus,(LPARAM)&found);return found;
}
void menuLab(HWND actor,Config& local){
    auto highlighted=[](){
        auto m=(HMENU)GetPropW(broker,L"Shiling.Lab.Active");
        int current=-1;
        if(m)for(int n=0;n<GetMenuItemCount(m);n++)if(GetMenuState(m,n,MF_BYPOSITION)&MF_HILITE)current=(int)GetMenuItemID(m,n);
        return current;
    };
    auto key=[](int vk){
        PostMessageW(broker,WM_KEYDOWN,vk,1);PostMessageW(broker,WM_KEYUP,vk,0xc0000001);
        pump(50);
    };
    PostMessageW(actor,WM_RBUTTONUP,0,MAKELPARAM(18,18));
    if(!until([](){return openMenus().count==1;},1500)){
        PostMessageW(broker,WM_CANCELMODE,0,0);
        expect(false,"companion menu appears");return;
    }
    // Win32 menus do not always honour Home/End. Select by real highlighted
    // command id and verify a single new popup after each keyboard action.
    auto choose=[&](int id,bool page=true){
        HWND original=openMenus().hwnd;
        for(int i=0;highlighted()!=id&&i<14;i++)key(VK_DOWN);
        if(highlighted()!=id)return false;
        key(VK_RETURN);
        return until([&](){
            auto current=openMenus();
            if((int)(ULONG_PTR)GetPropW(broker,L"Shiling.Lab.Selected")!=id+1)return false;
            return page?(current.count==1&&current.hwnd!=original):current.count==0;
        },800);
    };
    expect(choose(4)&&choose(30)&&choose(22)&&choose(1)&&choose(1),"action list, pagination and return without cascading");
    auto page=choose(5);
    expect(page,"size selector replaces first menu, no overlapping popups");
    if(page){
        expect(choose(44,false),"largest size activated");
        expect(until([&](){local.load();return local.num(L"buddySize",0)==310;},1300),"right-click sizing saved");
    }
    key(VK_ESCAPE);PostMessageW(broker,WM_CANCELMODE,0,0);
    expect(until([](){return openMenus().count==0;},1000),"no menu left open");
}
void flightLab(HWND pet,Config& local){
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(MonitorFromWindow(pet,MONITOR_DEFAULTTONEAREST),&mi);
    RECT work=mi.rcWork;
    auto event=[&](UINT m,int x,int y){
        SetPropW(pet,L"Shiling.Lab.Pointer",(HANDLE)(ULONG_PTR)MAKELONG(x,y));
        SendMessageW(pet,m,m==WM_LBUTTONUP?0:MK_LBUTTON,0);
        if(m==WM_LBUTTONUP)RemovePropW(pet,L"Shiling.Lab.Pointer");
    };
    auto start=[&](){
        auto b=box(pet);POINT pt{(b.left+b.right)/2,(b.top+b.bottom)/2};
        event(WM_LBUTTONDOWN,pt.x,pt.y);return pt;
    };
    int k=int(100*scale(testWindow));
    int x=work.right-3*k,y=work.top+2*k;
    start();
    event(WM_MOUSEMOVE,x,y);pump(64);
    auto intermediate=box(pet);
    pump(290);
    event(WM_LBUTTONUP,x,y);
    expect(until([&](){local.load();return local.num(L"buddyPlace",-1)==1&&abs(local.num(L"buddyX",0)-x)<k/6;}),"gentle placement saves coordinates");
    auto here=box(pet);
    expect(abs((intermediate.top+intermediate.bottom)/2-y)>k/6&&abs((here.top+here.bottom)/2-y)<k/6,"spring tracks and settles");
    auto fling=[&](){
        auto pt=start();int step=k/4;
        for(int i=1;i<=6;i++){pump(15);event(WM_MOUSEMOVE,pt.x+step*i,pt.y);}
        event(WM_LBUTTONUP,pt.x+step*6,pt.y);
    };
    fling();
    bool wall=false,back=false;
    for(int i=0;i<95&&!back;i++){
        pump(10);auto b=box(pet);
        if(b.right>=work.right-k/3)wall=true;
        if(wall&&b.right<work.right-k/2)back=true;
    }
    expect(wall&&back,"throw rebounds off work area");
    auto grab=start();event(WM_LBUTTONUP,grab.x,grab.y);pump(150);
    here=box(pet);pump(200);auto held=box(pet);
    expect(EqualRect(&here,&held)&&held.bottom<work.bottom-k/2,"can catch a flying pet");
    fling();
    bool floor=false,rebound=false;
    expect(until([&](){
        auto b=box(pet);
        if(b.bottom>work.bottom-k/4)floor=true;
        if(floor&&b.bottom<work.bottom-k/2)rebound=true;
        local.load();
        return rebound&&abs(local.num(L"buddyY",0)-work.bottom)<k/8;
    },14500),"floor rebounds and saves final resting position");
    here=box(pet);pump(260);held=box(pet);
    expect(EqualRect(&here,&held)&&held.bottom<=work.bottom,"motion stops above taskbar");
}
void buddyLab(Config& local){
    expect(local.patch({{L"buddy",L"1"},{L"buddyPlace",L"2"},{L"buddyRoam",L"0"},{L"buddyVoice",L"1"}}),"activate integrated companion");
    PostMessageW(broker,Reload,0,0);
    HWND f=nullptr,t=nullptr;
    expect(until([&](){
        f=FindWindowW(L"Shiling.Buddy",nullptr);t=FindWindowW(L"Shiling.Bubble",nullptr);
        return f&&t&&IsWindowVisible(f)&&IsWindowVisible(t)&&shown();
    }),"companion and speech painted");
    if(!f||!t)return;
    DWORD pid=0,sp=0;GetWindowThreadProcessId(f,&pid);GetWindowThreadProcessId(t,&sp);
    expect(pid==GetProcessId(program)&&sp==pid,"sprite and speech share the main tray PID");
    expect((GetWindowLongW(t,GWL_EXSTYLE)&WS_EX_TRANSPARENT)&&SendMessageW(t,WM_NCHITTEST,0,0)==HTTRANSPARENT,"bubble cannot intercept clicks");
    auto baseActor=box(f),words=box(t);
    int line=height(words);
    expect(line>=35*scale(testWindow)&&height(baseActor)<64*scale(testWindow),"small default with separate legible text");
    expect(baseActor.bottom<=box(layer).top+int(111*scale(testWindow)),"pet stays above editor");
    SetPropW(f,L"Shiling.SaveCompanion",(HANDLE)1);SetPropW(t,L"Shiling.SaveCompanion",(HANDLE)2);pump(240);
    local.patch({{L"buddySize",L"310"}});PostMessageW(broker,Reload,0,0);
    expect(until([&](){return width(box(f))>=2*width(baseActor)&&IsWindowVisible(t);}),"size increase applied live");
    expect(height(box(t))==line,"font independent of actor size");
    local.patch({{L"buddyFont",L"22"}});PostMessageW(broker,Reload,0,0);
    expect(until([&](){return height(box(t))>line+5&&IsWindowVisible(t);}),"font increase applied live");
    SetPropW(f,L"Shiling.SaveCompanion",(HANDLE)3);SetPropW(t,L"Shiling.SaveCompanion",(HANDLE)4);pump(240);
    PostMessageW(broker,Perform,120,0);pump(260);
    expect(height(box(t))>line*1.5,"word wrap");
    SetPropW(t,L"Shiling.SaveCompanion",(HANDLE)5);pump(220);
    auto r=box(f);
    HWND cover=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"",WS_POPUP,
         r.left-20,r.top-5,width(r)+40,height(r)+70,testWindow,nullptr,GetModuleHandleW(nullptr),nullptr);
    SetWindowPos(cover,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    expect(until([&](){return !IsWindowVisible(f)&&!IsWindowVisible(t);}),"companion yields to popup");
    DestroyWindow(cover);
    expect(until([&](){return IsWindowVisible(f)&&shown();}),"companion returns after popup");
    local.patch({{L"buddyFont",L"15"},{L"buddySize",L"124"},{L"buddyPlace",L"1"},{L"buddySleep",L"0"}});
    PostMessageW(broker,Reload,0,0);pump(400);
    PostMessageW(broker,Perform,11,0);pump(360);
    expect(IsWindowVisible(f)&&width(box(f))>=40,"action playback");
    SetPropW(f,L"Shiling.SaveCompanion",(HANDLE)6);
    metrics("buddy",program,2100);
    PostMessageW(broker,Perform,0,0);pump(210);
    flightLab(f,local);
    PostMessageW(broker,Toggle,0,0);
    expect(until([&](){return !IsWindowVisible(f)&&!IsWindowVisible(t);}),"master pause includes companion");
    PostMessageW(broker,Toggle,0,0);
    expect(until([&](){return IsWindowVisible(f);}),"resume companion");
    auto due=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()+1000;
    PostMessageW(broker,Perform,0,0);
    local.patch({{L"todo.lab",L"0|"+std::to_wstring(due)+L"|试一下本机待办"}});PostMessageW(broker,Reload,0,0);
    expect(until([&](){return !IsWindowVisible(t);}),"temporary local task not due yet");
    expect(until([&](){return IsWindowVisible(t);}),"due task surfaces without settings window");
    menuLab(f,local);
    local.patch({{L"buddy",L"0"}});PostMessageW(broker,Reload,0,0);
    expect(until([&](){return !IsWindow(f)&&!IsWindow(t);}),"disable destroys companion surfaces");
}
bool invokeChat(const Str& dir){
    // Run the production native host on this test desktop, using a synthetic
    // extension ID in a directory not registered with any browser.
    std::string payload=R"({"action":"chat"})";
    DWORD length=(DWORD)payload.size(),got=0;
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    HANDLE inR=nullptr,inW=nullptr,outR=nullptr,outW=nullptr;
    if(!CreatePipe(&inR,&inW,&sa,0)||!CreatePipe(&outR,&outW,&sa,0))return false;
    SetHandleInformation(inW,HANDLE_FLAG_INHERIT,0);SetHandleInformation(outR,HANDLE_FLAG_INHERIT,0);
    STARTUPINFOW si{sizeof(si)};si.dwFlags=STARTF_USESTDHANDLES;
    si.hStdInput=inR;si.hStdOutput=si.hStdError=outW;
    Str programName=dir+L"\\runtime\\GardenLink.exe",args=L"\""+programName+L"\" chrome-extension://abcdefghijklmnopabcdefghijklmnop/ --parent-window=0";
    PROCESS_INFORMATION child{};
    bool launched=CreateProcessW(programName.c_str(),args.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,dir.c_str(),&si,&child)!=FALSE;
    CloseHandle(inR);CloseHandle(outW);
    if(!launched){CloseHandle(inW);CloseHandle(outR);return false;}
    CloseHandle(child.hThread);
    WriteFile(inW,&length,4,&got,nullptr);WriteFile(inW,payload.data(),length,&got,nullptr);CloseHandle(inW);
    bool ok=WaitForSingleObject(child.hProcess,6000)==WAIT_OBJECT_0;
    char reply[120]{};
    if(ok)ok=ReadFile(outR,&length,4,&got,nullptr)&&got==4&&length<sizeof(reply)&&ReadFile(outR,reply,length,&got,nullptr)&&length==got;
    CloseHandle(outR);CloseHandle(child.hProcess);
    return ok&&!strcmp(reply,"{\"opened\":true}");
}
bool panelControl(HWND panel,const wchar_t* label,CONTROLTYPEID wanted,bool invoke=false){
    using Microsoft::WRL::ComPtr;
    ComPtr<IUIAutomation> ui;
    ComPtr<IUIAutomationElement> root,control;
    ComPtr<IUIAutomationCondition> name,kind,match;
    if(FAILED(CoCreateInstance(CLSID_CUIAutomation,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&ui))))return false;
    if(FAILED(ui->ElementFromHandle(panel,&root))||!root)return false;
    VARIANT value{};value.vt=VT_BSTR;value.bstrVal=SysAllocString(label);
    HRESULT hr=ui->CreatePropertyCondition(UIA_NamePropertyId,value,&name);VariantClear(&value);
    // Settings rows have a text label and a checkbox with the same name.
    // Match both properties in the query so the preceding text cannot shadow the control.
    if(FAILED(hr)||!name)return false;
    value.vt=VT_I4;value.lVal=wanted;
    if(FAILED(ui->CreatePropertyCondition(UIA_ControlTypePropertyId,value,&kind))||!kind||
       FAILED(ui->CreateAndCondition(name.Get(),kind.Get(),&match))||!match||
       FAILED(root->FindFirst(TreeScope_Descendants,match.Get(),&control))||!control)return false;
    if(!invoke)return true;
    ComPtr<IUIAutomationInvokePattern> action;
    return SUCCEEDED(control->GetCurrentPatternAs(UIA_InvokePatternId,IID_PPV_ARGS(&action)))&&action&&SUCCEEDED(action->Invoke());
}
bool chatVisible(HWND panel){
    return panelControl(panel,L"和小鲸对话",UIA_EditControlTypeId);
}
bool trayLink(UINT mouse,const wchar_t* label){
    PostMessageW(broker,Tray,1,mouse);
    HWND popup=nullptr;
    if(!until([&](){return (popup=FindWindowW(nullptr,L"时令 · 快捷菜单"))&&IsWindowVisible(popup)&&
                panelControl(popup,label,UIA_ButtonControlTypeId);},5300))return false;
    DWORD pid=0;
    GetWindowThreadProcessId(popup,&pid);
    HANDLE owner=OpenProcess(SYNCHRONIZE,FALSE,pid);
    bool ok=panelControl(popup,label,UIA_ButtonControlTypeId,true)&&until([&](){return !IsWindow(popup);});
    if(owner){ok=ok&&WaitForSingleObject(owner,2400)==WAIT_OBJECT_0;CloseHandle(owner);}
    return ok;
}
int exercise(const Str& dir){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=DefWindowProcW;
    wc.hbrBackground=(HBRUSH)GetStockObject(WHITE_BRUSH);wc.lpszClassName=L"ShilingTestApp";
    RegisterClassW(&wc);
    testWindow=CreateWindowExW(0,wc.lpszClassName,L"本地输入框测试",WS_POPUP,88,70,1296,758,nullptr,nullptr,wc.hInstance,nullptr);
    ShowWindow(testWindow,SW_SHOW);SetForegroundWindow(testWindow);pump(100);
    expect(GetForegroundWindow()==testWindow,"fixture window in private desktop");
    if(errors)return errors;
    Str root=dir+L"\\";
    Config local(root);
    expect(local.patch({{L"exe.custom1",L"WindowLab.exe"},{L"theme",L"snow"}}),"temporary config");
    STARTUPINFOW si{sizeof(si)};PROCESS_INFORMATION pi{};
    Str exe=root+L"时令.exe",cmd=L"\""+exe+L"\" --background";
    if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&pi)){printf("create %ld\n",GetLastError());return 99;}
    program=pi.hProcess;CloseHandle(pi.hThread);
    expect(until([](){broker=FindWindowW(controllerClass,nullptr);layer=FindWindowW(L"Shiling.Surface",nullptr);return broker&&layer;}),"tray and surface created");
    if(!broker)return 98;
    inspect();metrics("idle",program,2400);
    calibrate(extraStart,false);
    if(until(shown)){
        inspect();auto r=box(layer);auto owner=box(testWindow);
        int air=(int)ceil(scale(testWindow)*110);
        int margin=(int)ceil(scale(testWindow)*12),base=(int)ceil(scale(testWindow)*16);
        expect(abs(r.left-owner.left-96+margin)<2&&abs(r.top-owner.top-537+air)<2&&abs(width(r)-1104-2*margin)<2&&abs(height(r)-147-air-base)<2,"frame on saved edges");
        metrics("snow",program,5600);
        testPopup();
        SetWindowPos(testWindow,nullptr,191,159,0,0,SWP_NOSIZE|SWP_NOZORDER);
        expect(until([&](){return shown()&&box(layer).left==r.left+103&&box(layer).top==r.top+89;}),"moves with target");
        SetWindowPos(testWindow,nullptr,0,0,1104,836,SWP_NOMOVE|SWP_NOZORDER);
        expect(until([&](){return shown()&&abs(width(box(layer))-940-2*margin)<2&&abs(box(layer).bottom-921-base)<2;}),"follows resize and bottom inset");
        local.load();auto before=local.get(L"manual.custom1");
        calibrate(extraStart,true);local.load();
        expect(!before.empty()&&local.get(L"manual.custom1")==before,"escape retains saved area");
        PostMessageW(broker,Toggle,0,0);
        expect(until([](){return !shown();}),"paused");
        PostMessageW(broker,Toggle,0,0);
        expect(until(shown),"resumed");
        local.patch({{L"fps",L"0"}});PostMessageW(broker,Reload,0,0);pump(650);
        expect(shown(),"static frame remains");
        testPopup();
        metrics("still",program,2400);
        expect(local.patch({{L"fps",L"30"},{L"pasture",L"1"},{L"prop",L"1"},
            {L"crop",L"2"},{L"planted",L"1640995200000"}}),"garden setup");
        PostMessageW(broker,Reload,0,0);pump(660);
        expect(shown(),"garden visible");testPopup();
        metrics("garden",program,3600);
        buddyLab(local);
        ShowWindow(testWindow,SW_MINIMIZE);
        expect(until([](){return !shown();}),"minimized -> hidden");
        ShowWindow(testWindow,SW_RESTORE);SetForegroundWindow(testWindow);
        expect(until(shown),"reappears on restore");
    }else expect(false,"manual layer visible");
    PostMessageW(broker,Settings,0,0);
    HWND panel=nullptr;
    expect(until([&](){return (panel=FindWindowW(nullptr,L"时令"))&&IsWindowVisible(panel);},6000),"panel launched");
    if(panel){
        pump(650);DWORD pid;GetWindowThreadProcessId(panel,&pid);
        auto process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ|SYNCHRONIZE,FALSE,pid);
        SetForegroundWindow(panel);pump(340);
        expect(!shown(),"switching applications hides layer");
        if(process)metrics("panel",process,2300);
        CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        expect(trayLink(WM_RBUTTONUP,L"布置")&&until([&](){
            return panelControl(panel,L"选择种子",UIA_ButtonControlTypeId);}),"right-click tray opens farm in existing panel");
        expect(trayLink(WM_LBUTTONUP,L"对话")&&until([&](){return chatVisible(panel);}),"left-click tray opens chat in existing panel");
        expect(trayLink(WM_RBUTTONUP,L"手记")&&until([&](){
            return panelControl(panel,L"添加待办",UIA_ButtonControlTypeId);}),"tray journal opens at tasks");
        expect(invokeChat(dir),"native host accepts fixed chat command");
        expect(until([&](){return chatVisible(panel);},4000),"existing panel switches to chat");
        PostMessageW(panel,WM_CLOSE,0,0);
        expect(process&&WaitForSingleObject(process,4000)==WAIT_OBJECT_0,"panel process exits fully");
        if(process)CloseHandle(process);
        expect(invokeChat(dir),"native host opens partner from tray");
        expect(until([&](){return (panel=FindWindowW(nullptr,L"时令"))&&IsWindowVisible(panel)&&chatVisible(panel);},6000),
            "fresh panel opens on chat, no extra pet process");
        if(panel){PostMessageW(panel,WM_CLOSE,0,0);until([&](){return !IsWindow(panel);});}
        pump(250);
        expect(trayLink(WM_LBUTTONUP,L"设置"),"settings shortcut invoked and flyout closed");
        expect(until([&](){return (panel=FindWindowW(nullptr,L"时令"))&&IsWindowVisible(panel);},5200),
            "settings shortcut reopens a closed panel");
        expect(until([&](){return panel&&panelControl(panel,L"边角装饰",UIA_CheckBoxControlTypeId);},3200),
            "new panel opens directly on settings");
        if(panel){PostMessageW(panel,WM_CLOSE,0,0);until([&](){return !IsWindow(panel);});}
        CoUninitialize();
    }
    PostMessageW(broker,Quick,0,0);
    HWND quick=nullptr;
    expect(until([&](){return (quick=FindWindowW(nullptr,L"时令 · 快捷菜单"))&&IsWindowVisible(quick);},5400),"tray menu launched");
    if(quick){PostMessageW(quick,WM_CLOSE,0,0);expect(until([&](){return !IsWindow(quick);}),"menu closes");}
    DestroyWindow(testWindow);pump(350);
    pump(6200);
    metrics("after",program,2100);
    PostMessageW(broker,Exit,0,0);
    expect(WaitForSingleObject(program,4700)==WAIT_OBJECT_0,"clean exit");
    CloseHandle(program);
    expect(!FindWindowW(L"Shiling.Surface",nullptr),"surface removed");
    return errors;
}
}
int wmain(int argc,wchar_t** argv){
    if(argc!=3)return 32;
    Str mode=argv[1],dir=argv[2];
    if(mode==L"test"){
        FILE* fp=nullptr;_wfreopen_s(&fp,(dir+L"\\lab.log").c_str(),L"w",stdout);
        if(!fp)return 34;
        return exercise(dir);
    }
    // The executable built with lab-focus.h uses its own application mutex. Refuse
    // only another window lab. A normal release is isolated on the input desktop.
    HANDLE competing=OpenMutexW(SYNCHRONIZE,FALSE,L"Local\\Shiling.WindowLab.Instance.1");
    if(competing){CloseHandle(competing);printf("Another WindowLab is running.\n");return 31;}
    Str name=L"ShilingTest"+std::to_wstring(GetCurrentProcessId());
    HDESK local=CreateDesktopW(name.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
    if(!local){printf("Desktop not available: %lu\n",GetLastError());return 30;}
    STARTUPINFOW si{sizeof(si)};si.lpDesktop=name.data();PROCESS_INFORMATION pi{};
    wchar_t exe[4096];GetModuleFileNameW(nullptr,exe,4096);
    Str command=L"\""+Str(exe)+L"\" test \""+dir+L"\"";
    if(!CreateProcessW(exe,command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))return 33;
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess,110000);
    DWORD code;GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hProcess);CloseDesktop(local);
    return (int)code;
}
