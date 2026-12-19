# SPDX-License-Identifier: MIT
# Run only the staged application, in a fresh private profile without a tray or hook.
#Requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$App,
    [Parameter(Mandatory)][string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
$app = (Resolve-Path -LiteralPath $App).Path
$exe = Join-Path $app 'schnellerTyp-e.exe'
$output = [IO.Path]::GetFullPath($OutputDirectory)
if (Test-Path -LiteralPath $output) { throw 'Choose a new smoke output directory.' }
$manifest = Get-Content -LiteralPath (Join-Path $app 'BUILD-MANIFEST.json') -Raw | ConvertFrom-Json
if (!$manifest.build.testBuild) { throw 'The staged application needs the isolated smoke test.' }
$start = New-Object System.Diagnostics.ProcessStartInfo
$start.FileName = $exe
$start.WorkingDirectory = $app
$start.Arguments = "--no-hook --no-tray --smoke-test `"$output`""
$start.UseShellExecute = $false
$start.CreateNoWindow = $true
foreach ($name in 'SCHNELLERTYPE_SMOKE_FIRST_LAUNCH', 'SCHNELLERTYPE_SMOKE_SYSTEM_COLORS', 'QML_IMPORT_PATH', 'QT_PLUGIN_PATH', 'QT_QPA_PLATFORM_PLUGIN_PATH', 'QML2_IMPORT_PATH') {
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
    $result.version -ne $manifest.build.version) {
    throw 'Portable smoke did not verify the build identity and disabled capture state.'
}
$result
