#include "ndkengine/frame_scheduler.hpp"
#include "ndkengine/layers.hpp"
#include <cassert>
using namespace ndke;
int main(){FrameScheduler f;assert(!f.request(false));assert(f.request(true));assert(!f.request(true));assert(!f.consume());f.signal();assert(!f.request(true));assert(f.consume());assert(!f.consume());assert(!f.request(false));assert(f.request(true));
for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){Pixel src[4]={rgba(a,b,255-b,a),rgba(b,a,0,255-a),rgba(0,0,0,0),rgba(255,255,255,255)};Pixel dst[4]={rgba(b,a,b),rgba(a,b,a),rgba(12,34,56),rgba(1,2,3)};Pixel expected[4];for(int i=0;i<4;++i)expected[i]=source_over(dst[i],src[i]);composite_layer({dst,4,1,4},{0,0,4,1},{src,4,1,4},0,0);for(int i=0;i<4;++i)assert(dst[i]==expected[i]);}}
