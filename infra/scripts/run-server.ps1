# Carga .env en esta sesión y arranca el servidor.
# Uso desde la raíz del repo: .\infra\scripts\run-server.ps1
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..\..')
if (-not (Test-Path .env)) { throw "No existe .env: copia .env.example a .env" }

Get-Content .env | ForEach-Object {
  if ($_ -match '^\s*([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.*)$') {
    Set-Item "env:$($Matches[1])" $Matches[2].Trim().Trim('"')
  }
}

& .\server\build\debug\vapor_server.exe
