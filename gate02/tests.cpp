// Copyright (c) 2026 Алексей Савельев (Alex Merqury). See LICENSE.
#include "out/associative_memory.hpp"
#include "allocation_counter.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>

using namespace out::associative;
int main(int argc,char** argv) {
    unsigned checks=0,failed=0;
    auto check=[&](bool value,const char* name){++checks;if(!value){++failed;std::cerr<<"FAIL "<<name<<'\n';}};
    bool mutate=argc>1 && std::string(argv[1])=="--mutate-memory";
    bool table_mutate=argc>1 && std::string(argv[1])=="--mutate-table";
    auto table=cosine64;if(table_mutate)table[3]+=20;
    auto table_ok=[](const auto& values){for(unsigned q=0;q<16;++q)if(std::abs(values[q]-64*std::cos(2*std::numbers::pi*q/16))>.51)return false;return true;};
    check(table_ok(table),"integer LUT versus independent float64");
    auto broken=cosine64;broken[3]+=20;check(!table_ok(broken),"corrupted LUT detected");
    for(unsigned i=0;i<65536;++i){const auto r=integer_sqrt(i);check(std::uint64_t(r)*r<=i && std::uint64_t(r+1)*(r+1)>i,"integer sqrt bounds");}
    for(unsigned q=0;q<16;++q){check(nearest_phase(cosine64[q],sine64[q])==q,"phase projection");check(cosine64[(q+8)%16]==-cosine64[q] && sine64[(q+8)%16]==-sine64[q],"exact opposite LUT");}
    std::uint64_t allocations=0;unsigned rescalings=0;
    for(unsigned d:{4u,16u,64u,256u}) {
        Codec codec(d,12345);
        Fact fact{{1,0,2,3,0,5},11,1,1};
        std::array<Fact,16> candidates;
        for(unsigned i=0;i<16;++i){candidates[i]=fact;candidates[i].value[Subject]=static_cast<std::uint16_t>(i);}
        for(Backend b:{Backend::Direct,Backend::Xor,Backend::Float,Backend::Accumulator,Backend::Phase4,Backend::Residual}) {
            Memory memory(codec,b,8192);
            check(memory.retrieve(candidates,1,.2,0).index<0,"absence rejects candidates");
            const auto before=allocation::count();
            check(memory.store(fact),"first insertion");
            const auto replay=memory.digest();
            check(!memory.store(fact) && memory.summary().events==1,"duplicate source claim not corroboration");
            if(mutate)memory.corrupt_for_test();
            auto answer=memory.retrieve(candidates,1,.2,0);
            if(d>=16){if(answer.index!=1)std::cerr<<"d="<<d<<" backend="<<backend_names[static_cast<unsigned>(b)]<<" answer="<<answer.index<<" score="<<answer.score<<" runner="<<answer.runner_up<<'\n';check(answer.index==1,"known event recovered without raw event list");}
            if(b!=Backend::Direct)check(memory.retained_events()==0,"superposition retains no raw events");
            auto invalid=fact;invalid.value[Subject]=64;invalid.root=200;
            const auto stable=memory.digest();check(!memory.store(invalid)&&memory.digest()==stable,"invalid token atomic rejection");
            allocations+=allocation::count()-before;
            Memory clean(codec,b,8192);clean.store(fact);clean.store(fact);
            if(!mutate)check(clean.digest()==memory.digest(),"deterministic memory replay");
            check(replay!=0,"digest consumed");
            Memory cancellation(codec,b,8192);cancellation.store(fact);
            auto negative=fact;negative.root=99;negative.weight=-1;cancellation.store(negative);
            check(cancellation.summary().strength==2,"conflict retains strength");
            check(cancellation.retrieve(candidates,1,.2,0).index<0,"opposed conflict abstains");
            check(cancellation.summary().events==2,"conflict distinct from absence");
            cancellation.advance(601);check(cancellation.summary().strength==0 && cancellation.all_zero(),"window expiry clears content and root filter");
            check(memory.bytes()<=8192,"complete node budget");
            if(b!=Backend::Direct)check(memory.bytes()==sizeof(Memory)+Memory::payload_bytes(b,d),"no uncharged event list in compressed payload");
            auto bad_candidates=candidates;bad_candidates[0].value[Object]=64;
            check(memory.retrieve(bad_candidates,1,.2,0).index<0,"invalid query token rejected");
        }
        std::array<out::euler::State,max_dimensions/4> x{},y{},z{};
        codec.encode(fact,0,false,{x.data(),d/4});auto other=fact;other.value[Source]=9;
        codec.encode(other,0,false,{y.data(),d/4});codec.encode(other,1,false,{z.data(),d/4});
        check(x==y,"relation projection explicitly excludes source");
        codec.encode(fact,1,false,{y.data(),d/4});if(d>=16)check(y!=z,"full channel preserves source association");
        auto swap=fact;std::swap(swap.value[Subject],swap.value[Object]);codec.encode(swap,0,false,{z.data(),d/4});
        if(d>=16)check(x!=z,"directed role example");
        codec.encode_roles(fact,(1u<<Object)|(1u<<Place)|(1u<<Time),false,{y.data(),d/4});
        codec.encode_roles(fact,(1u<<Subject)|(1u<<Action),false,{z.data(),d/4});
        for(unsigned word=0;word<d/4;++word)check(out::euler::unbind(x[word],y[word])==z[word],"context unbinding leaves exactly unknown role product");
    }
    Codec codec(64,1234);Memory pressure(codec,Backend::Accumulator,4096);
    for(unsigned i=0;i<20000;++i)pressure.store({{1,0,2,3,0,4},1000+i,1,8});
    rescalings=static_cast<unsigned>(pressure.summary().rescalings);
    check(rescalings>0,"overflow pressure triggers controlled integer rescaling");
    check(allocations==0,"memory store/retrieve new calls");
    Memory damaged(codec,Backend::Residual,4096);Fact fact{{1,0,2,3,0,5},11,1,1};damaged.store(fact);damaged.corrupt_for_test();
    std::array<Fact,1> one{fact};const bool memory_mutant_detected=damaged.retrieve(one,1,.2,0).index<0;
    check(memory_mutant_detected,"zeroed memory mutant detected");
    Memory integer(codec,Backend::Accumulator,4096),floating(codec,Backend::Float,4096),reversed(codec,Backend::Accumulator,4096),projected(codec,Backend::Phase4,4096),projected_reverse(codec,Backend::Phase4,4096);
    std::array<Fact,8> events{};std::array<std::complex<double>,64> reference{};
    for(unsigned i=0;i<events.size();++i){events[i]={{static_cast<std::uint16_t>(i),static_cast<std::uint16_t>(i%3),2,3,0,5},20000+i,1,1};
        const bool stored=integer.store(events[i]);check(stored,"independent-reference fixture source accepted");floating.store(events[i]);projected.store(events[i]);
        std::array<out::euler::State,16> code{};codec.encode(events[i],0,false,code);
        if(stored)for(unsigned j=0;j<64;++j){const unsigned q=(code[j/4]>>(4*(j%4)))&15;reference[j]+=std::polar(1.,2*std::numbers::pi*q/16.);}
    }
    for(auto i=events.rbegin();i!=events.rend();++i){reversed.store(*i);projected_reverse.store(*i);}
    check(integer.digest()==reversed.digest(),"integer sum independent of event order without overflow or filter collision");
    check(projected.digest()!=projected_reverse.digest(),"phase-only sequential projection order loss exposed");
    double norm=0;for(auto v:reference)norm+=std::norm(v);
    for(const auto& event:events){std::array<out::euler::State,16> code{};codec.encode(event,0,false,code);double dot=0;for(unsigned j=0;j<64;++j){const unsigned q=(code[j/4]>>(4*(j%4)))&15;dot+=(reference[j]*std::conj(std::polar(1.,2*std::numbers::pi*q/16.))).real();}const double expected=dot/std::sqrt(norm*64);
        const std::array<Fact,1> candidate{event};check(std::abs(floating.retrieve(candidate,0,-2,0).score-expected)<1e-6,"multi-event independent complex reference");check(std::abs(integer.retrieve(candidate,0,-2,0).score-expected)<.03,"quantized integer sum fidelity");}
    const bool negative_controls=!table_ok(broken)&&memory_mutant_detected;
    std::cout<<"SUPERPOSITION "<<(failed?"FAIL":"PASS")<<" checks="<<checks<<" failed="<<failed<<" hot_allocations="<<allocations<<" rescalings="<<rescalings<<'\n';
    if(argc>2 && std::string(argv[1])=="--out") {
        std::filesystem::create_directories(argv[2]);std::ofstream output(std::filesystem::path(argv[2])/"memory_tests.json");
        output<<"{\"pass\":"<<(failed?"false":"true")<<",\"checks\":"<<checks<<",\"failures\":"<<failed<<",\"hot_new_calls\":"<<allocations<<",\"overflow_rescalings\":"<<rescalings<<",\"negative_controls\":"<<(negative_controls?"true":"false")<<"}\n";
    }
    return failed?1:0;
}
