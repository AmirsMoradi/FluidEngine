# Engineering model and numerical methods

## Scope
Steady, fully developed, incompressible Newtonian pipe flow; uniform fluid properties; rigid circular pipes; lumped minor losses; fixed hydraulic-head boundaries; demand-driven withdrawals. Gauge pressure is inferred from hydraulic head; kinetic head differences at junctions are not explicitly resolved. Elevation affects reported pressure; fixed-head inputs include elevation. A converged mathematical solution is not necessarily physically feasible: negative gauge pressure requires review, and pressure-dependent demand and vapor-pressure constraints are not modeled.

## Pipe hydraulics

`A = pi D²/4`, `v = (Q_L/s / 1000)/A`, `Re = rho |v| D / mu`.

Signed head loss: `h = (f L/D + K) v |v| / (2 g)`; signed pressure loss `rho g h`. Darcy (not Fanning) friction: `64/Re` for Re <= 2300; Colebrook fixed-point in `x=1/sqrt(f)` for Re >= 4000, with a cubic smoothstep blend between the two estimates for 2300 < Re < 4000. Transitional flow is approximate; zero-flow loss and friction are reported as zero. K is a prescribed nonnegative dimensionless coefficient; no Reynolds-dependent fittings model.

## Network equations

For edge from i to j, `H_i - H_j = h_pipe(Q) - H_pump(Q)`. For a pump, forward `H_pump(Q)=H0-kQ²`, with Q in L/s, constant input efficiency; allowable flow 0 to a user-provided maximum. During root finding only, signed `Q|Q|` extends the curve monotonically; results outside the forward curve are rejected. No check valve, pump speed or shutoff logic is implemented. The nodal residual is incoming minus outgoing minus demand. Each connected component must have at least one fixed-head boundary. A passive edge requires positive resistance.

For a proposed head difference, the signed edge flow is found by bracket expansion and bisection. Unknown junction heads are solved via damped Newton iterations. Each link contributes a local conductance to the dense Jacobian; central finite differences approximate `dQ/d(delta H)`. Linear equations use Gaussian elimination with partial pivoting. Backtracking accepts only a reduced infinity norm. Failure to converge is returned as an API error, not a partial solution.

Convergence: mass residual <= 1e-7 L/s; independent energy residual <= 1e-5 m. Maximum 100 iterations, 100 nodes, 300 links. If `n` is the unknown-head count and `m` the number of links, each iteration costs O(n³ + m B C + n²), ignoring bounded line-search retries, where B is bisection iterations and C is Colebrook fixed-point iterations. Memory O(n² + m). Extremely ill-conditioned geometry can fail even with valid inputs; this is intentionally a bounded small-network solver.

## Pump selection and energy

System curve `H_sys=H_static+R Q²`; intersection `Q=sqrt((H0-H_static)/(R+k))` if H0 > H_static. Candidate eligibility requires intersection on curve, target minimum flow and optional NPSH margin. Electrical/shaft input estimate `P=rho g (Q/1000) H / (1000 eta)` in kW, with eta interpreted as overall input efficiency if electrical consumption is desired. Annual kWh = P × hours. Ranking by annual cost only (not purchase cost or best-efficiency-point distance). NPSH available must be provided by user; the constant candidate NPSHr is a screening approximation, not a curve. Unknown NPSHa is explicitly returned as null, not a pass of cavitation checks. Fictional demonstration curves only.

## Gravity drain

For vented constant-area tank with free bottom discharge and a small orifice, `A_t dh/dt=-Cd A_o sqrt(2gh)`. Analytic time to h1: `2 A_t (sqrt(h0)-sqrt(h1))/(Cd A_o sqrt(2g))`. 101 samples are evaluated analytically. Neglect piping, pump, backpressure, changing Cd, and free-surface kinetic energy. Valid only when orifice area is much smaller than tank area.

## Surge screening

Instantaneous Joukowsky magnitude `delta p=rho a |delta v|`; characteristic time `2L/a`. If actual closure time is longer than this characteristic time, the returned instantaneous amplitude is a screening reference, not a calculated gradual-closure surge. Peak/min gauge estimates are symmetric around initial gauge pressure. No wave propagation, damping, column separation, pipe pressure rating, or vapor-cavity modeling. Do not use for relief-valve sizing or safety-critical pipe design.

## Diameter optimization

For each candidate, compute pipe head loss at fixed target flow and static head, constant overall efficiency, annual energy and undiscounted life-cycle cost = installed cost + years × annual electricity cost. Filter on user-specified maximum velocity; rank eligible by cost. Does not optimize an entire network or account for pump selection, installation uncertainty, maintenance, NPV, or pressure limits.

## Validation and data

This is deterministic physics, not ML. No training data, train/test split or feature leakage applies. Core tests include analytic Hagen–Poiseuille, Colebrook residual, mass balance, identical parallel branches, a loop, exact pump intersection, Joukowsky equation and gravity drain. API tests exercise all endpoints and invalid inputs. Manufacturer validation and independent EPANET cross-checks are still required for production use. Avoid using internal factory project data, credentials, or personal information in public repositories.
