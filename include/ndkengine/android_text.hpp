#pragma once
#include "text.hpp"
#include <jni.h>
#include <vector>
#include <string>
namespace ndke {
class AndroidText final : public TextService {
 struct Entry {std::string text;int px,w,h;bool center;int ink_width=0,offset=0;std::vector<std::uint8_t> mask;};
 JavaVM* vm_; JNIEnv* env_{};bool attached_{};std::vector<Entry> entries_;std::size_t bytes_{};std::uint64_t hits_{},misses_{};
 bool raster(Entry&);
public:
 explicit AndroidText(JavaVM*) noexcept;
 ~AndroidText() override;
 bool draw(Graphics&,Rect,std::string_view,int,bool,Pixel) noexcept override;
 void clear() noexcept override;
 float font_scale(jobject activity) noexcept;
 std::size_t bytes()const noexcept{return bytes_;}
 std::uint64_t hits()const noexcept{return hits_;}
 std::uint64_t misses()const noexcept{return misses_;}
};
}
