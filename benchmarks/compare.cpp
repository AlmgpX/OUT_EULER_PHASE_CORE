#include "model.hpp"
#include "allocation_counter.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

using namespace experiment;
namespace {
constexpr std::array<const char*,28> metric_names={
    "context_recovery","raw_wrong_key_recovery","wrong_context_rejection","reverse_order_rejection","conflict_provenance_pass",
    "accuracy_noise0","recall_noise0","false_matches_noise0","accuracy_noise10","recall_noise10","false_matches_noise10",
    "accuracy_noise30","recall_noise30","false_matches_noise30","novel_accuracy","novel_recall","collision_rate",
    "p50_ns","p95_ns","p99_ns","throughput_queries_s","memory_per_state_bytes","memory_per_stored_event_bytes",
    "resident_data_bytes","event_slots","setup_new_calls","query_new_calls","deterministic_replay"};
struct Row {
    unsigned dimensions{},seed{},load{},method{};
    std::array<double,metric_names.size()> metrics{};
    std::uint64_t input_hash{1469598103934665603ull},decision_hash{1469598103934665603ull};
    std::size_t budget{},resident_events{},unused{};
};
template<std::size_t N> void hash_code(std::uint64_t& h,const Code<N>& q) { for(auto w:q) hash_value(h,w); }
template<std::size_t N> Row execute(unsigned seed,unsigned load,Method method,bool measure) {
    Row row; row.dimensions=N; row.seed=seed; row.load=load; row.method=static_cast<unsigned>(method);
    const auto setup_before=allocation::count();
    auto train=training<N>(seed,load);
    Store<N> store(method,seed);
    for(auto e:train) {
        hash_code<N>(row.input_hash,e.payload); hash_value(row.input_hash,e.context); hash_value(row.input_hash,e.cause);
        store.insert(e);
    }
    row.budget=store.budget(); row.resident_events=store.events().size(); row.unused=row.budget-store.bytes();
    row.metrics[21]=sizeof(Code<N>);
    row.metrics[22]=double(store.bytes())/store.events().size();
    row.metrics[23]=double(store.bytes()); row.metrics[24]=double(store.slots());
    std::vector<double> latency; if(measure) latency.reserve(256);
    row.metrics[25]=double(allocation::count()-setup_before);
    Rng tests{0x5445535412340000ull^seed^(std::uint64_t(load)<<20)};
    const auto allocations_before=allocation::count();
    unsigned recovered=0,wrong_key=0,rejected_context=0,rejected_reverse=0;
    bool evidence_ok=true;
    for(unsigned i=0;i<64;++i) {
        auto q=sample<N>(tests,tests.bounded(2)); const auto c=tests.bounded(8);
        hash_code<N>(row.input_hash,q); hash_value(row.input_hash,c);
        const auto encoded=store.encode(q,c), decoded=store.decode(encoded,c);
        recovered+=decoded==q;
        wrong_key+=store.decode(encoded,(c+1)%8)==q;
        rejected_context+=store.query(q,8).source==0;
        rejected_reverse+=store.query(q,c,2,1).source==0;
        if(i==0) for(std::size_t word=0;word<N/4;++word) {
            out::euler::EvidenceAccumulator acc;
            evidence_ok &= acc.accumulate({decoded[word],100.,101,1001});
            evidence_ok &= acc.accumulate({out::euler::opposite(decoded[word]),100.,102,1002});
            const auto r=acc.result();
            evidence_ok &= r.event_count==2 && r.unique_sources==2 && r.defined_mask==0 &&
                r.total_strength==200. && r.conflict_strength==200. && acc.events()[1].cause_id==1002;
        }
    }
    row.metrics[0]=recovered/64.; row.metrics[1]=wrong_key/64.;
    row.metrics[2]=rejected_context/64.; row.metrics[3]=rejected_reverse/64.; row.metrics[4]=evidence_ok?1.:0.;
    auto timed_query=[&](const Code<N>& q,std::uint64_t c,double threshold) {
        const auto begin=measure?Clock::now():Clock::time_point{};
        const auto found=store.query(q,c,1,2,threshold);
        if(measure) latency.push_back(std::chrono::duration<double,std::nano>(Clock::now()-begin).count());
        hash_value(row.decision_hash,found.source); hash_value(row.decision_hash,found.cause);
        return found;
    };
    for(unsigned level=0;level<3;++level) {
        const unsigned percent=std::array<unsigned,3>{0,10,30}[level];
        Rng noise_rng{0x4E4F495345123400ull^seed^(std::uint64_t(load)<<20)^(std::uint64_t(level)<<48)};
        unsigned correct=0,false_matches=0;
        for(unsigned i=0;i<64;++i) {
            const auto index=tests.bounded(load); const auto& target=train[index];
            const auto q=noise<N>(target.payload,noise_rng,percent);
            hash_code<N>(row.input_hash,q); hash_value(row.input_hash,target.context); hash_value(row.input_hash,index);
            const auto found=timed_query(q,target.context,.85);
            correct+=found.source==target.source;
            false_matches+=found.source!=0 && found.source!=target.source;
        }
        row.metrics[5+3*level]=correct/64.; row.metrics[6+3*level]=correct/64.; row.metrics[7+3*level]=false_matches/64.;
    }
    unsigned novel_correct=0,positives=0,true_positives=0;
    for(unsigned i=0;i<64;++i) {
        unsigned label=0; Code<N> q{};
        bool fresh=false;
        for(unsigned attempts=0;attempts<100000;++attempts) {
            label=tests.bounded(2); q=sample<N>(tests,label);
            fresh=std::none_of(train.begin(),train.end(),[&](const auto& e){return e.payload==q;});
            if(fresh) break;
        }
        if(!fresh) throw std::runtime_error("Holdout generation exhausted");
        const auto c=tests.bounded(8);
        hash_code<N>(row.input_hash,q); hash_value(row.input_hash,label); hash_value(row.input_hash,c);
        const auto found=timed_query(q,c,-2.);
        novel_correct+=found.source && found.cause==label;
        positives+=label==1;
        true_positives+=label==1 && found.source && found.cause==1;
    }
    row.metrics[26]=double(allocation::count()-allocations_before);
    row.metrics[14]=novel_correct/64.; row.metrics[15]=positives?double(true_positives)/positives:0.;
    std::uint64_t collisions=0,pairs=0;
    const auto& events=store.events();
    for(std::size_t a=0;a<events.size();++a) for(std::size_t b=a+1;b<events.size();++b) {
        ++pairs;
        collisions+=events[a].context==events[b].context && events[a].subject==events[b].subject &&
                    events[a].object==events[b].object && events[a].payload==events[b].payload;
    }
    row.metrics[16]=pairs?double(collisions)/double(pairs):0.;
    if(measure) {
        row.metrics[17]=quantile(latency,.50); row.metrics[18]=quantile(latency,.95); row.metrics[19]=quantile(latency,.99);
        double total_ns=0.; for(auto t:latency) total_ns+=t;
        row.metrics[20]=latency.size()*1e9/total_ns;
    }
    return row;
}
template<std::size_t N> void run_dimension(std::vector<Row>& rows) {
    for(unsigned load: {16u,64u,256u}) for(unsigned seed=first_seed;seed<first_seed+seed_count;++seed) {
        // Rotate execution order to reduce systematic cache/thermal ordering bias.
        std::array<Row,4> paired;
        for(unsigned order=0;order<4;++order) {
            const auto m=(order+seed)%4;
            auto first=execute<N>(seed,load,static_cast<Method>(m),true);
            const auto second=execute<N>(seed,load,static_cast<Method>(m),false);
            bool replay=first.input_hash==second.input_hash && first.decision_hash==second.decision_hash;
            for(unsigned j=0;j<=16;++j) replay &= first.metrics[j]==second.metrics[j];
            replay &= second.metrics[26]==0.; first.metrics[27]=replay?1.:0.; paired[m]=first;
        }
        for(const auto& row:paired) rows.push_back(row);
    }
    std::cout<<"Compared dimension "<<N<<" (30 seeds, 3 loads, 4 methods)\n";
}
std::string read(const std::filesystem::path& path) {
    std::ifstream file(path); return {std::istreambuf_iterator<char>(file),{}};
}
std::vector<double> values(const std::vector<Row>& rows,unsigned d,unsigned load,unsigned method,unsigned metric) {
    std::vector<double> result;
    for(const auto& r:rows) if(r.dimensions==d && r.load==load && r.method==method) result.push_back(r.metrics[metric]);
    if(result.size()!=30) throw std::runtime_error("Incomplete seed group");
    return result;
}
Interval summary(const std::vector<Row>& rows,unsigned d,unsigned load,unsigned method,unsigned metric) {
    return interval(values(rows,d,load,method,metric));
}
Interval paired_delta(const std::vector<Row>& rows,unsigned d,unsigned load,unsigned candidate,unsigned control,unsigned metric,double critical=2.04523) {
    auto a=values(rows,d,load,candidate,metric),b=values(rows,d,load,control,metric);
    for(std::size_t i=0;i<a.size();++i) a[i]-=b[i];
    return interval(a,critical);
}
void write_interval(std::ostream& stream,Interval v,bool proportion=false) {
    stream<<"{\"mean\":"<<v.mean<<",\"ci95_low\":"<<(proportion?std::max(0.,v.lo):v.lo)
          <<",\"ci95_high\":"<<(proportion?std::min(1.,v.hi):v.hi)<<'}';
}
}
int main(int argc,char** argv) try {
    const std::filesystem::path output=argc>1?argv[1]:"results";
    std::filesystem::create_directories(output);
    std::vector<Row> rows; rows.reserve(1440);
    run_dimension<4>(rows); run_dimension<16>(rows); run_dimension<64>(rows); run_dimension<256>(rows);
    bool parity=rows.size()==1440;
    for(std::size_t i=0;i<rows.size();i+=4) for(unsigned m=0;m<4;++m) {
        const auto& r=rows[i+m];
        parity &= r.input_hash==rows[i].input_hash && r.metrics[23]<=double(r.budget) && r.metrics[0]==1. &&
                  r.metrics[2]==1. && r.metrics[3]==1. && r.metrics[4]==1. && r.metrics[26]==0. && r.metrics[27]==1.;
    }
    std::ofstream csv(output/"euler_phase_compare.csv"); csv<<std::setprecision(17);
    csv<<"dimensions,seed,load,method,budget_bytes,resident_events,unused_bytes,input_hash,decision_hash";
    for(auto n:metric_names) csv<<','<<n;
    csv<<'\n';
    for(const auto& r:rows) {
        csv<<r.dimensions<<','<<r.seed<<','<<r.load<<','<<names[r.method]<<','<<r.budget<<','<<r.resident_events<<','<<r.unused
           <<','<<r.input_hash<<','<<r.decision_hash;
        for(auto v:r.metrics) csv<<','<<v;
        csv<<'\n';
    }
    const auto math=read(output/"math.json"), machine=read(output/"machine.json"), bench=read(output/"bench.json");
    const std::string algebra=math.find("\"algebra\":\"PASS\"")!=std::string::npos?"PASS":(math.empty()?"NOT RUN":"FAIL");
    const bool prerequisites=algebra=="PASS" && parity && bench.find("\"pass\":true")!=std::string::npos;
    bool all_go=prerequisites;
    struct Gate {unsigned d,control;Interval delta;bool go;};
    std::vector<Gate> gates;
    for(unsigned d:{4u,16u,64u,256u}) {
        const auto a=summary(rows,d,64,0,14),b=summary(rows,d,64,1,14);
        unsigned control=b.mean>a.mean?1:0;
        if(a.mean==b.mean && summary(rows,d,64,1,18).mean<summary(rows,d,64,0,18).mean) control=1;
        const auto delta=paired_delta(rows,d,64,3,control,14,2.8);
        bool go=prerequisites && delta.mean>=.02 && delta.lo>0.;
        go &= paired_delta(rows,d,64,3,control,15).mean>=-.01;
        for(unsigned metric:{5u,8u,11u}) go &= paired_delta(rows,d,64,3,control,metric).mean>=-.01;
        go &= summary(rows,d,64,3,18).mean<=1.10*summary(rows,d,64,control,18).mean;
        go &= summary(rows,d,64,3,23).mean<=1.05*summary(rows,d,64,control,23).mean;
        gates.push_back({d,control,delta,go}); all_go &= go;
    }
    const std::string empirical=bench.empty()?"NOT RUN":(all_go?"GO":"NO-GO");
    std::ofstream json(output/"euler_phase_report.json"), txt(output/"euler_phase_report.txt");
    json<<std::setprecision(17); txt<<std::setprecision(7);
    json<<"{\"schema\":1,\"algebra\":\""<<algebra<<"\",\"baseline_parity\":\""<<(parity?"PASS":"FAIL")
        <<"\",\"empirical\":\""<<empirical<<"\",\"compiler\":\""<<OUT_COMPILER<<"\",\"build\":\""<<OUT_BUILD
        <<"\",\"pointer_bits\":"<<sizeof(void*)*8<<",\"hardware\":"<<(machine.empty()?"null":machine)
        <<",\"math\":"<<(math.empty()?"null":math)<<",\"microbenchmark\":"<<(bench.empty()?"null":bench)
        <<",\"seed_count\":30,\"seeds\":[";
    for(unsigned seed=first_seed;seed<first_seed+seed_count;++seed) json<<(seed>first_seed?",":"")<<seed;
    json<<"],\"protocol\":\"EXPERIMENT_PROTOCOL.md v1.1\",\"comparison_rows\":"<<rows.size()<<",\"groups\":[";
    txt<<"OUT EULER PHASE CORE — native Release x64 report\nALGEBRA "<<algebra<<"\nBASELINE PARITY "<<(parity?"PASS":"FAIL")
       <<"\nEMPIRICAL "<<empirical<<"\nCompiler: "<<OUT_COMPILER<<"; build="<<OUT_BUILD<<"; pointer bits="<<sizeof(void*)*8
       <<"\nHardware: "<<(machine.empty()?"NOT RUN":machine)<<"\nMath: "<<(math.empty()?"NOT RUN":math)
       <<"\nMicrobenchmark: "<<(bench.empty()?"NOT RUN":bench)
       <<"\nSeeds: 1001..1030; paired train/test streams; raw rows=euler_phase_compare.csv; frozen protocol=EXPERIMENT_PROTOCOL.md v1.1\n"
       <<"CI: 95% Student t across 30 independent seeds; paired deltas also reported.\n"
       <<"Recall includes evictions; source retrieval accuracy and recall have the same denominator.\n"
       <<"Memory includes keys, permutations, score/evidence LUT, event padding, source/cause/ordered-role tags.\n"
       <<"new counts cover C++ allocation forms; C allocator metadata and process RSS NOT RUN.\n"
       <<"Independent real-world task validation NOT RUN. Proof assistant verification NOT RUN.\n\n";
    bool first=true;
    for(unsigned d:{4u,16u,64u,256u}) for(unsigned load:{16u,64u,256u}) for(unsigned m=0;m<4;++m) {
        if(!first) json<<','; first=false;
        json<<"{\"dimensions\":"<<d<<",\"load\":"<<load<<",\"method\":\""<<names[m]<<"\",\"metrics\":{";
        txt<<"d="<<d<<" load="<<load<<" method="<<names[m]<<'\n';
        for(unsigned k=0;k<metric_names.size();++k) {
            auto s=summary(rows,d,load,m,k);
            json<<(k?",":"")<<'"'<<metric_names[k]<<"\":"; write_interval(json,s,k<=16 || k==27);
            txt<<"  "<<metric_names[k]<<" = "<<s.mean<<" ["<<s.lo<<", "<<s.hi<<"]\n";
        }
        json<<"},\"paired_vs_direct\":{";
        for(unsigned k=0;k<metric_names.size();++k) {
            json<<(k?",":"")<<'"'<<metric_names[k]<<"\":"; write_interval(json,paired_delta(rows,d,load,m,0,k));
        }
        json<<"}}";
    }
    json<<"],\"dimension_gates\":["; first=true;
    txt<<"\nPRIMARY GATES — novel accuracy at load 64; independent verdict by dimension\n";
    for(const auto& g:gates) {
        if(!first) json<<','; first=false;
        json<<"{\"dimensions\":"<<g.d<<",\"strongest_control\":\""<<names[g.control]<<"\",\"verdict\":\""<<(g.go?"GO":"NO-GO")
            <<"\",\"paired_novel_accuracy_delta\":{"<<"\"mean\":"<<g.delta.mean<<",\"simultaneous_low\":"<<g.delta.lo
            <<",\"simultaneous_high\":"<<g.delta.hi<<"},\"paired_metrics\":{";
        for(unsigned k=0;k<metric_names.size();++k) {
            json<<(k?",":"")<<'"'<<metric_names[k]<<"\":"; write_interval(json,paired_delta(rows,g.d,64,3,g.control,k));
        }
        json<<"}}";
        txt<<"d="<<g.d<<" strongest="<<names[g.control]<<" directed-minus-control="<<g.delta.mean<<" ["<<g.delta.lo<<", "<<g.delta.hi
           <<"] simultaneous CI; "<<(g.go?"GO":"NO-GO")<<'\n';
    }
    json<<"],\"limitations\":[\"Synthetic nearest-neighbor store, not a trained AI\",\"Raw transforms are reversible, not authenticating or encrypting\","
        <<"\"Opposite phases need retained provenance\",\"No pairwise-injective binding into a single equal-size code\",\"Latency includes query timers; single-machine session\"]}\n";
    txt<<"\nTechnical conclusion: finite-group binding is exact and useful for reversible compact phase transforms.\n"
       <<"Explicit tags preserve ordered relations and reject wrong contexts; their cost is charged for all methods.\n"
       <<"Direct/XOR controls recover the same observations. Extra permutations spend memory and compute;\n"
       <<"the predeclared empirical gate, not algebra alone, determines whether an advantage exists.\n";
    if(!json || !txt || !csv) throw std::runtime_error("Failed to write result files");
    std::cout<<"ALGEBRA "<<algebra<<" / BASELINE PARITY "<<(parity?"PASS":"FAIL")<<" / EMPIRICAL "<<empirical<<'\n';
    return algebra=="FAIL" || !parity ? 1:0;
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n'; return 2;}
