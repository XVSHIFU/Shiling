#pragma once
#include "config.h"
#include <windowsx.h>

namespace sl {
// A temporary selection surface. Dragging changes a rectangle, never captures the desktop.
struct Picker {
    HWND win=nullptr,host=nullptr,owner=nullptr;
    RECT area{},result{};
    POINT from{},to{};
    bool dragging=false;
    float zoom=1;
    void cancel(){
        if(win)DestroyWindow(win);
        win=host=nullptr;dragging=false;
    }
    void finish(bool accept){
        if(!win)return;
        if(GetCapture()==win)ReleaseCapture();
        HWND prior=host;
        bool ok=accept&&width(result)>=90*zoom&&height(result)>=18*zoom&&IsWindow(prior);
        cancel();
        if(IsWindow(prior)&&GetForegroundWindow()==nullptr)SetForegroundWindow(prior);
        PostMessageW(owner,Calibrated,ok,0);
    }
    void move(LPARAM l){
        to={std::clamp((LONG)GET_X_LPARAM(l),0L,(LONG)width(area)),std::clamp((LONG)GET_Y_LPARAM(l),0L,(LONG)height(area))};
        result={area.left+std::min(from.x,to.x),area.top+std::min(from.y,to.y),
                area.left+std::max(from.x,to.x),area.top+std::max(from.y,to.y)};
        InvalidateRect(win,nullptr,FALSE);
    }
    void render(HDC dc){
        int w=width(area),h=height(area);
        HDC mem=CreateCompatibleDC(dc);
        auto img=CreateCompatibleBitmap(dc,w,h);
        auto orig=SelectObject(mem,img);
        RECT all{0,0,w,h};
        HBRUSH dim=CreateSolidBrush(RGB(12,27,43));
        FillRect(mem,&all,dim);DeleteObject(dim);
        if(dragging){
            RECT r=result;OffsetRect(&r,-area.left,-area.top);
            HBRUSH clear=CreateSolidBrush(RGB(1,2,3));FillRect(mem,&r,clear);DeleteObject(clear);
            HBRUSH line=CreateSolidBrush(RGB(60,246,198));
            for(int i=0;i<3;i++){FrameRect(mem,&r,line);InflateRect(&r,1,1);}
            DeleteObject(line);
        }
        HFONT f=CreateFontW(-(int)(16*zoom),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_TT_ONLY_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei UI");
        auto oldFont=SelectObject(mem,f);SetBkMode(mem,TRANSPARENT);SetTextColor(mem,RGB(255,255,255));
        int bw=std::min(w-12,(int)(460*zoom)),bh=(int)(42*zoom);
        int top=(int)(26*zoom); if(dragging&&to.y<bh+top+22)top=h-bh-22;
        RECT r{(w-bw)/2,top,(w+bw)/2,top+bh};
        HBRUSH ink=CreateSolidBrush(RGB(8,74,75));FillRect(mem,&r,ink);DeleteObject(ink);
        Str text=dragging?L"松开鼠标确认   ·   "+std::to_wstring(width(result))+L" × "+std::to_wstring(height(result))+L"     Esc 取消"
                        :L"拖动框选整个输入框，包含边线     ·     Esc 取消";
        DrawTextW(mem,text.c_str(),-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
        SelectObject(mem,oldFont);DeleteObject(f);
        BitBlt(dc,0,0,w,h,mem,0,0,SRCCOPY);
        SelectObject(mem,orig);DeleteObject(img);DeleteDC(mem);
    }
    static LRESULT CALLBACK proc(HWND hwnd,UINT m,WPARAM w,LPARAM l){
        auto self=(Picker*)GetWindowLongPtrW(hwnd,GWLP_USERDATA);
        if(m==WM_NCCREATE){
            self=(Picker*)((CREATESTRUCT*)l)->lpCreateParams;
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,(LONG_PTR)self);
        }
        if(!self)return DefWindowProcW(hwnd,m,w,l);
        switch(m){
            case WM_ERASEBKGND:return 1;
            case WM_PAINT:{PAINTSTRUCT ps;auto dc=BeginPaint(hwnd,&ps);self->render(dc);EndPaint(hwnd,&ps);return 0;}
            case WM_LBUTTONDOWN:
                self->dragging=true;self->from={GET_X_LPARAM(l),GET_Y_LPARAM(l)};
                SetCapture(hwnd);self->move(l);return 0;
            case WM_MOUSEMOVE: if(self->dragging)self->move(l);return 0;
            case WM_LBUTTONUP:if(self->dragging){self->move(l);self->finish(true);}return 0;
            case WM_KEYDOWN:if(w==VK_ESCAPE)self->finish(false);return 0;
            case WM_CLOSE:case WM_RBUTTONDOWN:self->finish(false);return 0;
            case WM_KILLFOCUS: PostMessageW(hwnd,WM_CLOSE,0,0);return 0;
        }
        return DefWindowProcW(hwnd,m,w,l);
    }
    bool start(HWND parent,HWND target){
        cancel();owner=parent;host=target;area=box(host);zoom=scale(host);result={};
        WNDCLASSW c{};c.hInstance=GetModuleHandleW(nullptr);c.lpfnWndProc=proc;
        c.hCursor=LoadCursor(nullptr,IDC_CROSS);c.lpszClassName=L"Shiling.Selection";RegisterClassW(&c);
        win=CreateWindowExW(WS_EX_TOPMOST|WS_EX_LAYERED|WS_EX_TOOLWINDOW,c.lpszClassName,L"时令 · 框选",
            WS_POPUP,area.left,area.top,width(area),height(area),nullptr,nullptr,c.hInstance,this);
        if(!win)return false;
        SetLayeredWindowAttributes(win,RGB(1,2,3),148,LWA_COLORKEY|LWA_ALPHA);
        ShowWindow(win,SW_SHOW);SetForegroundWindow(win);SetFocus(win);return true;
    }
};
}
