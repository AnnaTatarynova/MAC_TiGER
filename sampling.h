#pragma once
#include "parameters.h"
#include "polynomial.h"
#include <openssl/evp.h>
#include <memory>
#include <stdexcept>
#include <algorithm>
using Seed = std::array<unsigned char,32>;

// Library boundary: expand a public test seed with OpenSSL SHAKE256.
template<std::size_t N>
auto expand(const Seed& seed) {
    std::array<unsigned char,3*N> bytes{};
    std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)>
        ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
    if (!ctx || EVP_DigestInit_ex(ctx.get(), EVP_shake256(), nullptr)!=1 ||
        EVP_DigestUpdate(ctx.get(),seed.data(),seed.size())!=1 ||
        EVP_DigestFinalXOF(ctx.get(),bytes.data(),bytes.size())!=1)
        throw std::runtime_error("SHAKE256 failed");
    return bytes;
}

// Educational mapping from bytes to a fixed-weight polynomial.
template<std::size_t N>
Poly<N> sample(std::size_t h, const Seed& seed) {
    static_assert(N>0 && N<=65536);
    if (h>N) throw std::invalid_argument("h exceeds n");
    const auto bytes=expand<N>(seed);
    std::size_t pos=0;
    Poly<N> a{};
    // Insert one signed coefficient at each step, moving an old one if needed.
    for (std::size_t i=N-h; i<N; ++i) {
        const auto bound=i+1;
        const auto limit=65536-(65536%bound);
        std::size_t x;
        do {
            if (pos+3>bytes.size()) throw std::runtime_error("test stream exhausted");
            x=bytes[pos]+256u*bytes[pos+1];
            pos+=2;
        } while(x>=limit);
        const auto j=x%bound;
        a[i]=a[j];
        a[j]=(bytes[pos++]&1)?1:255;
    }
    return a;
}
