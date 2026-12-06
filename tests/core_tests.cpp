#include "fluidengine/engineering.hpp"
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>
using namespace fluid;
void check(bool condition,const char* msg){if(!condition)throw std::runtime_error(msg);}
void near(double a,double b,double tol,const char* msg){check(std::abs(a-b)<=tol,msg);}
int main(){try{
 Fluid f; Pipe p{10,.05,0,0}; auto x=pipe_result(f,p,.001);check(x.reynolds<2300,"laminar");near(x.pressure_loss,128*f.viscosity*p.length*1e-6/(std::numbers::pi*std::pow(p.diameter,4)),1e-8,"Hagen-Poiseuille");near(pipe_result(f,p,-1).head_loss,-pipe_result(f,p,1).head_loss,1e-10,"reverse flow");near(pipe_result(f,p,0).head_loss,0,0,"zero flow");double ff=friction_factor(1e5,.001);near(1/std::sqrt(ff)+2*std::log10(.001/3.7+2.51/(1e5*std::sqrt(ff))),0,1e-10,"Colebrook residual");
 Network n{f,{{"A",true,0,20,0},{"B",false,0,0,2}},{{"P","A","B",EdgeKind::pipe,p,{}}}};auto s=solve(n);near(s.edges[0].flow_lps,2,1e-7,"single pipe demand");near(s.nodes[1].head,20-pipe_result(f,p,2).head_loss,1e-6,"single pipe head");
 n.edges.push_back({"P2","A","B",EdgeKind::pipe,p,{}});s=solve(n);near(s.edges[0].flow_lps,1,1e-7,"parallel symmetry");near(s.edges[1].flow_lps,1,1e-7,"parallel symmetry2");
 n.nodes.push_back({"C",false,0,0,1});n.edges.push_back({"P3","B","C",EdgeKind::pipe,p,{}});n.edges.push_back({"P4","A","C",EdgeKind::pipe,p,{}});s=solve(n);check(s.max_residual_lps<=1e-7&&s.max_energy_residual_m<=1e-5,"loop residuals");
 Network pump{f,{{"A",true,0,0,0},{"B",true,0,10,0}},{{"M","A","B",EdgeKind::pump,{0,.1,0,0},{20,.4,7,.8}}}};s=solve(pump);near(s.edges[0].flow_lps,5,1e-8,"pump intersection");
 auto d=drain(1,.02,.6,1,0);near(d.volume_l,1000,1e-8,"drain volume");near(d.samples.back().level_m,0,1e-12,"drain final");auto w=surge(f,100,1000,1,.1,200);near(w.delta_pressure_kpa,998.2,1e-8,"Joukowsky");check(w.rapid,"rapid closure");auto sel=select_pumps(f,10,.1,4,1000,.2,3,0.5,{{"M",{20,.3,8,.8},2}});near(sel[0].flow_lps,5,1e-8,"pump selection");check(sel[0].eligible,"selection eligibility");auto opt=optimize_diameters(f,p,2,0,.8,1000,.2,5,10,{.04,.08},{0,0});check(opt[0].diameter==.08,"energy ranking");
 bool failed=false;try{n.nodes.push_back({"D",false,0,0,0});solve(n);}catch(const std::invalid_argument&){failed=true;}check(failed,"disconnected validation");std::cout<<"All core checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
