// Copyright (c) 2026 Алексей Савельев (Alex Merqury). See LICENSE.
#include "game.hpp"
#include "model.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace gate02 {
using Clock=std::chrono::steady_clock;
// Counters are supplied by the executable's global new replacement.
extern std::uint64_t new_calls();
namespace {
bool same(const Fact& a,const Fact& b,unsigned channel){for(unsigned r=0;r<(channel?6u:5u);++r)if(a.value[r]!=b.value[r])return false;return true;}
void hash_fact(std::uint64_t& h,const Fact& f){for(auto v:f.value)experiment::hash_value(h,v);experiment::hash_value(h,f.root);experiment::hash_value(h,f.tick);experiment::hash_value(h,static_cast<std::uint64_t>(f.weight));}
std::size_t tables(Backend b){return b==Backend::Float?384u:(b==Backend::Direct||b==Backend::Stock?0u:b==Backend::Xor?0u:320u);}
bool symbols(Backend b){return b!=Backend::Stock&&b!=Backend::Direct;}
}
Fact fact_from(const fiber::MemoryEvent& e) {
    Fact f;
    const unsigned place=static_cast<unsigned>(std::max(0.f,e.at.x)/128.f)+8*static_cast<unsigned>(std::max(0.f,e.at.y)/192.f);
    f.value={e.subject,e.action,e.object,static_cast<std::uint16_t>(place%64),static_cast<std::uint16_t>((e.tick/150)%4),e.source};
    f.root=e.root;f.tick=e.tick;f.weight=static_cast<std::int16_t>((e.direct?2:1)*e.polarity);return f;
}
Belief Agent::recall(unsigned n,bool missing_time,double threshold) const noexcept {
    std::array<std::uint16_t,vocabulary> ids{};if(n>ids.size())return {};for(unsigned i=0;i<n;++i)ids[i]=static_cast<std::uint16_t>(i);return recall({ids.data(),n},missing_time,threshold);
}
Belief Agent::recall(std::span<const std::uint16_t> ids,bool missing_time,double threshold) const noexcept {
    Belief belief;
    if(cue.object==65535||ids.empty()||ids.size()*3*(missing_time?4u:1u)>max_candidates)return belief;
    std::array<Fact,max_candidates> candidates{};unsigned count=0;
    for(unsigned t=0;t<(missing_time?4u:1u);++t)for(auto subject:ids)for(unsigned action=0;action<3;++action) {
        auto& f=candidates[count++];f.value={static_cast<std::uint16_t>(subject),static_cast<std::uint16_t>(action),cue.object,cue.place,static_cast<std::uint16_t>(missing_time?t:cue.time),0};
    }
    belief.relation=memory.retrieve({candidates.data(),count},0,threshold);
    if(belief.relation.index<0)return belief;
    belief.fact=candidates[static_cast<unsigned>(belief.relation.index)];
    for(unsigned source=0;source<ids.size();++source){candidates[source]=belief.fact;candidates[source].value[Source]=ids[source];}
    belief.source=memory.retrieve({candidates.data(),ids.size()},1,threshold);
    belief.accepted=belief.source.index>=0;
    if(belief.accepted)belief.fact.value[Source]=ids[static_cast<unsigned>(belief.source.index)];
    return belief;
}
void Audit::received(unsigned id,const Fact& f,fiber::Vec at,std::uint32_t tick,bool direct,unsigned hops) {
    const bool duplicate=std::any_of(perceived.begin(),perceived.end(),[&](const auto& p){return p.observer==id&&p.fact.root==f.root&&p.received/600==tick/600;});
    duplicate_roots+=duplicate;
    if(!duplicate)perceived.push_back({id,f,tick,direct,hops});hash_fact(input_hash,f);experiment::hash_value(input_hash,id);experiment::hash_value(input_hash,tick);
    if(stream)stream->push_back({id,tick,false,f,{f.value[Object],f.value[Place],f.value[Time],at,tick}});
    if(perception_trace)*perception_trace<<seed<<','<<scenario_names[scenario]<<','<<backend_names[static_cast<unsigned>(backend)]<<','<<id<<','<<tick<<','<<f.root<<','<<f.value[0]<<','<<f.value[1]<<','<<f.value[2]<<','<<f.value[3]<<','<<f.value[4]<<','<<f.value[5]<<','<<direct<<','<<f.weight<<','<<hops<<','<<f.tick<<'\n';
}
bool Audit::knows(unsigned id,const Fact& f,unsigned channel,std::uint32_t tick) const {
    int support=0;for(const auto& p:perceived)if(p.observer==id&&p.received<=tick&&p.fact.tick/600==tick/600&&same(p.fact,f,channel))support+=p.fact.weight;return support>0;
}
bool Audit::happened(const Fact& f,std::uint32_t tick) const {return std::any_of(physical.begin(),physical.end(),[&](const auto& p){return p.tick<=tick&&p.tick/600==tick/600&&same(p,f,0);});}
void Audit::assess(unsigned id,const Cue& cue,const Belief& b,std::uint32_t tick) {
    ++queries;
    const bool available=std::any_of(perceived.begin(),perceived.end(),[&](const auto& p){return p.observer==id&&p.fact.tick/600==tick/600&&p.fact.value[Object]==cue.object&&p.fact.value[Place]==cue.place&&(scenario==2||p.fact.value[Time]==cue.time)&&knows(id,p.fact,0,tick);});
    present+=available;absent+=!available;accepted+=b.accepted;
    const bool recovered=b.accepted&&knows(id,b.fact,0,tick);
    correct+=recovered;false_matches+=b.accepted&&!recovered;correct_abstentions+=!available&&!b.accepted;
    if(b.relation.index>=0){++source_queries;source_correct+=b.accepted&&knows(id,b.fact,1,tick);}
}
unsigned Adapter::choose_dimensions(Backend b,std::size_t budget,unsigned population) {
    if(!population||budget>std::numeric_limits<std::size_t>::max()/population)throw std::invalid_argument("Invalid population/budget");
    const std::size_t fixed_per_actor=sizeof(Agent)-sizeof(Memory)+2*sizeof(Transit)+sizeof(int);
    unsigned chosen=0;
    for(unsigned d=4;d<=max_dimensions;d*=2) {
        const auto global=sizeof(Adapter)+sizeof(Codec)+(symbols(b)?Codec::symbol_bytes(d,b==Backend::Xor):0)+tables(b);
        if(global>=budget*population)break;
        const auto node=(budget*population-global)/population;
        if(node>=fixed_per_actor+sizeof(Memory)+Memory::payload_bytes(b,d))chosen=d;
        if(!symbols(b))break;
    }
    if(!chosen)throw std::runtime_error("Complete algorithm does not fit budget");return chosen;
}
Adapter::Adapter(unsigned seed,Backend b,unsigned scenario,std::size_t budget,Audit* audit,double threshold,RuntimeConfig config):config_(config),backend_(b),audit_(audit),scenario_(scenario),threshold_(threshold),total_budget_(budget*config.population_size) {
    const unsigned population=config_.population_size;
    if(!population||config_.subject_limit>vocabulary||config_.search_limit>config_.subject_limit||config_.search_limit*12>max_candidates)throw std::invalid_argument("Invalid candidate configuration");
    const unsigned d=choose_dimensions(b,budget,population);
    codec_=std::make_unique<Codec>(d,Codec::mix(seed^0xc0decafef00dull),symbols(b),b==Backend::Xor);
    const auto global=sizeof(*this)+codec_->bytes()+tables(b);
    const auto node_budget=(total_budget_-global)/population-(sizeof(Agent)-sizeof(Memory)+2*sizeof(Transit)+sizeof(int));
    agents_.reserve(population);
    for(unsigned i=0;i<population;++i)agents_.emplace_back(*codec_,b,node_budget);
    outgoing_.resize(population);snapshot_.resize(population);contacts_.assign(population,-1);
    if(bytes()>total_budget_)throw std::runtime_error("Measured allocation capacities exceed total budget");
}
std::size_t Adapter::bytes() const {
    std::size_t n=sizeof(*this)+codec_->bytes()+tables(backend_)+agents_.capacity()*sizeof(Agent)+(outgoing_.capacity()+snapshot_.capacity())*sizeof(Transit)+contacts_.capacity()*sizeof(int);
    for(const auto& a:agents_)n+=a.memory.bytes()-sizeof(Memory);return n;
}
std::uint64_t Adapter::digest() const {
    std::uint64_t h=0;for(const auto& a:agents_){h=Codec::mix(h^a.memory.digest());experiment::hash_value(h,a.cue.object);experiment::hash_value(h,a.cue.place);experiment::hash_value(h,a.cue.time);}
    for(const auto& t:outgoing_)if(t.active){experiment::hash_value(h,t.event.root);experiment::hash_value(h,t.expires);experiment::hash_value(h,t.hops);}return h;
}
void Adapter::ingest(unsigned id,const fiber::MemoryEvent& e,std::uint32_t expires,unsigned hops,std::uint32_t received) {
    auto& agent=agents_[id];const auto fact=fact_from(e);
    agent.memory.advance(received);
    // Expired source assertions cannot be reintroduced into a new memory window.
    if(fact.tick/600!=received/600)return;
    const auto before=new_calls();const auto start=Clock::now();const bool stored=agent.memory.store(fact);
    const auto allocations=new_calls()-before;
    if(audit_){audit_->update_new+=allocations;audit_->update_ns+=std::chrono::duration<double,std::nano>(Clock::now()-start).count();
        const bool known_root=std::any_of(audit_->perceived.begin(),audit_->perceived.end(),[&](const auto& p){return p.observer==id&&p.fact.root==fact.root&&p.received/600==received/600;});
        if(!stored&&!known_root&&backend_!=Backend::Stock)++audit_->bloom_drops;audit_->received(id,fact,e.at,received,e.direct,hops);}
    agent.cue={fact.value[Object],fact.value[Place],fact.value[Time],e.at,received};
    // A bounded transport packet, never accessible to Agent::recall.
    if(!outgoing_[id].active || outgoing_[id].event.root!=e.root)outgoing_[id]={e,expires,hops,true};
}
void Adapter::begin(std::uint32_t tick) {
    for(auto& a:agents_)a.memory.advance(tick);
    if(scenario_!=3 || tick%6)return;
    snapshot_=outgoing_;
    for(unsigned from=0;from<agents_.size();++from) {
        const auto& packet=snapshot_[from];const int to=contacts_[from];
        if(!packet.active||packet.expires<tick||packet.hops>=3||to<0||to>=int(agents_.size()))continue;
        auto e=packet.event;e.direct=false;
        ingest(static_cast<unsigned>(to),e,packet.expires,packet.hops+1,tick);if(audit_)++audit_->rumors;
    }
    for(auto& packet:outgoing_)if(packet.expires<tick)packet.active=false;
}
void Adapter::truth(const fiber::MemoryEvent& e){if(audit_)audit_->physical.push_back(fact_from(e));}
void Adapter::perceive(std::size_t id,const fiber::MemoryEvent& e,std::uint32_t received){if(id<agents_.size())ingest(static_cast<unsigned>(id),e,received+18,0,received);}
void Adapter::adjust(std::size_t id,std::uint32_t tick,fiber::Vec,int contact,fiber::Observation& o) {
    contacts_[id]=contact;
    auto& agent=agents_[id];
    if((tick+id)%30 || agent.cue.object==65535 || tick-agent.cue.tick>600)return;
    if(audit_&&audit_->stream)audit_->stream->push_back({static_cast<unsigned>(id),tick,true,{},agent.cue});
    if(backend_==Backend::Stock)return;
    const auto before=new_calls();const auto start=Clock::now();const auto belief=agent.recall(config_.search_limit,scenario_==2,threshold_);
    const double elapsed=std::chrono::duration<double,std::nano>(Clock::now()-start).count();
    if(audit_){audit_->last_belief[id]=belief;audit_->belief_tick[id]=tick;audit_->query_new+=new_calls()-before;audit_->query_ns+=elapsed;audit_->latency.push_back(elapsed);audit_->assess(static_cast<unsigned>(id),agent.cue,belief,tick);}
    if(!o.visible&&belief.accepted) {
        if(belief.fact.value[Action]==0){const bool changed=o.danger<.58f||o.cue!=1;o.danger=std::max(o.danger,.58f);o.cue=1;o.clue=agent.cue.at;
            if(audit_&&changed&&!audit_->happened(belief.fact,tick)){
                audit_->false_believers[id]=true;
                const bool relay=std::any_of(audit_->perceived.begin(),audit_->perceived.end(),[&](const auto& p){return p.observer==id&&p.hops>0&&p.fact.weight>0&&same(p.fact,belief.fact,0);});
                const bool origin=std::any_of(audit_->perceived.begin(),audit_->perceived.end(),[&](const auto& p){return p.observer==id&&p.hops==0&&p.fact.weight>0&&same(p.fact,belief.fact,0);});
                audit_->relay_false_believers[id]=audit_->relay_false_believers[id]||(relay&&!origin);
            }
        }
        else if(belief.fact.value[Action]==1){if(o.ally>=0){o.aid=std::max(o.aid,.6f);o.cue=3;}else{o.cue=1;o.danger=std::max(o.danger,.15f);o.clue=agent.cue.at;}}
    }
    // Absent-context probes evaluate refusal and never change an action.
    if(audit_&&(tick+id)%120==0){auto saved=agent.cue;agent.cue.place=static_cast<std::uint16_t>((saved.place+1)%32);auto probe=agent.recall(config_.search_limit,scenario_==2,threshold_);audit_->assess(static_cast<unsigned>(id),agent.cue,probe,tick);agent.cue=saved;}
}
Belief Adapter::replay_query(unsigned id,std::uint32_t tick,Cue cue){auto& a=agents_[id];a.memory.advance(tick);a.cue=cue;return a.recall(config_.search_limit,scenario_==2,threshold_);}
void Adapter::decided(std::size_t id,std::uint32_t tick,fiber::Vec position,const fiber::Observation& raw,const fiber::Observation& used,const fiber::Decision& d,fiber::Vec goal) {
    if(!audit_)return;
    ++audit_->decisions;const bool changed=raw.danger!=used.danger||raw.cue!=used.cue||raw.aid!=used.aid;
    audit_->influenced+=changed;audit_->influenced_actors[id]=audit_->influenced_actors[id]||changed;
    audit_->action_changes+=d.action!=d.without_memory;
    experiment::hash_value(audit_->decision_hash,id);experiment::hash_value(audit_->decision_hash,tick);experiment::hash_value(audit_->decision_hash,d.action);experiment::hash_value(audit_->decision_hash,static_cast<std::uint64_t>(std::lround(goal.x*1000)));experiment::hash_value(audit_->decision_hash,static_cast<std::uint64_t>(std::lround(goal.y*1000)));
    if(audit_->trace&&(changed||tick%120<6)) {
        auto& stream=*audit_->trace;
        stream<<audit_->seed<<','<<scenario_names[scenario_]<<','<<backend_names[static_cast<unsigned>(backend_)]<<','<<id<<','<<tick<<','<<position.x<<','<<position.y<<','<<raw.danger<<','<<used.danger<<','<<int(raw.cue)<<','<<int(used.cue)<<','<<fiber::actionName(d.action)<<','<<goal.x<<','<<goal.y<<','<<d.margin<<','<<changed;
        for(auto score:d.scores)stream<<','<<score;stream<<','<<fiber::actionName(d.without_memory)<<'\n';
    }
}
void setup(fiber::World& world,unsigned scenario) {
    const auto population=static_cast<unsigned>(world.actors.size());
    world.fullAI=false;world.lodEnabled=false;world.mode=fiber::Mode::Overlap;world.player.hp=0;
    const auto center=world.map.sites[0].at;
    // A local test district inside the real native map; physics and navigation code unchanged.
    for(int y=int(center.y/2)-24;y<int(center.y/2)+24;++y)for(int x=int(center.x/2)-32;x<int(center.x/2)+32;++x)world.map.tiles[y*fiber::MapW+x]=0;
    for(unsigned i=0;i<population;++i) {
        auto& a=world.actors[i];const unsigned identity=(i+world.seed%population)%population;
        a.character=-1;a.team=identity<3?1:0;a.role=identity<3?fiber::Bandit:identity<7?fiber::Guard:identity<9?fiber::Healer:fiber::Villager;
        if(scenario==1){a.team=identity>=13?1:0;a.role=identity>=13?fiber::Bandit:identity<4?fiber::Guard:identity<6?fiber::Healer:fiber::Villager;}
        const float angle=float(i)*6.283185307f/population;
        const float radius=7.f+float(fiber::hash(world.seed,i,11)%8);
        world.x[i]=center.x+std::cos(angle)*radius;world.y[i]=center.y+std::sin(angle)*radius;
        world.vx[i]=world.vy[i]=0;a.hp=(identity%3==0)?48.f:88.f;a.courage=.65f;a.affinity=0;a.homeAt={world.x[i],world.y[i]};a.goal=a.homeAt;
        a.hunger=a.thirst=a.fatigue=scenario==5?.84f:.2f;a.stress=0;a.sanity=1;a.drunk=0;
        a.mind={};a.clue={};a.lastSeen=0;a.rumor=0;a.recentEvents.fill(0);a.mind.phase=static_cast<std::uint8_t>(identity);
        a.activityUntil=2000;a.life=fiber::Loiter;a.home=0;a.workSite=0;
        if(scenario==7){a.courage=.3f+fiber::random01(fiber::hash(world.seed,i,17))*.65f;a.hunger=fiber::random01(fiber::hash(world.seed,i,18))*.8f;}
    }
}
void disturbances(fiber::World& world,unsigned scenario) {
    const auto population=static_cast<unsigned>(world.actors.size());
    const auto center=world.map.sites[0].at;
    if((scenario==0||scenario==4)&&world.tick==180)for(unsigned i=0;i<population;++i)if(world.actors[i].team){world.x[i]=center.x+44;world.y[i]=center.y+float(i%5)*2;world.vx[i]=world.vy[i]=0;}
    if(scenario==4&&world.tick==420)for(unsigned i=0;i<population;++i)if(world.actors[i].team){world.x[i]=center.x-24;world.y[i]=center.y+float(i%5)*2;}
    if(scenario==3&&(world.tick==15||world.tick==75||world.tick==135)) {
        const auto speaker=static_cast<std::uint16_t>(world.seed%population);
        const auto claimant=static_cast<std::uint16_t>(world.tick==75?(speaker+1)%population:speaker);
        world.announce(claimant,static_cast<std::uint16_t>((speaker+5)%population),static_cast<std::uint16_t>((speaker+7)%population),0,(world.tick==75?0x40000000u:0x80000000u)|fiber::hash(world.seed,33),15,center,world.tick==75?-1:1);
    }
    if(scenario==6&&world.tick%30==0)for(unsigned i=0;i<population;++i)if(world.actors[i].hp>0)world.perceiveAction(static_cast<std::uint16_t>(i),static_cast<std::uint16_t>(i),2,{world.x[i],world.y[i]});
}
GameResult simulate(unsigned seed,unsigned scenario,Backend backend,std::size_t budget,double threshold,std::ofstream* trace,std::ofstream* perceptions,FrozenStream* stream) {
    GameResult result;result.seed=seed;result.scenario=scenario;result.backend=backend;result.budget_per_npc=budget;
    // Reuse immutable map/navigation/Bank construction; restore the complete public
    // simulation state before EVERY run, including the independent replay.
    struct Fixture {
        std::unique_ptr<fiber::World> world;
        std::vector<fiber::Actor> actors;
        std::vector<float> x,y,vx,vy;
        fiber::Player player;
        std::array<fiber::ResourceNode,384> resources;
        explicit Fixture(unsigned s):world(std::make_unique<fiber::World>(smoke_population,s,1)),actors(world->actors),x(world->x),y(world->y),vx(world->vx),vy(world->vy),player(world->player),resources(world->resources){}
        void restore(){auto& w=*world;w.memoryHook=nullptr;w.memoryExperiment=false;w.actors=actors;w.x=x;w.y=y;w.vx=vx;w.vy=vy;w.player=player;w.resources=resources;w.projects={};w.stockpile={};w.tick=0;w.nextEvent=1;w.timeOffset=0;w.wanted=0;w.input={};w.events={};w.blood={};w.bloodCursor=0;w.notices={};w.noticeCursor=0;w.dialogue={};}
    };
    static std::unique_ptr<Fixture> fixture;
    if(!fixture||fixture->world->seed!=seed)fixture=std::make_unique<Fixture>(seed);
    fixture->restore();auto* world=fixture->world.get();setup(*world,scenario);
    Audit audit;audit.seed=seed;audit.scenario=scenario;audit.backend=backend;audit.trace=trace;audit.perception_trace=perceptions;audit.stream=stream;audit.latency.reserve(horizon*smoke_population/30+smoke_population);
    Adapter adapter(seed,backend,scenario,budget,&audit,threshold);
    world->memoryHook=&adapter;world->memoryExperiment=backend!=Backend::Stock;
    result.dimensions=adapter.dimensions();result.resident=adapter.bytes();result.dictionary=adapter.dictionary_bytes();result.slots=adapter.event_slots();result.world_bytes=world->bytes();
    std::array<float,smoke_population> before_hp{},px{},py{};std::array<bool,smoke_population> was_at_goal{};
    bool valid=true;
    for(unsigned tick=0;tick<horizon;++tick) {
        disturbances(*world,scenario);
        for(unsigned i=0;i<smoke_population;++i){before_hp[i]=world->actors[i].hp;px[i]=world->x[i];py[i]=world->y[i];}
        world->step();result.step_ms+=world->metrics.totalMs;result.hits+=world->metrics.hits;result.heals+=world->metrics.heals;result.switches+=world->metrics.switches;result.collisions+=world->metrics.collisions;
        for(unsigned i=0;i<smoke_population;++i){const auto& a=world->actors[i];result.damage+=std::max(0.f,before_hp[i]-a.hp);result.aid+=std::max(0.f,a.hp-before_hp[i]);result.path+=std::hypot(world->x[i]-px[i],world->y[i]-py[i]);const bool arrived=std::hypot(a.goal.x-world->x[i],a.goal.y-world->y[i])<3;result.goals+=arrived&&!was_at_goal[i];was_at_goal[i]=arrived;}
        if(tick%120==0)valid &= world->valid();
    }
    for(unsigned i=0;i<smoke_population;++i){result.health+=world->actors[i].hp;result.alive+=world->actors[i].hp>0;}
    result.health/=smoke_population;result.alive/=smoke_population;
    result.world_digest=world->digest();result.memory_digest=adapter.digest();result.input_hash=audit.input_hash;result.decision_hash=audit.decision_hash;
    result.queries=audit.queries;result.correct=audit.correct;result.present=audit.present;result.false_matches=audit.false_matches;result.absent=audit.absent;result.correct_abstentions=audit.correct_abstentions;
    result.source_correct=audit.source_correct;result.source_queries=audit.source_queries;result.decisions=audit.decisions;result.influenced=audit.influenced;result.action_changes=audit.action_changes;result.rumors=audit.rumors;
    result.false_belief_fraction=std::count(audit.false_believers.begin(),audit.false_believers.end(),true)/double(smoke_population);
    result.relay_false_belief_fraction=std::count(audit.relay_false_believers.begin(),audit.relay_false_believers.end(),true)/double(smoke_population);
    result.influenced_fraction=std::count(audit.influenced_actors.begin(),audit.influenced_actors.end(),true)/double(smoke_population);
    result.p50=experiment::quantile(audit.latency,.50);result.p95=experiment::quantile(audit.latency,.95);result.p99=experiment::quantile(audit.latency,.99);
    result.query_ns=audit.query_ns;result.update_ns=audit.update_ns;result.query_new=audit.query_new;result.update_new=audit.update_new;result.bloom_drops=audit.bloom_drops;result.duplicate_roots=audit.duplicate_roots;
    result.valid=valid&&world->valid()&&result.resident<=budget*smoke_population;return result;
}
bool replay_equal(const GameResult& a,const GameResult& b) {
    return a.world_digest==b.world_digest&&a.memory_digest==b.memory_digest&&a.input_hash==b.input_hash&&a.decision_hash==b.decision_hash&&a.queries==b.queries&&a.correct==b.correct&&a.influenced==b.influenced&&a.action_changes==b.action_changes&&a.health==b.health&&a.path==b.path&&a.damage==b.damage&&a.aid==b.aid;
}
} // namespace gate02
