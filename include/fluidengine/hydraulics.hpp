#pragma once
namespace fluid {
inline constexpr double gravity = 9.80665;
struct Fluid { double density{998.2}; double viscosity{0.001002}; };
struct Pipe { double length{10.0}; double diameter{0.05}; double roughness{0.000045}; double minor_k{0.0}; };
struct PipeResult { double velocity{}, reynolds{}, friction{}, head_loss{}, pressure_loss{}; };
void validate(const Fluid& fluid);
void validate(const Pipe& pipe);
double friction_factor(double reynolds, double relative_roughness);
PipeResult pipe_result(const Fluid& fluid, const Pipe& pipe, double flow_lps);
}
