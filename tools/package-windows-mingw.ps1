#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$SourceDir = '',
    [string]$BuildDir = '',
    [string]$QtDir,
    [string]$MinGWBin,
    [string]$MinGWLicenseDir = '',
    [string]$UiohookDll = '',
    [string]$UiohookSourceDir = '',
    [string]$OutRoot = '',
    [switch]$Candidate
)

$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'package-windows-runtime.ps1') -Compiler GNU @PSBoundParameters
