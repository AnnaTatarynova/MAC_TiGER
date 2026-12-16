#include "kat_profile.h"
#include <chrono>
#include <fstream>
#include <openssl/core_names.h>
#include <string>
using packing::Bytes;
using Timer=std::chrono::steady_clock;
using Context=std::unique_ptr<EVP_PKEY_CTX,decltype(&EVP_PKEY_CTX_free)>;
using Key=std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)>;
void check(bool pass){if(!pass)throw std::runtime_error("KEM check failed. Verify OpenSSL 3.5+ with ML-KEM.");}
struct Row {
    std::string name;
    size_t pk,sk,ct,ss;
    Timer::time_point t0,t1,t2,t3;
    void save(std::ostream& f,int level,int i)const{
        if(i<1)return;
        f<<level<<','<<name<<','<<i<<','<<pk<<','<<sk<<','<<ct<<','<<ss;
        for(auto d:{t1-t0,t2-t1,t3-t2})f<<','<<std::chrono::duration<double,std::micro>(d).count();
        f<<'\n';
    }
};
template<int N,bool fast> Row tiger(Parameters p,int trial){
    round1::Profile<N,fast> alg(p);
    Row row{};row.name=fast?"Sparse":"Base";
    row.t0=Timer::now();
    Bytes a(32),s(32),u(p.d/8);
    kg::randomize(a);kg::randomize(s);kg::randomize(u);
    auto pair=alg.keys(a,s,u);
    row.t1=Timer::now();
    Bytes delta(p.d/8);kg::randomize(delta);
    auto c=alg.encrypt(pair.pk,delta);
    auto key=alg.secret(c,delta);
    row.t2=Timer::now();
    auto recovered=alg.decaps(pair,c);
    row.t3=Timer::now();
    check(key==recovered);
    row.pk=pair.pk.size();row.sk=pair.sk.size();row.ct=c.size();row.ss=key.size();
    if(trial<=0){
        c.at((trial+5)*31)^=1;
        auto fallback=alg.decaps(pair,c);
        check(fallback==alg.secret(c,u) && fallback!=key);
        c.pop_back();
        try{alg.decaps(pair,c);check(false);}catch(const std::invalid_argument&){}
    }
    return row;
}
// Standalone comparator via public OpenSSL EVP API. No ML-KEM code in TiGER.
Row ml(int level){
    Row row{};row.name=level==128?"ML-KEM-512":level==192?"ML-KEM-768":"ML-KEM-1024";
    row.t0=Timer::now();
    Context gen(EVP_PKEY_CTX_new_from_name(nullptr,row.name.c_str(),nullptr),EVP_PKEY_CTX_free);
    check(gen && EVP_PKEY_keygen_init(gen.get())>0);
    EVP_PKEY* raw=nullptr;check(EVP_PKEY_generate(gen.get(),&raw)>0);
    Key pair(raw,EVP_PKEY_free);
    row.t1=Timer::now();
    Context enc(EVP_PKEY_CTX_new(pair.get(),nullptr),EVP_PKEY_CTX_free);
    check(enc && EVP_PKEY_encapsulate_init(enc.get(),nullptr)>0);
    check(EVP_PKEY_encapsulate(enc.get(),nullptr,&row.ct,nullptr,&row.ss)>0);
    Bytes c(row.ct),key(row.ss);
    check(EVP_PKEY_encapsulate(enc.get(),c.data(),&row.ct,key.data(),&row.ss)>0);
    row.t2=Timer::now();
    Context dec(EVP_PKEY_CTX_new(pair.get(),nullptr),EVP_PKEY_CTX_free);
    check(dec && EVP_PKEY_decapsulate_init(dec.get(),nullptr)>0);
    size_t len=row.ss;Bytes recovered(len);
    check(EVP_PKEY_decapsulate(dec.get(),recovered.data(),&len,c.data(),row.ct)>0);
    row.t3=Timer::now();
    check(key==recovered && len==row.ss);
    check(EVP_PKEY_get_octet_string_param(pair.get(),OSSL_PKEY_PARAM_PUB_KEY,nullptr,0,&row.pk)>0);
    check(EVP_PKEY_get_octet_string_param(pair.get(),OSSL_PKEY_PARAM_PRIV_KEY,nullptr,0,&row.sk)>0);
    return row;
}
int main(){
    std::cout<<OpenSSL_version(OPENSSL_VERSION)<<std::endl;
    std::ofstream out("raw.csv");
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out.precision(12);
    out<<"Level,Variant,Trial,PK,SK,CT,SS,KeyGen,Encaps,Decaps\n";
    for(int i=-4;i<=100;++i)for(int j=0;j<3;++j){
        auto p=parameters[(i+6+j)%3];
        for(int k=0;k<3;++k){
            Row r{};
            switch((i+j+k+6)%3){
                case 0:r=p.n==512?tiger<512,false>(p,i):tiger<1024,false>(p,i);break;
                case 1:r=p.n==512?tiger<512,true>(p,i):tiger<1024,true>(p,i);break;
                default:r=ml(p.level);
            }
            r.save(out,p.level,i);
        }
    }
    out.close();std::cout<<"900 measured round trips PASS\n";
}
