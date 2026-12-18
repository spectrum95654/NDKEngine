#include "ndkengine/instruments.hpp"
#include <cassert>
#include <cmath>
#include <vector>
using namespace ndke;
int main(){
 constexpr int W=140,H=100,S=148;constexpr Pixel guard=0xdeadbeef,paper=rgba(255,255,255),ink=rgba(1,2,3);
 std::vector<Pixel> p(S*H+2,guard),partial(S*H+2,guard);Surface s{p.data()+1,W,H,S};Graphics g(s);g.basic().clear(paper);
 Rect dial{5,5,80,80};auto geo=dial_geometry(dial);assert(geo.center.x==45&&geo.center.y==45&&geo.radius>0);
 assert(std::abs(rotary_value_at(dial,{45,0},0)-.5)<1e-12);
 assert(rotary_value_at(dial,{45,45},.3)==.3);assert(rotary_value_at(dial,{45,90},.9)==1);assert(rotary_value_at(dial,{45,90},.1)==0);
 assert(rotary_value_at(dial,{NAN,0},.4)==.4);assert(dial_geometry({INT32_MAX,0,10,10}).radius==0);
 paint_gauge(g,light_theme(),dial,.5);paint_rotary(g,light_theme(),{85,10,50,50},.8);assert(p[1+45*S+45]!=paper);
 g.basic().clear(paper);const std::uint8_t vals[]={0,255,128,64,200,32};Rect grid{8,10,11,9};paint_heatmap(g,grid,vals,6,2,3,rgba(0,0,0),rgba(255,255,255),0);
 assert(p[1+10*S+8]==rgba(0,0,0));assert(p[1+10*S+11]==rgba(255,255,255));assert(p[1+14*S+8]==rgba(64,64,64));
 Graphics sub({partial.data()+1+11*S+10,6,7,S});sub.basic().clear(paper);paint_heatmap(sub,{-2,-1,11,9},vals,6,2,3,rgba(0,0,0),rgba(255,255,255),0);
 for(int y=11;y<18;++y)for(int x=10;x<16;++x)assert(p[1+y*S+x]==partial[1+y*S+x]);
 g.basic().clear(paper);float wave[]={0,0,1,-1,0,0,0,0};paint_waveform(g,{10,10,2,20},wave,8,-1,1,ink);for(int y=10;y<30;++y)assert(p[1+y*S+10]==ink);
 float more[]={0,NAN,1,-1,INFINITY,.4f,-.5f,0};Rect wr{8,10,11,9};g.basic().clear(paper);paint_waveform(g,wr,more,8,-1,1,ink);sub.basic().clear(paper);paint_waveform(sub,{-2,-1,11,9},more,8,-1,1,ink);for(int y=11;y<18;++y)for(int x=10;x<16;++x)assert(p[1+y*S+x]==partial[1+y*S+x]);
 auto old=p;paint_heatmap(g,grid,vals,5,2,3,ink,paper);paint_waveform(g,wr,more,8,1,1,ink);paint_gauge(g,light_theme(),{INT32_MAX,0,8,8},1);assert(p==old);
 for(int y=0;y<H;++y)for(int x=W;x<S;++x)assert(p[1+y*S+x]==guard);assert(p.front()==guard&&p.back()==guard&&partial.front()==guard&&partial.back()==guard);
}
