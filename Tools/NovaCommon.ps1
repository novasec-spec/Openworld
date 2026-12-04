# Copyright Nova City Project. All Rights Reserved.
# Shared helpers for Nova City build scripts. Compatible with Windows PowerShell 5.1 and PowerShell 7.

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$script:RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$script:ProjectFile = Join-Path $script:RepoRoot 'NovaCity.uproject'

function Get-NovaEngineAssociation {
    $project = Get-Content -Raw -Path $script:ProjectFile | ConvertFrom-Json
    return [string]$project.EngineAssociation
}

function Get-NovaRegistryValue {
    param([string]$Path, [string]$Name)
    if (-not (Test-Path $Path)) { return $null }
    $item = Get-ItemProperty -Path $Path -ErrorAction SilentlyContinue
    if ($null -eq $item) { return $null }
    $property = $item.PSObject.Properties[$Name]
    if ($null -eq $property) { return $null }
    return [string]$property.Value
}

# Reads a property from a parsed JSON object without failing under StrictMode when it is absent.
function Get-NovaJsonValue {
    param($Object, [string]$Name, $Default = $null)
    if ($null -eq $Object) { return $Default }
    $property = $Object.PSObject.Properties[$Name]
    if ($null -eq $property) { return $Default }
    return $property.Value
}

function Resolve-NovaEngineRoot {
    param([string]$EngineRoot)

    # 1. Explicit parameter, 2. UE_ROOT environment variable, 3. registry lookup from EngineAssociation.
    $candidates = @()
    if ($EngineRoot) { $candidates += $EngineRoot }
    if ($env:UE_ROOT) { $candidates += $env:UE_ROOT }

    $association = Get-NovaEngineAssociation
    if ($association) {
        $launcherKey = "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$association"
        $installed = Get-NovaRegistryValue -Path $launcherKey -Name 'InstalledDirectory'
        if ($installed) { $candidates += $installed }
        $sourceBuild = Get-NovaRegistryValue -Path 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -Name $association
        if ($sourceBuild) { $candidates += $sourceBuild }
    }

    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path (Join-Path $candidate 'Engine\Build\BatchFiles\Build.bat'))) {
            return (Resolve-Path $candidate).Path
        }
    }

    throw "Unreal Engine '$association' not found. Pass -EngineRoot, set UE_ROOT, or install the engine version named in NovaCity.uproject."
}

function Invoke-NovaProcess {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath,
        [Parameter(Mandatory = $true)][string[]]$Arguments
    )
    Write-Host ">> $FilePath $($Arguments -join ' ')"
    & $FilePath @Arguments
    $code = $LASTEXITCODE
    if ($code -ne 0) {
        throw "Command failed with exit code $code"
    }
}
