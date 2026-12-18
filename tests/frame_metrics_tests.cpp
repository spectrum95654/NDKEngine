#include "ndkengine/frame_metrics.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace ndke;
int main(){
 FrameMetrics m;assert(m.size()==0&&m.count()==0&&m.summary().p95_us==0);
 for(unsigned i=1;i<=120;++i)m.add({1,2,3,i,25});
 auto s=m.summary();assert(m.size()==120&&m.count()==120&&s.min_us==1&&s.max_us==120&&s.p95_us==114&&s.mean_us==60.5);
 m.add({1,2,3,121,75});s=m.summary();assert(m.size()==120&&m.count()==121&&s.min_us==2&&s.max_us==121&&s.p95_us==115&&s.mean_us==61.5&&m.last().damage_percent==75);
 assert(damage_percent(100,100,200,200)==25);assert(damage_percent(500,500,200,200)==100);assert(damage_percent(0,50,100,100)==0);
 std::cout<<"PASS: fixed history, percentile, wrap and damage area\n";
}
