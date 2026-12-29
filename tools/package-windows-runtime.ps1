# SPDX-License-Identifier: MIT
# Shared staging for the MinGW and MSVC entry points.
#Requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('GNU', 'MSVC')][string]$Compiler,
    [string]$QtDir,
    [string]$SourceDir,
    [string]$BuildDir,
    [string]$MinGWBin,
    [string]$MinGWLicenseDir,
    [string]$UiohookDll,
    [string]$UiohookSourceDir,
    [string]$OutRoot,
    [switch]$Smoke,
    [switch]$Candidate
)

$isMinGW = $Compiler -eq 'GNU'
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

function Fail([string]$message) {
    throw $message
}

if (-not $SourceDir) { $SourceDir = Split-Path -Parent $PSScriptRoot }
$SourceDir = (Resolve-Path $SourceDir).Path
if (-not $BuildDir) { $BuildDir = Join-Path $SourceDir 'build\app-mingw' }
if (-not $OutRoot) { $OutRoot = Join-Path $SourceDir 'dist' }
$BuildDir = (Resolve-Path $BuildDir).Path
$OutRoot = [IO.Path]::GetFullPath($OutRoot)

$cache = Get-Content -LiteralPath (Join-Path $BuildDir 'CMakeCache.txt')
$qtConfig = ($cache -match '^Qt6_DIR:PATH=') -replace '^Qt6_DIR:PATH=', ''
if (!$qtConfig) { Fail 'Missing Qt6_DIR in CMake cache.' }
$kit = (Resolve-Path -LiteralPath (Join-Path $qtConfig[0] '..\..\..')).Path
if ($QtDir -and (Resolve-Path -LiteralPath $QtDir).Path -ne $kit) {
    Fail 'Use the same Qt kit as the configured build.'
}
$QtDir = $kit
if ($isMinGW -and !$MinGWBin) {
    $cxx = ($cache -match '^CMAKE_CXX_COMPILER:[^=]+=') -replace '^[^=]+=', ''
    if (!$cxx) { Fail 'Supply -MinGWBin for this build.' }
    $MinGWBin = Split-Path -Parent $cxx[0]
}

# Visual Studio puts the tested binaries under Release. CTest and the
# generated build manifest still live at the top of the build tree.
$binaryDir = if ($cache -match '^CMAKE_GENERATOR:INTERNAL=Visual Studio ') {
    Join-Path $BuildDir 'Release'
} else { $BuildDir }
$exe = Join-Path $binaryDir 'schnellerTyp-e.exe'
$windeployqt = Join-Path $QtDir 'bin\windeployqt.exe'
if (-not (Test-Path $exe)) { Fail "Built executable not found: $exe" }
if (-not (Test-Path $windeployqt)) { Fail "windeployqt.exe not found: $windeployqt" }
if ($isMinGW -and !(Test-Path -LiteralPath $MinGWBin)) { Fail "MinGW runtime folder not found: $MinGWBin" }
if ($isMinGW -and !$MinGWLicenseDir) { $MinGWLicenseDir = Join-Path (Split-Path -Parent $MinGWBin) 'licenses' }
if (-not $UiohookDll) {
    $UiohookDll = Join-Path $SourceDir 'build\uiohook-mingw-install\bin\libuiohook.dll'
}
if (-not (Test-Path $UiohookDll)) { Fail "libuiohook DLL not found: $UiohookDll" }
if (-not $UiohookSourceDir) { $UiohookSourceDir = Join-Path $SourceDir 'build\libuiohook-src' }
$uiohookNotice = Join-Path $UiohookSourceDir 'COPYING.LESSER.md'
$uiohookGpl = Join-Path $UiohookSourceDir 'COPYING.md'
foreach ($licensePath in $uiohookNotice, $uiohookGpl) {
    if (-not (Test-Path -LiteralPath $licensePath -PathType Leaf)) { Fail "License text missing: $licensePath" }
}

