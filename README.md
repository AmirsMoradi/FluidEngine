# FluidEngine — Hydraulic Studio

An open-source, local-first hydraulic engineering workspace with a C++20 numerical engine, a versioned FastAPI gateway, and a React / TypeScript graphical frontend.

> **Development release (0.1.0).** Engineering estimates only. Not a certified design tool or a substitute for professional verification, manufacturer pump curves, pressure-vessel design or transient simulation.

## Features

- Steady-state incompressible, single-phase Newtonian hydraulic networks with fixed-head boundaries, demand junctions, pipes, fixed-K valves and quadratic pump curves.
- Graph editor: add, connect, reposition and delete components; edit geometry and fluid properties; import/export versioned JSON; save locally in browser storage.
- Darcy–Weisbach and Colebrook–White friction, with explicit laminar and transitional treatment.
- Damped nodal Newton solver, per-edge monotone inversion, continuity and energy residual checks, signed flow and gauge pressure results.
- Pump selection by a quadratic system curve, estimated energy cost and optional NPSH margin; editable illustrative pump library.
- Vented tank gravity-drain history, instantaneous water-hammer screening, discrete single-pipe diameter optimization.
- Strict typed API, core and API tests, GitHub Actions for Linux and Windows.

## Quick start (Windows / Linux)

Prerequisites: CMake 3.20+, a C++20 compiler (MSVC 2022, GCC or Clang with C++20 support), Python 3.11+, Node.js 20.19+ or 22.12+, npm. The C++ core has no third-party dependencies. Run commands in the repository root unless stated otherwise.

### 1. Build the C++ engine

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

On Windows, run from a shell configured for your C++ toolchain, or configure and build with CLion. For a CLion/MinGW toolchain, use `-G Ninja` and make sure compiler and Ninja are on PATH, or use CLion's CMake settings. If using a different build directory, set `FLUIDENGINE_BIN` to the absolute path of the resulting executable.

### 2. Install and start the API

Windows PowerShell:

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r api\requirements.txt
.\.venv\Scripts\python.exe -m uvicorn fluid_api.main:app --app-dir api --host 127.0.0.1 --port 8000
```

Linux/macOS:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r api/requirements.txt
.venv/bin/python -m uvicorn fluid_api.main:app --app-dir api --host 127.0.0.1 --port 8000
```

Verify `http://127.0.0.1:8000/api/v1/health`. Swagger UI: `http://127.0.0.1:8000/docs`.

### 3. Start the React frontend (second terminal)

```sh
cd frontend
npm install
npm run dev
```

Open **http://127.0.0.1:5173**. The Vite proxy forwards API calls to port 8000. Click **Run simulation** to solve the preloaded demo. For an integrated build, run `npm run build`, then restart the API from step 2 and open `http://127.0.0.1:8000/`. The gateway serves the static frontend when `frontend/dist` exists.

### Optional Windows bootstrap

From the repository root, `powershell -ExecutionPolicy Bypass -File scripts/setup.ps1` builds the engine, installs API/frontend dependencies and builds the frontend. `scripts/start.ps1` starts the integrated app on port 8000. The execution-policy argument applies only to the launched PowerShell process. Review scripts before running.

## Architecture

```mermaid
flowchart LR
  UI[React + TypeScript] -->|HTTP JSON /api/v1| API[FastAPI + Pydantic]
  API -->|bounded subprocess / stdin| CLI[C++ CLI]
  CLI --> CORE[fluidcore library]
  CORE --> H[Hydraulics]
  CORE --> N[Network solver]
  CORE --> E[Engineering tools]
  CORE --> T[CTest verification]
  UI --> L[LocalStorage / JSON files]
```

`include/fluidengine/` exposes the reusable C++ library; `src/` implements numerical models and the CLI; `api/fluid_api/` validates requests and adapts the transport; `frontend/src/` contains the graph editor and engineering tools. Python performs no hydraulic calculations. No login or cloud database: this is a single-user local app by design, not a public multi-tenant deployment.

## Units and conventions

| Quantity | Unit |
|---|---|
| Flow | L/s (internally converted to m³/s) |
| Diameter, length, roughness, elevation, head | m |
| Density / dynamic viscosity | kg/m³ / Pa·s |
| Pressure | kPa gauge |
| Pump curve coefficient | m/(L/s)² |
| Power | kW |
| Cost | consistent user-defined currency |

For fixed-head nodes enter total hydraulic head (elevation + gauge pressure head), not just tank depth unless the elevation datum is appropriate. Positive junction demand removes flow from the network. Negative edge flow means reverse direction. Network pump reverse flow and out-of-curve operation are explicitly rejected.

## Tests

```sh
ctest --test-dir build -C Release --output-on-failure
python -m pip install -r api/requirements-dev.txt
python -m pytest api/tests -q
cd frontend
npm run build
```

Set `PYTHONPATH=api` for the pytest command if running outside the `api` directory (PowerShell: `$env:PYTHONPATH='api'`; Bash: `export PYTHONPATH=api`). Alternatively run pytest from `api/` with `python -m pytest tests -q`. See `docs/engineering.md` for assumptions, numerical method, residuals, and validation status; `docs/api.md` for API usage.

## Roadmap / limitations

- Dense solver limited to 100 nodes and 300 links. Future: sparse Jacobian, pressure-dependent demands, check valves and control valves, measured pump curves, variable-speed pumps.
- The current surge tool is **not** a full water-hammer transient simulation. Future: method of characteristics with boundary events and validated benchmarks.
- No multiphase or compressible CFD, no 3D geometry, no certified NPSH calculation. The sample curves are fictional and must be replaced with actual measured/manufacturer data.
- Pump candidate editing is session-local; network project JSON is persistent. No SQLite pump catalog or desktop installer in this release.
- C++ and API test results are documented in `docs/verification.md`; frontend full build requires npm dependencies.

MIT license. Contributions should include a numerical regression case and units documentation.
