param(
    [string]$OutDir = ".",
    [string]$Compiler = ""
)

$ErrorActionPreference = "Stop"

$RepoRoot = Split-Path -Parent $PSScriptRoot
$HeaderPath = Join-Path $RepoRoot "headers\miniaudio.h"
if (-not (Test-Path $HeaderPath)) {
    throw "miniaudio.h not found at $HeaderPath"
}

$OutPath = Join-Path $OutDir "miniaudio.dll"
$TmpC = Join-Path ([System.IO.Path]::GetTempPath()) "miniaudio_shared_impl.c"

@"
#define MINIAUDIO_IMPLEMENTATION
#define MA_DLL
#include "miniaudio.h"
"@ | Set-Content -Path $TmpC -Encoding ascii -NoNewline

if (-not $Compiler) {
    if (Get-Command gcc -ErrorAction SilentlyContinue) {
        $Compiler = "gcc"
    } elseif (Get-Command clang -ErrorAction SilentlyContinue) {
        $Compiler = "clang"
    } elseif (Get-Command cl -ErrorAction SilentlyContinue) {
        $Compiler = "cl"
    } else {
        throw "No C compiler (gcc, clang, or cl) found in PATH."
    }
}

Write-Host "Building $OutPath using $Compiler ..."

if ($Compiler -eq "cl") {
    & cl /nologo /O2 /LD /I (Join-Path $RepoRoot "headers") $TmpC /Fe:$OutPath /link ole32.lib user32.lib
} else {
    & $Compiler -O2 -shared -I (Join-Path $RepoRoot "headers") $TmpC -o $OutPath -lole32 -luser32
}

if ($LASTEXITCODE -ne 0) {
    throw "Failed to build miniaudio.dll (exit code $LASTEXITCODE)"
}

Remove-Item -Force $TmpC -ErrorAction SilentlyContinue
Write-Host "Built $OutPath successfully."
Write-Host "Set `$env:LIN_MINIAUDIO_LIB = '$((Resolve-Path $OutPath).Path)' to use it with Lin."
