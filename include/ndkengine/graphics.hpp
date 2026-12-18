#pragma once
#include "renderer.hpp"
#include <cstdint>
#include <cstddef>
namespace ndke {
// Coverage weights 0..16, interpolated RGBA channels. The normal UI target is opaque.
void compose_coverage(Pixel* dst,const std::uint8_t* mask,std::size_t count,Pixel ink) noexcept;
Pixel blend(Pixel paper,Pixel ink,unsigned weight) noexcept;
struct FPoint { double x{}, y{}; };
class Graphics {
    Surface s_; Renderer r_;
public:
    explicit Graphics(Surface s) noexcept:s_(s),r_(s){}
    Surface surface() const noexcept{return s_;}
    Renderer& basic() noexcept{return r_;}
    void pixel(int x,int y,Pixel ink,unsigned coverage=16) noexcept;
    void mask(int x,int y,int w,int h,const std::uint8_t* data,int stride,Pixel ink) noexcept;
    void round(Rect,int radius,Pixel) noexcept;
    void frame(Rect,int radius,int thickness,Pixel paper,Pixel edge) noexcept;
    void line(FPoint,FPoint,double width,Pixel) noexcept;
    void circle(double x,double y,double radius,Pixel) noexcept;
    void arc(double x,double y,double radius,double start,double sweep,double width,Pixel) noexcept;
};
}
