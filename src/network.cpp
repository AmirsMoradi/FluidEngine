#include "fluidengine/network.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
namespace fluid {
namespace {
using Vec = std::vector<double>;
struct Link { std::size_t a, b; const Edge* edge; };
double pump_head(const Edge& e, double q) { return e.kind == EdgeKind::pump ? e.pump.shutoff_head - e.pump.curve_k * q * std::abs(q) : 0; }
double required_head(const Fluid& f, const Edge& e, double q) { return pipe_result(f, e.pipe, q).head_loss - pump_head(e,q); }
double invert(const Fluid& f, const Edge& e, double dh) {
    const double zero = required_head(f,e,0);
    if (std::abs(dh-zero) < 1e-12) return 0;
    double lo = 0, hi = 0;
    if (dh > zero) { hi = 1; while (required_head(f,e,hi) < dh && hi < 1e6) hi *= 2; }
    else { lo = -1; while (required_head(f,e,lo) > dh && lo > -1e6) lo *= 2; }
    if (required_head(f,e,lo) > dh || required_head(f,e,hi) < dh) throw std::runtime_error("Flow outside numerical bracket");
    for (int i=0; i<75; ++i) {
        double mid = std::midpoint(lo,hi);
        if (required_head(f,e,mid) < dh) lo=mid; else hi=mid;
        if (hi-lo < 1e-11 + 1e-12*std::abs(mid)) break;
    }
    return std::midpoint(lo,hi);
}
double norm(const Vec& v) { double m=0; for(double x:v) m=std::max(m,std::abs(x)); return m; }
Vec linear(std::vector<Vec> a, Vec b) {
    const auto n=b.size();
    for (std::size_t k=0;k<n;++k) {
        auto p=k; for(auto i=k+1;i<n;++i) if(std::abs(a[i][k])>std::abs(a[p][k])) p=i;
        if(std::abs(a[p][k])<1e-15) throw std::runtime_error("Singular hydraulic Jacobian");
        std::swap(a[k],a[p]); std::swap(b[k],b[p]);
        for(auto i=k+1;i<n;++i) { const double r=a[i][k]/a[k][k]; for(auto j=k;j<n;++j) a[i][j]-=r*a[k][j]; b[i]-=r*b[k]; }
    }
    Vec x(n); for(std::size_t i=n;i-- >0;) { double s=b[i]; for(auto j=i+1;j<n;++j) s-=a[i][j]*x[j]; x[i]=s/a[i][i]; }
    return x;
}
}
Solution solve(const Network& n) {
    validate(n.fluid);
    if(n.nodes.empty() || n.nodes.size()>100 || n.edges.size()>300) throw std::invalid_argument("Network requires 1-100 nodes and <=300 edges");
    std::unordered_map<std::string,std::size_t> index; std::unordered_set<std::string> edge_ids;
    std::vector<int> unknown(n.nodes.size(),-1); Vec heads(n.nodes.size()); std::queue<std::size_t> queue;
    std::vector<std::vector<std::size_t>> adj(n.nodes.size()); std::vector<Link> links;
    double avg=0; int fixed=0, count=0;
    for(std::size_t i=0;i<n.nodes.size();++i) {
        const auto& v=n.nodes[i];
        if(v.id.empty() || !index.emplace(v.id,i).second || !std::isfinite(v.elevation) || !std::isfinite(v.head) || !std::isfinite(v.demand_lps) || v.demand_lps<0 || (v.fixed && v.demand_lps!=0)) throw std::invalid_argument("Invalid or duplicate node");
        if(v.fixed) { heads[i]=v.head; avg+=v.head; ++fixed; queue.push(i); } else unknown[i]=count++;
    }
    if(!fixed) throw std::invalid_argument("At least one fixed-head node is required");
    for(const auto& e:n.edges) {
        validate(e.pipe);
        if(e.id.empty() || !edge_ids.insert(e.id).second || !index.contains(e.from) || !index.contains(e.to) || e.from==e.to) throw std::invalid_argument("Invalid edge ID or endpoints");
        if(e.kind!=EdgeKind::pump && e.pipe.length==0 && e.pipe.minor_k==0) throw std::invalid_argument("Passive edge must have positive resistance");
        if(e.kind==EdgeKind::pump && !(std::isfinite(e.pump.shutoff_head) && e.pump.shutoff_head>0 && std::isfinite(e.pump.curve_k) && e.pump.curve_k>0 && std::isfinite(e.pump.max_flow_lps) && e.pump.max_flow_lps>0 && e.pump.max_flow_lps<=std::sqrt(e.pump.shutoff_head/e.pump.curve_k) && e.pump.efficiency>0 && e.pump.efficiency<=1)) throw std::invalid_argument("Invalid pump curve or efficiency");
        auto a=index.at(e.from), b=index.at(e.to); links.push_back({a,b,&e}); adj[a].push_back(b); adj[b].push_back(a);
    }
    std::vector<bool> visited(n.nodes.size()); while(!queue.empty()) { auto i=queue.front(); queue.pop(); if(visited[i]) continue; visited[i]=true; for(auto j:adj[i]) if(!visited[j]) queue.push(j); }
    for(bool v:visited) if(!v) throw std::invalid_argument("Every connected component needs a fixed-head node");
    avg/=fixed; for(std::size_t i=0;i<heads.size();++i) if(unknown[i]>=0) heads[i]=avg;
    auto evaluate=[&](const Vec& h, Vec* flow=nullptr, Vec* balance=nullptr) {
        Vec net(h.size(),0); if(flow) flow->clear();
        for(const auto& l:links) { double q=invert(n.fluid,*l.edge,h[l.a]-h[l.b]); net[l.a]-=q; net[l.b]+=q; if(flow) flow->push_back(q); }
        Vec r(count); for(std::size_t i=0;i<h.size();++i) if(unknown[i]>=0) r[unknown[i]]=net[i]-n.nodes[i].demand_lps;
        if(balance) *balance=net;
        return r;
    };
    int iterations=0; Vec r=evaluate(heads);
    for(;iterations<100 && norm(r)>1e-7;++iterations) {
        std::vector<Vec> jac(count,Vec(count,0));
        // Each edge contributes a 2x2 conductance block; no whole-network finite differences.
        for(const auto& l:links) {
            if(unknown[l.a]<0 && unknown[l.b]<0) continue;
            const double dh=heads[l.a]-heads[l.b]; const double step=1e-6*std::max(1.0,std::abs(dh));
            const double c=(invert(n.fluid,*l.edge,dh+step)-invert(n.fluid,*l.edge,dh-step))/(2*step);
            int a=unknown[l.a], b=unknown[l.b];
            if(a>=0) jac[a][a]-=c;
            if(b>=0) jac[b][b]-=c;
            if(a>=0 && b>=0) { jac[a][b]+=c; jac[b][a]+=c; }
        }
        Vec rhs=r; for(auto& x:rhs) x=-x; Vec dx=linear(std::move(jac),rhs);
        bool accepted=false;
        for(double alpha=1;alpha>=1e-8;alpha*=0.5) {
            Vec trial=heads; for(std::size_t i=0;i<trial.size();++i) if(unknown[i]>=0) trial[i]+=alpha*dx[unknown[i]];
            Vec next=evaluate(trial);
            if(norm(next)<norm(r)) { heads=std::move(trial); r=std::move(next); accepted=true; break; }
        }
        if(!accepted) throw std::runtime_error("Hydraulic solver line search failed");
    }
    if(norm(r)>1e-7) throw std::runtime_error("Hydraulic solver did not converge");
    Vec flows, balances; r=evaluate(heads,&flows,&balances); Solution out; out.iterations=iterations; out.max_residual_lps=norm(r);
    for(std::size_t i=0;i<heads.size();++i) {
        const auto& v=n.nodes[i]; double pressure=n.fluid.density*gravity*(heads[i]-v.elevation)/1000;
        out.nodes.push_back({v.id,heads[i],pressure,v.fixed?-balances[i]:0,v.fixed?0:balances[i]-v.demand_lps});
        if(pressure<0) out.warnings.push_back("Negative gauge pressure at node "+v.id+"; check absolute pressure and physical feasibility.");
    }
    for(std::size_t i=0;i<links.size();++i) {
        const auto& l=links[i]; const auto& e=*l.edge; double q=flows[i], ph=pump_head(e,q); auto p=pipe_result(n.fluid,e.pipe,q);
        if(e.kind==EdgeKind::pump && (q< -1e-8 || q>e.pump.max_flow_lps+1e-8 || ph<0)) throw std::runtime_error("Pump "+e.id+" operates outside forward validated curve; check valves are not modeled");
        double power=e.kind==EdgeKind::pump?n.fluid.density*gravity*(q*0.001)*ph/e.pump.efficiency/1000:0;
        const double er=heads[l.a]-heads[l.b]-(p.head_loss-ph); out.max_energy_residual_m=std::max(out.max_energy_residual_m,std::abs(er));
        if(p.reynolds>2300 && p.reynolds<4000) out.warnings.push_back("Transitional flow in edge "+e.id+"; friction interpolation is approximate.");
        out.edges.push_back({e.id,q,p.velocity,p.reynolds,p.friction,p.head_loss,ph,power,er});
    }
    if(out.max_energy_residual_m>1e-5) throw std::runtime_error("Energy residual exceeds tolerance");
    return out;
}
}
