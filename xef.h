#pragma once
#include <vector>
#include <stdexcept>
#include <numeric>
namespace xe {
using Bits=std::vector<int>;
struct Code {
    int d, f;
    Bits lengths;
    explicit Code(int size):d(size),f(size==128?3:5),
        lengths(size==128?Bits{11,13,15,16,17,19}:Bits{16,16,17,19,21,23,25,29,31,37}) {
        if(d!=128 && d!=256) throw std::invalid_argument("message length");
    }
    int end() const {return d+std::accumulate(lengths.begin(),lengths.end(),0);}
    void validate(const Bits& a,int n) const {
        if(int(a.size())!=n) throw std::invalid_argument("length");
        for(int v:a) if(v!=0 && v!=1) throw std::invalid_argument("bit");
    }
    int slot(int r,int i) const {
        if(f==5 && r==0) return i/16;
        return i%lengths[r];
    }
    Bits encode(const Bits& msg) const {
        validate(msg,d);
        Bits word=msg;
        word.resize(2*d,0);
        int start=d;
        for(int r=0;r<2*f;++r) {
            for(int i=0;i<d;++i) word[start+slot(r,i)] ^= msg[i];
            start+=lengths[r];
        }
        return word;
    }
    Bits decode(const Bits& word) const {
        validate(word,2*d);
        Bits msg(word.begin(),word.begin()+d);
        const auto predicted=encode(msg);
        for(int i=0;i<d;++i) {
            int start=d, votes=0;
            for(int r=0;r<2*f;++r) {
                int k=start+slot(r,i);
                votes+=predicted[k]^word[k];
                start+=lengths[r];
            }
            if(votes>f) msg[i]^=1;
        }
        return msg;
    }
};
}
