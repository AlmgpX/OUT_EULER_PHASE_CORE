// Independent reference: does not use the production phase lookup tables or bind.
#pragma once
#include <cmath>
#include <complex>
#include <numbers>
namespace reference {
inline std::complex<double> phi(unsigned q) {
    return std::exp(std::complex<double>(0., 2. * std::numbers::pi * q / 16.));
}
inline double similarity(std::uint16_t a, std::uint16_t b) {
    double sum = 0.;
    for (unsigned j = 0; j < 4; ++j) {
        const int x = (a >> (4*j)) & 15, y = (b >> (4*j)) & 15;
        sum += std::cos(2. * std::numbers::pi * (x-y) / 16.);
    }
    return sum / 4.;
}
}
