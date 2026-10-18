// Copyright (c) 2026 Алексей Савельев (Alex Merqury). See LICENSE.
#include "game.hpp"
#include "model.hpp"
#include "allocation_counter.hpp"
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

std::atomic<std::uint64_t>& fiberAllocations=allocation::calls;
namespace gate02 {std::uint64_t new_calls(){return allocation::count();}}
using namespace gate02;
using experiment::Rng;
namespace {
using Thresholds=std::array<std::array<double,9>,9>;
unsigned di(unsigned d){unsigned i=0;for(unsigned v=4;v<d;v*=2)++i;return i;}
Fact random_fact(Rng& rng,std::uint32_t root){Fact f;f.value={static_cast<std::uint16_t>(rng.bounded(16)),static_cast<std::uint16_t>(rng.bounded(3)),static_cast<std::uint16_t>(rng.bounded(16)),static_cast<std::uint16_t>(rng.bounded(8)),static_cast<std::uint16_t>(rng.bounded(4)),static_cast<std::uint16_t>(rng.bounded(16))};f.root=root;f.tick=f.value[Time]*150;f.weight=static_cast<std::int16_t>(1+rng.bounded(2));return f;}
std::array<Fact,48> candidates(Fact context){std::array<Fact,48> out{};for(unsigned s=0;s<16;++s)for(unsigned a=0;a<3;++a){auto& f=out[s*3+a];f=context;f.value[Subject]=static_cast<std::uint16_t>(s);f.value[Action]=static_cast<std::uint16_t>(a);f.value[Source]=0;}return out;}
bool context_equal(const Fact& a,const Fact& b){return a.value[Object]==b.value[Object]&&a.value[Place]==b.value[Place]&&a.value[Time]==b.value[Time];}
bool fact_equal(const Fact& a,const Fact& b,unsigned c=0){for(unsigned r=0;r<(c?6u:5u);++r)if(a.value[r]!=b.value[r])return false;return true;}
Thresholds load_thresholds(const std::filesystem::path& path) {
    Thresholds out{};for(auto& row:out)row.fill(1.1);
    std::ifstream input(path);std::string line;std::getline(input,line);
    unsigned count=0;
    while(std::getline(input,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream s(line);unsigned d,m;double value;if(s>>d>>m>>value){if(di(d)>=9||m>=9)throw std::runtime_error("Invalid calibration");out[di(d)][m]=value;++count;}}
    if(count!=63)throw std::runtime_error("Missing frozen calibration; run --calibrate before confirmation");
    return out;
}
void calibrate(const std::filesystem::path& output) {
    std::filesystem::create_directories(output);
    std::ofstream csv(output/"calibration.csv"),raw(output/"calibration_scores.csv");csv<<std::setprecision(17);
    csv<<"dimensions,backend,threshold\n";raw<<"dimensions,backend,seed,load,absent_max_score\n";
    for(unsigned d=4;d<=1024;d*=2) {
        csv<<d<<",0,1.1\n"<<d<<",1,0.5\n";
        for(unsigned method=2;method<=6;++method) {
            std::vector<double> absent;
            for(unsigned seed=20001;seed<=20006;++seed)for(unsigned load:{1u,4u,16u,64u}) {
                Codec codec(d,Codec::mix(seed^0xc0decafef00dull),true,method==2);
                Memory memory(codec,static_cast<Backend>(method),sizeof(Memory)+Memory::payload_bytes(Backend::Float,d)+64*sizeof(Fact));
                Rng rng{Codec::mix(seed^std::uint64_t(load)*991)};std::vector<Fact> train;
                for(unsigned i=0;i<load;++i){auto f=random_fact(rng,seed*10000+i);train.push_back(f);memory.store(f);}
                for(unsigned q=0;q<16;++q) {
                    auto context=random_fact(rng,0);
                    while(std::any_of(train.begin(),train.end(),[&](const auto& f){return context_equal(f,context);}))context=random_fact(rng,0);
                    auto list=candidates(context);const auto a=memory.retrieve(list,0,-2.,0.);
                    absent.push_back(a.score);raw<<d<<','<<method<<','<<seed<<','<<load<<','<<a.score<<'\n';
                }
            }
            const double threshold=experiment::quantile(absent,.99)+1e-6;
            csv<<d<<','<<method<<','<<threshold<<'\n';
        }
        std::cout<<"Development calibration dimensions="<<d<<" complete\n";
    }
    if(!csv||!raw)throw std::runtime_error("Calibration write failed");
}
int isolation(bool mutate) {
    auto world=std::make_unique<fiber::World>(smoke_population,99991,1);setup(*world,0);
    Audit audit;Adapter adapter(99991,Backend::Residual,0,4096,&audit,.2);world->memoryHook=&adapter;world->memoryExperiment=true;
    const auto center=world->map.sites[0].at;
    world->perceiveAction(1,2,0,{center.x+200,center.y+100});
    if(mutate)adapter.perceive(0,{123,0,1,0,2,0,{center.x+200,center.y+100},true},0);
    bool hidden=true;for(unsigned i=0;i<smoke_population;++i)hidden &= adapter.memory(i).summary().events==0;
    const bool evaluator_saw=!audit.physical.empty();
    world->perceiveAction(1,2,0,{world->x[0],world->y[0]});
    bool witnessed=false;for(unsigned i=0;i<smoke_population;++i)witnessed |= adapter.memory(i).summary().events>0;
    Codec codec(64,333);Agent muted(codec,Backend::Muted,4096);
    Fact fact{{1,0,2,3,0,5},111,1,1};muted.memory.store(fact);muted.cue={2,3,0,{},1};
    const bool transport_cannot_answer=!muted.recall(smoke_population,false,.1).accepted;
    bool valid=hidden&&evaluator_saw&&witnessed&&transport_cannot_answer;
    std::cout<<"PERCEPTION ISOLATION "<<(valid?"PASS":"FAIL")<<" hidden="<<hidden<<" evaluator_truth="<<evaluator_saw<<" witnessed="<<witnessed<<" muted="<<transport_cannot_answer<<'\n';return valid?0:1;
}
struct CapacityRow {unsigned seed,d,load,method;double recall,false_rate,source_recall,ns;std::size_t bytes,slots;std::uint64_t digest,new_count,drops;bool replay;};
void capacity(const std::filesystem::path& output,const Thresholds& thresholds,unsigned start,unsigned seeds) {
    std::ofstream csv(output/"capacity.csv");csv<<std::setprecision(17)<<"seed,dimensions,load,backend,recall,false_match_rate,source_recall,query_ns,resident_node_bytes,record_slots,digest,new_calls,dedup_drops,replay\n";
    std::vector<CapacityRow> rows;
    for(unsigned d:{4u,16u,64u,256u})for(unsigned load:{1u,4u,16u,64u,256u})for(unsigned seed=start;seed<start+seeds;++seed) {
        Codec codec(d,Codec::mix(seed^0xc0decafef00dull));Rng rng{Codec::mix(seed^std::uint64_t(load)*991)};
        std::vector<Fact> train;for(unsigned i=0;i<load;++i)train.push_back(random_fact(rng,seed*10000+i));
        std::array<Fact,8> positive{},negative{};
        for(unsigned i=0;i<8;++i){positive[i]=train[rng.bounded(load)];auto context=random_fact(rng,0);while(std::any_of(train.begin(),train.end(),[&](const auto& f){return context_equal(f,context);}))context=random_fact(rng,0);negative[i]=context;}
        for(unsigned method=1;method<=6;++method) {
            Codec binary_codec(d,Codec::mix(seed^0xc0decafef00dull),true,true);
            const auto b=static_cast<Backend>(method);const auto budget=sizeof(Memory)+Memory::payload_bytes(Backend::Float,d)+64*sizeof(Fact);
            const auto& selected_codec=method==2?binary_codec:codec;
            Memory memory(selected_codec,b,budget),repeat(selected_codec,b,budget);
            for(const auto& f:train){memory.store(f);repeat.store(f);}
            unsigned correct=0,false_matches=0,sources=0;const auto before=allocation::count();const auto t=experiment::Clock::now();
            for(unsigned q=0;q<8;++q) {
                const auto list=candidates(positive[q]);const auto a=memory.retrieve(list,0,thresholds[di(d)][method]);
                if(a.index>=0) {
                    const auto selected=list[static_cast<unsigned>(a.index)];
                    const bool known=std::any_of(train.begin(),train.end(),[&](const auto& f){return fact_equal(f,selected);});correct+=known;
                    std::array<Fact,16> source_list;for(unsigned s=0;s<16;++s){source_list[s]=selected;source_list[s].value[Source]=static_cast<std::uint16_t>(s);}
                    const auto sa=memory.retrieve(source_list,1,thresholds[di(d)][method]);
                    sources+=sa.index>=0&&std::any_of(train.begin(),train.end(),[&](const auto& f){return fact_equal(f,source_list[static_cast<unsigned>(sa.index)],1);});
                }
                const auto absent=candidates(negative[q]);false_matches+=memory.retrieve(absent,0,thresholds[di(d)][method]).index>=0;
            }
            const auto hot=allocation::count()-before;const double ns=std::chrono::duration<double,std::nano>(experiment::Clock::now()-t).count()/16;
            bool replay=memory.digest()==repeat.digest();
            csv<<seed<<','<<d<<','<<load<<','<<method<<','<<correct/8.<<','<<false_matches/8.<<','<<sources/8.<<','<<ns<<','<<memory.bytes()<<','<<memory.event_slots()<<','<<memory.digest()<<','<<hot<<','<<memory.summary().duplicates<<','<<replay<<'\n';
            rows.push_back({seed,d,load,method,correct/8.,false_matches/8.,sources/8.,ns,memory.bytes(),memory.event_slots(),memory.digest(),hot,memory.summary().duplicates,replay});
            if(!replay||hot)throw std::runtime_error("Capacity deterministic/allocation invariant failed");
        }
    }
    std::ofstream summary(output/"capacity_summary.csv");summary<<std::setprecision(17)<<"dimensions,load,backend,metric,mean,ci95_low,ci95_high,paired_minus_direct,paired_ci95_low,paired_ci95_high\n";
    for(unsigned d:{4u,16u,64u,256u})for(unsigned load:{1u,4u,16u,64u,256u})for(unsigned m=1;m<=6;++m)for(unsigned k=0;k<5;++k){
        auto get=[&](const CapacityRow& r){switch(k){case 0:return r.recall;case 1:return r.false_rate;case 2:return r.source_recall;case 3:return r.ns;default:return double(r.bytes);}};
        std::vector<double> values,deltas;
        for(unsigned seed=start;seed<start+seeds;++seed){const auto a=std::find_if(rows.begin(),rows.end(),[&](const auto& r){return r.d==d&&r.load==load&&r.seed==seed&&r.method==m;});const auto b=std::find_if(rows.begin(),rows.end(),[&](const auto& r){return r.d==d&&r.load==load&&r.seed==seed&&r.method==1;});values.push_back(get(*a));deltas.push_back(get(*a)-get(*b));}
        const auto v=experiment::interval(values),delta=experiment::interval(deltas);summary<<d<<','<<load<<','<<m<<','<<std::array<const char*,5>{"recall","false_match_rate","source_recall","query_ns","resident_node_bytes"}[k]<<','<<v.mean<<','<<v.lo<<','<<v.hi<<','<<delta.mean<<','<<delta.lo<<','<<delta.hi<<'\n';
    }
    if(!csv||!summary)throw std::runtime_error("Capacity output failed");std::cout<<"Capacity sweep complete\n";
}
constexpr std::array<const char*,25> metrics={"terminal_health","survival_fraction","damage","aid","path","goal_arrivals","retrieval_recall","false_match_rate","correct_abstention_rate","source_recall","influenced_decisions","rumor_deliveries","false_belief_fraction","influenced_actor_fraction","p50_query_ns","p95_query_ns","p99_query_ns","resident_bytes","step_ms","query_new_calls","update_new_calls","bloom_drops","replay","relay_false_belief_fraction","counterfactual_action_changes"};
double metric(const GameResult& r,unsigned k) {
    switch(k){case 0:return r.health;case 1:return r.alive;case 2:return r.damage;case 3:return r.aid;case 4:return r.path;case 5:return r.goals;case 6:return r.present?double(r.correct)/r.present:0.;case 7:return r.queries?double(r.false_matches)/r.queries:0.;case 8:return r.absent?double(r.correct_abstentions)/r.absent:0.;case 9:return r.source_queries?double(r.source_correct)/r.source_queries:0.;case 10:return double(r.influenced);case 11:return double(r.rumors);case 12:return r.false_belief_fraction;case 13:return r.influenced_fraction;case 14:return r.p50;case 15:return r.p95;case 16:return r.p99;case 17:return double(r.resident);case 18:return r.step_ms;case 19:return double(r.query_new);case 20:return double(r.update_new);case 21:return double(r.bloom_drops);case 22:return r.replay?1.:0.;case 23:return r.relay_false_belief_fraction;default:return double(r.action_changes);}
}
experiment::Interval ci(std::vector<double> values,double critical=2.04523){if(values.empty())throw std::runtime_error("Missing group");if(values.size()==1)return{values[0],values[0],values[0]};return experiment::interval(values,critical);}
std::vector<double> group_values(const std::vector<GameResult>& rows,unsigned scenario,unsigned method,unsigned m,std::size_t budget){std::vector<double> out;for(const auto& r:rows)if(r.scenario==scenario&&static_cast<unsigned>(r.backend)==method&&r.budget_per_npc==budget)out.push_back(metric(r,m));return out;}
void write_interval(std::ostream& s,experiment::Interval v){s<<"{\"mean\":"<<v.mean<<",\"ci95_low\":"<<v.lo<<",\"ci95_high\":"<<v.hi<<'}';}
std::string read(const std::filesystem::path& p){std::ifstream f(p);return {std::istreambuf_iterator<char>(f),{}};}
void report(const std::filesystem::path& output,const std::vector<GameResult>& rows,const std::vector<GameResult>& frozen,unsigned start,unsigned seeds) {
    bool parity=!rows.empty();for(const auto& r:rows)parity &= r.valid&&r.replay&&r.query_new==0&&r.update_new==0;
    for(const auto& r:frozen)parity &= r.valid&&r.replay&&r.query_new==0&&r.update_new==0;
    std::array<std::vector<double>,9> health,survival,damage,arrivals,latency,false_rate;
    for(unsigned m=1;m<=8;++m)for(unsigned seed=start;seed<start+seeds;++seed) {
        std::array<double,6> totals{};unsigned count=0;
        for(const auto& r:rows)if(r.seed==seed&&static_cast<unsigned>(r.backend)==m&&r.budget_per_npc==4096){totals[0]+=r.health;totals[1]+=r.alive;totals[2]+=r.damage;totals[3]+=r.goals;totals[4]+=r.p95;totals[5]+=metric(r,7);++count;}
        if(count!=8)throw std::runtime_error("Incomplete primary scenario set");
        health[m].push_back(totals[0]/8);survival[m].push_back(totals[1]/8);damage[m].push_back(totals[2]/8);arrivals[m].push_back(totals[3]/8);latency[m].push_back(totals[4]/8);false_rate[m].push_back(totals[5]/8);
    }
    unsigned control=1;
    for(unsigned m=2;m<=4;++m){const double a=ci(health[m]).mean,b=ci(health[control]).mean;if(a>b||(a==b&&ci(latency[m]).mean<ci(latency[control]).mean))control=m;}
    std::vector<double> delta;for(unsigned i=0;i<seeds;++i)delta.push_back(health[6][i]-health[control][i]);
    const auto difference=ci(delta,2.8);
    const bool go=parity&&seeds>=30&&difference.mean>=3&&difference.lo>0&&ci(survival[6]).mean>=ci(survival[control]).mean-.01&&ci(damage[6]).mean<=ci(damage[control]).mean*1.05&&ci(arrivals[6]).mean>=ci(arrivals[control]).mean*.9&&ci(latency[6]).mean<=ci(latency[control]).mean*1.10&&ci(false_rate[6]).mean<=ci(false_rate[control]).mean+.02;
    std::ofstream json(output/"gate02_report.json"),txt(output/"gate02_report.txt");json<<std::setprecision(17);txt<<std::setprecision(8);
    const auto math=read(output/"math.json"),tests=read(output/"memory_tests.json"),machine=read(output/"machine.json"),verification=read(output/"verification.json");
    const bool algebra=math.find("\"algebra\":\"PASS\"")!=std::string::npos;
    const bool implementation=tests.find("\"pass\":true")!=std::string::npos;
    const bool isolated=verification.find("\"perception_isolation\":true")!=std::string::npos;
    bool used=false,patterns=false;for(const auto& r:rows){used|=r.backend==Backend::Residual&&r.action_changes>0;patterns|=r.backend==Backend::Residual&&r.scenario==3&&r.false_belief_fraction>=.5&&r.relay_false_belief_fraction>=.25;}
    const char* empirical=seeds<30?"NOT RUN":(go&&algebra&&implementation&&isolated?"GO":"NO-GO");
    txt<<"PERCEPTION ISOLATION "<<(verification.empty()?"NOT RUN":isolated?"PASS":"FAIL")<<"\nMEMORY RETRIEVAL MEASURED (see frozen-perception recall and errors)\n";
    json<<"{\"schema\":2,\"gate01_preserved\":true,\"algebra\":\""<<(math.empty()?"NOT RUN":algebra?"PASS":"FAIL")<<"\",\"superposition_implementation\":\""<<(tests.empty()?"NOT RUN":implementation?"PASS":"FAIL")<<"\",\"baseline_parity\":\""<<(parity?"PASS":"FAIL")<<"\",\"behavior_used_memory\":"<<(used?"true":"false")<<",\"behavioral_advantage\":\""<<empirical<<"\",\"emergent_effect\":\""<<(patterns?"EXPLORATORY":"NOT OBSERVED")<<"\",\"empirical\":\""<<empirical<<"\",\"compiler\":\""<<OUT_COMPILER<<"\",\"build\":\""<<OUT_BUILD<<"\",\"first_seed\":"<<start<<",\"seeds\":"<<seeds<<",\"population\":"<<smoke_population<<",\"ticks\":"<<horizon<<",\"game_rows\":"<<rows.size()<<",\"hardware\":"<<(machine.empty()?"null":machine)<<",\"math\":"<<(math.empty()?"null":math)<<",\"superposition_tests\":"<<(tests.empty()?"null":tests)<<",\"strongest_control\":\""<<backend_names[control]<<"\",\"paired_health_delta\":{"<<"\"mean\":"<<difference.mean<<",\"conservative_low\":"<<difference.lo<<",\"conservative_high\":"<<difference.hi<<"},\"groups\":[";
    txt<<"OUT EULER PHASE CORE — GATE 02\nALGEBRA "<<(math.empty()?"NOT RUN":algebra?"PASS":"FAIL")<<"\nSUPERPOSITION IMPLEMENTATION "<<(tests.empty()?"NOT RUN":implementation?"PASS":"FAIL")<<"\nBASELINE PARITY "<<(parity?"PASS":"FAIL")<<"\nBEHAVIORAL ADVANTAGE "<<empirical<<"\nEMERGENT EFFECT "<<(patterns?"EXPLORATORY":"NOT OBSERVED")<<"\nEMPIRICAL "<<empirical<<"\nCompiler "<<OUT_COMPILER<<" "<<OUT_BUILD<<"\nSeeds "<<start<<".."<<start+seeds-1<<"; population="<<smoke_population<<"; ticks="<<horizon<<"; rows="<<rows.size()<<"\nHardware "<<(machine.empty()?"NOT RUN":machine)<<"\nStrongest primary control: "<<backend_names[control]<<"\nResidual Euler minus control terminal health: "<<difference.mean<<" ["<<difference.lo<<", "<<difference.hi<<"] conservative paired interval.\n";
    bool first=true;
    for(std::size_t budget:{4096u,1024u})for(unsigned scenario=0;scenario<8;++scenario)for(unsigned method=0;method<9;++method) {
        auto sample=group_values(rows,scenario,method,0,budget);if(sample.empty())continue;
        if(!first)json<<',';first=false;json<<"{\"budget_per_npc\":"<<budget<<",\"scenario\":\""<<scenario_names[scenario]<<"\",\"backend\":\""<<backend_names[method]<<"\",\"metrics\":{";
        txt<<"\nbudget="<<budget<<" scenario="<<scenario_names[scenario]<<" backend="<<backend_names[method]<<'\n';
        for(unsigned k=0;k<metrics.size();++k){const auto v=ci(group_values(rows,scenario,method,k,budget));json<<(k?",":"")<<'"'<<metrics[k]<<"\":";write_interval(json,v);txt<<"  "<<metrics[k]<<" = "<<v.mean<<" ["<<v.lo<<", "<<v.hi<<"]\n";}
        json<<"},\"paired_vs_direct\":{";
        for(unsigned k=0;k<metrics.size();++k){auto a=group_values(rows,scenario,method,k,budget),b=group_values(rows,scenario,1,k,budget);for(unsigned i=0;i<a.size();++i)a[i]-=b[i];json<<(k?",":"")<<'"'<<metrics[k]<<"\":";write_interval(json,ci(a));}
        json<<"}}";
    }
    json<<"],\"perception_isolation\":\""<<(verification.empty()?"NOT RUN":isolated?"PASS":"FAIL")<<"\",\"memory_retrieval\":\"MEASURED\",\"paired_primary_vs_strongest\":{";
    for(unsigned k=0;k<metrics.size();++k){std::vector<double> deltas;for(unsigned seed=start;seed<start+seeds;++seed){double sum=0;for(const auto& r:rows)if(r.seed==seed&&r.budget_per_npc==4096){if(r.backend==Backend::Residual)sum+=metric(r,k);if(static_cast<unsigned>(r.backend)==control)sum-=metric(r,k);}deltas.push_back(sum/8);}json<<(k?",":"")<<'"'<<metrics[k]<<"\":";write_interval(json,ci(deltas));}
    json<<"},\"frozen_perception_groups\":[";first=true;
    for(unsigned scenario=0;scenario<8;++scenario)for(unsigned method=0;method<9;++method){if(!first)json<<',';first=false;json<<"{\"scenario\":\""<<scenario_names[scenario]<<"\",\"backend\":\""<<backend_names[method]<<"\",\"metrics\":{";unsigned n=0;for(unsigned k:{6u,7u,8u,9u,14u,15u,16u,17u,19u,20u,22u}){json<<(n++?",":"")<<'"'<<metrics[k]<<"\":";write_interval(json,ci(group_values(frozen,scenario,method,k,4096)));}json<<"}}";}
    json<<"],\"limitations\":[\"Native OUT FIBER game consumer, not active ragdoll validation\",\"Source retrieval is approximate provenance, not learned source reliability\",\"Phase4 sequential projection is lossy and order sensitive\",\"Bloom deduplication can drop unseen claims\",\"Disjoint memory windows, not continuous event-level TTL\",\"Collective patterns need fresh independent confirmation; no novel AI claim\",\"Primary action policy is shared authored quantized Bank, not learned by the phase operator\",\"Whole-process RSS and allocator metadata NOT RUN\",\"Experimental hook uses one worker; threaded hook validation NOT RUN\"]}\n";
    txt<<"\nInterpretation: source memory correctness, statement truth, and game utility are distinct.\nMemory used by policy: "<<(used?"YES":"NO")<<". Emergence label is exploratory only; false shared beliefs are not intelligence or a unique phase property.\nGate 01 is preserved. Detailed rows: game_runs.csv, capacity.csv, traces/*.csv.\nApproximate source roots use a Bloom filter; its false-positive drops are reported. Dynamic credibility learning NOT RUN.\nTemporary query stack upper bound 16384 bytes per serial query; complete persistent model budgets include shared symbol dictionaries and transport.\nWhole-process RSS, independent replication and threaded hook validation NOT RUN.\n";
    if(!json||!txt)throw std::runtime_error("Report write failed");
    std::cout<<"BASELINE PARITY "<<(parity?"PASS":"FAIL")<<" / BEHAVIORAL ADVANTAGE "<<empirical<<" / EMERGENT "<<(patterns?"EXPLORATORY":"NOT OBSERVED")<<'\n';
    if(!parity)throw std::runtime_error("Comparison invariant failed");
}
GameResult replay_frozen(const FrozenStream& stream,unsigned seed,unsigned scenario,Backend backend,double threshold){
    Audit audit;Adapter adapter(seed,backend,scenario,4096,&audit,threshold);
    std::vector<double> times;
    for(const auto& e:stream){
        if(!e.query){const auto& f=e.fact;fiber::MemoryEvent event{f.root,f.tick,f.value[Subject],f.value[Action],f.value[Object],f.value[Source],e.cue.at,std::abs(f.weight)==2,static_cast<std::int16_t>(f.weight<0?-1:1)};adapter.perceive(e.observer,event,e.tick);}
        else {
            const auto before=allocation::count();const auto begin=experiment::Clock::now();const auto b=adapter.replay_query(e.observer,e.tick,e.cue);const auto allocations=allocation::count()-before;
            times.push_back(std::chrono::duration<double,std::nano>(experiment::Clock::now()-begin).count());audit.query_new+=allocations;
            audit.assess(e.observer,e.cue,b,e.tick);
            auto absent=e.cue;absent.place=static_cast<std::uint16_t>((absent.place+1)%32);const auto probe=adapter.replay_query(e.observer,e.tick,absent);audit.assess(e.observer,absent,probe,e.tick);
            experiment::hash_value(audit.decision_hash,static_cast<std::uint64_t>(b.relation.index+1));experiment::hash_value(audit.decision_hash,static_cast<std::uint64_t>(b.source.index+1));
        }
    }
    GameResult r;r.seed=seed;r.scenario=scenario;r.backend=backend;r.budget_per_npc=4096;r.dimensions=adapter.dimensions();r.resident=adapter.bytes();r.input_hash=audit.input_hash;r.memory_digest=adapter.digest();r.decision_hash=audit.decision_hash;r.queries=audit.queries;r.correct=audit.correct;r.present=audit.present;r.false_matches=audit.false_matches;r.absent=audit.absent;r.correct_abstentions=audit.correct_abstentions;r.source_queries=audit.source_queries;r.source_correct=audit.source_correct;r.query_new=audit.query_new;r.update_new=audit.update_new;r.valid=r.resident<=4096*smoke_population;r.p50=experiment::quantile(times,.5);r.p95=experiment::quantile(times,.95);r.p99=experiment::quantile(times,.99);return r;
}
void run(const std::filesystem::path& output,const Thresholds& thresholds,unsigned start,unsigned seeds,bool smoke) {
    std::filesystem::create_directories(output/"traces");
    std::ofstream csv(output/"game_runs.csv"),trace(output/"traces/decisions.csv"),perceptions(output/"traces/perceptions.csv"),fixed(output/"frozen_perception.csv");csv<<std::setprecision(17);fixed<<std::setprecision(17);
    csv<<"seed,scenario,backend,budget_per_npc,dimensions,resident_bytes,dictionary_bytes,direct_slots,world_bytes,world_digest,memory_digest,input_hash,decision_hash,queries,present,correct,false_matches,absent,correct_abstentions,source_queries,source_correct,decisions,influenced,rumors,hits,heals,switches,collisions,query_new,update_new,bloom_drops,duplicate_roots,terminal_health,survival,damage,aid,path,goals,false_belief_fraction,influenced_fraction,p50_ns,p95_ns,p99_ns,query_ns,update_ns,step_ms,valid,replay,relay_false_belief_fraction,counterfactual_action_changes\n";
    fixed<<"seed,scenario,backend,dimensions,resident_bytes,input_hash,decision_hash,memory_digest,queries,present,correct,false_matches,absent,correct_abstentions,source_queries,source_correct,p50_ns,p95_ns,p99_ns,query_new,update_new,valid,replay\n";
    trace<<"seed,scenario,backend,npc,tick,x,y,raw_danger,used_danger,raw_cue,used_cue,action,goal_x,goal_y,decision_margin,memory_changed_observation,Routine_score,Investigate_score,Engage_score,Aid_score,Flee_score,Report_score,without_memory_action\n";
    perceptions<<"seed,scenario,backend,npc,tick,root,subject,action,object,place,time,source,direct,weight,hops,origin_tick\n";
    std::vector<GameResult> rows,frozen_rows;rows.reserve(seeds*80);frozen_rows.reserve(seeds*72);
    for(unsigned seed=start;seed<start+seeds;++seed)for(unsigned scenario=0;scenario<8;++scenario)for(unsigned order=0;order<9;++order) {
        const auto method=(order+seed)%9;const auto backend=static_cast<Backend>(method);const auto d=Adapter::choose_dimensions(backend,4096);
        const auto calibration_method=method>=7?6:method;const double threshold=thresholds[di(d)][calibration_method];
        const bool keep_trace=seed==start&&(scenario==0||scenario==3||scenario==6)&&(method==1||method==6||method==8);
        FrozenStream stream;
        auto first=simulate(seed,scenario,backend,4096,threshold,keep_trace?&trace:nullptr,keep_trace?&perceptions:nullptr,method==0?&stream:nullptr);
        const auto second=simulate(seed,scenario,backend,4096,threshold);first.replay=replay_equal(first,second);rows.push_back(first);
        if(method==0){std::uint64_t expected=0;for(unsigned m=0;m<9;++m){const auto fb=static_cast<Backend>(m);const unsigned fd=Adapter::choose_dimensions(fb,4096);const double ft=thresholds[di(fd)][m>=7?6:m];auto f=replay_frozen(stream,seed,scenario,fb,ft),g=replay_frozen(stream,seed,scenario,fb,ft);f.replay=replay_equal(f,g);if(m==0)expected=f.input_hash;f.valid &= f.input_hash==expected;frozen_rows.push_back(f);}}
        if(order==8)std::cout<<"Game seed="<<seed<<" scenario="<<scenario_names[scenario]<<" all backends/replays complete\n";
    }
    if(!smoke)for(unsigned seed=start;seed<start+seeds;++seed)for(unsigned method=1;method<=6;++method) {
        const auto backend=static_cast<Backend>(method);const auto d=Adapter::choose_dimensions(backend,1024);const auto threshold=thresholds[di(d)][method];
        auto a=simulate(seed,6,backend,1024,threshold);auto b=simulate(seed,6,backend,1024,threshold);a.replay=replay_equal(a,b);rows.push_back(a);
    }
    for(const auto& r:rows)csv<<r.seed<<','<<scenario_names[r.scenario]<<','<<backend_names[static_cast<unsigned>(r.backend)]<<','<<r.budget_per_npc<<','<<r.dimensions<<','<<r.resident<<','<<r.dictionary<<','<<r.slots<<','<<r.world_bytes<<','<<r.world_digest<<','<<r.memory_digest<<','<<r.input_hash<<','<<r.decision_hash<<','<<r.queries<<','<<r.present<<','<<r.correct<<','<<r.false_matches<<','<<r.absent<<','<<r.correct_abstentions<<','<<r.source_queries<<','<<r.source_correct<<','<<r.decisions<<','<<r.influenced<<','<<r.rumors<<','<<r.hits<<','<<r.heals<<','<<r.switches<<','<<r.collisions<<','<<r.query_new<<','<<r.update_new<<','<<r.bloom_drops<<','<<r.duplicate_roots<<','<<r.health<<','<<r.alive<<','<<r.damage<<','<<r.aid<<','<<r.path<<','<<r.goals<<','<<r.false_belief_fraction<<','<<r.influenced_fraction<<','<<r.p50<<','<<r.p95<<','<<r.p99<<','<<r.query_ns<<','<<r.update_ns<<','<<r.step_ms<<','<<r.valid<<','<<r.replay<<','<<r.relay_false_belief_fraction<<','<<r.action_changes<<'\n';
    for(const auto& r:frozen_rows)fixed<<r.seed<<','<<scenario_names[r.scenario]<<','<<backend_names[static_cast<unsigned>(r.backend)]<<','<<r.dimensions<<','<<r.resident<<','<<r.input_hash<<','<<r.decision_hash<<','<<r.memory_digest<<','<<r.queries<<','<<r.present<<','<<r.correct<<','<<r.false_matches<<','<<r.absent<<','<<r.correct_abstentions<<','<<r.source_queries<<','<<r.source_correct<<','<<r.p50<<','<<r.p95<<','<<r.p99<<','<<r.query_new<<','<<r.update_new<<','<<r.valid<<','<<r.replay<<'\n';
    if(!csv||!trace||!perceptions||!fixed)throw std::runtime_error("Game logs write failed");report(output,rows,frozen_rows,start,seeds);
}
}
int main(int argc,char** argv)try {
    std::cout<<std::unitbuf;
    if(argc<2)throw std::runtime_error("Use --fiber-selftest, --isolation, --calibrate, --smoke or --run");
    const std::string mode=argv[1];const std::filesystem::path output=argc>2?argv[2]:"results/gate02";
    if(mode=="--fiber-selftest")return fiber::selftest();
    if(mode=="--isolation"||mode=="--mutate-isolation")return isolation(mode=="--mutate-isolation");
    if(mode=="--calibrate"){calibrate(output);return 0;}
    const auto thresholds=load_thresholds("gate02/calibration/calibration.csv");
    if(mode=="--smoke"){std::filesystem::create_directories(output);run(output,thresholds,29001,1,true);return 0;}
    if(mode=="--run"){std::filesystem::create_directories(output);capacity(output,thresholds,30001,30);run(output,thresholds,30001,30,false);return 0;}
    throw std::runtime_error("Unknown mode");
}catch(const std::exception& e){std::cerr<<"GATE02 FAILURE: "<<e.what()<<'\n';return 2;}
