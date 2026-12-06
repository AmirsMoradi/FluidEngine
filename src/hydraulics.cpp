#include "fluidengine/hydraulics.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
namespace fluid {
void validate(const Fluid& f) {
    if (!(std::isfinite(f.density) && f.density > 0 && std::isfinite(f.viscosity) && f.viscosity > 0)) throw std::invalid_argument("Invalid fluid properties");
}
void validate(const Pipe& p) {
    if (!(std::isfinite(p.length) && p.length >= 0 && std::isfinite(p.diameter) && p.diameter > 0 && std::isfinite(p.roughness) && p.roughness >= 0 && p.roughness / p.diameter < 0.1 && std::isfinite(p.minor_k) && p.minor_k >= 0)) throw std::invalid_argument("Invalid pipe geometry or relative roughness >= 0.1");
}
static double colebrook(double re, double rr) {
    double x = -2.0 * std::log10(rr / 3.7 + 5.74 / std::pow(re, 0.9));
    for (int i = 0; i < 60; ++i) {
        double next = -2.0 * std::log10(rr / 3.7 + 2.51 * x / re);
        if (std::abs(next - x) < 1e-12) return 1.0 / (next * next);
        x = next;
    }
    throw std::runtime_error("Colebrook iteration did not converge");
}
double friction_factor(double re, double rr) {
    if (!(std::isfinite(re) && re >= 0 && std::isfinite(rr) && rr >= 0 && rr < 0.1)) throw std::invalid_argument("Invalid Reynolds number or relative roughness");
    if (re == 0) return 0;
    if (re <= 2300) return 64 / re;
    if (re >= 4000) return colebrook(re, rr);
    const double t = (re - 2300) / 1700;
    return std::lerp(64 / re, colebrook(re, rr), t * t * (3 - 2 * t));
}
PipeResult pipe_result(const Fluid& f, const Pipe& p, double q) {
    validate(f); validate(p);
    if (!std::isfinite(q)) throw std::invalid_argument("Nonfinite flow");
    const double area = std::numbers::pi * p.diameter * p.diameter / 4;
    const double v = q * 0.001 / area;
    const double re = f.density * std::abs(v) * p.diameter / f.viscosity;
    const double ff = friction_factor(re, p.roughness / p.diameter);
    const double h = (ff * p.length / p.diameter + p.minor_k) * v * std::abs(v) / (2 * gravity);
    if (!std::isfinite(h)) throw std::runtime_error("Nonfinite pipe loss");
    return {v, re, ff, h, f.density * gravity * h};
}
}
