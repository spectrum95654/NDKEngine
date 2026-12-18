#include "ndkengine/icons.hpp"
#include "ndkengine/models/GDIActionGeometry.hpp"
#include "ndkengine/models/GDIProfileGeometry.hpp"
#include "ndkengine/models/detail/GDITechnicalGeometry.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <memory>
#include <new>
namespace ndke {
namespace {
namespace action_geometry=gdi_engine::action_geometry;
namespace technical_geometry=gdi_engine::technical_geometry;
namespace check_geometry=gdi_engine::check_geometry;
namespace predator_geometry=gdi_engine::predator_geometry;
struct Point {int x,y;};
struct P {double x,y;};
// Union of 16 coverage samples per pixel. No 4x supersampling framebuffer.
class GlyphCanvas {
    int size_,grid_;double scale_,width_;std::uint16_t* bits_;bool erase_=false;
    template<class F> void shape(double l,double t,double r,double b,F pred){
        int x0=int(std::clamp(std::floor(l*scale_),0.,double(size_))),x1=int(std::clamp(std::ceil(r*scale_),0.,double(size_)));
        int y0=int(std::clamp(std::floor(t*scale_),0.,double(size_))),y1=int(std::clamp(std::ceil(b*scale_),0.,double(size_)));
        for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x){auto& m=bits_[std::size_t(y)*size_+x];if(!erase_&&m==0xffff)continue;
            for(unsigned sy=0;sy<4;++sy)for(unsigned sx=0;sx<4;++sx){unsigned bit=1u<<(sy*4+sx);if((erase_?!(m&bit):(m&bit)))continue;
                if(pred((x+(sx+.5)/4)/scale_,(y+(sy+.5)/4)/scale_)){if(erase_)m=std::uint16_t(m&~bit);else m=std::uint16_t(m|bit);}}
        }
    }
    void segment(P a,P b,double w){double rad=w/2,dx=b.x-a.x,dy=b.y-a.y,den=dx*dx+dy*dy;
        shape(std::min(a.x,b.x)-rad,std::min(a.y,b.y)-rad,std::max(a.x,b.x)+rad,std::max(a.y,b.y)+rad,[&](double x,double y){double t=den?std::clamp(((x-a.x)*dx+(y-a.y)*dy)/den,0.,1.):0.;double u=x-a.x-t*dx,v=y-a.y-t*dy;return u*u+v*v<=rad*rad;});}
public:
    GlyphCanvas(int size,int grid,int stroke,std::uint16_t* bits):size_(size),grid_(grid),scale_(double(size)/grid),width_(stroke),bits_(bits){}
    int size_pixels()const{return size_;}
    void line(int x,int y,int a,int b){segment({double(x),double(y)},{double(a),double(b)},width_);}
    void path(std::initializer_list<Point> points){if(points.size()<2)return;auto a=points.begin();for(auto b=a+1;b!=points.end();++b,++a)line(a->x,a->y,b->x,b->y);}
    void curve(int x,int y,std::initializer_list<Point> points){P a{double(x),double(y)};auto it=points.begin();for(;points.end()-it>=3;it+=3){P prev=a;for(int j=1;j<=24;++j){double t=j/24.,u=1-t;P p{u*u*u*a.x+3*u*u*t*it[0].x+3*u*t*t*it[1].x+t*t*t*it[2].x,u*u*u*a.y+3*u*u*t*it[0].y+3*u*t*t*it[1].y+t*t*t*it[2].y};segment(prev,p,width_);prev=p;}a={double(it[2].x),double(it[2].y)};}}
    void circle(int x,int y,int r){if(r<=0)return;double o=r+width_/2,i=std::max(0.,r-width_/2);shape(x-o,y-o,x+o,y+o,[&](double a,double b){double dx=a-x,dy=b-y,d=dx*dx+dy*dy;return d<=o*o&&d>=i*i;});}
    void filled_circle(int x,int y,int r){if(r<=0)return;shape(x-r,y-r,x+r,y+r,[&](double a,double b){double dx=a-x,dy=b-y;return dx*dx+dy*dy<=double(r)*r;});}
    void solid(std::initializer_list<Point> p){if(p.size()<3)return;int l=p.begin()->x,r=l,t=p.begin()->y,b=t;for(auto q:p){l=std::min(l,q.x);r=std::max(r,q.x);t=std::min(t,q.y);b=std::max(b,q.y);}shape(l,t,r,b,[&](double x,double y){bool in=false;auto a=p.end()-1;for(auto q=p.begin();q!=p.end();a=q++){if((a->y>y)!=(q->y>y)&&x<(double(q->x)-a->x)*(y-a->y)/(double(q->y)-a->y)+a->x)in=!in;}return in;});}
    void rounded(int l,int t,int r,int b,int diameter){if(l>=r||t>=b)return;double rad=std::min({double(diameter)/2,double(r-l)/2,double(b-t)/2}),w=width_/2;
        auto sdf=[&](double x,double y){double dx=std::abs(x-(l+r)/2.)-((r-l)/2.-rad),dy=std::abs(y-(t+b)/2.)-((b-t)/2.-rad);return std::hypot(std::max(dx,0.),std::max(dy,0.))+std::min(std::max(dx,dy),0.)-rad;};shape(l-w,t-w,r+w,b+w,[&](double x,double y){return std::abs(sdf(x,y))<=w;});}
    void white_path(std::initializer_list<Point> p){erase_=true;path(p);erase_=false;} // cutout reveals host background
    void slash(){double old=width_;erase_=true;width_=8;line(4,4,grid_-4,grid_-4);erase_=false;width_=old;line(4,4,grid_-4,grid_-4);}
};
#include "basic_geometry.inc"
#include "list_geometry.inc"
#include "predator_geometry.inc"
void draw_shape(GlyphCanvas& c,IconKey key,int size){
    int i=int(key.variant);
    switch(key.family){
    case IconFamily::Basic: if(i>=0&&i<int(Glyph::Count))geometry(c,Glyph(i));break;
    case IconFamily::List: if(i>=0&&i<int(ListGlyph::Count))list_geometry(c,ListGlyph(i));break;
    case IconFamily::Action: if(i>=0&&i<=int(action_geometry::ActionIcon::Trash))action_geometry::action_glyph(c,action_geometry::ActionIcon(i));break;
    case IconFamily::Module: if(i==1&&size<=24)technical_geometry::fan_compact(c);else module_icon_geometry(c,i,size);break;
    case IconFamily::Emblem:emblem_geometry(c,i,size);break;
    case IconFamily::Cooling:if(i==1){technical_geometry::fan_compact(c);c.path({{17,5},{21,1},{24,5}});c.line(21,1,21,12);}else cooling_icon_geometry(c,i,size);break;
    case IconFamily::RgbDevice:if(i==2){c.rounded(5,3,27,24,3);c.path({{5,24},{1,29},{31,29},{27,24}});}else rgb_device_icon_geometry(c,i,size);break;
    case IconFamily::RgbLabel:if(i==3)technical_geometry::sun(c);else rgb_label_icon_geometry(c,i,size);break;
    case IconFamily::Power:if(i==2)technical_geometry::gpu(c);else power_icon_geometry(c,i,size);break;
    case IconFamily::Profile:predator_geometry::profile(c,i);break;
    case IconFamily::Osd:if(i==17||i==18)predator_geometry::scroll_lock_osd(c,i==17);else if(i==13)technical_geometry::battery_level(c,50);else if(i==14)technical_geometry::battery_charge(c);else if(i==15||i==16){technical_geometry::sun(c);if(i==16)c.slash();}else predator_geometry::osd(c,i);break;
    case IconFamily::Notice:c.circle(12,12,9);if(i==1)c.path({{7,12},{11,16},{17,8}});else if(i==2){c.line(12,7,12,13);c.filled_circle(12,17,1);}else if(i==3){c.line(8,8,16,16);c.line(8,16,16,8);}else if(i==4)c.line(8,12,16,12);else{c.filled_circle(12,7,1);c.line(12,11,12,17);}break;
    case IconFamily::Caption: if(i==0){c.line(6,6,18,18);c.line(18,6,6,18);}else if(i==1)c.line(6,16,18,16);else c.rounded(6,6,18,18,2);break;
    case IconFamily::UiDetail: if(i==0)c.path({{5,9},{12,16},{19,9}});else c.path({{5,15},{12,8},{19,15}});break;
    case IconFamily::PredatorExtra: if(i==0)technical_geometry::battery_level(c,50);else if(i==1)technical_geometry::battery_charge(c);else if(i==2){c.circle(12,12,9);c.line(12,6,12,12);c.line(12,12,17,12);}else if(i==3)technical_geometry::usb(c);else technical_geometry::sun(c);break;
    }
}
}
void IconWorkspace::draw(Graphics& g,int x,int y,int size,IconKey key,Pixel ink) noexcept {
    if(size<1||size>256)return;
    // Original family-specific coordinate grids, stroke sizes.
    switch(key.family){case IconFamily::Module:key.grid=(key.variant==1&&size<=24)?24:40;break;case IconFamily::Emblem:key.grid=64;key.stroke=1;break;case IconFamily::RgbDevice:key.grid=32;break;case IconFamily::Power:key.grid=key.variant==2?24:40;break;case IconFamily::Profile:key.grid=48;key.stroke=3;break;case IconFamily::Osd:key.grid=(key.variant>=13&&key.variant<=16)?24:48;key.stroke=key.grid==24?2:3;break;default:break;}
    if(key.grid<1||key.grid>128||key.stroke<1||key.stroke>16)return;
    if(auto* e=cache_.find(key,size)){++hits_;g.mask(x,y,size,size,e->coverage.get(),size,ink);return;}
    ++misses_;const auto count=std::size_t(size)*size;
    std::unique_ptr<std::uint16_t[]> samples(new(std::nothrow) std::uint16_t[count]{});if(!samples)return;
    GlyphCanvas canvas(size,key.grid,key.stroke,samples.get());draw_shape(canvas,key,size);
    auto* e=cache_.prepare(key,size);std::unique_ptr<std::uint8_t[]> temporary;
    if(!e){temporary.reset(new(std::nothrow) std::uint8_t[count]);if(!temporary)return;}
    auto* mask=e?e->coverage.get():temporary.get();for(std::size_t i=0;i<count;++i)mask[i]=static_cast<std::uint8_t>(__builtin_popcount(unsigned(samples[i])));
    if(e)cache_.commit(*e);
    g.mask(x,y,size,size,mask,size,ink);
}
}
