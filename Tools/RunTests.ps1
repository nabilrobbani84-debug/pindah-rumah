# Menjalankan uji otomasi PindahRumah.* di editor tanpa layar. Laporan: Saved\Automation\index.json
param([string]$EngineRoot, [string]$Filter = 'PindahRumah')
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Engine.ps1')
$engine = Get-EngineRoot $EngineRoot
$report = Join-Path $ProjectRoot 'Saved\Automation'
& "$engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $ProjectFile "-ExecCmds=Automation RunTests $Filter;Quit" -unattended -nullrhi -nosplash -nosound "-ReportExportPath=$report" -log
$result = Get-Content (Join-Path $report 'index.json') -Raw | ConvertFrom-Json
Write-Host "Berhasil: $($result.succeeded)  Gagal: $($result.failed)"
if ($result.failed -gt 0 -or $result.succeeded -eq 0) { exit 1 }
