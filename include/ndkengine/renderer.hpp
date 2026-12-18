#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace ndke {
using Pixel = std::uint32_t;
// Android RGBA_8888 bytes on little-endian ARM64.
constexpr Pixel rgba(unsigned r,unsigned g,unsigned b,unsigned a=255) noexcept {
    return (r&255u)|((g&255u)<<8)|((b&255u)<<16)|((a&255u)<<24);
}
struct Rect {
    int x{}, y{}, w{}, h{};
    bool contains(int px,int py) const noexcept;
};
struct Surface {
    Pixel* pixels{};
    int width{},height{},stride{}; // stride in pixels, not bytes
    bool valid() const noexcept;
};
class Renderer {
public:
    explicit Renderer(Surface surface) noexcept;
    void clear(Pixel color) noexcept;
    void fill(Rect rect, Pixel color) noexcept;
    void rounded(Rect rect,int radius,Pixel color) noexcept;
    void text(int x,int y,std::string_view value,int scale,Pixel color) noexcept;
private:
    Surface surface_;
};
}
