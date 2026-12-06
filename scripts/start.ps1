$ErrorActionPreference = 'Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
if (!(Test-Path .\.venv\Scripts\python.exe)) { throw 'Run setup.ps1 first.' }
if (!(Test-Path frontend\dist\index.html)) { throw 'Build the React frontend first.' }
& .\.venv\Scripts\python.exe -m uvicorn fluid_api.main:app --app-dir api --host 127.0.0.1 --port 8000
