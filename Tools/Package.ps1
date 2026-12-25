# Membuat build Windows siap main di folder Saved\Packages.
param([string]$EngineRoot, [ValidateSet('Development', 'Shipping')][string]$Configuration = 'Development')
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Engine.ps1')
$engine = Get-EngineRoot $EngineRoot
$archive = Join-Path $ProjectRoot 'Saved\Packages'

# Material dasar dibuat sekali. Tanpa izin instancing, padi, papan, dan bambu tampil abu-abu di build paket.
if (-not (Test-Path (Join-Path $ProjectRoot 'Content\PindahRumah\Materials\M_Dasar.uasset'))) {
    & "$engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $ProjectFile -run=pythonscript "-script=$ProjectRoot\Tools\Unreal\create_materials.py" -unattended -nosplash
    if (-not (Test-Path (Join-Path $ProjectRoot 'Content\PindahRumah\Materials\M_Dasar.uasset'))) { throw 'Material M_Dasar gagal dibuat. Periksa Saved\Logs.' }
}
& "$engine\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$ProjectFile" -platform=Win64 "-clientconfig=$Configuration" -build -cook -stage -pak -iostore -archive "-archivedirectory=$archive" -prereqs -noP4 -utf8output
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "Selesai. Jalankan $archive\Windows\PindahRumah.exe"
