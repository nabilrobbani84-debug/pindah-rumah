# Membuat build Windows siap main di folder Saved\Packages.
param([string]$EngineRoot, [ValidateSet('Development', 'Shipping')][string]$Configuration = 'Development')
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Engine.ps1')
$engine = Get-EngineRoot $EngineRoot
$archive = Join-Path $ProjectRoot 'Saved\Packages'
& "$engine\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$ProjectFile" -platform=Win64 "-clientconfig=$Configuration" -build -cook -stage -pak -iostore -archive "-archivedirectory=$archive" -prereqs -noP4 -utf8output
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "Selesai. Jalankan $archive\Windows\PindahRumah.exe"