$cmakeLists = Get-Content (Join-Path $SourceDir 'CMakeLists.txt') -Raw
if ($cmakeLists -notmatch '(?s)project\s*\(\s*schnellerTyp-e.*?VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)') {
    Fail 'Could not read the project version from CMakeLists.txt.'
}
$version = $Matches[1]
if ((Get-Item -LiteralPath $exe).VersionInfo.ProductVersion -ne "$version.0") {
    Fail 'Executable and source versions differ. Configure and rebuild Release before packaging.'
}
$buildManifestPath = Join-Path $BuildDir 'desktop-build-Release.json'
if (-not (Test-Path -LiteralPath $buildManifestPath -PathType Leaf)) {
    Fail 'Release build manifest missing. Configure and build Release before packaging.'
}
$buildManifest = Get-Content -LiteralPath $buildManifestPath -Raw | ConvertFrom-Json
$qtVersion = (Get-Item -LiteralPath (Join-Path $QtDir 'bin\Qt6Core.dll')).VersionInfo.ProductVersion
if ($buildManifest.version -ne $version -or $buildManifest.compiler -ne $Compiler -or
    "$($buildManifest.qt).0" -ne $qtVersion) {
    Fail 'Release build and deployment kits differ.'
}
$uiohookRevision = git -C $UiohookSourceDir rev-parse HEAD
$uiohookHash = (Get-FileHash -LiteralPath $UiohookDll -Algorithm SHA256).Hash
$hookDll = if ($isMinGW) { 'libuiohook.dll' } else { 'uiohook.dll' }
if ((Split-Path -Leaf $UiohookDll) -ne $hookDll -or
    (Get-FileHash -LiteralPath (Join-Path $binaryDir $hookDll) -Algorithm SHA256).Hash -ne $uiohookHash) {
    Fail 'Packaging libuiohook differs from the DLL copied alongside the build.'
}
$verifiedTests = $null
if ($Candidate) {
    $currentRevision = git -C $SourceDir rev-parse HEAD
    git -C $SourceDir diff --quiet HEAD --
    if ($LASTEXITCODE -ne 0 -or $buildManifest.commit -ne $currentRevision -or
        $currentRevision -notmatch '^[a-f0-9]{40}$' -or
        $buildManifest.source -ne $currentRevision.Substring(0, 12)) {
        Fail 'A candidate needs a Release build configured at the clean source checkout HEAD.'
    }
    git -C $UiohookSourceDir diff --quiet HEAD --
    if ($LASTEXITCODE -ne 0 -or $uiohookRevision -ne '23acecfe207f8a8b5161bec97a8a6fd6ad0aea88') {
        Fail 'A candidate needs the pinned libuiohook 1.2.2 source.'
    }
    if ($isMinGW) {
        $compilerPath = Join-Path $MinGWBin 'g++.exe'
        if ((& $compilerPath -dumpfullversion) -ne $buildManifest.compilerVersion -or
            (& $compilerPath -dumpmachine) -ne 'x86_64-w64-mingw32') {
            Fail 'The supplied MinGW runtime kit differs from the Release compiler.'
        }
    }
    $reportPath = Join-Path $BuildDir 'candidate-ctest.xml'
    if (-not (Test-Path -LiteralPath $reportPath -PathType Leaf)) {
        Fail 'Run CTest with --output-junit candidate-ctest.xml in the Release build directory.'
    }
    $registered = & ctest --test-dir $BuildDir -C Release --show-only=json-v1
    if ($LASTEXITCODE) { Fail 'Could not enumerate the configured CTest suite.' }
    $expected = @(($registered -join [Environment]::NewLine | ConvertFrom-Json).tests.name)
    $suite = ([xml](Get-Content -LiteralPath $reportPath -Encoding UTF8 -Raw)).testsuite
    $passed = @($suite.testcase | Where-Object { $_.status -eq 'run' -and !$_.failure -and !$_.error -and !$_.skipped } |
        ForEach-Object { $_.name })
    if ($expected.Count -eq 0 -or $passed.Count -ne $expected.Count -or
        $passed.Count -ne [int]$suite.tests -or (Compare-Object $expected $passed -CaseSensitive) -or
        (Get-Item -LiteralPath $reportPath).LastWriteTimeUtc -lt (Get-Item -LiteralPath $exe).LastWriteTimeUtc) {
        Fail 'Run every configured CTest after building. The report is incomplete, stale or contains failed tests.'
    }
    $verifiedTests = [int]$suite.tests
    if (-not $buildManifest.testBuild -or $verifiedTests -le 0 -or
        [int]$suite.failures -ne 0 -or [int]$suite.errors -ne 0 -or
        [int]$suite.skipped -ne 0 -or [int]$suite.disabled -ne 0) {
        Fail 'The candidate CTest report contains failed, skipped or missing tests.'
    }
}
$packageName = "schnellerTyp-e-$version-windows-x64"
if ($isMinGW) { $packageName += '-mingw' }
$stageDir = Join-Path $OutRoot $packageName
$zipPath = Join-Path $OutRoot "$packageName.zip"
$checksumName = if ($Candidate) { 'SHA256SUMS' } else { "$packageName-SHA256SUMS" }
$checksum = Join-Path $OutRoot $checksumName

