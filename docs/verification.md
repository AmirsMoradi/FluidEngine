# Verification record for delivered source package

Executed in the authoring environment (Linux, GCC 14.2.0, CMake, Python 3.13, Node.js 22.16.0):

- CMake Release configure and build: passed.
- CTest: 1/1 test executable passed; contains analytic and network regression assertions.
- FastAPI pytest: 4/4 test functions passed; all seven API endpoints exercised, including invalid requests.
- Default UI demo request: HTTP 200; mass residual 9.877112461254e-09 L/s, energy residual 1.56319401867222e-12 m.
- Single-pipe sample request: HTTP 200.
- TypeScript/TSX syntax transpilation using installed TypeScript compiler: no syntax diagnostics.

Not executed: npm dependency installation, React production build, browser rendering/interaction tests, Windows native build, EPANET cross-validation, manufacturer pump comparison. npm dependencies are not installed in the offline authoring environment. CI and setup scripts are supplied for these build checks, but CI has not yet run. This is a source release, not a prebuilt installer; no npm lockfile is included because dependencies were not resolved here.

- Frontend project serialization/model smoke test: passed using the globally installed TypeScript compiler.
