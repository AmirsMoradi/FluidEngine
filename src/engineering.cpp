#include "fluidengine/engineering.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
namespace fluid {
namespace { void require(bool b) { if(!b) throw std::invalid_argument("Invalid engineering input"); } bool nn(double x){return std::isfinite(x)&&x>=0;} }
std::vector<Selection> select_pumps(const Fluid& f,double sh,double r,double target,double hours,double tariff,std::optional<double> npsha,double margin,const std::vector<Candidate>& candidates) {
    validate(f); require(nn(sh)&&nn(r)&&target>0&&std::isfinite(target)&&nn(hours)&&nn(tariff)&&nn(margin)&&(!npsha||nn(*npsha))&&!candidates.empty());
    std::vector<Selection> out;
    for(const auto& c:candidates) {
        const auto& p=c.pump; require(p.shutoff_head>0&&p.curve_k>0&&p.max_flow_lps>0&&p.max_flow_lps<=std::sqrt(p.shutoff_head/p.curve_k)&&p.efficiency>0&&p.efficiency<=1&&nn(c.npshr_m));
        double q=sh<p.shutoff_head?std::sqrt((p.shutoff_head-sh)/(r+p.curve_k)):0;
        double h=sh+r*q*q; bool within=sh<p.shutoff_head&&q<=p.max_flow_lps;
        double power=f.density*gravity*q*0.001*h/p.efficiency/1000; double m=npsha?*npsha-c.npshr_m:0;
        bool meets=q>=target; out.push_back({c.id,q,h,power,power*hours,power*hours*tariff,m,npsha.has_value(),within,meets,within&&meets&&(!npsha||m>=margin)});
    }
    std::stable_sort(out.begin(),out.end(),[](auto& a,auto& b){if(a.eligible!=b.eligible)return a.eligible; return a.annual_cost<b.annual_cost;}); return out;
}
DrainResult drain(double area,double diameter,double cd,double h0,double h1) {
    require(area>0&&diameter>0&&cd>0&&cd<=1&&h0>h1&&nn(h1)&&std::isfinite(area)&&std::isfinite(diameter)&&std::isfinite(h0));
    double a=std::numbers::pi*diameter*diameter/4; require(a<area);
    double k=cd*a*std::sqrt(2*gravity); double t=2*area*(std::sqrt(h0)-std::sqrt(h1))/k;
    DrainResult result{t,area*(h0-h1)*1000,k*std::sqrt(h0)*1000,{}};
    for(int i=0;i<=100;++i){double ti=t*i/100; double root=std::max(std::sqrt(h1),std::sqrt(h0)-k*ti/(2*area)); result.samples.push_back({ti,root*root,k*root*1000});} return result;
}
SurgeResult surge(const Fluid& f,double length,double wave,double dv,double time,double initial) {
    validate(f); require(length>0&&wave>0&&std::isfinite(length)&&std::isfinite(wave)&&nn(dv)&&nn(time)&&std::isfinite(initial));
    double critical=2*length/wave; double dp=f.density*wave*dv/1000;
    // Joukowsky envelope only; do not model gradual closure as a transient simulation.
    return {dp,dp*1000/(f.density*gravity),critical,initial+dp,initial-dp,time<=critical};
}
std::vector<DiameterOption> optimize_diameters(const Fluid& f,Pipe p,double q,double sh,double eff,double hours,double tariff,double years,double maxv,const std::vector<double>& ds,const std::vector<double>& costs) {
    validate(f); require(q>0&&std::isfinite(q)&&nn(sh)&&eff>0&&eff<=1&&nn(hours)&&nn(tariff)&&nn(years)&&maxv>0&&std::isfinite(maxv)&&!ds.empty()&&ds.size()==costs.size());
    std::vector<DiameterOption> out; for(std::size_t i=0;i<ds.size();++i){require(nn(costs[i]));p.diameter=ds[i];auto res=pipe_result(f,p,q);double kw=f.density*gravity*q*0.001*(sh+res.head_loss)/eff/1000;out.push_back({ds[i],res.velocity,res.head_loss,kw,kw*hours,costs[i]+kw*hours*tariff*years,res.velocity<=maxv});}
    std::stable_sort(out.begin(),out.end(),[](auto& a,auto& b){if(a.eligible!=b.eligible)return a.eligible;return a.total_cost<b.total_cost;});return out;
}
}
