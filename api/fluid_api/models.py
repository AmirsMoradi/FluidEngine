"""Versioned, strict API contracts. Flow is L/s; geometric quantities are SI."""
from typing import Annotated, Literal
from pydantic import BaseModel, ConfigDict, Field, model_validator


class Contract(BaseModel):
    model_config = ConfigDict(extra="forbid", allow_inf_nan=False, strict=True)


Positive = Annotated[float, Field(gt=0, le=1e9)]
Nonnegative = Annotated[float, Field(ge=0, le=1e9)]
Signed = Annotated[float, Field(ge=-1e9, le=1e9)]
Identifier = Annotated[str, Field(pattern=r"^[A-Za-z0-9_-]{1,48}$")]
Fraction = Annotated[float, Field(gt=0, le=1)]


class Fluid(Contract):
    density: Positive = 998.2
    viscosity: Positive = 0.001002


class Pipe(Contract):
    length: Nonnegative = 10.0
    diameter: Positive = 0.05
    roughness: Nonnegative = 0.000045
    minor_k: Nonnegative = 0.0

    @model_validator(mode="after")
    def geometry(self) -> "Pipe":
        if self.roughness / self.diameter >= 0.1:
            raise ValueError("Relative roughness must be below 0.1")
        return self


class Pump(Contract):
    shutoff_head: Positive = 20.0
    curve_k: Positive = 0.1
    max_flow_lps: Positive = 10.0
    efficiency: Fraction = 0.7

    @model_validator(mode="after")
    def curve(self) -> "Pump":
        if self.curve_k * self.max_flow_lps**2 > self.shutoff_head + 1e-10:
            raise ValueError("Pump maximum flow must remain on positive-head curve")
        return self


class Node(Contract):
    id: Identifier
    fixed: bool = False
    elevation: Signed = 0.0
    head: Signed = 0.0
    demand_lps: Nonnegative = 0.0


class Edge(Contract):
    id: Identifier
    source: Identifier
    target: Identifier
    kind: Literal["pipe", "valve", "pump"] = "pipe"
    pipe: Pipe = Field(default_factory=Pipe)
    pump: Pump = Field(default_factory=Pump)


class Network(Contract):
    fluid: Fluid = Field(default_factory=Fluid)
    nodes: list[Node] = Field(min_length=1, max_length=100)
    edges: list[Edge] = Field(max_length=300)


class PipeRequest(Contract):
    fluid: Fluid = Field(default_factory=Fluid)
    pipe: Pipe = Field(default_factory=Pipe)
    flow_lps: Signed


class Candidate(Contract):
    id: Identifier
    pump: Pump
    npshr_m: Nonnegative


class SelectionRequest(Contract):
    fluid: Fluid = Field(default_factory=Fluid)
    static_head: Nonnegative
    resistance: Nonnegative
    target: Positive
    hours: Annotated[float, Field(ge=0, le=8760)]
    tariff: Nonnegative
    npsha: Nonnegative | None = None
    required_margin: Nonnegative = 0.5
    candidates: list[Candidate] = Field(min_length=1, max_length=200)


class DrainRequest(Contract):
    area: Positive
    diameter: Positive
    cd: Fraction
    initial_level: Positive
    final_level: Nonnegative


class SurgeRequest(Contract):
    fluid: Fluid = Field(default_factory=Fluid)
    length: Positive
    wave_speed: Positive
    velocity_change: Nonnegative
    closure_time: Nonnegative
    initial_gauge_kpa: Signed


class DiameterCandidate(Contract):
    diameter: Positive
    installed_cost: Nonnegative


class OptimizeRequest(Contract):
    fluid: Fluid = Field(default_factory=Fluid)
    pipe: Pipe = Field(default_factory=Pipe)
    flow_lps: Positive
    static_head: Nonnegative
    efficiency: Fraction
    hours: Annotated[float, Field(ge=0, le=8760)]
    tariff: Nonnegative
    years: Nonnegative
    max_velocity: Positive
    options: list[DiameterCandidate] = Field(min_length=1, max_length=200)


class PipeResponse(Contract):
    velocity_mps: float
    reynolds: float
    friction_factor: float
    head_loss_m: float
    pressure_loss_kpa: float


class NodeResult(Contract):
    id: str
    head_m: float
    pressure_kpa: float
    supply_lps: float
    continuity_residual_lps: float


class EdgeResult(Contract):
    id: str
    flow_lps: float
    velocity_mps: float
    reynolds: float
    friction_factor: float
    head_loss_m: float
    pump_head_m: float
    power_kw: float
    energy_residual_m: float


class NetworkResponse(Contract):
    iterations: int
    max_residual_lps: float
    max_energy_residual_m: float
    nodes: list[NodeResult]
    edges: list[EdgeResult]
    warnings: list[str]


class SelectionResult(Contract):
    id: str
    flow_lps: float
    head_m: float
    power_kw: float
    annual_kwh: float
    annual_cost: float
    npsh_margin_m: float | None
    within_curve: bool
    meets_target: bool
    eligible: bool


class SelectionResponse(Contract):
    candidates: list[SelectionResult]


class DrainSample(Contract):
    time_s: float
    level_m: float
    flow_lps: float


class DrainResponse(Contract):
    time_s: float
    volume_l: float
    initial_flow_lps: float
    samples: list[DrainSample]


class SurgeResponse(Contract):
    delta_pressure_kpa: float
    delta_head_m: float
    critical_time_s: float
    estimated_peak_gauge_kpa: float
    estimated_min_gauge_kpa: float
    rapid: bool


class DiameterResult(Contract):
    diameter_m: float
    velocity_mps: float
    head_loss_m: float
    power_kw: float
    annual_kwh: float
    total_cost: float
    eligible: bool


class OptimizeResponse(Contract):
    options: list[DiameterResult]


class HealthResponse(Contract):
    status: Literal["ok"]
    engine_version: str
