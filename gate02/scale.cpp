// Copyright (c) 2026 Алексей Савельев. See LICENSE.
// SCALE VALIDATION: native scheduler/physics; no changes to phase arithmetic.
#include "game.hpp"
#include "memory_audit.hpp"
#include "allocation_counter.hpp"
#include <algorithm>
#include <cmath>
#include <atomic>
#include <bit>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <unordered_set>
#include <unordered_map>
#define NOMINMAX
#include <windows.h>
#include <psapi.h>

std::atomic<std::uint64_t>& fiberAllocations=allocation::calls;
namespace gate02 {std::uint64_t new_calls(){return allocation::count();}}
using namespace gate02;
using Clock=std::chrono::steady_clock;
namespace {
#ifdef OUT_SCALE_RUNTIME_ONLY
constexpr bool external_audit=false;
#else
constexpr bool external_audit=true;
#endif
#ifdef OUT_SCALE_EXACT_RISK_AUDIT
constexpr bool exact_risk_audit=true;
#else
constexpr bool exact_risk_audit=false;
#endif
constexpr unsigned identity_slots=32, shortlist=8, budget=4096;
constexpr unsigned ledger_size=128;
constexpr std::uint16_t no_identity=65535;
double milliseconds(Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
double process_cpu_ms(){FILETIME create,exit,kernel,user;if(!GetProcessTimes(GetCurrentProcess(),&create,&exit,&kernel,&user))return -1;ULARGE_INTEGER k{},u{};k.LowPart=kernel.dwLowDateTime;k.HighPart=kernel.dwHighDateTime;u.LowPart=user.dwLowDateTime;u.HighPart=user.dwHighDateTime;return double(k.QuadPart+u.QuadPart)/10000.;}
void hash_value(std::uint64_t& h,std::uint64_t x){h=Codec::mix(h^x);}
std::uint64_t truth_key(const fiber::MemoryEvent& e){return (std::uint64_t(e.tick)<<30)|(std::uint64_t(e.subject)<<16)|(std::uint64_t(e.object)<<2)|e.action;}
bool relation(const fiber::MemoryEvent& a,const fiber::MemoryEvent& b){return a.subject==b.subject&&a.action==b.action&&a.object==b.object&&a.tick/150==b.tick/150&&int(a.at.x/128)==int(b.at.x/128)&&int(a.at.y/192)==int(b.at.y/192);}
struct Identity {std::uint16_t id=no_identity;std::uint32_t touched=0;};
struct Node {
    Agent agent;
    std::array<Identity,identity_slots> identities{};
    Transit outgoing{};
    int contact=-1;std::uint32_t contact_tick=0,epoch=0;
    unsigned known=0;std::uint64_t epoch_events=0;
    Node(const Codec& c,Backend b,std::size_t bytes):agent(c,b,bytes){}
    void advance(std::uint32_t tick){agent.memory.advance(tick);if(epoch!=tick/600){epoch=tick/600;identities={};known=0;epoch_events=0;agent.cue={};outgoing={};}}
    int token(std::uint16_t id,std::uint32_t tick){for(unsigned i=0;i<known;++i)if(identities[i].id==id){identities[i].touched=tick;return int(i);}if(known==identity_slots)return -1;identities[known]={id,tick};return int(known++);}
    unsigned candidates(std::array<std::uint16_t,shortlist>& ids) const {
        std::array<std::uint16_t,identity_slots> all{};std::iota(all.begin(),all.end(),std::uint16_t(0));
        std::sort(all.begin(),all.begin()+known,[&](auto a,auto b){return identities[a].touched!=identities[b].touched?identities[a].touched>identities[b].touched:a<b;});
        const unsigned count=std::min(shortlist,known);std::copy_n(all.begin(),count,ids.begin());return count;
    }
    Belief recall(double threshold) const {std::array<std::uint16_t,shortlist> ids{};const auto n=candidates(ids);return agent.recall({ids.data(),n},false,threshold);}
    fiber::MemoryEvent decode(const Fact& f) const {
        fiber::MemoryEvent e;e.subject=identities[f.value[Subject]].id;e.object=identities[f.value[Object]].id;e.source=identities[f.value[Source]].id;e.action=f.value[Action];e.tick=f.value[Time]*150+epoch*600;e.at=agent.cue.at;return e;
    }
};
struct Evidence {fiber::MemoryEvent event{};std::uint32_t received=0;bool physical=false;};
struct Example {bool set=false;std::uint32_t tick=0;unsigned actual=0,shadow=0;fiber::MemoryEvent recalled{},risk{};double score=0;float raw_danger=0,used_danger=0;bool supported=false,physical=false,opportunity=false;};
std::uint64_t evidence_key(const fiber::MemoryEvent& e,bool source=false){const unsigned place=(unsigned(std::max(0.f,e.at.x)/128)+8*unsigned(std::max(0.f,e.at.y)/192))%64;return std::uint64_t(e.subject)|(std::uint64_t(e.object)<<16)|(std::uint64_t(e.action)<<32)|(std::uint64_t(place)<<34)|(std::uint64_t((e.tick/150)%4)<<40)|(source?(std::uint64_t(e.source)+1)<<42:0);}
struct Support {std::int64_t perceived=0,physical=0;};
struct Evaluation {
    unsigned epoch=0;
    std::unordered_map<std::uint64_t,Support> evidence;
    std::unordered_set<std::uint32_t> roots;
    void advance(std::uint32_t tick){if(epoch!=tick/600){epoch=tick/600;evidence.clear();roots.clear();used=cursor=0;if constexpr(exact_risk_audit)exact_history.clear();}}

    std::array<Evidence,external_audit&&!exact_risk_audit?ledger_size:0> history{};
    std::vector<Evidence> exact_history;unsigned used=0,cursor=0;
    std::span<const Evidence> risk_history()const{if constexpr(exact_risk_audit)return exact_history;else return {history.data(),used};}
    std::uint64_t perceived=0,sensor_missed=0,duplicate_roots=0,identity_drops=0,root_drops=0,updates=0,queries=0;
    std::uint64_t accepted=0,correct=0,false_matches=0,source_errors=0,cue_omissions=0,candidate_omissions=0,retrieval_misses=0;
    std::uint64_t decisions=0,changed=0,opportunities=0,missed_response=0,useful=0,false_accusations=0;
    std::uint64_t reputation_commits=0,false_reputation_commits=0;
    std::uint64_t relays=0,reencounters=0,expired=0,old_claims=0,contradictions=0,ledger_evictions=0;
    std::uint64_t input_hash=1,decision_hash=1,query_allocations=0,update_allocations=0;
    double update_ms=0,query_ms=0;std::array<std::uint64_t,32> query_hist{};
    Belief last{};std::uint32_t queried_tick=~0u;
    Example useful_example{},false_example{},miss_example{};
    bool opportunity=false,last_supported=false,last_physical=false;fiber::MemoryEvent risk{};
    void remember(const fiber::MemoryEvent& e,std::uint32_t tick,bool physical){
        ++perceived;hash_value(input_hash,e.root);hash_value(input_hash,e.subject);hash_value(input_hash,e.object);hash_value(input_hash,tick);
        advance(tick);
        if(!roots.insert(e.root).second){++duplicate_roots;return;}
        if(e.tick/600!=tick/600)return;
        for(bool source:{false,true}){auto& v=evidence[evidence_key(e,source)];v.perceived+=(e.direct?2:1)*e.polarity;if(physical)v.physical+=(e.direct?2:1)*e.polarity;}
        if(e.action>=2)return; // risk history only; exact evidence index above retains arrivals too
        if constexpr(exact_risk_audit){if(e.action==0&&physical){exact_history.push_back({e,tick,physical});used=static_cast<unsigned>(exact_history.size());}}
        else{if(used==ledger_size&&history[cursor].received/600==tick/600)++ledger_evictions;
        history[cursor]={e,tick,physical};cursor=(cursor+1)%ledger_size;used=std::min(ledger_size,used+1);}
    }
    int support(const fiber::MemoryEvent& e,std::uint32_t tick,bool require_physical=false,bool source=false) const {
        if(e.tick/600!=tick/600)return 0;const auto it=evidence.find(evidence_key(e,source));return it==evidence.end()?0:int(require_physical?it->second.physical:it->second.perceived);
    }
};
struct ScaleHook final : fiber::MemoryHook {
    const Backend backend;const unsigned population,dimensions;double threshold;
    Codec codec;
    std::vector<Node> nodes;
    std::vector<Transit> snapshot;
    // These are evaluator-only. Node::recall has no reference to them or World.
    std::vector<Evaluation> eval;
    std::vector<std::uint8_t> teams;
    std::unique_ptr<std::atomic<unsigned>[]> ownership;
    std::atomic<std::uint64_t> ownership_conflicts{0};
    std::unordered_set<std::uint64_t> physical;
    std::uint64_t physical_actions=0,wrong_attacks=0;
    std::ofstream* physical_trace=nullptr;std::ofstream* witness_trace=nullptr;
    double begin_ms=0,tick_update_ms=0;std::uint64_t begin_allocations=0;
    static unsigned choose_dimensions(unsigned n,Backend b){
        unsigned chosen=0;for(unsigned d=4;d<=max_dimensions;d*=2){const auto symbols=b==Backend::Stock||b==Backend::Direct?0:Codec::symbol_bytes(d,b==Backend::Xor);const std::size_t bytes=sizeof(ScaleHook)+sizeof(Codec)+symbols+320+std::size_t(n)*(sizeof(Node)+sizeof(Transit)+Memory::payload_bytes(b,d));if(bytes<=std::size_t(n)*budget)chosen=d;if(b==Backend::Stock||b==Backend::Direct)break;}if(!chosen)throw std::runtime_error("No dimension fits complete scale model");return chosen;
    }
    ScaleHook(unsigned n,unsigned seed,Backend b,double t,const std::vector<fiber::Actor>& actors):backend(b),population(n),dimensions(choose_dimensions(n,b)),threshold(t),codec(dimensions,Codec::mix(seed^0xc0decafef00dull),b!=Backend::Direct&&b!=Backend::Stock,b==Backend::Xor),eval(n),teams(n),ownership(std::make_unique<std::atomic<unsigned>[]>(n)){
        if(n<1||n>16384)throw std::invalid_argument("SCALE population must be 1..16384");
        nodes.reserve(n);snapshot.resize(n);physical.reserve(16384);
        const std::size_t common=sizeof(*this)+codec.bytes()+320+nodes.capacity()*sizeof(Node)+snapshot.capacity()*sizeof(Transit);
        if(common>=std::size_t(n)*budget)throw std::runtime_error("Common model exceeds budget");
        const std::size_t per_memory=sizeof(Memory)+(std::size_t(n)*budget-common)/n;
        for(unsigned i=0;i<n;++i){nodes.emplace_back(codec,b,per_memory);teams[i]=actors[i].team;ownership[i].store(0);}
        if(bytes()>std::size_t(n)*budget)throw std::runtime_error("Actual capacities exceed equal memory cap");
    }
    bool parallelSafe()const override{return true;}
    bool auditMissedSensors()const override{return external_audit;}
    void enter(unsigned i){if(ownership[i].exchange(1,std::memory_order_acq_rel))++ownership_conflicts;}
    void leave(unsigned i){ownership[i].store(0,std::memory_order_release);}
    std::size_t bytes()const{std::size_t b=sizeof(*this)+codec.bytes()+320+nodes.capacity()*sizeof(Node)+snapshot.capacity()*sizeof(Transit);for(const auto& n:nodes)b+=n.agent.memory.bytes()-sizeof(Memory);return b;}
    std::size_t evaluation_bytes()const{std::size_t bytes=eval.capacity()*sizeof(Evaluation)+teams.capacity()+population*sizeof(std::atomic<unsigned>)+physical.bucket_count()*sizeof(void*)+physical.size()*(sizeof(std::uint64_t)+2*sizeof(void*));for(const auto& e:eval){bytes+=(e.evidence.bucket_count()+e.roots.bucket_count())*sizeof(void*)+e.evidence.size()*(sizeof(Support)+sizeof(std::uint64_t)+2*sizeof(void*))+e.roots.size()*(sizeof(std::uint32_t)+2*sizeof(void*));if constexpr(exact_risk_audit)bytes+=e.exact_history.capacity()*sizeof(Evidence);}return bytes;}
    bool accepts(size_t i,std::uint32_t tick,unsigned cadence)override{if((tick+i)%cadence){++eval[i].sensor_missed;return false;}return true;}
    void ingest(unsigned i,const fiber::MemoryEvent& e,std::uint32_t tick,unsigned hops,std::uint32_t expires){
        enter(i);auto& n=nodes[i];auto& a=eval[i];n.advance(tick);
        if(e.subject>=population||e.object>=population||e.source>=population||e.action>2||e.tick>tick){++a.identity_drops;leave(i);return;}
        const bool happened=external_audit&&(e.direct||physical.contains(truth_key(e)));
        if(external_audit&&witness_trace&&e.action<2)*witness_trace<<i<<','<<tick<<','<<e.tick<<','<<e.root<<','<<e.subject<<','<<e.action<<','<<e.object<<','<<e.source<<','<<e.direct<<','<<e.polarity<<','<<hops<<','<<happened<<'\n';
        const auto old_duplicates=a.duplicate_roots;if constexpr(external_audit)a.remember(e,tick,happened);else{++a.perceived;hash_value(a.input_hash,e.root);hash_value(a.input_hash,e.subject);hash_value(a.input_hash,e.object);hash_value(a.input_hash,tick);}
        if(e.tick/600!=tick/600){++a.old_claims;leave(i);return;}
        if(e.polarity<0)++a.contradictions;
        const auto old_known=n.known;
        const int subject=n.token(e.subject,tick),object=n.token(e.object,tick),source=n.token(e.source,tick);
        if(n.known==old_known&&subject>=0&&object>=0&&source>=0)++a.reencounters;
        if(subject<0||object<0||source<0){++a.identity_drops;leave(i);return;}
        auto f=fact_from(e);f.value[Subject]=static_cast<std::uint16_t>(subject);f.value[Object]=static_cast<std::uint16_t>(object);f.value[Source]=static_cast<std::uint16_t>(source);
        const auto start=Clock::now();const auto allocations=allocation::count();
        const bool stored=n.agent.memory.store(f);const auto update_ms=milliseconds(start);a.update_ms+=update_ms;tick_update_ms+=update_ms;a.update_allocations+=allocation::count()-allocations;
        ++a.updates;n.epoch_events+=stored;if(!stored&&a.duplicate_roots==old_duplicates&&backend!=Backend::Stock&&backend!=Backend::Muted)++a.root_drops;
        n.agent.cue={f.value[Object],f.value[Place],f.value[Time],e.at,tick};
        if(!n.outgoing.active||n.outgoing.event.root!=e.root)n.outgoing={e,expires,hops,true};
        leave(i);
    }
    void begin(std::uint32_t tick)override{
        tick_update_ms=0;auto start=Clock::now();auto before=allocation::count();
        if(tick%600==0){for(unsigned i=0;i<population;++i){eval[i].expired+=nodes[i].epoch_events;nodes[i].advance(tick);eval[i].advance(tick);}physical.clear();}
        if(tick%6==0){for(unsigned i=0;i<population;++i)snapshot[i]=nodes[i].outgoing;
            for(unsigned from=0;from<population;++from){const auto& packet=snapshot[from];auto& n=nodes[from];const auto to=n.contact;
                if(packet.active&&packet.expires>=tick&&packet.hops<3&&to>=0&&to<int(population)&&tick-n.contact_tick<=6){auto e=packet.event;e.direct=false;ingest(static_cast<unsigned>(to),e,tick,packet.hops+1,packet.expires);++eval[to].relays;}
                if(n.outgoing.expires<tick)n.outgoing.active=false;
            }
        }
        begin_ms+=milliseconds(start);begin_allocations+=allocation::count()-before;
    }
    void truth(const fiber::MemoryEvent& e)override{if constexpr(!external_audit)return;++physical_actions;if(e.action<2){physical.insert(truth_key(e));if(physical_trace)*physical_trace<<e.tick<<','<<e.root<<','<<e.subject<<','<<e.action<<','<<e.object<<','<<e.at.x<<','<<e.at.y<<'\n';}if(e.action==0&&e.subject<population&&e.object<population&&teams[e.subject]==teams[e.object])++wrong_attacks;}
    void perceive(size_t i,const fiber::MemoryEvent& e,std::uint32_t tick)override{ingest(static_cast<unsigned>(i),e,tick,0,tick+18);}
    void adjust(size_t i,std::uint32_t tick,fiber::Vec,int contact,fiber::Observation& o)override{
        enter(static_cast<unsigned>(i));auto& n=nodes[i];auto& a=eval[i];n.advance(tick);n.contact=contact;n.contact_tick=tick;a.opportunity=false;
        a.last_supported=a.last_physical=false;
        if((tick+i)%30){leave(static_cast<unsigned>(i));return;}
        // A risk opportunity is independent of the policy's chosen query cue.
        // Otherwise lost/overwritten cues would silently erase quality failures.
        if constexpr(external_audit)for(unsigned k=0;k<a.used;++k){const auto& e=a.risk_history()[k];if(e.physical&&e.event.action==0&&e.event.object<population&&teams[e.event.object]==teams[i]&&e.event.tick<=tick&&tick-e.event.tick<=300&&e.event.tick/600==tick/600&&a.support(e.event,tick,true)>0&&!o.visible){a.opportunity=true;a.risk=e.event;break;}}
        if(n.agent.cue.object==no_identity||tick-n.agent.cue.tick>600){a.cue_omissions+=a.opportunity;leave(static_cast<unsigned>(i));return;}
        const auto start=Clock::now();const auto allocations=allocation::count();const auto b=n.recall(threshold);
        const double elapsed=milliseconds(start);a.query_ms+=elapsed;a.query_allocations+=allocation::count()-allocations;++a.queries;
        const auto ns=std::max(1.,elapsed*1e6);const auto bin=std::min(31u,static_cast<unsigned>(std::log2(ns)));++a.query_hist[bin];a.last=b;a.queried_tick=tick;
        a.last_supported=a.last_physical=false;
        a.accepted+=b.accepted;if constexpr(external_audit)if(b.accepted){const auto decoded=n.decode(b.fact);a.last_supported=a.support(decoded,tick)>0;a.last_physical=a.support(decoded,tick,true)>0;a.correct+=a.last_supported;a.false_matches+=!a.last_supported;
            a.source_errors+=a.support(decoded,tick,false,true)<=0;
        }
        const auto object=n.identities[n.agent.cue.object].id;
        if(a.opportunity&&(!b.accepted||b.fact.value[Action]!=0)){
            if(object!=a.risk.object)++a.cue_omissions;
            else{std::array<std::uint16_t,shortlist> ids{};const auto count=n.candidates(ids);bool included=false;for(unsigned j=0;j<count;++j)included|=n.identities[ids[j]].id==a.risk.subject;if(included)++a.retrieval_misses;else ++a.candidate_omissions;}
        }
        if(backend!=Backend::Muted&&backend!=Backend::Stock&&b.accepted){o.recalledSubject=n.identities[b.fact.value[Subject]].id;o.recalledAction=b.fact.value[Action];if(!o.visible){if(b.fact.value[Action]==0){o.danger=std::max(o.danger,.58f);o.cue=1;o.clue=n.agent.cue.at;}else if(b.fact.value[Action]==1){if(o.ally>=0){o.aid=std::max(o.aid,.6f);o.cue=3;}else{o.cue=1;o.danger=std::max(o.danger,.15f);o.clue=n.agent.cue.at;}}}}
        leave(static_cast<unsigned>(i));
    }
    void reputation(size_t i,size_t,std::uint32_t tick)override{if constexpr(!external_audit)return;auto& a=eval[i];++a.reputation_commits;a.false_reputation_commits+=a.queried_tick!=tick||!a.last_physical;}
    void decided(size_t i,std::uint32_t tick,fiber::Vec,const fiber::Observation& raw,const fiber::Observation& used,const fiber::Decision& d,fiber::Vec goal)override{
        enter(static_cast<unsigned>(i));auto& a=eval[i];++a.decisions;a.changed+=d.action!=d.without_memory;
        hash_value(a.decision_hash,tick);hash_value(a.decision_hash,d.action);hash_value(a.decision_hash,static_cast<std::uint64_t>(std::llround(goal.x*1000)));hash_value(a.decision_hash,static_cast<std::uint64_t>(std::llround(goal.y*1000)));
        if constexpr(!external_audit){leave(static_cast<unsigned>(i));return;}
        const bool responded=d.action==fiber::Investigate||d.action==fiber::Report||d.action==fiber::Flee||d.action==fiber::Engage;
        a.opportunities+=a.opportunity;a.missed_response+=a.opportunity&&!responded;
        const bool recalled=a.queried_tick==tick&&a.last.accepted;
        const bool useful=recalled&&a.last.fact.value[Action]==0&&a.last_physical&&a.opportunity&&responded&&d.action!=d.without_memory;
        const bool accusation=recalled&&!a.last_physical&&a.last.fact.value[Action]==0&&!raw.visible&&used.danger>raw.danger&&(d.action==fiber::Investigate||d.action==fiber::Report);
        a.useful+=useful;a.false_accusations+=accusation;
        auto example=[&](Example& e){if(!e.set){e.set=true;e.tick=tick;e.actual=d.action;e.shadow=d.without_memory;e.score=a.last.relation.score;e.recalled=recalled?nodes[i].decode(a.last.fact):fiber::MemoryEvent{};e.risk=a.risk;e.raw_danger=raw.danger;e.used_danger=used.danger;e.supported=a.last_supported;e.physical=a.last_physical;e.opportunity=a.opportunity;}};
        if(useful)example(a.useful_example);if(accusation)example(a.false_example);if(a.opportunity&&!responded)example(a.miss_example);
        leave(static_cast<unsigned>(i));
    }
    std::uint64_t digest(bool semantic=false)const{
        std::uint64_t h=1;
        auto position=[&](fiber::Vec p){hash_value(h,std::bit_cast<std::uint32_t>(p.x));hash_value(h,std::bit_cast<std::uint32_t>(p.y));};
        for(const auto& n:nodes){hash_value(h,semantic?MemoryAudit::inspect(n.agent.memory).digest:n.agent.memory.digest());hash_value(h,n.agent.memory.retained_events());hash_value(h,n.known);hash_value(h,n.epoch);hash_value(h,n.epoch_events);for(unsigned k=0;k<n.known;++k){hash_value(h,n.identities[k].id);hash_value(h,n.identities[k].touched);}hash_value(h,n.agent.cue.object);hash_value(h,n.agent.cue.place);hash_value(h,n.agent.cue.time);hash_value(h,n.agent.cue.tick);position(n.agent.cue.at);hash_value(h,std::uint64_t(n.contact));hash_value(h,n.contact_tick);const auto& p=n.outgoing;const auto& e=p.event;hash_value(h,p.active);hash_value(h,p.expires);hash_value(h,p.hops);hash_value(h,e.root);hash_value(h,e.tick);hash_value(h,e.subject);hash_value(h,e.action);hash_value(h,e.object);hash_value(h,e.source);hash_value(h,e.direct);hash_value(h,std::uint64_t(e.polarity));position(e.at);}
        return h;
    }
};
double threshold(Backend b,unsigned dimensions){if(b==Backend::Muted)b=Backend::Residual;if(b==Backend::Stock)return 1.1;std::ifstream input("gate02/calibration/calibration.csv");std::string line;std::getline(input,line);while(std::getline(input,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);unsigned d,m;double t;if(row>>d>>m>>t&&d==dimensions&&m==static_cast<unsigned>(b))return t;}throw std::runtime_error("Missing immutable calibration");}
double quantile(std::vector<double> v,double p){if(v.empty())return 0;std::sort(v.begin(),v.end());return v[static_cast<std::size_t>(p*double(v.size()-1))];}
std::uint64_t hash_inputs(const ScaleHook& hook,bool decisions){std::uint64_t h=1;for(const auto& e:hook.eval)hash_value(h,decisions?e.decision_hash:e.input_hash);return h;}
Backend parse_backend(const std::string& s){for(unsigned i=0;i<backend_names.size();++i)if(s==backend_names[i])return static_cast<Backend>(i);throw std::runtime_error("Unknown backend");}
fiber::Vec setup_scenario(fiber::World& world){
    // A small encounter cohort inside the fully populated native world. This
    // changes circumstances/characters, never their selected actions.
    const auto center=world.map.sites[0].at;fiber::Vec base{};bool found=false;
    for(int dy=-36;dy<=36&&!found;dy+=6){base={center.x+60,center.y+float(dy)};bool clear=true;for(unsigned i=0;i<12;++i){const float a=float(i)*6.2831853f/12;const float r=i<2?float(i):10.f;clear &= world.map.clear(base.x+std::cos(a)*r,base.y+std::sin(a)*r);}if(clear)found=true;}
    if(!found)throw std::runtime_error("Native map has no clear encounter cohort placement");
    for(unsigned i=0;i<12;++i){auto& a=world.actors[i];const float angle=float(i)*6.2831853f/12;const float radius=i<2?float(i):10.f;world.x[i]=base.x+std::cos(angle)*radius;world.y[i]=base.y+std::sin(angle)*radius;world.vx[i]=world.vy[i]=0;a.character=-1;a.team=i==0?1:0;a.role=i==0?fiber::Bandit:fiber::Villager;a.homeAt=world.map.buildings[a.residence].bed;a.goal={world.x[i],world.y[i]};if(!world.map.inside(a.homeAt,a.residence))throw std::runtime_error("Scenario home/residence navigation mismatch");a.hp=100;a.activityUntil=1800;a.life=fiber::Loiter;}
    return base;
}
void circumstances(fiber::World& world,fiber::Vec encounter){
    // Native living world, no answer/action scripts. Repeated audible testimony,
    // signed retraction and stale recirculation at the speaker's actual position.
    const auto phase=world.tick%1800;
    if((phase==90||phase==900)&&world.actors[0].hp>0){auto at=phase==90?world.map.sites[4].at:encounter;if(world.map.clear(at.x,at.y)){world.x[0]=at.x;world.y[0]=at.y;world.vx[0]=world.vy[0]=0;}}
    if(phase!=15&&phase!=75&&phase!=735)return;
    for(unsigned site=0;site<8;++site){const unsigned speaker=unsigned((site*997+world.seed)%world.actors.size());const unsigned subject=(speaker+5)%unsigned(world.actors.size()),object=(speaker+7)%unsigned(world.actors.size());
        const auto claim_tick=world.tick-phase+15;const auto root=fiber::hash(world.seed,claim_tick,site,0xC1A1);
        world.announce(static_cast<std::uint16_t>(speaker),static_cast<std::uint16_t>(subject),static_cast<std::uint16_t>(object),0,phase==75?(root^0x40000000u):root,claim_tick,{world.x[speaker],world.y[speaker]},phase==75?-1:1);
    }
}
int run(unsigned population,unsigned workers,unsigned ticks,Backend backend,const std::filesystem::path& output,unsigned seed){
    if(population<12||population>16384||!ticks)throw std::invalid_argument("SCALE scenario requires 12..16384 NPCs and positive ticks");
    if(workers!=1&&workers!=4&&workers!=8)throw std::invalid_argument("Use 1,4,8 actual native workers");
    if(std::filesystem::exists(output/"summary.csv"))throw std::runtime_error("Refuse to replace previous SCALE result");
    std::filesystem::create_directories(output);
    auto world=std::make_unique<fiber::World>(population,seed,workers);world->scaleInstrumentation=true;world->lodEnabled=true;world->fullAI=false;const auto encounter=setup_scenario(*world);
    ScaleHook hook(population,seed,backend,threshold(backend,ScaleHook::choose_dimensions(population,backend)),world->actors);world->memoryHook=&hook;world->memoryExperiment=backend!=Backend::Stock;
    std::ofstream trace(output/"ticks.csv"),loads(output/"workers.csv"),examples(output/"decisions.csv");trace<<std::setprecision(12);loads<<std::setprecision(12);
    std::ofstream checkpoints(output/"checkpoints.csv");checkpoints<<"ticks,simulated_seconds,game_days,decisions,queries,risk_opportunities,missed_risk_responses,useful_risk_responses,false_accusations,reputation_commits,false_reputation_commits\n";
    std::ofstream physics(output/"physical_events.csv"),witnesses(output/"witnessed_events.csv");physics<<"tick,root,subject,action,object,x,y\n";witnesses<<"observer,received_tick,event_tick,root,subject,action,object,source,direct,polarity,hops,physically_supported\n";hook.physical_trace=&physics;hook.witness_trace=&witnesses;
    trace<<"tick,complete_tick_wall_ms,grid_wall_ms,think_wall_ms,perception_cpu_ms,memory_adapter_cpu_ms,decision_cpu_ms,movement_wall_ms,commit_wall_ms,begin_wall_ms,memory_store_ms,scenario_dispatch_wall_ms,native_step_wall_ms,decisions,scheduled_skips,probes,capped_scans,near,mid,far,sleepers,hits,heals,allocations\n";
    loads<<"worker,think_active_wall_ms,movement_active_wall_ms,think_os_cpu_ms,movement_os_cpu_ms,whole_thread_os_cpu_ms\n";
    std::array<double,32> think_load{},move_load{},think_cpu{},move_cpu{};
    std::array<std::vector<double>,12> times;for(auto& v:times)v.reserve(ticks);
    std::uint64_t decisions=0,skipped=0,probes=0,capped=0,hits=0,heals=0,socials=0,allocations=0;double total_seconds=0;bool valid=true;
    const auto cpu_start=world->workerCpuTotals();const double process_cpu_start=process_cpu_ms();const auto wall=Clock::now();
    for(unsigned tick=0;tick<ticks;++tick){auto frame=Clock::now();auto before=allocation::count();hook.tick_update_ms=0;circumstances(*world,encounter);const auto scenario_ms=milliseconds(frame),scenario_store_ms=hook.tick_update_ms;world->step();const auto complete_ms=milliseconds(frame);allocations+=allocation::count()-before;
        const auto& m=world->metrics;const std::array<double,12> t={complete_ms,m.gridMs,m.thinkMs,m.perceptionCpuMs,m.queryCpuMs,m.decisionCpuMs,m.moveMs,m.commitMs,m.beginMs,hook.tick_update_ms+scenario_store_ms,scenario_ms,m.totalMs};for(unsigned j=0;j<t.size();++j)times[j].push_back(t[j]);
        decisions+=m.decisions;skipped+=m.scheduleSkipped;probes+=m.probes;capped+=m.capped;hits+=m.hits;heals+=m.heals;socials+=m.socials;
        for(unsigned i=0;i<workers;++i){think_load[i]+=world->thinkWorkerMs[i];move_load[i]+=world->moveWorkerMs[i];think_cpu[i]+=world->thinkWorkerCpuMs[i];move_cpu[i]+=world->moveWorkerCpuMs[i];}
        trace<<tick;for(unsigned j=0;j<12;++j)trace<<','<<t[j];trace<<','<<m.decisions<<','<<m.scheduleSkipped<<','<<m.probes<<','<<m.capped<<','<<m.nearActors<<','<<m.midActors<<','<<m.farActors<<','<<m.sleepers<<','<<m.hits<<','<<m.heals<<','<<allocation::count()-before<<'\n';
        if(tick%600==0){valid &= world->valid();trace.flush();std::cout<<"population="<<population<<" workers="<<workers<<" backend="<<backend_names[static_cast<unsigned>(backend)]<<" tick="<<tick<<'/'<<ticks<<" decisions="<<decisions<<" elapsed_s="<<milliseconds(wall)/1000<<'\n';}
        if((tick+1)%36000==0||(tick+1)%43200==0){std::array<std::uint64_t,8> c{};for(const auto& e:hook.eval){c[0]+=e.queries;c[1]+=e.opportunities;c[2]+=e.missed_response;c[3]+=e.useful;c[4]+=e.false_accusations;c[5]+=e.reputation_commits;c[6]+=e.false_reputation_commits;}checkpoints<<tick+1<<','<<(tick+1)/60.<<','<<(tick+1)/43200.<<','<<decisions;for(unsigned j=0;j<7;++j)checkpoints<<','<<c[j];checkpoints<<'\n';checkpoints.flush();}
    }
    total_seconds=milliseconds(wall)/1000;valid &= world->valid()&&hook.bytes()<=std::size_t(population)*budget&&hook.ownership_conflicts.load()==0;
    const double process_cpu_end=process_cpu_ms();const auto cpu_end=world->workerCpuTotals();
    if(backend==Backend::Direct){
        std::ofstream semantic(output/"direct_state.csv"),padding(output/"padding_diagnostics.csv");
        semantic<<"npc,digest,payload,retained,cursor,events,duplicates,rescalings,strength,epoch\n";
        padding<<"npc,raw_digest,padding_digest,nonzero_padding_bytes,fact_bytes,meaningful_fact_bytes\n";
        constexpr auto mask=MemoryAudit::meaningful_bytes();const auto meaningful=std::count(mask.begin(),mask.end(),true);
        for(unsigned i=0;i<population;++i){const auto& memory=hook.nodes[i].agent.memory;const auto s=MemoryAudit::inspect(memory);
            semantic<<i<<','<<s.digest<<','<<s.payload<<','<<s.retained<<','<<s.cursor<<','<<s.summary.events<<','<<s.summary.duplicates<<','<<s.summary.rescalings<<','<<s.summary.strength<<','<<s.summary.epoch<<'\n';
            padding<<i<<','<<memory.digest()<<','<<s.padding_digest<<','<<s.nonzero_padding<<','<<sizeof(Fact)<<','<<meaningful<<'\n';}
        if(!semantic||!padding)throw std::runtime_error("Failed to write read-only direct memory diagnostics");
    }
    for(unsigned i=0;i<workers;++i)loads<<i<<','<<think_load[i]<<','<<move_load[i]<<','<<think_cpu[i]<<','<<move_cpu[i]<<','<<(cpu_start[i]>=0&&cpu_end[i]>=cpu_start[i]?cpu_end[i]-cpu_start[i]:-1)<<'\n';
    std::ofstream timing(output/"timings.csv");timing<<std::setprecision(12)<<"stage,scope,p50_ms,p95_ms,p99_ms,total_ms\n";
    const std::array<const char*,12> stage={"complete_tick","spatial_grid","think","perception","memory_adapter_query","decision","movement","commit","memory_begin","memory_store","scenario_dispatch","native_step"};
    for(unsigned i=0;i<12;++i)timing<<stage[i]<<','<<(i>=3&&i<=5?"sum_actor_elapsed":"wall")<<','<<quantile(times[i],.5)<<','<<quantile(times[i],.95)<<','<<quantile(times[i],.99)<<','<<std::accumulate(times[i].begin(),times[i].end(),0.)<<'\n';
    examples<<"kind,npc,tick,actual,without_memory,subject,action,object,source,score,supported_by_perception,physically_supported,risk_opportunity,witnessed_subject,witnessed_object,witnessed_tick,raw_danger,used_danger\n";
    Evaluation sum;std::array<std::uint64_t,32> hist{};
    // Explicit fields avoid aggregating evaluator history as if it were algorithm memory.
#define SUM(name) for(const auto& e:hook.eval)sum.name+=e.name
    SUM(perceived);SUM(sensor_missed);SUM(duplicate_roots);SUM(identity_drops);SUM(root_drops);SUM(updates);SUM(queries);SUM(accepted);SUM(correct);SUM(false_matches);SUM(source_errors);SUM(cue_omissions);SUM(candidate_omissions);SUM(retrieval_misses);SUM(decisions);SUM(changed);SUM(opportunities);SUM(missed_response);SUM(useful);SUM(false_accusations);SUM(reputation_commits);SUM(false_reputation_commits);SUM(relays);SUM(reencounters);SUM(expired);SUM(old_claims);SUM(contradictions);SUM(ledger_evictions);SUM(query_allocations);SUM(update_allocations);SUM(query_ms);SUM(update_ms);
#undef SUM
    for(unsigned i=0;i<population;++i){const auto& e=hook.eval[i];for(unsigned j=0;j<hist.size();++j)hist[j]+=e.query_hist[j];for(unsigned k=0;k<3;++k){const auto& x=k==0?e.useful_example:k==1?e.false_example:e.miss_example;if(x.set)examples<<(k==0?"useful_risk_response":k==1?"false_accusation":"missed_risk_response")<<','<<i<<','<<x.tick<<','<<fiber::actionName(x.actual)<<','<<fiber::actionName(x.shadow)<<','<<x.recalled.subject<<','<<x.recalled.action<<','<<x.recalled.object<<','<<x.recalled.source<<','<<x.score<<','<<x.supported<<','<<x.physical<<','<<x.opportunity<<','<<x.risk.subject<<','<<x.risk.object<<','<<x.risk.tick<<','<<x.raw_danger<<','<<x.used_danger<<'\n';}}
    std::ofstream query_times(output/"query_histogram.csv");query_times<<"ns_low,ns_high,count\n";for(unsigned j=0;j<hist.size();++j)query_times<<(1ull<<j)<<','<<(1ull<<(j+1))<<','<<hist[j]<<'\n';
    valid &= sum.query_allocations==0&&sum.update_allocations==0&&sum.decisions==decisions;
    PROCESS_MEMORY_COUNTERS_EX process{};process.cb=sizeof(process);GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&process),sizeof(process));
    std::ofstream relationships(output/"relationships.csv");relationships<<"npc,partner,grudge,bond_slot,peer,trust,meetings\n";
    for(unsigned i=0;i<population;++i){const auto& a=world->actors[i];for(unsigned j=0;j<a.bonds.size();++j){const auto& b=a.bonds[j];if(b.peer>=0)relationships<<i<<','<<a.partner<<','<<a.grudge<<','<<j<<','<<b.peer<<','<<b.trust<<','<<b.meetings<<'\n';}}
    std::ofstream csv(output/"summary.csv");csv<<std::setprecision(17);
    csv<<"population,workers,ticks,seed,backend,dimensions,simulated_seconds,game_days,wall_seconds,valid,ownership_conflicts,world_digest,memory_digest,input_hash,decision_hash,world_bytes,model_bytes,shared_dictionary_bytes,evaluator_bytes_estimate,process_working_set,process_private_bytes,decisions,scheduled_skips,perceived,missed_event_observations,probes,capped_scans,hits,heals,queries,updates,accepted,correct,false_matches,source_errors,cue_omissions,candidate_omissions,retrieval_misses,action_changes,risk_opportunities,missed_risk_responses,useful_risk_responses,false_accusations,wrong_attacks,expired_events,stale_claims,contradictions,relays,reencounters,identity_drops,root_filter_drops,evaluator_evictions,query_new_calls,update_new_calls,tick_new_calls,query_total_ms,update_total_ms,p50_tick_ms,p95_tick_ms,p99_tick_ms,reputation_commits,false_reputation_commits,max_tick_ms,deadline_16_67_misses,process_peak_working_set,identity_table_bytes,transport_bytes,bank_table_bytes,direct_slots_per_agent,native_social_meetings,external_audit_enabled,exact_risk_audit,process_cpu_ms,semantic_memory_digest\n";
    csv<<population<<','<<workers<<','<<ticks<<','<<seed<<','<<backend_names[static_cast<unsigned>(backend)]<<','<<hook.dimensions<<','<<ticks/60.<<','<<ticks/43200.<<','<<total_seconds<<','<<valid<<','<<hook.ownership_conflicts.load()<<','<<world->digest()<<','<<hook.digest()<<','<<hash_inputs(hook,false)<<','<<hash_inputs(hook,true)<<','<<world->bytes()<<','<<hook.bytes()<<','<<hook.codec.bytes()<<','<<hook.evaluation_bytes()<<','<<process.WorkingSetSize<<','<<process.PrivateUsage<<','<<decisions<<','<<skipped<<','<<sum.perceived<<','<<sum.sensor_missed<<','<<probes<<','<<capped<<','<<hits<<','<<heals<<','<<sum.queries<<','<<sum.updates<<','<<sum.accepted<<','<<sum.correct<<','<<sum.false_matches<<','<<sum.source_errors<<','<<sum.cue_omissions<<','<<sum.candidate_omissions<<','<<sum.retrieval_misses<<','<<sum.changed<<','<<sum.opportunities<<','<<sum.missed_response<<','<<sum.useful<<','<<sum.false_accusations<<','<<hook.wrong_attacks<<','<<sum.expired<<','<<sum.old_claims<<','<<sum.contradictions<<','<<sum.relays<<','<<sum.reencounters<<','<<sum.identity_drops<<','<<sum.root_drops<<','<<sum.ledger_evictions<<','<<sum.query_allocations<<','<<sum.update_allocations<<','<<allocations<<','<<sum.query_ms<<','<<sum.update_ms<<','<<quantile(times[0],.5)<<','<<quantile(times[0],.95)<<','<<quantile(times[0],.99)<<','<<sum.reputation_commits<<','<<sum.false_reputation_commits<<','<<*std::max_element(times[0].begin(),times[0].end())<<','<<std::count_if(times[0].begin(),times[0].end(),[](double ms){return ms>1000./60;})<<','<<process.PeakWorkingSetSize<<','<<population*identity_slots*sizeof(Identity)<<','<<population*2*sizeof(Transit)<<','<<world->bank.bytes()<<','<<hook.nodes[0].agent.memory.event_slots()<<','<<socials<<','<<external_audit<<','<<exact_risk_audit<<','<<(process_cpu_start>=0&&process_cpu_end>=process_cpu_start?process_cpu_end-process_cpu_start:-1)<<','<<hook.digest(true)<<'\n';
    if(!csv||!trace||!loads||!timing||!examples||!checkpoints)throw std::runtime_error("Failed to write SCALE evidence");
    std::cout<<"SCALE COMPLETED valid="<<valid<<" elapsed_s="<<total_seconds<<'\n';return valid?0:1;
}
int selftest(){
    if constexpr(exact_risk_audit){Evaluation e;for(unsigned i=0;i<1000;++i){fiber::MemoryEvent event{};event.root=i+1;event.action=0;event.direct=true;e.remember(event,0,true);}if(e.used!=1000||e.ledger_evictions)throw std::runtime_error("Exact external risk history lost evidence");e.advance(600);if(e.used||!e.exact_history.empty())throw std::runtime_error("Exact external risk history did not expire");}
    Codec codec(128,123);Node node(codec,Backend::Direct,4096);node.token(16383,0);node.token(4095,0);node.token(255,0);
    Fact fact{{0,0,1,2,0,2},111,0,2};node.agent.memory.store(fact);node.agent.cue={1,2,0,{},0};const auto b=node.recall(.5);
    if(!b.accepted||node.decode(b.fact).subject!=16383||node.decode(b.fact).source!=255)throw std::runtime_error("Global/local identity association failed");
    for(unsigned i=0;i<100;++i)node.token(static_cast<std::uint16_t>(i),0);std::array<std::uint16_t,shortlist> ids{};
    if(node.known!=identity_slots||node.candidates(ids)!=shortlist||node.token(60000,0)!=-1)throw std::runtime_error("Unbounded identity/candidate set");
    node.advance(600);if(node.known||node.agent.cue.object!=no_identity||!node.agent.memory.all_zero()||node.agent.memory.summary().strength)throw std::runtime_error("Expired identity aliases persisted");
    std::cout<<"SCALE ID/bounds/expiry tests PASS\n";return 0;
}
}
int main(int argc,char** argv)try{std::cout<<std::unitbuf;if(argc==2&&std::string(argv[1])=="--audit-selftest")return MemoryAudit::selftest();if(argc==2&&std::string(argv[1])=="--selftest")return selftest();if(argc!=8||std::string(argv[1])!="--run")throw std::runtime_error("Use --run population workers ticks backend output seed");return run(std::stoul(argv[2]),std::stoul(argv[3]),std::stoul(argv[4]),parse_backend(argv[5]),argv[6],std::stoul(argv[7]));}catch(const std::exception& e){std::cerr<<"SCALE FAILURE: "<<e.what()<<'\n';return 1;}
