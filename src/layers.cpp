#include "ndkengine/layers.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#if defined(__aarch64__) && defined(__ARM_NEON)
#include <arm_neon.h>
#endif
namespace ndke {
namespace {
bool good_image(ImageView im) noexcept {return im.pixels&&im.width>0&&im.height>0&&im.stride>=im.width&&std::uint64_t(im.stride)*im.height<=std::uint64_t(PTRDIFF_MAX)/sizeof(Pixel);}
unsigned ch(Pixel p,int i){return (p>>(8*i))&255u;}
Pixel mix4(Pixel a,Pixel b,Pixel c,Pixel d,double u,double v){Pixel q[]={a,b,c,d};double weights[]={(1-u)*(1-v),u*(1-v),(1-u)*v,u*v};double alpha=0,channels[3]={};for(int i=0;i<4;++i){double k=weights[i]*ch(q[i],3);alpha+=k;for(int j=0;j<3;++j)channels[j]+=k*ch(q[i],j);}if(alpha<=0)return 0;return rgba(unsigned(std::lround(channels[0]/alpha)),unsigned(std::lround(channels[1]/alpha)),unsigned(std::lround(channels[2]/alpha)),unsigned(std::lround(alpha)));}
}
bool LayerBuffer::resize(int w,int h) noexcept {if(w<=0||h<=0||std::uint64_t(w)*h>budget_/sizeof(Pixel))return false;if(w==w_&&h==h_)return true;try{std::vector<Pixel> next(std::size_t(w)*h);if(next.capacity()>budget_/sizeof(Pixel))return false;pixels_.swap(next);w_=w;h_=h;cached_=false;return true;}catch(...){return false;}}
void LayerBuffer::release()noexcept{std::vector<Pixel>().swap(pixels_);w_=h_=0;cached_=false;}
bool hit_rounded(Rect r,int radius,FPoint p) noexcept {if(r.w<=0||r.h<=0||!std::isfinite(p.x)||!std::isfinite(p.y)||p.x<r.x||p.y<r.y||p.x>=double(r.x)+r.w||p.y>=double(r.y)+r.h)return false;double k=std::clamp(radius,0,std::min(r.w,r.h)/2);double x=p.x-std::clamp(p.x,r.x+k,double(r.x)+r.w-k),y=p.y-std::clamp(p.y,r.y+k,double(r.y)+r.h-k);return x*x+y*y<=k*k;}
bool hit_ellipse(Rect r,FPoint p) noexcept {if(r.w<=0||r.h<=0||!std::isfinite(p.x)||!std::isfinite(p.y))return false;double x=2*(p.x-r.x)/r.w-1,y=2*(p.y-r.y)/r.h-1;return x*x+y*y<=1;}
bool hit_polygon(const FPoint* points,std::size_t n,FPoint p) noexcept {if(!points||n<3||n>4096||!std::isfinite(p.x)||!std::isfinite(p.y))return false;bool inside=false;for(std::size_t i=0,j=n-1;i<n;j=i++){auto a=points[i],b=points[j];if(!std::isfinite(a.x)||!std::isfinite(a.y)||!std::isfinite(b.x)||!std::isfinite(b.y))return false;if((a.y>p.y)!=(b.y>p.y)&&p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x)inside=!inside;}return inside;}
void composite_layer(Surface s,Rect clip,ImageView im,int x,int y,unsigned opacity,int radius) noexcept {
 if(!s.valid()||!good_image(im)||!opacity)return;
 Rect r{x,y,im.width,im.height};auto q=intersect_rect(intersect_rect(r,clip),{0,0,s.width,s.height});
 int k=std::clamp(radius,0,std::min(r.w,r.h)/2);
 for(int j=q.y;j<q.y+q.h;++j){auto* dst=s.pixels+std::size_t(j)*s.stride+q.x;auto* src=im.pixels+std::size_t(std::int64_t(j)-y)*im.stride+std::size_t(std::int64_t(q.x)-x);int i=0;
  if(k==0&&opacity>=255){
#if defined(__aarch64__) && defined(__ARM_NEON)
   for(;i+4<=q.w;i+=4){auto v=vld1q_u32(src+i);auto al=vshrq_n_u32(v,24);if(vminvq_u32(al)==255){vst1q_u32(dst+i,v);continue;}if(vmaxvq_u32(al)==0)continue;
    auto d=vld1q_u32(dst+i);
    if(vminvq_u32(vshrq_n_u32(d,24))==255){
      auto inv=vsubq_u32(vdupq_n_u32(255),al);auto out=vdupq_n_u32(0xff000000u);
      for(int shift=0;shift<24;shift+=8){auto sh=vdupq_n_s32(-shift);auto mask=vdupq_n_u32(255);auto a=vandq_u32(vshlq_u32(v,sh),mask);auto b=vandq_u32(vshlq_u32(d,sh),mask);auto x=vaddq_u32(vaddq_u32(vmulq_u32(a,al),vmulq_u32(b,inv)),vdupq_n_u32(128));auto q=vshrq_n_u32(vaddq_u32(x,vshrq_n_u32(x,8)),8);out=vorrq_u32(out,vshlq_u32(q,vdupq_n_s32(shift)));}vst1q_u32(dst+i,out);continue;
    }for(int n=0;n<4;++n)dst[i+n]=source_over(dst[i+n],src[i+n]);}
#endif
   for(;i<q.w;++i)dst[i]=source_over(dst[i],src[i]);continue;
  }
  for(;i<q.w;++i){unsigned cov=16;double px=double(q.x)+i+.5,py=j+.5;bool corner=k>0&&(px<x+k||px>=double(x)+r.w-k)&&(py<y+k||py>=double(y)+r.h-k);if(corner){cov=0;for(int a=0;a<4;++a)for(int b=0;b<4;++b)cov+=hit_rounded(r,k,{double(q.x)+i+(a+.5)/4,j+(b+.5)/4});}if(cov)dst[i]=source_over(dst[i],src[i],(std::min(opacity,255u)*cov+8)/16);}
 }
}
void composite_layers(Surface s,Rect clip,const Layer* layers,std::size_t n) noexcept {if(!layers)return;for(std::size_t i=0;i<n;++i){auto& l=layers[i];composite_layer(s,clip,l.image,l.x,l.y,l.opacity,l.radius);}}
void transform_image(Surface s,Rect clip,ImageView im,const Transform2D& m,ImageFilter f,unsigned opacity) noexcept {if(!s.valid()||!good_image(im)||!opacity)return;double det=m.a*m.d-m.b*m.c;if(!std::isfinite(det)||std::abs(det)<1e-15||!std::isfinite(m.tx)||!std::isfinite(m.ty))return;auto q=intersect_rect(clip,{0,0,s.width,s.height});auto at=[&](int x,int y){return im.pixels[std::size_t(y)*im.stride+x];};for(int y=q.y;y<q.y+q.h;++y)for(int x=q.x;x<q.x+q.w;++x){double dx=x+.5-m.tx,dy=y+.5-m.ty,u=(m.d*dx-m.c*dy)/det,v=(-m.b*dx+m.a*dy)/det;if(!std::isfinite(u)||!std::isfinite(v)||u<0||v<0||u>=im.width||v>=im.height)continue;Pixel p;if(f==ImageFilter::Nearest)p=at(int(u),int(v));else{u=std::clamp(u-.5,0.,double(im.width-1));v=std::clamp(v-.5,0.,double(im.height-1));int i=int(u),j=int(v),k=std::min(i+1,im.width-1),l=std::min(j+1,im.height-1);p=mix4(at(i,j),at(k,j),at(i,l),at(k,l),u-i,v-j);}auto& dst=s.pixels[std::size_t(y)*s.stride+x];dst=source_over(dst,p,opacity);}}
void fill_batch(Surface s,Rect clip,const FillCommand* items,std::size_t n) noexcept {if(!s.valid()||!items)return;Renderer r(s);for(std::size_t i=0;i<n;++i)r.fill(intersect_rect(clip,items[i].bounds),items[i].color);}
}
