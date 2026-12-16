#include "kat_profile.h"
#include <fstream>
using packing::Bytes;
// Test-only AES-256 CTR_DRBG without derivation function.
struct Generator{
    Bytes state=Bytes(48);
    Bytes blocks(int n){
        Bytes input(n),out(n+16);
        for(int i=0;i<n;i+=16){
            for(int j=47;j>=32;--j)if(++state[j])break;
            std::copy(state.begin()+32,state.end(),input.begin()+i);
        }
        int size=0;
        std::unique_ptr<EVP_CIPHER_CTX,decltype(&EVP_CIPHER_CTX_free)> ctx(EVP_CIPHER_CTX_new(),EVP_CIPHER_CTX_free);
        if(!ctx || !EVP_EncryptInit_ex(ctx.get(),EVP_aes_256_ecb(),nullptr,state.data(),nullptr)
           || !EVP_EncryptUpdate(ctx.get(),out.data(),&size,input.data(),n)||size!=n)throw std::runtime_error("AES");
        out.resize(n);return out;
    }
    explicit Generator(const Bytes& seed){
        if(seed.size()!=48)throw std::invalid_argument("seed");
        state=blocks(48);
        for(int i=0;i<48;++i)state[i]^=seed[i];
    }
    Bytes get(int n){auto b=blocks(n);state=blocks(48);return b;}
};
Bytes hex(const std::string& x){
    Bytes v;
    for(size_t i=0;i<x.size();i+=2)v.push_back(std::stoi(x.substr(i,2),nullptr,16));
    return v;
}
template<int N> bool runkat(Parameters p){
    round1::Profile<N> model(p);
    std::ifstream in("KAT/"+std::to_string(p.level)+".rsp");
    int count=0,score[6]={};
    std::string label,eq,val;
    while(in>>label){
        if(label!="count")continue;
        in>>eq>>val;
        if(std::stoi(val)!=count)throw std::runtime_error("index");
        Bytes f[5];int j=0;
        for(auto name:{"seed","pk","sk","ct","ss"}){
            if(!(in>>label>>eq>>val)||label!=name)throw std::runtime_error("format");
            f[j++]=hex(val);
        }
        Generator g(f[0]);
        auto a=g.get(32);auto s=g.get(32);auto u=g.get(p.d/8);auto m=g.get(p.d/8);
        auto k=model.keys(a,s,u);
        auto c=model.encrypt(k.pk,m);
        score[0]+=k.pk==f[1];score[1]+=k.sk==f[2];score[2]+=c==f[3];
        score[3]+=model.secret(c,m)==f[4];
        score[4]+=model.decrypt(f[2],f[3])==m;
        score[5]+=model.decaps({f[1],f[2]},f[3])==f[4];
        ++count;
    }
    std::cout<<p.level<<" count="<<count<<" pk sk ct ss delta decaps:";
    for(int x:score)std::cout<<" "<<x;
    std::cout<<std::endl;
    return count==100 && *std::min_element(score,score+6)==100;
}
int main(){
    bool ok=true;
    for(auto p:parameters)ok&=p.n==512?runkat<512>(p):runkat<1024>(p);
    return !ok;
}
