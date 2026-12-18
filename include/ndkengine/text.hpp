#pragma once
#include "graphics.hpp"
#include <string_view>
namespace ndke {
// Optional platform text service; engine geometry and composition remain C++.
class TextService {
public:
 virtual ~TextService()=default;
 virtual bool draw(Graphics&,Rect,std::string_view,int pixels,bool centered,Pixel) noexcept=0;
 virtual void clear() noexcept=0;
};
}
