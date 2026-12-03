$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $root
$server = $null
try {
    if (-not (Test-Path 'bin/server.exe') -or -not (Test-Path 'bin/client.exe')) {
        throw 'Build first: bash build.sh'
    }
    $server = Start-Process -FilePath (Join-Path $root 'bin/server.exe') -ArgumentList '15500' -WorkingDirectory $root -PassThru -WindowStyle Hidden
    Start-Sleep -Seconds 1
    & .\bin\client.exe --probe 127.0.0.1 15500
    if ($LASTEXITCODE -ne 0) { throw 'Smoke test failed' }
    Write-Host 'SMOKE PASS'
} finally {
    if ($server -and -not $server.HasExited) { Stop-Process -Id $server.Id -Force }
    Pop-Location
}
