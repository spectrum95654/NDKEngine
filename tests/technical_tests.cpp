#include "ndkengine/technical.hpp"
#include <cassert>
#include <array>
using namespace ndke;
int main(){CarouselModel c;assert(c.move(1,3)&&c.page==1);assert(c.move(99,3)&&c.page==2);assert(!c.move(1,3));GradientStop k[]={{0,0},{.5,0},{1,0}};assert(move_gradient_stop(k,3,1,.7));assert(k[1].offset==.7);assert(move_gradient_stop(k,3,1,2)&&k[1].offset==1);FPoint p[]={{0,0},{5,5}};assert(nearest_handle(p,2,{4,4},3)==1);auto q=minimap_view({0,0,100,100},{0,0,1000,1000},{200,300,400,300});assert(q.x==20&&q.y==30&&q.w==40&&q.h==30);std::array<Pixel,64*68> buf{};Graphics g({buf.data(),64,64,68});PlotPoint pts[]={{0,2},{.5,5},{1,8}};for(int i=0;i<5;++i)paint_plot(g,light_theme(),{0,0,64,64},pts,3,PlotStyle(i),0,10);paint_rating(g,{0,0,64,20},3,5,0xffffffff,0xff000000);for(int y=0;y<64;++y)for(int x=64;x<68;++x)assert(buf[y*68+x]==0);}
