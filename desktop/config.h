#pragma once
#include <windows.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cwctype>
#include <string>
#include <sstream>
#include <vector>
#include <map>
#include <mutex>
#include <atomic>
#include "names.h"
#include "../core/scene.h"

namespace sl {
using Str=std::wstring;
struct Host { const wchar_t *key,*label,*executables; int radius; bool enabled; };
#include "apps.h"
constexpr int hostCount=(int)std::size(hosts);
constexpr int themeSize=(int)std::size(themeKeys);
const wchar_t controllerClass[]=L"Shiling.Desktop.Window.1";
enum Events { Reload=WM_APP+91, Quick, Settings, Exit, Calibrate, Calibrated, Tray, Wakeup, Toggle, Friend, Perform, Navigate };
inline Str folder(){
    wchar_t name[4096]{};
    GetModuleFileNameW(nullptr,name,4096);
    Str full(name);
    return full.substr(0,full.find_last_of(L"\\/")+1);
}
inline Str widen(const std::string &s){
    if(s.empty())return L"";
    int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.c_str(),(int)s.size(),nullptr,0);
    Str result(count,L'\0');
    if(count)MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.c_str(),(int)s.size(),result.data(),count);
    return result;
}
inline std::string narrow(const Str &s){
    int n=WideCharToMultiByte(CP_UTF8,0,s.c_str(),(int)s.size(),nullptr,0,nullptr,nullptr);
    std::string result(n,'\0');
    if(n)WideCharToMultiByte(CP_UTF8,0,s.c_str(),(int)s.size(),result.data(),n,nullptr,nullptr);
    return result;
}
inline bool overwrite(const Str& filename,const Str& text) {
    Str temp=filename+L"."+std::to_wstring(GetCurrentProcessId())+L".new";
    auto bytes=narrow(text);
    HANDLE file=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD count=0;bool success=WriteFile(file,bytes.data(),(DWORD)bytes.size(),&count,nullptr)!=0&&count==bytes.size();
    CloseHandle(file);
    if (success && MoveFileExW(temp.c_str(),filename.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    DeleteFileW(temp.c_str());return false;
}
inline int lookup(const Str& key){
    for(int i=0;i<themeSize;i++)if(key==themeKeys[i])return i;
    return -1;
}
inline int resolve(int year,int md,bool holiday,int birthday){
    const auto& row=dates[std::clamp(year,2000,2100)-2000];
    if(holiday){
        if(birthday>0&&birthday==md)return 39;
        for(int i=0;i<12;i++)if(row[24+i]==md&&row[24+i])return i+29;
    }
    int result=21;
    for(int n=0;n<24;n++){
        int j=(22+n)%24;
        if(md>=row[j])result=j;
    }
    return result;
}
inline int day(){
    SYSTEMTIME s{};GetLocalTime(&s);
    return s.wYear*10000+s.wMonth*100+s.wDay;
}
inline int iw(const Str &s,int alt){
    wchar_t* last=nullptr;long v=wcstol(s.c_str(),&last,10);
    return !s.empty()&&last&&*last==0?(int)v:alt;
}
inline unsigned tint(const Str &s){
    if(s.size()!=6||s.find_first_not_of(L"0123456789ABCDEFabcdef")!=Str::npos)return 0xffffffff;
    return (unsigned)wcstoul(s.c_str(),nullptr,16);
}
struct Profile {
    int theme=0,fps=30,flags=3,opacity=100;
    unsigned color=0xffffffff;
    float density=1,level=1,speed=1;
    bool paused=false;
    bool enabled[hostCount]{};
    int themeByApp[hostCount]{};
    Str manual[hostCount];
    int date=0;
    long long planted=0,fed=0;
    int crop=0,prop=0,reverse=0;
};
struct Config {
    const Str path;
    explicit Config(const Str& base=folder()):path(base+L"settings.ini"){}
    std::map<Str,Str> entries;
    void load(){
        entries.clear();
        HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,
            OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return;
        std::string data(65536,'\0');
        DWORD n=0;ReadFile(f,data.data(),(DWORD)data.size(),&n,nullptr);CloseHandle(f);
        data.resize(n);
        std::wistringstream stream(widen(data)); Str line;
        while(std::getline(stream,line)){
            if(!line.empty()&&line.front()==0xfeff)line.erase(0,1);
            if(!line.empty()&&line.back()==L'\r')line.pop_back();
            auto mark=line.find(L'=');
            if(mark==Str::npos||mark==0)continue;
            entries[line.substr(0,mark)]=line.substr(mark+1);
        }
    }
    Str get(const Str &key, Str alt=L"")const{
        auto i=entries.find(key);
        return i==entries.end()?alt:i->second;
    }
    int num(const Str& key,int alt)const{return iw(get(key),alt);}
    Profile profile()const{
        Profile p{};
        p.paused=num(L"paused",0)!=0;
        p.date=day();
        p.theme=lookup(get(L"theme",L"auto"));
        if(p.theme<0)p.theme=resolve(p.date/10000,p.date%10000,num(L"holidays",1)!=0,num(L"birthday",0));
        p.fps=num(L"fps",30); if(p.fps!=0&&p.fps!=15&&p.fps!=60)p.fps=30;
        p.opacity=std::clamp(num(L"opacity",100),20,100);
        p.density=.01f*std::clamp(num(L"density",100),0,200);
        p.level=.01f*std::clamp(num(L"level",100),0,180);
        p.speed=.01f*std::clamp(num(L"speed",100),20,200);
        p.color=tint(get(L"color"));
        p.flags=scene::Outside|(num(L"corners",1)?scene::Edges:0)|(num(L"interactive",1)?scene::Touch:0)
            |(num(L"visitors",1)?0:scene::NoVisitors)|(num(L"pasture",0)?scene::Pasture:0);
        p.planted=_wtoi64(get(L"planted").c_str());
        p.fed=_wtoi64(get(L"fed").c_str());
        p.crop=std::clamp(num(L"crop",0),0,2);
        p.prop=std::clamp(num(L"prop",0),0,3);
        p.reverse=num(L"reverse",0)==1;
        for(int i=0;i<hostCount;i++){
            Str key=hosts[i].key;
            p.enabled[i]=num(L"enabled."+key,hosts[i].enabled?1:0)!=0;
            p.manual[i]=get(L"manual."+key);
            p.themeByApp[i]=lookup(get(L"theme."+key));
            if(p.themeByApp[i]<0)p.themeByApp[i]=p.theme;
        }
        return p;
    }
    bool patch(std::initializer_list<std::pair<Str,Str>> changes) {
        HANDLE guard=CreateMutexW(nullptr,FALSE,L"Local\\Shiling.Settings.1");
        if(!guard)return false;
        DWORD got=WaitForSingleObject(guard,1500);
        if(got!=WAIT_OBJECT_0&&got!=WAIT_ABANDONED){CloseHandle(guard);return false;}
        load();
        for(const auto& p:changes){if(p.second.empty())entries.erase(p.first);else entries[p.first]=p.second;}
        Str text;
        for(auto& p:entries)text+=p.first+L"="+p.second+L"\r\n";
        bool saved=overwrite(path,text);
        ReleaseMutex(guard);CloseHandle(guard);
        return saved;
    }
};
inline int width(RECT r){return r.right-r.left;}
inline int height(RECT r){return r.bottom-r.top;}
inline RECT box(HWND hwnd){RECT r{}; GetWindowRect(hwnd,&r);return r;}
inline float scale(HWND w){auto dpi=GetDpiForWindow(w);return dpi>0?dpi/96.f:1.f;}
struct ExtraNames {
    std::mutex gate;
    Str names[hostCount];
    std::atomic<unsigned> generation{0};
    void load(const Config& cfg){
        std::lock_guard<std::mutex> lock(gate);
        for(int i=extraStart;i<hostCount;i++)names[i]=cfg.get(L"exe."+Str(hosts[i].key));
        generation++;
    }
    int identify(const Str& file){
        std::lock_guard<std::mutex> lock(gate);
        for(int i=extraStart;i<hostCount;i++)
            if(!names[i].empty()&&CompareStringOrdinal(file.c_str(),-1,names[i].c_str(),-1,TRUE)==CSTR_EQUAL)return i;
        return -1;
    }
};
inline ExtraNames extras;
inline int hostFor(HWND hwnd){
    if(!hwnd)return -1;
    DWORD pid=0;GetWindowThreadProcessId(hwnd,&pid);
    if(pid==0||pid==GetCurrentProcessId())return -1;
    HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!p)return -1;
    wchar_t exe[2048];DWORD size=2048;
    BOOL ok=QueryFullProcessImageNameW(p,0,exe,&size);CloseHandle(p);
    if(!ok)return -1;
    Str name(exe,size);name=name.substr(name.find_last_of(L"\\/")+1);
    for(auto &c:name)c=(wchar_t)towlower(c);
    Str match=L","+name+L",";
    for(int i=0;i<extraStart;i++)if(wcsstr(hosts[i].executables,match.c_str()))return i;
    return extras.identify(name);
}
inline bool canTrack(HWND h){
    if(!h||IsIconic(h)||!IsWindowVisible(h))return false;
    RECT win=box(h);float s=scale(h);
    return width(win)>205*s&&height(win)>130*s;
}
}
