# API v1

Base URL `http://127.0.0.1:8000/api/v1`. OpenAPI contract at `/openapi.json`; interactive Swagger at `/docs`. Strict JSON types, unknown fields rejected, no NaN or Infinity. Geometry is SI; flows in L/s. Errors: 422 validation/solver rejection, 503 executable unavailable, 504 timeout, 502 invalid engine output. API starts a bounded C++ subprocess without a shell. Local-only; do not expose to public networks without authentication, rate limiting, resource quotas and deployment hardening.

| Method | Path | Purpose |
|---|---|---|
| GET | /health | C++ engine availability/version |
| POST | /network/solve | Solve hydraulic network |
| POST | /pipe | Pipe hydraulics |
| POST | /pumps/select | Pump ranking |
| POST | /tank/drain | Gravity drain |
| POST | /surge | Joukowsky screening |
| POST | /diameters/optimize | Discrete diameter ranking |

Example `curl` (Bash):

```sh
curl -X POST http://127.0.0.1:8000/api/v1/network/solve \
  -H 'Content-Type: application/json' --data @examples/single-pipe.json
```

Project files exported by UI contain coordinates and a schema version. They are not direct API payloads; frontend strips coordinates and sends only the `fluid`, `nodes` and `edges` hydraulic data. The CLI uses a private whitespace-token protocol and writes JSON to stdout; library headers are the intended C++ embedding interface. The API contract is defined in `api/fluid_api/models.py`.
