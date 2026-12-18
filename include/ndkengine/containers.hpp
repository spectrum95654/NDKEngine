#pragma once
#include "vector_graphics.hpp"
#include <algorithm>
#include <cmath>
namespace ndke {
struct FlowItem {int width{},height{};};
// Pixel coordinates, no allocation; wraps to next row, clips oversized widths.
// Returns false for invalid input or coordinate overflow; output then unspecified.
inline bool flow_layout(Rect bounds,int gap_x,int gap_y,const FlowItem* items,Rect* out,std::size_t count,int& content_height) noexcept {
 using I=std::int64_t;content_height=0;
 if(bounds.w<0||bounds.h<0||I(bounds.x)+bounds.w>INT32_MAX||I(bounds.y)+bounds.h>INT32_MAX||gap_x<0||gap_y<0||(count&&(!items||!out)))return false;
 I x=0,y=0,row=0;for(std::size_t i=0;i<count;++i){if(items[i].width<0||items[i].height<0)return false;I w=std::min(items[i].width,bounds.w),h=items[i].height;if(x&&x+w>bounds.w){y+=row+gap_y;x=0;row=0;}if(y+h>INT32_MAX||I(bounds.y)+y+h>INT32_MAX)return false;out[i]={int(bounds.x+x),int(bounds.y+y),int(w),int(h)};row=std::max(row,h);x+=w+gap_x;}
 if(y+row>INT32_MAX||I(bounds.y)+y+row>INT32_MAX)return false;content_height=int(y+row);return true;
}
struct SplitRects {Rect first,divider,second;};
class SplitView {
 double ratio_=.5;
 int grab_=0;bool dragging_=false;
public:
 double ratio()const noexcept{return ratio_;}
 void set_ratio(double v)noexcept{if(std::isfinite(v))ratio_=std::clamp(v,0.,1.);}
 SplitRects layout(Rect b,bool vertical,int divider,int minimum_first=0,int minimum_second=0)const noexcept {
  using I=std::int64_t;if(b.w<0||b.h<0||I(b.x)+b.w>INT32_MAX||I(b.y)+b.h>INT32_MAX)return {};
  int extent=vertical?b.h:b.w;divider=std::clamp(divider,0,extent);int space=extent-divider;int lo=std::clamp(minimum_first,0,space),hi=space-std::clamp(minimum_second,0,space-lo);int a=std::clamp(int(std::lround(space*ratio_)),lo,hi),z=space-a;
  if(vertical)return {{b.x,b.y,b.w,a},{b.x,b.y+a,b.w,divider},{b.x,b.y+a+divider,b.w,z}};
  return {{b.x,b.y,a,b.h},{b.x+a,b.y,divider,b.h},{b.x+a+divider,b.y,z,b.h}};
 }
 // Preserve the point at which the pointer grabbed the divider (including hit slop).
 void begin_drag(Rect b,bool vertical,int divider,int pointer,int minimum_first=0,int minimum_second=0)noexcept {
  auto r=layout(b,vertical,divider,minimum_first,minimum_second);grab_=pointer-(vertical?r.divider.y:r.divider.x);dragging_=true;
 }
 void end_drag()noexcept{dragging_=false;}
 bool drag(Rect b,bool vertical,int divider,int pointer,int minimum_first=0,int minimum_second=0)noexcept {
  int extent=std::max(0,vertical?b.h:b.w),d=std::clamp(divider,0,extent),space=extent-d;if(!space)return false;auto before=layout(b,vertical,d,minimum_first,minimum_second);set_ratio((double(pointer)-(vertical?b.y:b.x)-(dragging_?double(grab_):d*.5))/space);auto r=layout(b,vertical,d,minimum_first,minimum_second);set_ratio(double(vertical?r.first.h:r.first.w)/space);return (vertical?before.first.h:before.first.w)!=(vertical?r.first.h:r.first.w);
 }
};
}
