#include "ndkengine/advanced.hpp"
#include <cassert>
#include <vector>
using namespace ndke;
int main(){
 VirtualList l;l.range(10000,20,55);assert(l.visible().first==0&&l.visible().end==3);l.set(27);assert(l.visible().first==1&&l.visible().end==5&&l.hit(0)==1&&l.hit(54)==4&&l.hit(55)==-1);l.set(INT32_MAX);assert(l.visible().end==10000);l.drag_thumb(0,55,12);assert(l.position()==0);l.range(0,20,55);assert(l.hit(0)==-1);
 ColorEditor c;assert(c.set_hex(L"#12ab34")&&c.color()==rgba(18,171,52));auto old=c.color();assert(!c.set_hex(L"#x")&&c.color()==old);c.hue_at({0,0,100,20},0);c.spectrum_at({0,0,100,100},99,0);assert(c.color()==rgba(255,0,0));c.spectrum_at({0,0,100,100},99,99);assert(c.color()==rgba(0,0,0));
 CurveEditor e;auto p=curve_plot({0,0,200,100},10);assert(p.valid()&&e.add(p,p.x(60),p.y(50)));assert(e.curve.count==3&&e.selected==1);assert(e.move(p,p.x(90),p.y(90))&&e.curve.valid());assert(e.remove()&&e.curve.count==2);assert(e.select(p,p.x(30),p.y(0),6)&&!e.remove());
 PopupMenu m;assert(m.open({0,0,200,200},{150,170,45,30},150,30,20));assert(m.bounds.x+m.bounds.w<=200&&m.bounds.y+m.bounds.h<=200);auto r=m.item_rect(0);assert(m.hit(r.x,r.y)==0);assert(m.scroll(100)&&m.first==20-m.rows);assert(m.hit(r.x,r.y)==m.first);assert(m.hit(-1,-1)==-1);m.close();assert(m.hit(0,0)==-1);
 constexpr int W=100,H=80,S=108;const auto guard=rgba(123,45,67);std::vector<Pixel> pixels(S*H,guard);Graphics g({pixels.data(),W,H,S});IconWorkspace icons;auto t=light_theme();l.range(10000,16,40);l.set(8);int calls=0;paint_virtual_list(g,icons,t,1,nullptr,1,{10,10,60,40},l,1,[](void* q,int)noexcept->std::string_view{++*static_cast<int*>(q);return "row";},&calls);assert(calls==3);for(int y=0;y<H;++y)for(int x=0;x<S;++x)if(x<10||x>=70||y<10||y>=50)assert(pixels[y*S+x]==guard);
 paint_color_editor(g,{-15,-5,70,45},{-5,50,110,10},c);paint_curve(g,t,{5,5,80,60},e.curve,0,8);for(int y=0;y<H;++y)for(int x=W;x<S;++x)assert(pixels[y*S+x]==guard);
}
