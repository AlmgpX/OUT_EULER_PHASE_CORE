// Copyright (c) 2026 Алексей Савельев (Alex Merqury). See LICENSE.
#include "out/euler_phase.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace out::euler {
// Opposite entries are bit-exact negatives. No runtime trigonometry here.
const std::array<double, 16> cosine = {1., .9238795325112867, .7071067811865476,
    .3826834323650898, 0., -.3826834323650898, -.7071067811865476, -.9238795325112867,
    -1., -.9238795325112867, -.7071067811865476, -.3826834323650898,
    0., .3826834323650898, .7071067811865476, .9238795325112867};
const std::array<double, 16> sine = {0., .3826834323650898, .7071067811865476,
    .9238795325112867, 1., .9238795325112867, .7071067811865476, .3826834323650898,
    0., -.3826834323650898, -.7071067811865476, -.9238795325112867,
    -1., -.9238795325112867, -.7071067811865476, -.3826834323650898};
Context::Context(State key, Coordinates p) : key_(key), permutation_(p) {
    unsigned mask = 0;
    for (auto j : p) {
        if (j > 3 || (mask & (1u << j))) throw std::invalid_argument("Context permutation must be bijective");
        mask |= 1u << j;
    }
}
State Context::encode(State q) const noexcept {
    const auto in = unpack(bind(q, key_));
    Coordinates r{};
    for (unsigned j = 0; j < 4; ++j) r[j] = in[permutation_[j]];
    return pack(r);
}
State Context::decode(State q) const noexcept {
    const auto in = unpack(q);
    Coordinates r{};
    for (unsigned j = 0; j < 4; ++j) r[permutation_[j]] = in[j];
    return unbind(pack(r), key_);
}
State directed_bind(State a, State b, const Context& ar, const Context& br) noexcept {
    return bind(ar.encode(a), br.encode(b));
}
State recover_subject(State r, State b, const Context& ar, const Context& br) noexcept {
    return ar.decode(unbind(r, br.encode(b)));
}
State recover_object(State r, State a, const Context& ar, const Context& br) noexcept {
    return br.decode(unbind(r, ar.encode(a)));
}
double phase_similarity(State a, State b) noexcept {
    const auto d = unpack(unbind(a, b));
    double r = 0.;
    for (auto q : d) r += cosine[q];
    return r * .25;
}
bool EvidenceAccumulator::accumulate(EvidenceEvent e) noexcept {
    if (count_ == capacity || !std::isfinite(e.strength) || e.strength <= 0. ||
        !std::isfinite(strength_ + e.strength)) return false;
    auto q = unpack(e.phase);
    for (unsigned j = 0; j < 4; ++j) {
        real_[j] += e.strength * cosine[q[j]];
        imag_[j] += e.strength * sine[q[j]];
    }
    events_[count_++] = e;
    strength_ += e.strength;
    return true;
}
EvidenceResult EvidenceAccumulator::result() const noexcept {
    EvidenceResult r{};
    r.total_strength = strength_;
    r.event_count = count_;
    Coordinates q{};
    double mean = 0.;
    for (unsigned j = 0; j < 4; ++j) {
        r.magnitude[j] = std::hypot(real_[j], imag_[j]);
        mean += r.magnitude[j] * .25;
        if (r.magnitude[j] > 1e-12 * strength_) {
            double angle = std::atan2(imag_[j], real_[j]);
            if (angle < 0) angle += 2. * std::numbers::pi;
            r.phase_radians[j] = angle;
            q[j] = static_cast<std::uint8_t>(std::llround(angle * 8. / std::numbers::pi) & 15);
            r.defined_mask |= static_cast<std::uint8_t>(1u << j);
        }
    }
    r.quantized_phase = pack(q);
    r.conflict_strength = std::max(0., strength_ - mean);
    for (std::size_t i = 0; i < count_; ++i) {
        bool first = true;
        for (std::size_t k = 0; k < i; ++k) if (events_[k].source_id == events_[i].source_id) first = false;
        r.unique_sources += first;
    }
    return r;
}
} // namespace out::euler
