#pragma once
#include "fluidengine/network.hpp"
#include <optional>
#include <vector>
namespace fluid {
struct Candidate { std::string id; Pump pump; double npshr_m{}; };
struct Selection { std::string id; double flow_lps{}, head_m{}, power_kw{}, annual_kwh{}, annual_cost{}, npsh_margin_m{}; bool has_npsh{}, within_curve{}, meets_target{}, eligible{}; };
std::vector<Selection> select_pumps(const Fluid&, double static_head, double resistance, double target, double hours, double tariff, std::optional<double> npsha, double required_margin, const std::vector<Candidate>&);
struct DrainSample { double time_s{}, level_m{}, flow_lps{}; };
struct DrainResult { double time_s{}, volume_l{}, initial_flow_lps{}; std::vector<DrainSample> samples; };
DrainResult drain(double tank_area, double outlet_diameter, double discharge_coefficient, double initial_level, double final_level);
struct SurgeResult { double delta_pressure_kpa{}, delta_head_m{}, critical_time_s{}, estimated_peak_gauge_kpa{}, estimated_min_gauge_kpa{}; bool rapid{}; };
SurgeResult surge(const Fluid&, double length, double wave_speed, double velocity_change, double closure_time, double initial_gauge_kpa);
struct DiameterOption { double diameter{}, velocity{}, head_loss{}, power_kw{}, annual_kwh{}, total_cost{}; bool eligible{}; };
std::vector<DiameterOption> optimize_diameters(const Fluid&, Pipe, double flow_lps, double static_head, double efficiency, double hours, double tariff, double years, double max_velocity, const std::vector<double>& diameters, const std::vector<double>& installed_costs);
}
