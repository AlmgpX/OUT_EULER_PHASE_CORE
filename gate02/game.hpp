// Copyright (c) 2026 Алексей Савельев (Alex Merqury). See LICENSE.
#pragma once
#include "fiber.hpp"
#include "out/associative_memory.hpp"
#include <array>
#include <chrono>
#include <fstream>
#include <memory>
#include <limits>
#include <string>
#include <vector>

namespace gate02 {
using namespace out::associative;
// Historical smoke fixture defaults; never a production population bound.
inline constexpr unsigned smoke_population=16,horizon=720;
struct RuntimeConfig {unsigned population_size=smoke_population,subject_limit=16,search_limit=16;};
inline constexpr std::array<const char*,8> scenario_names={"delayed_threat","reversed_roles","partial_context","rumor_conflict","relocation","competing_needs","interference","novel_combinations"};
struct Cue {std::uint16_t object{65535},place{},time{};fiber::Vec at{};std::uint32_t tick{};};
struct Belief {Answer relation{},source{};Fact fact{};bool accepted{};};
struct Agent {
    Cue cue;
    Memory memory;
    Agent(const Codec& codec,Backend b,std::size_t budget):memory(codec,b,budget){}
    // This function cannot access World, transport packets, or evaluator history.
    Belief recall(std::span<const std::uint16_t> candidates,bool missing_time,double threshold) const noexcept;
    Belief recall(unsigned candidate_count,bool missing_time,double threshold) const noexcept;
};
struct Transit {fiber::MemoryEvent event{};std::uint32_t expires{};unsigned hops{};bool active{};};
struct Percept {unsigned observer;Fact fact;std::uint32_t received;bool direct;unsigned hops;};
struct FrozenEntry {unsigned observer{};std::uint32_t tick{};bool query{};Fact fact{};Cue cue{};};
using FrozenStream=std::vector<FrozenEntry>;
struct Audit {
    std::vector<Percept> perceived;
    std::vector<Fact> physical;
    std::uint64_t input_hash{1469598103934665603ull},decision_hash{1469598103934665603ull};
    std::uint64_t queries{},present{},correct{},accepted{},false_matches{},absent{},correct_abstentions{},source_correct{},source_queries{};
    std::uint64_t decisions{},influenced{},action_changes{},rumors{},duplicate_roots{},bloom_drops{},query_new{},update_new{};
    std::vector<bool> false_believers,influenced_actors;
    std::vector<bool> relay_false_believers;
    // External trace instrumentation only. Agent::recall cannot read Audit.
    std::vector<Belief> last_belief;
    std::vector<std::uint32_t> belief_tick;
    explicit Audit(unsigned n=smoke_population):false_believers(n),influenced_actors(n),relay_false_believers(n),last_belief(n),belief_tick(n,std::numeric_limits<std::uint32_t>::max()){}
    double query_ns{},update_ns{};
    std::vector<double> latency;
    std::ofstream* trace{};
    std::ofstream* perception_trace{};
    unsigned seed{},scenario{};Backend backend{};
    FrozenStream* stream{};
    void received(unsigned,const Fact&,fiber::Vec,std::uint32_t,bool,unsigned);
    bool knows(unsigned,const Fact&,unsigned,std::uint32_t) const;
    bool happened(const Fact&,std::uint32_t) const;
    void assess(unsigned,const Cue&,const Belief&,std::uint32_t);
};
class Adapter final : public fiber::MemoryHook {
    RuntimeConfig config_;
    Backend backend_;
    std::unique_ptr<Codec> codec_;
    std::vector<Agent> agents_;
    std::vector<Transit> outgoing_,snapshot_;
    std::vector<int> contacts_;
    Audit* audit_;
    unsigned scenario_;
    double threshold_;
    std::size_t total_budget_;
    void ingest(unsigned,const fiber::MemoryEvent&,std::uint32_t,unsigned,std::uint32_t);
public:
    Adapter(unsigned seed,Backend,unsigned scenario,std::size_t budget_per_npc,Audit*,double threshold,RuntimeConfig config={});
    static unsigned choose_dimensions(Backend,std::size_t budget_per_npc,unsigned population_size=smoke_population);
    unsigned dimensions() const {return codec_->dimensions();}
    std::size_t bytes() const;
    std::size_t dictionary_bytes() const {return codec_->bytes();}
    std::size_t event_slots() const {return agents_[0].memory.event_slots();}
    std::size_t total_budget() const {return total_budget_;}
    std::uint64_t digest() const;
    const Memory& memory(unsigned i) const {return agents_[i].memory;}
    Belief replay_query(unsigned id,std::uint32_t tick,Cue cue);
    void begin(std::uint32_t tick) override;
    void truth(const fiber::MemoryEvent&) override;
    void perceive(std::size_t,const fiber::MemoryEvent&,std::uint32_t received_tick) override;
    void adjust(std::size_t,std::uint32_t,fiber::Vec,int,fiber::Observation&) override;
    void decided(std::size_t,std::uint32_t,fiber::Vec,const fiber::Observation&,const fiber::Observation&,const fiber::Decision&,fiber::Vec) override;
};
struct GameResult {
    unsigned seed{},scenario{},dimensions{};Backend backend{};
    std::size_t budget_per_npc{},resident{},dictionary{},slots{},world_bytes{};
    std::uint64_t world_digest{},memory_digest{},input_hash{},decision_hash{},queries{},correct{},present{},false_matches{},absent{},correct_abstentions{},source_correct{},source_queries{};
    std::uint64_t decisions{},influenced{},action_changes{},rumors{},hits{},heals{},switches{},collisions{},query_new{},update_new{},bloom_drops{},duplicate_roots{};
    double health{},alive{},damage{},aid{},path{},goals{},false_belief_fraction{},relay_false_belief_fraction{},influenced_fraction{},p50{},p95{},p99{},query_ns{},update_ns{},step_ms{};
    bool valid{},replay{};
};
Fact fact_from(const fiber::MemoryEvent&);
void setup(fiber::World&,unsigned scenario);
void disturbances(fiber::World&,unsigned scenario);
GameResult simulate(unsigned seed,unsigned scenario,Backend,std::size_t budget,double threshold,std::ofstream* trace=nullptr,std::ofstream* perceptions=nullptr,FrozenStream* stream=nullptr);
bool replay_equal(const GameResult&,const GameResult&);
} // namespace gate02
