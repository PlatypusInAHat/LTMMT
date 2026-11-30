$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
Push-Location $root
try {
    New-Item -ItemType Directory -Force bin | Out-Null
    gcc -std=c11 -Wall -Wextra -Werror -Iinclude client/checks/test_validate.c -o bin/test_validate.exe
    if ($LASTEXITCODE -ne 0) { throw 'Build test_validate failed' }
    gcc -std=c11 -Wall -Wextra -Werror -Iinclude client/checks/test_proto.c common/proto.c -o bin/test_proto.exe
    if ($LASTEXITCODE -ne 0) { throw 'Build test_proto failed' }
    & .\bin\test_validate.exe
    if ($LASTEXITCODE -ne 0) { throw 'test_validate failed' }
    & .\bin\test_proto.exe
    if ($LASTEXITCODE -ne 0) { throw 'test_proto failed' }
    Write-Host 'ALL TESTS PASSED'
} finally {
    Pop-Location
}
