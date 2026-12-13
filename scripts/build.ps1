param(
    [ValidateSet("windows-debug", "windows-debug-asan", "windows-release")]
    [string]$Preset = "windows-debug",
    [switch]$Test,
    [switch]$SmokeGpu
)

$ErrorActionPreference = "Stop"
$RepoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")

# Locate Visual Studio BuildTools vcvars64.bat if cl/cmake/ninja aren't already on PATH
$needVsEnv = -not (Get-Command cl -ErrorAction SilentlyContinue) -or -not (Get-Command ninja -ErrorAction SilentlyContinue)
$vcvars = $null

if ($needVsEnv) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $vsPath = & $vswhere -latest -products * -property installationPath
        $candidate = Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat"
        if (Test-Path $candidate) {
            $vcvars = $candidate
        }
    }
    if (-not $vcvars) {
        throw "Could not find Visual Studio vcvars64.bat. Install Visual Studio C++ Build Tools."
    }
}

$buildDir = Join-Path $RepoRoot "build\$Preset"
$cmds = @(
    "cd /d `"$RepoRoot`"",
    "cmake --preset $Preset",
    "cmake --build --preset $Preset"
)
if ($Test) {
    $cmds += "ctest --test-dir `"$buildDir`" --output-on-failure"
}
if ($SmokeGpu) {
    $exe = Join-Path $buildDir "henry_dorian.exe"
    $cmds += "`"$exe`" --smoke-test"
}

$chain = ($cmds -join " && ")
if ($vcvars) {
    cmd.exe /c "`"$vcvars`" >nul && $chain"
} else {
    cmd.exe /c "$chain"
}

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}
