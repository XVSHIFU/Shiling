#include "locator.h"
namespace sl {
using Microsoft::WRL::ComPtr;
using Node=ComPtr<IUIAutomationElement>;
static Str classOf(IUIAutomationElement* node){
    BSTR b=nullptr;
    if(!node||FAILED(node->get_CurrentClassName(&b))||!b)return {};
    Str str(b,SysStringLen(b));SysFreeString(b);return str;
}
static bool has(const Str& s,const wchar_t* part){return s.find(part)!=Str::npos;}
static RECT rectOf(IUIAutomationElement* node){
    RECT r{};BOOL hidden=TRUE;
    if(!node||FAILED(node->get_CurrentBoundingRectangle(&r))||FAILED(node->get_CurrentIsOffscreen(&hidden))||hidden)return {};
    return r;
}
static bool inHost(RECT r,RECT w,float zoom){
    return width(r)>=90*zoom&&height(r)>=18*zoom&&width(r)<=12000&&height(r)<6200&&
           r.left>=w.left-4&&r.top>=w.top-4&&r.right<=w.right+4&&r.bottom<=w.bottom+4;
}
Str serializeMark(RECT host,RECT pick,float zoom){
    if(width(host)<30||height(host)<30||!inHost(pick,host,zoom))return {};
    int left=(int)lround((pick.left-host.left)*10000.0/width(host));
    int right=(int)lround((pick.right-host.left)*10000.0/width(host));
    bool bottom=host.bottom-pick.bottom<height(host)*.24;
    int anchor=bottom?(int)lround((host.bottom-pick.bottom)*100/zoom):(int)lround((pick.top-host.top)*10000./height(host));
    int size=(int)lround(height(pick)*100/zoom);
    return std::to_wstring(left)+L","+std::to_wstring(right)+L","+std::to_wstring(anchor)+L","+std::to_wstring(size)+(bottom?L",1":L",0");
}
bool restoreMark(const Str& data,RECT host,float zoom,RECT& pick){
    if(data.size()>90)return false;
    int l=0,r=0,a=0,size=0,bottom=0;
    if(swscanf_s(data.c_str(),L"%d,%d,%d,%d,%d",&l,&r,&a,&size,&bottom)!=5||
        l<0||r>10000||r<=l||a<0||a>400000||size<1800||size>400000)return false;
    int px=(int)lround(size*zoom/100);
    int y=bottom?host.bottom-(int)lround(a*zoom/100)-px:host.top+(int)lround(a*height(host)/10000.);
    pick={host.left+lround(l*width(host)/10000.),y,host.left+lround(r*width(host)/10000.),y+px};
    return inHost(pick,host,zoom);
}
bool Location::valid(RECT& current)const{
    if(!handle||app<0||app>=hostCount||GetForegroundWindow()!=handle||!canTrack(handle)||GetTickCount64()-seen>1750)return false;
    RECT now=box(handle);
    if(width(outer)!=width(now)||height(outer)!=height(now))return false;
    current=frame;
    OffsetRect(&current,now.left-outer.left,now.top-outer.top);
    return inHost(current,now,dpi);
}
bool Finder::start(){
    if(api&&walker&&controls)return true;
    if(FAILED(CoCreateInstance(CLSID_CUIAutomation8,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&api))))return false;
    Ptr<IUIAutomation2> api2;
    if(SUCCEEDED(api.As(&api2))){api2->put_ConnectionTimeout(650);api2->put_TransactionTimeout(800);}
    if(FAILED(api->get_RawViewWalker(&walker)))return false;
    Ptr<IUIAutomationCondition> edit,combo;
    VARIANT v{};v.vt=VT_I4;
    v.lVal=UIA_EditControlTypeId;api->CreatePropertyCondition(UIA_ControlTypePropertyId,v,&edit);
    v.lVal=UIA_ComboBoxControlTypeId;api->CreatePropertyCondition(UIA_ControlTypePropertyId,v,&combo);
    v.lVal=UIA_GroupControlTypeId;api->CreatePropertyCondition(UIA_ControlTypePropertyId,v,&group);
    // Only query state below the composer during normal operation. On changes,
    // ask for the geometry of actual popups, including Electron's in-page menus.
    v.lVal=ExpandCollapseState_Expanded;
    api->CreatePropertyCondition(UIA_ExpandCollapseExpandCollapseStatePropertyId,v,&expanded);
    const auto include=[&](PROPERTYID prop,VARIANT value){
        Ptr<IUIAutomationCondition> clause,joined;
        if(FAILED(api->CreatePropertyCondition(prop,value,&clause))||!clause)return;
        if(!menuTypes)menuTypes=clause;
        else if(SUCCEEDED(api->CreateOrCondition(menuTypes.Get(),clause.Get(),&joined)))menuTypes=joined;
    };
    for(long id:{UIA_MenuControlTypeId,UIA_ToolTipControlTypeId,UIA_WindowControlTypeId}){
        v.lVal=id;include(UIA_ControlTypePropertyId,v);
    }
    for(auto role:{L"dialog",L"alertdialog",L"listbox",L"tooltip",L"menu"}){
        VARIANT a{};a.vt=VT_BSTR;a.bstrVal=SysAllocString(role);
        if(a.bstrVal)include(UIA_AriaRolePropertyId,a);
        VariantClear(&a);
    }
    if(SUCCEEDED(api->CreateCacheRequest(&geometry))&&geometry){
        geometry->AddProperty(UIA_BoundingRectanglePropertyId);
        geometry->AddProperty(UIA_IsOffscreenPropertyId);
    }
    return group&&edit&&combo&&SUCCEEDED(api->CreateOrCondition(edit.Get(),combo.Get(),&controls));
}
void Finder::clear(){
    parent.Reset();last=nullptr;expires=retryAfter=0;
    sheets.clear();previouslyOpen=false;inspectAt=probedAt=eventSeen=0;
}

