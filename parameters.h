#pragma once
#include <iostream>
struct Parameters {
    int level, n, q, p, k1, k2, hs, hr, he, d, f;
    int pk, sk, ct; // Expected bytes, Table 2
};
inline constexpr Parameters parameters[] = {
    {128, 512,256,128, 64,64,160,128,32,128,3, 480,528,768},
    {192,1024,256, 64, 64, 4, 84, 84,84,256,5, 800,1056,1024},
    {256,1024,256,128,128, 4,198,198,32,256,5, 928,1056,1152}
};
inline int bits(int m) {
    int count = 0;
    while (m > 1) { m /= 2; ++count; }
    return count; // log2 for powers of two
}
inline bool check_sizes(const Parameters& a) {
    const int pk = 32 + a.n * bits(a.p) / 8;
    const int sk = a.n + a.d / 8;
    const int ct = a.n * (bits(a.k1) + bits(a.k2)) / 8;
    const bool pass = pk == a.pk && sk == a.sk && ct == a.ct;
    std::cout << "TiGER" << a.level << " pk=" << pk << " sk=" << sk
              << " ct=" << ct << (pass ? " PASS" : " FAIL") << std::endl;
    return pass;
}
