# Uji sesi nyata: satu host dan beberapa klien sebagai proses terpisah di komputer ini.
# Tiap klien siap sendiri lalu dikemudikan bot, jadi seluruh jalur jaringan terpakai sampai layar hasil.
#   .\Tools\RunLocalMultiplayer.ps1 -Clients 3 -Lag 80 -Loss 5
param(
    [string]$EngineRoot,
    [ValidateRange(1, 7)][int]$Clients = 3,
    [int]$Lag = 0,
    [int]$Loss = 0,
    [int]$TimeoutMinutes = 12
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'Engine.ps1')
$engine = Get-EngineRoot $EngineRoot
$editor = "$engine\Engine\Binaries\Win64\UnrealEditor.exe"
$logs = Join-Path $ProjectRoot 'Saved\Logs'
$total = $Clients + 1
$common = @('-game', '-windowed', '-ResX=640', '-ResY=360', '-nosound', '-unattended', '-PRAuto')
if ($Lag -gt 0) { $common += "-PktLag=$Lag" }
if ($Loss -gt 0) { $common += "-PktLoss=$Loss" }

# Path proyek dikutip karena bisa berisi spasi; nama pemain dikirim sebagai hex UTF-8.
$processes = @()
try {
    $names = 0..$Clients | ForEach-Object { $i = $_; ([Text.Encoding]::UTF8.GetBytes("Uji $i") | ForEach-Object { $_.ToString('X2') }) -join '' }
    $hostUrl = "/Engine/Maps/Entry?listen?PRName=$($names[0])?PRToken=ujihost00"
    $processes += Start-Process $editor -PassThru -ArgumentList (@("`"$ProjectFile`"", $hostUrl, "-PRAutoStart=$total", '-log=PR_Host.log', '-WinX=0', '-WinY=30') + $common)
    Start-Sleep -Seconds 25
    for ($i = 1; $i -le $Clients; $i++) {
        $url = "127.0.0.1?PRName=$($names[$i])?PRToken=ujiklien0$i"
        $processes += Start-Process $editor -PassThru -ArgumentList (@("`"$ProjectFile`"", $url, "-log=PR_Client$i.log", "-WinX=$(($i % 3) * 650)", "-WinY=$([math]::Floor($i / 3) * 400 + 30)") + $common)
    }

    $deadline = (Get-Date).AddMinutes($TimeoutMinutes)
    $results = @{}
    while ((Get-Date) -lt $deadline -and $results.Count -lt $total) {
        Start-Sleep -Seconds 5
        foreach ($name in @('PR_Host') + (1..$Clients | ForEach-Object { "PR_Client$_" })) {
            $file = Join-Path $logs "$name.log"
            if ($results.ContainsKey($name) -or -not (Test-Path $file)) { continue }
            $line = Select-String -Path $file -Pattern 'PR_CLIENT_RESULT.*' | Select-Object -Last 1
            if ($line) { $results[$name] = $line.Matches[0].Value; Write-Host "$name  $($results[$name])" }
        }
    }
    $scores = $results.Values | ForEach-Object { if ($_ -match 'total=(\d+)') { $Matches[1] } } | Sort-Object -Unique
    if ($results.Count -eq $total -and @($scores).Count -eq 1) { Write-Host "LULUS: $total pemain melihat hasil yang sama ($scores)"; exit 0 }
    Write-Host "GAGAL: $($results.Count) dari $total pemain sampai ke layar hasil; skor: $($scores -join ', ')"
    exit 1
}
finally {
    # Hanya proses yang dibuka skrip ini yang ditutup.
    $processes | Where-Object { $_ -and -not $_.HasExited } | Stop-Process
}
