#include "ndkengine/graphics.hpp"
#include "ndkengine/models/GDIStrokeModel.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace ndke {
namespace { using I=std::int64_t; int clamp(I n,int hi){return int(std::clamp<I>(n,0,hi));} constexpr double pi=3.14159265358979323846;
// Bounds of the 4x4 sample grid, conservatively expanded to include
// every sample. Only pixels crossing a radial edge need supersampling.
struct RadialBounds {double near2,far2;};
RadialBounds radial_bounds(int x,int y,double cx,double cy) noexcept {
 double l=x+.125-cx,r=x+.875-cx,t=y+.125-cy,b=y+.875-cy;
 double nx=l>0?l:r<0?-r:0,ny=t>0?t:b<0?-b:0;
 double fx=std::max(std::abs(l),std::abs(r)),fy=std::max(std::abs(t),std::abs(b));
 return {nx*nx+ny*ny,fx*fx+fy*fy};
}
}
void Graphics::pixel(int x,int y,Pixel ink,unsigned coverage) noexcept {
    if(s_.valid()&&x>=0&&y>=0&&x<s_.width&&y<s_.height&&coverage){auto& d=s_.pixels[std::size_t(y)*s_.stride+x];d=blend(d,ink,coverage);}
}
void Graphics::mask(int x,int y,int w,int h,const std::uint8_t* data,int stride,Pixel ink) noexcept {
    if(!s_.valid()||!data||w<=0||h<=0||stride<w||std::uint64_t(stride)*h>std::uint64_t(std::numeric_limits<std::ptrdiff_t>::max()))return;
    const int x0=clamp(x,s_.width),x1=clamp(I(x)+w,s_.width),y0=clamp(y,s_.height),y1=clamp(I(y)+h,s_.height);
    if(x0>=x1||y0>=y1)return;
    for(int yy=y0;yy<y1;++yy)compose_coverage(s_.pixels+std::size_t(yy)*s_.stride+x0,data+std::size_t(I(yy)-y)*stride+std::size_t(I(x0)-x),std::size_t(x1-x0),ink);
}
void Graphics::round(Rect q,int radius,Pixel ink) noexcept {
    if(!s_.valid()||q.w<=0||q.h<=0)return;
    radius=std::clamp(radius,0,std::min(q.w,q.h)/2);if(!radius){r_.fill(q,ink);return;}
    const int x0=clamp(q.x,s_.width),x1=clamp(I(q.x)+q.w,s_.width),y0=clamp(q.y,s_.height),y1=clamp(I(q.y)+q.h,s_.height);
    if(x0>=x1||y0>=y1)return;
    // Interior spans use the original fast NEON fill. Only corner bands sample 4x4.
    for(int y=y0;y<y1;++y){
        I ly=I(y)-q.y; I ey=std::min(ly,I(q.h)-1-ly);
        if(ey>=radius){r_.fill({x0,y,x1-x0,1},ink);continue;}
        const int l=clamp(I(q.x)+radius,s_.width),rr=clamp(I(q.x)+q.w-radius,s_.width);
        if(rr>l)r_.fill({l,y,rr-l,1},ink);
        auto corner=[&](int a,int b){for(int x=a;x<b;++x){I lx=I(x)-q.x,ex=std::min(lx,I(q.w)-1-lx);unsigned count=0;
            for(int sy=0;sy<4;++sy)for(int sx=0;sx<4;++sx){double dx=double(radius-ex)-(sx+0.5)/4.,dy=double(radius-ey)-(sy+0.5)/4.;count+=dx*dx+dy*dy<=double(radius)*radius;}
            pixel(x,y,ink,count);
        }};
        corner(x0,std::min(l,x1));corner(std::max(rr,x0),x1);
    }
}
void Graphics::frame(Rect q,int radius,int thickness,Pixel paper,Pixel edge) noexcept {
    if(q.w<=0||q.h<=0)return;
    thickness=std::clamp(thickness,0,std::min(q.w,q.h)/2);
    if(!thickness){round(q,radius,paper);return;}
    round(q,radius,edge);
    if(I(q.x)+thickness>INT32_MAX||I(q.y)+thickness>INT32_MAX)return;
    round({q.x+thickness,q.y+thickness,q.w-2*thickness,q.h-2*thickness},std::max(0,radius-thickness),paper);
}
void Graphics::line(FPoint a,FPoint b,double width,Pixel ink) noexcept {
    if(!s_.valid())return;
    gdi_engine::stroke_model::capsule({a.x,a.y},{b.x,b.y},width/2,0,0,s_.width,s_.height,[&](int x,int y,unsigned alpha){pixel(x,y,ink,(alpha*16+127)/255);});
}
void Graphics::circle(double x,double y,double radius,Pixel ink) noexcept {
    if(!s_.valid()||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(radius)||radius<=0)return;
    int l=int(std::clamp(std::floor(x-radius),0.,double(s_.width))),r=int(std::clamp(std::ceil(x+radius),0.,double(s_.width)));
    int t=int(std::clamp(std::floor(y-radius),0.,double(s_.height))),b=int(std::clamp(std::ceil(y+radius),0.,double(s_.height)));
    const double r2=radius*radius;
    for(int yy=t;yy<b;++yy)for(int xx=l;xx<r;++xx){
        auto bounds=radial_bounds(xx,yy,x,y);
        if(bounds.near2>r2)continue;
        if(bounds.far2<=r2){s_.pixels[std::size_t(yy)*s_.stride+xx]=ink;continue;}
        unsigned w=0;for(int sy=0;sy<4;++sy)for(int sx=0;sx<4;++sx){double dx=xx+(sx+.5)/4-x,dy=yy+(sy+.5)/4-y;w+=dx*dx+dy*dy<=r2;}pixel(xx,yy,ink,w);
    }
}
void Graphics::arc(double x,double y,double radius,double start,double sweep,double width,Pixel ink) noexcept {
    if(!s_.valid()||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(radius)||!std::isfinite(start)||!std::isfinite(sweep)||!std::isfinite(width)||radius<=0||width<=0||sweep==0)return;
    // Ring sector: coverage evaluated once per pixel, no overlapping translucent strokes.
    sweep=std::clamp(sweep,-360.,360.); if(sweep<0){start+=sweep;sweep=-sweep;}start=std::fmod(start,360.);if(start<0)start+=360.;
    double outer=radius+width/2,inner=std::max(0.,radius-width/2);
    int l=int(std::clamp(std::floor(x-outer),0.,double(s_.width))),r=int(std::clamp(std::ceil(x+outer),0.,double(s_.width)));
    int t=int(std::clamp(std::floor(y-outer),0.,double(s_.height))),b=int(std::clamp(std::ceil(y+outer),0.,double(s_.height)));
    const double i2=inner*inner,o2=outer*outer;
    for(int yy=t;yy<b;++yy)for(int xx=l;xx<r;++xx){
        auto bounds=radial_bounds(xx,yy,x,y);
        if(bounds.near2>o2||bounds.far2<i2)continue;
        if(sweep>=360&&bounds.near2>=i2&&bounds.far2<=o2){s_.pixels[std::size_t(yy)*s_.stride+xx]=ink;continue;}
        unsigned w=0;for(int sy=0;sy<4;++sy)for(int sx=0;sx<4;++sx){double dx=xx+(sx+.5)/4-x,dy=yy+(sy+.5)/4-y,d2=dx*dx+dy*dy;if(d2<i2||d2>o2)continue;if(sweep>=360){++w;continue;}double a=std::atan2(dy,dx)*180/pi-start;if(a<0)a+=360;if(a<0)a+=360;w+=a<=sweep;}pixel(xx,yy,ink,w);
    }
}
}
