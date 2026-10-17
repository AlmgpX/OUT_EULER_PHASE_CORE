#pragma once
#include "out/euler_phase.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace experiment {
using Clock=std::chrono::steady_clock;
enum class Method { direct, xor_permutation, euler, directed };
inline constexpr std::array<const char*,4> names={"direct","xor_permutation","euler","euler_directed"};
inline constexpr unsigned first_seed=1001,seed_count=30;
// Distinct role transforms, constructed once outside every measured path.
inline const out::euler::Context subject_role(0,{0,1,2,3});
inline const out::euler::Context object_role(0,{1,2,3,0});
inline constexpr std::size_t role_bytes=2*sizeof(out::euler::Context);
struct Rng {
    std::uint64_t state;
    std::uint64_t next() {
        auto z=(state+=0x9E3779B97F4A7C15ull);
        z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;
        z=(z^(z>>27))*0x94D049BB133111EBull;
        return z^(z>>31);
    }
    unsigned bounded(unsigned n) { // rejection avoids modulo bias
        const auto threshold=(std::uint64_t(0)-n)%n;
        std::uint64_t x; do{x=next();}while(x<threshold);
        return static_cast<unsigned>(x%n);
    }
};
inline void hash_value(std::uint64_t& h, std::uint64_t v) {
    for(unsigned i=0;i<8;++i) {h^=(v>>(8*i))&255; h*=1099511628211ull;}
}
template<std::size_t N> using Code=std::array<out::euler::State,N/4>;
template<std::size_t N> std::uint8_t get(const Code<N>& q, std::size_t i) {
    return static_cast<std::uint8_t>((q[i/4]>>(4*(i%4)))&15);
}
template<std::size_t N> void set(Code<N>& q,std::size_t i,unsigned v) {
    const unsigned shift=static_cast<unsigned>(4*(i%4));
    q[i/4]=static_cast<out::euler::State>((q[i/4]&~(15u<<shift))|((v&15)<<shift));
}
template<std::size_t N> Code<N> sample(Rng& rng, unsigned label) {
    Code<N> q{};
    for(std::size_t i=0;i<N;++i) set<N>(q,i,(label?10:2)+rng.bounded(5)+14); // center + jitter [-2,2]
    return q;
}
template<std::size_t N> Code<N> noise(Code<N> q, Rng& rng, unsigned percent) {
    for(std::size_t i=0;i<N;++i) if(rng.bounded(100)<percent)
        set<N>(q,i,get<N>(q,i)+(rng.bounded(2)?1:15));
    return q;
}
template<std::size_t N> double similarity(const Code<N>& a,const Code<N>& b) {
    double sum=0.;
    for(std::size_t i=0;i<N/4;++i) sum+=out::euler::phase_similarity(a[i],b[i]);
    return sum/(N/4);
}
template<std::size_t N> struct Event {
    Code<N> payload{};
    std::uint64_t context{}, subject{1}, object{2}, source{}, cause{};
};
struct Found {std::uint64_t source{}, cause{}; double score{-2.};};
template<std::size_t N> class Store {
    Method method_;
    std::vector<Code<N>> keys_;
    std::vector<std::array<std::uint16_t,N>> permutations_;
    std::vector<Event<N>> events_;
    std::size_t cursor_{};
public:
    static constexpr std::size_t contexts=8;
    static constexpr std::size_t table_bytes=256; // common score/evidence tables, all methods
    static std::size_t budget() {
        return sizeof(Store)+64*sizeof(Event<N>)+contexts*(sizeof(Code<N>)+sizeof(std::array<std::uint16_t,N>))+table_bytes+role_bytes;
    }
    Store(Method method,unsigned seed):method_(method) {
        Rng keys{0x4B45595312340000ull^seed}, perms{0x5045524D12340000ull^seed};
        if(method!=Method::direct) {
            keys_.resize(contexts);
            for(auto& k:keys_) for(auto& word:k) word=static_cast<out::euler::State>(keys.next());
        }
        if(method==Method::xor_permutation || method==Method::directed) {
            permutations_.resize(contexts);
            for(auto& p:permutations_) {
                for(std::size_t j=0;j<N;++j) p[j]=static_cast<std::uint16_t>(j);
                for(std::size_t j=N-1;j>0;--j) std::swap(p[j],p[perms.bounded(static_cast<unsigned>(j+1))]);
            }
        }
        const auto fixed=sizeof(Store)+key_bytes()+table_bytes;
        events_.reserve((budget()-fixed)/sizeof(Event<N>));
        if(bytes()>budget()) throw std::runtime_error("Allocator capacity exceeds data budget");
    }
    std::size_t key_bytes() const {return keys_.capacity()*sizeof(Code<N>)+permutations_.capacity()*sizeof(std::array<std::uint16_t,N>)+(method_==Method::directed?role_bytes:0);}
    std::size_t bytes() const {return sizeof(Store)+key_bytes()+table_bytes+events_.capacity()*sizeof(Event<N>);}
    std::size_t slots() const {return events_.capacity();}
    const auto& events() const {return events_;}
    Code<N> encode(const Code<N>& q,std::uint64_t c) const {
        if(method_==Method::direct) return q;
        Code<N> shifted{}, result{};
        for(std::size_t i=0;i<N/4;++i) {
            if(method_==Method::xor_permutation) shifted[i]=static_cast<out::euler::State>(q[i]^keys_[c][i]);
            else if(method_==Method::directed) shifted[i]=out::euler::directed_bind(q[i],keys_[c][i],subject_role,object_role);
            else shifted[i]=out::euler::bind(q[i],keys_[c][i]);
        }
        if(permutations_.empty()) return shifted;
        for(std::size_t j=0;j<N;++j) set<N>(result,j,get<N>(shifted,permutations_[c][j]));
        return result;
    }
    Code<N> decode(const Code<N>& q,std::uint64_t c) const {
        if(method_==Method::direct) return q;
        Code<N> shifted{},result{};
        if(permutations_.empty()) shifted=q;
        else for(std::size_t j=0;j<N;++j) set<N>(shifted,permutations_[c][j],get<N>(q,j));
        for(std::size_t i=0;i<N/4;++i) {
            if(method_==Method::xor_permutation) result[i]=static_cast<out::euler::State>(shifted[i]^keys_[c][i]);
            else if(method_==Method::directed) result[i]=out::euler::recover_subject(shifted[i],keys_[c][i],subject_role,object_role);
            else result[i]=out::euler::unbind(shifted[i],keys_[c][i]);
        }
        return result;
    }
    void insert(Event<N> event) {
        event.payload=encode(event.payload,event.context);
        if(events_.size()<slots()) events_.push_back(event);
        else { events_[cursor_]=event; cursor_=(cursor_+1)%slots(); }
    }
    Found query(const Code<N>& observation,std::uint64_t context,std::uint64_t subject=1,
                std::uint64_t object=2,double threshold=.85) const {
        Found found;
        if(context>=contexts) return found;
        for(const auto& e:events_) {
            if(e.context!=context || e.subject!=subject || e.object!=object) continue;
            const double score=similarity<N>(observation,decode(e.payload,context));
            if(score>found.score || (score==found.score && e.source<found.source)) found={e.source,e.cause,score};
        }
        if(found.score<threshold) return {};
        return found;
    }
};
template<std::size_t N> std::vector<Event<N>> training(unsigned seed,unsigned load) {
    Rng rng{0x545241494E123400ull^seed};
    std::vector<Event<N>> events; events.reserve(load);
    for(unsigned i=0;i<load;++i) {
        const auto label=rng.bounded(2);
        events.push_back({sample<N>(rng,label),rng.bounded(8),1,2,i+1,label});
    }
    return events;
}
inline double quantile(std::vector<double> v,double p) {
    if(v.empty()) return 0.;
    std::sort(v.begin(),v.end());
    return v[static_cast<std::size_t>(std::ceil(p*v.size()))-1];
}
struct Interval {double mean{},lo{},hi{};};
inline Interval interval(const std::vector<double>& values,double critical=2.04523) {
    double mean=0.,var=0.; for(auto v:values) mean+=v; mean/=values.size();
    for(auto v:values) var+=(v-mean)*(v-mean);
    const double radius=critical*std::sqrt(var/(values.size()-1)/values.size());
    return {mean,mean-radius,mean+radius};
}
} // namespace experiment
