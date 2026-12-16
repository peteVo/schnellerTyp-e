# SPDX-License-Identifier: MIT
<#
.SYNOPSIS
    Build and verify a local MSVC x64 portable ZIP in fresh directories.
.DESCRIPTION
    Requires the MSVC Qt kit and matching libuiohook binaries and source.
    Candidate mode requires a clean commit, the pinned source and all tests.
    SkipSmokeTest is only for local development packages.
#>
#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$QtDir       = $env:QTDIR,
    [string]$UiohookRoot = $env:UIOHOOK_ROOT,
    [string]$SourceDir   = '',
    [string]$BuildDir    = '',
    [string]$OutRoot     = '',
    [string]$UiohookSourceDir = '',
    [switch]$Candidate,
    [switch]$SkipSmokeTest
)

$ErrorActionPreference = 'Stop'
$ProgressPreference    = 'SilentlyContinue'   # Compress-Archive is far faster without it

function Write-Step($text) { Write-Host "`n==> $text" -ForegroundColor Cyan }
function Write-Ok($text)   { Write-Host "    $text" -ForegroundColor Green }

# Stop with an explanation rather than a stack trace. `throw` flattens a
# multi-line message into one line and wraps it in PowerShell's exception
# formatting, which buries the sentence that tells you what to do.
function Fail($text) {
    Write-Host ''
    Write-Host $text -ForegroundColor Red
    Write-Host ''
    exit 1
}

# ---------------------------------------------------------------------------
# Locations
# ---------------------------------------------------------------------------

if (-not $SourceDir) { $SourceDir = Split-Path -Parent $PSScriptRoot }
$SourceDir = (Resolve-Path $SourceDir).Path
if (-not $BuildDir) { $BuildDir = Join-Path $SourceDir 'build\release-package' }
if (-not $OutRoot)  { $OutRoot  = Join-Path $SourceDir 'dist' }

$BuildDir = [IO.Path]::GetFullPath($BuildDir)
$OutRoot = [IO.Path]::GetFullPath($OutRoot)
if ($Candidate -and $SkipSmokeTest) { Fail 'Candidates require the isolated smoke test.' }
if (Test-Path -LiteralPath $BuildDir) { Fail 'Choose a new MSVC build directory with -BuildDir.' }
Write-Step 'Checking prerequisites'

if (!$QtDir -or !$UiohookRoot) { Fail 'Supply -QtDir and -UiohookRoot as described in RELEASE.md.' }
$QtDir = (Resolve-Path -LiteralPath $QtDir).Path
$UiohookRoot = (Resolve-Path -LiteralPath $UiohookRoot).Path
$windeployqt = Join-Path $QtDir 'bin\windeployqt.exe'
if (-not (Test-Path $windeployqt)) {
    Fail @"
windeployqt.exe not found under $QtDir.

Pass the right Qt with -QtDir. It must be the MSVC 64-bit build, e.g.
    .\tools\package-windows.ps1 -QtDir C:\Qt\6.11.2\msvc2022_64
For a MinGW Qt kit use package-windows-mingw.ps1.
"@
}
Write-Ok "Qt:       $QtDir"

$uiohookLib = Join-Path $UiohookRoot 'lib\uiohook.lib'
if (-not (Test-Path $uiohookLib)) {
    Fail @"
uiohook.lib not found at $uiohookLib.

Pass the right location with -UiohookRoot, or build libuiohook first with
    the SDK and pinned libuiohook instructions in RELEASE.md.
"@
}
Write-Ok "libuiohook: $UiohookRoot"

foreach ($tool in 'cmake', 'ninja') {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        Fail "$tool is not on PATH. Open a terminal from Qt Creator, or add Qt's Tools\CMake_64\bin and Tools\Ninja to PATH."
    }
}

# ---------------------------------------------------------------------------
# Visual Studio environment
#
# The Ninja generator needs cl.exe, link.exe and rc.exe on PATH. Rather than
# asking you to remember to start a "x64 Native Tools" prompt, find the
# installation and enter its developer shell here.
# ---------------------------------------------------------------------------

Write-Step 'Entering the Visual Studio x64 developer shell'

if ($env:VSCMD_ARG_TGT_ARCH -eq 'x64') {
    Write-Ok 'Already in an x64 developer shell.'
} else {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $vswhere)) {
        Fail "vswhere.exe not found. Is Visual Studio with the C++ workload installed?"
    }
    $vsPath = & $vswhere -latest -products * `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        -property installationPath
    if (-not $vsPath) {
        Fail "No Visual Studio installation with the C++ build tools was found."
    }
    $devShell = Join-Path $vsPath 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll'
    if (-not (Test-Path $devShell)) {
        Fail "Visual Studio at $vsPath has no DevShell module; cannot set up the compiler environment."
    }
    Import-Module $devShell
    Enter-VsDevShell -VsInstallPath $vsPath -SkipAutomaticLocation `
        -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
    Write-Ok "Visual Studio: $vsPath"
}

if ($env:VSCMD_ARG_TGT_ARCH -ne 'x64') {
    Fail "The developer shell did not come up as x64 (VSCMD_ARG_TGT_ARCH='$env:VSCMD_ARG_TGT_ARCH'). A 32-bit build will not link against the x64 uiohook.lib."
}

# ---------------------------------------------------------------------------
# Build
# ---------------------------------------------------------------------------

Write-Step "Configuring Release in $BuildDir"

& cmake -S $SourceDir -B $BuildDir -G Ninja `
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl `
    -DSCHNELLERTYPE_WERROR=ON -DSCHNELLERTYPE_BUILD_INTERACTIVE_TESTS=ON `
    "-DCMAKE_PREFIX_PATH=$QtDir" "-DUIOHOOK_ROOT=$UiohookRoot"
if ($LASTEXITCODE) { Fail 'MSVC configure failed.' }
& cmake --build $BuildDir --parallel 4
if ($LASTEXITCODE) { Fail 'MSVC build failed.' }

$originalPath = $env:PATH
try {
    $env:PATH = "$QtDir\bin;$env:PATH"
    & ctest --test-dir $BuildDir --parallel 2 --output-on-failure --output-junit (Join-Path $BuildDir 'candidate-ctest.xml')
    if ($LASTEXITCODE) { Fail 'MSVC tests failed.' }
    & (Join-Path $PSScriptRoot 'package-windows-runtime.ps1') -Compiler MSVC `
        -SourceDir $SourceDir -BuildDir $BuildDir -QtDir $QtDir -OutRoot $OutRoot `
        -UiohookDll (Join-Path $UiohookRoot 'bin\uiohook.dll') -UiohookSourceDir $UiohookSourceDir `
        -Smoke:(!$SkipSmokeTest) -Candidate:$Candidate
} finally {
    $env:PATH = $originalPath
}
