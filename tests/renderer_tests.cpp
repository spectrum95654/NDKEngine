#include "ndkengine/renderer.hpp"
#include <algorithm>
#include <iostream>
#include <limits>
#include <random>
#include <vector>
using namespace ndke;
#define CHECK(x) do { if(!(x)){std::cerr<<"FAIL "<<__LINE__<<": "<<#x<<"\n";return 1;} } while(0)
namespace {
using I = std::int64_t;
constexpr int W=37,H=21,S=43;
constexpr Pixel guard=0xdeadbeef, red=rgba(255,0,0), green=rgba(0,255,0);
// Independent per-pixel geometry oracle. Never linked into libNDKEngine.a.
void reference(std::vector<Pixel>& out,Rect r,int radius,Pixel color){
    if(r.w<=0||r.h<=0)return;
    radius=std::clamp(radius,0,std::min(r.w,r.h)/2);
    const I rad=I(radius)*2;
    for(int y=0;y<H;++y)for(int x=0;x<W;++x){
        const I lx=I(x)-r.x,ly=I(y)-r.y;
        if(lx<0||ly<0||lx>=r.w||ly>=r.h)continue;
        const I ex=std::min(lx,I(r.w)-1-lx),ey=std::min(ly,I(r.h)-1-ly);
        if(ex<radius&&ey<radius){
            const I dx=rad-2*ex-1,dy=rad-2*ey-1;
            if(dx*dx>rad*rad-dy*dy)continue;
        }
        out[1+y*S+x]=color;
    }
}
}
int main(){
    std::vector<Pixel> actual(S*H+2,guard),expected=actual;
    Renderer r({actual.data()+1,W,H,S});
    CHECK(rgba(1,2,3,4)==0x04030201);
    CHECK((Rect{1,2,3,4}.contains(3,5)));
    CHECK((!Rect{1,2,3,4}.contains(4,5)));
    CHECK((!Rect{std::numeric_limits<int>::max(),0,2,2}.contains(0,0)));
    r.clear(red);reference(expected,{0,0,W,H},0,red);CHECK(actual==expected);
    for(int y=0;y<H;y++)for(int x=0;x<S;x++)CHECK(actual[1+y*S+x]==(x<W?red:guard));
    r.fill({-3,-3,5,5},green);reference(expected,{-3,-3,5,5},0,green);CHECK(actual==expected);
    r.clear(red);reference(expected,{0,0,W,H},0,red);
    r.rounded({0,0,10,10},4,green);reference(expected,{0,0,10,10},4,green);
    CHECK(actual==expected);CHECK(actual[1]==red);CHECK(actual[1+5]==green);CHECK(actual[1+5*S+5]==green);
    // Exercise vector and tail widths, including unaligned starting pixels.
    for(int x=0;x<4;++x)for(int w=1;w<=W;++w){
        const Pixel c=rgba(unsigned(w),unsigned(x),123);
        r.fill({x,0,w,H},c);reference(expected,{x,0,w,H},0,c);CHECK(actual==expected);
    }
    std::mt19937 rng(12345);
    for(int i=0;i<3000;i++){
        Rect q{int(rng()%100)-50,int(rng()%100)-50,int(rng()%90)-5,int(rng()%90)-5};
        Pixel c=static_cast<Pixel>(rng());
        if(i%2){r.fill(q,c);reference(expected,q,0,c);}
        else {int radius=int(rng()%60)-5;r.rounded(q,radius,c);reference(expected,q,radius,c);}
        CHECK(actual==expected);
    }
    const int hi=std::numeric_limits<int>::max(),lo=std::numeric_limits<int>::min();
    for(Rect q: {Rect{hi,0,100,100},Rect{lo,-5,hi,20},Rect{-5,-5,hi,hi},
                 Rect{0,0,hi,hi},Rect{-hi/2,-hi/2,hi,hi},Rect{0,0,lo,1}}){
        r.fill(q,green);reference(expected,q,0,green);CHECK(actual==expected);
        r.rounded(q,hi,red);reference(expected,q,hi,red);CHECK(actual==expected);
    }
    r.clear(red);reference(expected,{0,0,W,H},0,red);
    // Known 5x7 glyph A, including clipping and lowercase mapping.
    const char* glyph[]={".###.","#...#","#...#","#####","#...#","#...#","#...#"};
    r.text(-4,-3,"Aa",2,green);
    for(int letter=0;letter<2;++letter)for(int y=0;y<7;++y)for(int x=0;x<5;++x)
        if(glyph[y][x]=='#')reference(expected,{-4+letter*12+x*2,-3+y*2,2,2},0,green);
    CHECK(actual==expected);
    r.text(0,0,"A",0,green);r.text(0,0,"A",129,green);CHECK(actual==expected);
    CHECK(actual.front()==guard&&actual.back()==guard);
    for(int y=0;y<H;++y)for(int x=W;x<S;++x)CHECK(actual[1+y*S+x]==guard);
    Renderer bad({actual.data(),W,H,W-1});bad.clear(green);CHECK(actual==expected);
    std::cout<<"PASS: ARMv8-A NEON; RGBA, clipping, stride, vector tails, corners, extreme bounds, glyphs, 3000 independent reference cases\n";
}
