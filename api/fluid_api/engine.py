"""Bounded subprocess adapter. No shell, no user-controlled executable paths."""
import json
import os
import subprocess
from pathlib import Path
from typing import TypeVar
from fastapi import HTTPException
from pydantic import BaseModel, ValidationError
from . import models as m

ROOT = Path(__file__).resolve().parents[2]
T = TypeVar("T", bound=BaseModel)


def executable() -> Path:
    override = os.environ.get("FLUIDENGINE_BIN")
    if override:
        return Path(override).resolve()
    name = "fluidengine.exe" if os.name == "nt" else "fluidengine"
    for folder in (ROOT / "build", ROOT / "build" / "Release", ROOT / "build" / "Debug"):
        if (folder / name).is_file():
            return folder / name
    raise HTTPException(503, "C++ engine not built. Follow README build instructions.")


def run(command: str, values: list[str | float | int], schema: type[T]) -> T:
    try:
        process = subprocess.run(
            [str(executable()), command], input=" ".join(map(str, values)),
            capture_output=True, text=True, timeout=20, check=False,
        )
    except subprocess.TimeoutExpired as exc:
        raise HTTPException(504, "Solver exceeded time limit") from exc
    except OSError as exc:
        raise HTTPException(503, "Cannot start C++ engine") from exc
    if process.returncode:
        raise HTTPException(422, process.stderr.strip()[:500] or "Engine rejected input")
    try:
        return schema.model_validate_json(process.stdout)
    except ValidationError as exc:
        raise HTTPException(502, "Invalid engine response") from exc


def version() -> str:
    try:
        result = subprocess.run([str(executable()), "version"], capture_output=True,
                                text=True, timeout=3, check=True)
        return str(json.loads(result.stdout)["version"])
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as exc:
        raise HTTPException(503, "Engine unavailable") from exc


def fluid(f: m.Fluid) -> list[float]:
    return [f.density, f.viscosity]


def pipe(p: m.Pipe) -> list[float]:
    return [p.length, p.diameter, p.roughness, p.minor_k]


def pump(p: m.Pump) -> list[float]:
    return [p.shutoff_head, p.curve_k, p.max_flow_lps, p.efficiency]


def solve(n: m.Network) -> m.NetworkResponse:
    data: list[str | float | int] = [*fluid(n.fluid), len(n.nodes), len(n.edges)]
    for node in n.nodes:
        data.extend([node.id, int(node.fixed), node.elevation, node.head, node.demand_lps])
    for edge in n.edges:
        data.extend([edge.id, edge.source, edge.target, edge.kind, *pipe(edge.pipe), *pump(edge.pump)])
    return run("solve", data, m.NetworkResponse)


def select(req: m.SelectionRequest) -> m.SelectionResponse:
    data: list[str | float | int] = [*fluid(req.fluid), req.static_head, req.resistance, req.target,
                       req.hours, req.tariff, -1 if req.npsha is None else req.npsha,
                       req.required_margin, len(req.candidates)]
    for candidate in req.candidates:
        data.extend([candidate.id, *pump(candidate.pump), candidate.npshr_m])
    return run("select", data, m.SelectionResponse)


def optimize(req: m.OptimizeRequest) -> m.OptimizeResponse:
    data: list[str | float | int] = [*fluid(req.fluid), *pipe(req.pipe), req.flow_lps, req.static_head,
                       req.efficiency, req.hours, req.tariff, req.years, req.max_velocity, len(req.options)]
    for candidate in req.options:
        data.extend([candidate.diameter, candidate.installed_cost])
    return run("optimize", data, m.OptimizeResponse)
