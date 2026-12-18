#include "ndkengine/advanced.hpp"
#include <algorithm>
#include <limits>
#include <cmath>
namespace ndke {
using namespace gdi_engine;
namespace {
int local(int v,int origin,int size) noexcept {return int(std::clamp<std::int64_t>(std::int64_t(v)-origin,0,std::max(0,size-1)));}
Rect intersection(Rect a,Rect b) noexcept {
    using I=std::int64_t; I x=std::max(a.x,b.x),y=std::max(a.y,b.y),r=std::min(I(a.x)+a.w,I(b.x)+b.w),d=std::min(I(a.y)+a.h,I(b.y)+b.h);
    if(r<=x||d<=y)return {};return {int(x),int(y),int(r-x),int(d-y)};
}
Pixel ink(color_model::LedColor c) noexcept{return rgba(c.r,c.g,c.b);}
}
void VirtualList::range(int count,int row_height,int viewport) noexcept {
    row_=std::max(1,row_height);count_=std::clamp(count,0,std::numeric_limits<int>::max()/row_);scroll_.range(count_*row_,viewport,row_);
}
ListSpan VirtualList::visible() const noexcept {
    if(!count_||viewport()<=0)return {};auto start=position();auto end=std::min<std::int64_t>(std::int64_t(start)+viewport(),std::int64_t(count_)*row_);
    return {std::size_t(start/row_),std::size_t((end+row_-1)/row_)};
}
int VirtualList::hit(int y) const noexcept {if(y<0||y>=viewport())return -1;auto i=(std::int64_t(position())+y)/row_;return i<count_?int(i):-1;}
void paint_virtual_list(Graphics& g,IconWorkspace& icons,Theme t,float scale,TextService* text,float fs,Rect r,const VirtualList& model,int selected,RowProvider provider,void* ctx) noexcept {
    if(!provider||!g.surface().valid()||r.w<=0||r.h<=0)return;auto s=g.surface();auto clip=intersection(r,{0,0,s.width,s.height});if(!clip.w)return;
    Graphics cg({s.pixels+std::size_t(clip.y)*s.stride+clip.x,clip.w,clip.h,s.stride});UI ui(cg,icons,t,scale,text,fs);
    cg.basic().clear(t.surface);auto span=model.visible();int pad=std::max(1,int(std::lround(8*scale)));
    for(auto i=span.first;i<span.end;++i){Rect row{r.x-clip.x,r.y-clip.y+int(i)*model.row_height()-model.position(),r.w,model.row_height()};if(row.y>=clip.h||row.y+row.h<=0)continue;
        if(int(i)==selected)cg.basic().fill(row,t.selected);auto label=provider(ctx,int(i));ui.label({row.x+pad,row.y,std::max(0,row.w-2*pad),row.h},label);}
}
void paint_scroll_thumb(Graphics& g,Theme t,Rect r,const VirtualList& m,int minimum) noexcept {if(r.w<=0||r.h<=0)return;auto q=m.thumb(r.h,minimum);if(!q.height)return;g.round(r,r.w/2,t.border);g.round({r.x,r.y+q.top,r.w,q.height},r.w/2,t.muted);}
Pixel ColorEditor::color() const noexcept{return ink(color_model::rgb(value));}
void ColorEditor::set_rgb(Pixel p) noexcept {value=color_model::hsv({static_cast<unsigned char>(p),static_cast<unsigned char>(p>>8),static_cast<unsigned char>(p>>16)},value.h);}
bool ColorEditor::set_hex(std::wstring_view s) noexcept {auto c=color_model::hex(s);if(!c)return false;value=color_model::hsv(*c,value.h);return true;}
void ColorEditor::hue_at(Rect r,int x) noexcept {if(r.w>1)value.h=359.999*local(x,r.x,r.w)/(r.w-1);}
void ColorEditor::spectrum_at(Rect r,int x,int y) noexcept {if(r.w>1)value.s=double(local(x,r.x,r.w))/(r.w-1);if(r.h>1)value.v=1.-double(local(y,r.y,r.h))/(r.h-1);}
void paint_color_editor(Graphics& g,Rect r,Rect h,const ColorEditor& e) noexcept {
    auto s=g.surface();if(!s.valid())return;
    auto clip=intersection(r,{0,0,s.width,s.height});auto pure=color_model::rgb({e.value.h,1,1});
    if(r.w>1&&r.h>1){for(int y=clip.y;y<clip.y+clip.h;++y){double v=1.-double(y-r.y)/(r.h-1);auto* dst=s.pixels+std::size_t(y)*s.stride;for(int x=clip.x;x<clip.x+clip.w;++x){double a=double(x-r.x)/(r.w-1);auto c=[&](unsigned n){return unsigned(std::lround((255*(1-a)+n*a)*v));};dst[x]=rgba(c(pure.r),c(pure.g),c(pure.b));}}
        double x=r.x+(r.w-1)*color_model::unit(e.value.s),y=r.y+(r.h-1)*(1-color_model::unit(e.value.v));g.arc(x,y,6,0,360,3,rgba(0,0,0));g.arc(x,y,6,0,360,1,rgba(255,255,255));}
    clip=intersection(h,{0,0,s.width,s.height});if(h.w>1){for(int x=clip.x;x<clip.x+clip.w;++x)g.basic().fill({x,clip.y,1,clip.h},ink(color_model::rgb({359.999*(x-h.x)/(h.w-1),1,1})));int x=h.x+int(std::lround((h.w-1)*color_model::hue(e.value.h)/360));g.basic().fill({x,h.y,1,h.h},rgba(255,255,255));}
}
CurvePlot curve_plot(Rect r,int inset) noexcept {inset=std::max(0,inset);if(r.w/2<=inset||r.h/2<=inset)return {};if(!valid_layout_box({r.x,r.y,r.w,r.h}))return {};return {r.x+inset,r.y+inset,r.x+r.w-inset-1,r.y+r.h-inset-1};}
void paint_curve(Graphics& g,Theme t,Rect r,const ThermalCurve& c,int selected,int inset) noexcept {auto p=curve_plot(r,inset);if(!p.valid()||!c.valid())return;g.frame(r,6,1,t.surface,t.border);for(unsigned v=0;v<=100;v+=25)g.basic().fill({p.left,p.y(v),p.right-p.left+1,1},t.border);for(unsigned x=30;x<=100;x+=10)g.basic().fill({p.x(x),p.top,1,p.bottom-p.top+1},t.border);for(std::size_t i=1;i<c.count;++i){auto a=c.points[i-1],b=c.points[i];g.line({double(p.x(a.t)),double(p.y(a.v))},{double(p.x(b.t)),double(p.y(b.v))},2,t.accent);}for(std::size_t i=0;i<c.count;++i){auto a=c.points[i];g.circle(p.x(a.t),p.y(a.v),int(i)==selected?6:4,int(i)==selected?t.text:t.accent);}}
bool CurveEditor::select(CurvePlot p,int x,int y,int radius) noexcept {selected=p.hit(curve,x,y,radius);return selected>=0;}
bool CurveEditor::move(CurvePlot p,int x,int y) noexcept {return p.valid()&&selected>=0&&curve.move(std::size_t(selected),p.temp(x),p.value(y));}
bool CurveEditor::add(CurvePlot p,int x,int y) noexcept {if(!p.valid())return false;auto t=p.temp(x);if(!curve.add(t,p.value(y)))return false;for(std::size_t i=0;i<curve.count;++i)if(curve.points[i].t==t){selected=int(i);break;}return true;}
bool CurveEditor::remove() noexcept {if(selected<0||!curve.remove(std::size_t(selected)))return false;selected=-1;return true;}
bool PopupMenu::open(Rect work,Rect anchor,int width,int row_height,int item_count,int padding,int max_rows) noexcept {
    close();if(!valid_layout_box({work.x,work.y,work.w,work.h})||!valid_layout_box({anchor.x,anchor.y,anchor.w,anchor.h})||work.w<=0||work.h<=0||row_height<=0||item_count<=0||width<=0||max_rows<=0)return false;
    inset=std::clamp(padding,1,std::max(1,std::min(work.w,work.h)/2));row=row_height;count=item_count;rows=std::min({count,max_rows,std::max(0,work.h-2*inset)/row});if(!rows||std::min(width,work.w)<=2*inset){close();return false;}
    auto b=popup_panel_bounds({work.x,work.y,work.w,work.h},{anchor.x,anchor.y,anchor.w,anchor.h},width,rows*row+2*inset,0,false);bounds={b.x,b.y,b.width,b.height};return true;
}
bool PopupMenu::scroll(int d) noexcept {int n=int(std::clamp<std::int64_t>(std::int64_t(first)+d,0,std::max(0,count-rows)));if(n==first)return false;first=n;return true;}
Rect PopupMenu::item_rect(int i) const noexcept {if(i<0||i>=rows)return {};return {bounds.x+inset,bounds.y+inset+i*row,bounds.w-2*inset,row};}
int PopupMenu::hit(int x,int y) const noexcept {if(row<=0||!bounds.contains(x,y))return -1;int dy=y-bounds.y-inset;if(dy<0)return -1;int i=dy/row;return item_rect(i).contains(x,y)?first+i:-1;}
void paint_popup(UI& ui,const PopupMenu& m,const PopupItem* items,int selected) noexcept {if(!items||!m.rows)return;ui.panel(m.bounds);for(int i=0;i<m.rows;++i){int index=m.first+i;const auto& item=items[index];ui.button(m.item_rect(i),item.text,{index==selected||item.checked,false,!item.enabled,false});}}
}
