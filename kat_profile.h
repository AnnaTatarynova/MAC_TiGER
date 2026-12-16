#pragma once
#include "kem.h"
namespace round1 {
using packing::Bytes;
inline Bytes shake(const Bytes& data,int n){
    Bytes y(n);
    std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(EVP_MD_CTX_new(),EVP_MD_CTX_free);
    if(!ctx || EVP_DigestInit_ex(ctx.get(),EVP_shake256(),nullptr)!=1 ||
       EVP_DigestUpdate(ctx.get(),data.data(),data.size())!=1 ||
       EVP_DigestFinalXOF(ctx.get(),y.data(),y.size())!=1) throw std::runtime_error("SHAKE");
    return y;
}
#ifdef TIGER_SPARSE
inline constexpr bool use_sparse=true;
#else
inline constexpr bool use_sparse=false;
#endif
template<int N,bool fast=use_sparse> struct Profile{
    static Poly<N> multiply(const Poly<N>& a,const Poly<N>& b){
        if constexpr (!fast) return ::multiply(a,b);
        Poly<N> out{};
        for(int i=0;i<N;++i){
            if(!b[i]) continue;
            // The second operand must be ternary, with -1 represented by 255.
            if(b[i]!=1 && b[i]!=255)throw std::invalid_argument("non-ternary");
            int sign=b[i]==1?1:-1;
            for(int j=0;j<N-i;++j)out[i+j]+=sign*a[j];
            for(int j=N-i;j<N;++j)out[i+j-N]-=sign*a[j];
        }
        return out;
    }
    Parameters p;
    explicit Profile(Parameters q):p(q){
        if(N!=p.n)throw std::invalid_argument("dimension");
        p.pk=N+32;p.ct=2*N;
        if(p.level==128)p.hr=160;
        if(p.level==256){p.hr=164;p.he=610;p.k2=8;}
    }
    Poly<N> sparse(Bytes input,int weight)const{
        Poly<N> x{};
        int remaining=weight;
        while(remaining){
            input=shake(input,weight*(weight==610?10:4));
            size_t pos=0;
            while(remaining && pos+3<input.size()){
                auto index=(256*input[pos]+input[pos+1])%N;
                pos+=2;
                if(x[index])continue;
                x[index]=(input[pos++]&2)?1:255;
                --remaining;
            }
        }
        return x;
    }
    int quant(int v,int m)const{int h=256/m; return ((v+h/2)/h*h)%256;}
    kg::Pair keys(const Bytes& a,const Bytes& seed,const Bytes& u)const{
        if(a.size()!=32||seed.size()!=32||int(u.size())!=p.d/8)throw std::invalid_argument("seed");
        auto s=sparse(seed,p.hs);
        Poly<N> pub{};
        auto v=shake(a,N);
        std::copy(v.begin(),v.end(),pub.begin());
        kg::Pair k{a,Bytes(s.begin(),s.end())};
        k.sk.insert(k.sk.end(),u.begin(),u.end());
        for(int z:multiply(pub,s))k.pk.push_back(quant(z,p.p));
        return k;
    }
    Bytes encrypt(const Bytes& pk,const Bytes& m)const{
        if(int(pk.size())!=p.pk||int(m.size())!=p.d/8)throw std::invalid_argument("pk/message");
        Poly<N> a{},b{};
        auto v=shake(Bytes(pk.begin(),pk.begin()+32),N);
        std::copy(v.begin(),v.end(),a.begin());
        std::copy(pk.begin()+32,pk.end(),b.begin());
        auto digest=kem::H(m);
        Bytes w(digest.begin(),digest.end());
        auto r=sparse(w,p.hr);
        ++w.back();
        auto e=sparse(w,p.he);
        auto raw=packing::unpack(m,1,p.d);
        auto signal=d2::embed(xe::Code(p.d).encode(xe::Bits(raw.begin(),raw.end())));
        auto x=multiply(a,r),y=multiply(b,r);
        Bytes c(2*N);
        // First-round KAT profile: second component has no residual e2 term.
        for(int i=0;i<N;++i){
            c[i]=quant(x[i]+e[i],p.k1);
            c[N+i]=quant(y[i]+signal[i],p.k2);
        }
        return c;
    }
    Bytes decrypt(const Bytes& sk,const Bytes& c)const{
        if(int(sk.size())!=p.sk||int(c.size())!=2*N)throw std::invalid_argument("sk/ct");
        Poly<N> s{},x{};
        std::copy_n(sk.begin(),N,s.begin());std::copy_n(c.begin(),N,x.begin());
        auto z=multiply(x,s);
        d2::Coefficients diff(N);
        for(int i=0;i<N;++i)diff[i]=(256+c[N+i]-z[i])%256;
        auto bits=xe::Code(p.d).decode(d2::recover(diff));
        return packing::pack(Bytes(bits.begin(),bits.end()),1);
    }
    Bytes secret(const Bytes& c,const Bytes& m)const{
        auto out=kem::G(c,m);out.resize(p.d/8);return out;
    }
    Bytes decaps(const kg::Pair& k,const Bytes& c)const{
        auto m=decrypt(k.sk,c);
        auto other=encrypt(k.pk,m);
        if(CRYPTO_memcmp(other.data(),c.data(),c.size()))std::copy(k.sk.begin()+N,k.sk.end(),m.begin());
        return secret(c,m);
    }
};
}
