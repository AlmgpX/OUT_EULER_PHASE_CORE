// Copyright (c) 2026 Alex Merqury. See LICENSE. Bounded Gate 03 prototype.
#pragma once
#include "algebra.hpp"
#include <vector>
#include <complex>
#include <cmath>
#include <bit>
namespace mdpv {
enum class MemoryMode {Algebra,PhiOff,ZetaOff,Phase12,Phase16,Records,RecallOff};
inline constexpr const char* memory_names[]={"algebra12_phi","phi_off_rational_subring","zeta_off","phase12_float","phase16_float","exact_records","recall_off"};
struct Episode {
    std::uint32_t root{},tick{};std::uint16_t subject{},object{},place{},source{};
    std::uint8_t action{};std::int8_t polarity=1;bool direct=false;
};
inline bool same_fact(const Episode&a,const Episode&b){return a.subject==b.subject&&a.object==b.object&&a.place==b.place&&a.action==b.action;}
inline std::uint32_t mix(std::uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
inline unsigned code(const Episode& e,unsigned d,unsigned radix){
    // Independent role salts; zeta-off deliberately removes these bindings.
    return (mix(e.subject^0x11u^d*73u)%radix+mix(e.object^0x37u^d*79u)%radix+
            mix(e.place^0x91u^d*83u)%radix+mix(e.action^0x6bu^d*89u)%radix)%radix;
}
struct Recall {Episode event{};double score{};bool accepted{};};
struct MemoryState {std::uint64_t contributions{},positive{},negative{};bool cancellation{},contradiction{},loss{};};
class CompositionalMemory {
    MemoryMode mode_;std::vector<Element> sums_;std::vector<std::complex<float>> approximate_;
    struct Record {Episode event;double weight;};
    std::vector<Record> records_;std::size_t record_count_=0,head_=0;
    std::array<std::uint32_t,32> roots_{};unsigned root_head_=0;
    std::array<std::uint16_t,8> subjects_{};unsigned known_=0,replace_=0;
    std::array<std::int8_t,24> trust_{};
    std::array<std::complex<float>,16> table_{};
    MemoryState state_{};Episode cue_{};unsigned dimensions_=0;
    std::uint32_t tick_=0;double positive_mass_=0,negative_mass_=0;
    std::uint64_t dropped_=0,expired_=0,trust_changes_=0;
    bool have_cue_=false;
    Element weight(const Episode& e)const{
        auto w=Element::integer(e.direct?2:1);
        if((mode_==MemoryMode::Algebra||mode_==MemoryMode::RecallOff||mode_==MemoryMode::ZetaOff||mode_==MemoryMode::Records)&&
           (e.direct||(e.source<trust_.size()&&trust_[e.source]>=2)))w=multiply(w,Element::phi());
        if(e.polarity<0)w=negate(w);return w;
    }
public:
    static constexpr std::size_t cap=4096;
    explicit CompositionalMemory(MemoryMode m):mode_(m){
        trust_.fill(2);const auto free=cap-sizeof(*this);
        if(m==MemoryMode::Records)records_.resize(free/sizeof(Record));
        else if(m==MemoryMode::Phase12||m==MemoryMode::Phase16){dimensions_=unsigned(std::min<std::size_t>(96,free/sizeof(std::complex<float>)));approximate_.resize(dimensions_);}
        else {dimensions_=unsigned(std::min<std::size_t>(96,free/sizeof(Element)));sums_.resize(dimensions_);}
        const unsigned radix=m==MemoryMode::Phase16?16:12;
        constexpr double pi=3.14159265358979323846;
        for(unsigned i=0;i<radix;++i)table_[i]={float(std::cos(2*pi*i/radix)),float(std::sin(2*pi*i/radix))};
        if(bytes()>cap)throw std::runtime_error("memory cap");
    }
    std::size_t bytes()const{return sizeof(*this)+sums_.capacity()*sizeof(Element)+approximate_.capacity()*sizeof(std::complex<float>)+records_.capacity()*sizeof(Record);}
    unsigned dimensions()const{return dimensions_;}
    const MemoryState& state()const{return state_;}
    std::uint64_t dropped()const{return dropped_;}std::uint64_t expired()const{return expired_;}
    std::uint64_t trust_changes()const{return trust_changes_;}
    int trust(unsigned s)const{return s<trust_.size()?trust_[s]:0;}
    std::uint64_t digest()const{
        std::uint64_t h=1469598103934665603ull;auto put=[&](std::uint64_t v){h=(h^v)*1099511628211ull;};
        put(unsigned(mode_));put(dimensions_);put(tick_);put(record_count_);put(head_);put(root_head_);put(known_);put(replace_);put(have_cue_);
        for(auto v:roots_)put(v);for(auto v:subjects_)put(v);for(auto v:trust_)put(std::uint8_t(v));
        auto event=[&](const Episode&e){put(e.root);put(e.tick);put(e.subject);put(e.object);put(e.place);put(e.source);put(e.action);put(std::uint8_t(e.polarity));put(e.direct);};event(cue_);
        for(const auto& e:sums_){for(auto v:e.c)put(std::uint32_t(v));put(e.denominator);}
        for(auto e:approximate_){put(std::bit_cast<std::uint32_t>(e.real()));put(std::bit_cast<std::uint32_t>(e.imag()));}
        for(const auto& r:records_){event(r.event);put(std::bit_cast<std::uint64_t>(r.weight));}
        put(state_.contributions);put(state_.positive);put(state_.negative);put(state_.cancellation);put(state_.contradiction);put(state_.loss);put(dropped_);put(expired_);put(trust_changes_);
        put(std::bit_cast<std::uint64_t>(positive_mass_));put(std::bit_cast<std::uint64_t>(negative_mass_));return h;
    }
    bool rescale_exact(int ell){
        if(sums_.empty())throw std::domain_error("exact rescale requires algebraic memory");
        std::array<Element,96> next{};
        try{for(unsigned d=0;d<dimensions_;++d)next[d]=scale2(sums_[d],ell);}
        catch(const std::overflow_error&){state_.loss=true;++dropped_;return false;}
        std::copy_n(next.begin(),dimensions_,sums_.begin());return true;
    }
    void advance(unsigned tick){
        if(tick<tick_)throw std::domain_error("time reversal");
        // Explicit forgetting at fixed intervals. Half-life may hit bounded denominator range.
        for(unsigned boundary=tick_/120+1;boundary<=tick/120;++boundary){
            if(!sums_.empty()){
                std::array<Element,96> next{};try{for(unsigned d=0;d<dimensions_;++d)next[d]=scale2(sums_[d],1);std::copy_n(next.begin(),dimensions_,sums_.begin());}catch(const std::overflow_error&){state_.loss=true;++dropped_;}
            }
            for(auto& v:approximate_)v*=.5f;
            // Record weights are age-derived at query; no stale exact record gets fresh weight.
            positive_mass_*=.5;negative_mass_*=.5;
        }
        if(tick/600!=tick_/600){expired_+=state_.contributions;for(auto& v:sums_)v={};for(auto& v:approximate_)v={};record_count_=head_=0;state_={};positive_mass_=negative_mass_=0;have_cue_=false;roots_.fill(0);known_=replace_=0;}
        tick_=tick;
    }
    bool receive(const Episode& e){
        if(!e.root||!e.polarity||e.subject>=24||e.object>=24||e.source>=24||e.action>1){++dropped_;state_.loss=true;return false;}
        if(std::find(roots_.begin(),roots_.end(),e.root)!=roots_.end())return false;
        if(e.tick>tick_||tick_-e.tick>600){++dropped_;return false;}
        // Retraction is an observed social signal; external world truth never enters here.
        const auto w=weight(e);
        const auto aged=scale2(w,int(tick_/120-e.tick/120));
        if(!sums_.empty()){
            std::array<Element,96> next{};try{for(unsigned d=0;d<dimensions_;++d)next[d]=add(sums_[d],multiply(aged,phase(mode_==MemoryMode::ZetaOff?0:int(code(e,d,12)))));}
            catch(const std::overflow_error&){++dropped_;state_.loss=true;return false;}std::copy_n(next.begin(),dimensions_,sums_.begin());
        }else if(!approximate_.empty()){
            const auto radix=mode_==MemoryMode::Phase16?16u:12u;const float v=float((e.direct?2:1)*e.polarity)*std::ldexp(1.f,-int(tick_/120-e.tick/120));
            for(unsigned d=0;d<dimensions_;++d)approximate_[d]+=v*table_[code(e,d,radix)];
        }else{
            if(record_count_==records_.size()){++dropped_;state_.loss=true;}else ++record_count_;
            records_[head_]={e,real_approx(w)};head_=(head_+1)%records_.size();
        }
        if(e.polarity<0){auto& t=trust_[e.source];const auto before=t;t=std::int8_t(std::max(-4,int(t)-1));trust_changes_+=before!=t;}
        roots_[root_head_++%roots_.size()]=e.root;
        if(std::find(subjects_.begin(),subjects_.begin()+known_,e.subject)==subjects_.begin()+known_){if(known_<subjects_.size())subjects_[known_++]=e.subject;else subjects_[replace_++%subjects_.size()]=e.subject;}
        cue_=e;have_cue_=true;++state_.contributions;
        if(e.polarity>0){++state_.positive;positive_mass_+=std::abs(real_approx(w));}else{++state_.negative;negative_mass_+=std::abs(real_approx(w));}
        state_.contradiction=state_.positive&&state_.negative;
        state_.cancellation=!sums_.empty()&&std::all_of(sums_.begin(),sums_.end(),[](const auto& v){return v.zero();});
        return true;
    }
    double score(const Episode& query)const{
        double sum=0;
        if(!sums_.empty()){for(unsigned d=0;d<dimensions_;++d){auto unbound=multiply(sums_[d],phase(mode_==MemoryMode::ZetaOff?0:-int(code(query,d,12))));sum+=real_approx(unbound);}return sum/dimensions_;}
        if(!approximate_.empty()){const auto radix=mode_==MemoryMode::Phase16?16u:12u;for(unsigned d=0;d<dimensions_;++d)sum+=(approximate_[d]*std::conj(table_[code(query,d,radix)])).real();return sum/dimensions_;}
        for(unsigned i=0;i<record_count_;++i){auto& e=records_[i].event;if(same_fact(e,query)){const auto age=tick_/120-e.tick/120;sum+=records_[i].weight*std::ldexp(1.,-int(age));}}
        return sum;
    }
    Recall query_context(const Episode& context)const{
        Recall best;if(!have_cue_||mode_==MemoryMode::RecallOff)return best;
        double runner=-1e30;best.score=-1e30;
        for(unsigned s=0;s<known_;++s)for(unsigned action=0;action<2;++action){Episode e=context;e.subject=subjects_[s];e.action=std::uint8_t(action);const auto v=score(e);
            if(v>best.score){runner=best.score;best.score=v;best.event=e;}else runner=std::max(runner,v);}
        // Same predeclared numeric margin across representations, not tuned to test outcomes.
        best.accepted=best.score>.35 && best.score-runner>.10;return best;
    }
    Recall query()const{return query_context(cue_);}
};
} // namespace mdpv
