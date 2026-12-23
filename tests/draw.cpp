#include "../desktop/painter.h"
#include "../desktop/covers.h"
#include <vector>
#include "../core/scene.h"
#include <cstdio>
#include <chrono>
static bool popupTest(Painter& painter,float dpi){
    using sl::Covers;
    int w=(int)std::lround(736*dpi),h=(int)std::lround(98*dpi),air=(int)std::ceil(110*dpi);
    RECT frame{-1612,-64,-1612+w,-64+h};
    RECT menu{frame.left+(LONG)std::lround(401*dpi),frame.top-(LONG)std::lround(42*dpi),
              frame.left+(LONG)std::lround(655*dpi),frame.top+(LONG)std::lround(55*dpi)};
    w+=2*(int)std::ceil(scene::margin*dpi);
    h+=(int)std::ceil(scene::foot*dpi);
    auto pixels=(unsigned*)painter.draw(w,h+air,dpi,air,21,20,8.f,1,1,-200,-200,7,0xffffffff);
    if(!pixels)return false;
    std::vector<unsigned> original(pixels,pixels+w*(h+air));
    Covers cover,none;
    if(cover.add(frame,dpi,{0,0,320,230})||!(cover==none))return false;
    if(!cover.add(frame,dpi,menu)||cover==none||!cover.add(frame,dpi,menu)||cover.n!=1)return false;
    if(!cover.underPointer({menu.left,menu.bottom-6},frame,dpi)||
       cover.underPointer({frame.left+3,frame.bottom-3},frame,dpi))return false;
    cover.clearPixels(pixels,w,h+air);
    int removed=0,rest=0;
    for(int y=0;y<h+air;y++)for(int x=0;x<w;x++){
        int k=y*w+x;
        if(PtInRect(&cover.rects[0],{x,y})){
            if(pixels[k])return false;
            if(original[k])removed++;
        }else{
            if(pixels[k]!=original[k])return false;
            if(original[k])rest++;
        }
    }
    if(!removed||!rest)return false;
    // Two partially clipped, overlapping masks must never touch guard bytes.
    if(!cover.add(frame,dpi,{frame.left-50,frame.top-air-100,menu.right-8,frame.top+20}))return false;
    if(!cover.add(frame,dpi,{menu.left,menu.top,frame.right+50,frame.bottom+50}))return false;
    std::vector<unsigned> sentinel(w*(h+air)+2,0xffffffff);
    cover.clearPixels(sentinel.data()+1,w,h+air);
    if(sentinel.front()!=0xffffffff||sentinel.back()!=0xffffffff||sentinel[1]||sentinel[sentinel.size()-2])return false;
    pixels=(unsigned*)painter.draw(w,h+air,dpi,air,21,20,8.f,1,1,-200,-200,7,0xffffffff);
    none.clearPixels(pixels,w,h+air);
    printf("popup %.2fx: cleared %d, retained %d\n",dpi,removed,rest);
    return pixels&&std::equal(original.begin(),original.end(),pixels);
}
static bool textSpace(Painter& painter,float dpi){
    for(auto dims:{POINT{256,48},POINT{510,54},POINT{711,90},POINT{1196,190}}){
        int side=(int)std::ceil(scene::margin*dpi),air=(int)std::ceil(110*dpi);
        int h=(int)std::lround(dims.y*dpi),w=(int)std::lround(dims.x*dpi),stride=w+side*2;
        int inset=(int)std::ceil(14*dpi),top=(int)std::ceil(13*dpi);
        for(int i=0;i<42;i++){
            int flags=scene::Edges|scene::Touch|scene::Outside|(i==41?scene::Pasture:0);
            sh_life(10.93f,25.f,1.32f,2,2,i%2);
            auto pixels=(unsigned*)painter.draw(stride,air+h+(int)std::ceil(scene::foot*dpi),dpi,air,
                i%41,20,10.93f,1.5f,1,130,-15,flags,0xffffffff);
            if(!pixels)return false;
            for(int y=top;y<h-top;y++)for(int x=inset;x<w-inset;x++){
                if(pixels[(air+y)*stride+side+x]>>24){
                    printf("text overlap %.2fx, theme %d, at %.2f,%.2f of %ld,%ld\n",dpi,i,x/dpi,y/dpi,dims.x,dims.y);
                    return false;
                }
            }
        }
    }
    return true;
}
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    Painter painter;
    for(float dpi:{1.f,1.25f,1.5f,2.f})if(!popupTest(painter,dpi)){puts("popup failed");return 3;}
    for(float dpi:{1.f,1.25f,1.5f,2.f})if(!textSpace(painter,dpi))return 9;
    sh_reset();
    for(int theme=0;theme<41;theme++){
        constexpr int w=1104,h=312;
        auto pixels=(unsigned*)painter.draw(w,h,1.5f,165,theme,20,10.4f,1,1,260,0,3,0xffffffff);
        if(!pixels){printf("Failed to draw %d\n",theme);return 4;}
        int nonzero=0;
        for(int i=0;i<w*h;i++)if(pixels[i]>>24)nonzero++;
        if(pixels[w*230+w/2]!=0||nonzero<12||nonzero>w*h*.48){printf("Alpha check failed %d: %d\n",theme,nonzero);return 5;}
    }
    for(int theme:{19,20,21,24,25,26,28,37}){
        auto start=std::chrono::steady_clock::now();
        for(int f=0;f<90;f++)if(!painter.draw(1104,312,1.5f,165,theme,20,f/30.f,1,1,180,-4,3,0xffffffff))return 8;
        printf("theme %02d: %.2f ms/frame\n",theme,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/90);
    }
    painter.release();
    CoUninitialize();
    return 0;
}
