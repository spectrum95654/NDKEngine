#include "ndkengine/vector_graphics.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <cstring>
namespace ndke {
namespace {
constexpr double pi=3.14159265358979323846;
using I=std::int64_t;
unsigned channel(Pixel p,unsigned c){return (p>>(8*c))&255u;}
unsigned rounded(double v){return unsigned(std::clamp(std::floor(v+.5),0.,255.));}
bool finite(FPoint p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::abs(p.x)<=1e9&&std::abs(p.y)<=1e9;}
Pixel lerp(Pixel a,Pixel b,double t){ // premultiplied interpolation, then straight output
 double aa=channel(a,3)*(1-t),ab=channel(b,3)*t,alpha=aa+ab; if(alpha<=0)return 0;
 return rgba(rounded((channel(a,0)*aa+channel(b,0)*ab)/alpha),rounded((channel(a,1)*aa+channel(b,1)*ab)/alpha),rounded((channel(a,2)*aa+channel(b,2)*ab)/alpha),rounded(alpha));
}
bool stops_ok(const GradientStop* s,std::size_t n){if(!s||!n||n>256)return false;double prev=0;for(std::size_t i=0;i<n;++i){if(!std::isfinite(s[i].offset)||s[i].offset<prev||s[i].offset>1)return false;prev=s[i].offset;}return true;}
Pixel sample(const GradientStop* s,std::size_t n,double t){if(t<s[0].offset)return s[0].color;auto p=std::upper_bound(s,s+n,t,[](double x,const GradientStop& k){return x<k.offset;});if(p==s+n)return s[n-1].color;return lerp((p-1)->color,p->color,(t-(p-1)->offset)/(p->offset-(p-1)->offset));}
template<class F>void gradient(Surface s,Rect r,const GradientStop* stops,std::size_t n,F f){if(!s.valid()||!stops_ok(stops,n))return;auto q=intersect_rect(r,{0,0,s.width,s.height});for(int y=q.y;y<q.y+q.h;++y)for(int x=q.x;x<q.x+q.w;++x){auto& d=s.pixels[std::size_t(y)*s.stride+x];d=source_over(d,sample(stops,n,std::clamp(f(x+.5,y+.5),0.,1.)));}}
FPoint mid(FPoint a,FPoint b){return {(a.x+b.x)*.5,(a.y+b.y)*.5};}
double distance(FPoint a,FPoint b){return std::hypot(a.x-b.x,a.y-b.y);}
// Control-point distance to the finite chord (also catches collinear overshoot).
double deviation(FPoint p,FPoint a,FPoint b){double dx=b.x-a.x,dy=b.y-a.y,l=dx*dx+dy*dy;if(l==0)return distance(p,a);double t=std::clamp(((p.x-a.x)*dx+(p.y-a.y)*dy)/l,0.,1.);return distance(p,{a.x+t*dx,a.y+t*dy});}
struct Points{FPoint* out;std::size_t cap,n=0;double tol;bool add(FPoint p){if(n==cap)return false;out[n++]=p;return true;}
 bool quad(FPoint a,FPoint b,FPoint c,int depth){if(deviation(b,a,c)<=tol)return add(c);if(depth==20)return false;auto ab=mid(a,b),bc=mid(b,c),m=mid(ab,bc);return quad(a,ab,m,depth+1)&&quad(m,bc,c,depth+1);}
 bool cubic(FPoint a,FPoint b,FPoint c,FPoint d,int depth){if(std::max(deviation(b,a,d),deviation(c,a,d))<=tol)return add(d);if(depth==20)return false;auto ab=mid(a,b),bc=mid(b,c),cd=mid(c,d),abc=mid(ab,bc),bcd=mid(bc,cd),m=mid(abc,bcd);return cubic(a,ab,abc,m,depth+1)&&cubic(m,bcd,cd,d,depth+1);}};
}
Pixel source_over(Pixel dst,Pixel src,unsigned opacity) noexcept {unsigned a=(channel(src,3)*std::min(opacity,255u)+127)/255;if(!a)return dst;if(a==255)return src|0xff000000u;unsigned b=channel(dst,3),den=a*255+b*(255-a);Pixel p=((den+127)/255)<<24;for(unsigned c=0;c<3;++c)p|=((channel(src,c)*a*255+channel(dst,c)*b*(255-a)+den/2)/den)<<(c*8);return p;}
Rect intersect_rect(Rect a,Rect b) noexcept {if(a.w<=0||a.h<=0||b.w<=0||b.h<=0)return {};I l=std::max(a.x,b.x),t=std::max(a.y,b.y),r=std::min<I>(I(a.x)+a.w,I(b.x)+b.w),d=std::min<I>(I(a.y)+a.h,I(b.y)+b.h);if(r<=l||d<=t||r>INT32_MAX||d>INT32_MAX)return {};return {int(l),int(t),int(r-l),int(d-t)};}
Surface clipped_surface(Surface s,Rect r,Rect& actual) noexcept {actual={};if(!s.valid())return {};actual=intersect_rect(r,{0,0,s.width,s.height});if(!actual.w)return {};return {s.pixels+std::size_t(actual.y)*s.stride+actual.x,actual.w,actual.h,s.stride};}
void linear_gradient(Surface s,Rect r,FPoint a,FPoint b,const GradientStop* k,std::size_t n) noexcept {
 if(!finite(a)||!finite(b)||!s.valid()||!stops_ok(k,n))return;double dx=b.x-a.x,dy=b.y-a.y,len=dx*dx+dy*dy;if(len==0)return;
 auto q=intersect_rect(r,{0,0,s.width,s.height});if(q.w<=0||q.h<=0)return;
 bool opaque=true;for(std::size_t i=0;i<n;++i)if(channel(k[i].color,3)!=255)opaque=false;
 if(opaque&&dy==0){auto* first=s.pixels+std::size_t(q.y)*s.stride+q.x;for(int x=0;x<q.w;++x)first[x]=sample(k,n,std::clamp(((q.x+x+.5-a.x)*dx)/len,0.,1.));for(int y=1;y<q.h;++y)std::memcpy(first+std::size_t(y)*s.stride,first,std::size_t(q.w)*sizeof(Pixel));return;}
 if(opaque&&dx==0){Renderer renderer(s);for(int y=q.y;y<q.y+q.h;++y)renderer.fill({q.x,y,q.w,1},sample(k,n,std::clamp(((y+.5-a.y)*dy)/len,0.,1.)));return;}
 gradient(s,r,k,n,[&](double x,double y){return ((x-a.x)*dx+(y-a.y)*dy)/len;});
}
void radial_gradient(Surface s,Rect r,FPoint c,double rad,const GradientStop* k,std::size_t n) noexcept {if(!finite(c)||!std::isfinite(rad)||rad<=0)return;gradient(s,r,k,n,[&](double x,double y){return std::hypot(x-c.x,y-c.y)/rad;});}
void angular_gradient(Surface s,Rect r,FPoint c,double start,const GradientStop* k,std::size_t n) noexcept {if(!finite(c)||!std::isfinite(start))return;start=std::fmod(start,360.);gradient(s,r,k,n,[&](double x,double y){double a=std::fmod(std::atan2(y-c.y,x-c.x)*180/pi-start+720,360.);return a/360;});}
void draw_image(Surface s,Rect r,ImageView im,ImageFilter filter,unsigned opacity) noexcept {if(!s.valid()||!im.pixels||im.width<=0||im.height<=0||im.stride<im.width||!r.w||!r.h||std::uint64_t(im.stride)*im.height>std::uint64_t(std::numeric_limits<std::ptrdiff_t>::max())/sizeof(Pixel))return;auto q=intersect_rect(r,{0,0,s.width,s.height});auto at=[&](int x,int y){return im.pixels[std::size_t(y)*im.stride+x];};for(int y=q.y;y<q.y+q.h;++y)for(int x=q.x;x<q.x+q.w;++x){double u=std::clamp((double(x)-r.x+.5)*im.width/r.w-.5,0.,double(im.width-1)),v=std::clamp((double(y)-r.y+.5)*im.height/r.h-.5,0.,double(im.height-1));Pixel p;if(filter==ImageFilter::Nearest)p=at(int(u+.5),int(v+.5));else{int a=int(u),b=int(v),c=std::min(a+1,im.width-1),d=std::min(b+1,im.height-1);p=lerp(lerp(at(a,b),at(c,b),u-a),lerp(at(a,d),at(c,d),u-a),v-b);}auto& dst=s.pixels[std::size_t(y)*s.stride+x];dst=source_over(dst,p,opacity);}}
void alpha_mask(Surface s,Rect r,const std::uint8_t* mask,int stride,Pixel color,unsigned opacity) noexcept {if(!s.valid()||!mask||r.w<=0||r.h<=0||stride<r.w||std::uint64_t(stride)*r.h>std::uint64_t(std::numeric_limits<std::ptrdiff_t>::max()))return;auto q=intersect_rect(r,{0,0,s.width,s.height});for(int y=q.y;y<q.y+q.h;++y)for(int x=q.x;x<q.x+q.w;++x){auto& dst=s.pixels[std::size_t(y)*s.stride+x];dst=source_over(dst,color,(unsigned(mask[std::size_t(I(y)-r.y)*stride+std::size_t(I(x)-r.x)])*std::min(opacity,255u)+127)/255);}}
Transform2D Transform2D::rotation(double degrees,FPoint p) noexcept {if(!std::isfinite(degrees)||!finite(p))return {};double a=std::fmod(degrees,360.)*pi/180,c=std::cos(a),s=std::sin(a);return {c,s,-s,c,p.x-c*p.x+s*p.y,p.y-s*p.x-c*p.y};}
std::size_t quadratic_points(FPoint a,FPoint b,FPoint c,FPoint* out,std::size_t cap,double tol) noexcept {if(!out||!cap||!finite(a)||!finite(b)||!finite(c)||!std::isfinite(tol)||tol<=0)return 0;Points p{out,cap,0,tol};return p.add(a)&&p.quad(a,b,c,0)?p.n:0;}
std::size_t cubic_points(FPoint a,FPoint b,FPoint c,FPoint d,FPoint* out,std::size_t cap,double tol) noexcept {if(!out||!cap||!finite(a)||!finite(b)||!finite(c)||!finite(d)||!std::isfinite(tol)||tol<=0)return 0;Points p{out,cap,0,tol};return p.add(a)&&p.cubic(a,b,c,d,0)?p.n:0;}
void fill_polygon(Surface s,const FPoint* p,std::size_t n,Pixel color) noexcept {if(!s.valid()||!p||n<3||n>4096)return;double l=p[0].x,r=l,t=p[0].y,b=t;for(std::size_t i=0;i<n;++i){if(!finite(p[i]))return;l=std::min(l,p[i].x);r=std::max(r,p[i].x);t=std::min(t,p[i].y);b=std::max(b,p[i].y);}int x0=int(std::clamp(std::floor(l),0.,double(s.width))),x1=int(std::clamp(std::ceil(r),0.,double(s.width))),y0=int(std::clamp(std::floor(t),0.,double(s.height))),y1=int(std::clamp(std::ceil(b),0.,double(s.height)));// Scanline intersections are calculated once per subrow (per bounded tile),
 // rather than testing every edge at every subpixel. Same even-odd 4x4 samples.
 constexpr int tile=512;double crossings[4096];unsigned char coverage[tile];
 for(int y=y0;y<y1;++y)for(int base=x0;base<x1;){int width=std::min(tile,x1-base);std::fill_n(coverage,width,0);
  for(int sy=0;sy<4;++sy){double v=y+(sy+.5)/4;std::size_t count=0;
   for(std::size_t i=0,j=n-1;i<n;j=i++){auto a=p[i],z=p[j];if((a.y>v)!=(z.y>v))crossings[count++]=(z.x-a.x)*(v-a.y)/(z.y-a.y)+a.x;}
   std::sort(crossings,crossings+count);std::size_t k=0;
   for(int x=0;x<width;++x)for(int sx=0;sx<4;++sx){double u=base+x+(sx+.5)/4;while(k<count&&crossings[k]<=u)++k;coverage[x]+=static_cast<unsigned char>((count-k)&1u);}
  }
  for(int x=0;x<width;++x)if(coverage[x]){auto& dst=s.pixels[std::size_t(y)*s.stride+base+x];dst=source_over(dst,color,(coverage[x]*255+8)/16);}
  base+=width;
 }
}
void dashed_line(Graphics& g,FPoint a,FPoint b,double w,double dash,double gap,Pixel color) noexcept {if(!finite(a)||!finite(b)||!std::isfinite(w)||!std::isfinite(dash)||!std::isfinite(gap)||w<=0||dash<=0||gap<=0)return;double length=distance(a,b),period=dash+gap;if(length<=0||!std::isfinite(period)||length/period>65536)return;for(double p=0;p<length;p+=period){double u=p/length,v=std::min(p+dash,length)/length;g.line({a.x+(b.x-a.x)*u,a.y+(b.y-a.y)*u},{a.x+(b.x-a.x)*v,a.y+(b.y-a.y)*v},w,color);}}
}
