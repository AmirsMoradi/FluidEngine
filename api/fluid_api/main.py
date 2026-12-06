"""Local-first FastAPI gateway; the C++ engine performs all engineering calculations."""
from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles
from . import engine as e, models as m

app = FastAPI(title="FluidEngine", version="1.0.0")
app.add_middleware(CORSMiddleware, allow_origins=["http://localhost:5173", "http://127.0.0.1:5173"],
                   allow_methods=["GET", "POST"], allow_headers=["Content-Type"])


@app.get("/api/v1/health", response_model=m.HealthResponse)
def health() -> m.HealthResponse:
    return m.HealthResponse(status="ok", engine_version=e.version())


@app.post("/api/v1/network/solve", response_model=m.NetworkResponse)
def solve(request: m.Network) -> m.NetworkResponse:
    return e.solve(request)


@app.post("/api/v1/pipe", response_model=m.PipeResponse)
def pipe(request: m.PipeRequest) -> m.PipeResponse:
    return e.run("pipe", [*e.fluid(request.fluid), *e.pipe(request.pipe), request.flow_lps], m.PipeResponse)


@app.post("/api/v1/pumps/select", response_model=m.SelectionResponse)
def select(request: m.SelectionRequest) -> m.SelectionResponse:
    return e.select(request)


@app.post("/api/v1/tank/drain", response_model=m.DrainResponse)
def drain(request: m.DrainRequest) -> m.DrainResponse:
    return e.run("drain", [request.area, request.diameter, request.cd, request.initial_level,
                           request.final_level], m.DrainResponse)


@app.post("/api/v1/surge", response_model=m.SurgeResponse)
def surge(request: m.SurgeRequest) -> m.SurgeResponse:
    return e.run("surge", [*e.fluid(request.fluid), request.length, request.wave_speed,
                           request.velocity_change, request.closure_time, request.initial_gauge_kpa], m.SurgeResponse)


@app.post("/api/v1/diameters/optimize", response_model=m.OptimizeResponse)
def optimize(request: m.OptimizeRequest) -> m.OptimizeResponse:
    return e.optimize(request)


# A production Vite build can be served directly, with no second process.
dist = e.ROOT / "frontend" / "dist"
if dist.is_dir():
    app.mount("/", StaticFiles(directory=dist, html=True), name="frontend")
