# Build, run, and measure coverage for common/net.c on Windows (MinGW-w64).
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$work = Join-Path $env:TEMP 'ltm_net_coverage'
New-Item -ItemType Directory -Force $work | Out-Null

Push-Location $root
try {
    Remove-Item (Join-Path $work 'test_net*.gcda') -ErrorAction SilentlyContinue
    gcc -std=c11 -O0 -Wall -Wextra --coverage -Iinclude `
        client/checks/test_net.c common/net.c `
        -o (Join-Path $work 'test_net.exe') -lws2_32
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }

    & (Join-Path $work 'test_net.exe')
    if ($LASTEXITCODE -ne 0) { throw 'Unit test failed' }

    Push-Location $work
    try {
        gcov '.\test_net-net.gcno'
        if ($LASTEXITCODE -ne 0) { throw 'gcov failed' }
    } finally {
        Pop-Location
    }
} finally {
    Pop-Location
}
