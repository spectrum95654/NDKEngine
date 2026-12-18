#include "ndkengine/renderer.hpp"
#include <chrono>
#include <iostream>
#include <vector>
using namespace ndke;
int main(){
    constexpr int W=1080,H=2400,S=1088,N=160;
    constexpr Pixel guard=0xdeadbeef;
    std::vector<Pixel> pixels(S*H+2,guard);
    Renderer r({pixels.data()+1,W,H,S});
    for(int i=0;i<10;i++)r.clear(rgba(i,50,70));
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<N;i++)r.clear(rgba(i,50,70));
    auto end=std::chrono::steady_clock::now();
    const double ms=std::chrono::duration<double,std::milli>(end-start).count();
    const Pixel expected=rgba(N-1,50,70);
    if(pixels.front()!=guard||pixels.back()!=guard){std::cerr<<"FAIL: guard\n";return 1;}
    std::uint64_t checksum=14695981039346656037ull;
    for(int y=0;y<H;++y)for(int x=0;x<S;++x){
        const Pixel p=pixels[1+y*S+x];
        if(p!=(x<W?expected:guard)){std::cerr<<"FAIL: pixel "<<x<<","<<y<<"\n";return 1;}
        checksum=(checksum^p)*1099511628211ull;
    }
    std::cout<<"NEON, "<<ms/N<<" ms/frame, "<<(double(W)*H*4*N)/(ms*1e6)
             <<" GB/s, checksum="<<checksum<<", full surface PASS\n";
}
