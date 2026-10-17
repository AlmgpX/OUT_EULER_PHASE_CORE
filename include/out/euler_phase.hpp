// Copyright (c) 2026 Алексей Савельев (Alex Merqury). See LICENSE.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace out::euler {
using State = std::uint16_t;
using Coordinates = std::array<std::uint8_t, 4>;
// q0 occupies bits 0..3. Coordinates are reduced modulo 16.
constexpr State pack(Coordinates q) noexcept {
    State r = 0;
    for (unsigned j = 0; j < 4; ++j)
        r = static_cast<State>(r | ((q[j] & 15u) << (4u * j)));
    return r;
}
constexpr Coordinates unpack(State q) noexcept {
    Coordinates r{};
    for (unsigned j = 0; j < 4; ++j) r[j] = (q >> (4u * j)) & 15u;
    return r;
}
constexpr State bind(State a, State b) noexcept {
    State r = 0;
    for (unsigned s = 0; s < 16; s += 4)
        r = static_cast<State>(r | (((((a >> s) & 15u) + ((b >> s) & 15u)) & 15u) << s));
    return r;
}
constexpr State unbind(State a, State b) noexcept {
    State r = 0;
    for (unsigned s = 0; s < 16; s += 4)
        r = static_cast<State>(r | (((((a >> s) & 15u) + 16u - ((b >> s) & 15u)) & 15u) << s));
    return r;
}
constexpr State opposite(State q) noexcept { return bind(q, 0x8888); }
// permutation[j] selects the input coordinate for output j. Validated once.
class Context {
public:
    explicit Context(State key = 0, Coordinates permutation = {0, 1, 2, 3});
    State encode(State q) const noexcept;
    State decode(State q) const noexcept;
    State key() const noexcept { return key_; }
    const Coordinates& permutation() const noexcept { return permutation_; }
private:
    State key_;
    Coordinates permutation_;
};
State directed_bind(State subject, State object, const Context& subject_role,
                    const Context& object_role) noexcept;
State recover_subject(State relation, State object, const Context& subject_role,
                      const Context& object_role) noexcept;
State recover_object(State relation, State subject, const Context& subject_role,
                     const Context& object_role) noexcept;

extern const std::array<double, 16> cosine;
extern const std::array<double, 16> sine;
double phase_similarity(State a, State b) noexcept; // mean cos(delta), [-1, 1]

struct EvidenceEvent {
    State phase{};
    double strength{};
    std::uint64_t source_id{};
    std::uint64_t cause_id{};
};
struct EvidenceResult {
    State quantized_phase{};
    std::uint8_t defined_mask{}; // zero resultant has no defined angle
    std::array<double, 4> phase_radians{}, magnitude{};
    double total_strength{}, conflict_strength{}; // total minus mean magnitude
    std::size_t event_count{}, unique_sources{};
};
class EvidenceAccumulator {
public:
    static constexpr std::size_t capacity = 64;
    // Rejects invalid weights, overflow and capacity exhaustion without mutation.
    bool accumulate(EvidenceEvent event) noexcept;
    EvidenceResult result() const noexcept;
    std::span<const EvidenceEvent> events() const noexcept { return {events_.data(), count_}; }
private:
    std::array<EvidenceEvent, capacity> events_{};
    std::array<double, 4> real_{}, imag_{};
    double strength_{};
    std::size_t count_{};
};
} // namespace out::euler