// No TextPattern, ValuePattern or display names. Search only in a recognized foreground client.
void Finder::discover(HWND h,int id,float s){
    parent.Reset();
    if(id>=extraStart||!start())return;
    Node root;
    if(FAILED(api->ElementFromHandle(h,&root))||!root)return;
    RECT win=box(h);Str app=hosts[id].key;
    int best=-1;
    auto consider=[&](Node node,RECT r,int score){
        if(inHost(r,win,s)&&score>best){parent=node;best=score;}
    };
    ComPtr<IUIAutomationElementArray> els;
    if(SUCCEEDED(root->FindAll(TreeScope_Descendants,controls.Get(),&els))&&els){
        int count=0;els->get_Length(&count);
        for(int i=0;i<std::min(count,50);i++){
            Node item;els->GetElement(i,&item);if(!item)continue;
            BOOL secret=FALSE,focus=FALSE;
            if(FAILED(item->get_CurrentIsPassword(&secret))||secret)continue;
            RECT edit=rectOf(item.Get());
            if(width(edit)<127*s||height(edit)<12*s)continue;
            Str cls=classOf(item.Get());
            if(has(cls,L"search")||has(cls,L"Search"))continue;
            if(app==L"codex"&&!has(cls,L"ProseMirror"))continue;
            if(app==L"dsh"&&!has(cls,L"_input")&&!has(cls,L"ProseMirror"))continue;
            item->get_CurrentHasKeyboardFocus(&focus);
            int rank=(focus?9000:0)+width(edit)/3;
            Node node=item;
            for(int level=0;level<9&&node;level++){
                Node p;if(FAILED(walker->GetParentElement(node.Get(),&p))||!p)break;
                node=p;RECT r=rectOf(p.Get());
                if(!inHost(r,win,s)||height(r)<38*s||height(r)>height(win)*.76)continue;
                Str panel=classOf(p.Get());
                bool matches=
                    (app==L"codex"&&has(panel,L"ComposerLayoutBody"))||
                    (app==L"dsh"&&(has(panel,L"_card")||has(panel,L"_composer")))||
                    (app==L"zcode"&&(has(panel,L"shadow-composer-soft")||has(panel,L"chat-composer-input-surface")))||
                    (app==L"agy"&&has(panel,L"surface-composer "))||
                    (app==L"doubao"&&has(panel,L"input-content-container"))||
                    ((app==L"buddy"||app==L"claude"||app==L"pidesk")&&(has(panel,L"composer")||has(panel,L"chat-input")||has(panel,L"input-container")));
                if(matches){
                    int bonus=(app==L"zcode"&&has(panel,L"chat-composer-input-surface"))?2400:2000;
                    consider(p,r,rank+bonus-level);continue;
                }
                // In Qwen's native accessibility bridge the composer classes are empty.
                if((app==L"qwen"||app==L"buddy"||app==L"pidesk"||app==L"claude")&&
                    width(edit)>.33*width(win)&&width(r)-width(edit)>=6*s&&width(r)-width(edit)<110*s&&
                    edit.top-r.top>=4*s&&edit.top-r.top<56*s&&r.bottom-edit.bottom>19*s&&r.bottom-edit.bottom<103*s&&
                    r.bottom>win.top+height(win)*.45&&height(r)>57*s)
                    consider(p,r,rank+300-level);
            }
        }
    }
    if(parent||(app!=L"doubao"&&app!=L"buddy"&&app!=L"claude"&&app!=L"pidesk"))return;
    // Some Chromium bridges expose a Group rather than an Edit. Cache class names in one round trip.
    Ptr<IUIAutomationCacheRequest> cache;
    if(FAILED(api->CreateCacheRequest(&cache)))return;
    cache->AddProperty(UIA_ClassNamePropertyId);
    els.Reset();
    if(FAILED(root->FindAllBuildCache(TreeScope_Descendants,group.Get(),cache.Get(),&els))||!els)return;
    int count=0;els->get_Length(&count);
    for(int i=count-1;i>=0&&i>=count-1800;i--){
        Node node;els->GetElement(i,&node);if(!node)continue;
        BSTR b=nullptr;
        if(FAILED(node->get_CachedClassName(&b))||!b)continue;
        Str cls(b,SysStringLen(b));SysFreeString(b);
        if(!has(cls,L"input-content-container")&&!has(cls,L"chat-input-container")&&!has(cls,L"chat-composer"))continue;
        RECT r=rectOf(node.Get());
        if(width(r)>200*s&&height(r)>=44*s&&height(r)<height(win)*.72)consider(node,r,width(r));
    }
}
static std::atomic<ULONGLONG> lastPopupEvent(0);
void popupChanged(){
    const auto now=GetTickCount64();
    if(now-lastPopupEvent.exchange(now)>40)ping();
}
static void coverWindows(Location& loc){
    DWORD client=0;
    GetWindowThreadProcessId(loc.handle,&client);
    HWND w=GetWindow(loc.handle,GW_HWNDPREV);
    for(int i=0;w&&i<96;i++,w=GetWindow(w,GW_HWNDPREV)){
        if(!IsWindowVisible(w)||IsIconic(w))continue;
        DWORD pid=0;GetWindowThreadProcessId(w,&pid);
        if(pid==GetCurrentProcessId())continue;
        if(pid!=client&&GetAncestor(w,GA_ROOTOWNER)!=loc.handle){
            wchar_t name[64]={};
            GetClassNameW(w,name,64);
            if(wcscmp(name,L"#32768")&&_wcsicmp(name,L"tooltips_class32"))continue;
        }
        auto r=box(w);
        if(width(r)>5&&height(r)>5)loc.covers.add(loc.frame,loc.dpi,r);
    }
}
void Finder::checkCovers(Location& loc){
    coverWindows(loc);
    // Custom EXEs are strictly manual. No UI tree access outside the supported list.
    if(loc.app>=extraStart||!start()||!menuTypes||!geometry)return;
    const ULONGLONG now=GetTickCount64(),event=lastPopupEvent;
    bool open=false;
    if(parent&&expanded&&!loc.calibrated){
        Node button;
        open=SUCCEEDED(parent->FindFirst(TreeScope_Descendants,expanded.Get(),&button))&&button;
    }
    const bool toggled=previouslyOpen!=open;
    previouslyOpen=open;
    // Keep a cheap cached handle to each open menu. Poll that handle on motion
    // and never enumerate the whole app on every frame or pointer movement.
    if(toggled||now>=inspectAt||(eventSeen!=event&&now-probedAt>=225)){
        probedAt=now;eventSeen=event;
        Node root;Ptr<IUIAutomationElementArray> all;
        if(SUCCEEDED(api->ElementFromHandle(loc.handle,&root))&&root&&
           SUCCEEDED(root->FindAllBuildCache(TreeScope_Descendants,menuTypes.Get(),geometry.Get(),&all))&&all){
            sheets.clear();
            int count=0;all->get_Length(&count);
            for(int i=count-1;i>=0&&i>=count-48;i--){
                Node panel;all->GetElement(i,&panel);if(!panel)continue;
                RECT r{};BOOL hidden=TRUE;
                if(FAILED(panel->get_CachedIsOffscreen(&hidden))||hidden||
                    FAILED(panel->get_CachedBoundingRectangle(&r))||width(r)<5||height(r)<5)continue;
                // The root document and client itself are never a foreground sheet.
                if(EqualRect(&loc.outer,&r))continue;
                // A real menu can be wholly above the drawing area. Keep its
                // handle so that opening it doesn't blank an unrelated scene.
                loc.covers.add(loc.frame,loc.dpi,r);
                sheets.push_back(panel);
            }
        }
        inspectAt=now+(open&&sheets.empty()?220:open?900:loc.calibrated?1700:3400);
    }else{
        for(auto i=sheets.begin();i!=sheets.end();){
            auto r=rectOf(i->Get());
            if(IsRectEmpty(&r)){i=sheets.erase(i);inspectAt=0;}
            else{loc.covers.add(loc.frame,loc.dpi,r);++i;}
        }
    }
    // During a portal's opening transition its control can already report
    // expanded while the sheet has no bounds yet. Avoid painting over it.
    if(open&&!loc.covers.n&&sheets.empty()){
        RECT area=surfaceBounds(loc.frame,loc.dpi);
        loc.covers.add(loc.frame,loc.dpi,area);
    }
}
Location Finder::read(HWND h,int id,const Str& manual){
    Location loc;if(id<0||id>=hostCount||!canTrack(h))return loc;
    auto now=GetTickCount64();
    if(h!=last){clear();last=h;}
    loc.outer=box(h);loc.app=id;loc.dpi=scale(h);
    if(!manual.empty()){
        if(!restoreMark(manual,loc.outer,loc.dpi,loc.frame))return {};
        loc.calibrated=true;
    }else{
        if((!parent||now>=expires)&&now>=retryAfter){
            discover(h,id,loc.dpi);
            retryAfter=now+(parent?180:1800);
            expires=now+8500;
        }
        if(!parent)return {};
        loc.frame=rectOf(parent.Get());
        if(!inHost(loc.frame,loc.outer,loc.dpi)){parent.Reset();return {};}
    }
    loc.handle=h;checkCovers(loc);loc.seen=GetTickCount64();return loc;
}

