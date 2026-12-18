#pragma once
#include "graphics.hpp"
namespace ndke {
// Straight RGBA. Unlike legacy blend(), these operations use source-over.
// Coordinates and distances are physical pixels. No internal heap allocations.
struct GradientStop { double offset; Pixel color; };
enum class ImageFilter { Nearest, Bilinear };
struct ImageView { const Pixel* pixels{}; int width{},height{},stride{}; };
Pixel source_over(Pixel dst,Pixel src,unsigned opacity=255) noexcept;
Rect intersect_rect(Rect a,Rect b) noexcept;
// Subview in parent coordinates. Caller translates drawing coordinates by actual.x/y.
Surface clipped_surface(Surface parent,Rect requested,Rect& actual) noexcept;
void linear_gradient(Surface,Rect,FPoint start,FPoint end,const GradientStop*,std::size_t) noexcept;
void radial_gradient(Surface,Rect,FPoint center,double radius,const GradientStop*,std::size_t) noexcept;
void angular_gradient(Surface,Rect,FPoint center,double start_degrees,const GradientStop*,std::size_t) noexcept;
// Source and destination must not overlap. Entire image maps to destination rect.
void draw_image(Surface,Rect,ImageView,ImageFilter=ImageFilter::Bilinear,unsigned opacity=255) noexcept;
// Mask is an 8-bit alpha plane. Source and mask must not overlap destination.
void alpha_mask(Surface,Rect,const std::uint8_t*,int stride,Pixel,unsigned opacity=255) noexcept;
struct Transform2D {
 double a=1,b=0,c=0,d=1,tx=0,ty=0;
 FPoint apply(FPoint p)const noexcept{return {a*p.x+c*p.y+tx,b*p.x+d*p.y+ty};}
 static Transform2D rotation(double degrees,FPoint center={}) noexcept;
};
// Flatten into caller-owned buffer. Returns 0 on invalid input/insufficient capacity.
std::size_t quadratic_points(FPoint,FPoint,FPoint,FPoint*,std::size_t,double tolerance=.35) noexcept;
std::size_t cubic_points(FPoint,FPoint,FPoint,FPoint,FPoint*,std::size_t,double tolerance=.35) noexcept;
// Single closed polygon, even-odd fill with 4x4 coverage. No implicit joins/subpaths.
void fill_polygon(Surface,const FPoint*,std::size_t,Pixel) noexcept;
void dashed_line(Graphics&,FPoint,FPoint,double width,double dash,double gap,Pixel) noexcept;
}
