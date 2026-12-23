#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

// Subpixel rasterizer for the five tiny primitives emitted by scene.cpp.
// Draw directly into the top-down premultiplied BGRA buffer needed by Win32.
// All scratch storage is retained across frames and released on idle.
class Raster {
    struct Point {float x,y;};
    int w=0,h=0,clip=0;
    unsigned* pixels=nullptr;
    unsigned rgb=0;
    float alpha=0;
    std::vector<unsigned char> ink;
    std::vector<int> touched;
    std::vector<float> row;
    static float limit(float f){return std::min(1.f,std::max(0.f,f));}
    inline void blend(int index,unsigned opacity){
        if(!opacity)return;
        unsigned dst=pixels[index];
        // 16-bit lanes keep R/B and A/G independent in a single multiply.
        unsigned inv=255-opacity;
        unsigned rb=(rgb&0xff00ff)*opacity+(dst&0xff00ff)*inv+0x800080;
        unsigned ag=((rgb>>8)&0xff00ff)*opacity+((dst>>8)&0xff00ff)*inv+0x800080;
        rb+=((rb>>8)&0xff00ff);
        ag+=((ag>>8)&0xff00ff);
        pixels[index]=((rb>>8)&0xff00ff)|(ag&0xff00ff00);
    }
    inline void put(int index,float value){
        blend(index,(unsigned)(alpha*limit(value)+.5f));
    }
    void segment(Point a,Point b,float r,bool path){
        int x0=std::max(0,(int)(std::min(a.x,b.x)-r-1)),x1=std::min(w,(int)(std::max(a.x,b.x)+r+1));
        int y0=std::max(clip,(int)(std::min(a.y,b.y)-r-1)),y1=std::min(h,(int)(std::max(a.y,b.y)+r+1));
        float dx=b.x-a.x,dy=b.y-a.y,inv=1.f/std::max(.00001f,dx*dx+dy*dy);
        float maxOpacity=std::min(1.f,2*r);
        for(int y=y0;y<y1;y++){
            float py=(y+.5f)-a.y;
            for(int x=x0;x<x1;x++){
                float px=(x+.5f)-a.x;
                float at=limit((px*dx+py*dy)*inv);
                float ex=px-dx*at,ey=py-dy*at;
                float k=r+.5f-std::sqrt(ex*ex+ey*ey);
                if(k<=0)continue;
                auto value=(unsigned char)(std::min(k,maxOpacity)*alpha+.5f);
                int idx=y*w+x;
                if(!path){blend(idx,value);continue;}
                if(value>ink[idx]){
                    if(!ink[idx])touched.push_back(idx);
                    ink[idx]=value;
                }
            }
        }
    }
    void stroke(const Point* p,int count,float width){
        for(int i=1;i<count;i++)segment(p[i-1],p[i],.5f*width,count>2);
        if(count>2){
            // Join segments by taking the union, so fine lines don't get dark seams.
            for(int idx:touched){blend(idx,ink[idx]);ink[idx]=0;}
            touched.clear();
        }
    }
    void polygon(const Point* p,int count){
        float ymin=p[0].y,ymax=ymin,xmin=p[0].x,xmax=xmin;
        for(int k=1;k<count;k++){
            ymin=std::min(ymin,p[k].y);ymax=std::max(ymax,p[k].y);
            xmin=std::min(xmin,p[k].x);xmax=std::max(xmax,p[k].x);
        }
        int x0=std::max(0,(int)xmin),x1=std::min(w,(int)xmax+1);
        if(x0>=x1)return;
        int end=std::min(h,(int)ymax+1);
        float hits[810];
        constexpr int samples=6;
        for(int y=std::max(clip,(int)ymin);y<end;y++){
            std::fill(row.data()+x0,row.data()+x1,0.f);
            for(int sub=0;sub<samples;sub++){
                float sy=y+(sub+.5f)/samples;
                int n=0;auto a=p[count-1];
                for(int j=0;j<count;j++){
                    auto b=p[j];
                    if((a.y>sy)!=(b.y>sy))hits[n++]=a.x+(sy-a.y)*(b.x-a.x)/(b.y-a.y);
                    a=b;
                }
                std::sort(hits,hits+n);
                for(int j=1;j<n;j+=2){
                    float l=std::max(0.f,hits[j-1]),r=std::min(float(w),hits[j]);
                    if(l>=r)continue;
                    int x=(int)l,last=(int)r;
                    if(x==last){row[x]+=r-l;continue;}
                    row[x]+=x+1-l;++x;
                    for(;x<last;x++)row[x]+=1;
                    if(last<w)row[last]+=r-last;
                }
            }
            for(int x=x0;x<x1;x++)if(row[x]>0)put(y*w+x,row[x]*(1.f/samples));
        }
    }
    void oval(int op,Point p,float rx,float ry,float weight){
        if(rx<=0||ry<=0)return;
        const float r=.5f*weight,ix=1.f/rx,iy=1.f/ry;
        int x0=std::max(0,(int)(p.x-rx-r-1)),x1=std::min(w,(int)(p.x+rx+r+1));
        int y0=std::max(clip,(int)(p.y-ry-r-1)),y1=std::min(h,(int)(p.y+ry+r+1));
        for(int y=y0;y<y1;y++){
            float dy=(y+.5f-p.y)*iy;
            for(int x=x0;x<x1;x++){
                float dx=(x+.5f-p.x)*ix;
                float n=std::sqrt(dx*dx+dy*dy);
                if(op==4){
                    if(n>=1)continue;
                    float a=n<.29f?1-.54f*n/.29f:n<.64f?.46f-(n-.29f):.11f*(1-n)/.36f;
                    put(y*w+x,a);
                }else{
                    float dist=(n-1)*rx;
                    if(rx!=ry)dist=n<.001f?-std::min(rx,ry):(n-1)*n/std::sqrt(dx*dx*ix*ix+dy*dy*iy*iy);
                    float c=op==2?std::min(.5f-dist,2*std::min(rx,ry)) : std::min(.5f+r-std::abs(dist),weight);
                    if(c>0)put(y*w+x,c);
                }
            }
        }
    }
public:
    void reset(){Raster empty;*this=std::move(empty);}
    void paint(void* destination,int width,int height,int cut,float scale,int air,const float* data,int size,int side=0){
        w=width;h=height;clip=std::max(cut,0);
        pixels=(unsigned*)destination;
        auto bytes=size_t(w)*h;
        std::memset(pixels,0,bytes*4);
        ink.resize(bytes);row.resize(w);
        Point points[810];
        for(auto end=data+size;end-data>=5;){
            int op=(int)data[0],n=(int)data[1];rgb=(unsigned)data[2]|0xff000000;
            alpha=255*data[3];float weight=data[4]*scale;
            data+=5;
            if(n<2||n>810||end-data<2*n)break;
            if(op>=2)oval(op,{data[0]*scale+side,data[1]*scale+air},data[2]*scale,data[3]*scale,weight);
            else{
                for(int i=0;i<n;i++)points[i]={data[2*i]*scale+side,data[2*i+1]*scale+air};
                if(!op)stroke(points,n,weight);else polygon(points,n);
            }
            data+=n*2;
        }
    }
};
