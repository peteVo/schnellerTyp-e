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
    $manifest.build.compiler -notin 'GNU', 'MSVC' -or
    $manifest.libuiohookCommit -ne '23acecfe207f8a8b5161bec97a8a6fd6ad0aea88' -or
    !$manifest.build.testBuild -or $manifest.ctestPassed -le 0 -or
    $manifest.build.commit -notmatch '^[a-f0-9]{40}$' -or
    $manifest.build.source -ne $manifest.build.commit.Substring(0, 12)) {
    throw 'Expected an exact-source Windows x64 Release build with the isolated smoke check.'
}
$hookDll = if ($manifest.build.compiler -eq 'MSVC') { 'uiohook.dll' } else { 'libuiohook.dll' }
$runtime = if ($manifest.build.compiler -eq 'MSVC') {
    'vcruntime140.dll', 'vcruntime140_1.dll', 'msvcp140.dll', 'msvcp140_1.dll', 'msvcp140_2.dll'
} else {
    'libstdc++-6.dll', 'libwinpthread-1.dll', 'libgcc_s_seh-1.dll',
    'licenses\gcc\COPYING3', 'licenses\gcc\COPYING.RUNTIME', 'licenses\winpthreads\COPYING'
}
$required = $hookDll, 'Qt6Core.dll', 'Qt6Gui.dll', 'Qt6Widgets.dll', 'Qt6Qml.dll', 'Qt6Quick.dll',
    'platforms\qwindows.dll', 'platforms\qoffscreen.dll', 'qml\QtQuick\qmldir', 'licenses\qt\LGPL-3.0.md',
    'licenses\libuiohook\COPYING.LESSER.md', 'licenses\wordfreq\LICENSE-CC-BY-SA-4.0.txt',
    'licenses\german-spelling\LICENSE-CC0-1.0.txt', 'LICENSE', 'READ-ME-FIRST.txt', 'RELEASE.md'
foreach ($dependency in ($required + $runtime)) {
    if (-not (Test-Path -LiteralPath (Join-Path $app $dependency) -PathType Leaf)) {
        throw "Missing packaged file: $dependency"
    }
}
if ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $manifest.exeSha256 -or
    (Get-FileHash -LiteralPath (Join-Path $app $hookDll) -Algorithm SHA256).Hash -ne $manifest.libuiohookSha256) {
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
$result = & (Join-Path $PSScriptRoot 'test-windows-stage.ps1') -App $app -OutputDirectory $output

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
