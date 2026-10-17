#include "model.hpp"
#include "allocation_counter.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace experiment;
#ifdef _MSC_VER
#define OUT_NOINLINE __declspec(noinline)
#else
#define OUT_NOINLINE __attribute__((noinline))
#endif
template<std::size_t N> OUT_NOINLINE Code<N> encode_external(const Store<N>& store,const Code<N>& q,unsigned c) {return store.encode(q,c);}
template<std::size_t N> OUT_NOINLINE Code<N> decode_external(const Store<N>& store,const Code<N>& q,unsigned c) {return store.decode(q,c);}
template<std::size_t N> bool run(std::ostream& csv,std::ostream& json,bool& first) {
    constexpr unsigned states=8192,rounds=4;
    bool pass=true;
    std::array<std::vector<double>,4> timings;
    std::array<std::uint64_t,4> allocation_sums{};
    for(unsigned seed=first_seed;seed<first_seed+seed_count;++seed) {
        Rng rng{0x42454E4348123400ull^seed};
        std::vector<Code<N>> data(states);
        std::uint64_t expected=0;
        for(auto& q:data) for(auto& w:q) {w=static_cast<out::euler::State>(rng.next());expected+=std::uint64_t(w)*rounds;}
        for(unsigned order=0;order<4;++order) {
            const unsigned method=(seed+order)%4;
            Store<N> store(static_cast<Method>(method),seed);
            std::uint64_t warmup=0;
            for(unsigned i=0;i<256;++i) {auto q=decode_external<N>(store,encode_external<N>(store,data[i],i%8),i%8); warmup+=q[0];}
            if(warmup==0) pass=false;
            const auto before=allocation::count();
            const auto start=Clock::now();
            std::uint64_t checksum=0;
            for(unsigned r=0;r<rounds;++r) for(unsigned i=0;i<states;++i) {
                const auto encoded=encode_external<N>(store,data[i],i%8);
                const auto decoded=decode_external<N>(store,encoded,i%8);
                for(auto w:decoded) checksum+=w;
            }
            const auto end=Clock::now();
            const auto allocations=allocation::count()-before;
            const double ns=std::chrono::duration<double,std::nano>(end-start).count()/(states*rounds);
            timings[method].push_back(ns); allocation_sums[method]+=allocations;
            const bool correct=checksum==expected && allocations==0;
            pass &= correct;
            csv<<N<<','<<seed<<','<<names[method]<<','<<states<<','<<rounds<<','<<ns<<','<<1e9/ns<<','<<allocations
               <<','<<store.key_bytes()<<','<<store.bytes()<<','<<data.capacity()*sizeof(Code<N>)<<','<<checksum<<','<<expected<<','<<(correct?1:0)<<'\n';
        }
    }
    for(unsigned m=0;m<4;++m) {
        if(!first) json<<','; first=false;
        const auto ci=interval(timings[m]);
        json<<"{\"dimensions\":"<<N<<",\"method\":\""<<names[m]<<"\",\"ns_per_state_mean\":"<<ci.mean
            <<",\"ci95_low\":"<<ci.lo<<",\"ci95_high\":"<<ci.hi<<",\"batch_state_p50_ns\":"<<quantile(timings[m],.5)
            <<",\"batch_state_p95_ns\":"<<quantile(timings[m],.95)<<",\"batch_state_p99_ns\":"<<quantile(timings[m],.99)
            <<",\"hot_new_calls\":"<<allocation_sums[m]<<'}';
    }
    std::cout<<"Microbenchmark dimension "<<N<<": "<<(pass?"PASS":"FAIL")<<'\n';
    return pass;
}
int main(int argc,char** argv) try {
    const std::filesystem::path output=argc>1?argv[1]:"results";
    std::filesystem::create_directories(output);
    std::ofstream csv(output/"euler_phase_bench.csv"),details(output/"bench_details.json.tmp");
    csv<<std::setprecision(17); details<<std::setprecision(17);
    csv<<"dimensions,seed,method,states,rounds,ns_per_state,throughput_states_s,hot_new_calls,key_bytes,resident_store_bytes,input_buffer_bytes,checksum,expected,pass\n";
    bool first=true,pass=true;
    pass &= run<4>(csv,details,first); pass &= run<16>(csv,details,first);
    pass &= run<64>(csv,details,first); pass &= run<256>(csv,details,first);
    details.close();
    std::ifstream source(output/"bench_details.json.tmp");
    std::ofstream json(output/"bench.json");
    json<<"{\"pass\":"<<(pass?"true":"false")<<",\"seeds\":30,\"first_seed\":"<<first_seed<<",\"states_per_seed\":8192,\"rounds\":4,\"groups\":["<<source.rdbuf()<<"]}\n";
    source.close(); std::filesystem::remove(output/"bench_details.json.tmp");
    if(!csv || !json) return 2;
    return pass?0:1;
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 2;}
