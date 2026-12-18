#include "ndkengine/renderer.hpp"
#include <algorithm>
#include <limits>
#if !defined(__aarch64__) || !defined(__ARM_NEON)
#error "NDKEngine requires AArch64 with ARMv8-A Advanced SIMD (NEON)."
#endif
#include <arm_neon.h>

namespace ndke {
namespace {
using I = std::int64_t;
void row(Pixel* dst,int count,Pixel color) noexcept {
    const auto v=vdupq_n_u32(color);
    while(count>=16) {
        vst1q_u32(dst,v); vst1q_u32(dst+4,v);
        vst1q_u32(dst+8,v); vst1q_u32(dst+12,v);
        dst+=16; count-=16;
    }
    while(count>=4) { vst1q_u32(dst,v); dst+=4; count-=4; }
    while(count-->0) *dst++=color;
}
int bound(I v,int max) noexcept { return static_cast<int>(std::clamp<I>(v,0,max)); }
// Original minimal diagnostic font (uppercase ASCII), not a production text engine.
// Five columns, seven rows; each row occupies the low five bits.
const std::uint8_t* glyph(char c) noexcept {
    static constexpr std::uint8_t letters[26][7]={
        {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
        {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
        {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
        {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
        {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
        {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
        {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
        {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
        {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
    static constexpr std::uint8_t digits[10][7]={{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}};
    static constexpr std::uint8_t space[7]={}, dot[7]={0,0,0,0,0,6,6}, dash[7]={0,0,0,31,0,0,0}, unknown[7]={14,17,1,2,4,0,4};
    if(c>='a'&&c<='z') c=static_cast<char>(c-'a'+'A');
    if(c>='A'&&c<='Z') return letters[c-'A'];
    if(c>='0'&&c<='9') return digits[c-'0'];
    if(c==' ') return space;
    if(c=='.') return dot;
    if(c=='-') return dash;
    return unknown;
}
}
bool Rect::contains(int px,int py) const noexcept {
    return w>0&&h>0&&px>=x&&py>=y&&I(px)<I(x)+w&&I(py)<I(y)+h;
}
bool Surface::valid() const noexcept {
    return pixels && width>0 && height>0 && stride>=width &&
        std::uint64_t(stride)*std::uint64_t(height)<=std::uint64_t(std::numeric_limits<std::ptrdiff_t>::max())/sizeof(Pixel);
}
Renderer::Renderer(Surface s) noexcept:surface_(s){}
void Renderer::clear(Pixel color) noexcept { fill({0,0,surface_.width,surface_.height},color); }
void Renderer::fill(Rect r,Pixel color) noexcept {
    if(!surface_.valid()||r.w<=0||r.h<=0) return;
    const int x0=bound(r.x,surface_.width),x1=bound(I(r.x)+r.w,surface_.width);
    const int y0=bound(r.y,surface_.height),y1=bound(I(r.y)+r.h,surface_.height);
    if(x1<=x0||y1<=y0) return;
    for(int y=y0;y<y1;++y) row(surface_.pixels+std::size_t(y)*surface_.stride+x0,x1-x0,color);
}
void Renderer::rounded(Rect r,int radius,Pixel color) noexcept {
    if(!surface_.valid()||r.w<=0||r.h<=0) return;
    radius=std::clamp(radius,0,std::min(r.w,r.h)/2);
    if(radius==0) { fill(r,color);return; }
    // Binary search for the first pixel center inside each corner circle.
    const int y0=bound(r.y,surface_.height),y1=bound(I(r.y)+r.h,surface_.height);
    const I rad=I(radius)*2, radSquared=rad*rad;
    for(int y=y0;y<y1;++y) {
        I local=I(y)-r.y;
        I edge=std::min(local,I(r.h)-1-local);
        int inset=0;
        if(edge<radius) {
            I dy=rad-2*edge-1;
            int lo=0,hi=radius;
            while(lo<hi) {
                int m=lo+(hi-lo)/2;
                I dx=rad-2*I(m)-1;
                if(dx*dx<=radSquared-dy*dy) hi=m;else lo=m+1;
            }
            inset=lo;
        }
        int l=bound(I(r.x)+inset,surface_.width);
        int rr=bound(I(r.x)+r.w-inset,surface_.width);
        if(rr>l) row(surface_.pixels+std::size_t(y)*surface_.stride+l,rr-l,color);
    }
}
void Renderer::text(int x,int y,std::string_view value,int scale,Pixel color) noexcept {
    if(!surface_.valid()||scale<1||scale>128) return;
    I cursor=x;
    for(char c:value) {
        if(cursor>=surface_.width) break;
        if(cursor+5*scale>0) {
            const auto* g=glyph(c);
            for(int gy=0;gy<7;++gy) for(int gx=0;gx<5;++gx) {
                I px=cursor+gx*scale,py=I(y)+gy*scale;
                if((g[gy]&(16>>gx))&&px>=std::numeric_limits<int>::min()&&px<=std::numeric_limits<int>::max()&&py>=std::numeric_limits<int>::min()&&py<=std::numeric_limits<int>::max())
                    fill({static_cast<int>(px),static_cast<int>(py),scale,scale},color);
            }
        }
        cursor+=6*scale;
    }
}
}
