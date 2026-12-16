#pragma once
#include "xef.h"
#include <algorithm>
#include <cstdlib>
namespace d2 {
inline int dist(int a,int b) {
    if(a<0 || a>255 || b<0 || b>255) throw std::invalid_argument("coefficient");
    int delta=std::abs(a-b);
    return std::min(delta,256-delta);
}
inline int decide(int a,int b) {
    // Educational convention: ties return zero.
    return dist(a,128)+dist(b,128)<dist(a,0)+dist(b,0);
}
using Coefficients=std::vector<int>;
inline Coefficients embed(const xe::Bits& word) {
    Coefficients out(2*word.size());
    for(std::size_t i=0;i<word.size();++i) {
        if(word[i]!=0 && word[i]!=1) throw std::invalid_argument("bit");
        out[i]=out[i+word.size()]=128*word[i];
    }
    return out;
}
inline xe::Bits recover(const Coefficients& a) {
    if(a.size()%2) throw std::invalid_argument("odd length");
    xe::Bits word(a.size()/2);
    for(std::size_t i=0;i<word.size();++i) word[i]=decide(a[i],a[i+word.size()]);
    return word;
}
}