# Never remove prior output: each package run gets a fresh, versioned folder.
if (Test-Path $stageDir) { Fail "Staging folder already exists; move it aside before retrying: $stageDir" }
if (Test-Path $zipPath) { Fail "Package already exists; move it aside before retrying: $zipPath" }
if (Test-Path -LiteralPath $checksum) { Fail "Checksum file already exists: $checksum" }
New-Item -ItemType Directory -Path $stageDir -Force | Out-Null
$originalPath = $env:PATH

try {
    Copy-Item $exe $stageDir

    $env:PATH = "$QtDir\bin;$env:PATH"
    if ($isMinGW) { $env:PATH = "$MinGWBin;$env:PATH" }
    # Windows PowerShell 5.1 can treat native stderr warnings as terminating errors.
    $previousErrorActionPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        # Qt 6.8.3 gates disabledPluginTypes on optVerboseLevel in windeployqt/main.cpp.
        $excludedTypes = 'qmltooling,networkinformation,tls'
        & $windeployqt --release --qmldir (Join-Path $SourceDir 'qml') --no-compiler-runtime `
            --include-plugins qoffscreen --skip-plugin-types $excludedTypes --verbose 1 `
            (Join-Path $stageDir 'schnellerTyp-e.exe')
        $windeployqtExitCode = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $previousErrorActionPreference
    }
    if ($windeployqtExitCode -ne 0) { Fail "windeployqt failed with exit code $windeployqtExitCode." }

    foreach ($pluginType in $excludedTypes.Split(',')) {
        if (Test-Path -LiteralPath (Join-Path $stageDir $pluginType)) {
            Fail "Unexpected excluded Qt plugin type: $pluginType"
        }
    }
    Copy-Item -LiteralPath $UiohookDll -Destination $stageDir
    if ($isMinGW) {
        $runtimeDir = $MinGWBin
        $runtimeFiles = 'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll'
    } else {
        $runtimeDir = Get-ChildItem (Join-Path $env:VCToolsRedistDir 'x64') -Filter 'Microsoft.VC*.CRT' -Directory |
            Select-Object -First 1 -ExpandProperty FullName
        if (!$runtimeDir) { Fail 'Missing MSVC x64 CRT redistributables.' }
        $runtimeFiles = 'msvcp140.dll', 'msvcp140_1.dll', 'msvcp140_2.dll', 'vcruntime140.dll', 'vcruntime140_1.dll'
    }
    foreach ($runtime in $runtimeFiles) {
        Copy-Item -LiteralPath (Join-Path $runtimeDir $runtime) -Destination $stageDir -Force
    }

    foreach ($document in 'README.md', 'BUILD.md', 'PLATFORMS.md', 'VERIFICATION.md', 'RELEASE.md',
                          'RELEASE-NOTES.md', 'NOTICE.md', 'LICENSE') {
        $path = Join-Path $SourceDir $document
        if (Test-Path $path) { Copy-Item $path $stageDir }
    }
    $licenses = Join-Path $stageDir 'licenses'
    $wordfreq = Join-Path $licenses 'wordfreq'
    $germanSpelling = Join-Path $licenses 'german-spelling'
    $uiohookLicenses = Join-Path $licenses 'libuiohook'
    New-Item -ItemType Directory -Path $wordfreq,$germanSpelling,$uiohookLicenses -Force | Out-Null
    Copy-Item (Join-Path $SourceDir 'src\core\auto\data\LICENSE-CC-BY-SA-4.0.txt') $wordfreq
    Copy-Item (Join-Path $SourceDir 'src\core\auto\data\NOTICE-wordfreq.md') $wordfreq
    Copy-Item (Join-Path $SourceDir 'src\core\auto\data\LICENSE-CC0-1.0.txt') $germanSpelling
    Copy-Item (Join-Path $SourceDir 'src\core\auto\data\NOTICE-german-spelling.md') $germanSpelling
    Copy-Item $uiohookNotice,$uiohookGpl $uiohookLicenses
    $qtLicenses = Join-Path $licenses 'qt'
    New-Item -ItemType Directory -Path $qtLicenses -Force | Out-Null
    Copy-Item $uiohookNotice (Join-Path $qtLicenses 'LGPL-3.0.md')
    Copy-Item $uiohookGpl (Join-Path $qtLicenses 'GPL-3.0.md')
    $qtAttribution = Join-Path (Split-Path -Parent (Split-Path -Parent $QtDir)) 'Licenses'
    if (Test-Path -LiteralPath $qtAttribution -PathType Container) {
        Copy-Item (Join-Path $qtAttribution '*') $qtLicenses -Recurse
    }
    $components = if ($isMinGW) { 'gcc', 'winpthreads' }
    foreach ($component in $components) {
        $files = if ($component -eq 'gcc') { 'COPYING3', 'COPYING.RUNTIME' } else { 'COPYING' }
        foreach ($file in $files) {
            $source = Join-Path (Join-Path $MinGWLicenseDir $component) $file
            if (Test-Path -LiteralPath $source -PathType Leaf) {
                $destination = Join-Path $licenses $component
                New-Item -ItemType Directory -Path $destination -Force | Out-Null
                Copy-Item -LiteralPath $source -Destination $destination
            } elseif ($Candidate) {
                Fail "License text missing from the MinGW kit: $component/$file"
            }
        }
    }
    $runtimeNote = if ($isMinGW) {
        "GCC $($buildManifest.compilerVersion) runtime source https://gcc.gnu.org/releases.html`nMinGW-w64 runtime source https://www.mingw-w64.org/source/"
    } else {
        "Visual C++ runtime from the x64 MSVC redistributable, compiler $($buildManifest.compilerVersion)."
    }
    @"
