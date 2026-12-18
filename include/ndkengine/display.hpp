#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
namespace ndke {
// Density is independent of viewport size. Only horizontal layout stretches.
struct DisplayMetrics {
 float density=1, font_scale=1;
 static DisplayMetrics from_dpi(int dpi,float font=1) noexcept {
  return {dpi>0&&dpi<1000?dpi/160.f:1.f,std::isfinite(font)?std::clamp(font,.5f,3.f):1.f};
 }
 int dp(float n)const noexcept {return int(std::lround(std::clamp(n,-100000.f,100000.f)*density));}
 int sp(float n)const noexcept {return int(std::lround(std::clamp(n,-10000.f,10000.f)*density*font_scale));}
};
struct AdaptiveLayout {
 DisplayMetrics metrics{}; int width=360,height=640,scroll=0;
 int logical_width()const noexcept {return std::max(1,int(width/metrics.density));}
 int max_scroll(int content=646)const noexcept {return std::max(0,metrics.dp(content)-height);}
 int x(int design)const noexcept {int margin=std::min(metrics.dp(12),width/4);return margin+int(std::lround(double(design-12)*(width-2*margin)/336.));}
 int y(int design)const noexcept {return metrics.dp(design)-scroll;}
 // Fixed-size items in a responsive grid; count changes, not item size.
 int columns(int available,int item_dp,int gap_dp,int maximum) const noexcept {
  if(maximum<1||item_dp<1||gap_dp<0)return 1;
  int item=std::max(1,metrics.dp(item_dp)),gap=metrics.dp(gap_dp);
  return std::clamp((std::max(0,available)+gap)/(item+gap),1,maximum);
 }
};
// Strict UTF-8 decoding, replacement for malformed sequences, supplementary pairs.
inline std::u16string utf16(std::string_view s){
 std::u16string out;out.reserve(s.size());
 for(std::size_t i=0;i<s.size();){unsigned a=static_cast<unsigned char>(s[i++]),v=a,n=0,min=0;
  if(a>=0xC2&&a<=0xDF){v=a&31;n=1;min=0x80;}else if(a>=0xE0&&a<=0xEF){v=a&15;n=2;min=0x800;}else if(a>=0xF0&&a<=0xF4){v=a&7;n=3;min=0x10000;}else if(a>=0x80){out.push_back(0xFFFD);continue;}
  bool ok=true;for(unsigned k=0;k<n;++k){if(i>=s.size()||(static_cast<unsigned char>(s[i])&0xC0)!=0x80){ok=false;break;}v=(v<<6)|(static_cast<unsigned char>(s[i++])&63);}
  if(!ok||v<min||v>0x10FFFF||(v>=0xD800&&v<=0xDFFF)){out.push_back(0xFFFD);continue;}
  if(v<=0xFFFF)out.push_back(char16_t(v));else{v-=0x10000;out.push_back(char16_t(0xD800+(v>>10)));out.push_back(char16_t(0xDC00+(v&1023)));}
 }return out;
}
}
