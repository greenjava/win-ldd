# Smoke tests for ldd.exe. Usage: pwsh -File tests/smoke.ps1 -Exe build\Release\ldd.exe
param(
    [Parameter(Mandatory = $true)]
    [string] $Exe
)

$ErrorActionPreference = 'Stop'

$exe  = (Resolve-Path -LiteralPath $Exe).Path
$dll  = Join-Path $env:SystemRoot 'System32\version.dll'
$gone = 'C:\nope\does-not-exist.dll'
$failed = 0

function Check {
    param([string] $Name, [scriptblock] $Body)
    try {
        & $Body
        Write-Host "  ok   $Name"
    }
    catch {
        Write-Host "  FAIL $Name : $_"
        $script:failed++
    }
}

Check 'usage and exit code 1 without argument' {
    & $exe *> $null
    if ($LASTEXITCODE -ne 1) { throw "exit code $LASTEXITCODE, expected 1" }
}

Check 'dependency list on a real DLL' {
    $out = & $exe $dll 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0) { throw "exit code $LASTEXITCODE`n$out" }
    if ($out -notmatch [regex]::Escape($dll)) { throw "file header missing`n$out" }
    if ($out -notmatch 'KERNEL32\.dll => .+') { throw "no resolved KERNEL32.dll line`n$out" }
}

Check 'error on stderr and exit code 1 for a missing file' {
    $out = & $exe $gone 2>&1 | Out-String
    if ($LASTEXITCODE -ne 1) { throw "exit code $LASTEXITCODE, expected 1" }
    if ($out -notmatch 'error 126') { throw "no error 126 in output`n$out" }
}

Check 'exit code 1 survives a later success' {
    & $exe $gone $dll *> $null
    if ($LASTEXITCODE -ne 1) { throw "exit code $LASTEXITCODE, expected 1" }
}

# Exit explicitly: pwsh inherits $LASTEXITCODE from the last native command
# (the tool is expected to fail on purpose in some of these tests).
if ($failed) {
    Write-Host "$failed smoke test(s) failed"
    exit 1
}
Write-Host 'all smoke tests passed'
exit 0
