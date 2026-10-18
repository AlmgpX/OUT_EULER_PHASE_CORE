// Copyright (c) 2026 Алексей Савельев (Alex Merqury). See LICENSE.
// Supplemental reporting and full trace reproduction; never used by an NPC policy.
#include "game.hpp"
#include "model.hpp"
#include "allocation_counter.hpp"
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <tuple>

std::atomic<std::uint64_t>& fiberAllocations=allocation::calls;
namespace gate02 {std::uint64_t new_calls(){return allocation::count();}}
using namespace gate02;
namespace {
using Record=std::map<std::string,std::string>;
std::vector<std::string> split(const std::string& line){std::vector<std::string> out;std::istringstream stream(line);std::string field;while(std::getline(stream,field,','))out.push_back(field);return out;}
std::vector<Record> read_csv(const std::filesystem::path& path){
    std::ifstream input(path);if(!input)throw std::runtime_error("Cannot read "+path.string());
    std::string line;std::getline(input,line);const auto names=split(line);std::vector<Record> records;
    while(std::getline(input,line)){const auto fields=split(line);if(fields.empty())continue;if(fields.size()!=names.size())throw std::runtime_error("CSV column mismatch: "+path.string());Record r;for(unsigned i=0;i<names.size();++i)r[names[i]]=fields[i];records.push_back(std::move(r));}return records;
}
std::uint64_t number(const Record& r,const char* name){return std::stoull(r.at(name));}
experiment::Interval interval(const std::vector<double>& v){
    if(v.size()==1)return{v[0],v[0],v[0]};
    constexpr std::array<double,29> t={12.7062,4.30265,3.18245,2.77645,2.57058,2.44691,2.36462,2.306,2.26216,2.22814,2.20099,2.17881,2.16037,2.14479,2.13145,2.11991,2.10982,2.10092,2.09302,2.08596,2.07961,2.07387,2.06866,2.0639,2.05954,2.05553,2.05183,2.04841,2.04523};
    return experiment::interval(v,t[std::min<std::size_t>(28,v.size()-2)]);
}
unsigned method(const std::string& name){for(unsigned m=0;m<backend_names.size();++m)if(name==backend_names[m])return m;throw std::runtime_error("Unknown backend");}
unsigned scenario(const std::string& name){for(unsigned s=0;s<scenario_names.size();++s)if(name==scenario_names[s])return s;throw std::runtime_error("Unknown scenario");}
double threshold(unsigned d,unsigned m){
    const auto rows=read_csv("gate02/calibration/calibration.csv");
    for(const auto& r:rows)if(number(r,"dimensions")==d&&number(r,"backend")==m)return std::stod(r.at("threshold"));throw std::runtime_error("Missing frozen threshold");
}
void metrics(const std::filesystem::path& output){
    using Key=std::tuple<std::string,unsigned,std::string,std::string,unsigned>;
    std::map<Key,std::map<unsigned,double>> samples;
    constexpr std::array<const char*,6> names={"precision","recall","query_accuracy","absent_false_positive_rate","source_recall","counterfactual_action_rate"};
    for(const auto& domain:{std::string("closed_loop"),std::string("frozen_perception")}) {
        for(const auto& r:read_csv(output/(domain=="closed_loop"?"game_runs.csv":"frozen_perception.csv"))) {
            const unsigned budget=domain=="closed_loop"?static_cast<unsigned>(number(r,"budget_per_npc")):4096;
            const unsigned seed=static_cast<unsigned>(number(r,"seed"));
            const auto q=number(r,"queries"),correct=number(r,"correct"),wrong=number(r,"false_matches"),present=number(r,"present"),absent=number(r,"absent"),abstain=number(r,"correct_abstentions"),sq=number(r,"source_queries");
            const std::array<std::uint64_t,6> numerator={correct,correct,correct+abstain,absent-abstain,number(r,"source_correct"),domain=="closed_loop"?number(r,"counterfactual_action_changes"):0};
            const std::array<std::uint64_t,6> denominator={correct+wrong,present,q,absent,sq,domain=="closed_loop"?number(r,"decisions"):0};
            for(unsigned k=0;k<names.size();++k){auto& group=samples[{domain,budget,r.at("scenario"),r.at("backend"),k}];if(denominator[k])group[seed]=double(numerator[k])/double(denominator[k]);}
        }
    }
    std::ofstream csv(output/"retrieval_metrics.csv");csv<<std::setprecision(17)<<"domain,budget_per_npc,scenario,backend,metric,seeds_with_denominator,mean,ci95_low,ci95_high,paired_minus_direct,paired_low,paired_high,status\n";
    for(const auto& [key,by_seed]:samples){const auto& [domain,budget,sc,b,k]=key;
        csv<<domain<<','<<budget<<','<<sc<<','<<b<<','<<names[k]<<','<<by_seed.size()<<',';
        if(by_seed.empty()){csv<<",,,,,,NOT RUN\n";continue;}
        std::vector<double> values,deltas;const auto base=samples.find({domain,budget,sc,"direct_indexed",k});
        for(const auto& [seed,value]:by_seed){values.push_back(value);if(base!=samples.end()){const auto p=base->second.find(seed);if(p!=base->second.end())deltas.push_back(value-p->second);}}
        const auto v=interval(values);csv<<v.mean<<','<<v.lo<<','<<v.hi<<',';
        if(deltas.empty())csv<<",,,MEASURED\n";else{const auto delta=interval(deltas);csv<<delta.mean<<','<<delta.lo<<','<<delta.hi<<",MEASURED\n";}
    }
    if(!csv)throw std::runtime_error("Metric summary write failed");
}
Fact diagnostic_fact(experiment::Rng& rng,unsigned root){Fact f;f.value={static_cast<std::uint16_t>(rng.bounded(16)),static_cast<std::uint16_t>(rng.bounded(3)),static_cast<std::uint16_t>(rng.bounded(16)),static_cast<std::uint16_t>(rng.bounded(8)),static_cast<std::uint16_t>(rng.bounded(4)),static_cast<std::uint16_t>(rng.bounded(16))};f.root=root;f.tick=f.value[Time]*150;f.weight=static_cast<std::int16_t>(1+rng.bounded(2));return f;}
void collisions(const std::filesystem::path& output){
    std::ofstream csv(output/"collision_diagnostics.csv"),summary(output/"collision_summary.csv");csv<<std::setprecision(17);summary<<std::setprecision(17);
    csv<<"seed,dimensions,encoding,channel,distinct_input_pairs,code_collisions,collision_rate,unequal_role_reversals,role_reversal_collisions,reversal_collision_rate\n";
    summary<<"dimensions,encoding,channel,metric,mean,ci95_low,ci95_high\n";
    for(unsigned d:{4u,16u,64u,256u})for(unsigned binary=0;binary<2;++binary)for(unsigned channel=0;channel<2;++channel){
        std::vector<double> rates,reversals;
        for(unsigned seed=30001;seed<=30030;++seed){
            Codec codec(d,Codec::mix(seed^0xc0decafef00dull),true,binary!=0);experiment::Rng rng{Codec::mix(seed^std::uint64_t(256)*991)};
            std::vector<Fact> facts;std::vector<std::array<out::euler::State,max_dimensions/4>> codes(256);
            const unsigned words=binary?(d+15)/16:d/4;
            std::uint64_t pairs=0,collided=0,swaps=0,swap_collided=0;
            for(unsigned i=0;i<256;++i){facts.push_back(diagnostic_fact(rng,seed*10000+i));codec.encode(facts.back(),channel,binary!=0,{codes[i].data(),d/4});
                if(facts[i].value[Subject]!=facts[i].value[Object]){auto reversed=facts[i];std::swap(reversed.value[Subject],reversed.value[Object]);std::array<out::euler::State,max_dimensions/4> code{};codec.encode(reversed,channel,binary!=0,{code.data(),d/4});++swaps;swap_collided+=std::equal(code.begin(),code.begin()+words,codes[i].begin());}
                for(unsigned j=0;j<i;++j){bool same=true;for(unsigned r=0;r<(channel?6u:5u);++r)same &= facts[i].value[r]==facts[j].value[r];if(same)continue;++pairs;collided+=std::equal(codes[i].begin(),codes[i].begin()+words,codes[j].begin());}
            }
            rates.push_back(double(collided)/double(pairs));reversals.push_back(double(swap_collided)/double(swaps));
            csv<<seed<<','<<d<<','<<(binary?"xor_binary":"phase_mod16")<<','<<channel<<','<<pairs<<','<<collided<<','<<rates.back()<<','<<swaps<<','<<swap_collided<<','<<reversals.back()<<'\n';
        }
        for(unsigned k=0;k<2;++k){const auto& values=k?reversals:rates;const auto v=interval(values);summary<<d<<','<<(binary?"xor_binary":"phase_mod16")<<','<<channel<<','<<(k?"role_reversal_collision_rate":"single_event_collision_rate")<<','<<v.mean<<','<<v.lo<<','<<v.hi<<'\n';
            // Pair comparisons share a codebook. Only the seed indicators are
            // independent Bernoulli trials; a zero observed count is not a proof.
            const double n=double(values.size()),p=std::count_if(values.begin(),values.end(),[](double x){return x>0;})/n,z=1.95996398454,z2=z*z;
            const double center=(p+z2/(2*n))/(1+z2/n),radius=z*std::sqrt(p*(1-p)/n+z2/(4*n*n))/(1+z2/n);
            summary<<d<<','<<(binary?"xor_binary":"phase_mod16")<<','<<channel<<','<<(k?"any_role_alias_seed_probability_wilson":"any_event_alias_seed_probability_wilson")<<','<<p<<','<<std::max(0.,center-radius)<<','<<std::min(1.,center+radius)<<'\n';
        }
    }
    if(!csv||!summary)throw std::runtime_error("Collision diagnostic write failed");
}
class FullTrace final : public fiber::MemoryHook {
    Adapter& adapter_;Audit& audit_;
    std::ofstream& decisions_;std::ofstream& physical_;
    unsigned seed_,scenario_;Backend backend_;
public:
    FullTrace(Adapter& adapter,Audit& audit,std::ofstream& decisions,std::ofstream& physical,unsigned seed,unsigned scenario,Backend backend):adapter_(adapter),audit_(audit),decisions_(decisions),physical_(physical),seed_(seed),scenario_(scenario),backend_(backend){}
    void begin(std::uint32_t t)override{adapter_.begin(t);}
    void perceive(std::size_t i,const fiber::MemoryEvent& e,std::uint32_t received)override{adapter_.perceive(i,e,received);}
    void truth(const fiber::MemoryEvent& e)override{adapter_.truth(e);physical_<<seed_<<','<<scenario_names[scenario_]<<','<<backend_names[static_cast<unsigned>(backend_)]<<','<<e.tick<<','<<e.root<<','<<e.subject<<','<<e.action<<','<<e.object<<','<<e.at.x<<','<<e.at.y<<'\n';}
    void adjust(std::size_t i,std::uint32_t t,fiber::Vec p,int contact,fiber::Observation& o)override{adapter_.adjust(i,t,p,contact,o);}
    void decided(std::size_t i,std::uint32_t t,fiber::Vec p,const fiber::Observation& raw,const fiber::Observation& used,const fiber::Decision& d,fiber::Vec goal)override{
        adapter_.decided(i,t,p,raw,used,d,goal);
        const bool queried=audit_.belief_tick[i]==t;const auto& b=audit_.last_belief[i];
        const char* status=!queried?"NOT_QUERIED":b.relation.index<0?"REFUSED_RELATION":b.source.index<0?"REFUSED_SOURCE":"ACCEPTED";
        decisions_<<seed_<<','<<scenario_names[scenario_]<<','<<backend_names[static_cast<unsigned>(backend_)]<<','<<i<<','<<t<<','<<p.x<<','<<p.y<<','<<raw.danger<<','<<used.danger<<','<<int(raw.cue)<<','<<int(used.cue)<<','<<status<<',';
        if(queried)decisions_<<b.relation.score<<','<<b.relation.runner_up<<','<<b.source.score;else decisions_<<",,";
        for(unsigned r=0;r<roles;++r){decisions_<<',';if(queried&&b.relation.index>=0&&(r!=Source||b.accepted))decisions_<<b.fact.value[r];}
        decisions_<<','<<fiber::actionName(d.action)<<','<<fiber::actionName(d.without_memory)<<','<<goal.x<<','<<goal.y<<','<<d.margin;
        for(auto score:d.scores)decisions_<<','<<score;decisions_<<'\n';
    }
};
void traces(const std::filesystem::path& output){
    const auto expected=read_csv(output/"game_runs.csv");std::filesystem::create_directories(output/"traces");
    std::ofstream decisions(output/"traces/full_decisions.csv"),perceptions(output/"traces/full_perceptions.csv"),consequences(output/"traces/full_consequences.csv"),physical(output/"traces/full_physical_events.csv"),checks(output/"traces/full_trace_checks.csv");
    decisions<<std::setprecision(9);consequences<<std::setprecision(9);
    decisions<<"seed,scenario,backend,npc,tick,x,y,raw_danger,used_danger,raw_cue,used_cue,recall_status,recall_score,runner_up,source_score,candidate_subject,candidate_action,candidate_object,candidate_place,candidate_time,candidate_source,chosen_action,without_memory_action,goal_x,goal_y,margin,Routine_score,Investigate_score,Engage_score,Aid_score,Flee_score,Report_score\n";
    perceptions<<"seed,scenario,backend,npc,received_tick,root,subject,action,object,place,time,source,direct,weight,hops,origin_tick\n";
    consequences<<"seed,scenario,backend,npc,tick,x,y,hp,delta_hp,action,goal_x,goal_y,at_goal\n";
    physical<<"seed,scenario,backend,tick,root,subject,action,object,x,y\n";
    checks<<"seed,scenario,backend,world_digest,memory_digest,input_hash,decision_hash,matches_frozen_measurement\n";
    bool pass=true;
    for(unsigned sc:{0u,3u,6u})for(Backend backend:{Backend::Direct,Backend::Residual,Backend::Muted}){
        constexpr unsigned seed=30001;const auto record=std::find_if(expected.begin(),expected.end(),[&](const auto& r){return number(r,"seed")==seed&&r.at("scenario")==scenario_names[sc]&&r.at("backend")==backend_names[static_cast<unsigned>(backend)]&&number(r,"budget_per_npc")==4096;});
        if(record==expected.end())throw std::runtime_error("Missing prerecorded trace episode");
        auto world=std::make_unique<fiber::World>(smoke_population,seed,1);setup(*world,sc);
        Audit audit;audit.seed=seed;audit.scenario=sc;audit.backend=backend;audit.perception_trace=&perceptions;audit.latency.reserve(smoke_population*horizon/30+smoke_population);
        const auto d=Adapter::choose_dimensions(backend,4096);Adapter adapter(seed,backend,sc,4096,&audit,threshold(d,backend==Backend::Muted?6:static_cast<unsigned>(backend)));
        FullTrace trace(adapter,audit,decisions,physical,seed,sc,backend);world->memoryHook=&trace;world->memoryExperiment=true;
        for(unsigned t=0;t<horizon;++t){disturbances(*world,sc);std::array<float,smoke_population> hp{};for(unsigned i=0;i<smoke_population;++i)hp[i]=world->actors[i].hp;world->step();for(unsigned i=0;i<smoke_population;++i){const auto& a=world->actors[i];consequences<<seed<<','<<scenario_names[sc]<<','<<backend_names[static_cast<unsigned>(backend)]<<','<<i<<','<<t<<','<<world->x[i]<<','<<world->y[i]<<','<<a.hp<<','<<a.hp-hp[i]<<','<<fiber::actionName(a.mind.action)<<','<<a.goal.x<<','<<a.goal.y<<','<<(std::hypot(a.goal.x-world->x[i],a.goal.y-world->y[i])<3)<<'\n';}}
        const bool matches=world->digest()==number(*record,"world_digest")&&adapter.digest()==number(*record,"memory_digest")&&audit.input_hash==number(*record,"input_hash")&&audit.decision_hash==number(*record,"decision_hash");pass &= matches;
        checks<<seed<<','<<scenario_names[sc]<<','<<backend_names[static_cast<unsigned>(backend)]<<','<<world->digest()<<','<<adapter.digest()<<','<<audit.input_hash<<','<<audit.decision_hash<<','<<matches<<'\n';
        std::cout<<"Full trace "<<scenario_names[sc]<<' '<<backend_names[static_cast<unsigned>(backend)]<<" digest match="<<matches<<'\n';
    }
    if(!decisions||!perceptions||!consequences||!physical||!checks)throw std::runtime_error("Full trace write failed");
    if(!pass)throw std::runtime_error("Full traces do not match measured trajectories");
}
}
int main(int argc,char** argv)try{
    std::cout<<std::unitbuf;if(argc<3)throw std::runtime_error("Use --analyze output or --traces output");
    const std::filesystem::path output=argv[2];const std::string command=argv[1];
    if(command=="--analyze"){metrics(output);collisions(output);std::cout<<"Supplemental retrieval/collision metrics complete\n";return 0;}
    if(command=="--traces"){traces(output);return 0;}throw std::runtime_error("Unknown diagnostics command");
}catch(const std::exception& e){std::cerr<<"DIAGNOSTICS FAILURE: "<<e.what()<<'\n';return 1;}
