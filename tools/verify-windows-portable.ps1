# SPDX-License-Identifier: MIT
#Requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$ZipPath,
    [Parameter(Mandatory)][string]$ScratchDir
)

$ErrorActionPreference = 'Stop'
$zip = Get-Item -LiteralPath $ZipPath
$scratch = [IO.Path]::GetFullPath($ScratchDir)
if (Test-Path -LiteralPath $scratch) { throw 'Choose a new scratch directory.' }

$sums = Join-Path $zip.DirectoryName 'SHA256SUMS'
$wanted = '^([a-fA-F0-9]{64})  ' + [regex]::Escape($zip.Name) + '$'
$entries = @(Get-Content -LiteralPath $sums | Where-Object { $_ -match $wanted })
if ($entries.Count -ne 1 -or $entries[0] -notmatch $wanted) { throw 'Expected one archive checksum.' }
$originalHash = $Matches[1]
if ((Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256).Hash -ne $originalHash) {
    throw 'Archive checksum differs.'
}

$packageName = [IO.Path]::GetFileNameWithoutExtension($zip.Name)
$extract = Join-Path $scratch ('Extracted Workstation ' + [char]0x00E9)
New-Item -ItemType Directory -Path $scratch | Out-Null
New-Item -ItemType Directory -Path $extract | Out-Null
Expand-Archive -LiteralPath $zip.FullName -DestinationPath $extract
$app = Join-Path $extract $packageName
$exe = Join-Path $app 'schnellerTyp-e.exe'
$manifest = Get-Content -LiteralPath (Join-Path $app 'BUILD-MANIFEST.json') -Raw | ConvertFrom-Json
if ($manifest.architecture -ne 'x86_64' -or $manifest.build.configuration -ne 'Release' -or
    !$manifest.build.testBuild -or $manifest.ctestPassed -le 0 -or
    $manifest.build.commit -notmatch '^[a-f0-9]{40}$') {
    throw 'Expected an exact-source Windows x64 Release build with the isolated smoke check.'
}
foreach ($dependency in 'libuiohook.dll', 'Qt6Core.dll', 'Qt6Gui.dll', 'Qt6Widgets.dll', 'Qt6Qml.dll',
                        'Qt6Quick.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll', 'libgcc_s_seh-1.dll',
                        'platforms\qwindows.dll', 'platforms\qoffscreen.dll', 'qml\QtQuick\qmldir',
                        'licenses\qt\LGPL-3.0.md', 'licenses\libuiohook\COPYING.LESSER.md',
                        'licenses\gcc\COPYING3', 'licenses\gcc\COPYING.RUNTIME',
                        'licenses\winpthreads\COPYING',
                        'licenses\wordfreq\LICENSE-CC-BY-SA-4.0.txt', 'LICENSE') {
    if (-not (Test-Path -LiteralPath (Join-Path $app $dependency) -PathType Leaf)) {
        throw "Missing packaged file: $dependency"
    }
}
if ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $manifest.exeSha256 -or
    (Get-FileHash -LiteralPath (Join-Path $app 'libuiohook.dll') -Algorithm SHA256).Hash -ne $manifest.libuiohookSha256) {
    throw 'Packaged executable or libuiohook differs from the build manifest.'
}
foreach ($file in Get-ChildItem -LiteralPath $app -File -Recurse) {
    if ($file.Extension -in '.pdb', '.debug' -or $file.Name -cmatch '^(Qt6.*|qwindows|qoffscreen)d\.dll$') {
        throw "Unexpected debug file: $($file.Name)"
    }
    if ($file.Extension -in '.exe', '.dll') {
        $pe = [IO.BinaryReader]::new($file.OpenRead())
        try {
            if ($pe.ReadUInt16() -ne 0x5a4d) { throw "Invalid PE image: $($file.Name)" }
            $pe.BaseStream.Position = 0x3c
            $pe.BaseStream.Position = $pe.ReadUInt32()
            if ($pe.ReadUInt32() -ne 0x4550 -or $pe.ReadUInt16() -ne 0x8664) {
                throw "Expected an x64 PE image: $($file.Name)"
            }
        } finally {
            $pe.Dispose()
        }
    }
}

$output = Join-Path $scratch 'smoke'
$start = New-Object System.Diagnostics.ProcessStartInfo
$start.FileName = $exe
$start.WorkingDirectory = $app
$start.Arguments = "--no-hook --no-tray --smoke-test `"$output`""
$start.UseShellExecute = $false
$start.CreateNoWindow = $true
foreach ($name in 'QT_PLUGIN_PATH', 'QT_QPA_PLATFORM_PLUGIN_PATH', 'QML2_IMPORT_PATH', 'QML_IMPORT_PATH') {
    $start.EnvironmentVariables.Remove($name)
}
$start.EnvironmentVariables['PATH'] = "$([Environment]::SystemDirectory);$env:SystemRoot"
$start.EnvironmentVariables['QT_QPA_PLATFORM'] = 'offscreen'
$start.EnvironmentVariables['QT_QUICK_BACKEND'] = 'software'
$start.EnvironmentVariables['QT_SCALE_FACTOR'] = '1'
$start.EnvironmentVariables['QT_QPA_FONTDIR'] = Join-Path $env:SystemRoot 'Fonts'
$process = [Diagnostics.Process]::Start($start)
try {
    if (-not $process.WaitForExit(35000)) {
        $process.Kill()
        $process.WaitForExit()
        throw 'Portable no-hook smoke timed out.'
    }
    if ($process.ExitCode -ne 0) { throw "Portable smoke exited with code $($process.ExitCode)." }
} finally {
    $process.Dispose()
}

$result = Get-Content -LiteralPath (Join-Path $output 'result.json') -Raw | ConvertFrom-Json
$diagnostics = Get-Content -LiteralPath (Join-Path $output 'diagnostics.json') -Raw | ConvertFrom-Json
if ($result.failures -ne 0 -or $result.checks -le 0 -or $result.capture -ne 'stopped' -or
    $diagnostics.captureAllowed -ne $false -or $diagnostics.source -ne $manifest.build.source -or
    $diagnostics.source -ne $manifest.build.commit.Substring(0, 12) -or $result.version -ne $manifest.build.version) {
    throw 'Portable smoke did not verify the build identity and disabled capture state.'
}

[ordered]@{
    archive = $zip.Name
    archiveSha256 = $originalHash.ToLowerInvariant()
    bytes = $zip.Length
    commit = $manifest.build.commit
    version = $result.version
    ctestPassed = $manifest.ctestPassed
    checks = $result.checks
    failures = $result.failures
    capture = $result.capture
} | ConvertTo-Json | Tee-Object -FilePath (Join-Path $scratch 'portable-verification.json')
