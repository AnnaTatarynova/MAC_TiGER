#pragma once
#include "parameters.h"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <vector>

// TiGER q = 256. Halfway values round upward, then wrap modulo m.
inline int compress(int x,int m) {
    if ((m!=128 && m!=64 && m!=4) || x<0 || x>=256)
        throw std::invalid_argument("invalid input");
    return ((x*m+128)/256)%m;
}
inline int restore(int y,int m) {
    if ((m!=128 && m!=64 && m!=4) || y<0 || y>=m)
        throw std::invalid_argument("invalid code");
    return y*(256/m);
}
inline int distance256(int x,int y) {
    int d=std::abs(x-y);
    return std::min(d,256-d);
}
