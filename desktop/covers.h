#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <array>
#include "../core/scene.h"

namespace sl {
inline RECT surfaceBounds(RECT frame,float dpi){
    int side=(int)std::ceil(scene::margin*dpi);
    return {frame.left-side,frame.top-(LONG)std::ceil(110*dpi),frame.right+side,
            frame.bottom+(LONG)std::ceil(scene::foot*dpi)};
}
// Coordinates in the local transparent bitmap including the space above the composer.
struct Covers {
    std::array<RECT,16> rects{};
    int n=0;
    bool operator==(const Covers& b) const {
        if(n!=b.n)return false;
        for(int i=0;i<n;i++)if(!EqualRect(&rects[i],&b.rects[i]))return false;
        return true;
    }
    bool add(const RECT& frame,float dpi,RECT screenBounds){
        if(IsRectEmpty(&screenBounds)||IsRectEmpty(&frame))return false;
        RECT canvas=surfaceBounds(frame,dpi);
        const int border=(int)std::ceil(1.5f*dpi);
        InflateRect(&screenBounds,border,border);
        RECT visible;
        if(!IntersectRect(&visible,&canvas,&screenBounds))return false;
        OffsetRect(&visible,-canvas.left,-canvas.top);
        for(int i=0;i<n;i++)if(EqualRect(&visible,&rects[i]))return true;
        if(n<(int)rects.size())rects[n++]=visible;
        else{rects[0]={0,0,canvas.right-canvas.left,canvas.bottom-canvas.top};n=1;}
        return true;
    }
    void clearPixels(void *raw,int w,int h) const {
        if(!raw||w<1||h<1)return;
        auto pixels=static_cast<unsigned*>(raw);
        for(int i=0;i<n;i++){
            auto r=rects[i];
            const int left=std::max(0,(int)r.left),right=std::min(w,(int)r.right);
            if(right<=left)continue;
            for(int y=std::max(0,(int)r.top);y<std::min(h,(int)r.bottom);y++)
                std::memset(pixels+size_t(w)*y+left,0,sizeof(unsigned)*(right-left));
        }
    }
    bool underPointer(POINT mouse,const RECT& frame,float dpi)const{
        auto canvas=surfaceBounds(frame,dpi);
        POINT pt{mouse.x-canvas.left,mouse.y-canvas.top};
        for(int i=0;i<n;i++)if(PtInRect(&rects[i],pt))return true;
        return false;
    }
};
}
