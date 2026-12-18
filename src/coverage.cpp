#include "ndkengine/graphics.hpp"
#include <algorithm>
#if !defined(__aarch64__) || !defined(__ARM_NEON)
#error "NDKEngine requires ARMv8-A NEON"
#endif
#include <arm_neon.h>
namespace ndke {
Pixel blend(Pixel paper,Pixel ink,unsigned weight) noexcept {
    weight=std::min(weight,16u);Pixel out=0;
    for(unsigned shift=0;shift<32;shift+=8)out|=((((paper>>shift)&255u)*(16-weight)+((ink>>shift)&255u)*weight+8)/16)<<shift;
    return out;
}
void compose_coverage(Pixel* dst,const std::uint8_t* mask,std::size_t count,Pixel ink) noexcept {
    // Eight RGBA pixels per NEON iteration; no overread on vector tails.
    const uint8x8_t sixteen=vdup_n_u8(16);
    while(count>=8){
        auto w=vmin_u8(vld1_u8(mask),sixteen),iw=vsub_u8(sixteen,w);
        auto v=vld4_u8(reinterpret_cast<const std::uint8_t*>(dst));
        for(unsigned c=0;c<4;++c){
            auto a=vmull_u8(v.val[c],iw);
            a=vmlal_u8(a,w,vdup_n_u8(static_cast<std::uint8_t>(ink>>(8*c))));
            v.val[c]=vrshrn_n_u16(a,4);
        }
        vst4_u8(reinterpret_cast<std::uint8_t*>(dst),v);dst+=8;mask+=8;count-=8;
    }
    while(count--){*dst=blend(*dst,ink,*mask++);++dst;}
}
}
