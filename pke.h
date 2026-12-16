#pragma once
#include "keygen.h"
#include "d2.h"
namespace pke {
using packing::Bytes;
// Model convention: add 1 or 2 to a little-endian 256-bit value.
inline Seed offset(Seed w,unsigned carry){
    for(auto& x:w){carry+=x; x=carry&255; carry>>=8;}
    return w;
}
template<std::size_t N>
Poly<N> lift(const Bytes& b,int m){
    auto v=packing::unpack(b,bits(m),N);
    Poly<N> a{};
    for(std::size_t i=0;i<N;++i)a[i]=restore(v[i],m);
    return a;
}
template<std::size_t N>
Bytes encrypt(const Parameters& p,const Bytes& pk,const Bytes& msg,const Seed& w){
    if(int(N)!=p.n || int(pk.size())!=p.pk || int(msg.size())!=p.d/8)
        throw std::invalid_argument("encryption length");
    Seed sa{};
    std::copy_n(pk.begin(),32,sa.begin());
    auto a=kg::public_poly<N>(sa);
    auto b=lift<N>(Bytes(pk.begin()+32,pk.end()),p.p);
    auto r=sample<N>(p.hr,w);
    auto e1=sample<N>(p.he,offset(w,1));
    auto e2=sample<N>(p.he,offset(w,2));
    auto raw=packing::unpack(msg,1,p.d);
    auto signal=d2::embed(xe::Code(p.d).encode(xe::Bits(raw.begin(),raw.end())));
    auto ar=multiply(a,r), br=multiply(b,r);
    Bytes x(N),y(N);
    for(std::size_t i=0;i<N;++i){
        x[i]=compress((ar[i]+e1[i])%256,p.k1);
        y[i]=compress((br[i]+e2[i]+signal[i])%256,p.k2);
    }
    auto ct=packing::pack(x,bits(p.k1));
    auto tail=packing::pack(y,bits(p.k2));
    ct.insert(ct.end(),tail.begin(),tail.end());
    return ct;
}
template<std::size_t N>
Bytes decrypt(const Parameters& p,const Bytes& sk,const Bytes& ct){
    if(int(N)!=p.n || int(sk.size())!=p.sk || int(ct.size())!=p.ct)
        throw std::invalid_argument("decryption length");
    Poly<N> s{};
    std::copy_n(sk.begin(),N,s.begin());
    auto split=ct.begin()+N*bits(p.k1)/8;
    auto x=lift<N>(Bytes(ct.begin(),split),p.k1);
    auto y=lift<N>(Bytes(split,ct.end()),p.k2);
    auto xs=multiply(x,s);
    d2::Coefficients residual(N);
    for(std::size_t i=0;i<N;++i) residual[i]=(256+y[i]-xs[i])%256;
    auto decoded=xe::Code(p.d).decode(d2::recover(residual));
    return packing::pack(Bytes(decoded.begin(),decoded.end()),1);
}
}
