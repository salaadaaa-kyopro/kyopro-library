#include <bits/stdc++.h>

namespace fast_lpf {
inline const Wheel& wheel() {static const Wheel w;return w;}
// Segmented Eratosthenes LPF, wheel mod 210.
// Descending primes allow unconditional writes; smallest prime wins.
template<unsigned SegmentLog=15, bool Reverse=true>
std::vector<int> get_lpf_segmented(int n) {
    static_assert(SegmentLog>=10 && SegmentLog<=24);
    if(n<0) throw std::invalid_argument("negative n");
    std::vector<int> out(size_t(n)+1);
    if(n<2) return out;
    const auto& w=wheel();
    constexpr uint32_t S=1u<<SegmentLog;
    int root=int(std::sqrt(double(n)));
    while(int64_t(root+1)*(root+1)<=n) ++root;
    while(int64_t(root)*root>n) --root;
    std::vector<bool> small(root+1,true);
    struct State {uint32_t next,square,p,phase;std::array<uint32_t,48> step;};
    std::vector<State> states;
    for(int p=2;p<=root;++p) if(small[p]) {
        if(p<=root/p) for(int j=p*p;j<=root;j+=p) small[j]=false;
        if(p<11) continue;
        State s{}; s.p=p;s.next=s.square=uint32_t(p)*p;s.phase=w.rank[p%210];
        for(int i=0;i<48;++i) s.step[i]=uint32_t(p)*w.gap[i];
        states.push_back(s);
    }
    std::array<uint16_t,420> pattern{};
    for(int i=0;i<420;++i) pattern[i]=w.base[i%210];
    std::vector<uint16_t> a(std::min<uint64_t>(S,uint64_t(n)+1));
    size_t active=0;
    for(uint32_t lo=0,N=uint32_t(n)+1;lo<N;) {
        uint32_t len=std::min(S,N-lo),hi=lo+len;
        uint32_t j=0,off=lo%210;
        for(;j+210<=len;j+=210) std::memcpy(a.data()+j,pattern.data()+off,420);
        if(j<len) std::memcpy(a.data()+j,pattern.data()+off,2*(len-j));
        while(active<states.size() && states[active].square<hi) ++active;
        for(size_t i=0;i<active;++i) {
            auto& s=states[Reverse ? active-1-i : i];
            uint32_t pos=s.next-lo,phase=s.phase;
            uint16_t p=uint16_t(s.p);
            while(pos<len) {
                if constexpr (Reverse) a[pos]=p;
                else if(!a[pos]) a[pos]=p;
                pos+=s.step[phase];
                if(++phase==48) phase=0;
            }
            s.next=lo+pos;s.phase=phase;
        }
        for(uint32_t i=0;i<len;++i) out[lo+i]=a[i]?a[i]:int(lo+i);
        lo=hi;
    }
    out[0]=out[1]=0;
    return out;
}
} // namespace fast_lpf
