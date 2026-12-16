#pragma once
#include "sampling.h"
#include "rounding.h"
#include "packing.h"
#include <openssl/rand.h>
namespace kg {
using packing::Bytes;
struct Pair { Bytes pk, sk; };
inline void randomize(Bytes& v) {
    if(RAND_bytes(v.data(),int(v.size()))!=1) throw std::runtime_error("RAND_bytes");
}
inline Seed random_seed(){
    Seed a{};
    if(RAND_bytes(a.data(),int(a.size()))!=1) throw std::runtime_error("RAND_bytes");
    return a;
}
template<std::size_t N>
Poly<N> public_poly(const Seed& seed){
    // Educational assumption: one SHAKE output byte per Z_256 coefficient.
    auto stream=expand<N>(seed);
    Poly<N> a{};
    std::copy_n(stream.begin(),N,a.begin());
    return a;
}
template<std::size_t N>
Pair derive(const Parameters& p,const Seed& sa,const Seed& ss,const Bytes& u){
    if(p.n!=int(N)||p.q!=256||int(u.size())!=p.d/8) throw std::invalid_argument("parameters");
    auto s=sample<N>(p.hs,ss);
    auto product=multiply(public_poly<N>(sa),s);
    Bytes b;
    for(auto x:product) b.push_back(compress(x,p.p));
    auto packed=packing::pack(b,bits(p.p));
    Pair k{Bytes(sa.begin(),sa.end()),Bytes(s.begin(),s.end())};
    k.pk.insert(k.pk.end(),packed.begin(),packed.end());
    k.sk.insert(k.sk.end(),u.begin(),u.end());
    return k;
}
template<std::size_t N>
Pair keygen(const Parameters& p){
    Bytes u(p.d/8);
    randomize(u);
    return derive<N>(p,random_seed(),random_seed(),u);
}
}
