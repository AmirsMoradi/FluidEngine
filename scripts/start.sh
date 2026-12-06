#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
[[ -f frontend/dist/index.html ]] || { echo 'Build frontend first'; exit 1; }
exec .venv/bin/python -m uvicorn fluid_api.main:app --app-dir api --host 127.0.0.1 --port 8000
