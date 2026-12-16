#pragma once
#include <cstdint>
#include <vector>
#include <stdexcept>
namespace packing {
using Bytes=std::vector<std::uint8_t>;
inline void check_width(unsigned w) {
    if(w!=1 && w!=2 && w!=6 && w!=7) throw std::invalid_argument("width");
}
// First coefficient occupies the lowest bits of the first byte.
inline Bytes pack(const Bytes& values,unsigned w) {
    check_width(w);
    Bytes out;
    unsigned buffer=0, used=0;
    for(unsigned x:values) {
        if(x>=(1u<<w)) throw std::invalid_argument("coefficient");
        buffer |= x<<used;
        used+=w;
        if(used>=8) {
            out.push_back(buffer & 255u);
            buffer>>=8;
            used-=8;
        }
    }
    if(used) out.push_back(buffer);
    return out;
}
inline Bytes unpack(const Bytes& data,unsigned w,std::size_t count) {
    check_width(w);
    if(data.size()!=count/8*w+(count%8*w+7)/8) throw std::invalid_argument("length");
    Bytes out;
    unsigned buffer=0, used=0;
    for(unsigned byte:data) {
        buffer |= byte<<used;
        used+=8;
        while(used>=w && out.size()<count) {
            out.push_back(buffer & ((1u<<w)-1));
            buffer>>=w;
            used-=w;
        }
    }
    if(buffer) throw std::invalid_argument("padding");
    return out;
}
}
