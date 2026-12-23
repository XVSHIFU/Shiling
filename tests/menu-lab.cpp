#include "../desktop/locator.h"
#include <cstdio>
using namespace sl;
static int errors;
static HWND host;
static BOOL CALLBACK windowForProcess(HWND w,LPARAM wanted){
    DWORD id=0;GetWindowThreadProcessId(w,&id);
    if(id==wanted&&canTrack(w)){host=w;return FALSE;}
    return TRUE;
}
static void expect(const char *name,bool ok){
    printf("%s %s\n",ok?"ok":"FAIL",name);if(!ok)errors++;
}
int wmain(int argc,wchar_t**argv){
    if(argc!=2)return 2;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Str label=L"ShilingMenuTest"+std::to_wstring(GetCurrentProcessId());
    auto old=GetThreadDesktop(GetCurrentThreadId());
    auto desk=CreateDesktopW(label.c_str(),nullptr,nullptr,0,GENERIC_ALL,nullptr);
    if(!desk||!SetThreadDesktop(desk)){printf("No private desktop (%lu)\n",GetLastError());return 3;}
    STARTUPINFOW si{sizeof si};si.lpDesktop=label.data();PROCESS_INFORMATION proc{};
    if(!CreateProcessW(argv[1],nullptr,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&proc))return 4;
    CloseHandle(proc.hThread);
    for(int i=0;i<80&&!host;i++){Sleep(70);EnumDesktopWindows(desk,windowForProcess,proc.dwProcessId);}
    expect("private fixture",host!=nullptr);
    if(host){
        Sleep(280);CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        {
            Finder finder;
            auto read=[&](int state){
                DWORD_PTR result=0;
                if(!SendMessageTimeoutW(host,WM_APP+231,state,0,SMTO_BLOCK,1000,&result)||result!=1)errors++;
                Sleep(95);
                return finder.read(host,0,L"");
            };
            auto a=read(0);
            expect("empty composer identified",a.handle==host&&!a.covers.n);
            auto b=read(1);
            expect("expanded button detected",finder.previouslyOpen);
            int border=(int)ceil(1.5*b.dpi);
            if(b.covers.n==1){
                auto r=b.covers.rects[0];
                printf("cover %ld,%ld %dx%d (scale %.2f)\n",r.left,r.top,width(r),height(r),b.dpi);
                expect("in-window menu at right",abs(r.left+border-413*b.dpi)<3&&abs(r.top+border-68*b.dpi)<3&&
                       abs(width(r)-2*border-255*b.dpi)<3&&abs(height(r)-2*border-97*b.dpi)<3);
            }else expect("single menu mask",false);
            auto c=read(2);
            expect("cached menu moves left",c.covers.n==1&&c.covers.rects[0].left==0&&
                   abs(c.covers.rects[0].right-border-247*c.dpi)<3);
            auto d=read(3);
            expect("non-overlapping menu doesn't hide scene",!d.covers.n);
            auto e=read(0);
            expect("dismissed",!finder.previouslyOpen&&!e.covers.n);
            auto f=read(4);
            expect("no painting until menu has bounds",f.covers.n==1&&width(f.covers.rects[0])==width(sl::surfaceBounds(f.frame,f.dpi)));
            Sleep(240);
            auto g=read(1);
            expect("local mask once menu appears",g.covers.n==1&&g.covers.rects[0].left>0);
            auto h=read(0);
            expect("no stale mask",h.handle==host&&!h.covers.n);
        }
        CoUninitialize();
        PostMessageW(host,WM_CLOSE,0,0);
    }
    expect("test client closed",WaitForSingleObject(proc.hProcess,2800)==WAIT_OBJECT_0);
    CloseHandle(proc.hProcess);SetThreadDesktop(old);CloseDesktop(desk);return errors?1:0;
}
