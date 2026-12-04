# Copyright Nova City Project. All Rights Reserved.
# Builds, cooks, stages and archives a standalone Windows build with RunUAT BuildCookRun.
#   .\Tools\Package.ps1 -Configuration Development
param(
    [ValidateSet('DebugGame', 'Development', 'Shipping')][string]$Configuration = 'Development',
    [string]$ArchiveDir = (Join-Path (Resolve-Path (Join-Path $PSScriptRoot '..')).Path 'Packaged'),
    [string]$EngineRoot
)

. (Join-Path $PSScriptRoot 'NovaCommon.ps1')

$engine = Resolve-NovaEngineRoot -EngineRoot $EngineRoot
$uat = Join-Path $engine 'Engine\Build\BatchFiles\RunUAT.bat'
New-Item -ItemType Directory -Force -Path $ArchiveDir | Out-Null

Invoke-NovaProcess -FilePath $uat -Arguments @(
    'BuildCookRun',
    "-project=$script:ProjectFile",
    '-noP4', '-utf8output', '-unattended',
    '-platform=Win64',
    "-clientconfig=$Configuration",
    '-build', '-cook', '-stage', '-pak', '-iostore', '-prereqs',
    '-archive', "-archivedirectory=$ArchiveDir"
)
Write-Host "Packaged build archived to $ArchiveDir"