Qt $($buildManifest.qt) uses the license texts in this directory.
Qt licensing and component attributions: https://doc.qt.io/qt-6/licensing.html
Qt sources: https://download.qt.io/official_releases/qt/
libuiohook source: https://github.com/kwhat/libuiohook/tree/$uiohookRevision
$runtimeNote
"@ | Set-Content (Join-Path $licenses 'SOURCES.txt') -Encoding UTF8

    [ordered]@{
        build = $buildManifest
        architecture = 'x86_64'
        osVersion = [Environment]::OSVersion.Version.ToString()
        libuiohookCommit = $uiohookRevision
        libuiohookSha256 = $uiohookHash
        exeSha256 = (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
        ctestPassed = $verifiedTests
    } | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $stageDir 'BUILD-MANIFEST.json') -Encoding UTF8

    @"
schnellerTyp-e $version - portable Windows x64 build ($Compiler)
============================================================

1. Compare the ZIP with a trusted SHA-256 checksum. Extract the entire folder.
   Keep Windows protections enabled. Stop if Windows blocks the app.
2. Launch schnellerTyp-e.exe as a standard user. The About page shows the source
   revision. Use --no-hook --no-tray to open the workbench with capture disabled.
3. Choose Automatic in the language menu or settings for word-by-word German,
   Vietnamese, English or literal text selection.
4. The current word can change while you type. Space commits the selection;
   Escape restores the original keys for the current word.

The workbench opens on first use. Click the tray icon to open settings,
middle-click to cycle languages or right-click for the menu. By default,
Ctrl + Shift cycles through the modes, including Pause. Pause before typing sensitive text.
Quit before replacing or removing this folder. See RELEASE.md for the Windows
upgrade and rollback steps. This package is unsigned.

The offline word frequency data attribution and CC BY-SA 4.0 license are in
licenses\wordfreq. German sharp-S word data attribution and CC0 license are in
licenses\german-spelling. libuiohook license texts are in licenses\libuiohook.
"@ | Set-Content (Join-Path $stageDir 'READ-ME-FIRST.txt') -Encoding UTF8

    if ($Candidate -or $Smoke) {
        $result = & (Join-Path $PSScriptRoot 'test-windows-stage.ps1') -App $stageDir -OutputDirectory (Join-Path $OutRoot "$packageName-smoke")
        Write-Host "Staged runtime passed $($result.checks) isolated checks with capture stopped."
    }
    # Windows PowerShell Compress-Archive requires exclusive access even to
    # read the executable. Allow other readers while still excluding writers.
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::CreateFromDirectory($stageDir, $zipPath, [IO.Compression.CompressionLevel]::Optimal, $true)
} finally {
    $env:PATH = $originalPath
}

$sha = (Get-FileHash $zipPath -Algorithm SHA256).Hash
"$($sha.ToLowerInvariant())  $packageName.zip" | Set-Content -LiteralPath $checksum -Encoding Ascii
$size = [math]::Round((Get-Item $zipPath).Length / 1MB, 1)
Write-Host "Package: $zipPath"
Write-Host "Stage:   $stageDir"
Write-Host "Size:    $size MB"
Write-Host "SHA256:  $sha"
