// Copyright (c) 2026 Алексей Савельев (Alex Merqury). See LICENSE.
#pragma once
#include "out/euler_phase.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace out::associative {
constexpr unsigned roles=6, vocabulary=64, max_dimensions=1024, max_candidates=256;
enum Role : unsigned { Subject, Action, Object, Place, Time, Source };
enum class Backend : unsigned { Stock, Direct, Xor, Float, Accumulator, Phase4, Residual, Shuffled, Muted };
inline constexpr std::array<const char*,9> backend_names={"fiber_stock","direct_indexed","xor_majority","fhrr_float32","qfhrr_int16","euler_phase4","euler_residual8","euler_shuffled","euler_muted"};
struct Fact {
    std::array<std::uint16_t,roles> value{};
    std::uint32_t root{}, tick{};
    std::int16_t weight{1};
};
struct Answer { int index{-1}; double score{}, runner_up{}, confidence{}; };
struct Summary {std::uint64_t events{}, duplicates{}, rescalings{}, strength{};std::uint32_t epoch{};};
class Codec {
    unsigned dimensions_;
    std::uint64_t seed_;
    bool binary_;
    std::vector<euler::State> symbols_;
public:
    // All symbol vectors are public, immutable candidate representations, not events.
    Codec(unsigned dimensions,std::uint64_t seed,bool allocate_symbols=true,bool binary_symbols=false);
    static std::size_t symbol_bytes(unsigned d,bool binary=false) noexcept {return roles*vocabulary*(binary?(d+15)/16:d/4)*sizeof(euler::State);}
    unsigned dimensions() const noexcept {return dimensions_;}
    std::size_t bytes() const noexcept {return sizeof(*this)+symbols_.capacity()*sizeof(euler::State);}
    void encode(const Fact&,unsigned channel,bool xor_binding,std::span<euler::State> output) const noexcept;
    void encode_roles(const Fact&,unsigned role_mask,bool xor_binding,std::span<euler::State> output) const noexcept;
    static std::uint64_t mix(std::uint64_t) noexcept;
};
class Memory {
    friend struct MemoryAudit; // Read-only Gate 02 diagnostics; no layout or algorithm change.
    const Codec* codec_;
    Backend backend_;
    std::vector<std::uint8_t> data_;
    std::array<std::uint64_t,4> roots_{};
    Summary summary_{};
    std::size_t cursor_{}, count_{};
    bool seen(std::uint32_t root) noexcept;
    void reset_payload() noexcept;
    double score(unsigned channel,std::span<const euler::State> residual,std::span<const euler::State> context) const noexcept;
public:
    Memory(const Codec&,Backend,std::size_t total_node_budget);
    Memory(const Memory&)=delete;
    Memory& operator=(const Memory&)=delete;
    Memory(Memory&&) noexcept=default;
    Memory& operator=(Memory&&) noexcept=default;
    static std::size_t payload_bytes(Backend,unsigned dimensions) noexcept;
    std::size_t bytes() const noexcept {return sizeof(*this)+data_.capacity();}
    std::size_t retained_events() const noexcept {return backend_==Backend::Direct?count_:0;}
    std::size_t event_slots() const noexcept {return backend_==Backend::Direct?data_.size()/sizeof(Fact):0;}
    Backend backend() const noexcept {return backend_;}
    const Summary& summary() const noexcept {return summary_;}
    void advance(std::uint32_t tick) noexcept; // disjoint 600-tick windows, no hidden history
    bool store(const Fact&) noexcept;
    Answer retrieve(std::span<const Fact> candidates,unsigned channel,double threshold,double margin=.015) const noexcept;
    void erase() noexcept;
    std::uint64_t digest() const noexcept;
    bool all_zero() const noexcept;
    // Test seam: exercise detection of corrupted persistent memory.
    void corrupt_for_test() noexcept;
};
extern const std::array<std::int16_t,16> cosine64,sine64;
unsigned nearest_phase(std::int64_t real,std::int64_t imag) noexcept;
std::uint32_t integer_sqrt(std::uint64_t) noexcept;
} // namespace out::associative
