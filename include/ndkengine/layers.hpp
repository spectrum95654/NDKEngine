#pragma once
#include "vector_graphics.hpp"
#include <vector>
#include <cstdint>
namespace ndke {
// Explicit memory budget; allocation only on resize, never during composition.
class LayerBuffer {
 std::vector<Pixel> pixels_; int w_=0,h_=0; std::size_t budget_; bool cached_=false; std::uint64_t key_=0;
public:
 explicit LayerBuffer(std::size_t budget=4*1024*1024) noexcept:budget_(budget){}
 bool resize(int w,int h) noexcept;
 void release() noexcept;
 Surface surface() noexcept{return {pixels_.data(),w_,h_,w_};}
 ImageView image()const noexcept{return {pixels_.data(),w_,h_,w_};}
 std::size_t bytes()const noexcept{return pixels_.capacity()*sizeof(Pixel);}
 bool matches(std::uint64_t key)const noexcept{return cached_&&key_==key;}
 void mark(std::uint64_t key)noexcept{key_=key;cached_=w_>0&&h_>0;}
 void invalidate()noexcept{cached_=false;}
};
// Source pixels map to destination via forward affine transform; inverse sampling.
// Destination clip in surface coordinates. Source and destination must not overlap.
void transform_image(Surface,Rect clip,ImageView,const Transform2D&,ImageFilter=ImageFilter::Bilinear,unsigned opacity=255) noexcept;
// Composites a layer at origin with independent opacity and rounded clip.
void composite_layer(Surface,Rect clip,ImageView,int x,int y,unsigned opacity=255,int radius=0) noexcept;
struct Layer {ImageView image;int x{},y{};unsigned opacity=255;int radius=0;};
void composite_layers(Surface,Rect clip,const Layer*,std::size_t) noexcept;
bool hit_rounded(Rect,int radius,FPoint) noexcept;
bool hit_ellipse(Rect,FPoint) noexcept;
bool hit_polygon(const FPoint*,std::size_t,FPoint) noexcept;
// Ordered batches, caller-owned. Clip uses full destination coordinates.
struct FillCommand {Rect bounds;Pixel color;};
void fill_batch(Surface,Rect clip,const FillCommand*,std::size_t) noexcept;
}
