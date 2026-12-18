#pragma once
#include "app_models.hpp"
#include <array>
#include <cmath>
namespace ndke {
enum class Easing { Linear, Smooth, EaseOut };
inline double eased(double t,Easing e)noexcept{t=std::isfinite(t)?std::clamp(t,0.,1.):0.;return e==Easing::Smooth?t*t*(3-2*t):e==Easing::EaseOut?1-(1-t)*(1-t)*(1-t):t;}
struct Transition {Animation clock{};Easing easing=Easing::Smooth;double from=0,to=1;double value(std::uint64_t now)const noexcept{return from+(to-from)*eased(clock.fraction(now),easing);}bool active(std::uint64_t now)const noexcept{return clock.active(now);}};
// Slide in from an edge using a caller-supplied monotonic time; no scheduler.
inline Rect slide_panel(Rect final_bounds,const Transition& motion,std::uint64_t now,bool vertical,int distance)noexcept{double f=std::clamp(motion.value(now),0.,1.);double delta=distance*(1-f);auto offset=[&](int v){return int(std::clamp(double(v)+delta,double(INT32_MIN),double(INT32_MAX)));};if(vertical)final_bounds.y=offset(final_bounds.y);else final_bounds.x=offset(final_bounds.x);return final_bounds;}
class Scroll2D {ScrollView x_,y_;public:void range(int w,int h,int vw,int vh){x_.range(w,vw);y_.range(h,vh);}int x()const{return x_.position();}int y()const{return y_.position();}void drag(int dx,int dy){x_.drag(dx);y_.drag(dy);}void fling(double vx,double vy){x_.fling(vx);y_.fling(vy);}bool active()const{return x_.active()||y_.active();}bool tick(double dt){bool a=x_.tick(dt),b=y_.tick(dt);return a||b;}};
// Fixed two-pointer capture, independent of Android event encoding. Host owns dispatch.
class TouchCapture {
 struct Point {int id=-1;FPoint pos{},start{};};std::array<Point,2> p_{};int owner_=0;double initial_=0;std::uint64_t last_=0;FPoint last_pos_{};bool last_valid_=false;
public:
 bool down(int id,int owner,FPoint p)noexcept{if(id<0||!owner||!std::isfinite(p.x)||!std::isfinite(p.y))return false;for(auto& x:p_)if(x.id==id)return false;if(owner_&&owner_!=owner)return false;for(auto& x:p_)if(x.id<0){x={id,p,p};owner_=owner;if(p_[0].id>=0&&p_[1].id>=0)initial_=std::hypot(p_[0].pos.x-p_[1].pos.x,p_[0].pos.y-p_[1].pos.y);return true;}return false;}
 bool move(int id,FPoint p)noexcept{if(!std::isfinite(p.x)||!std::isfinite(p.y))return false;for(auto& x:p_)if(x.id==id&&id>=0){x.pos=p;return true;}return false;}
 void up(int id)noexcept{for(auto& x:p_)if(x.id==id)x={};if(p_[0].id<0&&p_[1].id<0)owner_=0;initial_=0;}
 void cancel()noexcept{p_={};owner_=0;initial_=0;last_valid_=false;}
 int owner()const noexcept{return owner_;}bool pinching()const noexcept{return p_[0].id>=0&&p_[1].id>=0&&initial_>0;}
 double zoom()const noexcept{return pinching()?std::hypot(p_[0].pos.x-p_[1].pos.x,p_[0].pos.y-p_[1].pos.y)/initial_:1.;}
 bool double_tap(FPoint p,std::uint64_t now,double threshold=12,std::uint64_t delay=300)noexcept{bool yes=last_valid_&&now>=last_&&now-last_<=delay&&std::hypot(p.x-last_pos_.x,p.y-last_pos_.y)<=threshold;last_=now;last_pos_=p;last_valid_=!yes;return yes;}
};
}
