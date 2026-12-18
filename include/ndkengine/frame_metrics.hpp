#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
namespace ndke {
// Fixed-size diagnostic history; no allocation or background sampling.
struct FrameSample {
 std::uint64_t acquire_us{}, draw_us{}, post_us{}, total_us{};
 double damage_percent{};
};
class FrameMetrics {
 std::array<FrameSample,120> samples_{};
 std::size_t next_{}, size_{};
 std::uint64_t count_{};
public:
 void add(FrameSample s) noexcept { samples_[next_]=s; next_=(next_+1)%samples_.size(); size_=std::min(size_+1,samples_.size()); ++count_; }
 std::size_t size() const noexcept {return size_;}
 std::uint64_t count() const noexcept {return count_;}
 FrameSample last() const noexcept {return size_?samples_[(next_+samples_.size()-1)%samples_.size()]:FrameSample{};}
 struct Summary {double mean_us{};std::uint64_t min_us{},max_us{},p95_us{};};
 Summary summary() const noexcept {
  if(!size_)return {};
  std::array<std::uint64_t,120> values{}; double sum=0;
  for(std::size_t i=0;i<size_;++i){values[i]=samples_[i].total_us;sum+=double(values[i]);}
  std::sort(values.begin(),values.begin()+size_);
  return {sum/size_,values[0],values[size_-1],values[(95*size_+99)/100-1]};
 }
};
inline double damage_percent(int w,int h,int full_w,int full_h) noexcept {
 if(w<=0||h<=0||full_w<=0||full_h<=0)return 0;
 return 100.*(double(std::min(w,full_w))/full_w)*(double(std::min(h,full_h))/full_h);
}
}
