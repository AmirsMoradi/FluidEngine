#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python3 -m venv .venv
.venv/bin/python -m pip install -r api/requirements.txt
(cd frontend && npm install && npm run build)
