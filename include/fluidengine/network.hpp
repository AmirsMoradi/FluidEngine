#pragma once
#include "fluidengine/hydraulics.hpp"
#include <string>
#include <vector>
namespace fluid {
struct Node { std::string id; bool fixed{}; double elevation{}, head{}, demand_lps{}; };
enum class EdgeKind { pipe, valve, pump };
struct Pump { double shutoff_head{20}, curve_k{0.1}, max_flow_lps{10}, efficiency{0.7}; };
struct Edge { std::string id, from, to; EdgeKind kind{EdgeKind::pipe}; Pipe pipe; Pump pump; };
struct Network { Fluid fluid; std::vector<Node> nodes; std::vector<Edge> edges; };
struct NodeResult { std::string id; double head{}, pressure_kpa{}, supply_lps{}, continuity_residual_lps{}; };
struct EdgeResult { std::string id; double flow_lps{}, velocity{}, reynolds{}, friction{}, head_loss{}, pump_head{}, power_kw{}, energy_residual_m{}; };
struct Solution { std::vector<NodeResult> nodes; std::vector<EdgeResult> edges; int iterations{}; double max_residual_lps{}, max_energy_residual_m{}; std::vector<std::string> warnings; };
Solution solve(const Network& network);
}