namespace {
std::mutex state;
Profile policy;
bool suspended=false;
Location current;
std::atomic<bool> ended(false);
HANDLE wake=nullptr,threadHandle=nullptr;
DWORD WINAPI track(void*){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    {
        Finder finder;
        HWND last=nullptr;
        int id=-1;
        unsigned gen=0;
        while(!ended){
            HWND h=GetForegroundWindow();
            if(last!=h||gen!=extras.generation){last=h;gen=extras.generation;id=hostFor(h);finder.clear();}
            bool active;Str manual;
            {
                std::lock_guard<std::mutex> lock(state);
                active=!suspended&&!policy.paused&&id>=0&&policy.enabled[id];
                if(active)manual=policy.manual[id];
            }
            Location result;
            if(active)result=finder.read(h,id,manual);
            else finder.clear();
            {
                std::lock_guard<std::mutex> lock(state);current=result;
            }
            if(!ended){
                DWORD delay=result.handle?(result.covers.n?80:result.calibrated?220:110):active?650:1400;
                WaitForSingleObject(wake,delay);
            }
        }
    }
    CoUninitialize();return 0;
}
}
void startWorker(){
    wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    if(wake)threadHandle=CreateThread(nullptr,0,track,nullptr,0,nullptr);
}
void ping(){if(wake)SetEvent(wake);}
void setPolicy(const Profile& p,bool calibrating){
    {std::lock_guard<std::mutex> lock(state);policy=p;suspended=calibrating;current={};}
    ping();
}
Location location(){std::lock_guard<std::mutex> lock(state);return current;}
void stopWorker(){
    ended=true;ping();
    if(threadHandle){WaitForSingleObject(threadHandle,2200);CloseHandle(threadHandle);}
    if(wake){CloseHandle(wake);wake=nullptr;}
}
}
