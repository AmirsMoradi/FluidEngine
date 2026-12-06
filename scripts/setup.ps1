$ErrorActionPreference = 'Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
function Assert-Exit { if ($LASTEXITCODE -ne 0) { throw "Command failed: $LASTEXITCODE" } }
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release; Assert-Exit
cmake --build build --config Release --parallel; Assert-Exit
ctest --test-dir build -C Release --output-on-failure; Assert-Exit
py -3 -m venv .venv; Assert-Exit
& .\.venv\Scripts\python.exe -m pip install -r api\requirements.txt; Assert-Exit
Push-Location frontend
try { npm.cmd install; Assert-Exit; npm.cmd run build; Assert-Exit } finally { Pop-Location }
Write-Host 'Setup complete. Run scripts/start.ps1.'
