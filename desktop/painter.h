#pragma once
#include <windows.h>
#include "raster.h"

class Painter {
    Raster raster;
    int width=0,height=0;
    HBITMAP bitmap=nullptr, old=nullptr;
    void* data=nullptr;
    HDC dc=nullptr;
    bool init(int w,int h);
public:
    Painter()=default;
    Painter(const Painter&)=delete;
    ~Painter(){release();}
    void release();
    void* draw(int w,int h,float dpi,int air,int theme,float radius,float t,float density,
               float power,float mx,float my,int flags,unsigned rgb,int cut=0);
    bool present(HWND hwnd,int x,int y,unsigned char opacity);
};
