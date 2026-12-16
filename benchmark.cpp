#include "kat_profile.h"
#include <chrono>
#include <fstream>
using Clock=std::chrono::steady_clock;
using packing::Bytes;
double us(Clock::time_point a,Clock::time_point b){
    return std::chrono::duration<double,std::micro>(b-a).count();
}
template<int N>
void measure(Parameters p,int i,std::ostream& out){
    round1::Profile<N> alg(p);
    const auto t0=Clock::now();
    Bytes a(32),s(32),u(p.d/8);
    kg::randomize(a);kg::randomize(s);kg::randomize(u);
    auto keys=alg.keys(a,s,u);
    const auto t1=Clock::now();
    Bytes msg(p.d/8);
    kg::randomize(msg);
    auto ct=alg.encrypt(keys.pk,msg);
    auto key=alg.secret(ct,msg);
    const auto t2=Clock::now();
    auto recovered=alg.decaps(keys,ct);
    const auto t3=Clock::now();
    if(key!=recovered)throw std::runtime_error("secret mismatch");
    if(i>0)out<<"TiGER"<<p.level<<","<<i<<","<<us(t0,t1)<<","<<us(t1,t2)<<","<<us(t2,t3)<<"\n";
}
int main(){
    std::ofstream out("timings.csv");
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out.precision(12);
    out<<"Algorithm,Trial,KeyGen,Encaps,Decaps\n";
    for(int i=-4;i<=100;++i)for(int j=0;j<3;++j){
        auto p=parameters[(i+6+j)%3];
        if(p.n==512)measure<512>(p,i,out);else measure<1024>(p,i,out);
    }
    out.close();
}
