# Mengompilasi target editor (bawaan) atau target lain. Contoh: .\Tools\Build.ps1 -Target PindahRumah -Configuration Shipping
param(
    [string]$EngineRoot,
    [ValidateSet('PindahRumahEditor', 'PindahRumah', 'PindahRumahServer')][string]$Target = 'PindahRumahEditor',
    [ValidateSet('Debug', 'DebugGame', 'Development', 'Test', 'Shipping')][string]$Configuration = 'Development'
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Engine.ps1')
$engine = Get-EngineRoot $EngineRoot
& "$engine\Engine\Build\BatchFiles\Build.bat" $Target Win64 $Configuration "-Project=$ProjectFile" -WaitMutex
exit $LASTEXITCODE
