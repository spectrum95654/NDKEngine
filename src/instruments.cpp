#include "ndkengine/instruments.hpp"
#include "ndkengine/vector_graphics.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace ndke {
namespace {
constexpr double pi=3.14159265358979323846,start=135.,sweep=270.;
using I=std::int64_t;
bool valid(Rect b) noexcept {return b.w>0&&b.h>0&&I(b.x)+b.w<=INT32_MAX&&I(b.y)+b.h<=INT32_MAX;}
Rect visible(Graphics& g,Rect b) noexcept {auto s=g.surface();return valid(b)&&s.valid()?intersect_rect(b,{0,0,s.width,s.height}):Rect{};}
double normalized(double v) noexcept {return std::isfinite(v)?std::clamp(v,0.,1.):0.;}
FPoint polar(FPoint c,double r,double deg) noexcept {double a=deg*pi/180.;return {c.x+r*std::cos(a),c.y+r*std::sin(a)};}
Pixel mix(Pixel a,Pixel b,unsigned v) noexcept {Pixel p=0;for(unsigned shift=0;shift<32;shift+=8)p|=((((a>>shift)&255)*(255-v)+((b>>shift)&255)*v+127)/255)<<shift;return p;}
void dial(Graphics& g,Theme t,Rect b,double value,bool rotary) noexcept {
 auto vis=visible(g,b);if(!vis.w||!vis.h)return;
 auto d=dial_geometry(b);if(d.radius<=0)return;
 auto c=d.center;double r=d.radius,w=d.stroke,v=normalized(value),angle=start+sweep*v;
 g.arc(c.x,c.y,r,start,sweep,w,t.border);
 if(v>0)g.arc(c.x,c.y,r,start,sweep*v,w,t.accent);
 if(rotary){auto p=polar(c,r,angle);g.circle(p.x,p.y,w*.75,t.accent);}
 else {for(int i=0;i<=10;++i){double a=start+sweep*i/10.;g.line(polar(c,r*.72,a),polar(c,r*.83,a),std::max(1.,w*.15),t.muted);}g.line(c,polar(c,r*.66,angle),std::max(1.,w*.32),t.text);g.circle(c.x,c.y,w*.45,t.text);}
}
}
DialGeometry dial_geometry(Rect b) noexcept {
 if(!valid(b))return {};
 double size=std::min(b.w,b.h),stroke=std::max(1.,size*.065);return {{b.x+b.w*.5,b.y+b.h*.5},std::max(0.,size*.5-stroke*1.2-1),stroke};
}
double rotary_value_at(Rect b,FPoint p,double previous) noexcept {
 previous=normalized(previous);auto d=dial_geometry(b);
 if(d.radius<=0||!std::isfinite(p.x)||!std::isfinite(p.y))return previous;
 double dx=p.x-d.center.x,dy=p.y-d.center.y;
 if(std::hypot(dx,dy)<d.radius*.25)return previous;
 double a=std::fmod(std::atan2(dy,dx)*180/pi-start+720.,360.);
 if(a<=sweep)return a/sweep;
 // Hold the prior endpoint while moving through the gap to avoid a jump from max to min.
 return previous>=.5?1.:0.;
}
void paint_gauge(Graphics& g,Theme t,Rect b,double v) noexcept {dial(g,t,b,v,false);}
void paint_rotary(Graphics& g,Theme t,Rect b,double v) noexcept {dial(g,t,b,v,true);}
void paint_heatmap(Graphics& g,Rect b,const std::uint8_t* values,std::size_t length,int rows,int cols,Pixel low,Pixel high,int gap) noexcept {
 auto q=visible(g,b);if(!q.w||!q.h||!values||rows<=0||cols<=0||rows>b.h||cols>b.w||gap<0||std::uint64_t(rows)*cols>length)return;
 // Map clipped pixel interval to the exact partition floor(i*size/count).
 auto first=[](I x,int n,int extent){return int(((x+1)*n-1)/extent);};
 int x0=first(I(q.x)-b.x,cols,b.w),x1=first(I(q.x)+q.w-1-b.x,cols,b.w);
 int y0=first(I(q.y)-b.y,rows,b.h),y1=first(I(q.y)+q.h-1-b.y,rows,b.h);
 for(int row=y0;row<=y1;++row){int y=int(I(b.y)+I(row)*b.h/rows),z=int(I(b.y)+I(row+1)*b.h/rows);for(int col=x0;col<=x1;++col){int x=int(I(b.x)+I(col)*b.w/cols),r=int(I(b.x)+I(col+1)*b.w/cols);g.basic().fill({x,y,std::max(1,r-x-gap),std::max(1,z-y-gap)},mix(low,high,values[std::size_t(row)*cols+col]));}}
}
void paint_waveform(Graphics& g,Rect b,const float* data,int count,float lo,float hi,Pixel ink) noexcept {
 auto q=visible(g,b);if(!q.w||!q.h||!data||count<=0||!std::isfinite(lo)||!std::isfinite(hi)||hi<=lo)return;
 auto y_at=[&](double v){return b.y+int(std::lround((1.-std::clamp((v-lo)/(double(hi)-lo),0.,1.))*(b.h-1)));};
 // Include one preceding column for continuity under partial clipping.
 int first=int(std::max<I>(0,I(q.x)-b.x-1)),last=int(std::min<I>(b.w,I(q.x)+q.w-b.x));
 int prev=0;bool have=false;
 for(int x=first;x<last;++x){int a=int(I(x)*count/b.w),z=int(I(x+1)*count/b.w);z=std::max(a+1,z);double mn=std::numeric_limits<double>::infinity(),mx=-mn,last_value=0,first_value=0;bool finite=false;for(int i=a;i<z;++i){double v=data[i];if(!std::isfinite(v))continue;if(!finite)first_value=v;finite=true;mn=std::min(mn,v);mx=std::max(mx,v);last_value=v;}if(!finite){have=false;continue;}int top=y_at(mx),bottom=y_at(mn);g.basic().fill({b.x+x,top,1,bottom-top+1},ink);if(have){int y=y_at(first_value);g.basic().fill({b.x+x,std::min(prev,y),1,std::abs(prev-y)+1},ink);}prev=y_at(last_value);have=true;}
}
}
