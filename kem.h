#pragma once
#include "pke.h"
#include <openssl/crypto.h>
namespace kem {
using packing::Bytes;
struct Capsule {Bytes ct,key;};
// Model choices for the abstract functions in section 3.3.
inline Seed H(const Bytes& m){
    Seed h{};
    unsigned n=0;
    if(EVP_Digest(m.data(),m.size(),h.data(),&n,EVP_sha3_256(),nullptr)!=1 || n!=32)
        throw std::runtime_error("SHA3-256");
    return h;
}
inline Bytes G(const Bytes& ct,const Bytes& m){
    Bytes key(32);
    std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
    if(!ctx || EVP_DigestInit_ex(ctx.get(),EVP_shake256(),nullptr)!=1 ||
       EVP_DigestUpdate(ctx.get(),ct.data(),ct.size())!=1 ||
       EVP_DigestUpdate(ctx.get(),m.data(),m.size())!=1 ||
       EVP_DigestFinalXOF(ctx.get(),key.data(),key.size())!=1)
        throw std::runtime_error("SHAKE256");
    return key;
}
template<std::size_t N>
Capsule encaps(const Parameters& p,const Bytes& pk){
    Bytes delta(p.d/8);
    kg::randomize(delta);
    auto c=pke::encrypt<N>(p,pk,delta,H(delta));
    return {c,G(c,delta)};
}
template<std::size_t N>
Bytes decaps(const Parameters& p,const Bytes& pk,const Bytes& sk,const Bytes& c){
    auto delta=pke::decrypt<N>(p,sk,c);
    auto expected=pke::encrypt<N>(p,pk,delta,H(delta));
    if(c.size()!=expected.size()) throw std::invalid_argument("length");
    unsigned mask=0u-unsigned(CRYPTO_memcmp(c.data(),expected.data(),c.size())!=0);
    for(std::size_t i=0;i<delta.size();++i)
        delta[i]=(delta[i]&~mask)|(sk[N+i]&mask);
    return G(c,delta);
}
}
