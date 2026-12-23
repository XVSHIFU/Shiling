#pragma once
#define SHILING_TEST_DESKTOP 1
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#pragma comment(lib,"gdiplus.lib")
#undef near
// Non-input desktops cannot own the interactive foreground. Use just the
// known fixture and panel HWNDs in this test-only build. No shipping hooks.
inline HWND LabDesktopTop(){
    if(auto p=FindWindowW(nullptr,L"时令"))return p;
    if(auto p=FindWindowW(nullptr,L"时令 · 快捷菜单"))return p;
    if(auto p=FindWindowW(L"Shiling.Selection",nullptr))return p;
    return FindWindowW(L"ShilingTestApp",nullptr);
}
#define GetForegroundWindow LabDesktopTop
// Use a separate application mutex. The user's tray instance may be running.
inline HANDLE LabMutex(LPSECURITY_ATTRIBUTES sa,BOOL owner,LPCWSTR name){
    return CreateMutexW(sa,owner,name&&!lstrcmpW(name,L"Local\\Shiling.Desktop.Instance.1")?
        L"Local\\Shiling.WindowLab.Instance.1":name);
}
#define CreateMutexW LabMutex

// Synthetic cursor coordinates exist only on the isolated test desktop.
inline BOOL LabBuddyCursor(POINT* p){
    auto f=FindWindowW(L"Shiling.Buddy",nullptr);
    auto value=f?GetPropW(f,L"Shiling.Lab.Pointer"):nullptr;
    if(!value)return GetCursorPos(p);
    p->x=(short)LOWORD((ULONG_PTR)value);p->y=(short)HIWORD((ULONG_PTR)value);
    return TRUE;
}
inline SHORT LabBuddyButton(int key){
    auto f=FindWindowW(L"Shiling.Buddy",nullptr);
    if(f&&GetPropW(f,L"Shiling.Lab.Pointer")&&(key==VK_LBUTTON||key==VK_RBUTTON))return SHORT(0x8000);
    return GetAsyncKeyState(key);
}
#define GetCursorPos LabBuddyCursor
#define GetAsyncKeyState LabBuddyButton

inline BOOL LabTrackMenu(HMENU menu,UINT flags,int x,int y,HWND host,LPTPMPARAMS prms){
    SetPropW(host,L"Shiling.Lab.Last",(HANDLE)(ULONG_PTR)GetMenuItemID(menu,GetMenuItemCount(menu)-1));
    SetPropW(host,L"Shiling.Lab.Active",(HANDLE)menu);
    auto value=TrackPopupMenuEx(menu,flags,x,y,host,prms);
    SetPropW(host,L"Shiling.Lab.Selected",(HANDLE)(ULONG_PTR)(value+1));
    RemovePropW(host,L"Shiling.Lab.Active");return value;
}
#define TrackPopupMenuEx LabTrackMenu

// Inspect only our test build's own DIB immediately before presentation.
// Return a two-bit visibility mask for the left and right parts of the rim.
inline BOOL LabPresent(HWND hwnd,HDC dst,POINT* pos,SIZE* size,HDC src,POINT* at,
                       COLORREF key,BLENDFUNCTION* blend,DWORD flags){
    const auto ok=UpdateLayeredWindow(hwnd,dst,pos,size,src,at,key,blend,flags);
    BITMAP b{};
    if(ok&&GetObjectW(GetCurrentObject(src,OBJ_BITMAP),sizeof b,&b)&&b.bmBits&&b.bmBitsPixel==32){
        ULONG_PTR sample=(ULONG_PTR)RemovePropW(hwnd,L"Shiling.SaveCompanion");
        if(sample>0&&sample<10){
            // On a private non-input desktop there is no readable screen.
            // Capture only our own premultiplied companion surfaces.
            Gdiplus::Bitmap view(b.bmWidth,b.bmHeight,b.bmWidthBytes,PixelFormat32bppPARGB,(BYTE*)b.bmBits);
            const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
            wchar_t relative[]=L"probe0.png";relative[5]=(wchar_t)('0'+sample);
            view.Save(relative,&png,nullptr);
        }
        ULONG_PTR bits=0;
        for(int y=0;y<b.bmHeight&&bits!=3;y++){
            const auto row=(const DWORD*)((const BYTE*)b.bmBits+y*b.bmWidthBytes);
            for(int i=0;i<2;i++){
                if(bits&(ULONG_PTR(1)<<i))continue;
                for(int x=b.bmWidth*(8+i*44)/100;x<b.bmWidth*(40+i*48)/100;x++){
                    if(row[x]>>24){bits|=(ULONG_PTR(1)<<i);break;}
                }
            }
        }
        SetPropW(hwnd,L"Shiling.LabMask",(HANDLE)(bits+1));
    }
    return ok;
}
#define UpdateLayeredWindow LabPresent
