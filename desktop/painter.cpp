#include "painter.h"
#include "../core/scene.h"
#include <algorithm>

void Painter::release(){
    raster.reset();
    if (dc&&old) SelectObject(dc,old);
    if(bitmap)DeleteObject(bitmap);
    if(dc)DeleteDC(dc);
    old=bitmap=nullptr;dc=nullptr;data=nullptr;
    width=height=0;
}
bool Painter::init(int w,int h){
    if(width==w&&height==h&&dc&&data)return true;
    release();
    if(w<1||h<1||w>13000||h>9000||((long long)w*h)>22000000)return false;
    width=w;height=h;
    BITMAPINFO bi{}; bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
    dc=CreateCompatibleDC(nullptr);
    bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&data,nullptr,0);
    if(!dc||!bitmap||!data)return false;
    old=(HBITMAP)SelectObject(dc,bitmap);
    return old&&old!=HGDI_ERROR&&data;
}
void* Painter::draw(int w,int h,float dpi,int air,int theme,float r,float time,float density,
    float power,float mx,float my,int flags,unsigned rgb,int cut){
    if(!init(w,h)||dpi<=0){release();return nullptr;}
    int side=(flags&scene::Outside)?(int)std::ceil(scene::margin*dpi):0;
    int foot=(flags&scene::Outside)?(int)std::ceil(scene::foot*dpi):0;
    int length=sh_scene(theme,(w-2*side)/dpi,(h-air-foot)/dpi,r,time,density,power,mx,my,flags,rgb);
    raster.paint(data,w,h,cut,dpi,air,sh_data(),length,side);
    // A halo or a corner crystal can extend beyond its defining path. Keep the
    // writing area fully transparent for every theme, including imported ones.
    const int inset=(int)(12*dpi);
    if(w>2*(inset+side))for(int y=air+inset;y<h-foot-inset;y++)
        std::memset((unsigned*)data+y*w+side+inset,0,(w-2*(side+inset))*sizeof(unsigned));
    return data;
}
bool Painter::present(HWND hwnd,int x,int y,BYTE opacity){
    POINT pos{x,y},zero{};
    SIZE size{width,height};
    BLENDFUNCTION blend{AC_SRC_OVER,0,opacity,AC_SRC_ALPHA};
    return dc && UpdateLayeredWindow(hwnd,nullptr,&pos,&size,dc,&zero,0,&blend,ULW_ALPHA);
}

#ifdef PAINT_LIBRARY
extern "C" __declspec(dllexport) void* PaintFrame(int w,int h,float dpi,int air,int theme,float r,float time,
      float density,float power,float mx,float my,int flags,unsigned rgb){
    static Painter painter;
    return painter.draw(w,h,dpi,air,theme,r,time,density,power,mx,my,flags,rgb);
}
extern "C" __declspec(dllexport) void Touch(float x,float t,float strength){sh_touch(x,t,strength);}
extern "C" __declspec(dllexport) void ResetScene(){sh_reset();}
extern "C" __declspec(dllexport) void HabitatFrame(float clock,float age,float fed,int seed,int prop,int reverse){
    sh_life(clock,age,fed,seed,prop,reverse);
}
#endif
