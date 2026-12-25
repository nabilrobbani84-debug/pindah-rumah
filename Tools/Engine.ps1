# Dipakai skrip lain: mencari folder Unreal Engine tanpa mengubah apa pun di komputer.
param()

function Get-EngineRoot([string]$Requested) {
    $candidates = @($Requested, $env:UE_ROOT)
    foreach ($version in '5.8', '5.9') {
        $key = "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version"
        if (Test-Path $key) { $candidates += (Get-ItemProperty $key).InstalledDirectory }
        $candidates += "C:\Program Files\Epic Games\UE_$version"
    }
    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path (Join-Path $candidate 'Engine\Build\BatchFiles\Build.bat'))) { return (Resolve-Path $candidate).Path }
    }
    throw 'Unreal Engine 5.8 atau 5.9 tidak ditemukan. Isi -EngineRoot atau variabel UE_ROOT.'
}

$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$ProjectFile = Join-Path $ProjectRoot 'PindahRumah.uproject'
