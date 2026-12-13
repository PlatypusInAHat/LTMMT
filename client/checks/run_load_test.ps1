# Run from any directory. Builds a C load-test client, then starts an isolated
# copy of the Server on port 15501. Does not modify the normal data/ directory.
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$server = $null
Push-Location $root
try {
    if (-not (Test-Path '.\bin\server.exe')) {
        throw 'Chua co bin/server.exe. Hay build Server truoc.'
    }
    gcc -std=c11 -Wall -Wextra -Iinclude client/checks/load_test.c common/net.c -o bin/load_test.exe -lws2_32
    if ($LASTEXITCODE -ne 0) { throw 'Bien dich load_test.c that bai.' }

    # Each run uses new data files and new test users.
    $work = Join-Path $env:TEMP ('ltm_load_' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $work -Force | Out-Null
    $serverExe = (Resolve-Path '.\bin\server.exe').Path
    $server = Start-Process -FilePath $serverExe -ArgumentList '15501' -WorkingDirectory $work -PassThru -WindowStyle Hidden
    Start-Sleep -Seconds 1
    if ($server.HasExited) { throw 'Server thu nghiem khong khoi dong duoc (cong 15501?).' }

    & .\bin\load_test.exe
    if ($LASTEXITCODE -ne 0) { throw 'Load test khong thanh cong.' }
} finally {
    if ($server -and -not $server.HasExited) { Stop-Process -Id $server.Id -Force }
    Pop-Location
}
