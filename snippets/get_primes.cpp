#include <bits/stdc++.h>
using namespace std;

namespace wheel210 {
using u32=uint32_t; using u64=uint64_t;
constexpr int W=210,K=48;
constexpr u64 FULL=(1ULL<<K)-1;
struct Wheel {
    std::array<int,K> r{},gap{};
    std::array<int,W> rank{};
    std::array<std::array<u64,K+7>,K> mask{};
    std::array<std::array<uint8_t,K>,K> carry{};
    int max7=0;
    Wheel() {
        int k=0;
        for(int a=0;a<W;++a){rank[a]=k;if(std::gcd(a,W)==1)r[k++]=a;}
        for(int i=0;i<K;++i)gap[i]=(i==K-1?211:r[i+1])-r[i];
        for(int i=0;i<K;++i){int s=0;for(int j=0;j<7;++j)s+=gap[(i+j)%K];max7=std::max(max7,s);}
        for(int j=0;j<K;++j)for(int i=0;i<K+7;++i){
            int t=i%K,a=r[j]*r[t],b=r[j]*(r[t]+gap[t]);
            mask[j][i]=~(1ULL<<rank[a%W]); carry[j][t]=uint8_t(b/W-a/W);
        }
    }
};
inline const Wheel& wheel(){static const Wheel w;return w;}
inline constexpr std::array<int,14> preprimes={11,13,17,19,23,29,31,37,41,43,47,53,59,61};
// Two primes per periodic table; no huge primorial-sized allocation.
template<int G> const auto& patterns(){
    static const auto v=[](){
        std::array<std::vector<u64>,G> v;
        const auto& w=wheel();
        for(int j=0;j<G;++j){int a=preprimes[2*j],b=preprimes[2*j+1];
            auto& t=v[j];t.resize(a*b,FULL);
            for(int q=0;q<a*b;++q)for(int i=0;i<K;++i){int x=q*W+w.r[i];if(x%a==0||x%b==0)t[q]&=~(1ULL<<i);}
        }return v;
    }();return v;
}
inline void apply_pattern(u64* dst,u64 first,u32 len,const std::vector<u64>& p,bool init){
    u32 period=u32(p.size()),offset=u32(first%period);
    while(len){u32 k=std::min(len,period-offset);const u64* src=p.data()+offset;
        if(init)std::copy_n(src,k,dst);else for(u32 i=0;i<k;++i)dst[i]&=src[i];
        dst+=k;len-=k;offset=0;
    }
}
template<bool Compact> struct State {
    u64 word; u32 p; uint8_t phase,cls; int link;
    std::array<std::conditional_t<Compact,uint16_t,u32>,K+7> step;
};
// Full-cycle unroll (48) and partial-cycle unroll (8).
template<int U,bool C> inline void strike(State<C>& s,u64* bits,u64 base,u64 end,const Wheel& w){
    if(s.word>=end)return;
    // Local offsets fit in 32 bits even when global positions need 64 bits.
    u32 q=u32(s.word-base),lim=u32(end-base);unsigned phase=s.phase;
    const auto* step=s.step.data();const u64* mask=w.mask[s.cls].data();
    if constexpr(U==48){
        if(q<lim && u32(s.p)<lim-q){
            while(phase && q<lim){bits[q]&=mask[phase];q+=step[phase];if(++phase==K)phase=0;}
            while(q<lim && u32(s.p)<lim-q){
                #pragma GCC unroll 48
                for(int j=0;j<K;++j){bits[q]&=mask[j];q+=step[j];}
            }
        }
    }
    if constexpr(U>=8){
        u32 guard=u32((u64(s.p)*w.max7+209)/210);
        while(q<lim && guard<lim-q){
            #pragma GCC unroll 8
            for(int j=0;j<8;++j){bits[q]&=mask[phase+j];q+=step[phase+j];}
            phase+=8;if(phase>=K)phase-=K;
        }
    }
    while(q<lim){bits[q]&=mask[phase];q+=step[phase];if(++phase==K)phase=0;}
    s.word=base+q;s.phase=uint8_t(phase);
}
// SegmentLog is the log2 of the INTEGER interval width, not buffer bytes.
// G: pre-sieve groups (0..7), U: unroll (1,8,48), B: bucket threshold divisor (0 disables), C: compact steps.
// The callback may return void (continue) or bool (false stops enumeration).
template<class F> inline bool emit_prime(F& emit,long long p){
    using R=std::invoke_result_t<F&,long long>;
    static_assert(std::is_same_v<R,void> || std::is_same_v<R,bool>,
                  "prime callback must return void or bool");
    if constexpr(std::is_same_v<R,void>){emit(p);return true;}
    else return emit(p);
}
template<unsigned SegmentLog,int G,int U,int B,bool C,class F>
bool for_each_prime_impl(long long n,u32 root,F& emit){
    static_assert(SegmentLog>=10 && SegmentLog<=24 && G>=0 && G<=7);
    static_assert(U==1 || U==8 || U==48);static_assert(B>=0);
    constexpr u32 SEG=1u<<SegmentLog;
    constexpr int prelast=G==0?7:preprimes[2*G-1];
    const auto& w=wheel();
    for(int p:{2,3,5,7})if(p<=n && !emit_prime(emit,p))return false;
    if(n<11)return true;
    std::vector<bool> small(size_t(root)+1,true);std::vector<State<C>> st;size_t dense=0;
    for(u32 p=2;p<=root;++p)if(small[p]){
        if(p<=root/p)for(u64 j=u64(p)*p;j<=root;j+=p)small[j]=false;
        if(p<=prelast)continue;
        State<C> s{};s.p=p;s.word=u64(p)*p/W;s.phase=s.cls=uint8_t(w.rank[p%W]);s.link=-1;
        for(int i=0;i<K+7;++i){int j=i%K;s.step[i]=(p/W)*w.gap[j]+w.carry[s.cls][j];}
        st.push_back(s);if constexpr(B==0)++dense;else if(u32(p)<=SEG/B)++dense;
    }
    // Next strike is no more than 10*p integers away. Ring cannot alias live buckets.
    u32 ring=1;if constexpr(B!=0)while(ring<=u64(root)*10/SEG+3)ring*=2;
    std::vector<int> heads(ring,-1);
    auto schedule=[&](int i){u32 k=u32(((st[i].word*W)>>SegmentLog)&(ring-1));st[i].link=heads[k];heads[k]=i;};
    std::vector<u64> bits((SEG+W-1)/W+1);size_t da=0,sa=dense;u64 overlap_word=0;
    const u64 N=u64(n)+1;
    for(u64 lo=0,seg=0;lo<N;++seg){
        u64 hi=std::min(lo+SEG,N),base=lo/W,end=(hi+W-1)/W;
        u32 words=u32(end-base);
        bool overlap=lo%W!=0;u64 fresh=base+u32(overlap);u32 count=u32(end-fresh);u64* ptr=bits.data();
        if constexpr(G==0)std::fill_n(ptr+(fresh-base),count,FULL);
        else {const auto& ps=patterns<G>();for(int j=0;j<G;++j)apply_pattern(ptr+(fresh-base),fresh,count,ps[j],j==0);}
        if(overlap)ptr[0]=overlap_word;
        if(lo==0){ptr[0]&=~1ULL;for(int j=0;j<2*G;++j)ptr[0]|=1ULL<<w.rank[preprimes[j]];}
        while(da<dense && st[da].word<end)++da;
        for(size_t i=0;i<da;++i)strike<U>(st[i],ptr,base,end,w);
        if constexpr(B!=0){
            int head=heads[seg&(ring-1)];heads[seg&(ring-1)]=-1;
            while(head!=-1){int next=st[head].link;strike<U>(st[head],ptr,base,end,w);schedule(head);head=next;}
            while(sa<st.size() && st[sa].word<end){strike<U>(st[sa],ptr,base,end,w);schedule(int(sa++));}
        }
        // Save the entire last word before masking the integer interval boundaries.
        overlap_word=ptr[words-1];ptr[0]&=FULL<<w.rank[lo%W];
        if(hi%W)ptr[words-1]&=(1ULL<<w.rank[hi%W])-1;
        u64 x=base*W;
        for(u32 i=0;i<words;++i,x+=W){u64 mask=ptr[i];while(mask){unsigned b=__builtin_ctzll(mask);if(!emit_prime(emit,static_cast<long long>(x+w.r[b])))return false;mask&=mask-1;}}
        lo=hi;
    }return true;
}
// Correct the floating-point square root using integer division (no overflow).
inline u32 integer_sqrt(u64 n){
    u32 r=u32(std::sqrt(static_cast<long double>(n)));
    while(u64(r+1)<=n/u64(r+1))++r;
    while(r && u64(r)>n/r)--r;
    return r;
}
// 10 is the maximum gap of the mod-210 wheel.
inline constexpr u32 compact_root_limit = u32(u64(std::numeric_limits<uint16_t>::max())*W/10);

// Stream primes in ascending order. Returns true on completion, false if
// a bool-returning callback requests early termination. No output allocation.
// The callback is invoked as an lvalue, is not copied, and may throw.
template<unsigned SegmentLog=15,int G=3,int U=8,int B=16,bool C=true,class F>
bool for_each_prime(long long n,F&& emit){
    if(n<2)return true;
    u32 root=integer_sqrt(u64(n));
    if constexpr(C){
        if(root<=compact_root_limit)
            return for_each_prime_impl<SegmentLog,G,U,B,true>(n,root,emit);
    }
    return for_each_prime_impl<SegmentLog,G,U,B,false>(n,root,emit);
}

// Backward-compatible vector-returning interface, built on the same kernel.
template<class Out=long long,unsigned SegmentLog=15,int G=3,int U=8,int B=16,bool C=true>
std::vector<Out> get_primes(long long n){
    static_assert(std::is_integral_v<Out> && sizeof(Out)>=4);
    if(n<2)return {};
    if(u64(n)>u64(std::numeric_limits<Out>::max()))
        throw std::out_of_range("n exceeds the output integer type");
    std::vector<Out> out;
    if(n>=100){
        long double estimate=static_cast<long double>(n)/(std::log(static_cast<long double>(n))-1.1L);
        if(estimate>out.max_size())throw std::length_error("prime output exceeds vector max_size");
        out.reserve(static_cast<size_t>(estimate));
    }
    for_each_prime<SegmentLog,G,U,B,C>(n,[&](long long p){out.emplace_back(static_cast<Out>(p));});
    return out;
}
} // namespace wheel210
vector<long long> get_primes(long long n) {
    return wheel210::get_primes<long long, 15, 7, 8, 2, true>(n);
}
template<class F>
inline bool for_each_prime(long long n, F&& callback) {
    return wheel210::for_each_prime<20, 7, 8, 0, true>(
        n, std::forward<F>(callback)
    );
}
