# Independent validation plan

1. Run CTest and API pytest. Confirm analytic and conservation residual thresholds.
2. Import `examples/parallel-project.json`: identical branches must each carry 1 L/s.
3. Independently model `examples/single-pipe.json` in EPANET using Darcy–Weisbach and the same roughness, fluid viscosity, fixed head and demands; compare signed flows and pressure heads with documented tolerances. EPANET has not been run as part of this package.
4. Before engineering use, validate pump curves against digitized manufacturer data and measured operating points; replace fictional examples.
5. For complex network validation, test high/low Reynolds cases, loops, multiple boundaries, reversed passive links, and near-zero flows. Record model assumptions, input units, residuals and numerical discrepancy. Do not treat agreement with a single simulation as certification.
